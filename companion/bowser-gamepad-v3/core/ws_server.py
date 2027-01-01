"""Ultra-low-latency pure-Python RFC 6455 WebSocket + HTTP/HTTPS server on the same port.

Features:
- TCP_NODELAY + SO_KEEPALIVE on every socket
- Instant state push over WebSocket (up to 60Hz when live, throttled cleanly when idle)
- 12-byte binary WebSocket pad frames (magic 'BP', btn, sx, sy, cx, cy, tl, tr, flags, js_mask)
- Instant rumble push frames to remote browsers & native Remote Clients
- Optional 4-digit Room PIN authentication (localhost bypasses automatically)
- 100% compatibility with all v1 HTTP REST endpoints (/api/state, /api/cmd, /api/pad, etc.)
"""
import base64
import hashlib
import json
import mimetypes
import os
import socket
import ssl
import struct
import subprocess
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlsplit

from .config import ConfigStore
from .controllers import pad_test
from .protocol import CMD, MG_BYNO, REQUESTS
from .qr_gen import qr_to_svg
from .telemetry import load_board_manifest
from .tunnel import lan_ips

from .paths import get_bundle_root, get_resource_dir, get_writable_data_dir

ROOT_DIR = get_bundle_root()
DATA_DIR = get_writable_data_dir()
WEB_DIR = get_resource_dir("web")
ASSETS_DIR = get_resource_dir("assets")

WS_GUID = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"
BIN_PAD_STRUCT = struct.Struct(">2sHbbbbBBBB")  # 12 bytes total!
assert BIN_PAD_STRUCT.size == 12


def ws_make_frame(opcode: int, payload: bytes) -> bytes:
    """Build an unmasked server->client RFC 6455 frame."""
    n = len(payload)
    first = 0x80 | (opcode & 0x0F)
    if n < 126:
        hdr = struct.pack("!BB", first, n)
    elif n < 65536:
        hdr = struct.pack("!BBH", first, 126, n)
    else:
        hdr = struct.pack("!BBQ", first, 127, n)
    return hdr + payload


def ws_recv_exact(sock: socket.socket, n: int) -> bytes:
    buf = bytearray()
    while len(buf) < n:
        chunk = sock.recv(n - len(buf))
        if not chunk:
            raise ConnectionError("WebSocket closed")
        buf.extend(chunk)
    return bytes(buf)


def ws_read_frame(sock: socket.socket):
    """Read a single RFC 6455 frame -> (opcode, payload_bytes)."""
    b1, b2 = ws_recv_exact(sock, 2)
    opcode = b1 & 0x0F
    masked = bool(b2 & 0x80)
    length = b2 & 0x7F
    if length == 126:
        length = struct.unpack("!H", ws_recv_exact(sock, 2))[0]
    elif length == 127:
        length = struct.unpack("!Q", ws_recv_exact(sock, 8))[0]
    if length > 2 * 1024 * 1024:
        raise ValueError("WS frame too large")
    mask_key = ws_recv_exact(sock, 4) if masked else None
    payload = ws_recv_exact(sock, length) if length else b""
    if masked and payload:
        payload = bytes(b ^ mask_key[i & 3] for i, b in enumerate(payload))
    return opcode, payload


class WSClient:
    """One connected WebSocket client (browser GamePad or native Remote Client)."""

    def __init__(self, sock: socket.socket, page_id: str, remote: bool, who: str, role: str = "browser"):
        self.sock = sock
        self.page_id = page_id
        self.remote = remote
        self.who = who
        self.role = role
        self.send_lock = threading.Lock()
        self.alive = True
        self.connected_at = time.time()

    def send_text(self, text: str) -> bool:
        if not self.alive:
            return False
        frame = ws_make_frame(0x1, text.encode("utf-8"))
        try:
            with self.send_lock:
                self.sock.sendall(frame)
            return True
        except Exception:
            self.alive = False
            return False

    def send_json(self, obj: dict) -> bool:
        return self.send_text(json.dumps(obj, separators=(",", ":")))

    def send_pong(self, payload: bytes = b"") -> None:
        if not self.alive:
            return
        try:
            with self.send_lock:
                self.sock.sendall(ws_make_frame(0xA, payload[:125]))
        except Exception:
            self.alive = False

    def close(self):
        if not self.alive:
            return
        self.alive = False
        try:
            with self.send_lock:
                self.sock.sendall(ws_make_frame(0x8, b""))
        except Exception:
            pass
        try:
            self.sock.close()
        except Exception:
            pass


class StateHub:
    """Watches the active Game instance and pushes instant JSON state diffs & rumble pulses over WS."""

    def __init__(self, game_getter, config: ConfigStore):
        self._game_getter = game_getter
        self.config = config
        self.clients_lock = threading.Lock()
        self.clients = set()
        self.last_json_local = ""
        self.last_json_remote = ""
        self.last_state = None
        self._running = True
        self._thread = threading.Thread(target=self._push_loop, daemon=True, name="ws-state-hub")
        self._thread.start()

    def stop(self):
        self._running = False
        with self.clients_lock:
            for c in list(self.clients):
                c.close()
            self.clients.clear()

    def register(self, client: WSClient):
        with self.clients_lock:
            self.clients.add(client)
        # Immediately send current state
        st = self.last_state
        if st is None:
            try:
                g = self._game_getter()
                if g:
                    st = g.state()
            except Exception:
                st = None
        if st is not None:
            payload = self._sanitize_for_client(st, client.remote)
            client.send_json({"type": "state", "data": payload})

    def unregister(self, client: WSClient):
        with self.clients_lock:
            self.clients.discard(client)

    def client_count(self) -> int:
        with self.clients_lock:
            return len(self.clients)

    def broadcast_rumble(self, kind: str, strong: float, weak: float, duration_ms: int):
        msg = json.dumps(
            {"type": "rumble", "kind": kind, "strong": round(strong, 2), "weak": round(weak, 2), "duration": int(duration_ms)},
            separators=(",", ":"),
        )
        self._broadcast_raw(msg)

    def _broadcast_raw(self, text: str):
        with self.clients_lock:
            targets = list(self.clients)
        dead = []
        for c in targets:
            if not c.send_text(text):
                dead.append(c)
        if dead:
            with self.clients_lock:
                for c in dead:
                    self.clients.discard(c)

    @staticmethod
    def _sanitize_for_client(st: dict, is_remote: bool) -> dict:
        if not is_remote:
            return st
        if isinstance(st.get("bowser_pad"), dict) and st["bowser_pad"].get("direct"):
            st2 = dict(st)
            st2["bowser_pad"] = dict(st["bowser_pad"])
            d = dict(st["bowser_pad"]["direct"])
            d.update({
                "path": None, "claimed": False, "how": "", "name": "", "lost": "",
                "remote": True, "error": "this page sends its own controller",
            })
            st2["bowser_pad"]["direct"] = d
            return st2
        return st

    def _push_loop(self):
        last_push_at = 0.0
        last_tele_frame = None
        while self._running:
            g = self._game_getter()
            if g is None:
                time.sleep(0.1)
                continue
            with self.clients_lock:
                has_clients = bool(self.clients)
            try:
                st = g.state()
                self.last_state = st
            except Exception:
                time.sleep(0.1)
                continue

            live_mode = bool(
                st.get("pad_live")
                or (st.get("bowser_pad") or {}).get("lent_port")
                or st.get("phase") in ("mg_live", "mg_cannon", "mg_bomb", "mg_wait", "moving")
                or st.get("btl1_live")
                or st.get("mock")
            )
            if has_clients:
                # Strip volatile frame & live telemetry when checking if board/command state changed
                st_cmp = dict(st)
                st_cmp.pop("frame", None)
                st_cmp.pop("telemetry", None)
                sig = json.dumps(st_cmp, separators=(",", ":"))
                now = time.time()
                should_push = (sig != self.last_json_local) or (now - last_push_at >= 2.0)
                if should_push:
                    self.last_json_local = sig
                    last_push_at = now
                    msg_local = json.dumps({"type": "state", "data": st}, separators=(",", ":"))
                    msg_remote = json.dumps({"type": "state", "data": self._sanitize_for_client(st, True)}, separators=(",", ":"))
                    with self.clients_lock:
                        targets = list(self.clients)
                    dead = []
                    for c in targets:
                        if c.role == "remote":
                            continue
                        if not c.send_text(msg_remote if c.remote else msg_local):
                            dead.append(c)
                    if dead:
                        with self.clients_lock:
                            for c in dead:
                                self.clients.discard(c)
                    tele = st.get("telemetry")
                    if tele is not None:
                        last_tele_frame = tele.get("frame")
                else:
                    # Lightweight 30-60Hz telemetry push when only 3D entity positions/animations moved!
                    tele = st.get("telemetry")
                    if tele is not None and tele.get("frame") != last_tele_frame:
                        last_tele_frame = tele.get("frame")
                        tmsg = json.dumps({"type": "telemetry", "data": tele}, separators=(",", ":"))
                        with self.clients_lock:
                            targets = list(self.clients)
                        dead = []
                        for c in targets:
                            if c.role == "remote":
                                continue
                            if not c.send_text(tmsg):
                                dead.append(c)
                        if dead:
                            with self.clients_lock:
                                for c in dead:
                                    self.clients.discard(c)
            time.sleep((1.0 / 45.0) if (has_clients and live_mode) else 0.05 if has_clients else 0.2)


class Handler(BaseHTTPRequestHandler):
    game = None
    config = None
    hub = None
    protocol_version = "HTTP/1.1"
    timeout = 30
    LOOPBACK = ("127.0.0.1", "::1", "::ffff:127.0.0.1")

    def setup(self):
        super().setup()
        try:
            self.connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            self.connection.setsockopt(socket.SOL_SOCKET, socket.SO_KEEPALIVE, 1)
        except OSError:
            pass

    def log_message(self, fmt, *args):
        pass

    def _remote(self) -> bool:
        if self.headers.get("Cf-Connecting-Ip") or self.headers.get("X-Forwarded-For"):
            return True
        return self.client_address[0] not in self.LOOPBACK

    def _who(self) -> str:
        return self.headers.get("Cf-Connecting-Ip") or self.headers.get("X-Forwarded-For") or self.client_address[0]

    def _query(self) -> dict:
        return {k: v[0] for k, v in parse_qs(urlsplit(self.path).query).items() if v}

    def _cookie_pin(self) -> str:
        raw = self.headers.get("Cookie", "")
        for part in raw.split(";"):
            k, _, v = part.strip().partition("=")
            if k == "bowser_pin":
                return v.strip()
        return ""

    def _pin_ok(self) -> bool:
        cfg = self.config
        if cfg is None or not cfg.get("pin_enabled", False):
            return True
        if not self._remote():
            return True  # localhost bypasses PIN automatically
        expected = str(cfg.get("pin_code", "")).strip()
        if not expected:
            return True
        q = self._query()
        supplied = (
            q.get("pin")
            or self.headers.get("X-Bowser-Pin", "").strip()
            or self._cookie_pin()
        )
        return supplied == expected

    def _page(self, body=None) -> str:
        page = str((body or {}).get("page") or "")
        if not page:
            page = self._query().get("p", "")
        return page[:40] or self._who()

    def _remote_direct(self) -> dict:
        js = getattr(self.game, "js", None)
        st = dict(js.status()) if js else {}
        st.update({
            "path": None, "claimed": False, "how": "", "name": "", "lost": "",
            "remote": True, "error": "this page sends its own controller",
        })
        return st

    def _send(self, code: int, body, ctype: str = "application/json", extra_headers: dict = None):
        data = body if isinstance(body, bytes) else body.encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        if extra_headers:
            for k, v in extra_headers.items():
                self.send_header(k, v)
        self.end_headers()
        self.wfile.write(data)

    def _serve_file(self, base_dir: str, rel_path: str, cache_public: bool = False):
        safe = os.path.normpath(rel_path).lstrip(os.sep)
        full = os.path.abspath(os.path.join(base_dir, safe))
        if not full.startswith(os.path.abspath(base_dir)) or not os.path.isfile(full):
            return self._send(404, '{"error":"not found"}')
        ctype, _ = mimetypes.guess_type(full)
        if full.endswith(".js"):
            ctype = "application/javascript; charset=utf-8"
        elif full.endswith(".css"):
            ctype = "text/css; charset=utf-8"
        elif full.endswith(".html"):
            ctype = "text/html; charset=utf-8"
        elif full.endswith(".json"):
            ctype = "application/json; charset=utf-8"
        elif full.endswith(".bin"):
            ctype = "application/octet-stream"
        elif full.endswith(".glb"):
            ctype = "model/gltf-binary"
        elif full.endswith(".wav"):
            ctype = "audio/wav"
        elif not ctype:
            ctype = "application/octet-stream"
        with open(full, "rb") as f:
            data = f.read()
        total = len(data)
        rng = self.headers.get("Range")
        if rng and rng.startswith("bytes=") and total > 0:
            try:
                spec = rng[6:].split(",", 1)[0].strip()
                start_s, end_s = spec.split("-", 1)
                start = int(start_s) if start_s else 0
                end = int(end_s) if end_s else total - 1
                start = max(0, min(start, total - 1))
                end = max(start, min(end, total - 1))
                chunk = data[start:end + 1]
                return self._send(
                    206,
                    chunk,
                    ctype,
                    extra_headers={
                        "Accept-Ranges": "bytes",
                        "Content-Range": f"bytes {start}-{end}/{total}",
                    },
                )
            except Exception:
                pass
        hdrs = {"Accept-Ranges": "bytes"}
        if cache_public:
            hdrs["Cache-Control"] = "public, max-age=3600"
        self._send(200, data, ctype, extra_headers=hdrs)

    # -- WebSocket RFC 6455 Upgrade & Frame Loop -----------------------------
    def _handle_websocket(self):
        if not self._pin_ok():
            return self._send(401, '{"error":"pin_required"}')
        key = self.headers.get("Sec-WebSocket-Key", "").strip()
        if not key:
            return self._send(400, '{"error":"missing Sec-WebSocket-Key"}')
        accept = base64.b64encode(hashlib.sha1((key + WS_GUID).encode("ascii")).digest()).decode("ascii")
        resp = (
            "HTTP/1.1 101 Switching Protocols\r\n"
            "Upgrade: websocket\r\n"
            "Connection: Upgrade\r\n"
            f"Sec-WebSocket-Accept: {accept}\r\n\r\n"
        )
        self.connection.sendall(resp.encode("ascii"))
        self.connection.settimeout(None)

        q = self._query()
        page_id = q.get("p") or self._who()
        role = q.get("role", "browser")
        remote = self._remote()
        who = self._who()
        client = WSClient(self.connection, page_id, remote, who, role=role)
        if self.hub:
            self.hub.register(client)
        self.game.pages.seen(page_id, remote)

        try:
            while client.alive:
                opcode, payload = ws_read_frame(self.connection)
                if opcode == 0x8:  # Close
                    break
                elif opcode == 0x9:  # Ping
                    client.send_pong(payload)
                elif opcode == 0x2:  # Binary pad frame (12 bytes!)
                    self._handle_ws_binary_pad(payload, client)
                elif opcode == 0x1:  # Text JSON command
                    self._handle_ws_text(payload.decode("utf-8", "replace"), client)
        except Exception:
            pass
        finally:
            if self.hub:
                self.hub.unregister(client)
            self.game.pages.bye(page_id)
            ppad = getattr(self.game, "ppad", None)
            if ppad is not None and ppad.page == page_id:
                ppad.at = 0.0
            client.close()
            self.close_connection = True

    def _handle_ws_binary_pad(self, payload: bytes, client: WSClient):
        if len(payload) != 12:
            return
        magic, btn, sx, sy, cx, cy, tl, tr, flags, js_mask = BIN_PAD_STRUCT.unpack(payload)
        if magic != b"BP":
            return
        picked = bool(flags & 1)
        is_native_remote = bool(flags & 2) or client.role == "remote"
        is_overlay = bool(flags & 4)

        if is_overlay:
            self.game.set_overlay(btn)
            return

        if is_native_remote:
            rpad = getattr(self.game, "rpad", None)
            if rpad is not None:
                rpad.update_binary(btn, sx, sy, cx, cy, tl, tr, js_mask, client.who)
                self.game.pages.stream(client.page_id, True)
            else:
                self.game.pad(btn, sx, sy, tl, tr, cx, cy)
            return

        ppad = getattr(self.game, "ppad", None)
        if ppad is not None and client.remote:
            ppad.update_binary(btn, sx, sy, cx, cy, tl, tr, client.page_id, client.who, js_mask=js_mask)
            self.game.pages.stream(client.page_id, True)
            self.game.remote_pad_at = time.time()
            return

        if ppad is not None and ppad.fresh():
            return
        if picked:
            self.game.pages.stream(client.page_id, client.remote)
        self.game.pad(btn, sx, sy, tl, tr, cx, cy)

    def _handle_ws_text(self, text: str, client: WSClient):
        try:
            msg = json.loads(text)
        except Exception:
            return
        mtype = msg.get("type")
        if mtype == "ping":
            client.send_json({"type": "pong", "t": msg.get("t", 0)})
            self.game.pages.seen(client.page_id, client.remote)
        elif mtype == "cmd":
            cname = msg.get("cmd") or msg.get("name")
            req_id = msg.get("id")
            if cname in REQUESTS:
                ok = self.game.request(cname)
                client.send_json({"type": "cmd_result", "id": req_id, "ok": ok})
            elif cname in CMD:
                arg0 = int(msg.get("arg0", 0))
                arg1 = max(-32768, min(32767, int(msg.get("arg1", 0))))
                if cname == "mg_pick" and arg0 >= 256:
                    arg0, arg1 = MG_BYNO, arg0
                arg0 = max(0, min(255, arg0))
                ok = self.game.command(cname, arg0, arg1)
                client.send_json({"type": "cmd_result", "id": req_id, "ok": ok, "why": "" if ok else getattr(self.game, "why", "")})
            else:
                client.send_json({"type": "cmd_result", "id": req_id, "ok": False, "why": "Unknown command"})
        elif mtype == "direct":
            js = getattr(self.game, "js", None)
            self.game.pages.hint(client.page_id, client.remote, bool(msg.get("hint")), bool(msg.get("seen")) or client.remote)
            if js is not None and not client.remote:
                js.set(msg.get("choice"), msg.get("hint"), msg.get("swap_xy"), msg.get("hold"), msg.get("seen"))
                if msg.get("claim"):
                    js.claim(msg.get("dev_id"))
        elif mtype == "padport":
            self.game.pad_cfg.set(int(msg.get("port", 0)), msg.get("inject", False))
        elif mtype == "overlay":
            self.game.set_overlay(int(msg.get("btn", 0)))
        elif mtype == "claim" and not client.remote:
            js = getattr(self.game, "js", None)
            if js:
                js.claim(msg.get("dev_id"))
        elif mtype == "unclaim" and not client.remote:
            js = getattr(self.game, "js", None)
            if js:
                js.unclaim()
        elif mtype == "profile" and not client.remote:
            js = getattr(self.game, "js", None)
            if js and msg.get("dev_id"):
                js.set_device_profile(msg["dev_id"], msg.get("preset"), msg.get("remap"), msg.get("deadzone"), msg.get("swap_xy"))
        elif mtype == "rumble_test":
            if hasattr(self.game, "trigger_rumble"):
                self.game.trigger_rumble("test")

    # -- HTTP GET / POST -----------------------------------------------------
    def do_GET(self):
        path = urlsplit(self.path).path
        if path == "/ws" and self.headers.get("Upgrade", "").lower() == "websocket":
            return self._handle_websocket()

        # Public static UI & assets
        if path in ("/", "/index.html"):
            return self._serve_file(WEB_DIR, "index.html")
        if path in ("/styles.css", "/app.js", "/minigames.js", "/gp3d.js", "/live3d.js"):
            return self._serve_file(WEB_DIR, path.lstrip("/"))
        if path.startswith("/assets/"):
            rel = path[len("/assets/"):]
            is_board_asset = rel.startswith("boards/") or rel.startswith("portraits/") or rel.startswith("models/")
            return self._serve_file(ASSETS_DIR, rel, cache_public=is_board_asset)
        if path == "/api/boards":
            return self._send(200, json.dumps(load_board_manifest()))
        if path == "/api/auth":
            return self._send(200, json.dumps({
                "ok": self._pin_ok(),
                "pin_required": bool(self.config and self.config.get("pin_enabled", False) and self._remote()),
                "remote": self._remote(),
            }))
        if path == "/api/qr.svg":
            url = self._query().get("u", "")
            if not url:
                return self._send(400, '{"error":"missing u"}')
            return self._send(200, qr_to_svg(url), "image/svg+xml; charset=utf-8")

        if not self._pin_ok():
            return self._send(401, '{"error":"pin_required","ok":false}')

        if path == "/api/devices":
            js = getattr(self.game, "js", None)
            if self._remote():
                return self._send(200, json.dumps({"devices": [], "direct": self._remote_direct()}))
            return self._send(200, json.dumps({
                "devices": js.devices() if js else [],
                "direct": js.status() if js else None,
            }))
        if path == "/api/padtest":
            return self._send(200, json.dumps(pad_test(self.game, self._remote())))
        if path == "/api/state":
            self.game.pages.seen(self._page(), self._remote())
            st = self.game.state()
            st = StateHub._sanitize_for_client(st, self._remote())
            return self._send(200, json.dumps(st))
        if path == "/api/config":
            cfg = self.config
            return self._send(200, json.dumps({
                "theme": cfg.get("theme", "sgi") if cfg else "sgi",
                "audio_volume": cfg.get("audio_volume", 0.75) if cfg else 0.75,
                "audio_muted": cfg.get("audio_muted", False) if cfg else False,
                "rumble_enabled": cfg.get("rumble_enabled", True) if cfg else True,
            }))
        self._send(404, '{"error":"not found"}')

    def do_POST(self):
        path = urlsplit(self.path).path
        try:
            length = int(self.headers.get("Content-Length", "0"))
            raw = self.rfile.read(length) if length > 0 else b"{}"
            body = json.loads(raw or b"{}")
        except Exception as exc:
            return self._send(400, json.dumps({"error": str(exc)}))

        if path == "/api/auth":
            pin = str(body.get("pin", "")).strip()
            expected = str(self.config.get("pin_code", "")).strip() if self.config else ""
            ok = (not self.config) or (not self.config.get("pin_enabled", False)) or (not self._remote()) or (pin == expected)
            hdrs = {"Set-Cookie": f"bowser_pin={pin}; Path=/; SameSite=Lax"} if ok and pin else None
            return self._send(200 if ok else 401, json.dumps({"ok": ok}), extra_headers=hdrs)

        if not self._pin_ok():
            return self._send(401, '{"error":"pin_required","ok":false}')

        try:
            if path == "/api/config":
                if self.config and not self._remote():
                    for k in ("theme", "view_mode", "camera_mode", "practice_board", "audio_volume", "audio_muted", "rumble_enabled"):
                        if k in body:
                            self.config.set(k, body[k])
                return self._send(200, '{"ok":true}')
            if path == "/api/practice_board":
                bid = str(body.get("board_id", "")).strip()
                if hasattr(self.game, "switch_board") and bid:
                    ok = self.game.switch_board(bid)
                    if ok and self.config:
                        self.config.set("practice_board", bid)
                    return self._send(200, json.dumps({"ok": ok, "board_id": bid}))
                return self._send(200, '{"ok":false,"why":"Not in Practice Mode"}')
            if path == "/api/padport":
                self.game.pad_cfg.set(int(body.get("port", 0)), body.get("inject", False))
                return self._send(200, json.dumps({"ok": True, "bowser_pad": self.game.pad_cfg.as_dict()}))
            pages = self.game.pages
            if path == "/api/bye":
                pages.bye(self._page(body))
                ppad = getattr(self.game, "ppad", None)
                if ppad is not None and ppad.page == self._page(body):
                    ppad.at = 0.0
                return self._send(200, '{"ok":true}')
            if path == "/api/claim":
                js = getattr(self.game, "js", None)
                if js is None or self._remote():
                    return self._send(200, '{"ok":false}')
                ok = js.claim(body.get("dev_id"))
                return self._send(200, json.dumps({"ok": ok, "direct": js.status(), "devices": js.devices()}))
            if path == "/api/unclaim":
                js = getattr(self.game, "js", None)
                if js is not None and not self._remote():
                    js.unclaim()
                return self._send(200, '{"ok":true}')
            if path == "/api/profile":
                js = getattr(self.game, "js", None)
                if js is None or self._remote():
                    return self._send(200, '{"ok":false}')
                prof = js.set_device_profile(
                    body.get("dev_id", ""), body.get("preset"), body.get("remap"),
                    body.get("deadzone"), body.get("swap_xy"),
                )
                return self._send(200, json.dumps({"ok": bool(prof), "profile": prof}))
            if path == "/api/rumble":
                host_ok = False
                if hasattr(self.game, "trigger_rumble"):
                    host_ok = bool(self.game.trigger_rumble(body.get("kind", "test"), allow_host=not self._remote()))
                return self._send(200, json.dumps({"ok": True, "host_rumbled": host_ok}))
            if path == "/api/direct":
                js = getattr(self.game, "js", None)
                pages.hint(self._page(body), self._remote(), bool(body.get("hint")), bool(body.get("seen")) or self._remote())
                if js is None:
                    return self._send(200, '{"ok":false}')
                if self._remote():
                    return self._send(200, json.dumps({"ok": True, "direct": self._remote_direct(), "devices": []}))
                js.set(body.get("choice"), body.get("hint"), body.get("swap_xy"), body.get("hold"), body.get("seen"))
                if body.get("claim"):
                    js.claim(body.get("dev_id"))
                return self._send(200, json.dumps({"ok": True, "direct": js.status(), "devices": js.devices()}))
            if path == "/api/rpad":
                rpad = getattr(self.game, "rpad", None)
                if rpad is not None:
                    rpad.update(body, self._who())
                    pages.stream("sender", True)
                    return self._send(200, '{"ok":true}')
                ok = self.game.pad(body.get("btn", 0), body.get("x", 0), body.get("y", 0), body.get("l", 0), body.get("r", 0))
                return self._send(200, '{"ok":true}' if ok else '{"ok":false}')
            if path == "/api/pad":
                if "overlay" in body:
                    return self._send(200, json.dumps({"ok": self.game.set_overlay(body.get("overlay") or 0)}))
                ppad = getattr(self.game, "ppad", None)
                if ppad is not None and self._remote():
                    ppad.update(body, self._who())
                    ppad.page = self._page(body)
                    pages.stream(ppad.page, True)
                    self.game.remote_pad_at = time.time()
                    return self._send(200, '{"ok":true}')
                if ppad is not None and ppad.fresh():
                    return self._send(200, '{"ok":true}')
                if body.get("picked"):
                    pages.stream(self._page(body), self._remote())
                ok = self.game.pad(
                    body.get("btn", 0), body.get("x", 0), body.get("y", 0),
                    body.get("l", 0), body.get("r", 0), body.get("sx", 0), body.get("sy", 0),
                )
                return self._send(200, '{"ok":true}' if ok else '{"ok":false}')
            if path == "/api/log":
                print("APP ERROR:", str(body.get("text", ""))[:500], flush=True)
                return self._send(200, '{"ok":true}')
            if path != "/api/cmd":
                return self._send(404, '{"error":"not found"}')
            name = body.get("type")
            if name in REQUESTS:
                return self._send(200, json.dumps({"ok": self.game.request(name)}))
            if name not in CMD:
                return self._send(400, '{"error":"unknown command"}')
            arg0 = int(body.get("arg0", 0))
            arg1 = max(-32768, min(32767, int(body.get("arg1", 0))))
            if name == "mg_pick" and arg0 >= 256:
                arg0, arg1 = MG_BYNO, arg0
            arg0 = max(0, min(255, arg0))
            ok = self.game.command(name, arg0, arg1)
            self._send(200, json.dumps({"ok": ok} if ok else {"ok": False, "why": getattr(self.game, "why", "")}))
        except (ValueError, KeyError, TypeError) as exc:
            self._send(400, json.dumps({"error": str(exc)}))


class QuietServer(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = True

    def handle_error(self, request, client_address):
        import sys
        if isinstance(sys.exc_info()[1], (ConnectionError, TimeoutError, ssl.SSLError, OSError)):
            return
        super().handle_error(request, client_address)


def start_https_server(host: str, port: int, handler_cls=Handler) -> int:
    """Optional self-signed HTTPS+WSS server on port+1 for iPad/iPhone Safari Gamepad API."""
    cert = os.path.join(DATA_DIR, "bowser-cert.pem")
    key = os.path.join(DATA_DIR, "bowser-key.pem")
    try:
        if not (os.path.exists(cert) and os.path.exists(key)):
            san = "subjectAltName=DNS:localhost,IP:127.0.0.1" + "".join(",IP:%s" % ip for ip in lan_ips())
            subprocess.run(
                [
                    "openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes",
                    "-keyout", key, "-out", cert, "-days", "3650",
                    "-subj", "/CN=Bowser Companion v2", "-addext", san,
                ],
                check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=45,
            )
        ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        ctx.load_cert_chain(cert, key)
        srv = QuietServer((host, port), handler_cls)
        srv.socket = ctx.wrap_socket(srv.socket, server_side=True, do_handshake_on_connect=False)
        threading.Thread(target=srv.serve_forever, daemon=True, name="https-server").start()
        return port
    except Exception:
        return 0
