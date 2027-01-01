#!/usr/bin/env python3
"""Bowser GamePad v3 (Live 3D View) - Main Entry Point.

Usage:
    python3 bowser_app.py                     # Native 1997 SGI Host Control Panel + WS/HTTP server
    python3 bowser_app.py --mock              # Start directly in Practice Mode (no Dolphin needed)
    python3 bowser_app.py --headless          # Server only (no Tkinter GUI)
    python3 bowser_app.py --remote URL [--pin 1234]  # CLI Native Remote Controller Client
    python3 bowser_app.py --remote-gui        # Compact Native Remote Controller GUI for friends
"""
import argparse
import os
import sys
import threading

if sys.stdout is None:
    sys.stdout = open(os.devnull, "w", encoding="utf-8")
if sys.stderr is None:
    sys.stderr = open(os.devnull, "w", encoding="utf-8")

from core import APP_VERSION
from core.config import ConfigStore
from core.controllers import ControllerManager
from core.dolphin_link import DolphinGame, MockGame
from core.remote_client import run_cli_remote
from core.tunnel import TunnelManager, lan_ips
from core.ws_server import Handler, QuietServer, StateHub, start_https_server


class BowserAppController:
    """Coordinates HTTP+WS server, Dolphin/Mock game engine, Controllers, and Online Tunnel."""

    def __init__(self, host: str = "0.0.0.0", port: int = 8765, mock: bool = False, speed: float = 1.0):
        self.config = ConfigStore()
        self.host = host
        self.port = port
        self.speed = speed
        self.controllers = ControllerManager(self.config)
        self._lock = threading.Lock()
        self._mock_mode = mock
        self._game = None
        self.https_port = 0
        self.server = None
        self.tunnel = TunnelManager(port=port)
        self.hub = StateHub(self.get_game, self.config)
        self._init_game(mock)

        Handler.config = self.config
        Handler.hub = self.hub
        Handler.game = self._game

        # Bind requested port, or step by +2 (leaving +1 free for HTTPS) if another companion instance is running
        last_err = None
        for cand in range(port, port + 20, 2):
            try:
                self.server = QuietServer((self.host, cand), Handler)
                self.port = cand
                self.tunnel.port = cand
                break
            except OSError as exc:
                last_err = exc
        if self.server is None:
            raise last_err or OSError(f"Unable to bind port {port}")
        if self.port != port:
            print(f"Port {port} already in use; switched Bowser GamePad v3 to port {self.port}.", flush=True)
        threading.Thread(target=self.server.serve_forever, daemon=True, name="http-ws-server").start()
        self.https_port = start_https_server(self.host, self.port + 1, Handler)

    def _init_game(self, mock: bool):
        with self._lock:
            old = self._game
            if old is not None:
                try:
                    old.stop()
                except Exception:
                    pass
            if mock:
                g = MockGame(speed=self.speed, config=self.config, controllers=self.controllers)
            else:
                try:
                    g = DolphinGame(config=self.config, controllers=self.controllers)
                except ImportError:
                    print("dolphin-memory-engine not installed; falling back to Practice Mode (--mock).", flush=True)
                    g = MockGame(speed=self.speed, config=self.config, controllers=self.controllers)
                    mock = True
            g.add_rumble_callback(self.hub.broadcast_rumble)
            self._game = g
            self._mock_mode = mock
            Handler.game = g

    def get_game(self):
        with self._lock:
            return self._game

    def is_mock(self) -> bool:
        return self._mock_mode

    def toggle_mock(self):
        self._init_game(not self._mock_mode)

    def shutdown(self):
        try:
            self.tunnel.stop()
        except Exception:
            pass
        try:
            self.hub.stop()
        except Exception:
            pass
        try:
            g = self.get_game()
            if g:
                g.stop()
        except Exception:
            pass
        try:
            if self.server:
                self.server.shutdown()
        except Exception:
            pass


def main():
    ap = argparse.ArgumentParser(description=f"Bowser Companion App v{APP_VERSION}")
    ap.add_argument("--mock", action="store_true", help="Launch directly in Practice Mode (no Dolphin needed)")
    ap.add_argument("--headless", action="store_true", help="Run server without native Tkinter Host GUI")
    ap.add_argument("--port", type=int, default=8765, help="HTTP + WebSocket port (default 8765)")
    ap.add_argument("--host", default="0.0.0.0", help="Bind address (default 0.0.0.0)")
    ap.add_argument("--speed", type=float, default=1.0, help=argparse.SUPPRESS)
    ap.add_argument("--remote", "--send", dest="remote", metavar="URL", help="CLI Native Remote Controller Client")
    ap.add_argument("--pin", default="", help="4-digit Room PIN for --remote mode")
    ap.add_argument("--remote-gui", action="store_true", help="Open compact Native Remote Controller GUI for friends")
    args = ap.parse_args()

    if args.remote_gui:
        from gui.host_panel import RemoteClientGUI
        RemoteClientGUI(initial_url=args.remote or "", initial_pin=args.pin).run()
        return 0

    if args.remote:
        return run_cli_remote(args.remote, pin=args.pin)

    app = BowserAppController(host=args.host, port=args.port, mock=args.mock, speed=args.speed)
    print(f"Bowser GamePad v{APP_VERSION} (Live 3D View) running{' (PRACTICE MODE)' if app.is_mock() else ''}.", flush=True)
    print(f"  GamePad UI: http://localhost:{app.port}", flush=True)
    for ip in lan_ips():
        print(f"  LAN device: http://{ip}:{app.port}", flush=True)
        if app.https_port:
            print(f"  iPad HTTPS: https://{ip}:{app.https_port}", flush=True)

    if args.headless:
        try:
            threading.Event().wait()
        except KeyboardInterrupt:
            app.shutdown()
        return 0

    try:
        from gui.host_panel import HostControlPanel
        panel = HostControlPanel(app)
        panel.run()
    except Exception as exc:
        print(f"GUI unavailable ({exc}); running headless. Open http://localhost:{app.port}", flush=True)
        try:
            threading.Event().wait()
        except KeyboardInterrupt:
            pass
        finally:
            app.shutdown()
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception:
        import os, tempfile, traceback
        tb = traceback.format_exc()
        log_path = os.path.join(tempfile.gettempdir(), "bowser-gamepad-v3.log")
        try:
            with open(log_path, "w", encoding="utf-8") as f:
                f.write(tb)
        except Exception:
            pass
        print(tb, file=sys.stderr, flush=True)
        try:
            import tkinter as tk
            from tkinter import messagebox
            r = tk.Tk()
            r.withdraw()
            messagebox.showerror("Bowser GamePad v3 Startup Error", f"Failed to start:\n\n{tb[-600:]}\n\nLog: {log_path}")
        except Exception:
            pass
        sys.exit(1)
