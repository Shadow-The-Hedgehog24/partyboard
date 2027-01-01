/* Bowser GamePad v3 - Pure Vanilla WebGL2 60fps Live 3D Board & Bowser-POV Minigame Renderer
 * Zero external dependencies. Renders real extracted MP1-MP7 3D board meshes + GX textures,
 * animated 3D dice blocks, jumping/walking heroes with real SGI portraits, rotating 3D Star,
 * secret Bowser trap rings, 3D raycast & controller targeting, and 5 live camera modes.
 */
(() => {
  const HERO_COLORS = [
    [1.0, 0.34, 0.34],
    [0.29, 0.85, 0.42],
    [1.0, 0.82, 0.27],
    [0.35, 0.67, 1.0],
  ];
  const HERO_CSS = ["#ff5b5b", "#4fd16a", "#ffd04a", "#5aa8ff"];
  const SPACE_RGB = {
    1: [0.22, 0.56, 1.0],   // Blue
    2: [1.0, 0.28, 0.36],   // Red
    3: [0.68, 0.28, 1.0],   // Bowser
    4: [1.0, 0.52, 0.78],   // Mushroom
    5: [0.12, 0.75, 0.66],  // Battle
    6: [0.26, 0.80, 0.42],  // Happening
    7: [1.0, 0.62, 0.18],   // Fortune
    9: [0.66, 0.74, 1.0],   // Warp
    11: [0.88, 0.72, 0.08], // Chance
    12: [0.14, 0.82, 0.98], // Item
    13: [0.76, 0.50, 0.24], // Bank
    14: [0.72, 0.82, 0.12], // Game Guy
    15: [0.95, 0.90, 0.80], // Mini-Game
  };
  const SMALL_TYPES = new Set([0, 8, 10]);
  const CAM_MODES = ["overhead", "follow", "bowser", "orbit", "minigame"];

  // Map character display names -> extracted portrait PNG filename
  function portraitUrlForName(name) {
    const key = String(name || "")
      .toLowerCase()
      .replace(/[^a-z0-9]+/g, "_")
      .replace(/^_|_$/g, "");
    const aliases = {
      dk: "donkey_kong",
      donkey: "donkey_kong",
      koopa: "koopa_troopa",
      drybones: "dry_bones",
      koopakid: "koopa_kid",
    };
    const file = aliases[key] || key || "mario";
    return `/assets/portraits/${file}.png`;
  }

  // Map character display names -> extracted animated GLB path (using -lite.glb where available)
  const CHAR_GLB_MAP = {
    mario: "characters/mario/mario-lite.glb",
    luigi: "characters/luigi/luigi-lite.glb",
    peach: "characters/peach/peach-lite.glb",
    yoshi: "characters/yoshi/yoshi-lite.glb",
    wario: "characters/wario/wario-lite.glb",
    donkey_kong: "characters/donkey-kong/donkey-kong-lite.glb",
    dk: "characters/donkey-kong/donkey-kong-lite.glb",
    donkey: "characters/donkey-kong/donkey-kong-lite.glb",
    daisy: "characters/daisy/daisy-lite.glb",
    waluigi: "characters/waluigi/waluigi-lite.glb",
    toad: "characters/toad/toad-lite.glb",
    toadette: "characters/toadette/toadette-lite.glb",
    boo: "characters/boo/boo-lite.glb",
    birdo: "characters/birdo/birdo-lite.glb",
    dry_bones: "characters/dry-bones/dry-bones-lite.glb",
    drybones: "characters/dry-bones/dry-bones-lite.glb",
    koopa_kid: "characters/koopa-kid/koopa-kid-lite.glb",
    koopakid: "characters/koopa-kid/koopa-kid-lite.glb",
    koopa_troopa: "characters/koopa-kid/koopa-kid-lite.glb",
    koopa: "characters/koopa-kid/koopa-kid-lite.glb",
    bowser: "characters/bowser-guest/bowser-guest.glb",
    bowser_guest: "characters/bowser-guest/bowser-guest.glb",
    lancelot: "characters/lancelot/lancelot.glb",
    shadow: "characters/shadow/shadow.glb",
    pangoro: "characters/pangoro/pangoro.glb",
  };
  const FALLBACK_HERO_GLBS = [
    "characters/mario/mario-lite.glb",
    "characters/luigi/luigi-lite.glb",
    "characters/peach/peach-lite.glb",
    "characters/yoshi/yoshi-lite.glb",
  ];
  function charGlbUrlForName(name, idx = 0) {
    const key = String(name || "")
      .toLowerCase()
      .replace(/[^a-z0-9]+/g, "_")
      .replace(/^_|_$/g, "");
    const rel = CHAR_GLB_MAP[key] || FALLBACK_HERO_GLBS[idx % 4];
    return `/assets/models/${rel}`;
  }
  function heroClipForAction(act, speed, inMg) {
    if (act === "out") return { clip: "lose", loop: false };
    if (act === "celebrating") return { clip: "victory", loop: true };
    if (act === "dice_hit") return { clip: "punch", loop: false };
    if (act === "jumping") return { clip: "jump_air", loop: true };
    if (act === "landing") return { clip: "jump_land", loop: false };
    if (act === "walking" || speed > 35) return { clip: inMg ? "run" : "walk", loop: true };
    if (act === "dice_spinning") return { clip: "happy", loop: true };
    return { clip: "idle", loop: true };
  }
  function bowserClipForAction(act, speed, attacking, inMg) {
    if (inMg && attacking) return { clip: "fire", loop: true };
    if (act === "celebrating") return { clip: "laugh", loop: true };
    if (act === "dice_hit") return { clip: "belly_slam", loop: false };
    if (act === "dice_spinning") return { clip: "laugh", loop: true };
    if (act === "jumping") return { clip: "jump", loop: true };
    if (act === "landing") return { clip: "crouch", loop: false };
    if (act === "walking" || speed > 30) return { clip: "walk", loop: true };
    return { clip: "idle", loop: true };
  }

  // -------------------------------------------------------------------------
  // Minimal Column-Major Mat4 Math
  // -------------------------------------------------------------------------
  function mat4Identity() {
    const m = new Float32Array(16);
    m[0] = m[5] = m[10] = m[15] = 1;
    return m;
  }
  function mat4Mul(a, b) {
    const o = new Float32Array(16);
    for (let c = 0; c < 4; c++) {
      const b0 = b[c * 4], b1 = b[c * 4 + 1], b2 = b[c * 4 + 2], b3 = b[c * 4 + 3];
      o[c * 4 + 0] = a[0] * b0 + a[4] * b1 + a[8] * b2 + a[12] * b3;
      o[c * 4 + 1] = a[1] * b0 + a[5] * b1 + a[9] * b2 + a[13] * b3;
      o[c * 4 + 2] = a[2] * b0 + a[6] * b1 + a[10] * b2 + a[14] * b3;
      o[c * 4 + 3] = a[3] * b0 + a[7] * b1 + a[11] * b2 + a[15] * b3;
    }
    return o;
  }
  function mat4Perspective(fovRad, aspect, near, far) {
    const f = 1.0 / Math.tan(fovRad * 0.5);
    const nf = 1.0 / (near - far);
    const o = new Float32Array(16);
    o[0] = f / aspect;
    o[5] = f;
    o[10] = (far + near) * nf;
    o[11] = -1;
    o[14] = 2 * far * near * nf;
    return o;
  }
  function mat4LookAt(eye, target, up) {
    let zx = eye[0] - target[0], zy = eye[1] - target[1], zz = eye[2] - target[2];
    let zl = Math.hypot(zx, zy, zz) || 1;
    zx /= zl; zy /= zl; zz /= zl;
    let xx = up[1] * zz - up[2] * zy;
    let xy = up[2] * zx - up[0] * zz;
    let xz = up[0] * zy - up[1] * zx;
    let xl = Math.hypot(xx, xy, xz);
    if (xl < 1e-5) { xx = 1; xy = 0; xz = 0; xl = 1; }
    xx /= xl; xy /= xl; xz /= xl;
    const yx = zy * xz - zz * xy;
    const yy = zz * xx - zx * xz;
    const yz = zx * xy - zy * xx;
    const o = new Float32Array(16);
    o[0] = xx; o[1] = yx; o[2] = zx; o[3] = 0;
    o[4] = xy; o[5] = yy; o[6] = zy; o[7] = 0;
    o[8] = xz; o[9] = yz; o[10] = zz; o[11] = 0;
    o[12] = -(xx * eye[0] + xy * eye[1] + xz * eye[2]);
    o[13] = -(yx * eye[0] + yy * eye[1] + yz * eye[2]);
    o[14] = -(zx * eye[0] + zy * eye[1] + zz * eye[2]);
    o[15] = 1;
    return o;
  }
  function mat4TRS(tx, ty, tz, rx, ry, rz, sx, sy, sz) {
    const cx = Math.cos(rx), sxr = Math.sin(rx);
    const cy = Math.cos(ry), syr = Math.sin(ry);
    const cz = Math.cos(rz), szr = Math.sin(rz);
    const m = new Float32Array(16);
    m[0] = (cz * cy) * sx;
    m[1] = (szr * cy) * sx;
    m[2] = (-syr) * sx;
    m[4] = (cz * syr * sxr - szr * cx) * sy;
    m[5] = (szr * syr * sxr + cz * cx) * sy;
    m[6] = (cy * sxr) * sy;
    m[8] = (cz * syr * cx + szr * sxr) * sz;
    m[9] = (szr * syr * cx - cz * sxr) * sz;
    m[10] = (cy * cx) * sz;
    m[12] = tx; m[13] = ty; m[14] = tz; m[15] = 1;
    return m;
  }
  function projectToScreen(vp, x, y, z, w, h) {
    const cx = vp[0] * x + vp[4] * y + vp[8] * z + vp[12];
    const cy = vp[1] * x + vp[5] * y + vp[9] * z + vp[13];
    const cz = vp[2] * x + vp[6] * y + vp[10] * z + vp[14];
    const cw = vp[3] * x + vp[7] * y + vp[11] * z + vp[15];
    if (cw <= 1e-3) return null;
    const ndcX = cx / cw, ndcY = cy / cw, ndcZ = cz / cw;
    return {
      x: (ndcX * 0.5 + 0.5) * w,
      y: (0.5 - ndcY * 0.5) * h,
      z: ndcZ,
      w: cw,
      visible: ndcX >= -1.2 && ndcX <= 1.2 && ndcY >= -1.2 && ndcY <= 1.2 && ndcZ >= -1 && ndcZ <= 1.05,
    };
  }

  // -------------------------------------------------------------------------
  // Procedural 3D Primitives (Disc, Ring, Cube, Star, Cone, Cylinder)
  // Interleaved vertex format: pos(3f), nrm(3f), uv(2f) = 8 floats
  // -------------------------------------------------------------------------
  function buildDisc(segs = 20) {
    const v = [0, 1, 0, 0, 1, 0, 0.5, 0.5];
    const idx = [];
    for (let i = 0; i <= segs; i++) {
      const a = (i / segs) * Math.PI * 2;
      const c = Math.cos(a), s = Math.sin(a);
      v.push(c, 1, s, 0, 1, 0, 0.5 + c * 0.5, 0.5 + s * 0.5);
    }
    for (let i = 1; i <= segs; i++) idx.push(0, i + 1, i);
    // Rim wall
    const base = v.length / 8;
    for (let i = 0; i <= segs; i++) {
      const a = (i / segs) * Math.PI * 2;
      const c = Math.cos(a), s = Math.sin(a);
      v.push(c, 1, s, c, 0, s, i / segs, 0);
      v.push(c, 0, s, c, 0, s, i / segs, 1);
    }
    for (let i = 0; i < segs; i++) {
      const a = base + i * 2;
      idx.push(a, a + 1, a + 2, a + 2, a + 1, a + 3);
    }
    return { verts: new Float32Array(v), indices: new Uint16Array(idx) };
  }

  function buildRing(innerR = 0.72, outerR = 1.0, segs = 28) {
    const v = [], idx = [];
    for (let i = 0; i <= segs; i++) {
      const a = (i / segs) * Math.PI * 2;
      const c = Math.cos(a), s = Math.sin(a);
      v.push(c * innerR, 0, s * innerR, 0, 1, 0, i / segs, 0);
      v.push(c * outerR, 0, s * outerR, 0, 1, 0, i / segs, 1);
    }
    for (let i = 0; i < segs; i++) {
      const a = i * 2;
      idx.push(a, a + 1, a + 2, a + 2, a + 1, a + 3);
    }
    return { verts: new Float32Array(v), indices: new Uint16Array(idx) };
  }

  function buildCube() {
    const faces = [
      [[0, 0, 1], [-1, -1, 1], [1, -1, 1], [1, 1, 1], [-1, 1, 1]],
      [[0, 0, -1], [1, -1, -1], [-1, -1, -1], [-1, 1, -1], [1, 1, -1]],
      [[0, 1, 0], [-1, 1, 1], [1, 1, 1], [1, 1, -1], [-1, 1, -1]],
      [[0, -1, 0], [-1, -1, -1], [1, -1, -1], [1, -1, 1], [-1, -1, 1]],
      [[1, 0, 0], [1, -1, 1], [1, -1, -1], [1, 1, -1], [1, 1, 1]],
      [[-1, 0, 0], [-1, -1, -1], [-1, -1, 1], [-1, 1, 1], [-1, 1, -1]],
    ];
    const uvs = [[0, 1], [1, 1], [1, 0], [0, 0]];
    const v = [], idx = [];
    faces.forEach((f, fi) => {
      const n = f[0], b = fi * 4;
      for (let k = 0; k < 4; k++) {
        v.push(f[k + 1][0], f[k + 1][1], f[k + 1][2], n[0], n[1], n[2], uvs[k][0], uvs[k][1]);
      }
      idx.push(b, b + 1, b + 2, b, b + 2, b + 3);
    });
    return { verts: new Float32Array(v), indices: new Uint16Array(idx) };
  }

  function buildStar3D() {
    // 5-pointed beveled golden 3D star
    const v = [0, 0, 0.38, 0, 0, 1, 0.5, 0.5, 0, 0, -0.38, 0, 0, -1, 0.5, 0.5];
    const pts = [];
    for (let i = 0; i < 10; i++) {
      const a = Math.PI / 2 + (i * Math.PI) / 5;
      const r = i % 2 === 0 ? 1.0 : 0.44;
      pts.push([Math.cos(a) * r, Math.sin(a) * r]);
      v.push(pts[i][0], pts[i][1], 0, Math.cos(a), Math.sin(a), 0.25, 0.5, 0.5);
    }
    const idx = [];
    for (let i = 0; i < 10; i++) {
      const a = 2 + i, b = 2 + ((i + 1) % 10);
      idx.push(0, a, b); // front
      idx.push(1, b, a); // back
    }
    return { verts: new Float32Array(v), indices: new Uint16Array(idx) };
  }

  function buildPawn() {
    // Stylized 3D game token: wide base + tapered torso + sphere-ish crown
    const rings = [
      [0.0, 1.0], [0.22, 0.96], [0.35, 0.65], [1.15, 0.52], [1.45, 0.72], [1.78, 0.62], [2.0, 0.05],
    ];
    const segs = 16;
    const v = [], idx = [];
    for (let r = 0; r < rings.length; r++) {
      const [y, rad] = rings[r];
      for (let s = 0; s <= segs; s++) {
        const a = (s / segs) * Math.PI * 2;
        const c = Math.cos(a), sn = Math.sin(a);
        v.push(c * rad, y, sn * rad, c, 0.35, sn, s / segs, r / (rings.length - 1));
      }
    }
    const stride = segs + 1;
    for (let r = 0; r < rings.length - 1; r++) {
      for (let s = 0; s < segs; s++) {
        const a = r * stride + s, b = a + stride;
        idx.push(a, a + 1, b, b, a + 1, b + 1);
      }
    }
    return { verts: new Float32Array(v), indices: new Uint16Array(idx) };
  }

  function buildCone(segs = 16) {
    // Forward-pointing cone / aim wedge on XZ plane (tip at origin, opens along +Z)
    const v = [0, 0.15, 0, 0, 1, 0, 0.5, 0];
    const idx = [];
    for (let i = 0; i <= segs; i++) {
      const t = i / segs;
      const a = -0.38 + t * 0.76;
      v.push(Math.sin(a), 0.15, Math.cos(a), 0, 1, 0, t, 1);
    }
    for (let i = 1; i <= segs; i++) idx.push(0, i, i + 1);
    return { verts: new Float32Array(v), indices: new Uint16Array(idx) };
  }

  // -------------------------------------------------------------------------
  // Shaders
  // -------------------------------------------------------------------------
  const BOARD_VS = `#version 300 es
    precision highp float;
    layout(location=0) in vec3 aPos;
    layout(location=1) in vec3 aNrm;
    layout(location=2) in vec2 aUv;
    layout(location=3) in vec4 aCol;
    uniform mat4 uVP;
    out vec3 vNrm;
    out vec2 vUv;
    out vec4 vCol;
    out vec3 vWorld;
    void main() {
      vWorld = aPos;
      vNrm = aNrm;
      vUv = aUv;
      vCol = aCol;
      gl_Position = uVP * vec4(aPos, 1.0);
    }`;

  const BOARD_FS = `#version 300 es
    precision highp float;
    in vec3 vNrm;
    in vec2 vUv;
    in vec4 vCol;
    in vec3 vWorld;
    uniform sampler2D uTex;
    uniform int uHasTex;
    uniform vec3 uMatColor;
    uniform float uAlpha;
    uniform float uLightMix;
    out vec4 fragColor;
    void main() {
      vec4 tex = uHasTex == 1 ? texture(uTex, vUv) : vec4(1.0);
      float a = tex.a * uAlpha * vCol.a;
      if (a < 0.08) discard;
      vec3 n = normalize(vNrm);
      vec3 sun = normalize(vec3(0.38, 0.85, 0.36));
      float ndl = max(dot(n, sun), 0.0);
      float hemi = 0.64 + 0.36 * (n.y * 0.5 + 0.5);
      float lit = mix(1.0, clamp(hemi * 0.78 + ndl * 0.42, 0.42, 1.25), uLightMix);
      vec3 col = tex.rgb * uMatColor * vCol.rgb * lit;
      fragColor = vec4(col, a);
    }`;

  const PRIM_VS = `#version 300 es
    precision highp float;
    layout(location=0) in vec3 aPos;
    layout(location=1) in vec3 aNrm;
    layout(location=2) in vec2 aUv;
    uniform mat4 uVP;
    uniform mat4 uModel;
    out vec3 vNrm;
    out vec2 vUv;
    void main() {
      vNrm = mat3(uModel) * aNrm;
      vUv = aUv;
      gl_Position = uVP * uModel * vec4(aPos, 1.0);
    }`;

  const PRIM_FS = `#version 300 es
    precision highp float;
    in vec3 vNrm;
    in vec2 vUv;
    uniform vec4 uColor;
    uniform float uEmissive;
    uniform sampler2D uTex;
    uniform int uHasTex;
    out vec4 fragColor;
    void main() {
      vec3 n = normalize(vNrm);
      vec3 sun = normalize(vec3(0.4, 0.85, 0.35));
      float lit = mix(0.55 + 0.55 * max(dot(n, sun), 0.0), 1.0, uEmissive);
      vec4 tex = uHasTex == 1 ? texture(uTex, vUv) : vec4(1.0);
      fragColor = vec4(uColor.rgb * tex.rgb * lit, uColor.a * tex.a);
    }`;

  function compileShader(gl, type, src) {
    const sh = gl.createShader(type);
    gl.shaderSource(sh, src);
    gl.compileShader(sh);
    if (!gl.getShaderParameter(sh, gl.COMPILE_STATUS)) {
      console.error("Shader compile error:", gl.getShaderInfoLog(sh));
      return null;
    }
    return sh;
  }

  function linkProgram(gl, vsSrc, fsSrc) {
    const vs = compileShader(gl, gl.VERTEX_SHADER, vsSrc);
    const fs = compileShader(gl, gl.FRAGMENT_SHADER, fsSrc);
    if (!vs || !fs) return null;
    const p = gl.createProgram();
    gl.attachShader(p, vs);
    gl.attachShader(p, fs);
    gl.linkProgram(p);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS)) {
      console.error("Program link error:", gl.getProgramInfoLog(p));
      return null;
    }
    return p;
  }

  // Generate crisp procedural 3D Dice Block face texture (SGI cream/gold/crimson '?' die)
  function makeDiceTexture(gl) {
    const c = document.createElement("canvas");
    c.width = 128; c.height = 128;
    const g = c.getContext("2d");
    const grd = g.createLinearGradient(0, 0, 128, 128);
    grd.addColorStop(0, "#fff8d6");
    grd.addColorStop(0.5, "#ffe48f");
    grd.addColorStop(1, "#e6a735");
    g.fillStyle = grd;
    g.fillRect(0, 0, 128, 128);
    g.strokeStyle = "#5c250e";
    g.lineWidth = 10;
    g.strokeRect(5, 5, 118, 118);
    g.strokeStyle = "#fff9e0";
    g.lineWidth = 4;
    g.strokeRect(12, 12, 104, 104);
    g.fillStyle = "#c81e2b";
    g.font = "900 72px 'Trebuchet MS', sans-serif";
    g.textAlign = "center";
    g.textBaseline = "middle";
    g.fillText("?", 64, 68);
    const tex = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, tex);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, c);
    gl.generateMipmap(gl.TEXTURE_2D);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    return tex;
  }

  // -------------------------------------------------------------------------
  // Main Live3D Engine Class
  // -------------------------------------------------------------------------
  class Live3DEngine {
    constructor() {
      this.container = null;
      this.glCanvas = null;
      this.hudCanvas = null;
      this.fallbackImg = null;
      this.gl = null;
      this.hud = null;
      this.webglOk = false;
      this.visible = true;

      this.boardProg = null;
      this.primProg = null;
      this.prims = {};
      this.diceTex = null;

      this.boardCache = new Map();
      this.activeBoardId = null;
      this.activeBoard = null;
      this.loadingBoardId = null;

      this.portraits = new Map();
      this.bowserPortrait = null;

      // GP3D animated GLB character/item renderer & async model cache
      this.gp3d = null;
      this.glbCache = new Map();
      this.glbLoading = new Set();
      this.glbReadyCount = 0;

      this.state = null;
      this.telemetry = null;
      this.targetIds = [];
      this.selectedTargetId = 0;
      this.onPickTarget = () => {};
      this.spaceLabels = {};

      // Camera state
      this.camMode = localStorage.getItem("bowserCamMode") || "overhead";
      if (!CAM_MODES.includes(this.camMode)) this.camMode = "overhead";
      this.orbit = { yaw: 0.0, pitch: 0.88, dist: 5600, panX: 0, panZ: 0 };
      this.curEye = [0, 3200, 3200];
      this.curTarget = [0, 0, 0];
      this.curFov = 40;
      this.lastVP = mat4Identity();
      this.pointer = { down: false, btn: 0, x: 0, y: 0, moved: false };
      this.touches = new Map();
      this.pinchDist = 0;

      // Smoothed entity animation states
      this.animHeroes = Array.from({ length: 4 }, () => ({
        x: 0, y: 0, z: 0, yaw: 0, vy: 0, speed: 0, scale: 1.0,
        mega: false, mini: false, suit: false, alive: true,
        act: "idle", actStart: 0, diceVal: 0,
        stepsLeft: 0, hitBurst: 0, floatNum: 0, floatTimer: 0, init: false,
      }));
      this.animBowser = {
        x: 0, y: 0, z: 0, yaw: 0, speed: 0, attacking: false,
        act: "idle", actStart: 0, diceVal: 0, stepsLeft: 0,
        hitBurst: 0, floatNum: 0, floatTimer: 0, aim: [0, 0, 1], init: false,
      };
      this.sparks = [];
      this.lastFrameTime = performance.now();
      this.fpsSmooth = 60;
      this._onCamChange = null;
      this._raf = 0;
    }

    init(containerEl, opts = {}) {
      this.container = containerEl;
      this._onCamChange = opts.onCamChange || null;
      this.container.innerHTML = "";
      this.container.style.position = "relative";

      this.fallbackImg = document.createElement("img");
      this.fallbackImg.className = "live3d-fallback";
      this.fallbackImg.alt = "Live Board Overhead";
      this.fallbackImg.style.cssText = "position:absolute;inset:0;width:100%;height:100%;object-fit:contain;display:none;background:#100818;";

      this.glCanvas = document.createElement("canvas");
      this.glCanvas.className = "live3d-gl";
      this.glCanvas.style.cssText = "position:absolute;inset:0;width:100%;height:100%;display:block;touch-action:none;";

      this.hudCanvas = document.createElement("canvas");
      this.hudCanvas.className = "live3d-hud";
      this.hudCanvas.style.cssText = "position:absolute;inset:0;width:100%;height:100%;pointer-events:none;";

      this.container.append(this.fallbackImg, this.glCanvas, this.hudCanvas);
      this.hud = this.hudCanvas.getContext("2d");

      // Load Bowser crest icon for HUD/3D badge
      this.bowserPortrait = new Image();
      this.bowserPortrait.src = "/assets/bowser_icon.png";

      const gl = this.glCanvas.getContext("webgl2", { antialias: true, alpha: false, powerPreference: "high-performance" });
      if (gl) {
        this.gl = gl;
        this.boardProg = linkProgram(gl, BOARD_VS, BOARD_FS);
        this.primProg = linkProgram(gl, PRIM_VS, PRIM_FS);
        if (this.boardProg && this.primProg) {
          this.webglOk = true;
          this._initPrimitives(gl);
          this.diceTex = makeDiceTexture(gl);
          if (typeof window.GP3D === "function") {
            try {
              this.gp3d = new window.GP3D(gl);
              this.gp3d.light = [0.38, 0.85, 0.36];
              this._preloadCoreGlbs();
            } catch (err) {
              console.warn("GP3D init failed, using procedural fallback:", err);
              this.gp3d = null;
            }
          }
        }
      }
      if (!this.webglOk) {
        this.glCanvas.style.display = "none";
        this.fallbackImg.style.display = "block";
      }

      this._bindPointerEvents();
      this.resize();
      window.addEventListener("resize", () => this.resize());
      if (typeof ResizeObserver !== "undefined") {
        new ResizeObserver(() => this.resize()).observe(this.container);
      }

      const loop = (now) => {
        this._raf = requestAnimationFrame(loop);
        if (this.visible) this._tick(now);
      };
      this._raf = requestAnimationFrame(loop);
      return this.webglOk;
    }

    _initPrimitives(gl) {
      const make = (geom) => {
        const vao = gl.createVertexArray();
        gl.bindVertexArray(vao);
        const vbo = gl.createBuffer();
        gl.bindBuffer(gl.ARRAY_BUFFER, vbo);
        gl.bufferData(gl.ARRAY_BUFFER, geom.verts, gl.STATIC_DRAW);
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 32, 0);
        gl.enableVertexAttribArray(1);
        gl.vertexAttribPointer(1, 3, gl.FLOAT, false, 32, 12);
        gl.enableVertexAttribArray(2);
        gl.vertexAttribPointer(2, 2, gl.FLOAT, false, 32, 24);
        const ibo = gl.createBuffer();
        gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ibo);
        gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, geom.indices, gl.STATIC_DRAW);
        gl.bindVertexArray(null);
        return { vao, count: geom.indices.length };
      };
      this.prims.disc = make(buildDisc(20));
      this.prims.ring = make(buildRing(0.70, 1.0, 28));
      this.prims.cube = make(buildCube());
      this.prims.star = make(buildStar3D());
      this.prims.pawn = make(buildPawn());
      this.prims.cone = make(buildCone(18));
    }

    resize() {
      if (!this.container) return;
      const rect = this.container.getBoundingClientRect();
      const dpr = Math.min(window.devicePixelRatio || 1, 2);
      const w = Math.max(1, Math.round(rect.width * dpr));
      const h = Math.max(1, Math.round(rect.height * dpr));
      if (this.glCanvas.width !== w || this.glCanvas.height !== h) {
        this.glCanvas.width = w;
        this.glCanvas.height = h;
      }
      if (this.hudCanvas.width !== w || this.hudCanvas.height !== h) {
        this.hudCanvas.width = w;
        this.hudCanvas.height = h;
      }
    }

    setVisible(v) {
      this.visible = !!v;
      if (v) this.resize();
    }

    setCameraMode(mode) {
      if (!CAM_MODES.includes(mode)) return;
      this.camMode = mode;
      localStorage.setItem("bowserCamMode", mode);
      if (mode === "overhead") this.resetCamera();
      if (this._onCamChange) this._onCamChange(mode);
    }

    cycleCameraMode(dir = 1) {
      const i = CAM_MODES.indexOf(this.camMode);
      this.setCameraMode(CAM_MODES[(i + dir + CAM_MODES.length) % CAM_MODES.length]);
    }

    resetCamera() {
      const rad = (this.activeBoard && this.activeBoard.meta.bounds.radius) || 2800;
      this.orbit.yaw = 0.0;
      this.orbit.pitch = this.camMode === "overhead" ? 1.18 : 0.78;
      this.orbit.dist = Math.max(1400, rad * 2.15);
      this.orbit.panX = 0;
      this.orbit.panZ = 0;
    }

    zoomBy(factor) {
      this.orbit.dist = Math.max(700, Math.min(18000, this.orbit.dist * factor));
    }

    orbitBy(dyaw, dpitch) {
      if (this.camMode !== "orbit" && this.camMode !== "overhead") {
        this.setCameraMode("orbit");
      }
      this.orbit.yaw += dyaw;
      this.orbit.pitch = Math.max(0.24, Math.min(1.50, this.orbit.pitch + dpitch));
    }

    panBy(dx, dz) {
      const s = this.orbit.dist * 0.0014;
      const cy = Math.cos(this.orbit.yaw), sy = Math.sin(this.orbit.yaw);
      this.orbit.panX += (dx * cy - dz * sy) * s;
      this.orbit.panZ += (dx * sy + dz * cy) * s;
    }

    setTargeting(targetIds, selectedId, onPick, spaceLabels) {
      this.targetIds = Array.isArray(targetIds) ? targetIds : [];
      this.selectedTargetId = selectedId || 0;
      if (onPick) this.onPickTarget = onPick;
      if (spaceLabels) this.spaceLabels = spaceLabels;
    }

    // Spatial controller targeting projected cleanly through the active 3D camera!
    moveTargetInDir(dir) {
      if (!this.targetIds.length || !this.state) return this.selectedTargetId;
      const w = this.hudCanvas.width, h = this.hudCanvas.height;
      const byId = {};
      (this.state.spaces || []).forEach(s => { byId[s.id] = s; });
      const curSp = byId[this.selectedTargetId] || byId[this.targetIds[0]];
      if (!curSp) return this.selectedTargetId;
      const curP = projectToScreen(this.lastVP, curSp.x, (curSp.y || 0) + 12, curSp.z, w, h);
      if (!curP) return this.selectedTargetId;

      let bestId = this.selectedTargetId, bestCost = Infinity;
      for (const id of this.targetIds) {
        if (id === curSp.id) continue;
        const sp = byId[id];
        if (!sp) continue;
        const p = projectToScreen(this.lastVP, sp.x, (sp.y || 0) + 12, sp.z, w, h);
        if (!p) continue;
        const dx = p.x - curP.x, dy = p.y - curP.y;
        const main = dir === "left" ? -dx : dir === "right" ? dx : dir === "up" ? -dy : dy;
        const side = (dir === "left" || dir === "right") ? Math.abs(dy) : Math.abs(dx);
        if (main <= 6) continue;
        const cost = main + side * 2.2;
        if (cost < bestCost) { bestCost = cost; bestId = id; }
      }
      this.selectedTargetId = bestId;
      return bestId;
    }

    _bindPointerEvents() {
      const el = this.glCanvas;
      el.addEventListener("pointerdown", (e) => {
        el.setPointerCapture(e.pointerId);
        this.touches.set(e.pointerId, { x: e.clientX, y: e.clientY });
        if (this.touches.size === 1) {
          this.pointer = { down: true, btn: e.button, x: e.clientX, y: e.clientY, moved: false };
        } else if (this.touches.size === 2) {
          const pts = [...this.touches.values()];
          this.pinchDist = Math.hypot(pts[0].x - pts[1].x, pts[0].y - pts[1].y);
        }
      });

      el.addEventListener("pointermove", (e) => {
        if (!this.touches.has(e.pointerId)) return;
        this.touches.set(e.pointerId, { x: e.clientX, y: e.clientY });
        if (this.touches.size === 2) {
          const pts = [...this.touches.values()];
          const d = Math.hypot(pts[0].x - pts[1].x, pts[0].y - pts[1].y);
          if (this.pinchDist > 5 && d > 5) {
            this.zoomBy(this.pinchDist / d);
          }
          this.pinchDist = d;
          this.pointer.moved = true;
          return;
        }
        if (!this.pointer.down) return;
        const dx = e.clientX - this.pointer.x;
        const dy = e.clientY - this.pointer.y;
        if (Math.hypot(dx, dy) > 3) this.pointer.moved = true;
        this.pointer.x = e.clientX;
        this.pointer.y = e.clientY;

        if (e.shiftKey || this.pointer.btn === 2) {
          this.panBy(-dx * 1.6, -dy * 1.6);
        } else {
          this.orbitBy(-dx * 0.0065, dy * 0.0055);
        }
      });

      const onUp = (e) => {
        const wasClick = this.pointer.down && !this.pointer.moved && this.touches.size <= 1;
        this.touches.delete(e.pointerId);
        if (this.touches.size === 0) this.pointer.down = false;
        if (wasClick) this._pickAtClientPos(e.clientX, e.clientY);
      };
      el.addEventListener("pointerup", onUp);
      el.addEventListener("pointercancel", onUp);
      el.addEventListener("contextmenu", (e) => e.preventDefault());
      el.addEventListener("wheel", (e) => {
        e.preventDefault();
        this.zoomBy(e.deltaY > 0 ? 1.12 : 0.89);
      }, { passive: false });
    }

    _pickAtClientPos(clientX, clientY) {
      if (!this.targetIds.length || !this.state) return;
      const rect = this.glCanvas.getBoundingClientRect();
      const dpr = this.hudCanvas.width / Math.max(1, rect.width);
      const sx = (clientX - rect.left) * dpr;
      const sy = (clientY - rect.top) * dpr;
      const byId = {};
      (this.state.spaces || []).forEach(s => { byId[s.id] = s; });
      let bestId = 0, bestD = 48 * dpr;
      for (const id of this.targetIds) {
        const sp = byId[id];
        if (!sp) continue;
        const p = projectToScreen(this.lastVP, sp.x, (sp.y || 0) + 12, sp.z, this.hudCanvas.width, this.hudCanvas.height);
        if (!p || !p.visible) continue;
        const d = Math.hypot(p.x - sx, p.y - sy);
        if (d < bestD) { bestD = d; bestId = id; }
      }
      if (bestId) {
        this.selectedTargetId = bestId;
        this.onPickTarget(bestId);
      }
    }

    // -----------------------------------------------------------------------
    // Board 3D Asset Loading (Binary BM3D + Decoded GX PNG Textures)
    // -----------------------------------------------------------------------
    async loadBoard(boardId) {
      if (!boardId || boardId === this.activeBoardId || boardId === this.loadingBoardId) return;
      if (this.boardCache.has(boardId)) {
        this.activeBoard = this.boardCache.get(boardId);
        this.activeBoardId = boardId;
        this.fallbackImg.src = `/assets/boards/${boardId}/overhead.png`;
        this.resetCamera();
        return;
      }
      this.loadingBoardId = boardId;
      this.fallbackImg.src = `/assets/boards/${boardId}/overhead.png`;
      try {
        const [metaRes, binRes] = await Promise.all([
          fetch(`/assets/boards/${boardId}/meta.json`),
          fetch(`/assets/boards/${boardId}/mesh.bin`),
        ]);
        if (!metaRes.ok || !binRes.ok) {
          this.loadingBoardId = null;
          return;
        }
        const meta = await metaRes.json();
        const ab = await binRes.arrayBuffer();
        const entry = { id: boardId, meta, gpu: null, textures: new Map(), readyTexCount: 0 };

        if (this.webglOk && this.gl && ab.byteLength >= 16) {
          const gl = this.gl;
          const dv = new DataView(ab);
          const vCount = dv.getUint32(8, true);
          const iCount = dv.getUint32(12, true);
          const vBytes = vCount * 36;
          const vData = new Uint8Array(ab, 16, vBytes);
          const iData = new Uint32Array(ab, 16 + vBytes, iCount);

          const vao = gl.createVertexArray();
          gl.bindVertexArray(vao);
          const vbo = gl.createBuffer();
          gl.bindBuffer(gl.ARRAY_BUFFER, vbo);
          gl.bufferData(gl.ARRAY_BUFFER, vData, gl.STATIC_DRAW);
          gl.enableVertexAttribArray(0);
          gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 36, 0);
          gl.enableVertexAttribArray(1);
          gl.vertexAttribPointer(1, 3, gl.FLOAT, false, 36, 12);
          gl.enableVertexAttribArray(2);
          gl.vertexAttribPointer(2, 2, gl.FLOAT, false, 36, 24);
          gl.enableVertexAttribArray(3);
          gl.vertexAttribPointer(3, 4, gl.UNSIGNED_BYTE, true, 36, 32);

          const ibo = gl.createBuffer();
          gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ibo);
          gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, iData, gl.STATIC_DRAW);
          gl.bindVertexArray(null);

          entry.gpu = { vao, vbo, ibo, vCount, iCount };

          // Stream all decoded GX PNG textures asynchronously
          for (const t of (meta.textures || [])) {
            const img = new Image();
            img.onload = () => {
              const tex = gl.createTexture();
              gl.bindTexture(gl.TEXTURE_2D, tex);
              gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, img);
              gl.generateMipmap(gl.TEXTURE_2D);
              gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
              gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
              entry.textures.set(t.idx, tex);
              entry.readyTexCount++;
            };
            img.src = `/assets/boards/${boardId}/${t.file}`;
          }
        }

        this.boardCache.set(boardId, entry);
        this.activeBoard = entry;
        this.activeBoardId = boardId;
        this.loadingBoardId = null;
        this.resetCamera();
      } catch (e) {
        console.warn("Board 3D load error:", boardId, e);
        this.loadingBoardId = null;
      }
    }

    _preloadCoreGlbs() {
      this._getGlb("/assets/models/characters/bowser/bowser.glb");
      this._getGlb("/assets/models/items/star/star-shine.glb");
      this._getGlb("/assets/models/items/dice/dice.glb");
      this._getGlb("/assets/models/items/dice-red/dice-red.glb");
      for (const rel of FALLBACK_HERO_GLBS) {
        this._getGlb(`/assets/models/${rel}`);
      }
    }

    _getGlb(url) {
      if (!this.gp3d || !url) return null;
      const hit = this.glbCache.get(url);
      if (hit) return hit;
      if (!this.glbLoading.has(url)) {
        this.glbLoading.add(url);
        this.gp3d.load(url).then((model) => {
          this.glbCache.set(url, model);
          this.glbLoading.delete(url);
          this.glbReadyCount = this.glbCache.size;
        }).catch((err) => {
          this.glbLoading.delete(url);
          console.warn("GLB load failed:", url, err);
        });
      }
      return null;
    }

    _getPortraitImg(name) {
      const url = portraitUrlForName(name);
      let img = this.portraits.get(url);
      if (!img) {
        img = new Image();
        img.src = url;
        this.portraits.set(url, img);
      }
      return img;
    }

    setState(s) {
      this.state = s;
      if (s && s.board_asset_id) {
        this.loadBoard(s.board_asset_id);
      }
      if (s && s.heroes && this.gp3d) {
        s.heroes.forEach((h, i) => {
          if (h && h.name) this._getGlb(charGlbUrlForName(h.name, i));
        });
      }
      if (s && s.telemetry) {
        this.setTelemetry(s.telemetry);
      }
    }

    setTelemetry(t) {
      if (!t) return;
      const prevMode = this.telemetry ? this.telemetry.game_mode : "board";
      this.telemetry = t;

      // Auto-switch into Minigame POV when BTL1 enters a live minigame, and return cleanly afterward!
      if (t.game_mode === "minigame" && prevMode !== "minigame") {
        this._preMgCam = this.camMode;
        this.setCameraMode("minigame");
      } else if (t.game_mode !== "minigame" && prevMode === "minigame" && this.camMode === "minigame") {
        this.setCameraMode(this._preMgCam || "overhead");
      }

      // Detect dice hit bursts for spark particles + floating rolled number!
      const nowSec = performance.now() * 0.001;
      (t.players || []).forEach((p, i) => {
        const a = this.animHeroes[i];
        if (!a) return;
        if (p.action === "dice_hit" && a.act !== "dice_hit") {
          a.hitBurst = 1.0;
          a.floatNum = p.dice_val || p.spaces_left || 0;
          a.floatTimer = 1.8;
          this._spawnSparks(p.pos[0], p.pos[1] + 210, p.pos[2], HERO_CSS[i]);
        }
        if (p.action !== a.act) a.actStart = nowSec;
        a.act = p.action;
        a.diceVal = p.dice_val || 0;
        a.stepsLeft = p.spaces_left || 0;
        a.scale = p.scale || 1.0;
        a.mega = !!p.mega;
        a.mini = !!p.mini;
        a.suit = !!p.suit;
        a.alive = p.alive !== false;
      });
      if (t.bowser) {
        const b = this.animBowser;
        if (t.bowser.action === "dice_hit" && b.act !== "dice_hit") {
          b.hitBurst = 1.0;
          b.floatNum = t.bowser.dice_val || t.bowser.steps_left || 0;
          b.floatTimer = 2.0;
          this._spawnSparks(t.bowser.pos[0], t.bowser.pos[1] + 280, t.bowser.pos[2], "#ff6e2a");
        }
        if (t.bowser.action !== b.act) b.actStart = nowSec;
        b.act = t.bowser.action;
        b.diceVal = t.bowser.dice_val || 0;
        b.stepsLeft = t.bowser.steps_left || 0;
        b.attacking = !!t.bowser.attacking;
        if (t.bowser.aim) b.aim = t.bowser.aim;
      }
    }

    _spawnSparks(x, y, z, color) {
      for (let i = 0; i < 16; i++) {
        const a = (i / 16) * Math.PI * 2 + Math.random() * 0.3;
        const spd = 120 + Math.random() * 200;
        this.sparks.push({
          x, y, z,
          vx: Math.cos(a) * spd,
          vy: 120 + Math.random() * 190,
          vz: Math.sin(a) * spd,
          life: 0.75 + Math.random() * 0.35,
          maxLife: 1.0,
          color: i % 2 ? "#fff4b8" : color,
        });
      }
    }

    // -----------------------------------------------------------------------
    // 60fps Update + Render Loop
    // -----------------------------------------------------------------------
    _tick(now) {
      const dt = Math.min(0.05, Math.max(0.001, (now - this.lastFrameTime) / 1000));
      this.lastFrameTime = now;
      this.fpsSmooth = this.fpsSmooth * 0.92 + (1 / dt) * 0.08;
      const tSec = now * 0.001;

      this._updateEntities(dt, tSec);
      this._updateCamera(dt, tSec);

      if (this.webglOk && this.gl) {
        this._renderWebGL(tSec);
      }
      this._renderHUD(tSec);
    }

    _updateEntities(dt, tSec) {
      const tele = this.telemetry;
      const lerp = 1 - Math.exp(-14 * dt);

      if (tele && tele.players) {
        for (let i = 0; i < 4; i++) {
          const tp = tele.players[i];
          const a = this.animHeroes[i];
          if (!tp) continue;
          if (!a.init) {
            a.x = tp.pos[0]; a.y = tp.pos[1]; a.z = tp.pos[2]; a.yaw = tp.yaw; a.speed = 0; a.init = true;
          } else {
            const ox = a.x, oz = a.z;
            a.x += (tp.pos[0] - a.x) * lerp;
            a.y += (tp.pos[1] - a.y) * lerp;
            a.z += (tp.pos[2] - a.z) * lerp;
            const instSpd = Math.hypot(a.x - ox, a.z - oz) / dt;
            a.speed = a.speed * 0.75 + instSpd * 0.25;
            const dyaw = ((tp.yaw - a.yaw + 540) % 360) - 180;
            a.yaw += dyaw * lerp;
          }
          a.vy = tp.vel_y || 0;
          if (a.hitBurst > 0) a.hitBurst = Math.max(0, a.hitBurst - dt * 2.2);
          if (a.floatTimer > 0) a.floatTimer = Math.max(0, a.floatTimer - dt);
        }
      }
      if (tele && tele.bowser) {
        const tb = tele.bowser, b = this.animBowser;
        if (!b.init) {
          b.x = tb.pos[0]; b.y = tb.pos[1]; b.z = tb.pos[2]; b.yaw = tb.yaw; b.speed = 0; b.init = true;
        } else {
          const ox = b.x, oz = b.z;
          b.x += (tb.pos[0] - b.x) * lerp;
          b.y += (tb.pos[1] - b.y) * lerp;
          b.z += (tb.pos[2] - b.z) * lerp;
          const instSpd = Math.hypot(b.x - ox, b.z - oz) / dt;
          b.speed = b.speed * 0.75 + instSpd * 0.25;
          const dyaw = ((tb.yaw - b.yaw + 540) % 360) - 180;
          b.yaw += dyaw * lerp;
        }
        if (b.hitBurst > 0) b.hitBurst = Math.max(0, b.hitBurst - dt * 2.2);
        if (b.floatTimer > 0) b.floatTimer = Math.max(0, b.floatTimer - dt);
      }

      // Update dice-hit spark particles
      for (let i = this.sparks.length - 1; i >= 0; i--) {
        const p = this.sparks[i];
        p.life -= dt;
        if (p.life <= 0) { this.sparks.splice(i, 1); continue; }
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.z += p.vz * dt;
        p.vy -= 480 * dt;
      }
    }

    _updateCamera(dt, tSec) {
      const b = (this.activeBoard && this.activeBoard.meta.bounds) || { center: [0, 0, 0], radius: 2600 };
      const tele = this.telemetry;
      let goalEye, goalTarget, goalFov = 38;

      if (this.camMode === "minigame") {
        // Bowser's 3D Perspective Arena View!
        const bp = this.animBowser;
        const yawRad = (bp.yaw || 0) * Math.PI / 180;
        goalTarget = [Math.sin(yawRad) * 260, 40, -140];
        goalEye = [Math.sin(yawRad) * -120, 460, 920];
        goalFov = 46;
      } else if (this.camMode === "follow" && tele) {
        const ap = tele.active_player;
        const focus = (ap >= 0 && ap < 4) ? this.animHeroes[ap] : this.animBowser;
        goalTarget = [focus.x, focus.y + 70, focus.z];
        const d = Math.max(950, Math.min(2600, this.orbit.dist * 0.42));
        goalEye = [
          focus.x + Math.sin(this.orbit.yaw) * d * 0.72,
          focus.y + d * 0.78,
          focus.z + Math.cos(this.orbit.yaw) * d * 0.72,
        ];
        goalFov = 38;
      } else if (this.camMode === "bowser") {
        const bw = this.animBowser;
        const rad = (bw.yaw || 0) * Math.PI / 180;
        goalTarget = [bw.x, bw.y + 85, bw.z];
        const d = Math.max(1050, Math.min(2800, this.orbit.dist * 0.44));
        goalEye = [
          bw.x - Math.sin(rad) * d * 0.68,
          bw.y + d * 0.72,
          bw.z - Math.cos(rad) * d * 0.68 + 260,
        ];
        goalFov = 40;
      } else if (this.camMode === "overhead") {
        const cx = b.center[0] + this.orbit.panX;
        const cy = b.center[1];
        const cz = b.center[2] + this.orbit.panZ;
        const d = this.orbit.dist;
        const pitch = Math.max(0.85, Math.min(1.48, this.orbit.pitch));
        goalTarget = [cx, cy, cz];
        goalEye = [
          cx + Math.sin(this.orbit.yaw) * Math.cos(pitch) * d,
          cy + Math.sin(pitch) * d,
          cz + Math.cos(this.orbit.yaw) * Math.cos(pitch) * d,
        ];
        goalFov = 36;
      } else {
        // Free Orbit
        const cx = b.center[0] + this.orbit.panX;
        const cy = b.center[1];
        const cz = b.center[2] + this.orbit.panZ;
        const d = this.orbit.dist;
        const pitch = this.orbit.pitch;
        goalTarget = [cx, cy, cz];
        goalEye = [
          cx + Math.sin(this.orbit.yaw) * Math.cos(pitch) * d,
          cy + Math.sin(pitch) * d,
          cz + Math.cos(this.orbit.yaw) * Math.cos(pitch) * d,
        ];
        goalFov = 40;
      }

      const k = 1 - Math.exp(-9 * dt);
      for (let i = 0; i < 3; i++) {
        this.curEye[i] += (goalEye[i] - this.curEye[i]) * k;
        this.curTarget[i] += (goalTarget[i] - this.curTarget[i]) * k;
      }
      this.curFov += (goalFov - this.curFov) * k;
    }

    _drawPrim(prim, modelMtx, rgba, emissive = 0.25, tex = null) {
      const gl = this.gl;
      gl.uniformMatrix4fv(this._pLoc.uModel, false, modelMtx);
      gl.uniform4f(this._pLoc.uColor, rgba[0], rgba[1], rgba[2], rgba[3]);
      gl.uniform1f(this._pLoc.uEmissive, emissive);
      if (tex) {
        gl.activeTexture(gl.TEXTURE0);
        gl.bindTexture(gl.TEXTURE_2D, tex);
        gl.uniform1i(this._pLoc.uHasTex, 1);
      } else {
        gl.uniform1i(this._pLoc.uHasTex, 0);
      }
      gl.bindVertexArray(prim.vao);
      gl.drawElements(gl.TRIANGLES, prim.count, gl.UNSIGNED_SHORT, 0);
    }

    _renderWebGL(tSec) {
      const gl = this.gl;
      const w = this.glCanvas.width, h = this.glCanvas.height;
      gl.viewport(0, 0, w, h);
      gl.enable(gl.DEPTH_TEST);
      gl.depthFunc(gl.LEQUAL);
      gl.enable(gl.BLEND);
      gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);

      if (this.camMode === "minigame") {
        gl.clearColor(0.11, 0.03, 0.06, 1.0);
      } else {
        gl.clearColor(0.06, 0.04, 0.11, 1.0);
      }
      gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);

      const aspect = w / Math.max(1, h);
      const proj = mat4Perspective(this.curFov * Math.PI / 180, aspect, 40, 80000);
      const view = mat4LookAt(this.curEye, this.curTarget, [0, 1, 0]);
      const vp = mat4Mul(proj, view);
      this.lastVP = vp;

      if (this.camMode === "minigame") {
        this._renderMinigameArena(vp, tSec);
        return;
      }

      // 1. Render REAL extracted 3D Board Geometry + GX Textures!
      if (this.activeBoard && this.activeBoard.gpu) {
        const ab = this.activeBoard;
        const isPic = ab.meta.mode === "pic3d";
        const hideSky = this.camMode === "overhead";
        gl.useProgram(this.boardProg);
        if (!this._bLoc) {
          this._bLoc = {
            uVP: gl.getUniformLocation(this.boardProg, "uVP"),
            uTex: gl.getUniformLocation(this.boardProg, "uTex"),
            uHasTex: gl.getUniformLocation(this.boardProg, "uHasTex"),
            uMatColor: gl.getUniformLocation(this.boardProg, "uMatColor"),
            uAlpha: gl.getUniformLocation(this.boardProg, "uAlpha"),
            uLightMix: gl.getUniformLocation(this.boardProg, "uLightMix"),
          };
        }
        gl.uniformMatrix4fv(this._bLoc.uVP, false, vp);
        gl.uniform1i(this._bLoc.uTex, 0);
        gl.uniform1f(this._bLoc.uLightMix, isPic ? 0.08 : 0.82);
        gl.bindVertexArray(ab.gpu.vao);

        const drawSubmesh = (sm) => {
          if (hideSky && sm.isSky) return;
          if (sm.nocull) gl.disable(gl.CULL_FACE);
          else { gl.enable(gl.CULL_FACE); gl.cullFace(gl.BACK); }
          const tex = sm.texture >= 0 ? ab.textures.get(sm.texture) : null;
          if (tex) {
            gl.activeTexture(gl.TEXTURE0);
            gl.bindTexture(gl.TEXTURE_2D, tex);
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, sm.wrapS ? gl.REPEAT : gl.CLAMP_TO_EDGE);
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, sm.wrapT ? gl.REPEAT : gl.CLAMP_TO_EDGE);
            gl.uniform1i(this._bLoc.uHasTex, 1);
          } else {
            gl.uniform1i(this._bLoc.uHasTex, 0);
          }
          const c = sm.color || [1, 1, 1];
          gl.uniform3f(this._bLoc.uMatColor, c[0], c[1], c[2]);
          gl.uniform1f(this._bLoc.uAlpha, sm.alpha ?? 1.0);
          gl.drawElements(gl.TRIANGLES, sm.indexCount, gl.UNSIGNED_INT, sm.indexOffset * 4);
        };

        // Pass 1: Opaque board terrain & structures
        gl.depthMask(true);
        for (const sm of ab.meta.submeshes) {
          if (!sm.translucent) drawSubmesh(sm);
        }
        // Pass 2: Translucent water / windows / shadows
        gl.depthMask(false);
        for (const sm of ab.meta.submeshes) {
          if (sm.translucent) drawSubmesh(sm);
        }
        gl.depthMask(true);
      }

      // 2. Render Live 3D Gameplay Entities (Spaces, Traps, Star, Heroes, Dice Blocks, Bowser)
      gl.useProgram(this.primProg);
      if (!this._pLoc) {
        this._pLoc = {
          uVP: gl.getUniformLocation(this.primProg, "uVP"),
          uModel: gl.getUniformLocation(this.primProg, "uModel"),
          uColor: gl.getUniformLocation(this.primProg, "uColor"),
          uEmissive: gl.getUniformLocation(this.primProg, "uEmissive"),
          uTex: gl.getUniformLocation(this.primProg, "uTex"),
          uHasTex: gl.getUniformLocation(this.primProg, "uHasTex"),
        };
      }
      gl.uniformMatrix4fv(this._pLoc.uVP, false, vp);
      gl.disable(gl.CULL_FACE);

      const s = this.state;
      const spaces = (s && s.spaces && s.spaces.length)
        ? s.spaces
        : (this.activeBoard ? this.activeBoard.meta.spaces : []);
      const targetSet = new Set(this.targetIds);
      const reachSet = new Set((s && s.bowser && s.bowser.reachable) || []);
      const trapSet = new Set((s && s.traps || []).map(t => t.space));
      const pulse = 0.5 + 0.5 * Math.sin(tSec * 6.0);

      // 2a. 3D Board Spaces
      for (const sp of spaces) {
        if (sp.dead) continue;
        const small = SMALL_TYPES.has(sp.type);
        if (small && !targetSet.has(sp.id)) continue;
        const y = (sp.y || 0) + 12;
        const rad = targetSet.has(sp.id) ? 74 : 56;
        const rgb = SPACE_RGB[sp.type] || [0.6, 0.58, 0.65];
        this._drawPrim(this.prims.disc, mat4TRS(sp.x, y, sp.z, 0, 0, 0, rad, 10, rad), [rgb[0], rgb[1], rgb[2], 0.88], 0.35);

        if (reachSet.has(sp.id) && !this.targetIds.length) {
          this._drawPrim(this.prims.ring, mat4TRS(sp.x, y + 12, sp.z, 0, 0, 0, 82, 1, 82), [1.0, 0.62, 0.18, 0.65], 0.8);
        }
        if (targetSet.has(sp.id)) {
          const isSel = sp.id === this.selectedTargetId;
          const rr = isSel ? 105 + pulse * 18 : 88;
          const col = isSel ? [0.36, 0.92, 1.0, 0.96] : [0.98, 0.82, 0.25, 0.85];
          this._drawPrim(this.prims.ring, mat4TRS(sp.x, y + 18, sp.z, 0, tSec * (isSel ? 2.8 : 1.0), 0, rr, 1, rr), col, 0.95);
        }
        if (trapSet.has(sp.id)) {
          // SECRET Glowing Bowser Trap Ring (Crimson/Purple pulsing halo!)
          this._drawPrim(this.prims.ring, mat4TRS(sp.x, y + 22, sp.z, 0, -tSec * 2.4, 0, 92 + pulse * 12, 1, 92 + pulse * 12), [0.95, 0.16, 0.32, 0.92], 0.95);
        }
      }

      // 2b. Ground Auras + Procedural Fallbacks (replaced seamlessly once GLBs load!)
      const tele = this.telemetry;
      const heroes = (s && s.heroes) || [];
      const starGlb = this._getGlb("/assets/models/items/star/star-shine.glb");
      const diceGlb = this._getGlb("/assets/models/items/dice/dice.glb");
      const diceRedGlb = this._getGlb("/assets/models/items/dice-red/dice-red.glb");
      const bowserGlb = this._getGlb("/assets/models/characters/bowser/bowser.glb");

      if (tele && tele.star && tele.star.visible) {
        const sp = tele.star.pos;
        const bob = Math.sin(tSec * 3.5) * 24;
        this._drawPrim(this.prims.ring, mat4TRS(sp[0], sp[1] - 90, sp[2], 0, tSec, 0, 118 + pulse * 16, 1, 118 + pulse * 16), [1.0, 0.90, 0.35, 0.8], 0.95);
        if (!starGlb) {
          this._drawPrim(this.prims.star, mat4TRS(sp[0], sp[1] + 55 + bob, sp[2], 0, tSec * 2.1, 0, 108, 108, 108), [1.0, 0.86, 0.20, 1.0], 0.65);
        }
      }

      const heroGlbs = [null, null, null, null];
      for (let i = 0; i < 4; i++) {
        const a = this.animHeroes[i];
        if (!a.init) continue;
        const c = HERO_COLORS[i];
        const hName = (heroes[i] && heroes[i].name) || "";
        const m = this._getGlb(charGlbUrlForName(hName, i));
        heroGlbs[i] = m;
        // Ground aura ring
        this._drawPrim(this.prims.ring, mat4TRS(a.x, a.y + 18, a.z, 0, 0, 0, 74, 1, 74), [c[0], c[1], c[2], 0.82], 0.85);
        if (!m) {
          const walkBob = a.act === "walking" ? Math.abs(Math.sin(tSec * 15 + i)) * 18 : Math.sin(tSec * 2.6 + i) * 4;
          const yawRad = (a.yaw || 0) * Math.PI / 180;
          this._drawPrim(this.prims.pawn, mat4TRS(a.x, a.y + 16 + walkBob, a.z, 0, yawRad, 0, 62, 68, 62), [c[0], c[1], c[2], 0.96], 0.22);
        }
        if (!diceGlb && (a.act === "dice_spinning" || a.hitBurst > 0.05)) {
          const dieY = a.y + 235 + Math.sin(tSec * 6.5) * 14 + (a.hitBurst * 65);
          const scl = 58 * (1.0 + a.hitBurst * 0.45);
          const rotSpd = a.act === "dice_spinning" ? 5.2 : 1.2;
          this._drawPrim(
            this.prims.cube,
            mat4TRS(a.x, dieY, a.z, tSec * rotSpd * 0.7, tSec * rotSpd, tSec * 0.9, scl, scl, scl),
            [1.0, 0.95, 0.82, Math.min(1.0, a.act === "dice_spinning" ? 1.0 : a.hitBurst * 1.4)],
            0.35,
            this.diceTex
          );
        }
      }

      const bw = this.animBowser;
      if (bw.init) {
        this._drawPrim(this.prims.ring, mat4TRS(bw.x, bw.y + 20, bw.z, 0, -tSec * 1.6, 0, 125 + pulse * 14, 1, 125 + pulse * 14), [1.0, 0.78, 0.22, 0.92], 0.9);
        if (!bowserGlb) {
          const bwBob = bw.act === "walking" ? Math.abs(Math.sin(tSec * 12)) * 22 : Math.sin(tSec * 2.0) * 5;
          const yawRad = (bw.yaw || 0) * Math.PI / 180;
          this._drawPrim(this.prims.pawn, mat4TRS(bw.x, bw.y + 18 + bwBob, bw.z, 0, yawRad, 0, 92, 102, 92), [0.88, 0.16, 0.22, 0.98], 0.28);
        }
        if (!diceRedGlb && (bw.act === "dice_spinning" || bw.hitBurst > 0.05)) {
          const nDice = Math.max(1, Math.min(4, (s && s.bowser && s.bowser.dice_count) || 2));
          for (let d = 0; d < nDice; d++) {
            const dx = (d - (nDice - 1) * 0.5) * 125;
            const dy = bw.y + 305 + Math.sin(tSec * 6 + d) * 15 + bw.hitBurst * 60;
            this._drawPrim(
              this.prims.cube,
              mat4TRS(bw.x + dx, dy, bw.z, tSec * 3.8 + d, tSec * 5.1, 0, 52, 52, 52),
              [1.0, 0.48, 0.25, 1.0], 0.4, this.diceTex
            );
          }
        }
      }

      // 3. Render REAL Animated Nintendo 3D GLB Models (Heroes, Board Bowser, Star + Rays, Dice Blocks!)
      if (this.gp3d) {
        this.gp3d.begin(vp);

        // 3a. 4 Animated Skeletal Hero Models + Real 3D Dice Blocks
        for (let i = 0; i < 4; i++) {
          const a = this.animHeroes[i];
          if (!a.init) continue;
          const m = heroGlbs[i];
          const yawRad = (a.yaw || 0) * Math.PI / 180;
          const scl = 1.15 * (a.mega ? 1.8 : a.mini ? 0.58 : (a.scale || 1.0));
          if (m) {
            const hc = heroClipForAction(a.act, a.speed, false);
            const clipTime = hc.loop ? (tSec + i * 0.37) : Math.max(0, tSec - a.actStart);
            this.gp3d.draw(m, {
              pos: [a.x, a.y + 18, a.z],
              yaw: yawRad,
              scale: scl,
              clip: hc.clip,
              time: clipTime,
              loop: hc.loop,
            });
          }
          if (diceGlb && (a.act === "dice_spinning" || a.hitBurst > 0.05)) {
            const dieY = a.y + 255 + Math.sin(tSec * 6.5) * 14 + (a.hitBurst * 70);
            const dieScl = 1.08 * (1.0 + a.hitBurst * 0.42);
            const faceNum = (a.act === "dice_spinning")
              ? String(1 + (Math.floor(tSec * 14 + i * 3) % 10))
              : String(Math.max(1, Math.min(10, a.diceVal || a.floatNum || 1)));
            const faceCamYaw = Math.atan2(this.curEye[0] - a.x, this.curEye[2] - a.z);
            this.gp3d.draw(diceGlb, {
              pos: [a.x, dieY, a.z],
              yaw: a.act === "dice_spinning" ? tSec * 4.8 : faceCamYaw,
              scale: dieScl,
              face: faceNum,
              alpha: Math.min(1.0, a.act === "dice_spinning" ? 1.0 : a.hitBurst * 1.4),
            });
          }
        }

        // 3b. Real Animated Board Bowser + Bowser's Red 3D Dice Blocks
        if (bw.init) {
          const yawRad = (bw.yaw || 0) * Math.PI / 180;
          if (bowserGlb) {
            const bc = bowserClipForAction(bw.act, bw.speed, bw.attacking, false);
            const clipTime = bc.loop ? tSec : Math.max(0, tSec - bw.actStart);
            this.gp3d.draw(bowserGlb, {
              pos: [bw.x, bw.y + 20, bw.z],
              yaw: yawRad,
              scale: 1.05,
              clip: bc.clip,
              time: clipTime,
              loop: bc.loop,
            });
          }
          if (diceRedGlb && (bw.act === "dice_spinning" || bw.hitBurst > 0.05)) {
            const nDice = Math.max(1, Math.min(4, (s && s.bowser && s.bowser.dice_count) || 2));
            const diceArr = (s && s.bowser && s.bowser.dice) || [];
            for (let d = 0; d < nDice; d++) {
              const dx = (d - (nDice - 1) * 0.5) * 135;
              const dy = bw.y + 325 + Math.sin(tSec * 6 + d) * 15 + bw.hitBurst * 65;
              const faceNum = (bw.act === "dice_spinning")
                ? String(1 + (Math.floor(tSec * 15 + d * 3) % 10))
                : String(Math.max(1, Math.min(10, diceArr[d] || bw.diceVal || 5)));
              const faceCamYaw = Math.atan2(this.curEye[0] - (bw.x + dx), this.curEye[2] - bw.z);
              this.gp3d.draw(diceRedGlb, {
                pos: [bw.x + dx, dy, bw.z],
                yaw: bw.act === "dice_spinning" ? tSec * 5.0 + d : faceCamYaw,
                scale: 1.05 * (1.0 + bw.hitBurst * 0.35),
                face: faceNum,
                alpha: Math.min(1.0, bw.act === "dice_spinning" ? 1.0 : bw.hitBurst * 1.4),
              });
            }
          }
        }

        // 3c. Real Rotating 3D Star with Translucent Turning Light Rays
        if (starGlb && tele && tele.star && tele.star.visible) {
          const sp = tele.star.pos;
          const bob = Math.sin(tSec * 3.5) * 24;
          this.gp3d.draw(starGlb, {
            pos: [sp[0], sp[1] + 95 + bob, sp[2]],
            yaw: tSec * 1.9,
            scale: 1.12,
            clip: "shine",
            time: tSec,
            loop: true,
          });
        }

        this.gp3d.end();
      }
    }

    _renderMinigameArena(vp, tSec) {
      const gl = this.gl;
      gl.useProgram(this.primProg);
      if (!this._pLoc) {
        this._pLoc = {
          uVP: gl.getUniformLocation(this.primProg, "uVP"),
          uModel: gl.getUniformLocation(this.primProg, "uModel"),
          uColor: gl.getUniformLocation(this.primProg, "uColor"),
          uEmissive: gl.getUniformLocation(this.primProg, "uEmissive"),
          uTex: gl.getUniformLocation(this.primProg, "uTex"),
          uHasTex: gl.getUniformLocation(this.primProg, "uHasTex"),
        };
      }
      gl.uniformMatrix4fv(this._pLoc.uVP, false, vp);
      gl.disable(gl.CULL_FACE);

      const tele = this.telemetry;
      const rad = (tele && tele.mg_arena && tele.mg_arena.radius) || 780;
      const pulse = 0.5 + 0.5 * Math.sin(tSec * 5.0);

      // Volcanic Bowser Arena floor + glowing lava border ring
      this._drawPrim(this.prims.disc, mat4TRS(0, -16, 0, 0, 0, 0, rad, 16, rad), [0.22, 0.11, 0.28, 1.0], 0.25);
      this._drawPrim(this.prims.ring, mat4TRS(0, 6, 0, 0, tSec * 0.4, 0, rad + 40, 1, rad + 40), [1.0, 0.34, 0.14, 0.92], 0.9);
      this._drawPrim(this.prims.ring, mat4TRS(0, 6, 0, 0, -tSec * 0.25, 0, rad * 0.52, 1, rad * 0.52), [0.95, 0.72, 0.24, 0.45], 0.8);

      // Bowser's 3D Aim Cone (Bowser-POV perspective!)
      const bw = this.animBowser;
      const yawRad = (bw.yaw || 0) * Math.PI / 180 + Math.PI;
      const bowserGlb = this._getGlb("/assets/models/characters/bowser/bowser.glb");
      if (!bowserGlb) {
        this._drawPrim(this.prims.pawn, mat4TRS(bw.x, bw.y, bw.z, 0, yawRad, 0, 95, 105, 95), [0.92, 0.18, 0.22, 1.0], 0.35);
      }
      this._drawPrim(this.prims.cone, mat4TRS(bw.x, bw.y + 12, bw.z, 0, yawRad, 0, 420, 1, 860), [1.0, 0.44, 0.12, 0.30 + pulse * 0.12], 0.95);

      // 4 Live Heroes dodging inside the arena
      const players = (tele && tele.players) || [];
      const heroes = (this.state && this.state.heroes) || [];
      const heroGlbs = [null, null, null, null];
      for (let i = 0; i < 4; i++) {
        const a = this.animHeroes[i];
        const alive = players[i] ? players[i].alive !== false : true;
        const c = alive ? HERO_COLORS[i] : [0.45, 0.42, 0.5];
        const hName = (heroes[i] && heroes[i].name) || "";
        const m = this._getGlb(charGlbUrlForName(hName, i));
        heroGlbs[i] = m;
        if (!m) {
          this._drawPrim(this.prims.pawn, mat4TRS(a.x, a.y + 4, a.z, 0, 0, 0, 56, alive ? 64 : 18, 56), [c[0], c[1], c[2], alive ? 0.98 : 0.45], 0.3);
        }
        if (alive) {
          this._drawPrim(this.prims.ring, mat4TRS(a.x, a.y + 8, a.z, 0, 0, 0, 74, 1, 74), [c[0], c[1], c[2], 0.8], 0.9);
        }
      }

      // Dynamic 3D hazards / projectiles
      for (const h of ((tele && tele.hotspots) || [])) {
        if (h.kind !== "hazard" && h.kind !== "target") continue;
        this._drawPrim(this.prims.cube, mat4TRS(h.pos[0], h.pos[1] + 35, h.pos[2], tSec * 3, tSec * 4, 0, 46, 46, 46), [1.0, 0.65, 0.15, 0.95], 0.8);
      }

      // Real Animated 3D GLB Bowser & Heroes inside the Minigame POV Arena!
      if (this.gp3d) {
        this.gp3d.begin(vp);
        if (bowserGlb) {
          const bc = bowserClipForAction(bw.act, bw.speed, bw.attacking, true);
          this.gp3d.draw(bowserGlb, {
            pos: [bw.x, bw.y, bw.z],
            yaw: yawRad,
            scale: 1.05,
            clip: bc.clip,
            time: bc.loop ? tSec : Math.max(0, tSec - bw.actStart),
            loop: bc.loop,
          });
        }
        for (let i = 0; i < 4; i++) {
          const m = heroGlbs[i];
          if (!m) continue;
          const a = this.animHeroes[i];
          const alive = players[i] ? players[i].alive !== false : true;
          const hc = heroClipForAction(alive ? a.act : "out", alive ? a.speed : 0, true);
          this.gp3d.draw(m, {
            pos: [a.x, a.y + 4, a.z],
            yaw: (a.yaw || 0) * Math.PI / 180,
            scale: 1.05,
            clip: hc.clip,
            time: hc.loop ? (tSec + i * 0.3) : Math.max(0, tSec - a.actStart),
            loop: hc.loop,
            alpha: alive ? 1.0 : 0.48,
            tint: alive ? [1, 1, 1] : [0.65, 0.6, 0.72],
          });
        }
        this.gp3d.end();
      }
    }

    // -----------------------------------------------------------------------
    // Crisp Synchronized 2D HUD Overlay (Portraits, Dice Numbers, Traps, Status)
    // -----------------------------------------------------------------------
    _renderHUD(tSec) {
      const ctx = this.hud;
      if (!ctx) return;
      const w = this.hudCanvas.width, h = this.hudCanvas.height;
      const dpr = Math.min(window.devicePixelRatio || 1, 2);
      ctx.clearRect(0, 0, w, h);

      const s = this.state;
      const vp = this.lastVP;

      // Draw spark particles from dice hits
      for (const sp of this.sparks) {
        const p = projectToScreen(vp, sp.x, sp.y, sp.z, w, h);
        if (!p || !p.visible) continue;
        ctx.save();
        ctx.globalAlpha = Math.max(0, sp.life);
        ctx.fillStyle = sp.color;
        ctx.beginPath();
        ctx.arc(p.x, p.y, 4.5 * dpr, 0, Math.PI * 2);
        ctx.fill();
        ctx.restore();
      }

      if (!this.webglOk) return;

      // Space numbers for targetable spaces (and traps / toll kid / hidden block)
      if (s && s.spaces && this.camMode !== "minigame") {
        const byId = {};
        s.spaces.forEach(sp => { byId[sp.id] = sp; });

        // Trap badges
        (s.traps || []).forEach(tr => {
          const sp = byId[tr.space];
          if (!sp) return;
          const p = projectToScreen(vp, sp.x, (sp.y || 0) + 65, sp.z, w, h);
          if (!p || !p.visible) return;
          this._pill(ctx, p.x, p.y, tr.type ? "ITEM TRAP" : "COIN TRAP", "#c81e2b", "#fff4df", dpr);
        });
        if (s.thwomp_space && byId[s.thwomp_space]) {
          const sp = byId[s.thwomp_space];
          const p = projectToScreen(vp, sp.x, (sp.y || 0) + 75, sp.z, w, h);
          if (p && p.visible) this._pill(ctx, p.x, p.y, "TOLL KID", "#5a4e70", "#fff4df", dpr);
        }
        if (s.block_space && byId[s.block_space]) {
          const sp = byId[s.block_space];
          const p = projectToScreen(vp, sp.x, (sp.y || 0) + 75, sp.z, w, h);
          if (p && p.visible) this._pill(ctx, p.x, p.y, "HIDDEN BLOCK", "#7a30c8", "#fff4df", dpr);
        }
        // Highlight selected target space number
        if (this.targetIds.length && this.selectedTargetId && byId[this.selectedTargetId]) {
          const sp = byId[this.selectedTargetId];
          const p = projectToScreen(vp, sp.x, (sp.y || 0) + 90, sp.z, w, h);
          if (p && p.visible) {
            const lbl = this.spaceLabels[sp.id] !== undefined ? `#${this.spaceLabels[sp.id]}` : `#${sp.id}`;
            this._pill(ctx, p.x, p.y, `TARGET ${lbl}`, "#18739e", "#ffffff", dpr);
          }
        }
      }

      // Hero Real SGI Portrait Badges + Floating Rolled Dice Numbers + Steps Left!
      const heroes = (s && s.heroes) || [];
      for (let i = 0; i < 4; i++) {
        const a = this.animHeroes[i];
        if (!a.init) continue;
        const hInfo = heroes[i] || { name: `Hero ${i + 1}`, stars: 0, coins: 0 };
        const p = projectToScreen(vp, a.x, a.y + 235, a.z, w, h);
        if (p && p.visible) {
          const r = 19 * dpr;
          ctx.save();
          // Outer colored halo ring
          ctx.beginPath();
          ctx.arc(p.x, p.y, r + 3 * dpr, 0, Math.PI * 2);
          ctx.fillStyle = "#12060f";
          ctx.fill();
          ctx.lineWidth = 3 * dpr;
          ctx.strokeStyle = HERO_CSS[i];
          ctx.stroke();

          // Real extracted SGI portrait image clipped in circle!
          const img = this._getPortraitImg(hInfo.name);
          if (img && img.complete && img.naturalWidth > 0) {
            ctx.beginPath();
            ctx.arc(p.x, p.y, r, 0, Math.PI * 2);
            ctx.clip();
            ctx.drawImage(img, p.x - r, p.y - r, r * 2, r * 2);
          } else {
            ctx.fillStyle = HERO_CSS[i];
            ctx.font = `900 ${12 * dpr}px 'Trebuchet MS', sans-serif`;
            ctx.textAlign = "center";
            ctx.textBaseline = "middle";
            ctx.fillText(`P${i + 1}`, p.x, p.y);
          }
          ctx.restore();

          // Live remaining steps badge while walking!
          if (a.stepsLeft > 0) {
            this._pill(ctx, p.x, p.y - 30 * dpr, `${a.stepsLeft}`, "#f7c948", "#12060f", dpr * 1.15);
          }
          // Floating rolled dice number burst!
          if (a.floatTimer > 0 && a.floatNum > 0) {
            const lift = (1.8 - a.floatTimer) * 38 * dpr;
            ctx.save();
            ctx.globalAlpha = Math.min(1, a.floatTimer * 1.4);
            ctx.font = `900 ${28 * dpr}px 'Trebuchet MS', sans-serif`;
            ctx.textAlign = "center";
            ctx.lineWidth = 5 * dpr;
            ctx.strokeStyle = "#12060f";
            ctx.strokeText(`${a.floatNum}!`, p.x, p.y - 42 * dpr - lift);
            ctx.fillStyle = "#ffe047";
            ctx.fillText(`${a.floatNum}!`, p.x, p.y - 42 * dpr - lift);
            ctx.restore();
          }
        }
      }

      // Bowser Emblem Badge
      const bw = this.animBowser;
      if (bw.init) {
        const bp = projectToScreen(vp, bw.x, bw.y + 305, bw.z, w, h);
        if (bp && bp.visible) {
          const r = 23 * dpr;
          ctx.save();
          ctx.beginPath();
          ctx.arc(bp.x, bp.y, r + 3 * dpr, 0, Math.PI * 2);
          ctx.fillStyle = "#12060f";
          ctx.fill();
          ctx.lineWidth = 3 * dpr;
          ctx.strokeStyle = "#f7c948";
          ctx.stroke();
          if (this.bowserPortrait && this.bowserPortrait.complete && this.bowserPortrait.naturalWidth > 0) {
            ctx.beginPath();
            ctx.arc(bp.x, bp.y, r, 0, Math.PI * 2);
            ctx.clip();
            ctx.drawImage(this.bowserPortrait, bp.x - r, bp.y - r, r * 2, r * 2);
          }
          ctx.restore();
          if (bw.stepsLeft > 0) {
            this._pill(ctx, bp.x, bp.y - 34 * dpr, `${bw.stepsLeft}`, "#e0282e", "#fff4df", dpr * 1.15);
          }
        }
      }

      // Bottom-left Live 3D Telemetry Telemetry HUD Badge
      const tele = this.telemetry;
      const srcLabel = !tele ? "STANDBY" : tele.source === "btl1" ? "LIVE BTL1 60Hz" : tele.source === "mock_btl1" ? "LIVE 3D PRACTICE" : "DOLPHIN LIVE";
      const ab = this.activeBoard;
      const boardStats = ab
        ? `${ab.meta.mode === "hsf3d" ? "3D MESH" : "HD 3D BOARD"} · ${(ab.meta.stats.triangles || 0).toLocaleString()} tris`
        : "Loading board...";
      const glbLabel = this.glbReadyCount > 0 ? ` · ${this.glbReadyCount} 3D CHARS` : "";
      const hudTxt = `${srcLabel}  |  CAM: ${this.camMode.toUpperCase()}  |  ${boardStats}${glbLabel}  |  ${Math.round(this.fpsSmooth)} FPS`;
      ctx.save();
      ctx.font = `800 ${11 * dpr}px monospace`;
      const tw = ctx.measureText(hudTxt).width + 18 * dpr;
      ctx.fillStyle = "rgba(15, 7, 24, 0.78)";
      ctx.strokeStyle = "rgba(247, 201, 72, 0.55)";
      ctx.lineWidth = 1.5 * dpr;
      ctx.beginPath();
      ctx.roundRect(10 * dpr, h - 30 * dpr, tw, 22 * dpr, 6 * dpr);
      ctx.fill();
      ctx.stroke();
      ctx.fillStyle = "#f7c948";
      ctx.textBaseline = "middle";
      ctx.fillText(hudTxt, 19 * dpr, h - 19 * dpr);
      ctx.restore();
    }

    _pill(ctx, x, y, text, bg, fg, dpr) {
      ctx.save();
      ctx.font = `900 ${11 * dpr}px 'Trebuchet MS', sans-serif`;
      const tw = ctx.measureText(text).width + 12 * dpr;
      const ph = 18 * dpr;
      ctx.fillStyle = bg;
      ctx.strokeStyle = "#12060f";
      ctx.lineWidth = 2 * dpr;
      ctx.beginPath();
      ctx.roundRect(x - tw / 2, y - ph / 2, tw, ph, 9 * dpr);
      ctx.fill();
      ctx.stroke();
      ctx.fillStyle = fg;
      ctx.textAlign = "center";
      ctx.textBaseline = "middle";
      ctx.fillText(text, x, y + 0.5 * dpr);
      ctx.restore();
    }
  }

  window.BowserLive3D = new Live3DEngine();
})();
