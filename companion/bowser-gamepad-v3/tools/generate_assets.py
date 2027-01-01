#!/usr/bin/env python3
"""Generate 1997 SGI Bowser crest PNG/ICO icons and extract real WAV audio from mpgcsnd.msm.

Pure Python stdlib (zero Pillow/NumPy required) so it runs anywhere.
"""
import math
import os
import struct
import sys
import wave
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS_DIR = os.path.join(ROOT, "assets")
AUDIO_DIR = os.path.join(ASSETS_DIR, "audio")
DEFAULT_MSM = "/run/media/deck/Games1/ultimate-mp4-handoff/MP4-Bowser-agy/files/sound/mpgcsnd.msm"


# ---------------------------------------------------------------------------
# Pure-Python PNG & ICO encoder + 1997 SGI Specular Bowser Crest renderer
# ---------------------------------------------------------------------------

def _png_chunk(tag: bytes, data: bytes) -> bytes:
    crc = zlib.crc32(tag + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)


def encode_png(w: int, h: int, rgba: bytes) -> bytes:
    rows = bytearray()
    stride = w * 4
    for y in range(h):
        rows.append(0)
        rows.extend(rgba[y * stride:(y + 1) * stride])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(rows), 9)
    return (
        b"\x89PNG\r\n\x1a\n"
        + _png_chunk(b"IHDR", ihdr)
        + _png_chunk(b"IDAT", idat)
        + _png_chunk(b"IEND", b"")
    )


def encode_ico(images: list) -> bytes:
    """Wrap list of (size, png_bytes) into a valid multi-resolution Windows .ico."""
    header = struct.pack("<HHH", 0, 1, len(images))
    offset = 6 + 16 * len(images)
    entries = bytearray()
    payload = bytearray()
    for size, png in images:
        dim = 0 if size >= 256 else size
        entries.extend(struct.pack("<BBBBHHII", dim, dim, 0, 0, 1, 32, len(png), offset))
        payload.extend(png)
        offset += len(png)
    return header + bytes(entries) + bytes(payload)


def _point_in_poly(x: float, y: float, poly: list) -> bool:
    inside = False
    n = len(poly)
    j = n - 1
    for i in range(n):
        xi, yi = poly[i]
        xj, yj = poly[j]
        if ((yi > y) != (yj > y)) and (x < (xj - xi) * (y - yi) / (yj - yi + 1e-12) + xi):
            inside = not inside
        j = i
    return inside


def _dist_seg(px: float, py: float, ax: float, ay: float, bx: float, by: float) -> float:
    dx, dy = bx - ax, by - ay
    l2 = dx * dx + dy * dy
    if l2 <= 1e-12:
        return math.hypot(px - ax, py - ay)
    t = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / l2))
    return math.hypot(px - (ax + t * dx), py - (ay + t * dy))


def _poly_edge_dist(x: float, y: float, poly: list) -> float:
    d = 1e9
    n = len(poly)
    for i in range(n):
        ax, ay = poly[i]
        bx, by = poly[(i + 1) % n]
        dd = _dist_seg(x, y, ax, ay, bx, by)
        if dd < d:
            d = dd
    return d


def render_bowser_crest(size: int) -> bytes:
    """Render a 1997 SGI specular obsidian/crimson/gold Bowser crest emblem (RGBA)."""
    # Normalized coordinates [-1, 1]
    crown = [(-0.62, -0.18), (-0.50, -0.78), (-0.24, -0.34), (0.0, -0.88),
             (0.24, -0.34), (0.50, -0.78), (0.62, -0.18)]
    shield = [(-0.72, -0.18), (0.72, -0.18), (0.60, 0.44), (0.32, 0.72),
              (0.0, 0.86), (-0.32, 0.72), (-0.60, 0.44)]
    inner = [(-0.52, -0.06), (0.52, -0.06), (0.43, 0.36), (0.22, 0.56),
             (0.0, 0.67), (-0.22, 0.56), (-0.43, 0.36)]
    horn_l = [(-0.34, 0.04), (-0.44, -0.10), (-0.22, -0.02)]
    horn_r = [(0.34, 0.04), (0.44, -0.10), (0.22, -0.02)]
    eye_l = [(-0.32, 0.14), (-0.08, 0.24), (-0.28, 0.30)]
    eye_r = [(0.32, 0.14), (0.08, 0.24), (0.28, 0.30)]
    jaw = [(-0.24, 0.40), (-0.12, 0.46), (0.0, 0.41), (0.12, 0.46),
           (0.24, 0.40), (0.14, 0.55), (0.0, 0.58), (-0.14, 0.55)]

    buf = bytearray(size * size * 4)
    inv = 2.0 / size

    for py in range(size):
        ny = (py + 0.5) * inv - 1.0
        for px in range(size):
            nx = (px + 0.5) * inv - 1.0
            r = math.hypot(nx, ny)
            idx = (py * size + px) * 4

            # Circular obsidian coin badge background with SGI metallic rim
            if r > 0.98:
                continue

            # Specular highlight vector (upper-left studio SGI light)
            lx, ly = -0.45, -0.55
            spec = max(0.0, 1.0 - math.hypot(nx - lx, ny - ly) * 0.9) ** 2.2

            if r > 0.89:
                # Molten gold outer bevel ring
                rim = 0.55 + 0.45 * math.cos((nx + ny) * 2.2)
                cr = min(255, int(215 * rim + 90 * spec))
                cg = min(255, int(152 * rim + 80 * spec))
                cb = min(255, int(36 * rim + 40 * spec))
                alpha = 255 if r < 0.955 else int(255 * max(0.0, (0.98 - r) / 0.025))
            else:
                # Deep volcanic obsidian background
                bg_glow = max(0.0, 1.0 - r * 1.1)
                cr = int(22 + 34 * bg_glow + 18 * spec)
                cg = int(12 + 12 * bg_glow + 10 * spec)
                cb = int(28 + 20 * bg_glow + 16 * spec)
                alpha = 255

                in_shield = _point_in_poly(nx, ny, shield)
                in_inner = _point_in_poly(nx, ny, inner)
                in_crown = _point_in_poly(nx, ny, crown)

                if in_crown:
                    # Gold/ivory SGI crown with specular sheen
                    shade = 0.72 + 0.28 * (1.0 - (ny + 0.88) / 0.8)
                    cr = min(255, int(248 * shade + 40 * spec))
                    cg = min(255, int(206 * shade + 40 * spec))
                    cb = min(255, int(74 * shade + 60 * spec))
                    if _poly_edge_dist(nx, ny, crown) < 0.04:
                        cr, cg, cb = int(cr * 0.3), int(cg * 0.22), int(cb * 0.15)
                if in_shield:
                    # Deep crimson beveled shield
                    d_edge = _poly_edge_dist(nx, ny, shield)
                    if d_edge < 0.045:
                        cr, cg, cb = 24, 8, 12
                    elif not in_inner:
                        bevel = 0.82 + 0.25 * (-nx * 0.5 - ny * 0.5)
                        cr = min(255, int(196 * bevel + 55 * spec))
                        cg = min(255, int(28 * bevel + 30 * spec))
                        cb = min(255, int(26 * bevel + 20 * spec))
                    else:
                        # Molten lava orange-crimson inner crest
                        grad = max(0.0, min(1.0, (ny + 0.15) / 0.85))
                        cr = min(255, int(242 - 35 * grad + 40 * spec))
                        cg = min(255, int(112 - 58 * grad + 50 * spec))
                        cb = min(255, int(24 + 10 * grad + 20 * spec))
                        # Stylized SGI fierce eyes + fangs inside crest
                        if _point_in_poly(nx, ny, eye_l) or _point_in_poly(nx, ny, eye_r):
                            cr, cg, cb = 255, 240, 120
                            if math.hypot(abs(nx) - 0.19, ny - 0.22) < 0.045:
                                cr, cg, cb = 160, 12, 18
                        elif _point_in_poly(nx, ny, jaw):
                            cr, cg, cb = 255, 244, 214
                        elif _point_in_poly(nx, ny, horn_l) or _point_in_poly(nx, ny, horn_r):
                            cr, cg, cb = 255, 232, 168

            buf[idx] = cr
            buf[idx + 1] = cg
            buf[idx + 2] = cb
            buf[idx + 3] = alpha
    return bytes(buf)


def generate_icons():
    os.makedirs(ASSETS_DIR, exist_ok=True)
    png_256 = encode_png(256, 256, render_bowser_crest(256))
    with open(os.path.join(ASSETS_DIR, "bowser_icon.png"), "wb") as f:
        f.write(png_256)
    ico_frames = []
    for sz in (16, 32, 48, 64):
        ico_frames.append((sz, encode_png(sz, sz, render_bowser_crest(sz))))
    ico_frames.append((256, png_256))
    with open(os.path.join(ASSETS_DIR, "bowser_icon.ico"), "wb") as f:
        f.write(encode_ico(ico_frames))
    print(f"Generated icons in {ASSETS_DIR} (PNG + multi-res ICO)")


# ---------------------------------------------------------------------------
# Pure-Python GameCube MusyX DSP-ADPCM -> 16-bit PCM WAV extractor
# ---------------------------------------------------------------------------

def decode_dsp_adpcm(raw: bytes, num_samples: int, coefs: list) -> bytes:
    """Decode standard Nintendo GameCube DSP-ADPCM frames (8 bytes = 14 samples)."""
    out = bytearray()
    yn1 = 0
    yn2 = 0
    pos = 0
    done = 0
    raw_len = len(raw)

    while done < num_samples and pos < raw_len:
        hdr = raw[pos]
        pos += 1
        scale = 1 << (hdr & 0x0F)
        cidx = (hdr >> 4) & 0x07
        c0 = coefs[cidx * 2]
        c1 = coefs[cidx * 2 + 1]
        for _ in range(7):
            if done >= num_samples or pos >= raw_len:
                break
            b = raw[pos]
            pos += 1
            for shift in (4, 0):
                if done >= num_samples:
                    break
                nib = (b >> shift) & 0x0F
                if nib >= 8:
                    nib -= 16
                sample = ((nib * scale) << 11) + 1024 + (c0 * yn1 + c1 * yn2)
                sample >>= 11
                if sample > 32767:
                    sample = 32767
                elif sample < -32768:
                    sample = -32768
                yn2 = yn1
                yn1 = sample
                out.extend(struct.pack("<h", sample))
                done += 1
    return bytes(out)


def write_wav(path: str, pcm16: bytes, rate: int):
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(rate)
        wf.writeframes(pcm16)


def extract_game_audio(msm_path: str = DEFAULT_MSM):
    os.makedirs(AUDIO_DIR, exist_ok=True)
    if not os.path.exists(msm_path):
        print(f"MSM not found at {msm_path}; skipping rip.")
        return

    with open(msm_path, "rb") as f:
        d = f.read()

    HN = [
        "magic", "version", "endOfs", "endSize", "infoOfs", "infoSize", "auxOfs", "auxSize",
        "grpInfoOfs", "grpInfoSize", "musOfs", "musSize", "seOfs", "seSize",
        "grpDataOfs", "grpDataSize", "sampOfs", "sampSize", "dmusOfs", "dmusSize",
        "grpSetOfs", "grpSetSize",
    ]
    h = dict(zip(HN, struct.unpack_from(">22i", d, 0)))
    grps = {
        g[0]: g
        for g in (
            struct.unpack_from(">Hbbiiii", d, h["grpInfoOfs"] + k * 32)
            for k in range(h["grpInfoSize"] // 32)
        )
    }

    # (filename, gid, sample_id)
    targets = [
        ("bowser_laugh.wav", 0, 106),  # SE 0x3A: "Gwahaha!"
        ("bowser_upset.wav", 0, 107),  # SE 0x3B: Bowser grumble/upset
        ("bowser_roar.wav", 0, 108),   # SE 0x3C: Bowser roar
        ("bowser_grunt.wav", 0, 109),  # SE 0x3D: Bowser stomp/effort grunt
        ("kid_laugh.wav", 0, 118),     # SE 0x3E: Koopa Kid laugh
        ("ui_cursor.wav", 13, 939),    # SE 0x00: MP4 cursor move
        ("ui_confirm.wav", 13, 941),   # SE 0x02: MP4 confirm/select
        ("ui_cancel.wav", 13, 942),    # SE 0x03: MP4 cancel/back
        ("ui_alert.wav", 13, 943),     # SE 0x04: MP4 error/alert chime
    ]

    for fname, gid, want_sid in targets:
        g = grps.get(gid)
        if not g:
            continue
        gd = d[h["grpDataOfs"] + g[3]: h["grpDataOfs"] + g[3] + g[4]]
        samp = d[h["sampOfs"] + g[5]: h["sampOfs"] + g[5] + abs(g[6])]
        po, pr, sd, tot = struct.unpack_from(">4i", gd, 0)
        sdir = gd[sd:tot]

        o = 0
        found = None
        while o + 32 <= len(sdir):
            if struct.unpack_from(">I", sdir, o)[0] == 0xFFFFFFFF:
                break
            sid = struct.unpack_from(">H", sdir, o)[0]
            if sid == want_sid:
                u = struct.unpack_from(">8I", sdir, o)
                found = u
                break
            o += 32
        if not found:
            print(f"  WARN: sample {want_sid} not found in gid {gid}")
            continue

        sample_ofs = found[1]
        rate = found[3] & 0xFFFF
        num_samples = found[4] & 0xFFFFFF
        adpcm_ofs = found[7]
        # MusyX GC SDIR ADPCM block (40 bytes): >4H 16h (fmt=8, ps, yn1, yn2, 16 coefs)
        coefs = list(struct.unpack_from(">16h", sdir, adpcm_ofs + 8))
        nbytes = ((num_samples + 13) // 14) * 8 + 16
        raw_chunk = samp[sample_ofs: sample_ofs + nbytes]
        pcm16 = decode_dsp_adpcm(raw_chunk, num_samples, coefs)

        # Normalize gently if very quiet, check peak to confirm clean decode
        samples = struct.unpack("<%dh" % (len(pcm16) // 2), pcm16)
        peak = max((abs(s) for s in samples), default=0)
        out_path = os.path.join(AUDIO_DIR, fname)
        write_wav(out_path, pcm16, rate or 32000)
        dur = len(samples) / float(rate or 32000)
        print(f"  Extracted {fname}: {rate}Hz, {dur:.2f}s, peak={peak}/32767")


if __name__ == "__main__":
    generate_icons()
    msm = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_MSM
    extract_game_audio(msm)
