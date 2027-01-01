"""Persistent JSON configuration for Bowser GamePad v3 (Live 3D View)."""
import json
import os
import random
import threading

from .paths import get_writable_data_dir

ROOT_DIR = get_writable_data_dir()
DEFAULT_CONFIG_PATH = os.path.join(ROOT_DIR, "bowser-v3-config.json")


def _default_config() -> dict:
    return {
        "version": 3,
        "port": 8765,
        "pin_enabled": False,
        "pin_code": "%04d" % random.randint(1000, 9999),
        "theme": "sgi",
        "view_mode": "3d",
        "camera_mode": "overhead",
        "practice_board": "w01",
        "audio_volume": 0.75,
        "audio_muted": False,
        "rumble_enabled": True,
        "claimed_controller": None,
        "controller_profiles": {},
        "last_remote_url": "",
        "last_remote_pin": "",
    }


class ConfigStore:
    """Thread-safe persistent JSON configuration store."""

    def __init__(self, path: str = DEFAULT_CONFIG_PATH):
        self.path = path
        self.lock = threading.RLock()
        self.data = _default_config()
        self.load()

    def load(self) -> dict:
        with self.lock:
            defaults = _default_config()
            if os.path.exists(self.path):
                try:
                    with open(self.path, "r", encoding="utf-8") as f:
                        loaded = json.load(f)
                    if isinstance(loaded, dict):
                        defaults.update(loaded)
                except Exception:
                    pass
            pin = str(defaults.get("pin_code", "")).strip()
            if len(pin) != 4 or not pin.isdigit():
                defaults["pin_code"] = "%04d" % random.randint(1000, 9999)
            if not isinstance(defaults.get("controller_profiles"), dict):
                defaults["controller_profiles"] = {}
            self.data = defaults
            return dict(self.data)

    def save(self) -> None:
        with self.lock:
            tmp = self.path + ".tmp"
            try:
                os.makedirs(os.path.dirname(self.path) or ".", exist_ok=True)
                with open(tmp, "w", encoding="utf-8") as f:
                    json.dump(self.data, f, indent=2, sort_keys=True)
                os.replace(tmp, self.path)
            except Exception:
                try:
                    if os.path.exists(tmp):
                        os.remove(tmp)
                except OSError:
                    pass

    def get(self, key: str, default=None):
        with self.lock:
            return self.data.get(key, default)

    def set(self, key: str, value) -> None:
        with self.lock:
            self.data[key] = value
            self.save()

    def update(self, mapping: dict) -> None:
        with self.lock:
            self.data.update(mapping)
            self.save()

    def get_profile(self, controller_key: str) -> dict:
        with self.lock:
            profs = self.data.get("controller_profiles", {})
            prof = profs.get(controller_key)
            return dict(prof) if isinstance(prof, dict) else {}

    def set_profile(self, controller_key: str, profile: dict) -> None:
        with self.lock:
            profs = self.data.setdefault("controller_profiles", {})
            profs[controller_key] = dict(profile)
            self.save()

    def snapshot(self) -> dict:
        with self.lock:
            return json.loads(json.dumps(self.data))
