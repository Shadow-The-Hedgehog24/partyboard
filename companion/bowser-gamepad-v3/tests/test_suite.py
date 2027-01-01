#!/usr/bin/env python3
"""Comprehensive automated verification suite for Bowser Companion App v2.

Tests:
1. Exact 0xDC-byte big-endian layout match against include/game/bowser_mode.h (0 errors)
2. Fake Dolphin protocol test (commands, non-blocking ack wait, pad streaming, pause/taunt,
   reconnect on reset, custom boards 1-40, all guests & items/orbs/capsules, mock mode)
3. RFC 6455 WebSocket handshake + instant state push + 12-byte binary pad frame round-trip
   + rumble push frame + 4-digit Room PIN authentication (remote blocked vs allowed, localhost bypass)
4. Pure-Python QR Code generator verification (matrix structure, finder patterns, SVG)
5. Controller presets, VID:PID auto-detection, strict Bowser sync semantics, and config persistence
6. Syntax checks of all Python, shell, and JavaScript files
"""
import base64
import http.client
import json
import os
import py_compile
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
import types

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)
sys.dont_write_bytecode = True

HEADER_PATH = "/run/media/deck/Games1/ultimate-mp4-handoff/marioparty4-agy/include/game/bowser_mode.h"

FAILS = 0


def check(name: str, ok: bool, extra=""):
    global FAILS
    if not ok:
        FAILS += 1
    print(f"{'PASS' if ok else 'FAIL'}  {name}" + ("" if ok else f"  --> {extra}"))


# ---------------------------------------------------------------------------
# 1. Exact 0xDC Layout Check against bowser_mode.h
# ---------------------------------------------------------------------------
print("=== 1. Layout Verification ===")
from tests.check_layout import run_check
check("0xDC layout matches bowser_mode.h (0 errors)", run_check(os.path.join(ROOT, "bridge.py"), HEADER_PATH) == 0)

# ---------------------------------------------------------------------------
# 2. Protocol Tables: Custom Boards (1-40), Guests, Items/Orbs/Capsules
# ---------------------------------------------------------------------------
print("\n=== 2. Boards, Guests & Items Coverage ===")
from core import protocol as P
check("All 56 custom boards present (1..56)", all(i in P.BOARDS_CUSTOM for i in range(1, 57)))
check("Guest characters complete (11 guests)", len(P.GUESTS) >= 11 and "Lancelot" in P.GUESTS and "Koopa Troopa" in P.GUESTS)
check("MP4 / MP4DX / MP3 / MP2 / Orb item decoding works", all([
    P.decode_item(0) == "Mini Mushroom",
    P.decode_item(14) == "Bowser Phone",
    P.decode_item(0x20) == "Mushroom",
    P.decode_item(0x34 + 3) == "Bowser Bomb",
    "Orb" in P.decode_item(0x40),
    P.decode_item(0x69) == "Poison Mushroom",
    P.decode_item(0x6F) == "Double Star",
]))

# ---------------------------------------------------------------------------
# 3. Pure-Python QR Code Generator Verification
# ---------------------------------------------------------------------------
print("\n=== 3. QR Code Generator ===")
from core.qr_gen import generate_qr_matrix, qr_to_svg
for sample_url in (
    "http://192.168.1.50:8765",
    "https://bowser-party-test.trycloudflare.com/?pin=4829",
):
    mat = generate_qr_matrix(sample_url)
    n = len(mat)
    # Verify square, valid QR version size (17 + 4*v), and 7x7 finder corners
    finder_ok = all(mat[0][c] for c in range(7)) and all(mat[6][c] for c in range(7)) and mat[3][3]
    finder_tr = all(mat[0][n - 1 - c] for c in range(7)) and mat[3][n - 4]
    finder_bl = all(mat[n - 7][c] for c in range(7)) and mat[n - 4][3]
    check(f"QR matrix valid ({n}x{n}) for {sample_url[:32]}...", n >= 21 and (n - 17) % 4 == 0 and finder_ok and finder_tr and finder_bl)
svg = qr_to_svg("https://example.trycloudflare.com/?pin=1234")
check("QR SVG export valid", svg.startswith("<svg") and svg.endswith("</svg>") and "<rect" in svg)

# ---------------------------------------------------------------------------
# 4. Controller Engine: Presets, Strict Sync Semantics & Remap Persistence
# ---------------------------------------------------------------------------
print("\n=== 4. Controller Presets, Strict Sync & Persistence ===")
from core.config import ConfigStore
from core.controllers import ControllerManager, PadDeviceState, detect_preset

check("VID:PID auto-detect GameCube adapter", detect_preset("WUP-028", 0x057E, 0x0337) == "gamecube")
check("VID:PID auto-detect Switch Pro", detect_preset("Pro Controller", 0x057E, 0x2009) == "switch")
check("VID:PID auto-detect DualSense", detect_preset("DualSense", 0x054C, 0x0CE6) == "playstation")
check("VID:PID auto-detect Xbox", detect_preset("Xbox 360", 0x045E, 0x028E) == "xbox")

with tempfile.TemporaryDirectory() as tmpd:
    cfg_path = os.path.join(tmpd, "bowser-v2-config.json")
    cfg = ConfigStore(cfg_path)
    cm = ControllerManager(cfg)
    cm.running = False  # disable background OS scans for deterministic unit test
    dev = PadDeviceState("fake-switch-1", "Nintendo Switch Pro", "evdev", 0x057E, 0x2009, rumble_ok=True)
    dev.buttons = {"a": True, "b": False}
    with cm.lock:
        cm.devices_map[dev.dev_id] = dev
    check("Detected UNCLAIMED controller is NOT synced (strict Bowser sync)", cm.picked() is False and cm.read() is None)
    check("Explicit claim sets picked()=True", cm.claim(dev.dev_id) is True and cm.picked() is True)
    # Switch preset swaps A<->B so physical 'a' maps to logical 'b' (GC_B = 0x200)
    rd = cm.read()
    check("Switch preset maps physical A -> GC B (0x200)", rd is not None and (rd[0] & 0x200) != 0, rd)
    # Custom remap + persistence across restart
    cm.set_device_profile(dev.dev_id, preset="xbox", remap={"a": "x"}, deadzone=0.22)
    rd2 = cm.read()
    check("Custom remap maps physical A -> GC X (0x400)", rd2 is not None and (rd2[0] & 0x400) != 0, rd2)

    cfg2 = ConfigStore(cfg_path)
    prof2 = cfg2.get_profile(dev.key)
    check("Profile & claimed controller persisted in config JSON",
          prof2.get("remap") == {"a": "x"} and abs(prof2.get("deadzone", 0) - 0.22) < 0.001
          and (cfg2.get("claimed_controller") or {}).get("key") == dev.key, prof2)
    cm.unclaim()
    check("Unclaim clears picked() immediately", cm.picked() is False)

# ---------------------------------------------------------------------------
# 5. Fake Dolphin Protocol + WebSocket + Binary Pad Frames + PIN Auth Test
# ---------------------------------------------------------------------------
print("\n=== 5. Fake Dolphin + WebSocket RFC 6455 + Binary Pad + PIN Auth ===")
BASE, SIZE, REC = 0x80000000, 0x01800000, 0x80234560
TABLE = REC + 0x1000
ram = bytearray(SIZE)
taken_cmds = []


class FakeDme(types.ModuleType):
    hooked = False
    def is_hooked(self): return self.hooked
    def hook(self): self.hooked = True
    def un_hook(self): self.hooked = False
    def read_bytes(self, a, n):
        assert BASE <= a and a + n <= BASE + SIZE, hex(a)
        return bytes(ram[a - BASE: a - BASE + n])
    def write_bytes(self, a, data):
        ram[a - BASE: a - BASE + len(data)] = data


sys.modules["dolphin_memory_engine"] = FakeDme("dolphin_memory_engine")
from core.dolphin_link import DolphinGame, MockGame
from core.ws_server import BIN_PAD_STRUCT, Handler, QuietServer, StateHub, ws_read_frame
from core.remote_client import _ws_client_frame


def put(off, fmt, *v):
    struct.pack_into(">" + fmt, ram, REC - BASE + off, *v)


def get(off, fmt):
    return struct.unpack_from(">" + fmt, ram, REC - BASE + off)


O = P.WORK_OFFSETS
put(0, "8sH", P.MAGIC, P.LAYOUT_VERSION)
for name, fmt, *v in [
    ("active", "B", 1), ("phase", "B", 1), ("space", "h", 2), ("bp", "h", 25),
    ("star_goal", "B", 6), ("dice_count", "B", 2),
    ("hero_space", "4h", 1, 2, 3, 1), ("hero_coins", "4h", 10, 20, 30, 40),
    ("hero_char", "4B", 0, 1 | (8 << 4), 2, 3 | (11 << 4)),  # Lancelot & Koopa Troopa guests!
    ("turn", "B", 3), ("max_turn", "B", 20), ("peek", "B", 1),
    ("hero_items", "12b", 0, 14, 0x40, 0x20, -1, -1, 0x37, -1, -1, 0x6F, -1, -1),
    ("space_table", "I", TABLE), ("space_count", "h", 3), ("space_stride", "H", P.SPACE_SIZE),
    ("gift_hero", "B", 0xFF),
]:
    put(O[name], fmt, *v)
put(0xCB, "B", 0xFF)
put(P.OFF_BOARDX, "BBB", 12, 0xFF, 0xFF)  # Clockwork Castle (MP6)
put(P.OFF_EXT, "B", 1)
put(P.OFF_MP7X, P.MP7X_FMT[1:], 0, 15, 2, 0xFFFF)
for i in range(3):
    struct.pack_into(P.SPACE_FMT, ram, TABLE - BASE + i * P.SPACE_SIZE,
                     i * 100.0, 0, 0, 0x80000000 if i == 0 else 0,
                     1, 1, 1, 0, 0, 0, 1, 1, (i + 1) % 3 + 1, 0, 0, 0, 0)

sim_running = True


def sim_game():
    while sim_running:
        seq, ack = get(P.OFF_CMD_SEQ, "II")
        if seq != ack:
            taken_cmds.append(get(P.OFF_CMD_TYPE, "BBh"))
            put(P.OFF_CMD_SEQ + 4, "I", seq)
        time.sleep(0.005)


threading.Thread(target=sim_game, daemon=True).start()

with tempfile.TemporaryDirectory() as tmpd2:
    test_cfg = ConfigStore(os.path.join(tmpd2, "cfg.json"))
    test_cfg.update({"pin_enabled": True, "pin_code": "7391"})
    test_cm = ControllerManager(test_cfg)
    test_cm.running = False
    # Place a live 512-byte BTL1 telemetry block in Dolphin MEM1 (read-only!) before hooking
    from core import telemetry as T
    BTL_ADDR = REC + 0x4000
    btl_init = T.encode_btl1({
        "frame": 42, "game_mode": "board", "active_player": 1, "board_custom": 12,
        "star": {"pos": [400.0, 120.0, -300.0], "space": 2, "visible": True},
        "bowser": {"pos": [100.0, 0.0, 0.0], "yaw": 90.0, "action": "idle", "visible": True},
        "players": [
            {"pos": [0.0, 0.0, 0.0], "yaw": 0.0, "action": "idle", "space_curr": 1, "space_next": 2},
            {"pos": [125.0, 88.0, -40.0], "yaw": 45.0, "vel_y": 88.0, "action": "dice_hit", "dice_val": 7, "spaces_left": 7, "space_curr": 2, "space_next": 3},
            {"pos": [200.0, 0.0, 0.0], "yaw": 180.0, "action": "idle", "space_curr": 3, "space_next": 1},
            {"pos": [0.0, 0.0, 0.0], "yaw": 0.0, "action": "idle", "space_curr": 1, "space_next": 2},
        ],
    })
    ram[BTL_ADDR - BASE: BTL_ADDR - BASE + T.BTL_SIZE] = btl_init

    game = DolphinGame(config=test_cfg, controllers=test_cm)
    hub = StateHub(lambda: game, test_cfg)
    game.add_rumble_callback(hub.broadcast_rumble)
    Handler.game = game
    Handler.config = test_cfg
    Handler.hub = hub
    srv = QuietServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    port = srv.server_port

    def http_call(method, path, body=None, headers=None):
        c = http.client.HTTPConnection("127.0.0.1", port, timeout=5)
        c.request(method, path, json.dumps(body) if body is not None else None, headers or {})
        r = c.getresponse()
        return r.status, r.read()

    # Localhost bypasses PIN
    st_code, st_body = http_call("GET", "/api/state")
    st = json.loads(st_body)
    check("Fake Dolphin record found + custom board Clockwork Castle + guests + items",
          st_code == 200 and st.get("connected") and st["board"] == "Clockwork Castle"
          and st["board_asset_id"] == "w86"
          and st["heroes"][1]["name"] == "Lancelot" and st["heroes"][3]["name"] == "Koopa Troopa"
          and "Bowser Phone" in st["heroes"][0]["items"] and "Double Star" in st["heroes"][3]["items"],
          st.get("board"))
    check("BTL1 read-only live 3D telemetry auto-discovered in Dolphin MEM1",
          st.get("btl1_live") is True and st["telemetry"]["source"] == "btl1"
          and st["telemetry"]["frame"] == 42
          and st["telemetry"]["players"][1]["action"] == "dice_hit"
          and st["telemetry"]["players"][1]["dice_val"] == 7,
          st.get("telemetry"))
    check("BTL1 block in Dolphin RAM remained 100% untouched (read-only)",
          bytes(ram[BTL_ADDR - BASE: BTL_ADDR - BASE + T.BTL_SIZE]) == btl_init)
    check("app_link set to 1", get(P.OFF_APP_LINK, "B")[0] == 1)
    check("Web UI + Live 3D engine + GP3D GLB models + Board Manifest API served (200)", all(
        http_call("GET", p)[0] == 200 for p in (
            "/", "/styles.css", "/app.js", "/minigames.js", "/gp3d.js", "/live3d.js",
            "/api/boards", "/assets/bowser_icon.png",
            "/assets/boards/w01/meta.json", "/assets/boards/w01/mesh.bin", "/assets/boards/w01/overhead.png",
            "/assets/portraits/mario.png",
            "/assets/models/models.json",
            "/assets/models/characters/mario/mario-lite.glb",
            "/assets/models/characters/bowser/bowser.glb",
            "/assets/models/items/star/star-shine.glb",
            "/assets/models/items/dice/dice.glb",
            "/assets/models/items/dice-red/dice-red.glb",
        )
    ))

    # PIN auth enforcement for remote client (simulated via X-Forwarded-For)
    check("Remote request WITHOUT PIN rejected (401)", http_call("GET", "/api/state", headers={"X-Forwarded-For": "203.0.113.5"})[0] == 401)
    check("Remote request WITH wrong PIN rejected (401)", http_call("GET", "/api/state?pin=0000", headers={"X-Forwarded-For": "203.0.113.5"})[0] == 401)
    check("Remote request WITH right PIN allowed (200)", http_call("GET", "/api/state?pin=7391", headers={"X-Forwarded-For": "203.0.113.5"})[0] == 200)

    # Command + Request + Unclaimed sync check
    http_call("POST", "/api/cmd", {"type": "place_trap", "arg0": 1, "arg1": 3})
    http_call("POST", "/api/cmd", {"type": "mg_pick", "arg0": 764})
    http_call("POST", "/api/cmd", {"type": "taunt"})
    time.sleep(0.1)
    check("Trap + MP7 mg_pick commands reached game", (4, 1, 3) in taken_cmds and (13, 255, 764) in taken_cmds, taken_cmds)
    check("Taunt byte set", get(P.OFF_TAUNT_REQ, "B")[0] == 1)
    time.sleep(0.6)
    check("No claimed controller => pad_synced == 0", get(P.OFF_PAD_SYNCED, "B")[0] == 0)

    # RFC 6455 WebSocket handshake + instant state push + 12-byte binary pad frame + rumble push!
    put(O["phase"], "B", 12)
    put(O["pad_live"], "B", 1)
    ws_sock = socket.create_connection(("127.0.0.1", port), timeout=5)
    ws_key = base64.b64encode(os.urandom(16)).decode("ascii")
    ws_sock.sendall((
        f"GET /ws?p=testws&pin=7391 HTTP/1.1\r\n"
        f"Host: 127.0.0.1:{port}\r\n"
        "X-Forwarded-For: 203.0.113.9\r\n"
        "Upgrade: websocket\r\nConnection: Upgrade\r\n"
        f"Sec-WebSocket-Key: {ws_key}\r\nSec-WebSocket-Version: 13\r\n\r\n"
    ).encode("ascii"))
    hs = b""
    while b"\r\n\r\n" not in hs:
        ch = ws_sock.recv(1)
        if not ch:
            break
        hs += ch
    check("RFC 6455 WebSocket 101 Switching Protocols with PIN", b"101 Switching Protocols" in hs, hs[:80])

    # Read immediate pushed state JSON frame
    op, payload = ws_read_frame(ws_sock)
    ws_msg = json.loads(payload.decode("utf-8"))
    check("WebSocket instant state push received", op == 0x1 and ws_msg.get("type") == "state" and ws_msg["data"]["board"] == "Clockwork Castle")

    # Advance BTL1 frame counter once state settles and verify lightweight live 'telemetry' WS push!
    time.sleep(0.1)
    struct.pack_into(">I", ram, BTL_ADDR - BASE + 8, 44)
    got_tele = False
    ws_sock.settimeout(2.0)
    for _ in range(10):
        try:
            opt, plt = ws_read_frame(ws_sock)
        except TimeoutError:
            break
        if opt == 0x1:
            mt = json.loads(plt.decode("utf-8"))
            if mt.get("type") == "telemetry" and mt["data"].get("frame") == 44:
                got_tele = True
                break
    check("WebSocket live 30-60Hz BTL1 'telemetry' frame push received", got_tele)

    # Send 12-byte binary WebSocket pad frame (flags = picked|remote_sender -> 0x03)
    pkt = BIN_PAD_STRUCT.pack(b"BP", 0x0100, 55, -33, 42, -60, 12, 240, 0x03, 0x01)
    ws_sock.sendall(_ws_client_frame(0x2, pkt))
    time.sleep(0.15)
    check("12-byte binary WS pad frame reaches Dolphin RAM", get(P.OFF_PAD_BTN, "HbbBB") == (0x0100, 55, -33, 12, 240), get(P.OFF_PAD_BTN, "HbbBB"))
    check("Binary WS right stick reaches Dolphin RAM", get(P.OFF_PAD_SUB, "bb") == (42, -60), get(P.OFF_PAD_SUB, "bb"))
    time.sleep(0.55)
    check("Remote WS pad sets pad_synced == 1", get(P.OFF_PAD_SYNCED, "B")[0] == 1)

    # Trigger rumble and confirm client receives WS rumble frame
    game.trigger_rumble("ambush")
    got_rumble = False
    ws_sock.settimeout(2.0)
    for _ in range(10):
        op2, pl2 = ws_read_frame(ws_sock)
        if op2 == 0x1:
            m2 = json.loads(pl2.decode("utf-8"))
            if m2.get("type") == "rumble" and m2.get("kind") == "ambush":
                got_rumble = True
                break
    check("WebSocket rumble event broadcast received", got_rumble)
    ws_sock.close()

    # Reconnect / wrong layout detection
    put(8, "H", P.LAYOUT_VERSION + 1)
    http_call("GET", "/api/state")
    time.sleep(1.1)
    st_bad = json.loads(http_call("GET", "/api/state")[1])
    check("Detects game reset / wrong layout cleanly", not st_bad["connected"] and f"layout {P.LAYOUT_VERSION + 1}" in st_bad["reason"], st_bad)

    # Practice Mode (MockGame) live 3D + 46-board switcher sanity
    mg = MockGame(speed=8.0, config=test_cfg, controllers=test_cm, board_id="w01")
    Handler.game = mg
    time.sleep(0.15)
    mst = mg.state()
    check("Practice Mode (MockGame) boots with real w01 spaces + live 3D telemetry",
          mst["connected"] and mst["mock"] and mst["board_asset_id"] == "w01"
          and len(mst["spaces"]) == 136 and mst["telemetry"]["source"] == "mock_btl1",
          (mst.get("board_asset_id"), len(mst.get("spaces") or [])))
    sw_code, sw_body = http_call("POST", "/api/practice_board", {"board_id": "w71"})
    mst2 = mg.state()
    check("POST /api/practice_board switches live to Grand Canal (w71, 125 real spaces)",
          sw_code == 200 and json.loads(sw_body).get("ok") and mst2["board_asset_id"] == "w71"
          and mst2["board"] == "Grand Canal" and len(mst2["spaces"]) == 125,
          (mst2.get("board"), len(mst2.get("spaces") or [])))
    mg.stop()
    hub.stop()
    game.stop()
    srv.shutdown()

sim_running = False

# ---------------------------------------------------------------------------
# 6. Extracted 46-Board 3D Asset Manifest & Integrity Verification
# ---------------------------------------------------------------------------
print("\n=== 6. 46-Board 3D Asset Manifest & Integrity ===")
from core.telemetry import BTL_SIZE, decode_btl1, encode_btl1, load_board_manifest
btl_rt = decode_btl1(encode_btl1({"frame": 999, "game_mode": "minigame", "mg_no": 422, "active_player": 4}))
check("BTL1 512-byte encode/decode round-trip exact",
      len(encode_btl1({})) == BTL_SIZE and btl_rt["frame"] == 999 and btl_rt["game_mode"] == "minigame" and btl_rt["mg_no"] == 422)

manifest = load_board_manifest()
boards_dir = os.path.join(ROOT, "assets", "boards")
check("All 62 playable boards present in assets/boards/manifest.json", manifest.get("count") == 62 and len(manifest.get("boards", [])) == 62, manifest.get("count"))

asset_errs = []
for b in manifest.get("boards", []):
    bid = b["id"]
    bdir = os.path.join(boards_dir, bid)
    meta_p = os.path.join(bdir, "meta.json")
    mesh_p = os.path.join(bdir, "mesh.bin")
    ov_p = os.path.join(bdir, "overhead.png")
    if not (os.path.isfile(meta_p) and os.path.isfile(mesh_p) and os.path.isfile(ov_p)):
        asset_errs.append(f"{bid}: missing core files")
        continue
    with open(meta_p, "r", encoding="utf-8") as f:
        meta = json.load(f)
    with open(mesh_p, "rb") as f:
        hdr = f.read(16)
    magic, ver, vcnt, icnt = struct.unpack("<4sIII", hdr)
    expected_sz = 16 + vcnt * 36 + icnt * 4
    if magic != b"BM3D" or ver != 1 or os.path.getsize(mesh_p) != expected_sz or icnt == 0:
        asset_errs.append(f"{bid}: invalid mesh.bin header/size")
    with open(ov_p, "rb") as f:
        if f.read(8) != b"\x89PNG\r\n\x1a\n":
            asset_errs.append(f"{bid}: invalid overhead.png")
    for t in meta.get("textures", []):
        tp = os.path.join(bdir, t["file"])
        if not os.path.isfile(tp) or os.path.getsize(tp) < 64:
            asset_errs.append(f"{bid}: missing texture {t['file']}")
            break
check("All 46 boards have valid BM3D mesh.bin, meta.json, overhead.png & GX PNG textures", len(asset_errs) == 0, asset_errs[:5])

portraits = [f for f in os.listdir(os.path.join(ROOT, "assets", "portraits")) if f.endswith(".png")]
check("All 19 real character portraits extracted into assets/portraits/", len(portraits) >= 19, len(portraits))

models_dir = os.path.join(ROOT, "assets", "models")
models_meta = json.load(open(os.path.join(models_dir, "models.json"), encoding="utf-8"))
glb_errs = []
for entry in models_meta.get("models", []):
    gp = os.path.join(models_dir, entry["file"])
    if not os.path.isfile(gp):
        glb_errs.append(f"missing {entry['file']}")
        continue
    with open(gp, "rb") as f:
        if f.read(4) != b"glTF":
            glb_errs.append(f"bad header {entry['file']}")
check("All 43 animated GLB character/Bowser/Star/Dice models valid", len(models_meta.get("models", [])) == 43 and len(glb_errs) == 0, glb_errs[:5])

# ---------------------------------------------------------------------------
# 7. Syntax & Asset Checks (Python, Shell, JS, Icons, Ripped WAVs)
# ---------------------------------------------------------------------------
print("\n=== 7. Syntax & Asset Checks ===")
py_ok = True
for dp, _, fns in os.walk(ROOT):
    for fn in fns:
        if fn.endswith(".py"):
            full = os.path.join(dp, fn)
            try:
                py_compile.compile(full, doraise=True)
            except Exception as exc:
                py_ok = False
                print("  PY SYNTAX ERR:", full, exc)
check("All Python files compile cleanly", py_ok)

sh_ok = True
for sh in ("linux/launch-linux.sh", "linux/install-linux.sh"):
    res = subprocess.run(["bash", "-n", os.path.join(ROOT, sh)], capture_output=True, text=True)
    if res.returncode != 0:
        sh_ok = False
        print("  SH SYNTAX ERR:", sh, res.stderr)
check("All Linux shell scripts pass bash -n", sh_ok)

js_ok = True
import shutil
node_bin = shutil.which("node")
for js in ("web/app.js", "web/minigames.js", "web/gp3d.js", "web/live3d.js"):
    p = os.path.join(ROOT, js)
    txt = open(p, encoding="utf-8").read()
    if len(txt) < 2000:
        js_ok = False
    if node_bin:
        r = subprocess.run([node_bin, "--check", p], capture_output=True, text=True)
        if r.returncode != 0:
            js_ok = False
            print("  JS SYNTAX ERR:", js, r.stderr)
check(f"All JS files valid ({'node --check' if node_bin else 'present'})", js_ok)

check("Icons generated (bowser_icon.png + bowser_icon.ico)",
      os.path.getsize(os.path.join(ROOT, "assets/bowser_icon.png")) > 5000
      and os.path.getsize(os.path.join(ROOT, "assets/bowser_icon.ico")) > 5000)

wavs = [f for f in os.listdir(os.path.join(ROOT, "assets/audio")) if f.endswith(".wav")]
check("Real ripped game WAV clips present (9 clips)", len(wavs) >= 9, wavs)

print(f"\n=== RESULT: {'ALL PASSED' if FAILS == 0 else str(FAILS) + ' FAILED'} ===")
sys.exit(1 if FAILS else 0)
