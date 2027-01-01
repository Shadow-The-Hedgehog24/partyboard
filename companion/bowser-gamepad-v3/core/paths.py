"""Bundle-aware resource and writable config directory helpers for Bowser GamePad v3.

Supports both running directly from Python source and running as a zero-install
PyInstaller `--onefile` standalone executable (`sys._MEIPASS`).
"""
import os
import sys
import tempfile


def get_bundle_root() -> str:
    """Return directory containing bundled read-only resources (`web/`, `assets/`)."""
    meipass = getattr(sys, "_MEIPASS", None)
    if meipass and os.path.isdir(meipass):
        return meipass
    return os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def get_resource_dir(subdir: str) -> str:
    """Resolve `web` or `assets`, checking PyInstaller bundle first and executable folder next."""
    cand = os.path.join(get_bundle_root(), subdir)
    if os.path.isdir(cand):
        return cand
    if getattr(sys, "frozen", False):
        exe_dir = os.path.dirname(os.path.abspath(sys.executable))
        alt = os.path.join(exe_dir, subdir)
        if os.path.isdir(alt):
            return alt
    return cand


def get_writable_data_dir() -> str:
    """Return a persistent writable directory for config JSON and self-signed HTTPS certs."""
    candidates = []
    if getattr(sys, "frozen", False):
        candidates.append(os.path.dirname(os.path.abspath(sys.executable)))
    else:
        candidates.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

    if sys.platform == "win32":
        appdata = os.environ.get("APPDATA") or os.path.expanduser("~")
        candidates.append(os.path.join(appdata, "BowserGamePadV3"))
    else:
        xdg = os.environ.get("XDG_CONFIG_HOME") or os.path.join(os.path.expanduser("~"), ".config")
        candidates.append(os.path.join(xdg, "bowser-gamepad-v3"))
    candidates.append(os.path.join(tempfile.gettempdir(), "bowser-gamepad-v3"))

    for d in candidates:
        try:
            os.makedirs(d, exist_ok=True)
            probe = os.path.join(d, ".write_probe")
            with open(probe, "w", encoding="utf-8") as f:
                f.write("ok")
            os.remove(probe)
            return d
        except OSError:
            continue
    return tempfile.gettempdir()
