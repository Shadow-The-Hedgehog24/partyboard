"""Read-only 512-byte big-endian Live 3D Telemetry protocol ('BTL1', version 1).

Completely separate from BowserModeWork (0x00-0xDC). The companion app ONLY reads this block
from Dolphin RAM to animate live 3D board heroes, jumping/dice-hitting, Star, Bowser, camera,
and Bowser-POV minigame arenas at 30-60Hz.
"""
import json
import math
import os
import struct

BTL_MAGIC = b"BTL1"
BTL_VERSION = 1
BTL_SIZE = 0x200  # 512 bytes exact

GAME_MODES = ("menu", "board", "minigame", "ceremony")
ACTIONS = (
    "idle", "walking", "jumping", "dice_spinning",
    "dice_hit", "landing", "celebrating", "out",
)
HOTSPOT_KINDS = ("none", "space", "trap", "thwomp", "hazard", "target")

# Header 0x000..0x02F (48 bytes)
BTL_HDR_STRUCT = struct.Struct(">4sHHIHBBBBH3f3ff")
assert BTL_HDR_STRUCT.size == 0x30

# Star 0x030..0x03F (16 bytes)
BTL_STAR_STRUCT = struct.Struct(">3fhBB")
assert BTL_STAR_STRUCT.size == 0x10

# Bowser 0x040..0x06F (48 bytes)
BTL_BOWSER_STRUCT = struct.Struct(">3ff3fBBBB3fI")
assert BTL_BOWSER_STRUCT.size == 0x30

# Hero Player 0x070..0x12F (4 * 48 = 192 bytes)
BTL_PLAYER_STRUCT = struct.Struct(">3ffffBBBBhhBBHf2I")
assert BTL_PLAYER_STRUCT.size == 0x30

# Minigame Arena Header 0x130..0x13F (16 bytes)
BTL_MG_STRUCT = struct.Struct(">3ff")
assert BTL_MG_STRUCT.size == 0x10

# Dynamic Hotspot 0x140..0x1FF (12 * 16 = 192 bytes)
BTL_HOTSPOT_STRUCT = struct.Struct(">hBB3f")
assert BTL_HOTSPOT_STRUCT.size == 0x10
BTL_HOTSPOT_COUNT = 12

assert (
    BTL_HDR_STRUCT.size
    + BTL_STAR_STRUCT.size
    + BTL_BOWSER_STRUCT.size
    + 4 * BTL_PLAYER_STRUCT.size
    + BTL_MG_STRUCT.size
    + BTL_HOTSPOT_COUNT * BTL_HOTSPOT_STRUCT.size
) == BTL_SIZE

from .paths import get_bundle_root, get_resource_dir

ROOT_DIR = get_bundle_root()
BOARDS_ASSET_DIR = os.path.join(get_resource_dir("assets"), "boards")


def _safe_f(v: float) -> float:
    return round(v, 2) if math.isfinite(v) and abs(v) < 1e7 else 0.0


def decode_btl1(raw: bytes):
    """Decode a 512-byte big-endian BTL1 block into a clean JSON-ready telemetry dict."""
    if not raw or len(raw) < BTL_SIZE:
        return None
    hdr = BTL_HDR_STRUCT.unpack_from(raw, 0x00)
    magic, version, size, frame, ovl, mode_i, active_p, board_id, board_custom, mg_no = hdr[:10]
    if magic != BTL_MAGIC or version != BTL_VERSION or size != BTL_SIZE:
        return None
    cam_pos = [_safe_f(hdr[10]), _safe_f(hdr[11]), _safe_f(hdr[12])]
    cam_target = [_safe_f(hdr[13]), _safe_f(hdr[14]), _safe_f(hdr[15])]
    cam_fov = _safe_f(hdr[16]) or 35.0

    sx, sy, sz, s_space, s_vis, _ = BTL_STAR_STRUCT.unpack_from(raw, 0x30)
    bw = BTL_BOWSER_STRUCT.unpack_from(raw, 0x40)
    bw_act = bw[7]
    bowser = {
        "pos": [_safe_f(bw[0]), _safe_f(bw[1]), _safe_f(bw[2])],
        "yaw": _safe_f(bw[3]),
        "target": [_safe_f(bw[4]), _safe_f(bw[5]), _safe_f(bw[6])],
        "action": ACTIONS[bw_act] if bw_act < len(ACTIONS) else "idle",
        "action_id": bw_act,
        "dice_val": bw[8],
        "steps_left": bw[9],
        "flags": bw[10],
        "visible": bool(bw[10] & 1),
        "aiming": bool(bw[10] & 2),
        "attacking": bool(bw[10] & 4),
        "aim": [_safe_f(bw[11]), _safe_f(bw[12]), _safe_f(bw[13])],
        "anim_frame": bw[14],
    }

    players = []
    for i in range(4):
        p = BTL_PLAYER_STRUCT.unpack_from(raw, 0x70 + i * BTL_PLAYER_STRUCT.size)
        act_id = p[7]
        players.append({
            "index": i,
            "pos": [_safe_f(p[0]), _safe_f(p[1]), _safe_f(p[2])],
            "yaw": _safe_f(p[3]),
            "vel_y": _safe_f(p[4]),
            "ground_y": _safe_f(p[5]),
            "char_id": p[6],
            "action": ACTIONS[act_id] if act_id < len(ACTIONS) else "idle",
            "action_id": act_id,
            "dice_val": p[8],
            "spaces_left": p[9],
            "space_curr": p[10],
            "space_next": p[11],
            "flags": p[12],
            "visible": bool(p[12] & 1),
            "alive": bool(p[12] & 2),
            "mega": bool(p[12] & 4),
            "mini": bool(p[12] & 8),
            "suit": bool(p[12] & 16),
            "dice_count": p[13],
            "anim_frame": p[14],
            "scale": _safe_f(p[15]) or 1.0,
        })

    acx, acy, acz, arad = BTL_MG_STRUCT.unpack_from(raw, 0x130)
    hotspots = []
    for i in range(BTL_HOTSPOT_COUNT):
        hid, kind_i, hflags, hx, hy, hz = BTL_HOTSPOT_STRUCT.unpack_from(raw, 0x140 + i * BTL_HOTSPOT_STRUCT.size)
        if kind_i == 0:
            continue
        hotspots.append({
            "id": hid,
            "kind": HOTSPOT_KINDS[kind_i] if kind_i < len(HOTSPOT_KINDS) else "space",
            "flags": hflags,
            "pos": [_safe_f(hx), _safe_f(hy), _safe_f(hz)],
        })

    return {
        "source": "btl1",
        "frame": frame,
        "overlay_id": ovl,
        "game_mode": GAME_MODES[mode_i] if mode_i < len(GAME_MODES) else "board",
        "active_player": active_p if active_p <= 4 else -1,
        "board_id": board_id,
        "board_custom": board_custom,
        "mg_no": mg_no,
        "camera": {"pos": cam_pos, "target": cam_target, "fov": cam_fov},
        "star": {"pos": [_safe_f(sx), _safe_f(sy), _safe_f(sz)], "space": s_space, "visible": bool(s_vis)},
        "bowser": bowser,
        "players": players,
        "mg_arena": {"center": [_safe_f(acx), _safe_f(acy), _safe_f(acz)], "radius": _safe_f(arad) or 900.0},
        "hotspots": hotspots,
    }


def encode_btl1(t: dict) -> bytes:
    """Encode a telemetry dict into a 512-byte big-endian BTL1 block (used in tests & simulators)."""
    buf = bytearray(BTL_SIZE)
    mode_name = t.get("game_mode", "board")
    mode_i = GAME_MODES.index(mode_name) if mode_name in GAME_MODES else 1
    ap = t.get("active_player", -1)
    ap_b = ap if 0 <= ap <= 4 else 0xFF
    cam = t.get("camera") or {}
    cpos = cam.get("pos") or [0.0, 2200.0, 2200.0]
    ctgt = cam.get("target") or [0.0, 0.0, 0.0]
    cfov = float(cam.get("fov", 38.0))
    BTL_HDR_STRUCT.pack_into(
        buf, 0x00,
        BTL_MAGIC, BTL_VERSION, BTL_SIZE,
        int(t.get("frame", 0)) & 0xFFFFFFFF,
        int(t.get("overlay_id", 0)) & 0xFFFF,
        mode_i, ap_b,
        int(t.get("board_id", 0)) & 0xFF,
        int(t.get("board_custom", 0)) & 0xFF,
        int(t.get("mg_no", 0)) & 0xFFFF,
        float(cpos[0]), float(cpos[1]), float(cpos[2]),
        float(ctgt[0]), float(ctgt[1]), float(ctgt[2]),
        cfov,
    )
    star = t.get("star") or {}
    spos = star.get("pos") or [0.0, 120.0, 0.0]
    BTL_STAR_STRUCT.pack_into(
        buf, 0x30,
        float(spos[0]), float(spos[1]), float(spos[2]),
        int(star.get("space", 0)),
        1 if star.get("visible", True) else 0,
        0,
    )
    bw = t.get("bowser") or {}
    bpos = bw.get("pos") or [0.0, 0.0, 0.0]
    btgt = bw.get("target") or [0.0, 0.0, 0.0]
    baim = bw.get("aim") or [0.0, 0.0, 1.0]
    bact = ACTIONS.index(bw["action"]) if bw.get("action") in ACTIONS else int(bw.get("action_id", 0))
    bflags = (1 if bw.get("visible", True) else 0) | (2 if bw.get("aiming") else 0) | (4 if bw.get("attacking") else 0)
    BTL_BOWSER_STRUCT.pack_into(
        buf, 0x40,
        float(bpos[0]), float(bpos[1]), float(bpos[2]),
        float(bw.get("yaw", 0.0)),
        float(btgt[0]), float(btgt[1]), float(btgt[2]),
        bact & 0xFF, int(bw.get("dice_val", 0)) & 0xFF, int(bw.get("steps_left", 0)) & 0xFF, bflags & 0xFF,
        float(baim[0]), float(baim[1]), float(baim[2]),
        int(bw.get("anim_frame", 0)) & 0xFFFFFFFF,
    )
    plist = t.get("players") or []
    for i in range(4):
        p = plist[i] if i < len(plist) else {}
        ppos = p.get("pos") or [0.0, 0.0, 0.0]
        pact = ACTIONS.index(p["action"]) if p.get("action") in ACTIONS else int(p.get("action_id", 0))
        pflags = (
            (1 if p.get("visible", True) else 0)
            | (2 if p.get("alive", True) else 0)
            | (4 if p.get("mega") else 0)
            | (8 if p.get("mini") else 0)
            | (16 if p.get("suit") else 0)
        )
        BTL_PLAYER_STRUCT.pack_into(
            buf, 0x70 + i * BTL_PLAYER_STRUCT.size,
            float(ppos[0]), float(ppos[1]), float(ppos[2]),
            float(p.get("yaw", 0.0)),
            float(p.get("vel_y", 0.0)),
            float(p.get("ground_y", 0.0)),
            int(p.get("char_id", i)) & 0xFF,
            pact & 0xFF,
            int(p.get("dice_val", 0)) & 0xFF,
            int(p.get("spaces_left", 0)) & 0xFF,
            int(p.get("space_curr", 1)),
            int(p.get("space_next", 1)),
            pflags & 0xFF,
            int(p.get("dice_count", 1)) & 0xFF,
            int(p.get("anim_frame", 0)) & 0xFFFF,
            float(p.get("scale", 1.0)),
            0, 0,
        )
    mg = t.get("mg_arena") or {}
    mc = mg.get("center") or [0.0, 0.0, 0.0]
    BTL_MG_STRUCT.pack_into(buf, 0x130, float(mc[0]), float(mc[1]), float(mc[2]), float(mg.get("radius", 900.0)))
    hlist = t.get("hotspots") or []
    for i in range(min(BTL_HOTSPOT_COUNT, len(hlist))):
        h = hlist[i]
        kind_s = h.get("kind", "space")
        kind_i = HOTSPOT_KINDS.index(kind_s) if kind_s in HOTSPOT_KINDS else 1
        hp = h.get("pos") or [0.0, 0.0, 0.0]
        BTL_HOTSPOT_STRUCT.pack_into(
            buf, 0x140 + i * BTL_HOTSPOT_STRUCT.size,
            int(h.get("id", 0)), kind_i, int(h.get("flags", 0)) & 0xFF,
            float(hp[0]), float(hp[1]), float(hp[2]),
        )
    return bytes(buf)


def load_board_manifest() -> dict:
    path = os.path.join(BOARDS_ASSET_DIR, "manifest.json")
    if not os.path.isfile(path):
        return {"version": 1, "count": 0, "byCustom": {}, "byMp4Index": {}, "boards": []}
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)


def load_board_meta(board_id: str):
    path = os.path.join(BOARDS_ASSET_DIR, board_id, "meta.json")
    if not os.path.isfile(path):
        return None
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)


def resolve_board_asset_id(board_custom: int, board_idx: int, manifest: dict = None) -> str:
    m = manifest if manifest is not None else load_board_manifest()
    if board_custom:
        bid = (m.get("byCustom") or {}).get(str(board_custom))
        if bid:
            return bid
    bid = (m.get("byMp4Index") or {}).get(str(board_idx))
    return bid or "w01"
