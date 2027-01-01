"""1997 SGI Obsidian/Crimson/Gold Secret-Safe Native Tkinter Host Control Panel & Remote Client GUI.

NEVER displays Bowser's secret traps, targets, or private choices on the host screen.
"""
import os
import random
import shutil
import subprocess
import tkinter as tk
from tkinter import messagebox, ttk
import webbrowser

from core import APP_VERSION
from core.config import ConfigStore
from core.controllers import LOGICAL_BTNS, PRESETS
from core.paths import get_bundle_root
from core.qr_gen import generate_qr_matrix
from core.remote_client import RemoteClient
from core.tunnel import TunnelManager, lan_ips

ROOT_DIR = get_bundle_root()
ICON_PNG = os.path.join(ROOT_DIR, "assets", "bowser_icon.png")
ICON_LOGO = os.path.join(ROOT_DIR, "assets", "bowser_logo_48.png")
ICON_ICO = os.path.join(ROOT_DIR, "assets", "bowser_icon.ico")

# 1997 SGI Bowser's Keep Palette
BG = "#110917"
PANEL = "#1d1026"
PANEL2 = "#291636"
BORDER = "#5a2a47"
CRIMSON = "#c8232c"
CRIMSON_HI = "#e93a32"
GOLD = "#f5c542"
GOLD_DIM = "#c4962c"
TEXT = "#fff3dc"
MUTED = "#b89ec4"
GOOD = "#46d16e"
WARN = "#ffae34"
BAD = "#ff4a5c"


def open_gamepad_browser(url: str):
    """Open the GamePad UI in app-mode browser if available, else default browser."""
    # On SteamOS/Linux, prefer Firefox (avoiding Chrome white-screen issues), then Chromium app-mode
    if os.name != "nt":
        for browser, args in (
            ("firefox", ["--new-window", url]),
            ("flatpak", ["run", "org.mozilla.firefox", "--new-window", url]),
            ("chromium", [f"--app={url}"]),
            ("google-chrome", [f"--app={url}"]),
        ):
            exe = shutil.which(browser)
            if exe:
                if browser == "flatpak":
                    # Only use flatpak firefox if installed
                    chk = subprocess.run([exe, "info", "org.mozilla.firefox"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                    if chk.returncode != 0:
                        continue
                try:
                    subprocess.Popen([exe] + args, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                    return
                except Exception:
                    continue
    else:
        for edge_path in (
            r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
            r"C:\Program Files\Microsoft\Edge\Application\msedge.exe",
            r"C:\Program Files\Google\Chrome\Application\chrome.exe",
        ):
            if os.path.isfile(edge_path):
                try:
                    subprocess.Popen([edge_path, f"--app={url}"])
                    return
                except Exception:
                    continue
    webbrowser.open(url)


def draw_qr_on_canvas(canvas: tk.Canvas, text: str, pad: int = 10):
    canvas.delete("all")
    w = int(canvas.cget("width"))
    h = int(canvas.cget("height"))
    canvas.create_rectangle(0, 0, w, h, fill="#fff7e2", outline=GOLD, width=2)
    if not text:
        canvas.create_text(w // 2, h // 2, text="Click 'Host Online'\nfor QR Code", fill="#4a314f",
                           font=("TkDefaultFont", 10, "bold"), justify="center")
        return
    try:
        mat = generate_qr_matrix(text)
    except Exception:
        canvas.create_text(w // 2, h // 2, text="URL too long\nfor QR", fill=CRIMSON, justify="center")
        return
    n = len(mat)
    avail = min(w, h) - pad * 2
    cell = max(2, avail // n)
    total = cell * n
    ox = (w - total) // 2
    oy = (h - total) // 2
    for r, row in enumerate(mat):
        y0 = oy + r * cell
        for c, val in enumerate(row):
            if val:
                x0 = ox + c * cell
                canvas.create_rectangle(x0, y0, x0 + cell, y0 + cell, fill="#12060f", outline="")


def _apply_window_icon(root: tk.Tk):
    try:
        if os.name == "nt" and os.path.isfile(ICON_ICO):
            root.iconbitmap(ICON_ICO)
        elif os.path.isfile(ICON_PNG):
            img = tk.PhotoImage(file=ICON_PNG)
            root.iconphoto(True, img)
            root._icon_ref = img
    except Exception:
        pass


class RemapDialog(tk.Toplevel):
    """Custom button remapping dialog saved persistently by controller key."""

    def __init__(self, parent, dev: dict, on_save):
        super().__init__(parent)
        self.title(f"Custom Remap - {dev['name']}")
        self.configure(bg=BG)
        self.resizable(False, False)
        self.transient(parent)
        self.grab_set()
        self.dev = dev
        self.on_save = on_save
        self.vars = {}

        tk.Label(self, text=f"Remap Buttons: {dev['name']}", bg=BG, fg=GOLD,
                 font=("TkDefaultFont", 12, "bold")).pack(padx=14, pady=(12, 4))
        tk.Label(self, text="Map each physical button to its GameCube / Bowser action:",
                 bg=BG, fg=MUTED, font=("TkDefaultFont", 9)).pack(padx=14, pady=(0, 8))

        grid = tk.Frame(self, bg=PANEL, bd=2, relief="ridge")
        grid.pack(padx=14, pady=6, fill="x")

        current_remap = dict(dev.get("remap") or {})
        choices = list(LOGICAL_BTNS)
        for i, phys in enumerate(("a", "b", "x", "y", "lb", "rb", "back", "start")):
            r, c = divmod(i, 2)
            tk.Label(grid, text=f"Physical {phys.upper()}:", bg=PANEL, fg=TEXT,
                     font=("TkDefaultFont", 9, "bold"), width=13, anchor="e").grid(row=r, column=c * 2, padx=6, pady=5)
            v = tk.StringVar(value=current_remap.get(phys, phys))
            self.vars[phys] = v
            cb = ttk.Combobox(grid, textvariable=v, values=choices, state="readonly", width=10)
            cb.grid(row=r, column=c * 2 + 1, padx=6, pady=5)

        dz_row = tk.Frame(self, bg=BG)
        dz_row.pack(fill="x", padx=14, pady=6)
        tk.Label(dz_row, text="Stick Deadzone:", bg=BG, fg=TEXT, font=("TkDefaultFont", 9, "bold")).pack(side="left")
        self.dz_var = tk.DoubleVar(value=float(dev.get("deadzone", 0.15)))
        tk.Scale(dz_row, from_=0.05, to=0.40, resolution=0.01, orient="horizontal", variable=self.dz_var,
                 bg=BG, fg=GOLD, troughcolor=PANEL2, highlightthickness=0, length=180).pack(side="left", padx=8)

        btns = tk.Frame(self, bg=BG)
        btns.pack(pady=10)
        tk.Button(btns, text="Save Mapping", bg=CRIMSON, fg=TEXT, activebackground=CRIMSON_HI,
                  relief="raised", bd=3, font=("TkDefaultFont", 10, "bold"), command=self._save).pack(side="left", padx=6)
        tk.Button(btns, text="Reset to Preset", bg=PANEL2, fg=GOLD, relief="raised", bd=2,
                  command=self._reset).pack(side="left", padx=6)
        tk.Button(btns, text="Cancel", bg=PANEL2, fg=TEXT, relief="raised", bd=2,
                  command=self.destroy).pack(side="left", padx=6)

    def _reset(self):
        self.on_save({}, 0.15)
        self.destroy()

    def _save(self):
        remap = {k: v.get() for k, v in self.vars.items()}
        self.on_save(remap, self.dz_var.get())
        self.destroy()


class HostControlPanel:
    """Secret-Safe Native Tkinter Host Control Panel for Bowser Companion App v2."""

    def __init__(self, app_ctrl):
        """app_ctrl provides: config, port, https_port, controllers, tunnel, get_game(),
        is_mock(), toggle_mock(), get_ws_clients(), shutdown()."""
        self.app = app_ctrl
        self.root = tk.Tk()
        self.root.title(f"Bowser GamePad v{APP_VERSION} (Live 3D View) - Host Control Panel (Secret-Safe)")
        self.root.configure(bg=BG)
        self.root.geometry("920x660")
        self.root.minsize(820, 600)
        _apply_window_icon(self.root)

        self._selected_dev_id = None
        self._last_qr_url = None
        self._build_styles()
        self._build_ui()
        self.root.protocol("WM_DELETE_WINDOW", self._on_close)
        self._tick()

    def _build_styles(self):
        style = ttk.Style(self.root)
        try:
            style.theme_use("clam")
        except Exception:
            pass
        style.configure("TCombobox", fieldbackground=PANEL2, background=PANEL, foreground=TEXT)

    def _build_ui(self):
        # Top SGI Header Banner
        hdr = tk.Frame(self.root, bg=PANEL, bd=3, relief="ridge")
        hdr.pack(fill="x", padx=10, pady=(10, 6))

        left_hdr = tk.Frame(hdr, bg=PANEL)
        left_hdr.pack(side="left", padx=12, pady=8)
        logo_path = ICON_LOGO if os.path.isfile(ICON_LOGO) else ICON_PNG
        if os.path.isfile(logo_path):
            try:
                self._hdr_logo = tk.PhotoImage(file=logo_path)
                tk.Label(left_hdr, image=self._hdr_logo, bg=PANEL).pack(side="left", padx=(0, 10))
            except Exception:
                pass
        title_box = tk.Frame(left_hdr, bg=PANEL)
        title_box.pack(side="left")
        tk.Label(title_box, text="BOWSER GAMEPAD v3 · LIVE 3D VIEW", bg=PANEL, fg=GOLD,
                 font=("TkDefaultFont", 16, "bold")).pack(anchor="w")
        tk.Label(title_box, text="SECRET-SAFE HOST CONTROL PANEL  |  46 Real 3D Boards · BTL1 Live Telemetry · Bowser's choices stay hidden",
                 bg=PANEL, fg=MUTED, font=("TkDefaultFont", 9)).pack(anchor="w")

        right_hdr = tk.Frame(hdr, bg=PANEL)
        right_hdr.pack(side="right", padx=12, pady=8)
        self.btn_open = tk.Button(
            right_hdr, text="Open GamePad Window", bg=CRIMSON, fg=TEXT,
            activebackground=CRIMSON_HI, activeforeground=TEXT,
            relief="raised", bd=3, padx=14, pady=6, font=("TkDefaultFont", 10, "bold"),
            command=self._open_gamepad,
        )
        self.btn_open.pack(side="left", padx=4)
        self.btn_mock = tk.Button(
            right_hdr, text="Practice Mode: OFF", bg=PANEL2, fg=GOLD,
            activebackground=BORDER, activeforeground=GOLD,
            relief="raised", bd=3, padx=12, pady=6, font=("TkDefaultFont", 10, "bold"),
            command=self._toggle_mock,
        )
        self.btn_mock.pack(side="left", padx=4)

        # Public Status Bar (Dolphin Link + Public Board/Turn/Phase ONLY)
        stat_bar = tk.Frame(self.root, bg=PANEL2, bd=2, relief="groove")
        stat_bar.pack(fill="x", padx=10, pady=(0, 6))

        self.lbl_dolphin = tk.Label(stat_bar, text="● Dolphin: Searching...", bg=PANEL2, fg=WARN,
                                    font=("TkDefaultFont", 10, "bold"))
        self.lbl_dolphin.pack(side="left", padx=12, pady=6)
        self.lbl_board = tk.Label(stat_bar, text="Board: --  |  Turn: --  |  Phase: Waiting",
                                  bg=PANEL2, fg=TEXT, font=("TkDefaultFont", 10))
        self.lbl_board.pack(side="left", padx=12, pady=6)
        self.lbl_clients = tk.Label(stat_bar, text="Live WS Clients: 0", bg=PANEL2, fg=MUTED,
                                    font=("TkDefaultFont", 9, "bold"))
        self.lbl_clients.pack(side="right", padx=12, pady=6)

        # Main 2-column Body
        body = tk.Frame(self.root, bg=BG)
        body.pack(fill="both", expand=True, padx=10, pady=4)
        body.columnconfigure(0, weight=3)
        body.columnconfigure(1, weight=2)
        body.rowconfigure(0, weight=1)

        # LEFT: Live Controller Manager
        ctrl_card = tk.Frame(body, bg=PANEL, bd=3, relief="ridge")
        ctrl_card.grid(row=0, column=0, sticky="nsew", padx=(0, 6))

        tk.Label(ctrl_card, text="LIVE CONTROLLER MANAGER", bg=PANEL, fg=GOLD,
                 font=("TkDefaultFont", 11, "bold")).pack(anchor="w", padx=12, pady=(10, 2))
        self.lbl_sync = tk.Label(ctrl_card, text="Bowser Sync: Unclaimed (Computer Bowser active until claimed)",
                                 bg=PANEL, fg=WARN, font=("TkDefaultFont", 9, "bold"))
        self.lbl_sync.pack(anchor="w", padx=12, pady=(0, 6))

        list_frame = tk.Frame(ctrl_card, bg=PANEL)
        list_frame.pack(fill="both", expand=True, padx=12, pady=4)
        self.ctrl_list = tk.Listbox(
            list_frame, bg="#140a1d", fg=TEXT, selectbackground=CRIMSON, selectforeground=TEXT,
            font=("TkFixedFont", 10), bd=2, relief="sunken", activestyle="none", height=8,
        )
        self.ctrl_list.pack(side="left", fill="both", expand=True)
        self.ctrl_list.bind("<<ListboxSelect>>", self._on_dev_select)

        # Live Stick / Button Telemetry Strip
        tele = tk.Frame(ctrl_card, bg=PANEL2, bd=2, relief="sunken")
        tele.pack(fill="x", padx=12, pady=6)
        self.lbl_tele = tk.Label(tele, text="Select a controller to inspect live stick, trigger & button input.",
                                 bg=PANEL2, fg=GOLD, font=("TkFixedFont", 9), anchor="w", justify="left")
        self.lbl_tele.pack(fill="x", padx=8, pady=6)

        # Controller Action Controls
        act_row1 = tk.Frame(ctrl_card, bg=PANEL)
        act_row1.pack(fill="x", padx=12, pady=4)
        tk.Button(act_row1, text="Claim for Bowser", bg=CRIMSON, fg=TEXT, activebackground=CRIMSON_HI,
                  relief="raised", bd=2, font=("TkDefaultFont", 9, "bold"),
                  command=self._claim_selected).pack(side="left", padx=(0, 6))
        tk.Button(act_row1, text="Unclaim", bg=PANEL2, fg=TEXT, relief="raised", bd=2,
                  font=("TkDefaultFont", 9), command=self._unclaim).pack(side="left", padx=(0, 6))
        tk.Button(act_row1, text="Rumble Test", bg=PANEL2, fg=GOLD, relief="raised", bd=2,
                  font=("TkDefaultFont", 9, "bold"), command=self._rumble_test).pack(side="left", padx=(0, 6))
        tk.Button(act_row1, text="Custom Remap...", bg=PANEL2, fg=TEXT, relief="raised", bd=2,
                  font=("TkDefaultFont", 9), command=self._open_remap).pack(side="left")

        act_row2 = tk.Frame(ctrl_card, bg=PANEL)
        act_row2.pack(fill="x", padx=12, pady=(4, 12))
        tk.Label(act_row2, text="Layout Preset:", bg=PANEL, fg=MUTED, font=("TkDefaultFont", 9, "bold")).pack(side="left")
        self.preset_var = tk.StringVar(value="xbox")
        self.preset_cb = ttk.Combobox(
            act_row2, textvariable=self.preset_var,
            values=list(PRESETS.keys()), state="readonly", width=14,
        )
        self.preset_cb.pack(side="left", padx=6)
        self.preset_cb.bind("<<ComboboxSelected>>", self._on_preset_change)
        tk.Label(act_row2, text="(xbox / gamecube / switch / playstation)", bg=PANEL, fg=MUTED,
                 font=("TkDefaultFont", 8)).pack(side="left", padx=4)

        # RIGHT: Host Online + PIN + QR Code
        net_card = tk.Frame(body, bg=PANEL, bd=3, relief="ridge")
        net_card.grid(row=0, column=1, sticky="nsew", padx=(6, 0))

        tk.Label(net_card, text="HOST ONLINE & QR LINK", bg=PANEL, fg=GOLD,
                 font=("TkDefaultFont", 11, "bold")).pack(anchor="w", padx=12, pady=(10, 4))

        # Online button + PIN toggle
        top_net = tk.Frame(net_card, bg=PANEL)
        top_net.pack(fill="x", padx=12, pady=4)
        self.btn_online = tk.Button(
            top_net, text="Host Online", bg=CRIMSON, fg=TEXT, activebackground=CRIMSON_HI,
            relief="raised", bd=3, padx=12, pady=4, font=("TkDefaultFont", 10, "bold"),
            command=self._toggle_online,
        )
        self.btn_online.pack(side="left")
        self.btn_copy = tk.Button(
            top_net, text="Copy Link", bg=PANEL2, fg=GOLD, relief="raised", bd=2,
            padx=10, pady=4, font=("TkDefaultFont", 9, "bold"), command=self._copy_link,
        )
        self.btn_copy.pack(side="left", padx=8)

        # 4-Digit Room PIN row
        pin_row = tk.Frame(net_card, bg=PANEL2, bd=2, relief="groove")
        pin_row.pack(fill="x", padx=12, pady=6)
        self.pin_enabled_var = tk.BooleanVar(value=bool(self.app.config.get("pin_enabled", False)))
        tk.Checkbutton(
            pin_row, text="4-Digit Room PIN", variable=self.pin_enabled_var,
            bg=PANEL2, fg=TEXT, selectcolor=BG, activebackground=PANEL2, activeforeground=GOLD,
            font=("TkDefaultFont", 9, "bold"), command=self._toggle_pin,
        ).pack(side="left", padx=6, pady=4)
        self.lbl_pin = tk.Label(pin_row, text=self.app.config.get("pin_code", "0000"),
                                bg=PANEL2, fg=GOLD, font=("TkFixedFont", 12, "bold"))
        self.lbl_pin.pack(side="left", padx=6)
        tk.Button(pin_row, text="New PIN", bg=PANEL, fg=MUTED, relief="raised", bd=1,
                  font=("TkDefaultFont", 8), command=self._regen_pin).pack(side="right", padx=6, pady=4)

        # Tunnel status & active URL
        self.lbl_tunnel = tk.Label(net_card, text="Local LAN ready", bg=PANEL, fg=MUTED,
                                   font=("TkDefaultFont", 9), wraplength=320, justify="left")
        self.lbl_tunnel.pack(anchor="w", padx=12, pady=(2, 2))
        self.url_var = tk.StringVar(value=self._best_share_url())
        url_ent = tk.Entry(net_card, textvariable=self.url_var, state="readonly",
                           readonlybackground="#140a1d", fg=GOLD, font=("TkFixedFont", 9), relief="sunken", bd=2)
        url_ent.pack(fill="x", padx=12, pady=(0, 8))

        # Native Tkinter QR Code Canvas
        self.qr_canvas = tk.Canvas(net_card, width=220, height=220, bg="#fff7e2", highlightthickness=0)
        self.qr_canvas.pack(pady=4)

        self.lbl_lan = tk.Label(net_card, text="", bg=PANEL, fg=MUTED, font=("TkDefaultFont", 8), justify="center")
        self.lbl_lan.pack(padx=12, pady=(4, 10))

        # Footer note
        foot = tk.Label(
            self.root,
            text=f"Local URL: http://localhost:{self.app.port}  |  60Hz Binary WebSocket Active  |  Keep this window open while playing",
            bg=BG, fg=MUTED, font=("TkDefaultFont", 8),
        )
        foot.pack(pady=(2, 8))

        self._dev_ids = []

    def _best_share_url(self) -> str:
        tinfo = self.app.tunnel.info()
        base = tinfo.get("url")
        if not base:
            ips = lan_ips()
            if ips:
                if self.app.https_port:
                    base = f"https://{ips[0]}:{self.app.https_port}"
                else:
                    base = f"http://{ips[0]}:{self.app.port}"
            else:
                base = f"http://localhost:{self.app.port}"
        if self.pin_enabled_var.get():
            pin = self.app.config.get("pin_code", "")
            if pin:
                return f"{base}/?pin={pin}"
        return base

    def _open_gamepad(self):
        open_gamepad_browser(f"http://127.0.0.1:{self.app.port}")

    def _toggle_mock(self):
        self.app.toggle_mock()
        on = self.app.is_mock()
        self.btn_mock.configure(
            text="Practice Mode: ON" if on else "Practice Mode: OFF",
            bg=GOOD if on else PANEL2,
            fg=BG if on else GOLD,
        )

    def _toggle_online(self):
        tinfo = self.app.tunnel.info()
        if tinfo["state"] in ("starting", "online"):
            self.app.tunnel.stop()
            self.btn_online.configure(text="Host Online", bg=CRIMSON)
        else:
            self.app.tunnel.start(auto_download=True)
            self.btn_online.configure(text="Stop Online", bg=GOLD_DIM)

    def _toggle_pin(self):
        self.app.config.set("pin_enabled", bool(self.pin_enabled_var.get()))
        self._last_qr_url = None  # force QR refresh

    def _regen_pin(self):
        pin = "%04d" % random.randint(1000, 9999)
        self.app.config.set("pin_code", pin)
        self.lbl_pin.configure(text=pin)
        self._last_qr_url = None

    def _copy_link(self):
        url = self._best_share_url()
        self.root.clipboard_clear()
        self.root.clipboard_append(url)
        self.root.update()
        self.lbl_tunnel.configure(text="Copied link to clipboard!", fg=GOOD)

    def _on_dev_select(self, _evt=None):
        sel = self.ctrl_list.curselection()
        if not sel:
            return
        idx = sel[0]
        if 0 <= idx < len(self._dev_ids):
            self._selected_dev_id = self._dev_ids[idx]
            devs = self.app.controllers.devices()
            d = next((x for x in devs if x["id"] == self._selected_dev_id), None)
            if d:
                self.preset_var.set(d.get("preset", "xbox"))

    def _claim_selected(self):
        if self._selected_dev_id:
            self.app.controllers.claim(self._selected_dev_id)
        else:
            if not self.app.controllers.claim():
                messagebox.showinfo("Claim Controller", "Select a controller from the list first, or press START on it and click Claim.")

    def _unclaim(self):
        self.app.controllers.unclaim()

    def _rumble_test(self):
        dev_id = self._selected_dev_id
        ok = self.app.controllers.rumble(0.85, 0.55, 300, dev_id=dev_id)
        game = self.app.get_game()
        if game and hasattr(game, "trigger_rumble"):
            game.trigger_rumble("test")
        if not ok:
            self.lbl_tele.configure(text="Rumble test dispatched (Note: selected controller backend may not support native FF).")

    def _on_preset_change(self, _evt=None):
        if self._selected_dev_id:
            self.app.controllers.set_device_profile(self._selected_dev_id, preset=self.preset_var.get())

    def _open_remap(self):
        devs = self.app.controllers.devices()
        d = next((x for x in devs if x["id"] == self._selected_dev_id), None)
        if not d:
            messagebox.showinfo("Custom Remap", "Select a controller from the list first.")
            return
        RemapDialog(
            self.root, d,
            lambda remap, dz: self.app.controllers.set_device_profile(d["id"], remap=remap, deadzone=dz),
        )

    def _tick(self):
        # 1) Update public Dolphin / Mock status (SECRET-SAFE: no traps/choices/hidden block!)
        game = self.app.get_game()
        st = self.app.hub.last_state if self.app.hub and self.app.hub.last_state else (game.state() if game else None)
        if st and st.get("connected"):
            mode_txt = "PRACTICE MODE" if st.get("mock") else "LINKED TO DOLPHIN"
            self.lbl_dolphin.configure(text=f"● {mode_txt}", fg=GOOD)
            board = st.get("board") or "Menu / Waiting"
            turn = f"{st.get('turn', 0)}/{st.get('max_turn', 0)}" if st.get("active") else "--"
            pub_phase = {
                "idle": "Heroes' Turn", "plan": "Bowser Scheming (Secret)", "roll": "Bowser Rolling",
                "junction": "Bowser Moving", "moving": "Bowser Moving", "reroll": "Bowser Rolling",
                "mg_live": "Live Minigame", "mg_wait": "Minigame Running", "mg_cannon": "Minigame",
                "mg_bomb": "Minigame", "mg_plan": "Minigame Setup", "game_over": "Game Over",
            }.get(st.get("phase", "idle"), "Active")
            self.lbl_board.configure(text=f"Board: {board}  |  Turn: {turn}  |  Phase: {pub_phase}")
        else:
            why = (st or {}).get("reason", "Searching for Dolphin...")
            self.lbl_dolphin.configure(text=f"● Dolphin: {why[:48]}", fg=WARN)
            self.lbl_board.configure(text="Board: --  |  Turn: --  |  Phase: Waiting")

        ws_n = self.app.hub.client_count() if self.app.hub else 0
        self.lbl_clients.configure(text=f"Live WS Clients: {ws_n}")

        # 2) Update Controller Manager list & live telemetry
        devs = self.app.controllers.devices()
        cur_ids = [d["id"] for d in devs]
        if cur_ids != self._dev_ids or len(devs) != self.ctrl_list.size():
            self._dev_ids = cur_ids
            self.ctrl_list.delete(0, tk.END)
            for d in devs:
                mark = "[BOWSER] " if d["claimed"] else "         "
                rb = "FF" if d["rumble"] else "--"
                self.ctrl_list.insert(tk.END, f"{mark}{d['name'][:30]:30s} [{d['backend']:6s}] ({d['preset']}) {rb}")
            if self._selected_dev_id in cur_ids:
                idx = cur_ids.index(self._selected_dev_id)
                self.ctrl_list.selection_set(idx)
        else:
            # Refresh claimed badge in-place
            for i, d in enumerate(devs):
                mark = "[BOWSER] " if d["claimed"] else "         "
                rb = "FF" if d["rumble"] else "--"
                line = f"{mark}{d['name'][:30]:30s} [{d['backend']:6s}] ({d['preset']}) {rb}"
                if self.ctrl_list.get(i) != line:
                    sel = self.ctrl_list.curselection()
                    self.ctrl_list.delete(i)
                    self.ctrl_list.insert(i, line)
                    if i in sel:
                        self.ctrl_list.selection_set(i)

        synced = game.synced() if game else self.app.controllers.picked()
        c_st = self.app.controllers.status()
        if synced:
            who = c_st.get("name") or "Remote / Browser Controller"
            self.lbl_sync.configure(text=f"● Bowser Synced: {who} (Player controls Bowser)", fg=GOOD)
        else:
            self.lbl_sync.configure(text="○ Bowser Unclaimed: Computer Bowser plays minigames until claimed", fg=WARN)

        sel_dev = next((d for d in devs if d["id"] == self._selected_dev_id), devs[0] if devs else None)
        if sel_dev:
            lv = sel_dev["live"]
            btns = " ".join(b.upper() for b in lv["pressed"]) or "(none)"
            self.lbl_tele.configure(
                text=f"L:({lv['lx']:+.2f},{lv['ly']:+.2f}) R:({lv['rx']:+.2f},{lv['ry']:+.2f}) "
                     f"LT:{int(lv['lt']*100):3d}% RT:{int(lv['rt']*100):3d}%\nButtons: {btns}"
            )
        else:
            self.lbl_tele.configure(text="No local controllers detected. Plug in USB/Bluetooth or connect remotely.")

        # 3) Update Tunnel + QR Code
        tinfo = self.app.tunnel.info()
        if tinfo["state"] == "online":
            self.btn_online.configure(text="Stop Online", bg=GOOD, fg=BG)
            self.lbl_tunnel.configure(text=f"● {tinfo['status']}", fg=GOOD)
        elif tinfo["state"] == "starting":
            self.btn_online.configure(text="Cancel...", bg=GOLD_DIM, fg=BG)
            self.lbl_tunnel.configure(text=f"◌ {tinfo['status']}", fg=WARN)
        else:
            self.btn_online.configure(text="Host Online", bg=CRIMSON, fg=TEXT)
            self.lbl_tunnel.configure(text=tinfo["status"], fg=MUTED)

        share_url = self._best_share_url()
        self.url_var.set(share_url)
        if share_url != self._last_qr_url:
            self._last_qr_url = share_url
            draw_qr_on_canvas(self.qr_canvas, share_url)

        lan_txt = ", ".join(tinfo.get("lan", [])[:2]) or f"http://localhost:{self.app.port}"
        if self.app.https_port and tinfo.get("lan"):
            lan_txt += f"\niPad HTTPS: https://{lan_ips()[0]}:{self.app.https_port}"
        self.lbl_lan.configure(text=f"LAN: {lan_txt}")

        self.root.after(150, self._tick)

    def _on_close(self):
        self.app.shutdown()
        self.root.destroy()

    def run(self):
        self.root.mainloop()


class RemoteClientGUI:
    """Compact Native Remote Client GUI for friends (works behind Parsec!)."""

    def __init__(self, initial_url: str = "", initial_pin: str = ""):
        self.config = ConfigStore()
        self.root = tk.Tk()
        self.root.title(f"Bowser Companion v{APP_VERSION} - Remote Controller Mode")
        self.root.configure(bg=BG)
        self.root.geometry("460x360")
        self.root.resizable(False, False)
        _apply_window_icon(self.root)

        self.client = None
        tk.Label(self.root, text="BOWSER REMOTE CONTROLLER", bg=BG, fg=GOLD,
                 font=("TkDefaultFont", 14, "bold")).pack(pady=(14, 2))
        tk.Label(self.root, text="Background 60Hz Binary Streamer + Rumble (works behind Parsec!)",
                 bg=BG, fg=MUTED, font=("TkDefaultFont", 9)).pack(pady=(0, 10))

        box = tk.Frame(self.root, bg=PANEL, bd=2, relief="ridge")
        box.pack(fill="x", padx=16, pady=6)

        tk.Label(box, text="Host Link (Cloudflare / LAN URL):", bg=PANEL, fg=TEXT,
                 font=("TkDefaultFont", 9, "bold")).pack(anchor="w", padx=10, pady=(10, 2))
        self.url_var = tk.StringVar(value=initial_url or self.config.get("last_remote_url", ""))
        tk.Entry(box, textvariable=self.url_var, bg="#140a1d", fg=GOLD, insertbackground=GOLD,
                 font=("TkFixedFont", 10)).pack(fill="x", padx=10, pady=(0, 8))

        pin_f = tk.Frame(box, bg=PANEL)
        pin_f.pack(fill="x", padx=10, pady=(0, 10))
        tk.Label(pin_f, text="4-Digit Room PIN (if enabled):", bg=PANEL, fg=TEXT,
                 font=("TkDefaultFont", 9, "bold")).pack(side="left")
        self.pin_var = tk.StringVar(value=initial_pin or self.config.get("last_remote_pin", ""))
        tk.Entry(pin_f, textvariable=self.pin_var, width=8, bg="#140a1d", fg=GOLD, insertbackground=GOLD,
                 font=("TkFixedFont", 11, "bold")).pack(side="left", padx=8)

        btns = tk.Frame(self.root, bg=BG)
        btns.pack(pady=10)
        self.btn_conn = tk.Button(
            btns, text="Connect & Stream", bg=CRIMSON, fg=TEXT, activebackground=CRIMSON_HI,
            relief="raised", bd=3, padx=16, pady=6, font=("TkDefaultFont", 10, "bold"),
            command=self._toggle_connect,
        )
        self.btn_conn.pack(side="left", padx=6)
        tk.Button(btns, text="Open Web UI", bg=PANEL2, fg=GOLD, relief="raised", bd=2,
                  padx=12, pady=6, font=("TkDefaultFont", 9, "bold"), command=self._open_web).pack(side="left", padx=6)

        self.lbl_status = tk.Label(self.root, text="Paste the host link above and click Connect.",
                                   bg=PANEL2, fg=TEXT, bd=2, relief="sunken", wraplength=410, pady=10, padx=10)
        self.lbl_status.pack(fill="x", padx=16, pady=6)

        self.lbl_stats = tk.Label(self.root, text="Packets sent: 0  |  Rumble pulses: 0",
                                  bg=BG, fg=MUTED, font=("TkFixedFont", 9))
        self.lbl_stats.pack(pady=4)

        self.root.protocol("WM_DELETE_WINDOW", self._on_close)
        self._tick()

    def _open_web(self):
        u = RemoteClient._normalize_url(self.url_var.get())
        if not u:
            return
        pin = self.pin_var.get().strip()
        if pin:
            u = f"{u}/?pin={pin}"
        open_gamepad_browser(u)

    def _toggle_connect(self):
        if self.client is not None:
            self.client.stop()
            self.client = None
            self.btn_conn.configure(text="Connect & Stream", bg=CRIMSON, fg=TEXT)
            self.lbl_status.configure(text="Disconnected.", fg=MUTED)
            return
        url = self.url_var.get().strip()
        if not url:
            messagebox.showwarning("Missing Link", "Paste the host's link first.")
            return
        pin = self.pin_var.get().strip()
        self.config.update({"last_remote_url": url, "last_remote_pin": pin})
        self.client = RemoteClient(url, pin=pin, config=self.config, on_status=self._on_status)
        self.client.start()
        self.btn_conn.configure(text="Disconnect", bg=GOOD, fg=BG)

    def _on_status(self, state: str, msg: str):
        color = GOOD if state == "connected" else BAD if state == "auth_error" else WARN
        self.root.after(0, lambda: self.lbl_status.configure(text=msg, fg=color))

    def _tick(self):
        if self.client is not None:
            self.lbl_stats.configure(
                text=f"Packets sent: {self.client.packets_sent}  |  Rumble pulses: {self.client.rumbles_rx}"
            )
        self.root.after(250, self._tick)

    def _on_close(self):
        if self.client:
            self.client.stop()
        self.root.destroy()

    def run(self):
        self.root.mainloop()
