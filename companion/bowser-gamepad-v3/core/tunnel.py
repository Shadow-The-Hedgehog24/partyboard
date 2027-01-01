"""Auto-managed Cloudflare Tunnel + automatic fallback (SSH localhost.run -> Tailscale -> LAN IP)."""
import os
import platform
import re
import shutil
import socket
import stat
import subprocess
import threading
import time
import urllib.request

from core.paths import get_writable_data_dir

ROOT_DIR = get_writable_data_dir()
BIN_DIR = os.path.join(ROOT_DIR, "bin")

CF_URL_RE = re.compile(r"https://[a-zA-Z0-9-]+\.trycloudflare\.com")
LHR_URL_RE = re.compile(r"https://[a-zA-Z0-9.-]+\.(?:lhr\.life|localhost\.run)")


def lan_ips() -> list:
    ips = set()
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("192.0.2.1", 9))
        ips.add(s.getsockname()[0])
        s.close()
    except OSError:
        pass
    try:
        for info in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET):
            ips.add(info[4][0])
    except OSError:
        pass
    return sorted(ip for ip in ips if not ip.startswith("127."))


def tailscale_ip() -> str:
    exe = shutil.which("tailscale")
    if not exe:
        return ""
    try:
        out = subprocess.check_output([exe, "ip", "-4"], text=True, timeout=3, stderr=subprocess.DEVNULL).strip()
        return out.splitlines()[0].strip() if out else ""
    except Exception:
        return ""


def find_cloudflared() -> str:
    """Locate existing cloudflared without disturbing ~/bowser-companion/."""
    exe_name = "cloudflared.exe" if os.name == "nt" else "cloudflared"
    candidates = [
        os.path.join(os.path.expanduser("~"), "bowser-companion", exe_name),
        os.path.join(BIN_DIR, exe_name),
    ]
    for c in candidates:
        if os.path.isfile(c):
            return c
    found = shutil.which("cloudflared")
    return found or ""


def download_cloudflared(on_status=None) -> str:
    """Download official cloudflared binary into bowser-companion-v2/bin/."""
    os.makedirs(BIN_DIR, exist_ok=True)
    sysname = platform.system().lower()
    mach = platform.machine().lower()
    if sysname == "windows":
        fname = "cloudflared-windows-amd64.exe" if "64" in mach else "cloudflared-windows-386.exe"
        dest = os.path.join(BIN_DIR, "cloudflared.exe")
    elif sysname == "darwin":
        fname = "cloudflared-darwin-arm64.tgz" if "arm" in mach else "cloudflared-darwin-amd64.tgz"
        dest = os.path.join(BIN_DIR, "cloudflared")
    else:
        fname = "cloudflared-linux-arm64" if ("aarch64" in mach or "arm64" in mach) else "cloudflared-linux-amd64"
        dest = os.path.join(BIN_DIR, "cloudflared")

    url = f"https://github.com/cloudflare/cloudflared/releases/latest/download/{fname}"
    if on_status:
        on_status(f"Downloading cloudflared ({fname})...")
    tmp = dest + ".download"
    try:
        urllib.request.urlretrieve(url, tmp)
        os.replace(tmp, dest)
        if os.name != "nt":
            st = os.stat(dest)
            os.chmod(dest, st.st_mode | stat.S_IEXEC)
        return dest
    except Exception as exc:
        if on_status:
            on_status(f"cloudflared download failed: {exc}")
        try:
            if os.path.exists(tmp):
                os.remove(tmp)
        except OSError:
            pass
        return ""


class TunnelManager:
    """Manages one-click online hosting with Cloudflare Tunnel + automatic fallback."""

    def __init__(self, port: int = 8765, on_update=None):
        self.port = port
        self.on_update = on_update
        self.lock = threading.Lock()
        self.proc = None
        self.url = ""
        self.provider = ""
        self.state = "offline"  # offline | starting | online | error
        self.status_text = "Offline (local network only)"
        self._stop_flag = False

    def _emit(self, state: str, status_text: str, url: str = "", provider: str = ""):
        with self.lock:
            self.state = state
            self.status_text = status_text
            if url is not None:
                self.url = url
            if provider is not None:
                self.provider = provider
        if self.on_update:
            try:
                self.on_update(self.info())
            except Exception:
                pass

    def info(self) -> dict:
        with self.lock:
            return {
                "state": self.state,
                "status": self.status_text,
                "url": self.url,
                "provider": self.provider,
                "lan": [f"http://{ip}:{self.port}" for ip in lan_ips()],
                "tailscale": (f"http://{tailscale_ip()}:{self.port}" if tailscale_ip() else ""),
            }

    def start(self, auto_download: bool = True):
        self.stop()
        self._stop_flag = False
        self._emit("starting", "Starting online tunnel...", "", "")
        threading.Thread(target=self._start_worker, args=(auto_download,), daemon=True, name="tunnel-mgr").start()

    def stop(self):
        self._stop_flag = True
        with self.lock:
            proc = self.proc
            self.proc = None
        if proc is not None:
            try:
                proc.terminate()
                proc.wait(timeout=3)
            except Exception:
                try:
                    proc.kill()
                except Exception:
                    pass
        self._emit("offline", "Offline (local network only)", "", "")

    def _start_worker(self, auto_download: bool):
        # 1) Try Cloudflare Tunnel
        cf = find_cloudflared()
        if not cf and auto_download:
            cf = download_cloudflared(lambda msg: self._emit("starting", msg, "", ""))
        if cf and not self._stop_flag:
            self._emit("starting", "Connecting Cloudflare Tunnel...", "", "cloudflare")
            ok = self._run_subprocess_tunnel(
                [cf, "tunnel", "--no-autoupdate", "--url", f"http://127.0.0.1:{self.port}"],
                CF_URL_RE,
                "Cloudflare Tunnel",
                timeout=18.0,
            )
            if ok or self._stop_flag:
                return

        # 2) Fallback: SSH localhost.run
        ssh = shutil.which("ssh")
        if ssh and not self._stop_flag:
            self._emit("starting", "Cloudflare unavailable, trying localhost.run...", "", "localhost.run")
            ok = self._run_subprocess_tunnel(
                [
                    ssh, "-o", "StrictHostKeyChecking=no", "-o", "ConnectTimeout=8",
                    "-o", "ServerAliveInterval=30", "-R", f"80:127.0.0.1:{self.port}",
                    "nokey@localhost.run",
                ],
                LHR_URL_RE,
                "localhost.run",
                timeout=15.0,
            )
            if ok or self._stop_flag:
                return

        if self._stop_flag:
            return

        # 3) Fallback: Tailscale IP
        ts = tailscale_ip()
        if ts:
            url = f"http://{ts}:{self.port}"
            self._emit("online", "Online via Tailscale VPN", url, "Tailscale")
            return

        # 4) Fallback: Local LAN IP
        ips = lan_ips()
        if ips:
            url = f"http://{ips[0]}:{self.port}"
            self._emit("online", "LAN link ready (same Wi-Fi/network)", url, "LAN")
        else:
            self._emit("error", "Could not start tunnel or detect LAN IP", "", "")

    def _run_subprocess_tunnel(self, cmd: list, url_re, provider_name: str, timeout: float = 18.0) -> bool:
        creationflags = 0x08000000 if os.name == "nt" else 0  # CREATE_NO_WINDOW on Windows
        try:
            proc = subprocess.Popen(
                cmd,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                bufsize=1,
                creationflags=creationflags,
            )
        except Exception:
            return False

        with self.lock:
            self.proc = proc

        found_url = []
        done_ev = threading.Event()

        def reader():
            try:
                for line in proc.stdout:
                    m = url_re.search(line)
                    if m and not found_url:
                        found_url.append(m.group(0))
                        done_ev.set()
                    if self._stop_flag:
                        break
            except Exception:
                pass
            finally:
                done_ev.set()

        threading.Thread(target=reader, daemon=True).start()
        done_ev.wait(timeout=timeout)

        if found_url and proc.poll() is None and not self._stop_flag:
            self._emit("online", f"Online via {provider_name}", found_url[0], provider_name)
            return True

        # Clean up failed attempt
        try:
            proc.terminate()
            proc.wait(timeout=2)
        except Exception:
            try:
                proc.kill()
            except Exception:
                pass
        with self.lock:
            if self.proc is proc:
                self.proc = None
        return False
