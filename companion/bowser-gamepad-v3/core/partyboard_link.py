"""Native TCP memory-bridge client ('PBMB') for Ultimate Mario Party 4 (`partyboard`).

Implements the exact `dolphin_memory_engine` interface (`hook`, `is_hooked`, `un_hook`,
`read_bytes`, `write_bytes`) against `partyboard`'s built-in `bowser_bridge` TCP server on
`127.0.0.1:28765..28774`, plus a `HybridMemoryEngine` that tries native `partyboard` first
and seamlessly falls back to `dolphin_memory_engine` if installed.
"""
import os
import socket
import struct
import threading

PBMB_MAGIC = b"PBMB"
PBMB_BASE_PORT = 28765
PBMB_PORT_COUNT = 10


def _recv_exact(sock: socket.socket, n: int) -> bytes:
    buf = bytearray()
    while len(buf) < n:
        chunk = sock.recv(n - len(buf))
        if not chunk:
            raise ConnectionError("Partyboard PBMB bridge closed")
        buf.extend(chunk)
    return bytes(buf)


class PartyboardMemoryEngine:
    """Drop-in `dolphin_memory_engine`-compatible client over localhost TCP 'PBMB'."""

    backend_name = "PartyBoard Native"

    def __init__(self, host: str = None, base_port: int = PBMB_BASE_PORT, port_count: int = PBMB_PORT_COUNT):
        self.host = host or os.environ.get("PARTYBOARD_HOST", "127.0.0.1")
        self.base_port = base_port
        self.port_count = port_count
        self._lock = threading.RLock()
        self._sock: socket.socket = None
        self.connected_port: int = 0
        self.work_vaddr: int = None
        self.btl_vaddr: int = None
        self.spaces_vaddr: int = None

    def is_hooked(self) -> bool:
        return self._sock is not None

    def un_hook(self) -> None:
        with self._lock:
            s = self._sock
            self._sock = None
            self.connected_port = 0
            self.work_vaddr = None
            self.btl_vaddr = None
            self.spaces_vaddr = None
            if s is not None:
                try:
                    s.close()
                except OSError:
                    pass

    def hook(self) -> bool:
        with self._lock:
            if self._sock is not None:
                return True
            for port in range(self.base_port, self.base_port + self.port_count):
                s = None
                try:
                    s = socket.create_connection((self.host, port), timeout=0.15)
                    s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
                    s.settimeout(1.0)
                    s.sendall(b"PBMBP")
                    resp = _recv_exact(s, 20)
                    magic, ver, work_v, btl_v, sp_v = struct.unpack(">4sIIII", resp)
                    if magic != PBMB_MAGIC or ver < 1:
                        s.close()
                        continue
                    self._sock = s
                    self.connected_port = port
                    self.work_vaddr = work_v
                    self.btl_vaddr = btl_v
                    self.spaces_vaddr = sp_v
                    return True
                except OSError:
                    if s is not None:
                        try:
                            s.close()
                        except OSError:
                            pass
            return False

    def read_bytes(self, addr: int, length: int) -> bytes:
        if length <= 0:
            return b""
        with self._lock:
            if self._sock is None:
                raise ConnectionError("Not hooked to partyboard")
            try:
                req = b"PBMBR" + struct.pack(">II", addr & 0xFFFFFFFF, length)
                self._sock.sendall(req)
                hdr = _recv_exact(self._sock, 4)
                got_len = struct.unpack(">I", hdr)[0]
                return _recv_exact(self._sock, got_len) if got_len > 0 else b""
            except OSError as exc:
                self.un_hook()
                raise ConnectionError(f"PBMB read failed: {exc}") from exc

    def write_bytes(self, addr: int, data: bytes) -> None:
        if not data:
            return
        payload = bytes(data)
        with self._lock:
            if self._sock is None:
                raise ConnectionError("Not hooked to partyboard")
            try:
                req = b"PBMBW" + struct.pack(">II", addr & 0xFFFFFFFF, len(payload)) + payload
                self._sock.sendall(req)
                ack = _recv_exact(self._sock, 1)
                if ack != b"\x01":
                    raise ConnectionError("PBMB write NACK")
            except OSError as exc:
                self.un_hook()
                raise ConnectionError(f"PBMB write failed: {exc}") from exc


class HybridMemoryEngine:
    """Auto-connects to native `partyboard` ('PBMB') first, with Dolphin fallback if installed."""

    def __init__(self):
        self._pb = PartyboardMemoryEngine()
        try:
            import dolphin_memory_engine as _dme
            self._dolphin = _dme
        except ImportError:
            self._dolphin = None
        self._active = None

    @property
    def backend_name(self) -> str:
        if self._active is self._pb:
            return f"PartyBoard (127.0.0.1:{self._pb.connected_port})"
        if self._active is not None:
            return "Dolphin Emulator"
        return "PartyBoard / Dolphin"

    @property
    def work_vaddr(self):
        return self._pb.work_vaddr if self._active is self._pb else None

    @property
    def btl_vaddr(self):
        return self._pb.btl_vaddr if self._active is self._pb else None

    def is_hooked(self) -> bool:
        return self._active is not None and bool(self._active.is_hooked())

    def hook(self) -> bool:
        if self.is_hooked():
            return True
        if self._pb.hook():
            self._active = self._pb
            return True
        if self._dolphin is not None:
            try:
                self._dolphin.hook()
                if self._dolphin.is_hooked():
                    self._active = self._dolphin
                    return True
            except Exception:
                pass
        self._active = None
        return False

    def un_hook(self) -> None:
        act = self._active
        self._active = None
        if act is not None:
            try:
                act.un_hook()
            except Exception:
                pass

    def read_bytes(self, addr: int, length: int) -> bytes:
        act = self._active
        if act is None:
            raise ConnectionError("Not hooked")
        return act.read_bytes(addr, length)

    def write_bytes(self, addr: int, data: bytes) -> None:
        act = self._active
        if act is None:
            raise ConnectionError("Not hooked")
        act.write_bytes(addr, data)
