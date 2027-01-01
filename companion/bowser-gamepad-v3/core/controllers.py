"""Unified All-Controller Engine + Rumble + Presets + Custom Remapping.

Supports:
- Linux /dev/input/event* (evdev ioctl + EVIOCSFF rumble)
- Linux /dev/input/js* (joystick fallback)
- Linux GameCube USB Adapter (057e:0337 via /dev/hidraw*)
- Windows XInput (xinput1_4 / 1_3 / 9_1_0 + XInputSetState rumble)
- Windows WinMM (joyGetPosEx fallback for Switch Pro / DualSense / DualShock / GameCube adapters)

Strict Bowser Sync Semantics:
- A merely detected/unclaimed controller NEVER sets picked()=True (pad_synced=0).
- Only an explicitly claimed controller (Start/A claim or Host Panel Claim) sets picked()=True.
"""
import os
import select
import struct
import threading
import time

from .config import ConfigStore
from .protocol import STICK_MAX, pad_payload, pad_raw, sub_payload

# GameCube button bits (matching bowser_mode.h / PAD_BUTTON_*)
GC_LEFT = 0x0001
GC_RIGHT = 0x0002
GC_DOWN = 0x0004
GC_UP = 0x0008
GC_Z = 0x0010
GC_R = 0x0020
GC_L = 0x0040
GC_A = 0x0100
GC_B = 0x0200
GC_X = 0x0400
GC_Y = 0x0800
GC_START = 0x1000

# Logical button names (canonical order -> JsPads index 0..7 + dpad)
LOGICAL_BTNS = ("a", "b", "x", "y", "lb", "rb", "back", "start", "up", "down", "left", "right")
LOGICAL_TO_GC = {
    "a": GC_A, "b": GC_B, "x": GC_X, "y": GC_Y,
    "lb": GC_L, "rb": GC_Z, "back": 0, "start": GC_START,
    "up": GC_UP, "down": GC_DOWN, "left": GC_LEFT, "right": GC_RIGHT,
}
LOGICAL_TO_JS = {"a": 0, "b": 1, "x": 2, "y": 3, "lb": 4, "rb": 5, "back": 6, "start": 7}

# Presets remap physical button names -> logical GC actions
PRESETS = {
    "xbox": {
        "label": "Xbox / Steam Deck",
        "map": {"a": "a", "b": "b", "x": "x", "y": "y", "lb": "lb", "rb": "rb", "back": "back", "start": "start"},
    },
    "gamecube": {
        "label": "GameCube",
        "map": {"a": "a", "b": "b", "x": "x", "y": "y", "lb": "lb", "rb": "rb", "back": "back", "start": "start"},
    },
    "switch": {
        "label": "Nintendo Switch",
        # Switch physical East=A, South=B, North=X, West=Y -> remap to GC A/B/X/Y feel
        "map": {"a": "b", "b": "a", "x": "y", "y": "x", "lb": "lb", "rb": "rb", "back": "back", "start": "start"},
    },
    "playstation": {
        "label": "PlayStation (DualSense / DS4)",
        # Cross=A, Circle=B, Square=X, Triangle=Y
        "map": {"a": "a", "b": "b", "x": "x", "y": "y", "lb": "lb", "rb": "rb", "back": "back", "start": "start"},
    },
}

# VID:PID auto-detection table
def detect_preset(name: str, vid: int = 0, pid: int = 0) -> str:
    nm = (name or "").lower()
    if vid == 0x057E and pid == 0x0337:
        return "gamecube"
    if "gamecube" in nm or "wup-028" in nm or "mayflash" in nm and "gc" in nm:
        return "gamecube"
    if vid == 0x057E or "nintendo" in nm or "switch" in nm or "pro controller" in nm or "joy-con" in nm:
        return "switch"
    if vid == 0x054C or "dualsense" in nm or "dualshock" in nm or "playstation" in nm or "sony" in nm:
        return "playstation"
    return "xbox"


def make_controller_key(name: str, vid: int = 0, pid: int = 0) -> str:
    if vid and pid:
        return "%04x:%04x:%s" % (vid, pid, (name or "pad").strip().lower()[:40])
    return (name or "controller").strip().lower()[:48]


# ---------------------------------------------------------------------------
# Linux Evdev ioctl helpers (pure Python, zero python-evdev dependency!)
# ---------------------------------------------------------------------------
_IOC_WRITE = 1
_IOC_READ = 2


def _ioc(direction, typ, nr, size):
    return (direction << 30) | (size << 16) | (ord(typ) << 8) | nr


def _ior(typ, nr, size):
    return _ioc(_IOC_READ, typ, nr, size)


def _iow(typ, nr, size):
    return _ioc(_IOC_WRITE, typ, nr, size)


EV_SYN = 0x00
EV_KEY = 0x01
EV_ABS = 0x03
EV_FF = 0x15

FF_RUMBLE = 0x50
_FF_EFFECT_SIZE = 48 if struct.calcsize("@P") == 8 else 44
EVIOCGNAME_128 = _ior("E", 0x06, 128)
EVIOCGID = _ior("E", 0x02, 8)
EVIOCSFF = _iow("E", 0x80, _FF_EFFECT_SIZE)
EVIOCRMFF = _iow("E", 0x81, 4)

# Linux gamepad BTN_* codes -> canonical physical button name
EVDEV_BTN_MAP = {
    0x130: "a",      # BTN_SOUTH / BTN_A
    0x131: "b",      # BTN_EAST / BTN_B
    0x133: "x",      # BTN_NORTH / BTN_X (Xbox X is 0x133 on xpad)
    0x134: "y",      # BTN_WEST / BTN_Y
    0x136: "lb",     # BTN_TL
    0x137: "rb",     # BTN_TR
    0x138: "lt_btn", # BTN_TL2
    0x139: "rt_btn", # BTN_TR2
    0x13A: "back",   # BTN_SELECT
    0x13B: "start",  # BTN_START
    0x13C: "back",   # BTN_MODE
    0x220: "up",     # BTN_DPAD_UP
    0x221: "down",   # BTN_DPAD_DOWN
    0x222: "left",   # BTN_DPAD_LEFT
    0x223: "right",  # BTN_DPAD_RIGHT
}

ABS_X, ABS_Y, ABS_Z = 0x00, 0x01, 0x02
ABS_RX, ABS_RY, ABS_RZ = 0x03, 0x04, 0x05
ABS_HAT0X, ABS_HAT0Y = 0x10, 0x11

# Standard input_event format on 64-bit vs 32-bit Linux
_TIME_T_FMT = "q" if struct.calcsize("P") == 8 else "i"
INPUT_EVENT_STRUCT = struct.Struct(_TIME_T_FMT + _TIME_T_FMT + "HHi")


class PadDeviceState:
    """Normalized physical state of one connected controller."""

    def __init__(self, dev_id: str, name: str, backend: str, vid: int = 0, pid: int = 0, rumble_ok: bool = False):
        self.dev_id = dev_id
        self.name = name
        self.backend = backend
        self.vid = vid
        self.pid = pid
        self.key = make_controller_key(name, vid, pid)
        self.rumble_ok = rumble_ok
        self.buttons = {}       # physical btn name -> bool
        self.lx = 0.0           # -1..1 (right positive)
        self.ly = 0.0           # -1..1 (up positive)
        self.rx = 0.0           # -1..1 (right positive)
        self.ry = 0.0           # -1..1 (up positive)
        self.lt = 0.0           # 0..1
        self.rt = 0.0           # 0..1
        self.hat_x = 0          # -1, 0, 1
        self.hat_y = 0          # -1, 0, 1 (up = -1 in Linux hat)
        self.last_press_at = 0.0
        self.last_claim_press_at = 0.0
        self.connected = True
        self._evdev_fd = None
        self._xinput_idx = None


class ControllerManager:
    """Unified multi-backend controller manager with presets, custom remapping, and rumble."""

    HOLD_FRESH = 7.0

    def __init__(self, config: ConfigStore = None):
        self.config = config or ConfigStore()
        self.lock = threading.RLock()
        self.devices_map = {}   # dev_id -> PadDeviceState
        self.choice = "auto"    # "" off, "auto", or explicit dev_id
        self.hint = ""
        self.hint_sticky = ""
        self.swap_xy = False
        self.hold = False
        self.hold_at = 0.0
        self.claimed_id = None
        self.how = ""           # "claim", "saved", "path", ""
        self.lost_info = None   # {"key": ..., "name": ...}
        self.error = ""
        self.running = True
        self._watching = set()
        self._xinput_get = None
        self._xinput_set = None
        self._winmm_get = None
        self._winmm_caps = None
        self._saved = self.config.get("claimed_controller")
        self._start_backends()

    def _start_backends(self):
        if os.name == "nt":
            self._init_windows_backends()
            threading.Thread(target=self._windows_loop, daemon=True, name="ctrl-win").start()
        else:
            threading.Thread(target=self._linux_scan_loop, daemon=True, name="ctrl-linux").start()

    # -- Windows backends (XInput + WinMM fallback) -------------------------
    def _init_windows_backends(self):
        try:
            import ctypes
            from ctypes import wintypes

            class XGamepad(ctypes.Structure):
                _fields_ = [
                    ("wButtons", wintypes.WORD), ("bLeftTrigger", ctypes.c_ubyte),
                    ("bRightTrigger", ctypes.c_ubyte), ("sThumbLX", ctypes.c_short),
                    ("sThumbLY", ctypes.c_short), ("sThumbRX", ctypes.c_short),
                    ("sThumbRY", ctypes.c_short),
                ]

            class XState(ctypes.Structure):
                _fields_ = [("dwPacketNumber", wintypes.DWORD), ("Gamepad", XGamepad)]

            class XVibration(ctypes.Structure):
                _fields_ = [("wLeftMotorSpeed", wintypes.WORD), ("wRightMotorSpeed", wintypes.WORD)]

            dll = None
            for name in ("xinput1_4", "xinput1_3", "xinput9_1_0"):
                try:
                    dll = ctypes.WinDLL(name)
                    break
                except OSError:
                    continue
            if dll is not None:
                fn_get = dll.XInputGetState
                fn_get.argtypes = [wintypes.DWORD, ctypes.POINTER(XState)]
                fn_get.restype = wintypes.DWORD

                def xget(i):
                    st = XState()
                    if fn_get(i, ctypes.byref(st)) != 0:
                        return None
                    g = st.Gamepad
                    return (g.wButtons, g.bLeftTrigger, g.bRightTrigger, g.sThumbLX, g.sThumbLY, g.sThumbRX, g.sThumbRY)

                self._xinput_get = xget
                try:
                    fn_set = dll.XInputSetState
                    fn_set.argtypes = [wintypes.DWORD, ctypes.POINTER(XVibration)]
                    fn_set.restype = wintypes.DWORD

                    def xset(i, strong, weak):
                        v = XVibration(int(max(0.0, min(1.0, strong)) * 65535), int(max(0.0, min(1.0, weak)) * 65535))
                        fn_set(i, ctypes.byref(v))

                    self._xinput_set = xset
                except Exception:
                    pass
        except Exception:
            pass

        # WinMM fallback for Switch Pro, DualSense, DualShock, GameCube adapters on Windows
        try:
            import ctypes
            from ctypes import wintypes

            class JOYINFOEX(ctypes.Structure):
                _fields_ = [
                    ("dwSize", wintypes.DWORD), ("dwFlags", wintypes.DWORD),
                    ("dwXpos", wintypes.DWORD), ("dwYpos", wintypes.DWORD),
                    ("dwZpos", wintypes.DWORD), ("dwRpos", wintypes.DWORD),
                    ("dwUpos", wintypes.DWORD), ("dwVpos", wintypes.DWORD),
                    ("dwButtons", wintypes.DWORD), ("dwButtonNumber", wintypes.DWORD),
                    ("dwPOV", wintypes.DWORD), ("dwReserved1", wintypes.DWORD),
                    ("dwReserved2", wintypes.DWORD),
                ]

            class JOYCAPSW(ctypes.Structure):
                _fields_ = [
                    ("wMid", wintypes.WORD), ("wPid", wintypes.WORD),
                    ("szPname", ctypes.c_wchar * 32),
                    ("wXmin", wintypes.UINT), ("wXmax", wintypes.UINT),
                    ("wYmin", wintypes.UINT), ("wYmax", wintypes.UINT),
                    ("wZmin", wintypes.UINT), ("wZmax", wintypes.UINT),
                    ("wNumButtons", wintypes.UINT), ("wPeriodMin", wintypes.UINT),
                    ("wPeriodMax", wintypes.UINT), ("wRmin", wintypes.UINT),
                    ("wRmax", wintypes.UINT), ("wUmin", wintypes.UINT),
                    ("wUmax", wintypes.UINT), ("wVmin", wintypes.UINT),
                    ("wVmax", wintypes.UINT), ("wCaps", wintypes.UINT),
                    ("wMaxAxes", wintypes.UINT), ("wNumAxes", wintypes.UINT),
                    ("wMaxButtons", wintypes.UINT), ("szRegKey", ctypes.c_wchar * 32),
                    ("szOEMVxD", ctypes.c_wchar * 260),
                ]

            winmm = ctypes.WinDLL("winmm")
            f_get = winmm.joyGetPosEx
            f_get.argtypes = [wintypes.UINT, ctypes.POINTER(JOYINFOEX)]
            f_get.restype = wintypes.UINT
            f_caps = winmm.joyGetDevCapsW
            f_caps.argtypes = [wintypes.UINT, ctypes.POINTER(JOYCAPSW), wintypes.UINT]
            f_caps.restype = wintypes.UINT

            def wget(i):
                ji = JOYINFOEX()
                ji.dwSize = ctypes.sizeof(JOYINFOEX)
                ji.dwFlags = 0xFF
                if f_get(i, ctypes.byref(ji)) != 0:
                    return None
                return ji

            def wcaps(i):
                jc = JOYCAPSW()
                if f_caps(i, ctypes.byref(jc), ctypes.sizeof(JOYCAPSW)) != 0:
                    return None
                return (jc.wMid, jc.wPid, jc.szPname.strip())

            self._winmm_get = wget
            self._winmm_caps = wcaps
        except Exception:
            pass

    def _windows_loop(self):
        prev_xi = {}
        while self.running:
            now = time.time()
            seen = set()
            # 1) XInput slots 0..3
            if self._xinput_get:
                for i in range(4):
                    try:
                        s = self._xinput_get(i)
                    except Exception:
                        s = None
                    if s is None:
                        continue
                    dev_id = "xinput%d" % (i + 1)
                    seen.add(dev_id)
                    b, lt, rt, lx, ly, rx, ry = s
                    with self.lock:
                        dev = self.devices_map.get(dev_id)
                        if dev is None:
                            dev = PadDeviceState(dev_id, "Xbox Controller %d" % (i + 1), "xinput", 0x045E, 0x028E, rumble_ok=bool(self._xinput_set))
                            dev._xinput_idx = i
                            self.devices_map[dev_id] = dev
                        dev.connected = True
                        dev.buttons = {
                            "a": bool(b & 0x1000), "b": bool(b & 0x2000),
                            "x": bool(b & 0x4000), "y": bool(b & 0x8000),
                            "lb": bool(b & 0x0100), "rb": bool(b & 0x0200),
                            "back": bool(b & 0x0020), "start": bool(b & 0x0010),
                            "up": bool(b & 0x0001), "down": bool(b & 0x0002),
                            "left": bool(b & 0x0004), "right": bool(b & 0x0008),
                        }
                        dev.lx = max(-1.0, min(1.0, lx / 32767.0))
                        dev.ly = max(-1.0, min(1.0, ly / 32767.0))
                        dev.rx = max(-1.0, min(1.0, rx / 32767.0))
                        dev.ry = max(-1.0, min(1.0, ry / 32767.0))
                        dev.lt = lt / 255.0
                        dev.rt = rt / 255.0
                        new_bits = b & ~prev_xi.get(dev_id, 0)
                        if new_bits:
                            dev.last_press_at = now
                        if new_bits & (0x0010 | 0x1000):  # Start or A
                            dev.last_claim_press_at = now
                        prev_xi[dev_id] = b

            # 2) WinMM fallback for non-XInput controllers (Switch, PS4/PS5, GameCube adapters)
            if self._winmm_get and self._winmm_caps:
                for i in range(8):
                    try:
                        ji = self._winmm_get(i)
                    except Exception:
                        ji = None
                    if ji is None:
                        continue
                    caps = self._winmm_caps(i) or (0, 0, "USB Controller %d" % (i + 1))
                    vid, pid, pname = caps
                    # Skip generic XInput mirrors if XInput already handles Xbox pads
                    if vid == 0x045E and self._xinput_get and any(k.startswith("xinput") for k in seen):
                        continue
                    dev_id = "winmm%d" % (i + 1)
                    seen.add(dev_id)
                    with self.lock:
                        dev = self.devices_map.get(dev_id)
                        if dev is None:
                            dev = PadDeviceState(dev_id, pname or ("USB Controller %d" % (i + 1)), "winmm", vid, pid, rumble_ok=False)
                            self.devices_map[dev_id] = dev
                        dev.connected = True
                        btns = ji.dwButtons
                        pov = ji.dwPOV
                        pov_ok = pov < 36000
                        dev.buttons = {
                            "a": bool(btns & (1 << 0)), "b": bool(btns & (1 << 1)),
                            "x": bool(btns & (1 << 2)), "y": bool(btns & (1 << 3)),
                            "lb": bool(btns & (1 << 4)), "rb": bool(btns & (1 << 5)),
                            "back": bool(btns & (1 << 6)), "start": bool(btns & (1 << 7) or btns & (1 << 9)),
                            "up": pov_ok and (pov <= 4500 or pov >= 31500),
                            "right": pov_ok and 4500 <= pov <= 13500,
                            "down": pov_ok and 13500 <= pov <= 22500,
                            "left": pov_ok and 22500 <= pov <= 31500,
                        }
                        dev.lx = (ji.dwXpos - 32767.5) / 32767.5
                        dev.ly = -(ji.dwYpos - 32767.5) / 32767.5
                        dev.rx = (ji.dwZpos - 32767.5) / 32767.5
                        dev.ry = -(ji.dwRpos - 32767.5) / 32767.5
                        dev.lt = 1.0 if (btns & (1 << 6)) else 0.0
                        dev.rt = 1.0 if (btns & (1 << 7)) else 0.0
                        if btns:
                            dev.last_press_at = now
                            if dev.buttons["start"] or dev.buttons["a"]:
                                dev.last_claim_press_at = now

            with self.lock:
                for did in list(self.devices_map):
                    if did not in seen:
                        self._handle_disconnect(did)
                self._refresh_selection()
            time.sleep(1.0 / 120.0)

    # -- Linux backends (evdev + js fallback + GameCube USB hidraw) ----------
    def _linux_scan_loop(self):
        while self.running:
            try:
                self._scan_linux_evdev()
                self._scan_linux_js()
                self._scan_linux_gc_adapter()
                with self.lock:
                    self._refresh_selection()
            except Exception:
                pass
            time.sleep(1.5)

    def _evdev_probe(self, path: str):
        try:
            import fcntl
            fd = os.open(path, os.O_RDWR | os.O_NONBLOCK)
            rw = True
        except OSError:
            try:
                fd = os.open(path, os.O_RDONLY | os.O_NONBLOCK)
                rw = False
            except OSError:
                return None
        try:
            import fcntl
            name_buf = bytearray(128)
            fcntl.ioctl(fd, EVIOCGNAME_128, name_buf)
            name = name_buf.split(b"\x00", 1)[0].decode("utf-8", "replace").strip()
            id_buf = bytearray(8)
            fcntl.ioctl(fd, EVIOCGID, id_buf)
            _bus, vid, pid, _ver = struct.unpack("<HHHH", id_buf)
            # Check EV_KEY capability for BTN_SOUTH (0x130) or BTN_TRIGGER (0x120)
            key_bits = bytearray(96)
            try:
                fcntl.ioctl(fd, _ior("E", 0x20 + EV_KEY, len(key_bits)), key_bits)
            except OSError:
                os.close(fd)
                return None
            has_btn = bool(key_bits[0x130 // 8] & (1 << (0x130 % 8))) or bool(key_bits[0x120 // 8] & (1 << (0x120 % 8)))
            if not has_btn:
                os.close(fd)
                return None
            # Check EV_FF capability for rumble
            rumble_ok = False
            if rw:
                ff_bits = bytearray(16)
                try:
                    fcntl.ioctl(fd, _ior("E", 0x20 + EV_FF, len(ff_bits)), ff_bits)
                    rumble_ok = bool(ff_bits[FF_RUMBLE // 8] & (1 << (FF_RUMBLE % 8)))
                except OSError:
                    rumble_ok = False
            # Read ABS ranges
            abs_info = {}
            for code in (ABS_X, ABS_Y, ABS_Z, ABS_RX, ABS_RY, ABS_RZ):
                abuf = bytearray(24)
                try:
                    fcntl.ioctl(fd, _ior("E", 0x40 + code, 24), abuf)
                    val, mn, mx, fuzz, flat, res = struct.unpack("<iiiiii", abuf)
                    if mx > mn:
                        abs_info[code] = (mn, mx)
                except OSError:
                    pass
            return fd, name, vid, pid, rumble_ok, abs_info
        except Exception:
            try:
                os.close(fd)
            except OSError:
                pass
            return None

    def _scan_linux_evdev(self):
        dev_dir = "/dev/input"
        if not os.path.isdir(dev_dir):
            return
        for fname in sorted(os.listdir(dev_dir)):
            if not fname.startswith("event"):
                continue
            path = dev_dir + "/" + fname
            if path in self._watching:
                continue
            probed = self._evdev_probe(path)
            if probed is None:
                continue
            fd, name, vid, pid, rumble_ok, abs_info = probed
            self._watching.add(path)
            dev = PadDeviceState(path, name or fname, "evdev", vid, pid, rumble_ok=rumble_ok)
            dev._evdev_fd = fd
            with self.lock:
                self.devices_map[path] = dev
            threading.Thread(
                target=self._evdev_reader,
                args=(path, fd, dev, abs_info),
                daemon=True,
                name="evdev-" + fname,
            ).start()

    def _evdev_reader(self, path: str, fd: int, dev: PadDeviceState, abs_info: dict):
        ev_sz = INPUT_EVENT_STRUCT.size

        def norm_axis(code, val):
            mn, mx = abs_info.get(code, (-32768, 32767))
            mid = (mn + mx) * 0.5
            half = max(1.0, (mx - mn) * 0.5)
            return max(-1.0, min(1.0, (val - mid) / half))

        def norm_trig(code, val):
            mn, mx = abs_info.get(code, (0, 255))
            return max(0.0, min(1.0, (val - mn) / max(1.0, float(mx - mn))))

        try:
            while self.running:
                r, _, _ = select.select([fd], [], [], 0.25)
                if not r:
                    if not os.path.exists(path):
                        break
                    continue
                data = os.read(fd, ev_sz * 64)
                if not data:
                    break
                now = time.time()
                with self.lock:
                    for off in range(0, len(data) - ev_sz + 1, ev_sz):
                        _s, _us, typ, code, val = INPUT_EVENT_STRUCT.unpack_from(data, off)
                        if typ == EV_KEY:
                            bname = EVDEV_BTN_MAP.get(code)
                            if bname == "lt_btn":
                                dev.lt = 1.0 if val else 0.0
                            elif bname == "rt_btn":
                                dev.rt = 1.0 if val else 0.0
                            elif bname:
                                dev.buttons[bname] = bool(val)
                                if val:
                                    dev.last_press_at = now
                                    if bname in ("start", "a"):
                                        dev.last_claim_press_at = now
                        elif typ == EV_ABS:
                            if code == ABS_X:
                                dev.lx = norm_axis(code, val)
                            elif code == ABS_Y:
                                dev.ly = -norm_axis(code, val)
                            elif code == ABS_RX:
                                dev.rx = norm_axis(code, val)
                            elif code == ABS_RY:
                                dev.ry = -norm_axis(code, val)
                            elif code == ABS_Z:
                                dev.lt = norm_trig(code, val)
                            elif code == ABS_RZ:
                                dev.rt = norm_trig(code, val)
                            elif code == ABS_HAT0X:
                                dev.hat_x = val
                                dev.buttons["left"] = val < 0
                                dev.buttons["right"] = val > 0
                            elif code == ABS_HAT0Y:
                                dev.hat_y = val
                                dev.buttons["up"] = val < 0
                                dev.buttons["down"] = val > 0
        except OSError:
            pass
        finally:
            try:
                os.close(fd)
            except OSError:
                pass
            with self.lock:
                dev._evdev_fd = None
                self._handle_disconnect(path)
            self._watching.discard(path)

    def _scan_linux_js(self):
        """Fallback to /dev/input/js* if evdev devices are not readable."""
        dev_dir = "/dev/input"
        if not os.path.isdir(dev_dir):
            return
        with self.lock:
            has_evdev = any(d.backend == "evdev" for d in self.devices_map.values())
        if has_evdev:
            return
        for fname in sorted(os.listdir(dev_dir)):
            if not fname.startswith("js"):
                continue
            path = dev_dir + "/" + fname
            if path in self._watching or not os.access(path, os.R_OK):
                continue
            name = self._js_name(path) or fname
            self._watching.add(path)
            dev = PadDeviceState(path, name, "js", 0, 0, rumble_ok=False)
            with self.lock:
                self.devices_map[path] = dev
            threading.Thread(target=self._js_reader, args=(path, dev), daemon=True, name="js-" + fname).start()

    @staticmethod
    def _js_name(path: str) -> str:
        try:
            import fcntl
            buf = bytearray(128)
            with open(path, "rb", buffering=0) as f:
                fcntl.ioctl(f, (2 << 30) | (128 << 16) | (ord("j") << 8) | 0x13, buf)
            return buf.split(b"\x00", 1)[0].decode("utf-8", "replace").strip()
        except Exception:
            return ""

    def _js_reader(self, path: str, dev: PadDeviceState):
        js_struct = struct.Struct("<IhBB")
        num_map = {0: "a", 1: "b", 2: "x", 3: "y", 4: "lb", 5: "rb", 6: "back", 7: "start"}
        try:
            with open(path, "rb", buffering=0) as f:
                while self.running:
                    r, _, _ = select.select([f], [], [], 0.25)
                    if not r:
                        if not os.path.exists(path):
                            break
                        continue
                    ev = f.read(8)
                    if len(ev) < 8:
                        break
                    _, val, kind, num = js_struct.unpack(ev)
                    now = time.time()
                    with self.lock:
                        if kind & 0x01:
                            bname = num_map.get(num)
                            if bname:
                                dev.buttons[bname] = val != 0
                                if val and not (kind & 0x80):
                                    dev.last_press_at = now
                                    if bname in ("start", "a"):
                                        dev.last_claim_press_at = now
                        elif kind & 0x02:
                            if num == 0:
                                dev.lx = max(-1.0, min(1.0, val / 32767.0))
                            elif num == 1:
                                dev.ly = max(-1.0, min(1.0, -val / 32767.0))
                            elif num == 2:
                                dev.lt = max(0.0, min(1.0, (val + 32767) / 65534.0))
                            elif num == 3:
                                dev.rx = max(-1.0, min(1.0, val / 32767.0))
                            elif num == 4:
                                dev.ry = max(-1.0, min(1.0, -val / 32767.0))
                            elif num == 5:
                                dev.rt = max(0.0, min(1.0, (val + 32767) / 65534.0))
                            elif num == 6:
                                dev.buttons["left"] = val < -16000
                                dev.buttons["right"] = val > 16000
                            elif num == 7:
                                dev.buttons["up"] = val < -16000
                                dev.buttons["down"] = val > 16000
        except OSError:
            pass
        finally:
            with self.lock:
                self._handle_disconnect(path)
            self._watching.discard(path)

    def _scan_linux_gc_adapter(self):
        """Detect Official / Mayflash Wii U GameCube USB Adapter (057e:0337) via /dev/hidraw*."""
        sys_hid = "/sys/class/hidraw"
        if not os.path.isdir(sys_hid):
            return
        for hname in sorted(os.listdir(sys_hid)):
            path = "/dev/" + hname
            if path in self._watching or not os.access(path, os.R_OK):
                continue
            uevent = os.path.join(sys_hid, hname, "device", "uevent")
            try:
                txt = open(uevent, "r", encoding="utf-8", errors="ignore").read().upper()
            except OSError:
                continue
            if "057E" in txt and "0337" in txt:
                self._watching.add(path)
                threading.Thread(target=self._gc_adapter_reader, args=(path,), daemon=True, name="gc-" + hname).start()

    def _gc_adapter_reader(self, path: str):
        """Read 37-byte GameCube adapter packets (1 header + 4 ports x 9 bytes)."""
        port_ids = [f"{path}#p{p + 1}" for p in range(4)]
        try:
            fd = os.open(path, os.O_RDWR | os.O_NONBLOCK)
            try:
                os.write(fd, b"\x13")  # Init command for official GC adapter
            except OSError:
                pass
        except OSError:
            try:
                fd = os.open(path, os.O_RDONLY | os.O_NONBLOCK)
            except OSError:
                self._watching.discard(path)
                return
        try:
            while self.running:
                r, _, _ = select.select([fd], [], [], 0.25)
                if not r:
                    if not os.path.exists(path):
                        break
                    continue
                pkt = os.read(fd, 64)
                if len(pkt) < 37 or pkt[0] != 0x21:
                    continue
                now = time.time()
                with self.lock:
                    for p in range(4):
                        off = 1 + p * 9
                        status = pkt[off]
                        did = port_ids[p]
                        connected = bool(status & 0x30)
                        if not connected:
                            if did in self.devices_map:
                                self._handle_disconnect(did)
                            continue
                        dev = self.devices_map.get(did)
                        if dev is None:
                            dev = PadDeviceState(did, f"GameCube Adapter Port {p + 1}", "gc-usb", 0x057E, 0x0337, rumble_ok=False)
                            self.devices_map[did] = dev
                        b1, b2 = pkt[off + 1], pkt[off + 2]
                        dev.buttons = {
                            "a": bool(b1 & 0x01), "b": bool(b1 & 0x02),
                            "x": bool(b1 & 0x04), "y": bool(b1 & 0x08),
                            "left": bool(b1 & 0x10), "right": bool(b1 & 0x20),
                            "down": bool(b1 & 0x40), "up": bool(b1 & 0x80),
                            "start": bool(b2 & 0x01), "rb": bool(b2 & 0x02),  # Z -> rb
                            "back": False, "lb": bool(b2 & 0x08),
                        }
                        dev.lx = max(-1.0, min(1.0, (pkt[off + 3] - 128) / 100.0))
                        dev.ly = max(-1.0, min(1.0, (pkt[off + 4] - 128) / 100.0))
                        dev.rx = max(-1.0, min(1.0, (pkt[off + 5] - 128) / 100.0))
                        dev.ry = max(-1.0, min(1.0, (pkt[off + 6] - 128) / 100.0))
                        dev.lt = pkt[off + 7] / 255.0
                        dev.rt = pkt[off + 8] / 255.0
                        if b1 or b2:
                            dev.last_press_at = now
                            if dev.buttons["start"] or dev.buttons["a"]:
                                dev.last_claim_press_at = now
        except OSError:
            pass
        finally:
            try:
                os.close(fd)
            except OSError:
                pass
            with self.lock:
                for did in port_ids:
                    if did in self.devices_map:
                        self._handle_disconnect(did)
            self._watching.discard(path)

    # -- Selection, Claiming, Presets, Remapping, Rumble ---------------------
    def _handle_disconnect(self, dev_id: str):
        dev = self.devices_map.pop(dev_id, None)
        if dev is None:
            return
        if self.claimed_id == dev_id:
            self.lost_info = {"key": dev.key, "name": dev.name, "dev_id": dev_id}
            self.claimed_id = None
            self.how = ""

    def _refresh_selection(self):
        # Auto-reclaim lost controller if same key/id reconnects
        if self.lost_info and not self.claimed_id:
            for did, dev in self.devices_map.items():
                if did == self.lost_info.get("dev_id") or dev.key == self.lost_info.get("key"):
                    self.claimed_id = did
                    self.how = "claim"
                    self.lost_info = None
                    break
        # Restore saved controller claim on startup if present
        if not self.claimed_id and not self.lost_info and self._saved:
            saved_key = self._saved.get("key")
            saved_name = self._saved.get("name")
            for did, dev in self.devices_map.items():
                if (saved_key and dev.key == saved_key) or (saved_name and dev.name == saved_name):
                    self.claimed_id = did
                    self.how = "saved"
                    break
        # Explicit path choice
        if self.choice not in ("", "auto"):
            if self.choice in self.devices_map:
                self.claimed_id = self.choice
                self.how = "path"
            else:
                self.how = ""
        if not self.devices_map:
            self.error = "No controller detected"
        elif not self.claimed_id:
            self.error = (
                "Bowser's controller disconnected, waiting..."
                if self.lost_info
                else "Press Start on Bowser's controller or click Claim"
            )
        else:
            self.error = ""

    def claim(self, dev_id: str = None) -> bool:
        """Claim a specific controller or whichever controller pressed Start/A within 3 seconds."""
        now = time.time()
        with self.lock:
            target = None
            if dev_id and dev_id in self.devices_map:
                target = dev_id
            else:
                best = max(
                    ((did, d.last_claim_press_at) for did, d in self.devices_map.items()),
                    key=lambda kv: kv[1],
                    default=(None, 0.0),
                )
                if best[0] and now - best[1] < 3.5:
                    target = best[0]
            if not target:
                return False
            self.claimed_id = target
            self.how = "claim"
            self.lost_info = None
            dev = self.devices_map[target]
            self._saved = {"key": dev.key, "name": dev.name, "backend": dev.backend}
            self.config.set("claimed_controller", self._saved)
            return True

    def unclaim(self) -> None:
        with self.lock:
            self.claimed_id = None
            self.how = ""
            self.lost_info = None
            self._saved = None
            self.config.set("claimed_controller", None)

    def get_profile(self, dev: PadDeviceState) -> dict:
        prof = self.config.get_profile(dev.key)
        preset = prof.get("preset") or detect_preset(dev.name, dev.vid, dev.pid)
        base_map = dict(PRESETS.get(preset, PRESETS["xbox"])["map"])
        remap = prof.get("remap") or {}
        base_map.update(remap)
        return {
            "preset": preset,
            "deadzone": float(prof.get("deadzone", 0.15)),
            "swap_xy": bool(prof.get("swap_xy", False)) or self.swap_xy,
            "map": base_map,
            "remap": dict(remap),
        }

    def set_device_profile(self, dev_id: str, preset: str = None, remap: dict = None, deadzone: float = None, swap_xy: bool = None) -> dict:
        with self.lock:
            dev = self.devices_map.get(dev_id)
            if not dev:
                return {}
            prof = self.config.get_profile(dev.key)
            if preset is not None and preset in PRESETS:
                prof["preset"] = preset
                if remap is None:
                    prof["remap"] = {}
            if remap is not None:
                prof["remap"] = {k: v for k, v in remap.items() if k in LOGICAL_BTNS and v in LOGICAL_BTNS}
            if deadzone is not None:
                prof["deadzone"] = max(0.05, min(0.45, float(deadzone)))
            if swap_xy is not None:
                prof["swap_xy"] = bool(swap_xy)
            self.config.set_profile(dev.key, prof)
            return self.get_profile(dev)

    def _active_device(self):
        if not self.choice or not self.claimed_id:
            return None
        return self.devices_map.get(self.claimed_id)

    def picked(self) -> bool:
        """STRICT BOWSER SYNC: True ONLY when a controller is explicitly claimed/saved/path."""
        with self.lock:
            return self._active_device() is not None and self.how in ("claim", "saved", "path")

    def held(self) -> bool:
        with self.lock:
            return self.hold and (time.time() - self.hold_at < self.HOLD_FRESH)

    def set(self, choice=None, hint=None, swap_xy=None, hold=None, seen=None):
        with self.lock:
            if hold is not None:
                self.hold = bool(hold) and (seen is None or bool(seen))
                self.hold_at = time.time()
            if choice is not None:
                self.choice = str(choice)
            if hint is not None:
                self.hint = str(hint)
                if self.hint or seen:
                    self.hint_sticky = self.hint
            if swap_xy is not None:
                self.swap_xy = bool(swap_xy)
            self._refresh_selection()

    def _map_logical_buttons(self, dev: PadDeviceState) -> dict:
        prof = self.get_profile(dev)
        bmap = prof["map"]
        out = {k: False for k in LOGICAL_BTNS}
        for phys, pressed in dev.buttons.items():
            if not pressed:
                continue
            logical = bmap.get(phys, phys)
            if prof["swap_xy"]:
                if logical == "x":
                    logical = "y"
                elif logical == "y":
                    logical = "x"
            if logical in out:
                out[logical] = True
        return out

    def read(self):
        """(btn, x, y, l, r) in GameCube terms, or None when no controller claimed."""
        with self.lock:
            dev = self._active_device()
            if dev is None:
                return None
            prof = self.get_profile(dev)
            dz = prof["deadzone"]
            lbtns = self._map_logical_buttons(dev)
            btn = 0
            for k, pressed in lbtns.items():
                if pressed:
                    btn |= LOGICAL_TO_GC.get(k, 0)
            l = max(0, min(255, int(dev.lt * 255)))
            r = max(0, min(255, int(dev.rt * 255)))
            if l > 128:
                btn |= GC_L
            if r > 128:
                btn |= GC_R
            scale = lambda v: 0 if abs(v) < dz else int(max(-1.0, min(1.0, v)) * STICK_MAX)
            return btn, scale(dev.lx), scale(dev.ly), l, r

    def sub(self):
        with self.lock:
            dev = self._active_device()
            if dev is None:
                return 0, 0
            dz = self.get_profile(dev)["deadzone"]
            scale = lambda v: 0 if abs(v) < dz else int(max(-1.0, min(1.0, v)) * STICK_MAX)
            return scale(dev.rx), scale(dev.ry)

    def raw(self):
        with self.lock:
            dev = self._active_device()
            if dev is None:
                return None
            return pad_raw([dev.lx, dev.ly, dev.rx, dev.ry])

    def button(self, num: int) -> bool:
        with self.lock:
            dev = self._active_device()
            if dev is None:
                return False
            lbtns = self._map_logical_buttons(dev)
            for name, idx in LOGICAL_TO_JS.items():
                if idx == num:
                    return bool(lbtns.get(name))
            return False

    def rumble(self, strong: float = 0.7, weak: float = 0.4, duration_ms: int = 220, dev_id: str = None) -> bool:
        """Send force-feedback rumble to the claimed (or specified) controller."""
        if not self.config.get("rumble_enabled", True):
            return False
        with self.lock:
            dev = self.devices_map.get(dev_id) if dev_id else self._active_device()
            if dev is None or not dev.rumble_ok:
                return False
            backend = dev.backend
            xidx = dev._xinput_idx
            evfd = dev._evdev_fd
        duration_ms = max(40, min(1500, int(duration_ms)))
        if backend == "xinput" and self._xinput_set and xidx is not None:
            def _win_rumble():
                try:
                    self._xinput_set(xidx, strong, weak)
                    time.sleep(duration_ms / 1000.0)
                    self._xinput_set(xidx, 0.0, 0.0)
                except Exception:
                    pass
            threading.Thread(target=_win_rumble, daemon=True).start()
            return True
        if backend == "evdev" and evfd is not None:
            def _linux_rumble():
                eff_id = -1
                try:
                    import fcntl
                    # struct ff_effect (48B on 64-bit / 44B on 32-bit Linux):
                    # 0: u16 type(0x50), 2: s16 id(-1), 4: u16 dir(0),
                    # 6: ff_trigger(u16 btn, u16 interval),
                    # 10: ff_replay(u16 len_ms, u16 delay_ms),
                    # 14: 2-byte alignment padding before union u,
                    # 16: ff_rumble_effect(u16 strong_mag, u16 weak_mag)
                    eff = bytearray(_FF_EFFECT_SIZE)
                    s_mag = int(max(0.0, min(1.0, strong)) * 0xFFFF)
                    w_mag = int(max(0.0, min(1.0, weak)) * 0xFFFF)
                    struct.pack_into(
                        "<HhHHHHHHHH",
                        eff,
                        0,
                        FF_RUMBLE,
                        -1,
                        0,
                        0,
                        0,
                        duration_ms,
                        0,
                        0,
                        s_mag,
                        w_mag,
                    )
                    fcntl.ioctl(evfd, EVIOCSFF, eff)
                    eff_id = struct.unpack_from("<h", eff, 2)[0]
                    play = INPUT_EVENT_STRUCT.pack(0, 0, EV_FF, eff_id, 1)
                    os.write(evfd, play)
                    time.sleep((duration_ms + 30) / 1000.0)
                    stop = INPUT_EVENT_STRUCT.pack(0, 0, EV_FF, eff_id, 0)
                    os.write(evfd, stop)
                except Exception:
                    pass
                finally:
                    if eff_id >= 0:
                        try:
                            import fcntl
                            fcntl.ioctl(evfd, EVIOCRMFF, eff_id)
                        except Exception:
                            pass
            threading.Thread(target=_linux_rumble, daemon=True).start()
            return True
        return False

    def devices(self) -> list:
        with self.lock:
            out = []
            for did, dev in sorted(self.devices_map.items()):
                prof = self.get_profile(dev)
                out.append({
                    "path": did,
                    "id": did,
                    "key": dev.key,
                    "name": dev.name,
                    "backend": dev.backend,
                    "vid": "%04x" % dev.vid,
                    "pid": "%04x" % dev.pid,
                    "readable": True,
                    "claimed": did == self.claimed_id,
                    "rumble": dev.rumble_ok,
                    "preset": prof["preset"],
                    "deadzone": prof["deadzone"],
                    "remap": prof["remap"],
                    "live": {
                        "lx": round(dev.lx, 2), "ly": round(dev.ly, 2),
                        "rx": round(dev.rx, 2), "ry": round(dev.ry, 2),
                        "lt": round(dev.lt, 2), "rt": round(dev.rt, 2),
                        "pressed": [k for k, v in dev.buttons.items() if v],
                    },
                })
            return out

    def status(self) -> dict:
        with self.lock:
            dev = self._active_device()
            return {
                "choice": self.choice,
                "path": dev.dev_id if dev else None,
                "error": self.error,
                "held": self.held(),
                "name": dev.name if dev else "",
                "backend": dev.backend if dev else "",
                "swap_xy": self.swap_xy,
                "claimed": bool(dev and self.how in ("claim", "saved", "path")),
                "hint": self.hint_sticky,
                "how": self.how,
                "saved": (self._saved or {}).get("name", ""),
                "lost": (self.lost_info or {}).get("name", ""),
                "preset": self.get_profile(dev)["preset"] if dev else "xbox",
                "rumble": bool(dev and dev.rumble_ok),
            }

    @property
    def lost(self):
        with self.lock:
            return self.lost_info


# ---------------------------------------------------------------------------
# Companion PadConfig, RemotePads, PagePads, PageLinks
# ---------------------------------------------------------------------------

class PadConfig:
    def __init__(self):
        self.port = 0
        self.inject = True

    def set(self, port, inject):
        self.port = port if port in (1, 2, 3, 4) else 0
        self.inject = bool(inject) or self.port == 0

    def as_dict(self):
        return {"port": self.port, "inject": self.inject}


class RemotePads:
    """High-speed pad input from native Remote Client (--remote / binary WS / /api/rpad)."""

    FRESH = 0.6

    def __init__(self):
        self.lock = threading.Lock()
        self.pad = (0, 0, 0, 0, 0)
        self.mask = 0
        self.raw_ = None
        self.at = 0.0
        self.count = 0
        self.sub_ = (0, 0)
        self.who = ""

    def update(self, body, who: str = ""):
        with self.lock:
            self.pad = pad_payload(
                body.get("btn", 0), body.get("x", 0), body.get("y", 0),
                body.get("l", 0), body.get("r", 0),
            )
            self.mask = int(body.get("js", 0)) & 0xFF
            self.raw_ = pad_raw(body.get("raw"))
            self.sub_ = sub_payload(body.get("sx", 0), body.get("sy", 0))
            self.at = time.time()
            self.count += 1
            if who:
                self.who = who

    def update_binary(self, btn: int, sx: int, sy: int, cx: int, cy: int, tl: int, tr: int, js_mask: int, who: str = ""):
        with self.lock:
            self.pad = pad_payload(btn, sx, sy, tl, tr)
            self.sub_ = sub_payload(cx, cy)
            self.mask = js_mask & 0xFF
            self.raw_ = [round(sx / 72.0, 3), round(sy / 72.0, 3), round(cx / 72.0, 3), round(cy / 72.0, 3)]
            self.at = time.time()
            self.count += 1
            if who:
                self.who = who

    def sub(self):
        with self.lock:
            return self.sub_ if time.time() - self.at < self.FRESH else (0, 0)

    def fresh(self):
        with self.lock:
            return time.time() - self.at < self.FRESH

    def read(self):
        with self.lock:
            return self.pad if time.time() - self.at < self.FRESH else None

    def button(self, num):
        with self.lock:
            return time.time() - self.at < self.FRESH and bool(self.mask >> num & 1)

    def held(self):
        return False

    def picked(self):
        return self.fresh()


class PagePads:
    """Browser GamePad input from a remote device (iPad, phone, online browser)."""

    FRESH = 0.6

    def __init__(self):
        self.lock = threading.Lock()
        self.pad = (0, 0, 0, 0, 0)
        self.mask = 0
        self.at = 0.0
        self.who = ""
        self.page = ""
        self.sub_ = (0, 0)
        self.test = None
        self.raw_ = None

    def update(self, body, who: str = ""):
        with self.lock:
            self.pad = pad_payload(
                body.get("btn", 0), body.get("x", 0), body.get("y", 0),
                body.get("l", 0), body.get("r", 0),
            )
            self.sub_ = sub_payload(body.get("sx", 0), body.get("sy", 0))
            raw = body.get("raw")
            ok = isinstance(raw, list) and len(raw) == 7
            t = pad_payload(raw[0], 0, 0, raw[1], raw[2]) if ok else None
            self.test = (t[0], t[3], t[4]) if ok else None
            self.raw_ = pad_raw(raw[3:]) if ok else None
            self.at = time.time()
            self.who = who

    def update_binary(self, btn: int, sx: int, sy: int, cx: int, cy: int, tl: int, tr: int, page: str = "", who: str = "", js_mask: int = 0):
        with self.lock:
            self.pad = pad_payload(btn, sx, sy, tl, tr)
            self.mask = js_mask & 0xFF
            self.sub_ = sub_payload(cx, cy)
            self.test = (self.pad[0], self.pad[3], self.pad[4])
            self.raw_ = [round(sx / 72.0, 3), round(sy / 72.0, 3), round(cx / 72.0, 3), round(cy / 72.0, 3)]
            self.at = time.time()
            if page:
                self.page = page
            if who:
                self.who = who

    def sub(self):
        with self.lock:
            return self.sub_ if time.time() - self.at < self.FRESH else (0, 0)

    def fresh(self):
        with self.lock:
            return time.time() - self.at < self.FRESH

    def read(self):
        with self.lock:
            return self.pad if time.time() - self.at < self.FRESH else None


class PageLinks:
    """Tracks open GamePad pages and which ones have a picked controller."""

    STREAM = 2.0
    HINT = 15.0
    HINT_REMOTE = 5.0
    OPEN = 6.0

    def __init__(self):
        self.lock = threading.Lock()
        self.pages = {}

    def _page(self, page, remote=None):
        now = time.time()
        for k in [k for k, p in self.pages.items() if now - p["at"] > 60.0]:
            del self.pages[k]
        p = self.pages.setdefault(page, {"at": 0.0, "hint": 0.0, "pad": 0.0, "remote": False})
        p["at"] = now
        if remote is not None:
            p["remote"] = remote
        return p

    def seen(self, page, remote):
        with self.lock:
            self._page(page, remote)

    def hint(self, page, remote, has, sure):
        with self.lock:
            p = self._page(page, remote)
            if has:
                p["hint"] = time.time()
            elif sure:
                p["hint"] = p["pad"] = 0.0

    def stream(self, page, remote):
        with self.lock:
            self._page(page, remote)["pad"] = time.time()

    def bye(self, page):
        with self.lock:
            self.pages.pop(page, None)

    def synced(self, local_lost=False):
        now = time.time()
        with self.lock:
            for p in self.pages.values():
                if now - p["pad"] < self.STREAM:
                    return True
                if now - p["hint"] < (self.HINT_REMOTE if p["remote"] else self.HINT) and (p["remote"] or not local_lost):
                    return True
        return False

    def open(self):
        now = time.time()
        with self.lock:
            return sum(now - p["at"] < self.OPEN for p in self.pages.values())

    def has_remote(self):
        now = time.time()
        with self.lock:
            return any(
                p["remote"] and (now - p["at"] < self.OPEN or now - p["pad"] < self.STREAM)
                for p in self.pages.values()
            )


def pad_test(game, remote: bool) -> dict:
    rpad, ppad, js = (getattr(game, n, None) for n in ("rpad", "ppad", "js"))
    out = {"source": "none", "name": "", "picked": False, "error": ""}
    if rpad is not None and rpad.fresh():
        pad = rpad.read()
        if pad:
            return dict(
                out, source="sender", name="Remote Controller Client", picked=True,
                btn=pad[0], l=pad[3], r=pad[4], raw=rpad.raw_, stick=[pad[1], pad[2], *rpad.sub()],
            )
    if ppad is not None and ppad.fresh():
        with ppad.lock:
            pad, test, raw, sub = ppad.pad, ppad.test, ppad.raw_, ppad.sub_
        b, l, r = test or (pad[0], pad[3], pad[4])
        return dict(
            out, source="page", name="Remote Browser Controller", picked=True,
            btn=b, l=l, r=r, raw=raw, stick=[pad[1], pad[2], *sub],
        )
    if js is None or remote:
        return out
    pad, st = js.read(), js.status()
    if pad is None:
        return dict(out, error=st["error"])
    return dict(
        out, source="direct", name=st["name"], picked=js.picked(),
        btn=pad[0], l=pad[3], r=pad[4], raw=js.raw(), stick=[pad[1], pad[2], *js.sub()],
    )
