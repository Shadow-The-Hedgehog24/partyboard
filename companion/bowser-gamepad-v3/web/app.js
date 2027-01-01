/* Bowser Companion v2 - Ultra-Low-Latency WebSocket + 60Hz Binary Pad + 100% Controller Nav + Interactive Map + Ripped Game Audio */
(() => {
  const $ = (id) => document.getElementById(id);
  const PAGE_ID = "gp-" + Math.random().toString(36).slice(2, 10);

  const HERO_COLORS = ["#ff5b5b", "#4fd16a", "#ffd04a", "#5aa8ff"];
  const GAME_TAGS = { 8: "SMP", 9: "MPS", 10: "MP10", 11: "Jamboree" };
  const gameTag = (g) => GAME_TAGS[g] || ("MP" + (g || 4));
  const TYPE_COLORS = {
    1: "#3f8cff", 2: "#ff4d5e", 3: "#a352ff", 4: "#ff86c8", 5: "#1fb8a6", 6: "#44c767",
    7: "#ff9a2e", 9: "#a9bcff", 11: "#d9b300", 12: "#21cdf5", 13: "#b9793c", 14: "#b4cc1e", 15: "#efe6d2",
  };
  const TYPE_NAMES = {
    1: "Blue", 2: "Red", 3: "Bowser", 4: "Mushroom", 5: "Battle", 6: "Happening",
    7: "Fortune", 9: "Warp", 11: "Chance", 12: "Item", 13: "Bank", 14: "Game Guy", 15: "Mini-Game",
  };
  const SMALL_TYPES = [0, 8, 10];
  const MAIN_TABS = ["map", "abilities", "heroes", "minigames", "settings"];
  const GC = { left: 0x1, right: 0x2, down: 0x4, up: 0x8, z: 0x10, r: 0x20, l: 0x40, a: 0x100, b: 0x200, x: 0x400, y: 0x800, start: 0x1000 };
  const PAD = { A: 0, B: 1, X: 2, Y: 3, L: 4, R: 5, LT: 6, RT: 7, SELECT: 8, START: 9, UP: 12, DOWN: 13, LEFT: 14, RIGHT: 15 };
  const MG_PHASES = ["mg_cannon", "mg_wait", "mg_live", "mg_bomb"];

  let state = null;
  let ws = null;
  let wsConnected = false;
  let wsRetryMs = 500;
  let activeTab = "abilities";
  let mode = null; // null | "trap" | "thwomp" | "shuffle" | "mg" | "hop" | "sink" | "penalty"
  let trapType = 0;
  let mgPage = 4;
  let lastEventSeq = null;
  let logLines = [];
  let pinCode = new URLSearchParams(location.search).get("pin") || sessionStorage.getItem("bowserPin") || "";

  // Map pan/zoom state (Right Stick + mouse wheel/drag) + Live 3D View toggle
  let mapCam = { zoom: 1.0, panX: 0, panY: 0, dragging: false, lastX: 0, lastY: 0 };
  let viewMode = localStorage.getItem("bowserViewMode") || "3d"; // "3d" | "2d"
  let spaceLabels = {}, spaceLabelKey = "", mapTargetIds = [], padMapId = 0, mapPickFn = () => {};
  let boardManifestLoaded = false;

  // Controller state
  let padActive = false, padIdx = 0, padChoice = localStorage.getItem("bowserPadChoice") || "";
  let padSwapXY = localStorage.getItem("bowserSwapXY") === "1";
  let padPrevBtns = {}, padRepeat = { dir: "", next: 0 };
  let lastBinKey = "", lastBinAt = 0;
  let audioVol = +(localStorage.getItem("bowserVol") ?? 0.75);
  let audioMuted = localStorage.getItem("bowserMuted") === "1";
  let rumbleOn = localStorage.getItem("bowserRumble") !== "0";
  let theme = localStorage.getItem("bowserTheme") || "sgi";

  // -------------------------------------------------------------------------
  // Real Ripped Game Audio Engine (Web Audio API for flawless iPadOS Safari + Desktop)
  // -------------------------------------------------------------------------
  const AUDIO_FILES = {
    laugh: "/assets/audio/bowser_laugh.wav",
    upset: "/assets/audio/bowser_upset.wav",
    roar: "/assets/audio/bowser_roar.wav",
    grunt: "/assets/audio/bowser_grunt.wav",
    kid: "/assets/audio/kid_laugh.wav",
    cursor: "/assets/audio/ui_cursor.wav",
    confirm: "/assets/audio/ui_confirm.wav",
    cancel: "/assets/audio/ui_cancel.wav",
    alert: "/assets/audio/ui_alert.wav",
  };
  const audioBuffers = {};
  const audioRaw = {};
  const audioLoading = {};
  const audioHtmlPool = {};
  let audioCtx = null;
  let audioGain = null;
  let audioUnlocked = false;

  if (navigator.audioSession) {
    try { navigator.audioSession.type = "playback"; } catch (e) {}
  }

  function ensureAudioCtx() {
    const AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) return null;
    if (!audioCtx) {
      audioCtx = new AC();
      audioGain = audioCtx.createGain();
      audioGain.gain.value = audioMuted ? 0 : Math.max(0, Math.min(1, audioVol));
      audioGain.connect(audioCtx.destination);
    }
    return audioCtx;
  }

  function fetchRawAudio(kind) {
    if (audioRaw[kind]) return Promise.resolve(audioRaw[kind]);
    const url = AUDIO_FILES[kind];
    if (!url) return Promise.resolve(null);
    return fetch(url, { credentials: "same-origin" })
      .then(r => (r.ok ? r.arrayBuffer() : null))
      .then(ab => { if (ab) audioRaw[kind] = ab; return ab; })
      .catch(() => null);
  }
  // Pre-fetch WAV bytes on page load (no gesture needed) so first tap is instant!
  Object.keys(AUDIO_FILES).forEach(fetchRawAudio);

  function decodeWav(ctx, arrayBuf) {
    return new Promise((resolve, reject) => {
      try {
        const ret = ctx.decodeAudioData(arrayBuf.slice(0), resolve, reject);
        if (ret && typeof ret.then === "function") ret.then(resolve, reject);
      } catch (e) {
        reject(e);
      }
    });
  }

  function preloadAudioBuffer(kind) {
    if (audioBuffers[kind]) return Promise.resolve(audioBuffers[kind]);
    if (audioLoading[kind]) return audioLoading[kind];
    const ctx = ensureAudioCtx();
    if (!ctx) return Promise.resolve(null);
    audioLoading[kind] = fetchRawAudio(kind)
      .then(ab => (ab ? decodeWav(ctx, ab) : null))
      .then(buf => { if (buf) audioBuffers[kind] = buf; return buf; })
      .catch(() => null);
    return audioLoading[kind];
  }

  function unlockAudio() {
    if (navigator.audioSession) {
      try { navigator.audioSession.type = "playback"; } catch (e) {}
    }
    const ctx = ensureAudioCtx();
    if (!ctx) return;
    if (ctx.state === "suspended") {
      ctx.resume().catch(() => {});
    }
    if (!audioUnlocked) {
      audioUnlocked = true;
      try {
        const silent = ctx.createBuffer(1, 1, 44100);
        const src = ctx.createBufferSource();
        src.buffer = silent;
        src.connect(ctx.destination);
        src.start(0);
      } catch (e) {}
      Object.keys(AUDIO_FILES).forEach(preloadAudioBuffer);
    }
  }
  ["pointerdown", "touchstart", "touchend", "click", "keydown"].forEach(ev => {
    window.addEventListener(ev, unlockAudio, { capture: true, passive: true });
  });

  function playHtmlAudio(kind) {
    const url = AUDIO_FILES[kind];
    if (!url) return false;
    try {
      let el = audioHtmlPool[kind];
      if (!el) { el = new Audio(url); el.preload = "auto"; audioHtmlPool[kind] = el; }
      el.volume = Math.max(0, Math.min(1, audioVol));
      el.currentTime = 0;
      const p = el.play();
      if (p && p.catch) p.catch(() => {});
      return true;
    } catch (e) {
      return false;
    }
  }

  function playSynthFallback(kind) {
    try {
      const ctx = ensureAudioCtx();
      if (!ctx) return;
      if (ctx.state === "suspended") ctx.resume().catch(() => {});
      const o = ctx.createOscillator(), g = ctx.createGain();
      o.connect(g); g.connect(ctx.destination);
      const t = audioCtx.currentTime;
      const freqs = { cursor: [520, 620, 0.06], confirm: [520, 880, 0.14], cancel: [420, 240, 0.12], alert: [220, 150, 0.22], laugh: [180, 120, 0.28], roar: [130, 85, 0.35] };
      const [f0, f1, dur] = freqs[kind] || [440, 660, 0.1];
      o.type = kind === "laugh" || kind === "roar" ? "sawtooth" : "triangle";
      o.frequency.setValueAtTime(f0, t);
      o.frequency.exponentialRampToValueAtTime(f1, t + dur);
      g.gain.setValueAtTime(audioVol * 0.25, t);
      g.gain.exponentialRampToValueAtTime(0.001, t + dur);
      o.start(t); o.stop(t + dur);
    } catch (e) {}
  }

  function playDecodedBuffer(ctx, buf) {
    try {
      if (ctx.state === "suspended") ctx.resume().catch(() => {});
      if (audioGain) audioGain.gain.value = audioMuted ? 0 : Math.max(0, Math.min(1, audioVol));
      const src = ctx.createBufferSource();
      src.buffer = buf;
      src.connect(audioGain || ctx.destination);
      src.start(0);
      return true;
    } catch (e) {
      return false;
    }
  }

  function playSound(kind) {
    if (audioMuted || audioVol <= 0.01) return;
    if (!AUDIO_FILES[kind]) return;
    unlockAudio();
    const ctx = ensureAudioCtx();
    if (!ctx) { playHtmlAudio(kind); return; }
    const cached = audioBuffers[kind];
    if (cached) {
      if (!playDecodedBuffer(ctx, cached)) playHtmlAudio(kind);
      return;
    }
    preloadAudioBuffer(kind).then(buf => {
      if (buf && !audioMuted && audioVol > 0.01) {
        if (!playDecodedBuffer(ctx, buf)) playHtmlAudio(kind);
      } else if (!buf) {
        playHtmlAudio(kind) || playSynthFallback(kind);
      }
    });
  }

  function triggerBrowserRumble(strong = 0.7, weak = 0.4, duration = 220) {
    if (!rumbleOn) return { ok: false, reason: "muted" };
    const dur = Math.min(1200, Math.max(40, Math.round(duration)));
    const sMag = Math.min(1, Math.max(0, strong));
    const wMag = Math.min(1, Math.max(0, weak));
    let fired = false;
    let padCount = 0;
    try {
      const pads = navigator.getGamepads ? [...navigator.getGamepads()].filter(Boolean) : [];
      padCount = pads.length;
      const targets = [];
      const chosen = pads.find(p => p.id === padChoice);
      if (chosen) targets.push(chosen);
      pads.forEach(p => { if (!targets.includes(p)) targets.push(p); });
      for (const g of targets) {
        const va = g.vibrationActuator;
        if (va && typeof va.playEffect === "function") {
          try {
            va.playEffect(va.type || "dual-rumble", {
              startDelay: 0, duration: dur, weakMagnitude: wMag, strongMagnitude: sMag,
            }).catch(() => {});
            fired = true;
            break;
          } catch (e) {}
        }
        if (va && typeof va.pulse === "function") {
          try {
            va.pulse(Math.max(sMag, wMag), dur).catch(() => {});
            fired = true;
            break;
          } catch (e) {}
        }
        if (g.hapticActuators && g.hapticActuators.length > 0) {
          for (const ha of g.hapticActuators) {
            if (ha && typeof ha.pulse === "function") {
              try {
                ha.pulse(Math.max(sMag, wMag), dur).catch(() => {});
                fired = true;
              } catch (e) {}
            }
          }
          if (fired) break;
        }
      }
      if (!fired && typeof navigator.vibrate === "function") {
        navigator.vibrate(dur);
        fired = true;
      }
    } catch (e) {}
    return { ok: fired, pads: padCount };
  }

  // -------------------------------------------------------------------------
  // Theme, Toast, Mood Avatar, Logging
  // -------------------------------------------------------------------------
  function applyTheme(t) {
    theme = t === "n64" ? "n64" : "sgi";
    document.documentElement.setAttribute("data-theme", theme);
    localStorage.setItem("bowserTheme", theme);
    $("btnThemeSwitch").textContent = `Theme: ${theme === "sgi" ? "1997 SGI" : "Classic N64"}`;
    $("btnTheme").textContent = theme === "sgi" ? "SGI" : "N64";
  }

  let toastTimer = null;
  function toast(msg, ms = 2800) {
    const el = $("toast");
    el.textContent = msg;
    el.style.display = "block";
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => { el.style.display = "none"; }, ms);
  }

  let moodTimer = null;
  function setAvatarMood(mood, ms = 2200) {
    const av = $("bowserAvatar");
    av.className = "avatar mood-" + mood;
    clearTimeout(moodTimer);
    if (ms > 0) moodTimer = setTimeout(() => { av.className = "avatar mood-idle"; }, ms);
  }

  function addLog(text) {
    const entry = { at: Date.now(), text };
    logLines = [entry, ...logLines].slice(0, 50);
    renderLog();
  }

  function renderLog() {
    const ul = $("eventLog");
    ul.innerHTML = logLines.map(e =>
      `<li><small>${new Date(e.at).toLocaleTimeString([], { hour: "2-digit", minute: "2-digit", second: "2-digit" })}</small>${escapeHtml(e.text)}</li>`
    ).join("");
  }

  function escapeHtml(s) {
    return String(s).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
  }

  // -------------------------------------------------------------------------
  // Ultra-Low-Latency WebSocket + PIN Auth + Command Dispatch
  // -------------------------------------------------------------------------
  function apiHeaders() {
    const h = { "Content-Type": "application/json" };
    if (pinCode) h["X-Bowser-Pin"] = pinCode;
    return h;
  }

  async function checkAuthAndConnect() {
    try {
      const url = pinCode ? `/api/auth?pin=${encodeURIComponent(pinCode)}` : "/api/auth";
      const r = await fetch(url, { headers: apiHeaders(), cache: "no-store" });
      const j = await r.json();
      if (j.pin_required && !j.ok) {
        $("pinOverlay").classList.add("open");
        $("pinInput").focus();
        return;
      }
      if (pinCode) {
        // Persist session cookie for assets/API
        await fetch("/api/auth", { method: "POST", headers: apiHeaders(), body: JSON.stringify({ pin: pinCode }) });
        sessionStorage.setItem("bowserPin", pinCode);
      }
      $("pinOverlay").classList.remove("open");
      connectWebSocket();
    } catch (e) {
      setTimeout(checkAuthAndConnect, 1200);
    }
  }

  function connectWebSocket() {
    if (ws && (ws.readyState === WebSocket.OPEN || ws.readyState === WebSocket.CONNECTING)) return;
    const proto = location.protocol === "https:" ? "wss:" : "ws:";
    const qs = `p=${encodeURIComponent(PAGE_ID)}` + (pinCode ? `&pin=${encodeURIComponent(pinCode)}` : "");
    const url = `${proto}//${location.host}/ws?${qs}`;
    try {
      ws = new WebSocket(url);
      ws.binaryType = "arraybuffer";
    } catch (e) {
      scheduleReconnect();
      return;
    }
    ws.onopen = () => {
      wsConnected = true;
      wsRetryMs = 500;
      $("reconnectOverlay").classList.remove("open");
      syncDirectHint();
    };
    ws.onmessage = (ev) => {
      if (typeof ev.data !== "string") return;
      try {
        const msg = JSON.parse(ev.data);
        if (msg.type === "state" && msg.data) {
          handleStateUpdate(msg.data);
        } else if (msg.type === "telemetry" && msg.data) {
          if (window.BowserLive3D) window.BowserLive3D.setTelemetry(msg.data);
        } else if (msg.type === "rumble") {
          triggerBrowserRumble(msg.strong, msg.weak, msg.duration);
        } else if (msg.type === "cmd_result" && !msg.ok && msg.why) {
          playSound("alert");
          toast(msg.why, 4000);
          addLog(msg.why);
        }
      } catch (e) {}
    };
    ws.onclose = () => {
      wsConnected = false;
      scheduleReconnect();
    };
    ws.onerror = () => {
      wsConnected = false;
    };
  }

  function scheduleReconnect() {
    $("wsJewel").className = "jewel bad";
    $("wsStatusText").textContent = "Reconnecting";
    $("reconnectOverlay").classList.add("open");
    setTimeout(() => {
      wsRetryMs = Math.min(4000, wsRetryMs * 1.5);
      connectWebSocket();
    }, wsRetryMs);
  }

  function sendCommand(type, arg0 = 0, arg1 = 0) {
    if (type === "taunt") {
      playSound("laugh");
      setAvatarMood("laugh", 1800);
    } else if (type !== "mg_live") {
      playSound("confirm");
    }
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify({ type: "cmd", cmd: type, arg0, arg1 }));
      return;
    }
    fetch("/api/cmd", { method: "POST", headers: apiHeaders(), body: JSON.stringify({ type, arg0, arg1 }) })
      .then(r => r.json())
      .then(j => { if (!j.ok && j.why) { playSound("alert"); toast(j.why, 4000); } })
      .catch(() => toast("Host unreachable"));
  }
  window.BowserSend = sendCommand;

  function sendBinaryPad(btn, sx, sy, cx, cy, tl, tr, flags = 0, jsMask = 0) {
    if (!ws || ws.readyState !== WebSocket.OPEN) {
      // Fallback HTTP POST if WS not ready
      fetch("/api/pad", {
        method: "POST", headers: apiHeaders(),
        body: JSON.stringify({ btn, x: sx, y: sy, sx: cx, sy: cy, l: tl, r: tr, picked: !!(flags & 1), page: PAGE_ID }),
      }).catch(() => {});
      return;
    }
    const buf = new ArrayBuffer(12);
    const dv = new DataView(buf);
    dv.setUint8(0, 0x42); // 'B'
    dv.setUint8(1, 0x50); // 'P'
    dv.setUint16(2, btn & 0xFFFF, false);
    dv.setInt8(4, Math.max(-72, Math.min(72, sx)));
    dv.setInt8(5, Math.max(-72, Math.min(72, sy)));
    dv.setInt8(6, Math.max(-72, Math.min(72, cx)));
    dv.setInt8(7, Math.max(-72, Math.min(72, cy)));
    dv.setUint8(8, Math.max(0, Math.min(255, tl)));
    dv.setUint8(9, Math.max(0, Math.min(255, tr)));
    dv.setUint8(10, flags & 0xFF);
    dv.setUint8(11, jsMask & 0xFF);
    ws.send(buf);
  }

  window.BowserCraneHold = (on) => {
    const ms = window.BowserMinigames.MgState;
    if (ms.craneHeld === on) return;
    ms.craneHeld = on;
    if (ms.craneTimer) { clearInterval(ms.craneTimer); ms.craneTimer = null; }
    const push = () => sendBinaryPad(ms.craneHeld ? GC.a : 0, 0, 0, 0, 0, 0, 0, 0x04, 0);
    if (on) ms.craneTimer = setInterval(push, 60);
    push();
    render();
  };
  ["pointerup", "pointercancel", "blur"].forEach(ev => window.addEventListener(ev, () => window.BowserCraneHold(false)));

  // -------------------------------------------------------------------------
  // State Handling + Event Audio/Mood Reactions
  // -------------------------------------------------------------------------
  function handleStateUpdate(s) {
    const prevPhase = state ? state.phase : null;
    state = s;
    window.BowserState = s;

    // React to new game events with real ripped Bowser audio + avatar mood!
    if (s.connected && s.event && s.event.text) {
      if (lastEventSeq !== null && s.event.seq !== lastEventSeq) {
        addLog(s.event.text);
        if (s.event.refused) {
          playSound("alert");
          toast(s.event.text, 4200);
        } else {
          const eid = s.event.id;
          if ([5, 6, 7, 10, 20, 23, 25, 27].includes(eid)) { playSound("laugh"); setAvatarMood("ambush", 2600); }
          else if ([4, 15, 19].includes(eid)) { playSound("kid"); setAvatarMood("laugh", 2000); }
          else if ([1, 21, 38, 39].includes(eid)) { playSound("roar"); setAvatarMood("turn", 2500); }
          else if ([8, 9, 17, 22, 24, 28].includes(eid)) { playSound("upset"); setAvatarMood("upset", 2200); }
          else if ([2, 18].includes(eid)) { playSound("grunt"); }
        }
      }
      lastEventSeq = s.event.seq;
    }

    if (prevPhase !== s.phase && s.phase === "plan") {
      setAvatarMood("turn", 3000);
      if (activeTab !== "abilities" && activeTab !== "map") setTab("abilities");
    }
    if (s.phase !== "plan") mode = null;

    render();
  }

  // -------------------------------------------------------------------------
  // Tabs & Navigation
  // -------------------------------------------------------------------------
  function setTab(tab) {
    if (!MAIN_TABS.includes(tab)) return;
    activeTab = tab;
    playSound("cursor");
    document.querySelectorAll(".tab-btn").forEach(b => b.classList.toggle("active", b.dataset.tab === tab));
    document.querySelectorAll(".tab-pane").forEach(p => p.classList.remove("active"));
    const pane = $("pane-" + tab);
    if (pane) pane.classList.add("active");
    // On desktop, clicking Board Map focuses the map; on mobile, switches full view to map
    document.body.classList.toggle("tab-map-full", tab === "map");
    if (window.BowserLive3D) setTimeout(() => window.BowserLive3D.resize(), 40);
    if (tab === "settings") refreshDevices();
    padIdx = 0;
    render();
    padApplyFocus();
  }

  function stepTab(dir) {
    const i = MAIN_TABS.indexOf(activeTab);
    setTab(MAIN_TABS[(i + dir + MAIN_TABS.length) % MAIN_TABS.length]);
  }

  // -------------------------------------------------------------------------
  // Interactive Live Board Map (Arrows, Reachable Range, Right Stick Pan/Zoom)
  // -------------------------------------------------------------------------
  function computeSpaceLabels(sp) {
    const key = [state.board_game, state.board, sp.length].join(":");
    if (key === spaceLabelKey) return;
    spaceLabelKey = key; spaceLabels = {};
    if (!sp.length) return;
    const byId = {}; sp.forEach(p => byId[p.id] = p);
    const vis = (id) => byId[id] && !SMALL_TYPES.includes(byId[id].type);
    const start = (sp.find(p => p.start) || sp[0]).id;
    let n = 1;
    const seen = new Set([start]), q = [start];
    spaceLabels[start] = "GO";
    while (q.length) {
      const cur = q.shift();
      for (const l of (byId[cur] ? byId[cur].links : [])) {
        if (!byId[l] || seen.has(l)) continue;
        seen.add(l);
        if (vis(l)) spaceLabels[l] = n++;
        q.push(l);
      }
    }
    sp.forEach(p => { if (!seen.has(p.id) && vis(p.id)) spaceLabels[p.id] = n++; });
  }

  function spaceLabel(id) {
    return spaceLabels[id] !== undefined ? spaceLabels[id] : id;
  }

  function updateMapViewBox() {
    const svg = $("boardSvg");
    const w = 1000 / mapCam.zoom, h = 640 / mapCam.zoom;
    const x = (1000 - w) / 2 - mapCam.panX;
    const y = (640 - h) / 2 - mapCam.panY;
    svg.setAttribute("viewBox", `${x.toFixed(1)} ${y.toFixed(1)} ${w.toFixed(1)} ${h.toFixed(1)}`);
  }

  function renderMap() {
    const svg = $("boardSvg");
    const s = state;
    if (!s || !s.connected || !(s.spaces || []).length) {
      svg.innerHTML = '<text x="500" y="320" fill="#cab0d6" text-anchor="middle" font-size="24" font-weight="800">Waiting for board map from Dolphin...</text>';
      return;
    }
    const sp = s.spaces;
    computeSpaceLabels(sp);
    const used = new Set([s.bowser.space, s.star_space, ...s.heroes.map(h => h.space)]);
    const shown = sp.filter(p => !p.dead || used.has(p.id));
    const isShown = new Set(shown.map(p => p.id));
    const xs = shown.map(p => p.x), zs = shown.map(p => p.z);
    const minX = Math.min(...xs), maxX = Math.max(...xs), minZ = Math.min(...zs), maxZ = Math.max(...zs);
    const scale = Math.min(890 / ((maxX - minX) || 1), 530 / ((maxZ - minZ) || 1));
    const P = (p) => [
      55 + (p.x - minX) * scale + (890 - (maxX - minX) * scale) / 2,
      55 + (p.z - minZ) * scale + (530 - (maxZ - minZ) * scale) / 2,
    ];
    const byId = {}; sp.forEach(p => byId[p.id] = p);
    const trapAt = {}; (s.traps || []).forEach(t => trapAt[t.space] = t);
    const reachSet = new Set((s.bowser && s.bowser.reachable) || []);
    const cands = s.star_cand || [];

    const canTarget = (p) =>
      (s.phase === "junction" && s.choices.includes(p.id)) ||
      (s.phase === "plan" && mode === "trap" && (p.type === 1 || p.type === 2) && !trapAt[p.id]) ||
      (s.phase === "plan" && mode === "thwomp" && p.id !== s.star_space && !SMALL_TYPES.includes(p.type)) ||
      (s.phase === "plan" && mode === "hop" && p.id !== s.star_space && p.id !== s.bowser.space && !SMALL_TYPES.includes(p.type) && !s.heroes.some(h => h.space === p.id)) ||
      (s.phase === "plan" && mode === "shuffle" && cands.includes(p.id) && p.id !== s.star_space);

    let out = "";
    // Draw directed paths with arrows
    const roads = shown.flatMap(p => p.links.filter(l => isShown.has(l)).map(l => {
      const [x1, y1] = P(p), [x2, y2] = P(byId[l]);
      return { x1, y1, x2, y2, len: Math.hypot(x2 - x1, y2 - y1) };
    }));
    const usual = roads.length ? roads.map(r => r.len).sort((a, b) => a - b)[roads.length >> 1] : 60;
    roads.forEach(r => {
      const jump = r.len > usual * 4;
      const mx = (r.x1 + r.x2) / 2, my = (r.y1 + r.y2) / 2;
      out += `<line x1="${r.x1.toFixed(1)}" y1="${r.y1.toFixed(1)}" x2="${r.x2.toFixed(1)}" y2="${r.y2.toFixed(1)}" stroke="var(--road)" stroke-width="${jump ? 2 : 5.5}" ${jump ? 'stroke-dasharray="3 7" ' : ''}stroke-linecap="round"/>`;
      if (!jump && r.len > 22) {
        out += `<line x1="${r.x1.toFixed(1)}" y1="${r.y1.toFixed(1)}" x2="${mx.toFixed(1)}" y2="${my.toFixed(1)}" stroke="transparent" stroke-width="4" marker-end="url(#arrowHead)"/>`;
      }
    });

    // Spaces + Reachable Highlight + Target Rings
    shown.forEach(p => {
      const [x, y] = P(p), hot = canTarget(p), reach = reachSet.has(p.id) && !mode;
      const r = SMALL_TYPES.includes(p.type) ? 8 : 15;
      if (reach) {
        out += `<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="${r + 5}" fill="none" stroke="#ff9a2e" stroke-width="2.5" opacity="0.55"/>`;
      }
      if (mode === "shuffle" && s.phase === "plan" && cands.includes(p.id)) {
        out += `<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="21" fill="none" stroke="#f7c948" stroke-width="3" stroke-dasharray="5 4"/>`;
      }
    const typeName = (t) => (+t === 15 && s.board_game === 11) ? "Unlucky" : (TYPE_NAMES[t] || "Path");
    const typeCol = (t) => (+t === 15 && s.board_game === 11) ? "#c026d3" : (TYPE_COLORS[t] || "#8d8396");
    out += `<circle data-id="${p.id}" cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="${hot ? 19 : r}" fill="${typeCol(p.type)}" stroke="${hot ? "#f7c948" : "#0b030c"}" stroke-width="${hot ? 4.5 : 2.2}" style="cursor:${hot ? "pointer" : "default"}"><title>${typeName(p.type)} #${spaceLabel(p.id)}</title></circle>`;
    });

    const putSym = (id, sym, size, dy = 0) => {
      const p = byId[id]; if (!p) return "";
      const [x, y] = P(p);
      return `<use href="#i-${sym}" x="${(x - size / 2).toFixed(1)}" y="${(y - size / 2 + dy).toFixed(1)}" width="${size}" height="${size}" pointer-events="none"/>`;
    };
    out += putSym(s.star_space, "star", 34, -20);
    if (s.block_space) out += putSym(s.block_space, "eye", 24, 18);
    if (s.thwomp_space) out += putSym(s.thwomp_space, "block", 30, -18);
    (s.traps || []).forEach(t => out += putSym(t.space, t.type ? "bag" : "trap", 24, 0));

    // Hero badges
    (s.heroes || []).forEach((h, i) => {
      const p = byId[h.space]; if (!p) return;
      const [x, y] = P(p);
      const dx = (i % 2 ? 1 : -1) * 18, dy = (i < 2 ? -1 : 1) * 18;
      out += `<g pointer-events="none"><circle cx="${(x + dx).toFixed(1)}" cy="${(y + dy).toFixed(1)}" r="12" fill="${HERO_COLORS[i]}" stroke="#0b030c" stroke-width="2.2"/>` +
        `<text x="${(x + dx).toFixed(1)}" y="${(y + dy + 4).toFixed(1)}" text-anchor="middle" font-size="10" font-weight="900" fill="#0b030c">P${i + 1}</text></g>`;
    });
    out += putSym(s.bowser.space, "crest", 40, -4);

    // Controller map focus reticle
    mapTargetIds = sp.filter(canTarget).map(p => p.id);
    if (!mapTargetIds.includes(padMapId)) padMapId = mapTargetIds[0] || 0;
    if (padActive && mapTargetIds.length && byId[padMapId] && isMapTargeting()) {
      const [x, y] = P(byId[padMapId]);
      out += `<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="26" fill="none" stroke="var(--focus)" stroke-width="5" pointer-events="none"/>`;
    }

    // Space numbers
    shown.forEach(p => {
      if (spaceLabels[p.id] === undefined) return;
      const [x, y] = P(p), small = SMALL_TYPES.includes(p.type);
      out += `<text x="${x.toFixed(1)}" y="${(y + (small ? 3.5 : 4.5)).toFixed(1)}" text-anchor="middle" font-size="${small ? 9 : 12}" font-weight="900" fill="#fff" stroke="#0b030c" stroke-width="2.8" paint-order="stroke" pointer-events="none">${spaceLabels[p.id]}</text>`;
    });

    svg.innerHTML = out;
    updateMapViewBox();

    mapPickFn = (id) => {
      const p = byId[id];
      if (!p || !canTarget(p)) return;
      if (s.phase === "junction") sendCommand("choose", s.choices.indexOf(id));
      else if (mode === "trap") { mode = null; sendCommand("place_trap", trapType, id); }
      else if (mode === "thwomp") { mode = null; sendCommand("thwomp", 0, id); }
      else if (mode === "hop") { mode = null; sendCommand("hop", 0, id); }
      else if (mode === "shuffle") { mode = null; sendCommand("star_shuffle", cands.indexOf(id)); }
      render();
    };
    svg.querySelectorAll("circle[data-id]").forEach(c => c.onclick = () => mapPickFn(+c.dataset.id));

    // Legend & Inferno status
    const haveTypes = Object.keys(TYPE_NAMES).filter(t => sp.some(p => p.type === +t));
    $("legendSpaces").innerHTML = haveTypes.map(t => {
      const nm = (+t === 15 && s.board_game === 11) ? "Unlucky" : TYPE_NAMES[t];
      const cl = (+t === 15 && s.board_game === 11) ? "#c026d3" : TYPE_COLORS[t];
      return `<span><i style="background:${cl}"></i>${nm}</span>`;
    }).join("");
    $("mapTitle").textContent = s.board ? `${s.board} (${gameTag(s.board_game)})` : "LIVE 3D BOARD";
    const inf = $("infernoBanner");
    if (s.board_custom === 2) {
      inf.style.display = "";
      inf.textContent = s.sink_pending >= 0 ? `Sinking next: ${s.islands[s.sink_pending]}` : s.sunk_island >= 0 ? `Sunk: ${s.islands[s.sunk_island]}` : "All islands up";
    } else {
      inf.style.display = "none";
    }

    // Sync Live 3D Board Engine + Practice Mode 46-board selector
    if (window.BowserLive3D) {
      window.BowserLive3D.setState(s);
      window.BowserLive3D.setTargeting(mapTargetIds, padMapId, mapPickFn, spaceLabels);
    }
    const sel = $("practiceBoardSel");
    if (sel) {
      sel.style.display = s.mock ? "" : "none";
      if (s.mock && !boardManifestLoaded) loadBoardManifestForPractice();
      if (s.mock && s.board_asset_id && sel.value !== s.board_asset_id && sel.options.length > 0) {
        sel.value = s.board_asset_id;
      }
    }
  }

  function applyViewMode(m) {
    viewMode = m === "2d" ? "2d" : "3d";
    localStorage.setItem("bowserViewMode", viewMode);
    const is3d = viewMode === "3d";
    const m3d = $("board3dMount"), svg = $("boardSvg"), camBar = $("camToolbar");
    if (m3d) m3d.style.display = is3d ? "block" : "none";
    if (svg) svg.style.display = is3d ? "none" : "block";
    if (camBar) camBar.style.display = is3d ? "flex" : "none";
    $("btnView3D").classList.toggle("primary", is3d);
    $("btnView3D").classList.toggle("on", is3d);
    $("btnView2D").classList.toggle("primary", !is3d);
    $("btnView2D").classList.toggle("on", !is3d);
    if (window.BowserLive3D) window.BowserLive3D.setVisible(is3d);
  }

  function updateCamButtons(activeCam) {
    document.querySelectorAll(".cam-btn").forEach(b => {
      const on = b.dataset.cam === activeCam;
      b.classList.toggle("primary", on);
      b.classList.toggle("on", on);
    });
  }

  async function loadBoardManifestForPractice() {
    boardManifestLoaded = true;
    try {
      const r = await fetch("/api/boards", { headers: apiHeaders() });
      if (!r.ok) return;
      const m = await r.json();
      const sel = $("practiceBoardSel");
      if (!sel || !(m.boards || []).length) return;
      const byGame = {};
      m.boards.forEach(b => { (byGame[b.game] = byGame[b.game] || []).push(b); });
      sel.innerHTML = Object.keys(byGame).sort((a, b) => +a - +b).map(g =>
        `<optgroup label="Mario Party ${g}">` +
        byGame[g].map(b => `<option value="${b.id}">${escapeHtml(b.name)} (${b.mode === "hsf3d" ? "3D" : "HD"})</option>`).join("") +
        `</optgroup>`
      ).join("");
      if (state && state.board_asset_id) sel.value = state.board_asset_id;
    } catch (e) {}
  }

  // -------------------------------------------------------------------------
  // Main Render (Vitals, Actions, Abilities, Minigame Pick, Heroes, Live Deck)
  // -------------------------------------------------------------------------
  function icon(id, cls = "icon") { return `<svg class="${cls}"><use href="#i-${id}"/></svg>`; }

  function mkBtn(html, onClick, cls = "", disabled = false) {
    const b = document.createElement("button");
    b.innerHTML = html; b.className = "act-btn " + cls; b.disabled = disabled;
    b.onclick = onClick;
    return b;
  }

  function abilityCard(ic, name, cost, why, onClick, active = false) {
    const bp = state.bowser.bp;
    const reason = why || (bp < cost ? `Need ${cost - bp} more BP` : "");
    return mkBtn(
      `<span class="top">${icon(ic, "icon sm")}<span class="name">${name}</span><span class="cost">${cost}</span></span>` +
      `<span class="why">${reason || "Ready"}</span>`,
      onClick,
      "ability-card" + (active ? " primary on" : ""),
      !!reason && !active
    );
  }

  function renderPlanAbilities(a) {
    const s = state, bw = s.bowser, c = s.costs, cd = s.cooldowns;
    if (mode === "mg") { renderMgPicker(a); return; }
    const grid = document.createElement("div"); grid.className = "abilities-grid";
    grid.append(
      abilityCard("trap", "Hide Trap", c.trap, bw.trap_charges <= 0 ? "No charges" : s.traps.length >= 3 ? "3 traps active" : "",
        () => { mode = mode === "trap" ? null : "trap"; render(); }, mode === "trap"),
      abilityCard("block", "Toll Kid", c.thwomp, s.thwomp_space ? "Placed this round" : "",
        () => { mode = mode === "thwomp" ? null : "thwomp"; render(); }, mode === "thwomp"),
      abilityCard("tax", "Star Tax", c.star_tax, (s.star_rules && s.star_rules.tax) || (s.star_price > 20 ? `Already ${s.star_price}c` : ""),
        () => sendCommand("star_tax")),
      abilityCard("shuffle", "Star Shuffle", c.star_shuffle, (s.star_rules && s.star_rules.shuffle) || (cd.star_shuffle ? `${cd.star_shuffle}r cooldown` : ""),
        () => { mode = mode === "shuffle" ? null : "shuffle"; render(); }, mode === "shuffle"),
      abilityCard("die", "Extra Die", c.dice_plus, bw.dice_count >= (bw.dice_max || 3) ? `Max (${bw.dice_count} dice)` : "",
        () => sendCommand("dice_plus")),
      abilityCard("eye", "Peek Items", c.peek, s.peek.items ? "Items revealed" : "", () => sendCommand("peek", 0)),
      abilityCard("eye", "Peek Block", c.peek, s.peek.block ? "Marked on map" : "", () => sendCommand("peek", 1)),
      abilityCard("bomb", "Minigame Pick", c.mg_pick, cd.mg_pick ? `${cd.mg_pick}r cooldown` : s.mg_next_id ? `Next: ${s.mg_next}` : "",
        () => { mode = "mg"; padIdx = 0; render(); }, mode === "mg"),
      abilityCard("bag", "Loser's Penalty", c.penalty || 10, s.penalty ? `On: ${s.penalty}` : "",
        () => { mode = mode === "penalty" ? null : "penalty"; render(); }, mode === "penalty")
    );
    if (s.hop && s.hop.on) {
      grid.append(abilityCard("crest", s.hop.name || "Goomba Hop", c.hop || 12, "", () => { mode = mode === "hop" ? null : "hop"; render(); }, mode === "hop"));
    }
    if (s.board_custom === 2) {
      grid.append(abilityCard("bomb", "Sink Island", c.sink || 50, s.sink_pending >= 0 ? `Marked: ${s.islands[s.sink_pending]}` : "",
        () => { mode = mode === "sink" ? null : "sink"; render(); }, mode === "sink"));
    }
    a.append(grid);

    if (mode === "trap") {
      const sub = document.createElement("div"); sub.className = "sub-row";
      (s.trap_types || []).forEach((n, i) => sub.append(mkBtn(`${icon(i ? "bag" : "coin", "icon sm")} ${n}`, () => { trapType = i; render(); }, trapType === i ? "primary on" : "")));
      a.append(sub);
    }
    if (mode === "penalty") {
      const sub = document.createElement("div"); sub.className = "sub-row";
      (s.penalty_names || []).forEach((n, i) => sub.append(mkBtn(n, () => { mode = null; sendCommand("penalty", i); }, "primary")));
      sub.append(mkBtn("Cancel", () => { mode = null; render(); }));
      a.append(sub);
    }
    if (mode === "sink") {
      const sub = document.createElement("div"); sub.className = "sub-row";
      (s.islands || []).forEach((n, i) => sub.append(mkBtn(n, () => { mode = null; sendCommand("sink", i); }, i === s.sunk_island ? "" : "primary", i === s.sunk_island)));
      sub.append(mkBtn("Cancel", () => { mode = null; render(); }));
      a.append(sub);
    }
    a.append(mkBtn(`${icon("flag", "icon sm")} DONE PLANNING &rarr; ROLL DICE`, () => { mode = null; sendCommand("end_plan"); }, "green big"));
  }

  function mgPagesAvailable() {
    const p = (state && state.mg_pages) || 1, out = [];
    if (p & 1) out.push(4);
    if (p & 4) out.push(5);
    if (p & 8) out.push(6);
    if (p & 2) out.push(7);
    return out.length ? out : [4];
  }

  function renderMgPicker(a) {
    const pages = mgPagesAvailable();
    if (!pages.includes(mgPage)) mgPage = pages[0];
    if (pages.length > 1) {
      const tabs = document.createElement("div"); tabs.className = "mg-tabs";
      pages.forEach(pg => tabs.append(mkBtn(gameTag(pg), () => { mgPage = pg; padIdx = 0; render(); }, pg === mgPage ? "primary on" : "")));
      a.append(tabs);
    }
    const list = (state.mg_pick_list || []).filter(m => (m.game || 4) === mgPage).sort((x, y) => x.name.localeCompare(y.name));
    const g = document.createElement("div"); g.className = "mg-grid";
    list.forEach(m => g.append(mkBtn(`${m.name}<small>${m.style}</small>`, () => { mode = null; sendCommand("mg_pick", m.id); render(); }, "primary")));
    a.append(g, mkBtn("Cancel (B)", () => { mode = null; render(); }, "big"));
  }

  let lastLiveSig = "";
  function render() {
    const s = state;
    if (!s) return;

    // Header connection status
    const lnk = s.link || {};
    $("wsJewel").className = "jewel " + (s.connected ? "on" : wsConnected ? "wait" : "bad");
    $("wsStatusText").textContent = s.connected ? (s.mock ? "Practice" : "Dolphin 60Hz") : (s.reason ? "Searching" : "Waiting");
    $("padJewel").className = "jewel " + (lnk.pad === "synced" || lnk.pad === "port" ? "on" : lnk.pad === "lost" ? "wait" : "off");
    $("padStatusText").textContent = lnk.pad === "synced" ? (lnk.pad_name || "Synced").slice(0, 16) : lnk.pad === "port" ? `Port ${s.bowser_pad.port}` : "Unclaimed";
    $("comBadge").classList.toggle("on", !!lnk.com);

    if (!s.connected) {
      $("boardSubtitle").textContent = s.reason || "Waiting for Dolphin...";
      $("phaseTitle").textContent = "Waiting for Game...";
      $("phaseHint").textContent = s.reason || "Launch Ultimate Mario Party 4 in Dolphin or enable Practice Mode.";
      $("actionsContainer").innerHTML = "";
      $("liveDeckOverlay").classList.remove("open");
      renderMap();
      return;
    }

    const bw = s.bowser;
    $("boardSubtitle").textContent = `${s.board || "Menu"} · ${gameTag(s.board_game)} · ${s.mock ? "Practice Mode" : s.active ? "Bowser Mode Active" : "Waiting for Board"}`;
    $("bp").textContent = bw.bp;
    $("bpBar").style.width = `${Math.min(100, (100 * bw.bp) / (bw.bp_max || 50))}%`;
    $("team").textContent = `${s.team_stars}/${s.star_goal}`;
    $("teamLabel").textContent = s.star_hold ? "hold" : "goal";
    $("vault").textContent = bw.vault_stars;
    $("turn").textContent = `${s.turn}/${s.max_turn}`;
    $("charges").textContent = bw.trap_charges;
    $("dice").textContent = bw.dice_count;
    $("finalPushBadge").style.display = s.final_push && s.phase !== "game_over" ? "" : "none";
    $("mgNextBadge").textContent = `Next: ${s.mg_next || "Random"}`;

    const rb = $("boardRulesBar");
    if (s.board_rules && s.board_rules.length && !MG_PHASES.includes(s.phase)) {
      rb.style.display = "";
      rb.innerHTML = s.board_rules.map(escapeHtml).join("<br>");
    } else {
      rb.style.display = "none";
    }

    // Phase headline & actions
    const PHASE_COPY = {
      idle: ["crest", "Heroes' Turn", "Watch the board and plan your next ambush."],
      plan: ["crest", "Bowser's Turn — Scheme!", mode ? `Select target on the board map (${mode}) or press B to cancel.` : "Spend Bowser Points on traps, taxes, or minigame picks, then roll!"],
      roll: ["die", "Roll the Dice!", `Rolling ${bw.dice_count} dice (1-10 each). Press A!`],
      reroll: ["reroll", "Keep or Reroll?", `Rolled ${bw.dice.join(" + ")} = ${bw.dice.reduce((a, b) => a + b, 0)}.`],
      junction: ["flag", "Choose Your Path!", "Pick a glowing path on the map or choose below."],
      moving: ["crest", "Bowser on the Move!", `${bw.roll_left} steps remaining.`],
      pick_hero: ["crest", "Choose Ambush Target!", "Multiple heroes caught on your space!"],
      gift: ["gift", "Bowser's Gift!", `${s.gift_hero} landed on a Bowser Space!`],
      doom_pick: ["gift", "Bowser Space Present!", `${s.gift_hero} landed on a Bowser Space — pick their fate!`],
      mg_plan: ["bomb", "Minigame Setup", (s.mg && s.mg.plan_title) || "Set your secret twist!"],
      mg_cannon: ["bomb", "Hide and Go BOOM!", "Pick a cannon (B, A, Y, X)!"],
      mg_bomb: ["bomb", "Bowser's Bigger Blast!", "Hide the bomb under one plunger!"],
      mg_live: ["bomb", (s.mg && s.mg.name) || "Minigame Live!", (s.mg && s.mg.how) || "Your controller is LIVE!"],
      mg_wait: ["bomb", (s.mg && s.mg.name) || "Minigame in Progress", (s.mg && s.mg.how) || "Get ready!"],
      game_over: ["star", "Game Over!", ""],
    };
    const [ic, title, hint] = PHASE_COPY[s.phase] || PHASE_COPY.idle;
    $("phaseIcon").innerHTML = `<use href="#i-${ic}"/>`;
    $("phaseTitle").textContent = title;
    $("phaseHint").textContent = hint;

    const a = $("actionsContainer");
    a.innerHTML = "";
    if (s.phase === "plan") {
      renderPlanAbilities(a);
    } else if (s.phase === "roll") {
      a.append(mkBtn(`${icon("die", "icon sm")} ROLL DICE (A)`, () => sendCommand("roll"), "primary big"));
    } else if (s.phase === "reroll") {
      a.append(
        mkBtn(`${icon("reroll", "icon sm")} Reroll (${s.costs.reroll} BP)`, () => sendCommand("reroll"), "primary big", bw.bp < s.costs.reroll || bw.rerolled),
        mkBtn("Keep Roll", () => sendCommand("keep"), "green big")
      );
    } else if (s.phase === "junction") {
      s.choices.forEach((sp, i) => a.append(mkBtn(`Path ${i + 1} (Space ${spaceLabel(sp)})`, () => sendCommand("choose", i), "primary")));
    } else if (s.phase === "pick_hero") {
      s.choices.forEach((hIdx, i) => {
        const h = s.heroes[hIdx] || {};
        a.append(mkBtn(`${h.name || "Hero"} (${h.stars || 0}★ / ${h.coins || 0}c)`, () => sendCommand("choose", i), "primary"));
      });
    } else if (s.phase === "gift") {
      (s.gifts || []).forEach((g, i) => a.append(mkBtn(g, () => sendCommand("choose", i), "primary")));
    } else if (s.phase === "doom_pick") {
      (s.doom_picks || []).slice(0, s.choice_count || 6).forEach((g, i) => a.append(mkBtn(g, () => sendCommand("choose", i), "primary")));
    } else if (s.phase === "game_over") {
      const won = s.winner === "bowser";
      const d = document.createElement("div"); d.className = "banner " + (won ? "win" : "lose");
      d.innerHTML = won
        ? `<h3>BOWSER WINS!</h3><p>${bw.vault_stars} Vault Stars · Heroes ended with ${s.team_stars}/${s.star_goal}</p>`
        : `<h3>HEROES WIN!</h3><p>They reached ${s.team_stars}/${s.star_goal} Stars · You stole ${bw.vault_stars}</p>`;
      a.append(d);
    } else if (s.phase === "idle") {
      a.append(mkBtn(`${icon("crest", "icon sm")} Bowser Taunt / Laugh (X)`, () => sendCommand("taunt"), "primary big"));
    }

    // Heroes & Intel pane
    $("peekStatus").textContent = s.peek.items ? "Items Revealed" : "Use Peek (2 BP) to reveal items";
    $("heroesGrid").innerHTML = (s.heroes || []).map((h, i) => `
      <div class="hero-card" style="border-left-color:${HERO_COLORS[i]}">
        <div class="h-top"><span>P${i + 1} ${escapeHtml(h.name)}</span><span>★ ${h.stars}</span></div>
        <div class="h-stats"><span>Coins: <b>${h.coins}</b></span><span>Space: <b>#${spaceLabel(h.space)}</b></span></div>
        <div class="h-items">${h.items === null ? "Items: (hidden)" : h.items.length ? "Items: " + h.items.map(escapeHtml).join(", ") : "Items: none"}</div>
      </div>`).join("");

    // Active status tags
    const tags = [];
    if (s.star_price > 20) tags.push(`<span class="tag-pill hot">Star Tax: ${s.star_price}c</span>`);
    if (s.penalty) tags.push(`<span class="tag-pill hot">Penalty: ${escapeHtml(s.penalty)}</span>`);
    if (s.mg_next_id) tags.push(`<span class="tag-pill hot">Next MG: ${escapeHtml(s.mg_next)}</span>`);
    if (s.thwomp_space) tags.push(`<span class="tag-pill">Toll Kid: #${spaceLabel(s.thwomp_space)}</span>`);
    (s.traps || []).forEach(t => tags.push(`<span class="tag-pill">${escapeHtml(t.name)} @ #${spaceLabel(t.space)}</span>`));
    $("activeTags").innerHTML = tags.join("");

    // Minigame Deck tab body
    const mgBody = $("mgDeckBody");
    if (s.mg && s.mg.no) {
      window.BowserMinigames.renderLiveMinigame(mgBody, s);
    } else {
      mgBody.innerHTML = `<p class="muted-note">No minigame running right now. Next round pick: <b>${escapeHtml(s.mg_next || "Random")}</b>.</p>` +
        `<p class="muted-note">When a minigame starts, this deck automatically opens full-screen and streams 100% raw controller input at 60Hz.</p>`;
    }

    // Automatic Full-Screen Live Minigame Control Deck (including Bowser Ambush 1v1 duels!)
    const liveOverlay = $("liveDeckOverlay");
    const wasLiveOpen = liveOverlay.classList.contains("open");
    const lentPort = !!(s.bowser_pad && s.bowser_pad.lent_port);
    const isLiveDeck = !!(
      s.pad_live ||
      lentPort ||
      ["mg_live", "mg_cannon", "mg_bomb", "mg_plan"].includes(s.phase) ||
      (s.phase === "mg_wait" && s.mg && s.mg.no)
    );
    liveOverlay.classList.toggle("open", isLiveDeck);
    if (isLiveDeck) {
      if (!wasLiveOpen) {
        mode = null;
        padIdx = 0;
        lastLiveSig = "";
      }
      $("liveMgName").textContent = (s.mg && s.mg.name) || title;
      $("liveMgLine").textContent = (s.mg && s.mg.how) || (lentPort ? "Bowser Ambush Duel — Your controller is LIVE!" : hint);
      $("liveComBadge").style.display = lnk.com ? "" : "none";
      $("livePadBadge").textContent = lentPort
        ? "BOWSER DUEL LIVE · 60Hz PAD"
        : s.pad_live
        ? "RAW PAD PASS-THROUGH 60Hz"
        : "LIVE MINIGAME CONTROLS";
      const liveSig = JSON.stringify([s.phase, s.pad_live, lentPort, s.mg, s.choices, (s.heroes || []).map(h => h.name)]);
      if (liveSig !== lastLiveSig) {
        lastLiveSig = liveSig;
        window.BowserMinigames.renderLiveMinigame($("liveDeckBody"), s);
      }
    } else if (wasLiveOpen) {
      lastLiveSig = "";
      padIdx = 0;
    }

    // Dolphin Port Settings
    renderPortSettings();
    renderMap();
    padApplyFocus();
  }
  window.BowserRender = render;

  function renderPortSettings() {
    if (!state) return;
    const bp = state.bowser_pad || { port: 0, inject: true };
    const humans = state.human_ports || [];
    const curMode = !bp.port ? "virtual" : bp.inject ? "fixed" : "dolphin";
    const row = $("portModeRow");
    row.innerHTML = "";
    [["virtual", "Virtual 5th Pad (Best)"], ["fixed", "Fixed Port Inject"], ["dolphin", "Dolphin Port"]].forEach(([m, label]) => {
      const b = mkBtn(label, () => {
        const port = m === "virtual" ? 0 : (bp.port || 4);
        const inject = m !== "dolphin";
        fetch("/api/padport", { method: "POST", headers: apiHeaders(), body: JSON.stringify({ port, inject }) });
      }, curMode === m ? "primary on sm" : "sm");
      row.append(b);
    });
    const prow = $("portSelectRow");
    prow.innerHTML = "";
    if (curMode !== "virtual") {
      [1, 2, 3, 4].forEach(p => {
        const hum = humans.includes(p);
        prow.append(mkBtn(`Port ${p}${hum ? " (Hero)" : ""}`, () => {
          fetch("/api/padport", { method: "POST", headers: apiHeaders(), body: JSON.stringify({ port: p, inject: curMode === "fixed" }) });
        }, bp.port === p ? "primary on sm" : "sm", hum));
      });
    }
  }

  async function refreshDevices() {
    try {
      const r = await fetch("/api/devices", { headers: apiHeaders(), cache: "no-store" });
      if (!r.ok) return;
      const j = await r.json();
      const box = $("padDevicesList");
      const devs = j.devices || [];
      if (!devs.length) {
        const bpads = navigator.getGamepads ? [...navigator.getGamepads()].filter(Boolean) : [];
        if (bpads.length) {
          box.innerHTML = bpads.map(g => `
            <div class="pad-dev-row ${g.id === padChoice ? "claimed" : ""}">
              <span><b>${escapeHtml(g.id.slice(0, 42))}</b> (Browser Gamepad)</span>
              <button class="sgi-btn sm ${g.id === padChoice ? "primary" : ""}" data-bpad="${escapeHtml(g.id)}">${g.id === padChoice ? "Claimed" : "Claim"}</button>
            </div>`).join("");
          box.querySelectorAll("button[data-bpad]").forEach(btn => {
            btn.onclick = () => { padChoice = btn.dataset.bpad; localStorage.setItem("bowserPadChoice", padChoice); syncDirectHint(true); refreshDevices(); };
          });
        } else {
          box.innerHTML = '<div class="muted-note">No controllers detected yet. Connect USB/Bluetooth and press any button.</div>';
        }
        return;
      }
      box.innerHTML = devs.map(d => `
        <div class="pad-dev-row ${d.claimed ? "claimed" : ""}">
          <span><b>${escapeHtml(d.name)}</b> <small>[${d.backend} · ${d.preset}]</small></span>
          <span>
            <button class="sgi-btn xs ${d.claimed ? "primary" : ""}" data-claim="${escapeHtml(d.id)}">${d.claimed ? "BOWSER" : "Claim"}</button>
          </span>
        </div>`).join("");
      box.querySelectorAll("button[data-claim]").forEach(btn => {
        btn.onclick = async () => {
          await fetch("/api/claim", { method: "POST", headers: apiHeaders(), body: JSON.stringify({ dev_id: btn.dataset.claim }) });
          refreshDevices();
        };
      });
    } catch (e) {}
  }

  function syncDirectHint(claim = false) {
    const seen = document.visibilityState === "visible" && document.hasFocus();
    const payload = {
      type: "direct", page: PAGE_ID, choice: "auto", hint: padChoice,
      swap_xy: padSwapXY, hold: false, seen, claim,
    };
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify(payload));
    }
  }

  // -------------------------------------------------------------------------
  // 100% Controller Navigation + 60Hz Binary WebSocket Pad Streaming
  // -------------------------------------------------------------------------
  function isLiveOverlayOpen() {
    const el = $("liveDeckOverlay");
    return !!(el && el.classList.contains("open"));
  }

  function isMapTargeting() {
    if (isLiveOverlayOpen()) return false;
    return !!(state && mapTargetIds.length && (
      state.phase === "junction" ||
      (state.phase === "plan" && ["trap", "thwomp", "shuffle", "hop"].includes(mode))
    ));
  }

  function isLivePassthrough() {
    if (!state || !state.connected) return false;
    const lent = !!(state.bowser_pad && state.bowser_pad.lent_port);
    if (state.pad_live || lent) return true;
    return ["roll", "mg_wait"].includes(state.phase);
  }

  function isLivePadStreaming() {
    if (!state || !state.connected) return false;
    const lent = !!(state.bowser_pad && state.bowser_pad.lent_port);
    return !!(state.pad_live || lent || ["roll", "mg_cannon", "mg_wait", "mg_live"].includes(state.phase));
  }

  function focusableButtons() {
    const root = isLiveOverlayOpen()
      ? $("liveDeckOverlay")
      : document.querySelector(".tab-pane.active");
    if (!root) return [];
    return [...root.querySelectorAll("button")].filter(b => b.offsetParent !== null && !b.disabled);
  }

  function padApplyFocus() {
    document.querySelectorAll(".padfocus").forEach(el => el.classList.remove("padfocus"));
    if (!padActive || isLivePassthrough() || isMapTargeting()) return;
    const bs = focusableButtons();
    if (!bs.length) return;
    if (padIdx >= bs.length) padIdx = 0;
    bs[padIdx].classList.add("padfocus");
    bs[padIdx].scrollIntoView({ block: "nearest" });
  }

  function nearestInDir(rects, from, dir) {
    const ctr = (r) => [r.left + r.width / 2, r.top + r.height / 2];
    const [fx, fy] = ctr(from);
    let best = -1, bestCost = Infinity;
    rects.forEach((r, i) => {
      const [x, y] = ctr(r), dx = x - fx, dy = y - fy;
      const main = dir === "left" ? -dx : dir === "right" ? dx : dir === "up" ? -dy : dy;
      const side = (dir === "left" || dir === "right") ? Math.abs(dy) : Math.abs(dx);
      if (main <= 4) return;
      const cost = main + side * 2.4;
      if (cost < bestCost) { bestCost = cost; best = i; }
    });
    return best;
  }

  function padMove(dir) {
    if (isLivePassthrough()) return;
    playSound("cursor");
    if (isMapTargeting()) {
      if (viewMode === "3d" && window.BowserLive3D) {
        padMapId = window.BowserLive3D.moveTargetInDir(dir);
        window.BowserLive3D.setTargeting(mapTargetIds, padMapId, mapPickFn, spaceLabels);
        return;
      }
      const circles = [...document.querySelectorAll("#boardSvg circle[data-id]")].filter(c => mapTargetIds.includes(+c.dataset.id));
      const cur = circles.find(c => +c.dataset.id === padMapId) || circles[0];
      if (!cur) return;
      const k = nearestInDir(circles.map(c => c.getBoundingClientRect()), cur.getBoundingClientRect(), dir);
      if (k >= 0) { padMapId = +circles[k].dataset.id; renderMap(); }
      return;
    }
    const bs = focusableButtons();
    if (!bs.length) return;
    if (padIdx >= bs.length) padIdx = 0;
    const k = nearestInDir(bs.map(b => b.getBoundingClientRect()), bs[padIdx].getBoundingClientRect(), dir);
    if (k >= 0) padIdx = k;
    padApplyFocus();
  }

  function handleLiveOverlayButtonPress(btnIdx) {
    // Strictly isolated to #liveDeckOverlay — NEVER touches tabs, map, or board controls behind it!
    if (state && state.phase === "mg_cannon") {
      // Direct GameCube cannon shortcuts: B=0, A=1, Y=2, X=3
      const cannonMap = { [PAD.B]: 0, [PAD.A]: 1, [PAD.Y]: 2, [PAD.X]: 3 };
      if (btnIdx in cannonMap) {
        sendCommand("pick_cannon", cannonMap[btnIdx], 0);
        return;
      }
    }
    if (btnIdx === PAD.A) {
      const bs = focusableButtons();
      if (bs[padIdx]) bs[padIdx].click();
    }
  }

  function handleBoardButtonPress(btnIdx) {
    if (isLiveOverlayOpen()) {
      handleLiveOverlayButtonPress(btnIdx);
      return;
    }
    if (btnIdx === PAD.START) {
      const paused = !!(state && state.debug && state.debug.pause);
      sendCommand(paused ? "unpause" : "pause");
      return;
    }
    if (btnIdx === PAD.X) {
      sendCommand("taunt");
      return;
    }
    if (btnIdx === PAD.Y && viewMode === "3d" && window.BowserLive3D) {
      window.BowserLive3D.cycleCameraMode(1);
      playSound("cursor");
      toast(`Camera: ${window.BowserLive3D.camMode.toUpperCase()}`, 1400);
      return;
    }
    if (btnIdx === PAD.L || btnIdx === PAD.LT) {
      if (mode === "mg") {
        const pages = mgPagesAvailable();
        mgPage = pages[(pages.indexOf(mgPage) - 1 + pages.length) % pages.length];
        padIdx = 0; render();
      } else {
        stepTab(-1);
      }
      return;
    }
    if (btnIdx === PAD.R || btnIdx === PAD.RT) {
      if (mode === "mg") {
        const pages = mgPagesAvailable();
        mgPage = pages[(pages.indexOf(mgPage) + 1) % pages.length];
        padIdx = 0; render();
      } else {
        stepTab(1);
      }
      return;
    }
    if (btnIdx === PAD.A) {
      if (isMapTargeting()) {
        mapPickFn(padMapId);
      } else {
        const bs = focusableButtons();
        if (bs[padIdx]) bs[padIdx].click();
      }
      return;
    }
    if (btnIdx === PAD.B) {
      playSound("cancel");
      if (mode) { mode = null; render(); }
      else if (activeTab !== "abilities") setTab("abilities");
    }
  }

  function updatePadTesterUI(g, btnMask, lt, rt) {
    if (activeTab !== "settings") return;
    const drawStick = (id, ax, ay) => {
      const x = (ax || 0) * 42, y = (ay || 0) * 42;
      $(id).innerHTML = `<circle r="45" fill="#110719" stroke="#5a2a4d" stroke-width="2"/><path d="M-45 0H45M0-45V45" stroke="#5a2a4d"/>` +
        `<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="7" fill="${Math.hypot(ax, ay) > 0.15 ? "#49d472" : "#cab0d6"}"/>`;
    };
    drawStick("testStickL", g.axes[0] || 0, g.axes[1] || 0);
    drawStick("testStickR", g.axes[2] || 0, g.axes[3] || 0);
    $("testTrigL").style.width = `${Math.round(lt / 2.55)}%`;
    $("testTrigR").style.width = `${Math.round(rt / 2.55)}%`;
    const labels = [[GC.a, "A"], [GC.b, "B"], [GC.x, "X"], [GC.y, "Y"], [GC.l, "L"], [GC.r, "R"], [GC.z, "Z"], [GC.start, "ST"]];
    $("testBtns").innerHTML = labels.map(([bit, n]) => `<span class="${btnMask & bit ? "on" : ""}">${n}</span>`).join("");
  }

  function gamepadLoop() {
    const now = performance.now();
    const pads = navigator.getGamepads ? [...navigator.getGamepads()].filter(Boolean) : [];
    let g = pads.find(p => p.id === padChoice) || null;
    // Auto-claim any browser gamepad on first button press or stick movement so pad_synced=1 before Ambush duels!
    if (!g && pads.length) {
      for (const cand of pads) {
        const anyBtn = cand.buttons && cand.buttons.some(b => b && b.pressed);
        const anyAxis = cand.axes && cand.axes.some(a => Math.abs(a || 0) > 0.35);
        if (anyBtn || anyAxis) {
          padChoice = cand.id;
          localStorage.setItem("bowserPadChoice", padChoice);
          syncDirectHint(true);
          toast(`Claimed controller: ${cand.id.slice(0, 32)}`);
          g = cand;
          break;
        }
      }
      if (!g) g = pads[0];
    }

    if (g) {
      padActive = true;
      const down = (i) => !!(g.buttons[i] && (g.buttons[i].pressed || ((i === PAD.LT || i === PAD.RT) && g.buttons[i].value > 0.5)));
      const live = isLivePassthrough();
      const streamPad = isLivePadStreaming();
      const overlayOpen = isLiveOverlayOpen();
      const board = !live && !overlayOpen && state && !MG_PHASES.includes(state.phase);
      const mapGC = [
        [0, GC.a], [1, GC.b], [2, padSwapXY ? GC.y : GC.x], [3, padSwapXY ? GC.x : GC.y],
        [4, GC.l], [5, streamPad ? GC.r : GC.z], [6, GC.l], [7, GC.r],
        [9, GC.start], [12, GC.up], [13, GC.down], [14, GC.left], [15, GC.right],
      ];
      let rawMask = 0;
      for (const [i, bit] of mapGC) if (down(i)) rawMask |= bit;
      let jsMask = 0;
      [0, 1, 2, 3, 4, 5, 8, 9].forEach((bi, idx) => { if (down(bi)) jsMask |= (1 << idx); });
      const lt = Math.round(255 * ((g.buttons[6] && g.buttons[6].value) || (down(4) && streamPad ? 1 : 0)));
      const rt = Math.round(255 * ((g.buttons[7] && g.buttons[7].value) || (down(5) && streamPad ? 1 : 0)));
      updatePadTesterUI(g, rawMask, lt, rt);

      // Right Stick orbits 3D camera (in 3D mode) or pans 2D SVG map (in 2D mode)
      if (board) {
        const rx = g.axes[2] || 0, ry = g.axes[3] || 0;
        if (Math.abs(rx) > 0.2 || Math.abs(ry) > 0.2) {
          if (viewMode === "3d" && window.BowserLive3D) {
            window.BowserLive3D.orbitBy(-rx * 0.035, ry * 0.025);
          } else {
            mapCam.panX = Math.max(-450, Math.min(450, mapCam.panX - rx * 8));
            mapCam.panY = Math.max(-300, Math.min(300, mapCam.panY - ry * 8));
            updateMapViewBox();
          }
        }
      }

      // 60Hz Binary WebSocket Pad Streaming (streams raw GC input + jsMask during ALL live minigames!)
      const directPath = state && state.bowser_pad && state.bowser_pad.direct && state.bowser_pad.direct.path;
      if (!directPath) {
        const stick = (v) => Math.round(Math.max(-1, Math.min(1, Math.abs(v) < 0.15 ? 0 : v)) * 72);
        const sendBtn = streamPad ? rawMask : 0;
        const sx = streamPad ? stick(g.axes[0] || 0) : 0;
        const sy = streamPad ? -stick(g.axes[1] || 0) : 0;
        const cx = streamPad ? stick(g.axes[2] || 0) : 0;
        const cy = streamPad ? -stick(g.axes[3] || 0) : 0;
        const sl = streamPad ? lt : 0;
        const sr = streamPad ? rt : 0;
        const flags = (padChoice || streamPad || rawMask || sx || sy || cx || cy || sl || sr) ? 0x01 : 0x00;
        const key = `${sendBtn}:${sx}:${sy}:${cx}:${cy}:${sl}:${sr}:${flags}:${jsMask}`;
        if (key !== lastBinKey || now - lastBinAt >= (streamPad ? 50 : 100)) {
          lastBinKey = key;
          lastBinAt = now;
          sendBinaryPad(sendBtn, sx, sy, cx, cy, sl, sr, flags, streamPad ? jsMask : 0);
        }
      }

      // UI Controller Navigation (strictly skipped when pad_live==1 / raw pass-through,
      // and strictly isolated to #liveDeckOverlay when a minigame button overlay is open!)
      if (live) {
        // Keep prev button state synced so releasing buttons after minigame never fires stale clicks
        for (const bi of [PAD.A, PAD.B, PAD.X, PAD.Y, PAD.L, PAD.R, PAD.LT, PAD.RT, PAD.START]) {
          padPrevBtns[bi] = down(bi);
        }
        padRepeat.dir = "";
      } else {
        for (const bi of [PAD.A, PAD.B, PAD.X, PAD.Y, PAD.L, PAD.R, PAD.LT, PAD.RT, PAD.START]) {
          const isD = down(bi);
          if (isD && !padPrevBtns[bi]) handleBoardButtonPress(bi);
          padPrevBtns[bi] = isD;
        }
        const lx = g.axes[0] || 0, ly = g.axes[1] || 0;
        const dir = down(PAD.UP) || ly < -0.55 ? "up"
          : down(PAD.DOWN) || ly > 0.55 ? "down"
          : down(PAD.LEFT) || lx < -0.55 ? "left"
          : down(PAD.RIGHT) || lx > 0.55 ? "right" : "";
        if (dir) {
          if (dir !== padRepeat.dir || now >= padRepeat.next) {
            padMove(dir);
            padRepeat = { dir, next: now + (dir !== padRepeat.dir ? 320 : 120) };
          }
        } else {
          padRepeat.dir = "";
        }
      }
    }
    requestAnimationFrame(gamepadLoop);
  }

  // -------------------------------------------------------------------------
  // Event Bindings
  // -------------------------------------------------------------------------
  document.querySelectorAll(".tab-btn").forEach(b => b.onclick = () => setTab(b.dataset.tab));
  $("btnLaugh").onclick = () => sendCommand("taunt");
  $("btnPause").onclick = () => sendCommand(state && state.debug && state.debug.pause ? "unpause" : "pause");
  $("btnTheme").onclick = () => applyTheme(theme === "sgi" ? "n64" : "sgi");
  $("btnThemeSwitch").onclick = () => applyTheme(theme === "sgi" ? "n64" : "sgi");
  $("btnVoiceTest").onclick = () => { playSound("laugh"); setAvatarMood("laugh", 1800); };
  $("btnRumbleTest").onclick = () => {
    const local = triggerBrowserRumble(0.9, 0.6, 300);
    fetch("/api/rumble", { method: "POST", headers: apiHeaders(), body: JSON.stringify({ kind: "test" }) })
      .then(r => r.json())
      .then(j => {
        if (local.ok && j.host_rumbled) toast("Rumble sent to device & host controller!");
        else if (local.ok) toast("Rumble sent to paired controller!");
        else if (j.host_rumbled) toast("Rumble sent to host PC controller!");
        else if (local.pads > 0) toast("Browser didn't expose rumble for this controller (iPadOS Safari limits BT gamepad vibration).", 4200);
        else toast("No rumble-capable controller detected yet (press a button on gamepad first).", 3600);
      })
      .catch(() => {});
  };
  $("btnClaimPad").onclick = () => {
    fetch("/api/claim", { method: "POST", headers: apiHeaders(), body: JSON.stringify({}) }).then(() => refreshDevices());
    syncDirectHint(true);
  };
  $("btnUnclaimPad").onclick = () => {
    padChoice = ""; localStorage.removeItem("bowserPadChoice");
    fetch("/api/unclaim", { method: "POST", headers: apiHeaders(), body: "{}" }).then(() => refreshDevices());
  };
  $("btnSwapXY").onclick = () => {
    padSwapXY = !padSwapXY;
    localStorage.setItem("bowserSwapXY", padSwapXY ? "1" : "0");
    $("btnSwapXY").textContent = `Swap X/Y: ${padSwapXY ? "ON" : "OFF"}`;
    syncDirectHint();
  };
  $("volSlider").value = Math.round(audioVol * 100);
  $("volSlider").oninput = (e) => {
    audioVol = e.target.value / 100;
    localStorage.setItem("bowserVol", String(audioVol));
  };
  $("btnMute").textContent = `Sound: ${audioMuted ? "MUTED" : "ON"}`;
  $("btnMute").onclick = () => {
    audioMuted = !audioMuted;
    localStorage.setItem("bowserMuted", audioMuted ? "1" : "0");
    $("btnMute").textContent = `Sound: ${audioMuted ? "MUTED" : "ON"}`;
  };
  $("btnRumbleToggle").textContent = `Rumble: ${rumbleOn ? "ON" : "OFF"}`;
  $("btnRumbleToggle").onclick = () => {
    rumbleOn = !rumbleOn;
    localStorage.setItem("bowserRumble", rumbleOn ? "1" : "0");
    $("btnRumbleToggle").textContent = `Rumble: ${rumbleOn ? "ON" : "OFF"}`;
  };
  $("btnSnapshot").onclick = () => {
    if (!state) return;
    const txt = `BOWSER COMPANION v2 SNAPSHOT\nBoard: ${state.board} (MP${state.board_game})\nTurn: ${state.turn}/${state.max_turn} Phase: ${state.phase}\n` +
      `Bowser: ${state.bowser.bp} BP, ${state.bowser.vault_stars} Vault Stars\n` +
      `Events:\n` + logLines.slice(0, 12).map(e => "  " + e.text).join("\n");
    if (navigator.clipboard) navigator.clipboard.writeText(txt).then(() => toast("Snapshot copied!"));
  };

  // Live 3D / 2D Toggle, Camera Mode Switcher, Practice Board Selector, Zoom controls
  $("btnView3D").onclick = () => { playSound("cursor"); applyViewMode("3d"); };
  $("btnView2D").onclick = () => { playSound("cursor"); applyViewMode("2d"); };
  document.querySelectorAll(".cam-btn").forEach(b => {
    b.onclick = () => {
      playSound("cursor");
      if (window.BowserLive3D) window.BowserLive3D.setCameraMode(b.dataset.cam);
    };
  });
  $("practiceBoardSel").onchange = async (e) => {
    const bid = e.target.value;
    if (!bid) return;
    playSound("confirm");
    await fetch("/api/practice_board", { method: "POST", headers: apiHeaders(), body: JSON.stringify({ board_id: bid }) });
    toast(`Switched Live 3D Board -> ${bid.toUpperCase()}`, 1800);
  };

  $("btnZoomIn").onclick = () => {
    if (viewMode === "3d" && window.BowserLive3D) window.BowserLive3D.zoomBy(0.82);
    else { mapCam.zoom = Math.min(2.6, mapCam.zoom * 1.25); updateMapViewBox(); }
  };
  $("btnZoomOut").onclick = () => {
    if (viewMode === "3d" && window.BowserLive3D) window.BowserLive3D.zoomBy(1.22);
    else { mapCam.zoom = Math.max(0.8, mapCam.zoom / 1.25); updateMapViewBox(); }
  };
  $("btnZoomReset").onclick = () => {
    if (viewMode === "3d" && window.BowserLive3D) window.BowserLive3D.resetCamera();
    else { mapCam.zoom = 1.0; mapCam.panX = 0; mapCam.panY = 0; updateMapViewBox(); }
  };
  const vp = $("mapViewport");
  vp.addEventListener("wheel", (e) => {
    if (viewMode === "3d") return;
    e.preventDefault();
    mapCam.zoom = Math.max(0.8, Math.min(2.8, mapCam.zoom * (e.deltaY < 0 ? 1.12 : 0.89)));
    updateMapViewBox();
  }, { passive: false });
  vp.addEventListener("pointerdown", (e) => {
    if (viewMode === "3d") return;
    if (e.target.tagName === "circle") return;
    mapCam.dragging = true; mapCam.lastX = e.clientX; mapCam.lastY = e.clientY;
  });
  window.addEventListener("pointermove", (e) => {
    if (!mapCam.dragging) return;
    mapCam.panX += (e.clientX - mapCam.lastX) / mapCam.zoom;
    mapCam.panY += (e.clientY - mapCam.lastY) / mapCam.zoom;
    mapCam.lastX = e.clientX; mapCam.lastY = e.clientY;
    updateMapViewBox();
  });
  window.addEventListener("pointerup", () => { mapCam.dragging = false; });

  // PIN login submit
  $("pinSubmit").onclick = async () => {
    const val = $("pinInput").value.trim();
    const r = await fetch("/api/auth", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify({ pin: val }) });
    const j = await r.json();
    if (j.ok) {
      pinCode = val;
      sessionStorage.setItem("bowserPin", val);
      $("pinError").textContent = "";
      $("pinOverlay").classList.remove("open");
      connectWebSocket();
    } else {
      $("pinError").textContent = "Incorrect PIN. Try again.";
      playSound("alert");
    }
  };
  $("pinInput").addEventListener("keydown", (e) => { if (e.key === "Enter") $("pinSubmit").click(); });

  // Periodic keepalive + Booksquirm sync
  setInterval(() => {
    if (ws && ws.readyState === WebSocket.OPEN) ws.send(JSON.stringify({ type: "ping", t: Date.now() }));
    if (state && state.mg && state.mg.no === 403) window.BowserMinigames.bookSync(state.mg, state.phase);
  }, 1500);

  window.addEventListener("pagehide", () => {
    try { navigator.sendBeacon("/api/bye", JSON.stringify({ page: PAGE_ID })); } catch (e) {}
  });

  // Boot!
  applyTheme(theme);
  if (window.BowserLive3D && $("board3dMount")) {
    window.BowserLive3D.init($("board3dMount"), { onCamChange: updateCamButtons });
    updateCamButtons(window.BowserLive3D.camMode);
  }
  applyViewMode(viewMode);
  $("btnSwapXY").textContent = `Swap X/Y: ${padSwapXY ? "ON" : "OFF"}`;
  checkAuthAndConnect();
  requestAnimationFrame(gamepadLoop);
})();
