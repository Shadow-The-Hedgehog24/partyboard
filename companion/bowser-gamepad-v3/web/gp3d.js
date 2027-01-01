/* gp3d.js - small WebGL2 loader and renderer for the models in this folder. No other library needed, works offline.
 *
 *   const r = new GP3D(canvas.getContext('webgl2'));
 *   const mario = await r.load('characters/mario/mario-lite.glb');
 *   each frame:  r.begin(viewProj);                       // column-major 4x4 (Float32Array), clears nothing itself
 *                r.draw(mario, {pos:[x,y,z], yaw:rad, scale:1, clip:'walk', time:seconds, loop:true});
 *                r.draw(dice,  {pos:[x,y,z], face:'7'});  // dice face by name, see model.faces
 *                r.end();                                 // draws the see-through parts (star rays) last
 * One loaded model can be drawn any number of times per frame, each with its own clip and time.
 * Options: tint:[r,g,b] multiplies the colour, alpha:0..1 fades. */
(function (G) {
'use strict';
const VS = `#version 300 es
layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in vec2 t; layout(location=3) in uvec4 j; layout(location=4) in vec4 w;
uniform mat4 VP, M; uniform bool sk; uniform highp sampler2D B; out vec3 vn; out vec2 vt;
mat4 bone(uint i){int k=int(i);return mat4(texelFetch(B,ivec2(0,k),0),texelFetch(B,ivec2(1,k),0),texelFetch(B,ivec2(2,k),0),texelFetch(B,ivec2(3,k),0));}
void main(){mat4 m=M; if(sk) m=M*(w.x*bone(j.x)+w.y*bone(j.y)+w.z*bone(j.z)+w.w*bone(j.w)); vn=mat3(m)*n; vt=t; gl_Position=VP*m*vec4(p,1.);}`;
const FS = `#version 300 es
precision highp float; in vec3 vn; in vec2 vt; uniform sampler2D T; uniform vec4 C; uniform float cut; uniform bool tex, unlit; uniform vec3 L; out vec4 o;
void main(){vec4 c=C; if(tex) c*=texture(T,vt); if(c.a<cut) discard; float s=1.; if(!unlit) s=.68+.38*max(0.,dot(normalize(vn),L)); o=vec4(min(c.rgb*s,1.),c.a);}`;
const COMP = {5121: Uint8Array, 5122: Int16Array, 5123: Uint16Array, 5125: Uint32Array, 5126: Float32Array}, SIZE = {SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4, MAT4: 16};
const srgb = x => x <= .0031308 ? x * 12.92 : 1.055 * Math.pow(x, 1 / 2.4) - .055;
function mul(o, a, b) { for (let c = 0; c < 4; c++) for (let r = 0; r < 4; r++) { let s = 0; for (let k = 0; k < 4; k++) s += a[k * 4 + r] * b[c * 4 + k]; o[c * 4 + r] = s } return o }
function trs(o, t, q, s) {
  const [x, y, z, w] = q, a = s[0], b = s[1], c = s[2];
  o[0] = (1 - 2 * (y * y + z * z)) * a; o[1] = 2 * (x * y + z * w) * a; o[2] = 2 * (x * z - y * w) * a; o[3] = 0;
  o[4] = 2 * (x * y - z * w) * b; o[5] = (1 - 2 * (x * x + z * z)) * b; o[6] = 2 * (y * z + x * w) * b; o[7] = 0;
  o[8] = 2 * (x * z + y * w) * c; o[9] = 2 * (y * z - x * w) * c; o[10] = (1 - 2 * (x * x + y * y)) * c; o[11] = 0;
  o[12] = t[0]; o[13] = t[1]; o[14] = t[2]; o[15] = 1; return o }

class GP3D {
  constructor(gl) {
    this.gl = gl; const mk = (t, s) => { const h = gl.createShader(t); gl.shaderSource(h, s); gl.compileShader(h); if (!gl.getShaderParameter(h, gl.COMPILE_STATUS)) throw Error(gl.getShaderInfoLog(h)); return h };
    const p = this.p = gl.createProgram(); gl.attachShader(p, mk(gl.VERTEX_SHADER, VS)); gl.attachShader(p, mk(gl.FRAGMENT_SHADER, FS)); gl.linkProgram(p);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(p));
    this.u = {}; for (const n of ['VP', 'M', 'sk', 'B', 'T', 'C', 'cut', 'tex', 'unlit', 'L']) this.u[n] = gl.getUniformLocation(p, n);
    this.boneTex = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, this.boneTex); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA32F, 4, 256);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
    this.light = [.35, .62, .7]; this.late = [];
  }
  async load(url) { const r = await fetch(url); if (!r.ok) throw Error(url + ' ' + r.status); return this.parse(await r.arrayBuffer()) }
  async parse(buf) {
    const gl = this.gl, dv = new DataView(buf); if (dv.getUint32(0, true) !== 0x46546C67) throw Error('not a GLB');
    const jl = dv.getUint32(12, true), J = JSON.parse(new TextDecoder().decode(new Uint8Array(buf, 20, jl))), base = 28 + jl;
    const arr = i => { const a = J.accessors[i], v = J.bufferViews[a.bufferView]; return new COMP[a.componentType](buf, base + (v.byteOffset || 0) + (a.byteOffset || 0), a.count * SIZE[a.type]) };
    const tex = await Promise.all((J.textures || []).map(async t => {
      const v = J.bufferViews[J.images[t.source].bufferView], bm = await createImageBitmap(new Blob([new Uint8Array(buf, base + v.byteOffset, v.byteLength)], {type: 'image/png'}), {premultiplyAlpha: 'none', colorSpaceConversion: 'none'});
      const x = gl.createTexture(), s = J.samplers[t.sampler]; gl.bindTexture(gl.TEXTURE_2D, x); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false);
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, bm); gl.generateMipmap(gl.TEXTURE_2D);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, s.wrapS); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, s.wrapT); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, s.minFilter); return x }));
    const mats = J.materials.map(m => { const p = m.pbrMetallicRoughness, c = p.baseColorFactor || [1, 1, 1, 1];
      return {t: p.baseColorTexture ? tex[p.baseColorTexture.index] : null, c: [srgb(c[0]), srgb(c[1]), srgb(c[2]), c[3]], cut: m.alphaMode === 'MASK' ? m.alphaCutoff : 0, blend: m.alphaMode === 'BLEND', unlit: !!(m.extensions && m.extensions.KHR_materials_unlit), two: !!m.doubleSided} });
    const faces = J.extensions && J.extensions.KHR_materials_variants ? J.extensions.KHR_materials_variants.variants.map(v => v.name) : [];
    const bufs = (loc, i, int) => { if (i == null) return; const a = J.accessors[i]; gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, arr(i), gl.STATIC_DRAW); gl.enableVertexAttribArray(loc);
      int ? gl.vertexAttribIPointer(loc, SIZE[a.type], a.componentType, 0, 0) : gl.vertexAttribPointer(loc, SIZE[a.type], a.componentType, !!a.normalized, 0, 0) };
    const meshes = J.meshes.map(m => m.primitives.map(p => { const vao = gl.createVertexArray(), A = p.attributes; gl.bindVertexArray(vao); bufs(0, A.POSITION); bufs(1, A.NORMAL); bufs(2, A.TEXCOORD_0); bufs(3, A.JOINTS_0, true); bufs(4, A.WEIGHTS_0);
      const ix = J.accessors[p.indices]; gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, arr(p.indices), gl.STATIC_DRAW); gl.bindVertexArray(null);
      const va = {}; const e = p.extensions && p.extensions.KHR_materials_variants; if (e) for (const k of e.mappings) for (const v of k.variants) va[faces[v]] = k.material;
      return {vao, n: ix.count, type: ix.componentType, m: p.material, va} }));
    const nodes = J.nodes.map(n => ({name: n.name, t: n.translation || [0, 0, 0], q: n.rotation || [0, 0, 0, 1], s: n.scale || [1, 1, 1], mesh: n.mesh, skin: n.skin, kids: n.children || []})), order = [];
    const walk = (i, p) => { nodes[i].p = p; order.push(i); nodes[i].kids.forEach(k => walk(k, i)) }; J.scenes[0].nodes.forEach(i => walk(i, -1));
    const clips = {}; for (const a of J.animations || []) { let d = 0; const ch = a.channels.map(c => { const s = a.samplers[c.sampler], t = arr(s.input), o = J.accessors[s.output], v = arr(s.output); d = Math.max(d, t[t.length - 1]);
      return {n: c.target.node, k: {translation: 't', rotation: 'q', scale: 's'}[c.target.path], t, v, w: SIZE[o.type], f: o.normalized ? 1 / 32767 : 1} }); clips[a.name] = {name: a.name, duration: d, ch} }
    const skins = (J.skins || []).map(s => ({j: s.joints, ib: arr(s.inverseBindMatrices)}));
    const byName = {}; nodes.forEach((n, i) => { byName[n.name] = i });
    return {nodes, order, meshes, mats, skins, clips, faces, byName, W: nodes.map(() => new Float32Array(16)), bones: new Float32Array(16 * 256), triangles: meshes.flat().reduce((a, p) => a + p.n / 3, 0)};
  }
  /* fills model.W with every joint's matrix (model space) at the given clip time; useful to attach things to a hand */
  pose(m, clip, time, loop) {
    const L = m.nodes.map(n => ({t: n.t, q: n.q, s: n.s})), c = clip && m.clips[clip];
    if (c) { const T = c.duration ? (loop === false ? Math.min(time, c.duration) : ((time % c.duration) + c.duration) % c.duration) : 0;
      for (const h of c.ch) { let a = 0, b = h.t.length - 1; if (T >= h.t[b]) a = b; else while (b - a > 1) { const k = (a + b) >> 1; if (h.t[k] <= T) a = k; else b = k }
        const e = Math.min(a + 1, h.t.length - 1), u = e > a ? Math.max(0, (T - h.t[a]) / (h.t[e] - h.t[a])) : 0, r = []; for (let k = 0; k < h.w; k++) r.push((h.v[a * h.w + k] * (1 - u) + h.v[e * h.w + k] * u) * h.f);
        if (h.k === 'q') { const l = Math.hypot(...r) || 1; for (let k = 0; k < 4; k++) r[k] /= l } L[h.n][h.k] = r } }
    const tmp = new Float32Array(16); for (const i of m.order) { const l = L[i]; trs(tmp, l.t, l.q, l.s); const p = m.nodes[i].p; p < 0 ? m.W[i].set(tmp) : mul(m.W[i], m.W[p], tmp) }
    return m.W }
  begin(vp) { const gl = this.gl, u = this.u; this.vp = vp; this.late.length = 0; this._state(false) }
  _state(blend) { const gl = this.gl, u = this.u, l = Math.hypot(...this.light); gl.useProgram(this.p); gl.uniformMatrix4fv(u.VP, false, this.vp); gl.uniform3f(u.L, this.light[0] / l, this.light[1] / l, this.light[2] / l); gl.uniform1i(u.T, 0); gl.uniform1i(u.B, 1);
    gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D, this.boneTex); gl.activeTexture(gl.TEXTURE0); gl.enable(gl.DEPTH_TEST); gl.depthFunc(gl.LEQUAL); gl.depthMask(!blend);
    if (blend) { gl.enable(gl.BLEND); gl.blendFuncSeparate(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA, gl.ONE, gl.ONE_MINUS_SRC_ALPHA) } else gl.disable(gl.BLEND); gl.frontFace(gl.CCW); gl.cullFace(gl.BACK) }
  draw(m, o) { this._draw(m, o || {}, false) }
  _draw(m, o, late) {
    const gl = this.gl, u = this.u, s = o.scale || 1, y = o.yaw || 0, P = o.pos || [0, 0, 0], fade = o.alpha == null ? 1 : o.alpha, tint = o.tint || [1, 1, 1];
    if (late) this._state(true);
    const R = new Float32Array([Math.cos(y) * s, 0, -Math.sin(y) * s, 0, 0, s, 0, 0, Math.sin(y) * s, 0, Math.cos(y) * s, 0, P[0], P[1], P[2], 1]), W = this.pose(m, o.clip, o.time || 0, o.loop), tmp = new Float32Array(16); let q = false;
    for (const i of m.order) { const n = m.nodes[i]; if (n.mesh == null) continue; const sk = n.skin != null;
      if (sk) { const S = m.skins[n.skin]; S.j.forEach((j, k) => { mul(tmp, W[j], S.ib.subarray(k * 16, k * 16 + 16)); m.bones.set(tmp, k * 16) }); gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D, this.boneTex); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, 4, S.j.length, gl.RGBA, gl.FLOAT, m.bones.subarray(0, S.j.length * 16)); gl.activeTexture(gl.TEXTURE0); gl.uniformMatrix4fv(u.M, false, R) }
      else gl.uniformMatrix4fv(u.M, false, mul(tmp, R, W[i])); gl.uniform1i(u.sk, sk ? 1 : 0); if (!sk) gl.vertexAttribI4ui(3, 0, 0, 0, 0);
      for (const p of m.meshes[n.mesh]) { const a = m.mats[o.face != null && p.va[o.face] != null ? p.va[o.face] : p.m]; if ((a.blend || fade < 1) !== late) { q = q || !late; continue }
        gl.uniform4f(u.C, a.c[0] * tint[0], a.c[1] * tint[1], a.c[2] * tint[2], a.c[3] * fade); gl.uniform1f(u.cut, a.cut * fade); gl.uniform1i(u.tex, a.t ? 1 : 0); gl.uniform1i(u.unlit, a.unlit ? 1 : 0); gl.bindTexture(gl.TEXTURE_2D, a.t);
        a.two ? gl.disable(gl.CULL_FACE) : gl.enable(gl.CULL_FACE); gl.bindVertexArray(p.vao); gl.drawElements(gl.TRIANGLES, p.n, p.type, 0) } }
    gl.bindVertexArray(null); if (q && !late) this.late.push([m, o]) }
  end() { for (const [m, o] of this.late) this._draw(m, o, true); this.late.length = 0; const gl = this.gl; gl.depthMask(true); gl.disable(gl.BLEND); gl.disable(gl.CULL_FACE) }
}
GP3D.lookAt = function (eye, at, fov, aspect, near, far) { const s = (a, b) => a.map((x, i) => x - b[i]), nrm = a => { const l = Math.hypot(...a); return a.map(x => x / l) }, cr = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], dt = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
  const z = nrm(s(eye, at)), x = nrm(cr([0, 1, 0], z)), y = cr(z, x), f = 1 / Math.tan(fov / 2), V = [x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0, -dt(x, eye), -dt(y, eye), -dt(z, eye), 1], P = [f / aspect, 0, 0, 0, 0, f, 0, 0, 0, 0, (far + near) / (near - far), -1, 0, 0, 2 * far * near / (near - far), 0]; return mul(new Float32Array(16), P, V) };
G.GP3D = GP3D;
})(typeof window !== 'undefined' ? window : globalThis);
