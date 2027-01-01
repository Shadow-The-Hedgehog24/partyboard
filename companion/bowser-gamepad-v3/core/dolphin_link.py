"""Non-blocking DolphinGame link + MockGame practice engine with instant state push & rumble triggers."""
import math
import random
import struct
import threading
import time

from .config import ConfigStore
from .controllers import ControllerManager, PadConfig, PageLinks, PagePads, RemotePads
from .telemetry import (
    BTL_MAGIC, BTL_SIZE, BTL_VERSION, decode_btl1,
    load_board_manifest, load_board_meta, resolve_board_asset_id,
)
from .protocol import (
    BOARD_ONLY_BITS, BOARDX_FIELDS, BOARDX_FMT, BOMBS_MG, BP_MAX, CMD, COSTS,
    DBG_FIELDS, DBG_FMT, DIRECT_GAME_PHASES, DOORS_MG, FREE_TYPES, HPOP_SIZE,
    LAYOUT_VERSION, MAGIC, MEDIC_MG, MEM1_EXT_SIZE, MEM1_SIZE, MEM1_START,
    MG_BYNO, MG_FIELDS, MG_FMT, MG_INFO, MG_PHASES, MP7X_FIELDS, MP7X_FMT,
    MP47_TRIGGER_GAMES, MP56_TRIGGER_GAMES, OFF_APP_BEAT, OFF_APP_LINK,
    OFF_BOARDX, OFF_CMD_SEQ, OFF_CMD_TYPE, OFF_DBG, OFF_EXT, OFF_INJECT_PORT,
    OFF_MG, OFF_MP7X, OFF_PAD_BTN, OFF_PAD_PORT, OFF_PAD_SEQ, OFF_PAD_SUB,
    OFF_PAD_SYNCED, PHASES, PICTURE_GAMES, PLAN_CMDS, QUICKDRAW_MG, REQUESTS,
    SPACE_FMT, SPACE_SIZE, TRAP_MAX, TRAP_TYPES, WORK_FIELDS, WORK_OFFSETS,
    WORK_SIZE, board_info, build_state, decode_work, hpop_map, link_dict,
    mark_dead_ways, pad_payload, phase_refusal, ports_from_mask, sub_payload,
)

# Rumble patterns: (strong_0_1, weak_0_1, duration_ms)
RUMBLE_PATTERNS = {
    "trap_sprung": (0.95, 0.70, 380),
    "ambush": (1.00, 0.85, 500),
    "laugh": (0.65, 0.45, 240),
    "dice": (0.45, 0.80, 180),
    "mg_start": (0.85, 0.55, 320),
    "damage": (0.90, 0.90, 300),
    "victory": (0.80, 0.80, 600),
    "test": (0.75, 0.55, 260),
}

EVENT_RUMBLE = {
    2: "dice",
    4: "trap_sprung",
    5: "ambush",
    6: "ambush",
    7: "victory",
    10: "victory",
    15: "trap_sprung",
    17: "damage",
    18: "dice",
    19: "trap_sprung",
    20: "victory",
    22: "damage",
    23: "ambush",
    24: "damage",
    25: "victory",
    27: "ambush",
    28: "damage",
    32: "mg_start",
    33: "mg_start",
    38: "ambush",
    39: "ambush",
}


class DolphinGame:
    """Reads/writes BowserModeWork in Dolphin's emulated RAM.

    Improvements over v1:
    - Non-blocking command() ack wait (releases lock during sleep so 60Hz pad streaming NEVER stalls!).
    - Atomic 32-bit cmd_seq & pad_seq counter tracking.
    - Automatic un_hook() + clean re-link when Dolphin restarts or memory moves.
    - Background state watcher pushes instant diffs to WebSocket clients & Host GUI.
    - Event-driven rumble triggers dispatched to local + remote controllers.
    """

    OVERLAY_FRESH = 0.3
    REMOTE_PAD_FRESH = 1.0
    RESCAN_SECONDS = 1.0
    HOOK_WAITS = (0.4, 0.8, 1.5, 3.0)

    def __init__(self, config: ConfigStore = None, controllers: ControllerManager = None):
        from .partyboard_link import HybridMemoryEngine
        self.dme = HybridMemoryEngine()
        self.config = config or ConfigStore()
        self.addr = None
        self.btl_addr = None
        self._btl_next_scan = 0.0
        self._manifest = load_board_manifest()
        self._last_btl = None
        self.space_cache_key = None
        self.space_cache = []
        self.lock = threading.RLock()
        self.cmd_lock = threading.Lock()
        self.next_scan = 0.0
        self.misses = 0
        self.last_miss = {"connected": False, "reason": "Looking for PartyBoard (or Dolphin) and Bowser Mode..."}
        self.link_state = "searching"
        self.ext = False
        self.was_synced = False
        self._synced_sent = None
        self._pump_error = ""
        self._pad_seq = None
        self.pages = PageLinks()
        self.pad_cfg = PadConfig()
        self.js = controllers or ControllerManager(self.config)
        self._rb_prev = False
        self._door_prev = -1
        self._qd_prev = (False, False)
        self._qd_btn_prev = 0
        self.overlay = (0, 0.0)
        self.pump_info = {}
        self._beat_at = 0.0
        self.rpad = RemotePads()
        self.ppad = PagePads()
        self.why = ""
        self.remote_pad_at = 0.0
        self._last_event_seq = None
        self._last_phase = None
        self._state_callbacks = []
        self._rumble_callbacks = []
        self._running = True
        threading.Thread(target=self._direct_pump, daemon=True, name="dolphin-pump").start()

    def stop(self):
        self._running = False

    def add_state_callback(self, cb):
        self._state_callbacks.append(cb)

    def add_rumble_callback(self, cb):
        self._rumble_callbacks.append(cb)

    def trigger_rumble(self, kind: str, allow_host: bool = True) -> bool:
        strong, weak, dur = RUMBLE_PATTERNS.get(kind, RUMBLE_PATTERNS["test"])
        ok = False
        remote_active = self.rpad.fresh() or self.ppad.fresh() or self.pages.has_remote()
        if allow_host and not remote_active and self.js.picked():
            try:
                ok = bool(self.js.rumble(strong, weak, dur))
            except Exception:
                pass
        for cb in list(self._rumble_callbacks):
            try:
                cb(kind, strong, weak, dur)
            except Exception:
                pass
        return ok

    def synced(self) -> bool:
        if self.pad_cfg.port and not self.pad_cfg.inject:
            return True
        if not self.pad_cfg.inject:
            return False
        if self.rpad.fresh() or self.ppad.fresh():
            return True
        if self.pages.synced(bool(self.js.lost)):
            return True
        return self.js.picked()

    def _heartbeat(self):
        now = time.time()
        synced = self.synced()
        self.was_synced = self.was_synced or synced
        with self.lock:
            if not self._link():
                return
            changed = synced != self._synced_sent
            if not changed and 0 <= now - self._beat_at < 0.45:
                return
            try:
                self._check()
                if changed and not synced and self._synced_sent:
                    self._pad_write((0, 0, 0, 0, 0), (0, 0))
                beat = struct.unpack(">I", self.dme.read_bytes(self.addr + OFF_APP_BEAT, 4))[0]
                self.dme.write_bytes(self.addr + OFF_APP_BEAT, struct.pack(">I", (beat + 1) & 0xFFFFFFFF))
                self.dme.write_bytes(self.addr + OFF_PAD_SYNCED, b"\x01" if synced else b"\x00")
                self._port_write()
                self._beat_at = now
                self._synced_sent = synced
            except Exception as exc:
                self._unlink(exc)

    def _direct_pump(self):
        """60Hz controller pump + instant heartbeat."""
        while self._running:
            time.sleep(1.0 / 60.0)
            try:
                self._pump_once()
                self._pump_error = ""
            except Exception as exc:
                if str(exc) != self._pump_error:
                    self._pump_error = str(exc)

    def _pump_once(self):
        self._heartbeat()
        if self.ppad.fresh() and not self.rpad.fresh():
            self._page_pump()
            return
        src = self.rpad if self.rpad.fresh() else self.js
        if src is self.js and time.time() - self.remote_pad_at < self.REMOTE_PAD_FRESH:
            return
        pad = src.read()
        if pad is None or not self.pad_cfg.inject:
            return
        with self.lock:
            if self.addr is None:
                return
            try:
                phase = self.dme.read_bytes(self.addr + WORK_OFFSETS["phase"], 1)[0]
                live = self.dme.read_bytes(self.addr + WORK_OFFSETS["pad_live"], 1)[0]
                lent = self.dme.read_bytes(self.addr + OFF_INJECT_PORT, 1)[0]
                mg = self.dme.read_bytes(self.addr + OFF_MG, 6)
                mg_no, qd_target = struct.unpack(">H", mg[:2])[0], mg[4]
            except Exception:
                return

        name = PHASES[phase] if phase < len(PHASES) else "idle"
        held = src.held()

        # Doors of Doom L/R bumper/trigger shortcut
        door = -1
        if name == "mg_live" and mg_no == DOORS_MG:
            left = src.button(4) or pad[3] > 128
            right = src.button(5) or pad[4] > 128
            if src.button(5):
                pad = ((pad[0] & ~0x10) | 0x20,) + tuple(pad[1:])
            door = 0 if left and not right else 1 if right and not left else -1
            if door >= 0 and door != self._door_prev and live and not held:
                self.command("mg_live", 0, door)
        self._door_prev = door

        # Toad's Quick Draw shortcuts
        qd = (False, False)
        if name == "mg_live" and mg_no == QUICKDRAW_MG:
            qd = (bool(src.button(4) or pad[3] > 128), bool(src.button(5) or pad[4] > 128))
            if qd[0] and not self._qd_prev[0] and not held:
                self.command("mg_live", 2, 1)
            if qd[1] and not self._qd_prev[1] and not held:
                self.command("mg_live", 3, 1)
        self._qd_prev = qd

        qb = 0
        if name == "mg_live" and mg_no == QUICKDRAW_MG:
            for i, num in enumerate((0, 1, 2, 3)):
                if src.button(num):
                    qb |= 1 << i
            for i, bit in enumerate((0x8, 0x2, 0x4, 0x1)):
                if pad[0] & bit:
                    qb |= 1 << (4 + i)
            new = 0 if held else qb & ~self._qd_btn_prev
            for i in range(8):
                if new & (1 << i):
                    self.command("mg_live", 1 if qd_target else 0, i)
                    break
        self._qd_btn_prev = qb

        board = name not in MG_PHASES and not lent
        if not board:
            btn, x, y, l, r = pad
            if src.button(5):
                btn, r = (btn & ~0x10) | 0x20, 255
            if src.button(4):
                btn, l = btn | 0x40, 255
            if mg_no in (MEDIC_MG, BOMBS_MG) + MP47_TRIGGER_GAMES + MP56_TRIGGER_GAMES:
                if l > 128:
                    btn |= 0x40
                if r > 128:
                    btn |= 0x20
            ov, ov_at = self.overlay
            if ov and time.time() - ov_at < self.OVERLAY_FRESH:
                btn |= ov
            pad = (btn, x, y, l, r)

        # Board-only right bumper taunt
        rb = src.button(5)
        if rb and not self._rb_prev and board and not held:
            self.request("taunt")
        self._rb_prev = rb

        listening = live or lent or name in DIRECT_GAME_PHASES
        if not listening or held:
            pad = (0, 0, 0, 0, 0)
        elif board:
            pad = (pad[0] & ~BOARD_ONLY_BITS, pad[1], pad[2], 0, 0)
        sub = src.sub() if hasattr(src, "sub") else (0, 0)
        self.pad(*pad, *sub)
        self.pump_info = {
            "btn": pad[0], "x": pad[1], "y": pad[2], "at": time.time(),
            "why": "held by app menu" if held else "" if listening else "game not listening",
            "from": "Remote Client" if src is self.rpad else self.js.status().get("name", "local"),
        }

    def _page_pump(self):
        pad = self.ppad.read()
        if pad is None or not self.pad_cfg.inject:
            return
        btn, x, y, l, r = pad
        js_mask = getattr(self.ppad, "mask", 0)
        with self.lock:
            if self.addr is None:
                return
            try:
                phase = self.dme.read_bytes(self.addr + WORK_OFFSETS["phase"], 1)[0]
                live = self.dme.read_bytes(self.addr + WORK_OFFSETS["pad_live"], 1)[0]
                lent = self.dme.read_bytes(self.addr + OFF_INJECT_PORT, 1)[0]
                mg = self.dme.read_bytes(self.addr + OFF_MG, 6)
                mg_no, qd_target = struct.unpack(">H", mg[:2])[0], mg[4]
            except Exception:
                return

        name = PHASES[phase] if phase < len(PHASES) else "idle"

        # Doors of Doom L/R shortcut for browser/iPad controllers too
        door = -1
        if name == "mg_live" and mg_no == DOORS_MG:
            left = bool(js_mask & (1 << 4)) or l > 128
            right = bool(js_mask & (1 << 5)) or r > 128
            if js_mask & (1 << 5):
                btn = (btn & ~0x10) | 0x20
            door = 0 if left and not right else 1 if right and not left else -1
            if door >= 0 and door != self._door_prev and live:
                self.command("mg_live", 0, door)
        self._door_prev = door

        # Toad's Quick Draw shortcuts for browser/iPad controllers too
        qd = (False, False)
        if name == "mg_live" and mg_no == QUICKDRAW_MG:
            qd = (bool(js_mask & (1 << 4)) or l > 128, bool(js_mask & (1 << 5)) or r > 128)
            if qd[0] and not self._qd_prev[0]:
                self.command("mg_live", 2, 1)
            if qd[1] and not self._qd_prev[1]:
                self.command("mg_live", 3, 1)
        self._qd_prev = qd

        qb = 0
        if name == "mg_live" and mg_no == QUICKDRAW_MG:
            for i in range(4):
                if js_mask & (1 << i):
                    qb |= 1 << i
            for i, bit in enumerate((0x8, 0x2, 0x4, 0x1)):
                if btn & bit:
                    qb |= 1 << (4 + i)
            new = qb & ~self._qd_btn_prev
            for i in range(8):
                if new & (1 << i):
                    self.command("mg_live", 1 if qd_target else 0, i)
                    break
        self._qd_btn_prev = qb

        board = name not in MG_PHASES and not lent
        if not board:
            if js_mask & (1 << 5):
                btn, r = (btn & ~0x10) | 0x20, 255
            if js_mask & (1 << 4):
                btn, l = btn | 0x40, 255
            if mg_no in (MEDIC_MG, BOMBS_MG) + MP47_TRIGGER_GAMES + MP56_TRIGGER_GAMES:
                if l > 128:
                    btn |= 0x40
                if r > 128:
                    btn |= 0x20
        listening = live or lent or name in DIRECT_GAME_PHASES
        if not listening:
            btn, x, y, l, r = 0, 0, 0, 0, 0
        elif board:
            btn, l, r = btn & ~BOARD_ONLY_BITS, 0, 0
        ov, ov_at = self.overlay
        if ov and time.time() - ov_at < self.OVERLAY_FRESH:
            btn |= ov
        self.pad(btn, x, y, l, r, *self.ppad.sub())
        self.pump_info = {
            "btn": btn, "x": x, "y": y, "at": time.time(),
            "why": "" if listening else "game not listening",
            "from": "Browser (%s)" % (self.ppad.who or "remote"),
        }

    def _check(self):
        if self.dme.read_bytes(self.addr, 10) != MAGIC + struct.pack(">H", LAYOUT_VERSION):
            raise RuntimeError("the game stopped or was reset")

    def _unlink(self, why):
        self.addr = None
        self.btl_addr = None
        self._btl_next_scan = 0.0
        self._last_btl = None
        self._pad_seq = None
        self.space_cache_key = None
        self._synced_sent = None
        self._door_prev = -1
        self._qd_prev = (False, False)
        self._qd_btn_prev = 0
        self.pump_info = {}
        self.misses = 0
        self.next_scan = 0.0
        self.link_state = "searching"
        self.last_miss = {"connected": False, "reason": "Lost Dolphin (%s). Reconnecting..." % why}
        try:
            self.dme.un_hook()
        except Exception:
            pass

    def _miss(self, state, reason, wait):
        self.misses += 1
        self.link_state = state
        self.last_miss = {"connected": False, "reason": reason}
        self.next_scan = time.time() + wait
        return False

    def _link(self):
        if self.addr is not None:
            return True
        if 0 <= self.next_scan - time.time() < 60.0:
            return False
        try:
            if not self._hook():
                return self._miss(
                    "searching",
                    "Dolphin isn't running, or no game is started in it",
                    self.HOOK_WAITS[min(self.misses, len(self.HOOK_WAITS) - 1)],
                )
            addr, versions = self._find()
            if addr is None:
                if versions:
                    reason = (
                        "Found Bowser Mode layout %s in the game, but this app expects %d."
                        % ("/".join(map(str, sorted(versions))), LAYOUT_VERSION)
                    )
                else:
                    reason = "Dolphin is running, waiting for Ultimate Mario Party 4 Bowser Mode..."
                try:
                    self.dme.un_hook()
                except Exception:
                    pass
                return self._miss("waiting", reason, self.RESCAN_SECONDS)
            self.ext = self.dme.read_bytes(addr + OFF_EXT, 1)[0] == 1
            self._pad_seq = struct.unpack(">I", self.dme.read_bytes(addr + OFF_PAD_SEQ, 4))[0]
        except Exception as exc:
            try:
                self.dme.un_hook()
            except Exception:
                pass
            return self._miss(
                "searching",
                "Lost Dolphin (%s). Reconnecting..." % exc,
                self.HOOK_WAITS[min(self.misses, len(self.HOOK_WAITS) - 1)],
            )
        self.addr = addr
        self.misses = 0
        self.link_state = "linked"
        self._beat_at = 0.0
        self._synced_sent = None
        return True

    def _port_write(self):
        port, inject = self.dme.read_bytes(self.addr + OFF_PAD_PORT, 2)
        want = (self.pad_cfg.port, 1 if self.pad_cfg.inject else 0)
        if (port, inject) != want:
            self.dme.write_bytes(self.addr + OFF_PAD_PORT, struct.pack(">BB", *want))

    def link_info(self, w=None):
        synced = self.synced()
        own = bool(self.pad_cfg.port and not self.pad_cfg.inject)
        name = PHASES[w["phase"]] if w and w["phase"] < len(PHASES) else ""
        return link_dict(
            self.link_state, self.js.status(), synced, own, self.was_synced,
            bool(w and w["active"] and w.get("mg_no")), name,
        )

    def _hook(self):
        if not self.dme.is_hooked():
            self.dme.hook()
            self.addr = None
        return self.dme.is_hooked()

    @staticmethod
    def _plausible(w):
        return (
            w["active"] in (0, 1) and w["phase"] < len(PHASES) and w["winner"] < 3
            and w["space_stride"] in (0, SPACE_SIZE) and w["dice_count"] <= 4
            and w["trap_charges"] <= 9 and 0 <= w["bp"] <= BP_MAX
        )

    def _find(self):
        direct = getattr(self.dme, "work_vaddr", None)
        if direct:
            raw = self.dme.read_bytes(direct, WORK_SIZE)
            if raw[: len(MAGIC)] == MAGIC:
                version = struct.unpack_from(">H", raw, 8)[0]
                if version == LAYOUT_VERSION and self._plausible(decode_work(raw)):
                    return direct, set()
                if 0 < version < 100:
                    return None, {version}
        chunk = 0x100000
        other_versions = set()
        for base in range(MEM1_START, MEM1_START + MEM1_SIZE, chunk):
            size = min(chunk + WORK_SIZE, MEM1_START + MEM1_SIZE - base)
            data = self.dme.read_bytes(base, size)
            pos = data.find(MAGIC)
            while pos != -1:
                addr = base + pos
                if addr + WORK_SIZE <= MEM1_START + MEM1_SIZE:
                    raw = self.dme.read_bytes(addr, WORK_SIZE)
                    version = struct.unpack_from(">H", raw, 8)[0]
                    if version == LAYOUT_VERSION and self._plausible(decode_work(raw)):
                        return addr, other_versions
                    if version != LAYOUT_VERSION and 0 < version < 100:
                        other_versions.add(version)
                pos = data.find(MAGIC, pos + 1)
        return None, other_versions

    def _find_btl1(self):
        """Read-only MEM1 scan for the 512-byte BTL1 live telemetry block."""
        now = time.time()
        if self.btl_addr is not None:
            return self.btl_addr
        direct_btl = getattr(self.dme, "btl_vaddr", None)
        if direct_btl:
            try:
                raw = self.dme.read_bytes(direct_btl, 8)
                if raw == BTL_MAGIC + struct.pack(">HH", BTL_VERSION, BTL_SIZE):
                    self.btl_addr = direct_btl
                    return direct_btl
            except Exception:
                pass
        if now < self._btl_next_scan:
            return None
        self._btl_next_scan = now + 2.5
        chunk = 0x100000
        want_hdr = BTL_MAGIC + struct.pack(">HH", BTL_VERSION, BTL_SIZE)
        for base in range(MEM1_START, MEM1_START + MEM1_SIZE, chunk):
            size = min(chunk + BTL_SIZE, MEM1_START + MEM1_SIZE - base)
            try:
                data = self.dme.read_bytes(base, size)
            except Exception:
                break
            pos = data.find(want_hdr)
            while pos != -1:
                addr = base + pos
                if addr + BTL_SIZE <= MEM1_START + MEM1_SIZE:
                    self.btl_addr = addr
                    return addr
                pos = data.find(want_hdr, pos + 1)
        return None

    def read_telemetry(self):
        """Read-only 30-60Hz BTL1 telemetry read from Dolphin RAM."""
        with self.lock:
            if self.addr is None:
                return None
            baddr = self._find_btl1()
            if baddr is None:
                return None
            try:
                raw = self.dme.read_bytes(baddr, BTL_SIZE)
            except Exception:
                self.btl_addr = None
                return None
        parsed = decode_btl1(raw)
        if parsed is None:
            self.btl_addr = None
            return None
        self._last_btl = parsed
        return parsed

    @staticmethod
    def _synth_telemetry(st: dict) -> dict:
        """Clean fallback 3D telemetry synthesized from BowserModeWork when BTL1 isn't in main.dol yet."""
        spaces = st.get("spaces") or []
        by_id = {s["id"]: s for s in spaces}

        def sp_xyz(sid, dy=0.0):
            s = by_id.get(sid)
            if not s:
                return [0.0, dy, 0.0]
            return [float(s.get("x", 0.0)), float(s.get("y", 0.0)) + dy, float(s.get("z", 0.0))]

        bw = st.get("bowser") or {}
        ph = st.get("phase", "idle")
        in_mg = ph in ("mg_live", "mg_cannon", "mg_bomb", "mg_wait")
        bw_act = (
            "dice_spinning" if ph == "roll"
            else "walking" if ph == "moving"
            else "celebrating" if in_mg
            else "idle"
        )
        players = []
        for i, h in enumerate(st.get("heroes") or []):
            xyz = sp_xyz(h.get("space", 1))
            players.append({
                "index": i, "pos": xyz, "yaw": 0.0, "vel_y": 0.0, "ground_y": xyz[1],
                "char_id": i, "action": "idle", "action_id": 0,
                "dice_val": 0, "spaces_left": 0,
                "space_curr": h.get("space", 1), "space_next": h.get("space", 1),
                "flags": 3, "visible": True, "alive": True,
                "mega": False, "mini": False, "suit": False,
                "dice_count": 1, "anim_frame": st.get("frame", 0) & 0xFFFF, "scale": 1.0,
            })
        star_sp = st.get("star_space", 0)
        return {
            "source": "synth",
            "frame": st.get("frame", 0),
            "overlay_id": 0,
            "game_mode": "minigame" if in_mg else "board",
            "active_player": 4 if ph in ("plan", "roll", "reroll", "junction", "moving") else 0,
            "board_id": (st.get("debug") or {}).get("board_id", 0),
            "board_custom": st.get("board_custom", 0),
            "mg_no": (st.get("mg") or {}).get("no", 0),
            "camera": {"pos": [0.0, 2600.0, 2600.0], "target": [0.0, 0.0, 0.0], "fov": 38.0},
            "star": {"pos": sp_xyz(star_sp, 110.0), "space": star_sp, "visible": star_sp > 0},
            "bowser": {
                "pos": sp_xyz(bw.get("space", 1)), "yaw": 0.0, "target": [0.0, 0.0, 0.0],
                "action": bw_act, "action_id": 0,
                "dice_val": sum(bw.get("dice") or []), "steps_left": bw.get("roll_left", 0),
                "flags": 1, "visible": True, "aiming": in_mg, "attacking": False,
                "aim": [0.0, 0.0, 1.0], "anim_frame": st.get("frame", 0),
            },
            "players": players,
            "mg_arena": {"center": [0.0, 0.0, 0.0], "radius": 900.0},
            "hotspots": [],
        }

    def telemetry_snapshot(self):
        return self.read_telemetry()

    def _read_work(self):
        prev = self.dme.read_bytes(self.addr, WORK_SIZE)
        for _ in range(3):
            cur = self.dme.read_bytes(self.addr, WORK_SIZE)
            if self._stable(prev) == self._stable(cur):
                return cur
            prev = cur
        return cur

    @staticmethod
    def _stable(raw):
        f = WORK_OFFSETS["frame"]
        return raw[:f] + raw[f + 4:WORK_OFFSETS["pad_seq"]]

    def _mg_map(self, w):
        if w.get("mg_no") != 748 or w["phase"] >= len(PHASES) or PHASES[w["phase"]] != "mg_live":
            return None
        addr = w["mg_info0"] << 24 | w["mg_info1"] << 16 | w["mg_info2"] << 8 | w["mg_info3"]
        if addr & 3 or not MEM1_START <= addr < MEM1_START + MEM1_EXT_SIZE - HPOP_SIZE:
            return None
        try:
            return hpop_map(self.dme.read_bytes(addr, HPOP_SIZE))
        except Exception:
            return None

    def _spaces(self, w):
        if not w["space_table"]:
            return self.space_cache
        board = (w["space_table"], w["space_count"], w["board"], w.get("board_custom", 0))
        spaces = []
        raw = b""
        count = w["space_count"]
        if (
            0 < count <= 256
            and w["space_stride"] == SPACE_SIZE
            and MEM1_START <= w["space_table"] <= MEM1_START + MEM1_EXT_SIZE - SPACE_SIZE * count
        ):
            raw = self.dme.read_bytes(w["space_table"], SPACE_SIZE * count)
        if (board, raw) == self.space_cache_key:
            return self.space_cache
        if raw:
            for i in range(count):
                f = struct.unpack_from(SPACE_FMT, raw, i * SPACE_SIZE)
                links = [l for l in f[12:12 + min(f[11], 5)] if l]
                if not (
                    math.isfinite(f[0]) and math.isfinite(f[2])
                    and abs(f[0]) < 1e5 and abs(f[2]) < 1e5
                    and f[10] < 32 and all(l <= count for l in links)
                ):
                    return self.space_cache
                spaces.append({
                    "id": i + 1, "x": round(f[0], 1), "y": round(f[1], 1), "z": round(f[2], 1),
                    "type": f[10], "links": links, "flag": f[3],
                    "start": bool(f[3] & 0x80000000),
                })
        if (
            self.space_cache_key
            and self.space_cache_key[0] == board
            and len(self.space_cache) == len(spaces)
            and board_info(w)[0] in PICTURE_GAMES
        ):
            for s, old in zip(spaces, self.space_cache):
                s["links"] = old["links"] + [l for l in s["links"] if l not in old["links"]]
        mark_dead_ways(spaces)
        self.space_cache_key = (board, raw)
        self.space_cache = spaces
        return spaces

    def _check_rumble_events(self, st: dict):
        ev = st.get("event") or {}
        seq = ev.get("seq")
        if self._last_event_seq is not None and seq != self._last_event_seq:
            rk = EVENT_RUMBLE.get(ev.get("id"))
            if rk:
                self.trigger_rumble(rk)
        self._last_event_seq = seq
        ph = st.get("phase")
        if self._last_phase != ph and ph in ("mg_live", "mg_cannon", "mg_bomb"):
            self.trigger_rumble("mg_start")
        self._last_phase = ph

    def state(self):
        with self.lock:
            try:
                if not self._link():
                    return dict(self.last_miss, link=self.link_info())
                raw = self._read_work()
                w = decode_work(raw)
                w.update(dict(zip(MG_FIELDS, struct.unpack(MG_FMT, self.dme.read_bytes(self.addr + OFF_MG, 0x18)))))
                w.update(dict(zip(DBG_FIELDS, struct.unpack(DBG_FMT, self.dme.read_bytes(self.addr + OFF_DBG, 0x10)))))
                w.update(dict(zip(BOARDX_FIELDS, struct.unpack(BOARDX_FMT, self.dme.read_bytes(self.addr + OFF_BOARDX, 4)))))
                w["ext"] = self.dme.read_bytes(self.addr + OFF_EXT, 1)[0]
                if w["ext"] == 1:
                    w.update(dict(zip(MP7X_FIELDS, struct.unpack(MP7X_FMT, self.dme.read_bytes(self.addr + OFF_MP7X, 6)))))
                self.ext = w["ext"] == 1
                if w["magic"] != MAGIC or w["version"] != LAYOUT_VERSION:
                    self._unlink("the game stopped or was reset")
                    return dict(self.last_miss, link=self.link_info())
                if not w["app_link"]:
                    self.dme.write_bytes(self.addr + OFF_APP_LINK, b"\x01")
                _port, _inject, humans, lent = struct.unpack(">BBBB", self.dme.read_bytes(self.addr + OFF_PAD_PORT, 4))
                self._port_write()
                w["mg_map"] = self._mg_map(w)
                st = build_state(w, self._spaces(w))
                st["bowser_pad"] = self.pad_cfg.as_dict()
                st["bowser_pad"]["lent_port"] = lent if 1 <= lent <= 4 else 0
                st["bowser_pad"]["direct"] = self.js.status()
                st["bowser_pad"]["synced"] = self.synced()
                pi = dict(self.pump_info)
                if pi:
                    pi["age"] = round(time.time() - pi.pop("at", 0), 1)
                st["bowser_pad"]["pump"] = pi
                st["human_ports"] = ports_from_mask(humans)
                st["link"] = self.link_info(w)
                st["board_asset_id"] = resolve_board_asset_id(w.get("board_custom", 0), w["board"], self._manifest)
                btl = self.read_telemetry()
                st["telemetry"] = btl if btl is not None else self._synth_telemetry(st)
                st["btl1_live"] = btl is not None
                self._check_rumble_events(st)
                return st
            except Exception as exc:
                self._unlink(exc)
                return dict(self.last_miss, link=self.link_info())

    def command(self, name, arg0=0, arg1=0):
        """Non-blocking command write: NEVER holds self.lock while waiting for cmd_ack."""
        with self.cmd_lock:
            self.why = "Not linked to the game yet. Wait until the top line says connected"
            with self.lock:
                if self.addr is None:
                    return False
                try:
                    self._check()
                    phase = self.dme.read_bytes(self.addr + WORK_OFFSETS["phase"], 1)[0]
                except Exception as exc:
                    self._unlink(exc)
                    return False
            self.why = phase_refusal(phase, CMD[name])
            if self.why:
                return False
            self.why = "The game is busy with a scene. Try again in a moment"

            # Poll cmd_seq == cmd_ack WITHOUT holding self.lock during sleep!
            seq = None
            for _ in range(12):
                with self.lock:
                    if self.addr is None:
                        return False
                    try:
                        s, ack = struct.unpack(">II", self.dme.read_bytes(self.addr + OFF_CMD_SEQ, 8))
                    except Exception as exc:
                        self._unlink(exc)
                        return False
                if s == ack:
                    seq = s
                    break
                time.sleep(0.03)
            if seq is None:
                return False

            with self.lock:
                if self.addr is None:
                    return False
                self.why = "Lost the link to the game. Reconnecting..."
                try:
                    self.dme.write_bytes(self.addr + OFF_CMD_TYPE, struct.pack(">BBh", CMD[name], arg0 & 0xFF, arg1))
                    # Single atomic 4-byte write for cmd_seq
                    self.dme.write_bytes(self.addr + OFF_CMD_SEQ, struct.pack(">I", (seq + 1) & 0xFFFFFFFF))
                    return True
                except Exception as exc:
                    self._unlink(exc)
                    return False

    def request(self, name):
        off, value = REQUESTS[name]
        if name == "taunt":
            self.trigger_rumble("laugh")
        with self.lock:
            if self.addr is None:
                return False
            try:
                self._check()
                self.dme.write_bytes(self.addr + off, bytes([value]))
                return True
            except Exception as exc:
                self._unlink(exc)
                return False

    def set_overlay(self, btn):
        self.overlay = (int(btn) & 0x1F7F, time.time())
        return True

    def _pad_write(self, pad, sub):
        self.dme.write_bytes(self.addr + OFF_PAD_BTN, struct.pack(">HbbBB", *pad_payload(*pad)))
        if self.ext:
            self.dme.write_bytes(self.addr + OFF_PAD_SUB, struct.pack(">bb", *sub_payload(*sub)))
        if self._pad_seq is None:
            self._pad_seq = struct.unpack(">I", self.dme.read_bytes(self.addr + OFF_PAD_SEQ, 4))[0]
        self._pad_seq = (self._pad_seq + 1) & 0xFFFFFFFF
        self.dme.write_bytes(self.addr + OFF_PAD_SEQ, struct.pack(">I", self._pad_seq))

    def pad(self, btn, x, y, l, r, sx=0, sy=0):
        with self.lock:
            if self.addr is None:
                return False
            try:
                self._check()
                self._pad_write((btn, x, y, l, r), (sx, sy))
                return True
            except Exception as exc:
                self._unlink(exc)
                return False


class MockGame:
    """Full interactive Practice Mode game with live 30Hz 3D board & minigame telemetry (no Dolphin needed!)."""

    LOOP = 36

    def __init__(self, seed=4, speed=1.0, config: ConfigStore = None, controllers: ControllerManager = None, board_id: str = None):
        self.lock = threading.RLock()
        self.config = config or ConfigStore()
        self.pad_cfg = PadConfig()
        self.pages = PageLinks()
        self.js = controllers or ControllerManager(self.config)
        self.rpad = RemotePads()
        self.ppad = PagePads()
        self.was_synced = False
        self.speed = speed
        self.rnd = random.Random(seed)
        self.why = ""
        self._running = True
        self._rumble_callbacks = []
        self._manifest = load_board_manifest()
        self.board_asset_id = board_id or self.config.get("practice_board", "w01") or "w01"
        self.spaces = []
        self.star_cand = []
        self._by_id = {}

        w = {name: 0 for name in WORK_FIELDS}
        w.update({
            "magic": MAGIC, "version": LAYOUT_VERSION, "active": 1, "wanted": 1,
            "ext": 1, "mg_pages": 15, "mp7_ok": 0xFFFF, "mg_next_no": 0, "mg_filter": 2,
            "space": 1, "bp": 28, "trap_charges": 3, "star_goal": 6, "dice_count": 2,
            "mg_cannon": 0xFF, "turn": 1, "max_turn": 20,
            "space_count": 0, "space_stride": SPACE_SIZE, "star_price": 20,
            "mg_penalty": 0xFF, "board_custom": 0, "sunk_island": 0xFF, "sink_pending": 0xFF,
        })
        for name in MG_FIELDS:
            w[name] = 0
        for i in range(8):
            w["mg_plan%d" % i] = 0xFF
        for i in range(4):
            w["hero_space%d" % i] = 1
            w["hero_coins%d" % i] = 15 + i * 5
            w["hero_char%d" % i] = i
            for j in range(3):
                w["hero_items%d" % (i * 3 + j)] = -1
        self.items = [[0, 10], [5], [0x40, 0x41], [0x20]]
        self.block = 22
        self.w = w
        self.star_slot = 0
        self.pending = None
        self.pad_prev = 0
        self.pad_down = 0
        self.hop_round = -1

        # Live 3D telemetry state (updated at ~30Hz by movement/dice/minigame animations)
        self._tele_frame = 0
        self._active_player = 4
        self._hero_pos = [[0.0, 0.0, 0.0] for _ in range(4)]
        self._hero_yaw = [0.0] * 4
        self._hero_vy = [0.0] * 4
        self._hero_act = ["idle"] * 4
        self._hero_dice = [0] * 4
        self._hero_left = [0] * 4
        self._hero_next = [1] * 4
        self._hero_alive = [True] * 4
        self._bowser_pos = [0.0, 0.0, 0.0]
        self._bowser_yaw = 0.0
        self._bowser_vy = 0.0
        self._bowser_act = "idle"
        self._bowser_aim = [0.0, 0.0, 1.0]
        self._mg_hotspots = []
        self._in_mg = False
        self._board_center = [0.0, 0.0, 0.0]

        self._load_board_spaces(self.board_asset_id)
        threading.Thread(target=self._run, daemon=True, name="mock-game").start()

    def _load_board_spaces(self, board_id: str) -> bool:
        meta = load_board_meta(board_id)
        spaces = []
        if meta and meta.get("spaces"):
            for sp in meta["spaces"]:
                spaces.append({
                    "id": int(sp["id"]),
                    "x": round(float(sp["x"]), 1),
                    "y": round(float(sp.get("y", 0.0)), 1),
                    "z": round(float(sp["z"]), 1),
                    "type": int(sp["type"]),
                    "links": [int(l) for l in (sp.get("links") or [])],
                    "flag": int(sp.get("flag", 0)),
                    "start": bool(sp.get("start", False)),
                    "dead": False,
                })
            mark_dead_ways(spaces)
            self.board_asset_id = board_id
            self.w["board_custom"] = int(meta.get("board_custom", 0))
            self.w["board"] = int(meta.get("board_idx", 0))
            b = meta.get("bounds") or {}
            self._board_center = list(b.get("center") or [0.0, 0.0, 0.0])
        else:
            # Fallback synthetic loop if assets/boards isn't extracted
            for i in range(self.LOOP):
                a = 2 * math.pi * i / self.LOOP
                t = 2 if i % 7 == 3 else (3 if i in (20, 32) else (6 if i % 9 == 5 else 1))
                spaces.append({
                    "id": i + 1, "x": round(900 * math.cos(a), 1), "y": 0.0, "z": round(550 * math.sin(a), 1),
                    "type": t, "links": [(i + 1) % self.LOOP + 1],
                    "flag": 0x80000000 if i == 0 else 0, "start": i == 0, "dead": False,
                })
            self.w["board_custom"] = 0
            self.w["board"] = 0
            self._board_center = [0.0, 0.0, 0.0]

        self.spaces = spaces
        self._by_id = {s["id"]: s for s in spaces}
        self.w["space_count"] = len(spaces)

        # Pick walkable real spaces for start, star candidates, heroes, and Bowser
        real = [s["id"] for s in spaces if not s.get("dead") and s["type"] not in FREE_TYPES and s["links"]]
        if not real:
            real = [s["id"] for s in spaces] or [1]
        start_id = next((s["id"] for s in spaces if s.get("start") and s["links"]), real[0])
        step = max(1, len(real) // 8)
        cands = [real[(i * step) % len(real)] for i in range(8)]
        self.star_cand = cands
        for i in range(8):
            self.w["star_cand%d" % i] = cands[i]
        self.star_slot = 3 % len(cands)
        self.w["star_space"] = cands[self.star_slot]
        self.block = real[min(len(real) - 1, len(real) // 2)]

        # Place heroes spread near start and Bowser across the board so the live 3D view is immediately lively!
        bowser_sp = real[len(real) // 2]
        self.w["space"] = bowser_sp
        self._bowser_pos = self._sp_xyz(bowser_sp)
        self._bowser_act = "idle"
        for i in range(4):
            sid = start_id
            for _ in range(i * 2):
                nxt = self._next_space(sid)
                if nxt:
                    sid = nxt
            self.w["hero_space%d" % i] = sid
            self._hero_pos[i] = self._sp_xyz(sid)
            self._hero_next[i] = self._next_space(sid) or sid
            self._hero_act[i] = "idle"
            self._hero_vy[i] = 0.0
            self._hero_dice[i] = 0
            self._hero_left[i] = 0
        # Clear board-specific traps on switch
        for t in range(TRAP_MAX):
            self.w["trap_space%d" % t] = 0
        self.w["thwomp_space"] = 0
        self._tele_frame += 1
        return True

    def switch_board(self, board_id: str) -> bool:
        with self.lock:
            if not load_board_meta(board_id):
                return False
            return self._load_board_spaces(board_id)

    def _sp_xyz(self, sid):
        sp = self._by_id.get(sid)
        if not sp:
            return [0.0, 0.0, 0.0]
        return [float(sp["x"]), float(sp.get("y", 0.0)), float(sp["z"])]

    def _next_space(self, sid):
        sp = self._by_id.get(sid)
        if not sp:
            return None
        links = [l for l in sp["links"] if l in self._by_id and not self._by_id[l].get("dead")]
        if not links:
            links = [l for l in sp["links"] if l in self._by_id]
        if not links:
            return self.spaces[0]["id"] if self.spaces else None
        return links[0]

    def _animate_step_hero(self, i, from_id, to_id, steps_left):
        p0 = self._sp_xyz(from_id)
        p1 = self._sp_xyz(to_id)
        dx, dz = p1[0] - p0[0], p1[2] - p0[2]
        yaw = math.degrees(math.atan2(dx, dz)) if (dx * dx + dz * dz) > 1e-4 else self._hero_yaw[i]
        frames = max(3, int(10 / max(0.5, min(4.0, self.speed))))
        for f in range(frames):
            if not self._running:
                return
            t = (f + 1) / frames
            hop = math.sin(t * math.pi) * 26.0
            with self.lock:
                self._hero_pos[i] = [
                    p0[0] + (p1[0] - p0[0]) * t,
                    p0[1] + (p1[1] - p0[1]) * t + hop,
                    p0[2] + (p1[2] - p0[2]) * t,
                ]
                self._hero_yaw[i] = yaw
                self._hero_vy[i] = hop
                self._hero_act[i] = "walking"
                self._hero_left[i] = steps_left
                self._hero_next[i] = to_id
                self._tele_frame += 1
            time.sleep(max(0.008, 0.033 / self.speed))

    def _animate_step_bowser(self, from_id, to_id, steps_left):
        p0 = self._sp_xyz(from_id)
        p1 = self._sp_xyz(to_id)
        dx, dz = p1[0] - p0[0], p1[2] - p0[2]
        yaw = math.degrees(math.atan2(dx, dz)) if (dx * dx + dz * dz) > 1e-4 else self._bowser_yaw
        frames = max(3, int(10 / max(0.5, min(4.0, self.speed))))
        for f in range(frames):
            if not self._running:
                return
            t = (f + 1) / frames
            hop = math.sin(t * math.pi) * 34.0
            with self.lock:
                self._bowser_pos = [
                    p0[0] + (p1[0] - p0[0]) * t,
                    p0[1] + (p1[1] - p0[1]) * t + hop,
                    p0[2] + (p1[2] - p0[2]) * t,
                ]
                self._bowser_yaw = yaw
                self._bowser_vy = hop
                self._bowser_act = "walking"
                self._tele_frame += 1
            time.sleep(max(0.008, 0.033 / self.speed))

    def stop(self):
        self._running = False

    def add_rumble_callback(self, cb):
        self._rumble_callbacks.append(cb)

    def trigger_rumble(self, kind: str, allow_host: bool = True) -> bool:
        strong, weak, dur = RUMBLE_PATTERNS.get(kind, RUMBLE_PATTERNS["test"])
        ok = False
        remote_active = self.rpad.fresh() or self.ppad.fresh() or self.pages.has_remote()
        if allow_host and not remote_active and self.js.picked():
            try:
                ok = bool(self.js.rumble(strong, weak, dur))
            except Exception:
                pass
        for cb in list(self._rumble_callbacks):
            try:
                cb(kind, strong, weak, dur)
            except Exception:
                pass
        return ok

    def _sleep(self, s):
        end = time.time() + s / self.speed
        while self._running and time.time() < end:
            time.sleep(min(0.05, max(0.005, end - time.time())))

    def _event(self, ev, arg):
        self.w["last_event"], self.w["last_event_arg"] = ev, arg
        self.w["event_seq"] += 1
        rk = EVENT_RUMBLE.get(ev)
        if rk:
            self.trigger_rumble(rk)

    def _refuse(self, cmd, why):
        self._event(41, cmd << 8 | why)

    def _bp(self, n):
        self.w["bp"] = max(0, min(BP_MAX, self.w["bp"] + n))

    def _spend(self, cost, cmd):
        if self.w["bp"] < cost:
            self._event(11, cmd)
            return False
        self._bp(-cost)
        return True

    def _space(self, sid):
        return self.spaces[sid - 1] if 1 <= sid <= len(self.spaces) else None

    def _within(self, frm, target, steps):
        frontier = {frm}
        for _ in range(steps + 1):
            if target in frontier:
                return True
            frontier = {l for s in frontier for l in self._space(s)["links"]}
        return False

    def _sync(self):
        w = self.w
        w["team_stars"] = sum(w["hero_stars%d" % i] for i in range(4))
        for i in range(4):
            for j in range(3):
                it = self.items[i][j] if j < len(self.items[i]) and w["peek"] & 1 else -1
                w["hero_items%d" % (i * 3 + j)] = it
        w["block_space"] = self.block if w["peek"] & 2 else 0

    def _take_coins(self, hero, n):
        k = "hero_coins%d" % hero
        got = min(n, self.w[k])
        self.w[k] -= got
        return got

    def _plan_cmd(self, name, a0, a1):
        w = self.w
        cid = CMD[name]
        if name == "place_trap":
            sp = self._space(a1)
            slots = [i for i in range(TRAP_MAX) if w["trap_space%d" % i] == 0]
            dupe = any(w["trap_space%d" % i] == a1 for i in range(TRAP_MAX))
            why = 1 if not w["trap_charges"] else 3 if not slots else 4 if not sp or sp["type"] not in (1, 2) else 2 if dupe else 0
            if why:
                self._refuse(cid, why)
            elif self._spend(COSTS["trap"], cid):
                w["trap_space%d" % slots[0]] = a1
                w["trap_type%d" % slots[0]] = a0 if a0 < len(TRAP_TYPES) else 0
                w["trap_charges"] -= 1
                self._event(3, a1)
        elif name == "dice_plus":
            if w["dice_count"] >= (4 if w["turn"] > w["max_turn"] - 5 else 3):
                self._refuse(cid, 23)
            elif self._spend(COSTS["dice_plus"], cid):
                w["dice_count"] += 1
        elif name == "star_tax":
            if w["star_price"] != 20:
                self._refuse(cid, 8)
            elif self._spend(COSTS["star_tax"], cid):
                w["star_price"] = 30
                self._event(12, 30)
        elif name == "star_shuffle":
            near = [i for i in range(4) if self._within(w["hero_space%d" % i], w["star_space"], 5)]
            why = 9 if w["cd_shuffle"] else 12 if a0 > 7 else 10 if a0 == self.star_slot else 0
            if why:
                self._refuse(cid, why)
            elif near:
                self._event(40, near[0])
            elif self._spend(COSTS["star_shuffle"], cid):
                self.star_slot = a0
                w["star_space"] = self.star_cand[a0]
                w["cd_shuffle"] = 3
                self._event(13, w["star_space"])
        elif name == "thwomp":
            sp = self._space(a1)
            why = 13 if w["thwomp_space"] else 25 if not sp else 14 if a1 == w["star_space"] else 0
            if why:
                self._refuse(cid, why)
            elif sp["type"] in FREE_TYPES:
                self._event(29, a1)
            elif self._spend(COSTS["thwomp"], cid):
                w["thwomp_space"] = a1
                self._event(14, a1)
        elif name == "peek":
            bit = 1 if a0 == 0 else 2
            if w["peek"] & bit:
                self._refuse(cid, 17)
            elif self._spend(COSTS["peek"], cid):
                w["peek"] |= bit
        elif name == "penalty":
            if w.get("mg_penalty", 0xFF) < 3 or a0 > 2:
                self._refuse(cid, 25 if a0 > 2 else 22)
            elif self._spend(COSTS["penalty"], cid):
                w["mg_penalty"] = a0
        elif name == "mg_pick":
            no = a1 if a0 == MG_BYNO else 0
            if w["cd_mg_pick"] or (
                a0 not in (1, 2)
                and not (a0 == MG_BYNO and no in MG_INFO)
                and (a0 == MG_BYNO or a0 < 100 or 300 + a0 not in MG_INFO)
            ):
                self._refuse(cid, 9 if w["cd_mg_pick"] else 21)
            elif self._spend(COSTS["mg_pick"], cid):
                w["mg_next"] = a0
                w["mg_next_no"] = no
                w["cd_mg_pick"] = 2
        self._sync()

    def _wait(self, phase, want, timeout):
        with self.lock:
            self.w["phase"] = phase
            self.pending = None
        end = time.time() + timeout / self.speed
        while self._running and time.time() < end:
            with self.lock:
                cmd, self.pending = self.pending, None
                if cmd:
                    name = cmd[0]
                    if name == want or (want == "reroll" and name == "keep"):
                        return cmd
                    if phase == 1:
                        self._plan_cmd(*cmd)
                    elif CMD[name] in PLAN_CMDS:
                        self._refuse(CMD[name], 24)
            time.sleep(0.02)
        return None

    def _hero_turn(self, i):
        rnd, w = self.rnd, self.w
        k = "hero_space%d" % i
        roll = rnd.randint(2, 9)

        # 1. Floating spinning 3D Dice Block above hero
        with self.lock:
            self._active_player = i
            self._hero_act[i] = "dice_spinning"
            self._hero_left[i] = 0
        spin_frames = max(4, int(22 / max(0.5, min(5.0, self.speed))))
        for f in range(spin_frames):
            if not self._running:
                return
            with self.lock:
                self._hero_dice[i] = ((f * 3) % 10) + 1
                self._tele_frame += 1
            time.sleep(max(0.01, 0.04 / self.speed))

        # 2. Hero jumps in a crisp arc to hit the spinning 3D Dice Block!
        base_pos = self._sp_xyz(w[k])
        hit_frames = max(4, int(14 / max(0.5, min(5.0, self.speed))))
        for f in range(hit_frames):
            if not self._running:
                return
            t = (f + 1) / hit_frames
            arc = math.sin(t * math.pi) * 145.0
            with self.lock:
                self._hero_act[i] = "dice_hit"
                self._hero_dice[i] = roll
                self._hero_left[i] = roll
                self._hero_vy[i] = arc
                self._hero_pos[i] = [base_pos[0], base_pos[1] + arc, base_pos[2]]
                self._tele_frame += 1
            time.sleep(max(0.008, 0.032 / self.speed))

        # 3. Walk step-by-step across real 3D spaces!
        steps_left = roll
        for _ in range(roll):
            if not self._running:
                return
            with self.lock:
                cur_id = w[k]
                nxt_id = self._next_space(cur_id) or cur_id
            self._animate_step_hero(i, cur_id, nxt_id, steps_left)
            steps_left -= 1
            with self.lock:
                w[k] = nxt_id
                self._hero_left[i] = steps_left
                if w[k] == w["thwomp_space"]:
                    self._bp(self._take_coins(i, 10))
                    self._event(15, i)
                if w[k] == w["star_space"] and w["hero_coins%d" % i] >= w["star_price"]:
                    w["hero_coins%d" % i] -= w["star_price"]
                    w["hero_stars%d" % i] += 1
                    w["star_price"] = 20
                    self._hero_act[i] = "celebrating"
                self._sync()

        with self.lock:
            self._hero_pos[i] = self._sp_xyz(w[k])
            self._hero_vy[i] = 0.0
            self._hero_left[i] = 0
            self._hero_dice[i] = 0
            self._hero_act[i] = "idle"
            self._tele_frame += 1
            for t in range(TRAP_MAX):
                if w["trap_space%d" % t] == w[k]:
                    w["trap_space%d" % t] = 0
                    if w["trap_type%d" % t] == 1 and self.items[i]:
                        self.items[i].pop()
                        self._event(19, i)
                    else:
                        self._bp(self._take_coins(i, 10))
                        self._event(4, i)
            sp_cur = self._space(w[k])
            gift = bool(sp_cur and sp_cur["type"] == 3)
            if gift:
                w["gift_hero"] = i
            self._sync()
        if gift:
            with self.lock:
                w["choice_count"] = 6
            cmd = self._wait(14, "choose", 12)
            with self.lock:
                effect = cmd[1] if cmd and cmd[1] < 6 else rnd.randrange(6)
                w["choice_count"] = 0
                if effect == 5:
                    self._bp(8)
                elif effect == 4:
                    self._bp(sum(self._take_coins(h, 5) for h in range(4)))
                elif effect == 3:
                    w[k] = self.spaces[0]["id"]
                    self._hero_pos[i] = self._sp_xyz(w[k])
                elif effect == 2 and self.items[i]:
                    self.items[i].pop()
                elif effect == 1 and w["space"] != w[k]:
                    w[k], w["space"] = w["space"], w[k]
                    self._hero_pos[i] = self._sp_xyz(w[k])
                    self._bowser_pos = self._sp_xyz(w["space"])
                else:
                    self._bp(self._take_coins(i, 10))
                self._event(16, i)
                w["phase"] = 0
        with self.lock:
            w["hero_coins%d" % i] += 3
            self._sync()

    def _roll(self):
        w = self.w
        dice = [self.rnd.randint(1, 10) for _ in range(w["dice_count"])] + [0, 0, 0, 0]
        w["dice0"], w["dice1"], w["dice2"], w["dice4"] = dice[:4]
        w["roll_left"] = sum(dice)

    def _bowser_turn(self):
        rnd, w = self.rnd, self.w
        with self.lock:
            self._active_player = 4
            self._bowser_act = "idle"
            w["round"] += 1
            w["thwomp_space"] = 0
            w["peek"] = 0
            w["rerolled"] = 0
            w["dice_count"] = 3 if w["turn"] > w["max_turn"] - 5 else 2
            w["dice0"] = w["dice1"] = w["dice2"] = w["dice4"] = 0
            self._sync()
            self._event(1, w["round"])
        self._wait(1, "end_plan", 45)
        with self.lock:
            self._bowser_act = "dice_spinning"
            self._tele_frame += 1
        self._wait(2, "roll", 20)
        with self.lock:
            self._roll()
            self._bowser_act = "dice_hit"
            self._tele_frame += 1
            self._event(2, w["roll_left"])
            can_reroll = w["bp"] >= COSTS["reroll"]
        if can_reroll:
            cmd = self._wait(8, "reroll", 8)
            if cmd and cmd[0] == "reroll":
                with self.lock:
                    self._bp(-COSTS["reroll"])
                    self._roll()
                    w["rerolled"] = 1
                    self._event(18, w["roll_left"])
        while self._running:
            with self.lock:
                if w["roll_left"] <= 0:
                    break
                cur_sp = w["space"]
                sp_obj = self._space(cur_sp)
                links = [l for l in (sp_obj["links"] if sp_obj else []) if l in self._by_id and not self._by_id[l].get("dead")]
                if not links:
                    links = [self._next_space(cur_sp) or cur_sp]
            if len(links) > 1:
                with self.lock:
                    w["choice_count"] = len(links)
                    for i in range(4):
                        w["choice_space%d" % i] = links[i] if i < len(links) else 0
                cmd = self._wait(3, "choose", 15)
                nxt = links[cmd[1]] if cmd and cmd[1] < len(links) else rnd.choice(links)
                with self.lock:
                    w["choice_count"] = 0
            else:
                nxt = links[0]
            with self.lock:
                w["phase"] = 4
            self._animate_step_bowser(cur_sp, nxt, w["roll_left"])
            with self.lock:
                w["space"] = nxt
                w["roll_left"] -= 1
                caught = [i for i in range(4) if w["hero_space%d" % i] == nxt]
            if len(caught) > 1:
                with self.lock:
                    w["choice_count"] = len(caught)
                    for i in range(4):
                        w["choice_space%d" % i] = caught[i] if i < len(caught) else 0
                cmd = self._wait(11, "choose", 15)
                caught = [caught[cmd[1]] if cmd and cmd[1] < len(caught) else rnd.choice(caught)]
                with self.lock:
                    w["choice_count"] = 0
                    w["phase"] = 4
            with self.lock:
                for i in caught:
                    if w["hero_stars%d" % i] > 0:
                        w["hero_stars%d" % i] -= 1
                        w["vault_stars"] += 1
                        self._event(5, i)
                    else:
                        self._bp(self._take_coins(i, 20))
                        self._event(6, i)
                if caught:
                    w["roll_left"] = 0
                self._sync()
        with self.lock:
            self._bowser_pos = self._sp_xyz(w["space"])
            self._bowser_vy = 0.0
            self._bowser_act = "idle"
            self._tele_frame += 1
            sp_end = self._space(w["space"])
            t = sp_end["type"] if sp_end else 1
            self._bp({1: 1, 2: 3, 3: 5}.get(t, 0) + 3)
            w["trap_charges"] = min(4, w["trap_charges"] + 1)
            w["cd_shuffle"] = max(0, w["cd_shuffle"] - 1)
            w["cd_mg_pick"] = max(0, w["cd_mg_pick"] - 1)
            w["phase"] = 0

    def _minigame(self):
        rnd, w = self.rnd, self.w
        with self.lock:
            which = w["mg_next"]
            no_picked = w.get("mg_next_no", 0)
            if which == MG_BYNO and no_picked in MG_INFO:
                no = no_picked
                style = MG_INFO[no]["style"]
            elif which in (1, 2):
                no = 418 if which == 1 else 440
                style = "own"
            elif which >= 100 and (300 + which) in MG_INFO:
                no = 300 + which
                style = MG_INFO[no]["style"]
            else:
                no = rnd.choice([418, 440, 403, 409, 422, 460, 764, 712])
                style = MG_INFO[no]["style"]
            w["mg_next"] = 0
            w["mg_next_no"] = 0
            w["phase"] = 6
            w["mg_cannon"] = 0xFF

        self.trigger_rumble("mg_start")
        if style == "own" and no == 418:
            with self.lock:
                w.update({"mg_no": 418, "pad_live": 1})
            used = set()
            for _ in range(3):
                cmd = self._wait(5, "pick_cannon", 5)
                free = [c for c in range(4) if c not in used]
                c = cmd[1] if cmd and cmd[1] in free else free[0]
                used.add(c)
                with self.lock:
                    w["mg_cannon"] = c
                    w["phase"] = 6
                self._sleep(1.0)
            with self.lock:
                self._bp(10)
                self._event(7, 0)
                w.update({"mg_no": 0, "phase": 0, "pad_live": 0})
            return

        if style == "own" and no == 440:
            with self.lock:
                w["mg_no"] = 440
            for plungers in (5, 4, 3):
                with self.lock:
                    w["choice_count"] = plungers
                cmd = self._wait(10, "pick_cannon", 6)
                with self.lock:
                    w["mg_cannon"] = cmd[1] if cmd and cmd[1] < plungers else 0
                    w["choice_count"] = 0
                    w["phase"] = 6
                self._sleep(1.0)
            with self.lock:
                self._bp(6)
                w.update({"mg_no": 0, "phase": 0})
            return

        # Hazard / MP5 / MP6 / MP7 live demo with Bowser-POV 3D arena telemetry
        with self.lock:
            self._in_mg = True
            self._hero_alive = [True, True, True, True]
            w.update({"mg_no": no, "mg_style": 1, "phase": 12, "pad_live": 1})
            for i in range(8):
                w["mg_plan%d" % i] = 0xFF
            for i in range(4):
                w["mg_info%d" % i] = 0
        standing = 4
        for t in range(32):
            if not self._running:
                return
            ang = t * 0.28
            with self.lock:
                w["mg_info0"] = max(1, 30 - t)
                w["mg_info1"] = min(30, t)
                w["mg_info2"] = 3
                w["mg_info3"] = standing
                self._bowser_yaw = math.degrees(math.sin(ang * 0.7) * 0.65)
                self._bowser_aim = [round(math.sin(ang * 0.7) * 500, 1), 40.0, round(math.cos(ang * 0.7) * 500, 1)]
                self._mg_hotspots = [
                    {"id": k, "kind": "hazard", "flags": 1, "pos": [
                        round(math.cos(ang + k * 2.1) * 420.0, 1), 35.0, round(math.sin(ang * 1.2 + k * 2.1) * 320.0, 1)
                    ]}
                    for k in range(3)
                ]
                if standing > 0 and t > 6 and rnd.random() < 0.08:
                    standing -= 1
                    self._hero_alive[standing] = False
                self._tele_frame += 1
            self._sleep(0.25)
        with self.lock:
            self._in_mg = False
            self._mg_hotspots = []
            self._hero_alive = [True, True, True, True]
            self._bp(10 if standing <= 0 else 2)
            self._event(30, standing)
            w.update({"mg_no": 0, "mg_style": 0, "phase": 0, "pad_live": 0})

    def _run(self):
        # Start immediately on Bowser's Plan phase so Practice Mode is instantly fun to test!
        while self._running:
            self._bowser_turn()
            if not self._running:
                return
            self._minigame()
            if not self._running:
                return
            for i in range(4):
                if not self._running:
                    return
                self._hero_turn(i)
                self._sleep(0.35)
            with self.lock:
                self._sync()
                if self.w["team_stars"] >= self.w["star_goal"]:
                    self.w["winner"] = 1
                    self.w["phase"] = 7
                    self._event(9, 0)
                    return
                if self.w["turn"] >= self.w["max_turn"]:
                    self.w["winner"] = 2
                    self.w["phase"] = 7
                    self._event(20, 0)
                    return
                self.w["turn"] += 1

    def synced(self) -> bool:
        return self.pages.synced() or self.js.picked() or self.rpad.fresh() or self.ppad.fresh()

    def _build_mock_telemetry(self) -> dict:
        w = self.w
        now_t = time.time()
        in_mg = self._in_mg or w["phase"] in (5, 6, 10, 12)
        star_sp = w["star_space"]
        star_xyz = self._sp_xyz(star_sp)
        star_xyz[1] += 110.0

        players = []
        for i in range(4):
            if in_mg:
                a = now_t * (1.2 + i * 0.25) + i * 1.57
                r = 340.0 + 140.0 * math.sin(now_t * 0.9 + i)
                pos = [round(math.cos(a) * r, 1), 0.0, round(math.sin(a) * r - 120.0, 1)]
                yaw = round(math.degrees(a + 1.57), 1)
                act = "walking" if self._hero_alive[i] else "out"
            else:
                pos = [round(v, 1) for v in self._hero_pos[i]]
                yaw = round(self._hero_yaw[i], 1)
                act = self._hero_act[i]
            sp_g = self._sp_xyz(w["hero_space%d" % i])[1]
            players.append({
                "index": i,
                "pos": pos,
                "yaw": yaw,
                "vel_y": round(self._hero_vy[i], 1),
                "ground_y": round(sp_g, 1),
                "char_id": w["hero_char%d" % i],
                "action": act,
                "action_id": 0,
                "dice_val": self._hero_dice[i],
                "spaces_left": self._hero_left[i],
                "space_curr": w["hero_space%d" % i],
                "space_next": self._hero_next[i],
                "flags": 3 if self._hero_alive[i] else 1,
                "visible": True,
                "alive": bool(self._hero_alive[i]),
                "mega": False, "mini": False, "suit": False,
                "dice_count": 1,
                "anim_frame": self._tele_frame & 0xFFFF,
                "scale": 1.0,
            })

        bpos = [0.0, 40.0, 620.0] if in_mg else [round(v, 1) for v in self._bowser_pos]
        hotspots = list(self._mg_hotspots) if in_mg else []
        if not in_mg:
            for t in range(TRAP_MAX):
                ts = w["trap_space%d" % t]
                if ts > 0:
                    hotspots.append({"id": ts, "kind": "trap", "flags": w["trap_type%d" % t], "pos": self._sp_xyz(ts)})
            if w["thwomp_space"] > 0:
                hotspots.append({"id": w["thwomp_space"], "kind": "thwomp", "flags": 1, "pos": self._sp_xyz(w["thwomp_space"])})

        return {
            "source": "mock_btl1",
            "frame": self._tele_frame,
            "overlay_id": 0,
            "game_mode": "minigame" if in_mg else "board",
            "active_player": self._active_player,
            "board_id": w["board"],
            "board_custom": w.get("board_custom", 0),
            "mg_no": w.get("mg_no", 0),
            "camera": {
                "pos": [self._board_center[0], self._board_center[1] + 2800.0, self._board_center[2] + 2400.0],
                "target": list(self._board_center),
                "fov": 38.0,
            },
            "star": {"pos": star_xyz, "space": star_sp, "visible": star_sp > 0},
            "bowser": {
                "pos": bpos,
                "yaw": round(self._bowser_yaw, 1),
                "target": list(self._board_center),
                "action": "celebrating" if in_mg else self._bowser_act,
                "action_id": 0,
                "dice_val": w["dice0"] + w["dice1"] + w["dice2"] + w.get("dice4", 0),
                "steps_left": w["roll_left"],
                "flags": 3 if in_mg else 1,
                "visible": True,
                "aiming": in_mg,
                "attacking": False,
                "aim": list(self._bowser_aim),
                "anim_frame": self._tele_frame,
            },
            "players": players,
            "mg_arena": {"center": [0.0, 0.0, 0.0], "radius": 780.0},
            "hotspots": hotspots,
        }

    def state(self):
        with self.lock:
            self.w["frame"] += 1
            st = build_state(dict(self.w), self.spaces)
            tele = self._build_mock_telemetry()
            bid = self.board_asset_id
        st["mock"] = True
        st["board_asset_id"] = bid
        st["telemetry"] = tele
        st["btl1_live"] = True
        st["bowser_pad"] = self.pad_cfg.as_dict()
        st["bowser_pad"]["lent_port"] = 0
        st["bowser_pad"]["direct"] = self.js.status()
        st["bowser_pad"]["synced"] = self.synced()
        st["human_ports"] = [1]
        synced = self.synced()
        self.was_synced = self.was_synced or synced
        w = self.w
        st["link"] = link_dict(
            "linked", self.js.status(), synced, False, self.was_synced,
            bool(w["mg_no"]), PHASES[w["phase"]] if w["phase"] < len(PHASES) else "",
        )
        return st

    def command(self, name, arg0=0, arg1=0):
        with self.lock:
            if name == "mg_live":
                if self.w["phase"] == 12 and 0 <= arg0 < 8:
                    self.w["mg_plan%d" % arg0] = arg1 & 0xFF
                return True
            self.why = phase_refusal(self.w["phase"], CMD[name])
            if self.why:
                return False
            self.pending = (name, arg0, arg1)
        return True

    def request(self, name):
        with self.lock:
            if name == "pause" and self.w["phase"] not in (5, 6, 7, 10, 12):
                self.w["dbg_pause"] = 1
            elif name == "unpause":
                self.w["dbg_pause"] = 0
            elif name == "taunt":
                self.trigger_rumble("laugh")
        return True

    def pad(self, btn, x, y, l, r, sx=0, sy=0):
        btn, x, y, l, r = pad_payload(btn, x, y, l, r)
        with self.lock:
            w = self.w
            w["pad_btn"], w["pad_stk_x"], w["pad_stk_y"], w["pad_trig_l"], w["pad_trig_r"] = btn, x, y, l, r
            w["pad_seq"] = (w["pad_seq"] + 1) & 0xFFFFFFFF
            self.pad_down |= btn & ~self.pad_prev
            self.pad_prev = btn
        return True

    def set_overlay(self, btn):
        return self.pad(btn, 0, 0, 0, 0)
