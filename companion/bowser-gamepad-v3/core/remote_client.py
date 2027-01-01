"""Native Remote Client Mode (--remote <URL> [--pin XXXX]).

Reads the friend's local controller in the background (works even behind Parsec or
fullscreen windows!), streams compact 12-byte binary WebSocket frames at 60Hz,
and plays real force-feedback rumble pulses sent by the host!
"""
import base64
import json
import os
import socket
import ssl
import struct
import threading
import time
from urllib.parse import urlsplit

from .config import ConfigStore
from .controllers import ControllerManager
from .ws_server import BIN_PAD_STRUCT, ws_read_frame


def _ws_client_frame(opcode: int, payload: bytes) -> bytes:
    """RFC 6455 masked client->server WebSocket frame."""
    mask = os.urandom(4)
    n = len(payload)
    first = 0x80 | (opcode & 0x0F)
    if n < 126:
        hdr = struct.pack("!BB", first, 0x80 | n)
    elif n < 65536:
        hdr = struct.pack("!BBH", first, 0x80 | 126, n)
    else:
        hdr = struct.pack("!BBQ", first, 0x80 | 127, n)
    masked = bytes(b ^ mask[i & 3] for i, b in enumerate(payload))
    return hdr + mask + masked


class RemoteClient:
    """Pure-Python 60Hz binary WebSocket controller streamer + rumble receiver."""

    def __init__(self, url: str, pin: str = "", config: ConfigStore = None, on_status=None):
        self.url = self._normalize_url(url)
        self.pin = (pin or "").strip()
        self.config = config or ConfigStore()
        self.controllers = ControllerManager(self.config)
        self.on_status = on_status
        self.running = False
        self.connected = False
        self.packets_sent = 0
        self.rumbles_rx = 0
        self._sock = None
        self._send_lock = threading.Lock()
        self._thread = None

    @staticmethod
    def _normalize_url(url: str) -> str:
        u = (url or "").strip().strip('"').rstrip("/")
        if not u:
            return ""
        if "://" not in u:
            u = "https://" + u
        return u

    def _emit(self, state: str, msg: str):
        if self.on_status:
            try:
                self.on_status(state, msg)
            except Exception:
                pass

    def start(self):
        if self.running:
            return
        self.running = True
        self._thread = threading.Thread(target=self._run_loop, daemon=True, name="remote-client")
        self._thread.start()

    def stop(self):
        self.running = False
        self.connected = False
        if self._sock:
            try:
                self._sock.close()
            except Exception:
                pass
            self._sock = None

    def _connect_ws(self) -> socket.socket:
        parts = urlsplit(self.url)
        host = parts.hostname
        if not host:
            raise ValueError("Invalid URL")
        use_tls = parts.scheme in ("https", "wss")
        port = parts.port or (443 if use_tls else 80)

        raw_sock = socket.create_connection((host, port), timeout=8.0)
        try:
            raw_sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            raw_sock.setsockopt(socket.SOL_SOCKET, socket.SO_KEEPALIVE, 1)
        except OSError:
            pass

        if use_tls:
            ctx = ssl.create_default_context()
            # Allow self-signed LAN certs when connecting to an IP address
            try:
                socket.inet_aton(host)
                ctx.check_hostname = False
                ctx.verify_mode = ssl.CERT_NONE
            except OSError:
                pass
            sock = ctx.wrap_socket(raw_sock, server_hostname=host)
        else:
            sock = raw_sock

        ws_key = base64.b64encode(os.urandom(16)).decode("ascii")
        qs = f"role=remote&p=remote-{os.getpid()}"
        if self.pin:
            qs += f"&pin={self.pin}"
        req = (
            f"GET /ws?{qs} HTTP/1.1\r\n"
            f"Host: {host}:{port}\r\n"
            "Upgrade: websocket\r\n"
            "Connection: Upgrade\r\n"
            f"Sec-WebSocket-Key: {ws_key}\r\n"
            "Sec-WebSocket-Version: 13\r\n"
        )
        if self.pin:
            req += f"X-Bowser-Pin: {self.pin}\r\n"
        req += "\r\n"
        sock.sendall(req.encode("ascii"))

        resp = bytearray()
        while b"\r\n\r\n" not in resp:
            chunk = sock.recv(1024)
            if not chunk:
                raise ConnectionError("Handshake closed")
            resp.extend(chunk)
        first_line = resp.split(b"\r\n", 1)[0].decode("ascii", "replace")
        if "401" in first_line:
            sock.close()
            raise PermissionError("Wrong or missing 4-digit Room PIN")
        if "101" not in first_line:
            sock.close()
            raise ConnectionError(f"WebSocket upgrade failed: {first_line}")
        sock.settimeout(None)
        return sock

    def _rx_loop(self, sock: socket.socket):
        try:
            while self.running and self.connected:
                opcode, payload = ws_read_frame(sock)
                if opcode == 0x8:
                    break
                elif opcode == 0x9:
                    with self._send_lock:
                        sock.sendall(_ws_client_frame(0xA, payload[:125]))
                elif opcode == 0x1:
                    msg = json.loads(payload.decode("utf-8", "replace"))
                    if msg.get("type") == "rumble":
                        self.rumbles_rx += 1
                        self.controllers.rumble(
                            float(msg.get("strong", 0.7)),
                            float(msg.get("weak", 0.4)),
                            int(msg.get("duration", 220)),
                        )
        except Exception:
            pass
        finally:
            self.connected = False

    def _run_loop(self):
        backoff = 0.5
        while self.running:
            # Wait for a claimed controller
            if not self.controllers.picked():
                self._emit("waiting_pad", "Press START (or A) on your Bowser controller, or click Claim...")
                while self.running and not self.controllers.picked():
                    self.controllers.claim()
                    time.sleep(0.1)
                if not self.running:
                    break

            cname = self.controllers.status().get("name", "Controller")
            self._emit("connecting", f"Connecting {cname} to {self.url}...")
            try:
                sock = self._connect_ws()
            except PermissionError as exc:
                self._emit("auth_error", str(exc))
                time.sleep(2.5)
                continue
            except Exception as exc:
                self._emit("reconnecting", f"Connection error ({exc}). Retrying in {backoff:.1f}s...")
                time.sleep(backoff)
                backoff = min(5.0, backoff * 1.7)
                continue

            backoff = 0.5
            self._sock = sock
            self.connected = True
            self._emit("connected", f"LIVE 60Hz! Streaming {cname} -> {self.url}")
            threading.Thread(target=self._rx_loop, args=(sock,), daemon=True, name="remote-rx").start()

            last_frame = None
            last_sent_at = 0.0
            try:
                while self.running and self.connected:
                    pad = self.controllers.read()
                    if pad is None:
                        time.sleep(0.05)
                        continue
                    sub = self.controllers.sub()
                    js_mask = 0
                    for num in range(8):
                        if self.controllers.button(num):
                            js_mask |= 1 << num
                    flags = 0x01 | 0x02  # picked | native_remote_sender
                    pkt = BIN_PAD_STRUCT.pack(b"BP", pad[0], pad[1], pad[2], sub[0], sub[1], pad[3], pad[4], flags, js_mask)
                    now = time.time()
                    if pkt != last_frame or now - last_sent_at >= 0.1:
                        with self._send_lock:
                            sock.sendall(_ws_client_frame(0x2, pkt))
                        last_frame = pkt
                        last_sent_at = now
                        self.packets_sent += 1
                    time.sleep(1.0 / 60.0)
            except Exception as exc:
                self._emit("reconnecting", f"Stream interrupted ({exc}). Reconnecting...")
            finally:
                self.connected = False
                try:
                    sock.close()
                except Exception:
                    pass
                self._sock = None


def run_cli_remote(url: str, pin: str = "") -> int:
    print("Bowser Companion v2 - Native Remote Controller Client")
    print(f"Target: {url}")
    client = RemoteClient(url, pin=pin, on_status=lambda st, msg: print(f"[{st.upper()}] {msg}", flush=True))
    client.start()
    try:
        while True:
            time.sleep(0.5)
    except KeyboardInterrupt:
        client.stop()
        return 0
