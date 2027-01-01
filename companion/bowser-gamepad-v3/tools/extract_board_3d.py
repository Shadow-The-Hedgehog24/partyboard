#!/usr/bin/env python3
"""Ultimate Mario Party 4 -> Bowser GamePad v3 3D Board Asset Extractor.

Pure Python 3 stdlib only (zero pip dependencies).
Extracts ALL 46 playable boards across MP1-MP7 from MP4-Bowser-agy/files/data/w*.bin:
  - True 3D HSF boards (MP4 w01-w06, MP5 w61-w67, MP7 w71-w76, MP6 w81-w86):
      * Decompresses MP4 archive slots (Raw, LZ, SLIDE/FSLIDE, RLE)
      * Parses HSFV037 objects, hierarchy, materials, attributes, and GX textures
      * Decodes all GX texture formats (I4, I8, IA4, IA8, RGB565, RGB5A3, RGBA8, CMPR, CI4/8, CI_IA8) to PNG
      * Exports compact little-endian binary mesh (mesh.bin) + metadata & spaces (meta.json)
      * Bakes a real top-down textured orthographic overhead.png preview from the 3D mesh
  - HD Picture Boards (MP3 w31-w37, MP1 w41-w48, MP2 w51-w56):
      * Decodes MP3C (HD CMPR tiles) / MP3B (RGB565 tiles) into crisp PNGs
      * Uses exact CAM1 / MP3 camera projection to build a world-space 3D textured board mesh
        aligned 1:1 with the real 3D space coordinates from slot 0
      * Exports mesh.bin + meta.json + tex_0.png + overhead.png

Also writes assets/boards/manifest.json for instant auto-detection in Bowser GamePad v3.
"""
import argparse
import binascii
import concurrent.futures
import json
import math
import os
import struct
import sys
import time
import zlib

# ---------------------------------------------------------------------------
# Complete 46-Board Registry (mirrors gamework_data.h & core/protocol.py)
# (archive_id, game, board_custom, board_idx, name, mode, hsf_slots)
# ---------------------------------------------------------------------------

BOARD_REGISTRY = [
    # MP4 (6 boards, board_custom=0, board_idx=0..5)
    ("w01", 4, 0, 0, "Toad's Midway Madness", "hsf3d", [1, 2]),
    ("w02", 4, 0, 1, "Goomba's Greedy Gala", "hsf3d", [1, 2]),
    ("w03", 4, 0, 2, "Shy Guy's Jungle Jam", "hsf3d", [1, 2]),
    ("w04", 4, 0, 3, "Boo's Haunted Bash", "hsf3d", [1, 2]),
    ("w05", 4, 0, 4, "Koopa's Seaside Soiree", "hsf3d", [1, 2, 3]),
    ("w06", 4, 0, 5, "Bowser's Gnarly Party", "hsf3d", [1, 2]),

    # MP7 (6 boards, board_custom=1..6 — note Inferno=2 is w76.bin!)
    ("w71", 7, 1, 0, "Grand Canal", "hsf3d", [1]),
    ("w76", 7, 2, 0, "Bowser's Enchanted Inferno", "hsf3d", [1, 2, 3, 4, 5]),
    ("w72", 7, 3, 0, "Pagoda Peak", "hsf3d", [1]),
    ("w73", 7, 4, 0, "Windmillville", "hsf3d", [1]),
    ("w74", 7, 5, 0, "Neon Heights", "hsf3d", [1]),
    ("w75", 7, 6, 0, "Pyramid Park", "hsf3d", [1]),

    # MP6 (6 boards, board_custom=7..12)
    ("w81", 6, 7, 0, "Towering Treetop", "hsf3d", [104, 106]),
    ("w82", 6, 8, 0, "E. Gadd's Garage", "hsf3d", [103]),
    ("w83", 6, 9, 0, "Faire Square", "hsf3d", [101, 102]),
    ("w84", 6, 10, 0, "Snowflake Lake", "hsf3d", [103, 109]),
    ("w85", 6, 11, 0, "Castaway Bay", "hsf3d", [103]),
    ("w86", 6, 12, 0, "Clockwork Castle", "hsf3d", [101, 102]),

    # MP3 (7 boards, board_custom=13..18 & 33)
    ("w31", 3, 13, 0, "Chilly Waters", "pic3d", [1]),
    ("w32", 3, 14, 0, "Deep Bloober Sea", "pic3d", [1]),
    ("w33", 3, 15, 0, "Spiny Desert", "pic3d", [1]),
    ("w34", 3, 16, 0, "Woody Woods", "pic3d", [1]),
    ("w35", 3, 17, 0, "Creepy Cavern", "pic3d", [1]),
    ("w36", 3, 18, 0, "Waluigi's Island", "pic3d", [1]),
    ("w37", 3, 33, 0, "Tutorial Board", "pic3d", [1]),

    # MP1 (8 boards, board_custom=19..26)
    ("w41", 1, 19, 0, "DK's Jungle Adventure", "pic3d", [1]),
    ("w42", 1, 20, 0, "Peach's Birthday Cake", "pic3d", [1]),
    ("w43", 1, 21, 0, "Yoshi's Tropical Island", "pic3d", [1]),
    ("w44", 1, 22, 0, "Wario's Battle Canyon", "pic3d", [1]),
    ("w45", 1, 23, 0, "Luigi's Engine Room", "pic3d", [1]),
    ("w46", 1, 24, 0, "Mario's Rainbow Castle", "pic3d", [1]),
    ("w47", 1, 25, 0, "Bowser's Magma Mountain", "pic3d", [1]),
    ("w48", 1, 26, 0, "Eternal Star", "pic3d", [1]),

    # MP2 (6 boards, board_custom=27..32)
    ("w51", 2, 27, 0, "Western Land", "pic3d", [1]),
    ("w52", 2, 28, 0, "Pirate Land", "pic3d", [1]),
    ("w53", 2, 29, 0, "Horror Land", "pic3d", [1]),
    ("w54", 2, 30, 0, "Space Land", "pic3d", [1]),
    ("w55", 2, 31, 0, "Mystery Land", "pic3d", [1]),
    ("w56", 2, 32, 0, "Bowser Land", "pic3d", [1]),

    # MP5 (7 boards, board_custom=34..40)
    ("w61", 5, 34, 0, "Toy Dream", "hsf3d", [101, 102, 103]),
    ("w62", 5, 35, 0, "Rainbow Dream", "hsf3d", [101, 107, 113]),
    ("w63", 5, 36, 0, "Pirate Dream", "hsf3d", [101]),
    ("w64", 5, 37, 0, "Undersea Dream", "hsf3d", [101, 119, 120]),
    ("w65", 5, 38, 0, "Future Dream", "hsf3d", [101, 102, 103, 104, 107]),
    ("w66", 5, 39, 0, "Sweet Dream", "hsf3d", [101, 121]),
    ("w67", 5, 40, 0, "Bowser's Nightmare", "hsf3d", [101]),

    # Super Mario Party (4 boards, board_custom=41..44, main 3D board HSF in slot 100)
    ("w91", 8, 41, 0, "Whomp's Domino Ruins", "hsf3d", [100]),
    ("w92", 8, 42, 0, "King Bob-omb's Powderkeg Mine", "hsf3d", [100]),
    ("w93", 8, 43, 0, "Megafruit Paradise", "hsf3d", [100]),
    ("w94", 8, 44, 0, "Kamek's Tantalizing Tower", "hsf3d", [100]),

    # Mario Party Superstars (5 boards, board_custom=45..49, main 3D board HSF in slot 1)
    ("w95", 9, 45, 0, "Yoshi's Tropical Island (MPS)", "hsf3d", [1]),
    ("w96", 9, 46, 0, "Peach's Birthday Cake (MPS)", "hsf3d", [1]),
    ("w97", 9, 47, 0, "Space Land (MPS)", "hsf3d", [1]),
    ("w98", 9, 48, 0, "Horror Land (MPS)", "hsf3d", [1]),
    ("w99", 9, 49, 0, "Woody Woods (MPS)", "hsf3d", [1]),

    # Super Mario Party Jamboree (7 boards, board_custom=50..56, main 3D board HSF in slot 1)
    ("wa1", 11, 50, 0, "Goomba Lagoon", "hsf3d", [1]),
    ("wa2", 11, 51, 0, "Western Land (Jamboree)", "hsf3d", [1]),
    ("wa3", 11, 52, 0, "Mario's Rainbow Castle (Jamboree)", "hsf3d", [1]),
    ("wa4", 11, 53, 0, "Roll 'em Raceway", "hsf3d", [1]),
    ("wa5", 11, 54, 0, "Rainbow Galleria", "hsf3d", [1]),
    ("wa6", 11, 55, 0, "King Bowser's Keep", "hsf3d", [1]),
    ("wa7", 11, 56, 0, "Mega Wiggler's Tree Party", "hsf3d", [1]),
]

HSF_SECTION_ORDER = [
    "scene", "color", "material", "attribute", "vertex", "normal", "st", "face",
    "object", "bitmap", "palette", "motion", "cenv", "skeleton", "part",
    "cluster", "shape", "mapAttr", "matrix", "symbol", "string",
]
HSF_OBJ_SIZE = 324


# ---------------------------------------------------------------------------
# MP4 Archive Decompression (exact mirror of src/game/decode.c)
# ---------------------------------------------------------------------------

def decode_lz(src, dst_size):
    buf = bytearray(1024)
    pos = 958
    sp = 0
    flag = 0
    out = bytearray()
    n_src = len(src)
    while len(out) < dst_size and sp < n_src:
        flag >>= 1
        if not (flag & 0x100):
            flag = src[sp] | 0xFF00
            sp += 1
        if flag & 1:
            b = src[sp]
            sp += 1
            buf[pos] = b
            pos = (pos + 1) & 0x3FF
            out.append(b)
        else:
            b0 = src[sp]
            b1 = src[sp + 1]
            sp += 2
            idx = b0 | ((b1 & 0xC0) << 2)
            ln = (b1 & 0x3F) + 3
            for j in range(ln):
                b = buf[(idx + j) & 0x3FF]
                buf[pos] = b
                pos = (pos + 1) & 0x3FF
                out.append(b)
    return bytes(out[:dst_size])


def decode_fslide(src, dst_size):
    pos = 4
    out = bytearray()
    flag = 0
    flen = 0
    n_src = len(src)
    while len(out) < dst_size and pos < n_src:
        if flen == 0:
            if pos + 4 > n_src:
                break
            flag = struct.unpack_from(">I", src, pos)[0]
            pos += 4
            flen = 32
        if flag & 0x80000000:
            out.append(src[pos])
            pos += 1
        else:
            b0 = src[pos]
            b1 = src[pos + 1]
            pos += 2
            dist = ((b0 & 0x0F) << 8) | b1
            ln = (b0 >> 4) & 0x0F
            if ln == 0:
                ln = src[pos] + 18
                pos += 1
            else:
                ln += 2
            start = len(out) - dist - 1
            for _ in range(ln):
                if start < 0:
                    out.append(0)
                else:
                    out.append(out[start])
                start += 1
        flag = (flag << 1) & 0xFFFFFFFF
        flen -= 1
    return bytes(out[:dst_size])


def decode_rle(src, dst_size):
    pos = 0
    out = bytearray()
    n_src = len(src)
    while len(out) < dst_size and pos < n_src:
        sz = src[pos]
        pos += 1
        if sz < 128:
            fill = src[pos]
            pos += 1
            out.extend([fill] * sz)
        else:
            sz -= 128
            out.extend(src[pos:pos + sz])
            pos += sz
    return bytes(out[:dst_size])


def read_archive_single(path, index):
    with open(path, "rb") as f:
        hdr = f.read(8)
        if len(hdr) >= 8 and hdr[:8] == b"HSFV037\x00":
            return hdr + f.read() if index == 0 else b""
        if len(hdr) < 4:
            return b""
        count = struct.unpack_from(">I", hdr, 0)[0]
        if index < 0 or index >= count:
            return b""
        f.seek(4 + index * 4)
        if index + 1 < count:
            off, nxt = struct.unpack(">II", f.read(8))
        else:
            off = struct.unpack(">I", f.read(4))[0]
            f.seek(0, os.SEEK_END)
            nxt = f.tell()
        if nxt <= off + 8:
            return b""
        f.seek(off)
        raw_size, comp_type = struct.unpack(">II", f.read(8))
        if raw_size == 0:
            return b""
        payload = f.read(nxt - (off + 8))
    if comp_type == 0:
        return payload[:raw_size]
    if comp_type == 1:
        return decode_lz(payload, raw_size)
    if comp_type in (2, 3, 4):
        return decode_fslide(payload, raw_size)
    if comp_type == 5:
        return decode_rle(payload, raw_size)
    return b""


# ---------------------------------------------------------------------------
# Pure Python PNG Encoder + Box-Filter Downsampler + GX Texture Decoder
# ---------------------------------------------------------------------------

def encode_png_rgba(width, height, rgba_bytes, compress_level=6):
    def chunk(ctype, data):
        c = ctype + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", binascii.crc32(c) & 0xFFFFFFFF)

    stride = width * 4
    raw_rows = bytearray((stride + 1) * height)
    for y in range(height):
        dst_off = y * (stride + 1)
        raw_rows[dst_off] = 0
        src_off = y * stride
        raw_rows[dst_off + 1:dst_off + 1 + stride] = rgba_bytes[src_off:src_off + stride]

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(raw_rows), compress_level)
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", ihdr)
        + chunk(b"IDAT", idat)
        + chunk(b"IEND", b"")
    )


def downsample_rgba_2x(w, h, rgba):
    nw, nh = w // 2, h // 2
    out = bytearray(nw * nh * 4)
    stride = w * 4
    for y in range(nh):
        r0 = (y * 2) * stride
        r1 = r0 + stride
        dst_row = y * nw * 4
        for x in range(nw):
            i0 = r0 + x * 8
            i1 = r1 + x * 8
            d = dst_row + x * 4
            out[d] = (rgba[i0] + rgba[i0 + 4] + rgba[i1] + rgba[i1 + 4]) >> 2
            out[d + 1] = (rgba[i0 + 1] + rgba[i0 + 5] + rgba[i1 + 1] + rgba[i1 + 5]) >> 2
            out[d + 2] = (rgba[i0 + 2] + rgba[i0 + 6] + rgba[i1 + 2] + rgba[i1 + 6]) >> 2
            out[d + 3] = (rgba[i0 + 3] + rgba[i0 + 7] + rgba[i1 + 3] + rgba[i1 + 7]) >> 2
    return nw, nh, out


def _rgb565_to_rgba(v):
    return (
        ((v >> 11) & 0x1F) * 255 // 31,
        ((v >> 5) & 0x3F) * 255 // 63,
        (v & 0x1F) * 255 // 31,
        255,
    )


def _rgb5a3_to_rgba(v):
    if v & 0x8000:
        return (
            ((v >> 10) & 0x1F) * 255 // 31,
            ((v >> 5) & 0x1F) * 255 // 31,
            (v & 0x1F) * 255 // 31,
            255,
        )
    return (
        ((v >> 8) & 0x0F) * 17,
        ((v >> 4) & 0x0F) * 17,
        (v & 0x0F) * 17,
        ((v >> 12) & 0x07) * 255 // 7,
    )


def decode_gx_bitmap(data_fmt, pix_size, w, h, data, pal_data=None, pal_size=0, tint=(255, 255, 255, 255)):
    if w <= 0 or h <= 0 or not data:
        return None
    out = bytearray(w * h * 4)
    n = len(data)
    tr, tg, tb = tint[0], tint[1], tint[2]
    if tr == 0 and tg == 0 and tb == 0:
        tr = tg = tb = 255

    def put(x, y, r, g, b, a):
        if x < w and y < h:
            idx = (y * w + x) * 4
            out[idx] = r
            out[idx + 1] = g
            out[idx + 2] = b
            out[idx + 3] = a

    if data_fmt == 0:  # I4
        p = 0
        for ty in range(0, h, 8):
            for tx in range(0, w, 8):
                for y in range(8):
                    for x in range(0, 8, 2):
                        if p >= n:
                            break
                        byte = data[p]
                        p += 1
                        i0 = ((byte >> 4) & 0xF) * 17
                        i1 = (byte & 0xF) * 17
                        put(tx + x, ty + y, (i0 * tr) // 255, (i0 * tg) // 255, (i0 * tb) // 255, 255)
                        put(tx + x + 1, ty + y, (i1 * tr) // 255, (i1 * tg) // 255, (i1 * tb) // 255, 255)
    elif data_fmt == 1:  # I8
        p = 0
        for ty in range(0, h, 4):
            for tx in range(0, w, 8):
                for y in range(4):
                    for x in range(8):
                        if p >= n:
                            break
                        i = data[p]
                        p += 1
                        put(tx + x, ty + y, (i * tr) // 255, (i * tg) // 255, (i * tb) // 255, 255)
    elif data_fmt == 2:  # IA4
        p = 0
        for ty in range(0, h, 4):
            for tx in range(0, w, 8):
                for y in range(4):
                    for x in range(8):
                        if p >= n:
                            break
                        byte = data[p]
                        p += 1
                        a = ((byte >> 4) & 0xF) * 17
                        i = (byte & 0xF) * 17
                        put(tx + x, ty + y, (i * tr) // 255, (i * tg) // 255, (i * tb) // 255, a)
    elif data_fmt == 3:  # IA8
        p = 0
        for ty in range(0, h, 4):
            for tx in range(0, w, 4):
                for y in range(4):
                    for x in range(4):
                        if p + 1 >= n:
                            break
                        a = data[p]
                        i = data[p + 1]
                        p += 2
                        put(tx + x, ty + y, (i * tr) // 255, (i * tg) // 255, (i * tb) // 255, a)
    elif data_fmt == 4:  # RGB565
        p = 0
        for ty in range(0, h, 4):
            for tx in range(0, w, 4):
                for y in range(4):
                    for x in range(4):
                        if p + 1 >= n:
                            break
                        v = (data[p] << 8) | data[p + 1]
                        p += 2
                        put(tx + x, ty + y, *_rgb565_to_rgba(v))
    elif data_fmt == 5:  # RGB5A3
        p = 0
        for ty in range(0, h, 4):
            for tx in range(0, w, 4):
                for y in range(4):
                    for x in range(4):
                        if p + 1 >= n:
                            break
                        v = (data[p] << 8) | data[p + 1]
                        p += 2
                        put(tx + x, ty + y, *_rgb5a3_to_rgba(v))
    elif data_fmt == 6:  # RGBA8
        p = 0
        for ty in range(0, h, 4):
            for tx in range(0, w, 4):
                if p + 64 > n:
                    break
                ar = data[p:p + 32]
                gb = data[p + 32:p + 64]
                p += 64
                for y in range(4):
                    for x in range(4):
                        k = (y * 4 + x) * 2
                        put(tx + x, ty + y, ar[k + 1], gb[k], gb[k + 1], ar[k])
    elif data_fmt == 7:  # CMPR (GX DXT1)
        p = 0
        for ty in range(0, h, 8):
            for tx in range(0, w, 8):
                for sub in range(4):
                    if p + 8 > n:
                        break
                    c0, c1 = struct.unpack_from(">HH", data, p)
                    bits = struct.unpack_from(">I", data, p + 4)[0]
                    p += 8
                    r0, g0, b0, _ = _rgb565_to_rgba(c0)
                    r1, g1, b1, _ = _rgb565_to_rgba(c1)
                    if c0 > c1:
                        pal = (
                            (r0, g0, b0, 255),
                            (r1, g1, b1, 255),
                            ((2 * r0 + r1) // 3, (2 * g0 + g1) // 3, (2 * b0 + b1) // 3, 255),
                            ((r0 + 2 * r1) // 3, (g0 + 2 * g1) // 3, (b0 + 2 * b1) // 3, 255),
                        )
                    else:
                        pal = (
                            (r0, g0, b0, 255),
                            (r1, g1, b1, 255),
                            ((r0 + r1) // 2, (g0 + g1) // 2, (b0 + b1) // 2, 255),
                            (0, 0, 0, 0),
                        )
                    sx = tx + (sub & 1) * 4
                    sy = ty + (sub >> 1) * 4
                    for py in range(4):
                        yy = sy + py
                        if yy >= h:
                            continue
                        row_off = yy * w
                        sh_base = 30 - py * 8
                        for px in range(4):
                            xx = sx + px
                            if xx >= w:
                                continue
                            ci = (bits >> (sh_base - px * 2)) & 3
                            pr, pg, pb, pa = pal[ci]
                            idx = (row_off + xx) * 4
                            out[idx] = pr
                            out[idx + 1] = pg
                            out[idx + 2] = pb
                            out[idx + 3] = pa
    elif data_fmt in (9, 10, 11):  # CI palettes
        if not pal_data:
            return None
        pal_rgba = []
        if data_fmt == 9:
            pal_rgba = [_rgb565_to_rgba(v) for v in pal_data]
        elif data_fmt == 10:
            pal_rgba = [_rgb5a3_to_rgba(v) for v in pal_data]
        else:
            stride_pal = (pal_size + 0xF) & ~0xF
            for i in range(pal_size):
                v0 = pal_data[i] if i < len(pal_data) else 0
                v1 = pal_data[stride_pal + i] if stride_pal + i < len(pal_data) else 0
                pal_rgba.append((v0 & 0xFF, (v1 >> 8) & 0xFF, v1 & 0xFF, (v0 >> 8) & 0xFF))
        if not pal_rgba:
            return None
        plen = len(pal_rgba)
        p = 0
        if pix_size < 8:
            for ty in range(0, h, 8):
                for tx in range(0, w, 8):
                    for y in range(8):
                        for x in range(0, 8, 2):
                            if p >= n:
                                break
                            byte = data[p]
                            p += 1
                            put(tx + x, ty + y, *pal_rgba[((byte >> 4) & 0xF) % plen])
                            put(tx + x + 1, ty + y, *pal_rgba[(byte & 0xF) % plen])
        else:
            for ty in range(0, h, 4):
                for tx in range(0, w, 8):
                    for y in range(4):
                        for x in range(8):
                            if p >= n:
                                break
                            ci = data[p]
                            p += 1
                            put(tx + x, ty + y, *pal_rgba[ci % plen])
    else:
        return None
    return out


# ---------------------------------------------------------------------------
# Matrix & Vector Helpers
# ---------------------------------------------------------------------------

def mat4_mul(A, B):
    return [
        [A[r][0] * B[0][c] + A[r][1] * B[1][c] + A[r][2] * B[2][c] + A[r][3] * B[3][c] for c in range(4)]
        for r in range(4)
    ]


def mat4_trs(pos, rot_deg, scl):
    rx, ry, rz = math.radians(rot_deg[0]), math.radians(rot_deg[1]), math.radians(rot_deg[2])
    cx, sx = math.cos(rx), math.sin(rx)
    cy, sy = math.cos(ry), math.sin(ry)
    cz, sz = math.cos(rz), math.sin(rz)
    r00 = cz * cy
    r01 = cz * sy * sx - sz * cx
    r02 = cz * sy * cx + sz * sx
    r10 = sz * cy
    r11 = sz * sy * sx + cz * cx
    r12 = sz * sy * cx - cz * sx
    r20 = -sy
    r21 = cy * sx
    r22 = cy * cx
    sx_, sy_, sz_ = scl[0], scl[1], scl[2]
    return [
        [r00 * sx_, r01 * sy_, r02 * sz_, pos[0]],
        [r10 * sx_, r11 * sy_, r12 * sz_, pos[1]],
        [r20 * sx_, r21 * sy_, r22 * sz_, pos[2]],
        [0.0, 0.0, 0.0, 1.0],
    ]


def mat4_inv_affine(M):
    a, b, c = M[0][0], M[0][1], M[0][2]
    d, e, f = M[1][0], M[1][1], M[1][2]
    g, h, i = M[2][0], M[2][1], M[2][2]
    c00 = e * i - f * h
    c01 = -(d * i - f * g)
    c02 = d * h - e * g
    det = a * c00 + b * c01 + c * c02
    if abs(det) < 1e-12:
        return [[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]]
    inv = 1.0 / det
    r00, r01, r02 = c00 * inv, -(b * i - c * h) * inv, (b * f - c * e) * inv
    r10, r11, r12 = c01 * inv, (a * i - c * g) * inv, -(a * f - c * d) * inv
    r20, r21, r22 = c02 * inv, -(a * h - b * g) * inv, (a * e - b * d) * inv
    return [[r00, r01, r02, 0], [r10, r11, r12, 0], [r20, r21, r22, 0], [0, 0, 0, 1]]


def mat4_pt(M, v):
    x, y, z = v
    return (
        M[0][0] * x + M[0][1] * y + M[0][2] * z + M[0][3],
        M[1][0] * x + M[1][1] * y + M[1][2] * z + M[1][3],
        M[2][0] * x + M[2][1] * y + M[2][2] * z + M[2][3],
    )


def mat4_nrm(invM, n):
    x, y, z = n
    nx = invM[0][0] * x + invM[1][0] * y + invM[2][0] * z
    ny = invM[0][1] * x + invM[1][1] * y + invM[2][1] * z
    nz = invM[0][2] * x + invM[1][2] * y + invM[2][2] * z
    ln = math.sqrt(nx * nx + ny * ny + nz * nz)
    return (nx / ln, ny / ln, nz / ln) if ln > 1e-8 else (0.0, 1.0, 0.0)


# ---------------------------------------------------------------------------
# Board Spaces Parser (slot 0 — exact mirror of src/game/board/space.c)
# ---------------------------------------------------------------------------

def parse_board_spaces(raw):
    if not raw or len(raw) < 4:
        return []
    cnt = struct.unpack_from(">I", raw, 0)[0]
    if cnt <= 0 or cnt > 256:
        return []
    off = 4
    spaces = []
    for i in range(cnt):
        if off + 44 > len(raw):
            break
        px, py, pz, rx, ry, rz, sx, sy, sz, flag, stype, lcnt = struct.unpack_from(">9fIHH", raw, off)
        off += 44
        links = []
        for j in range(lcnt):
            if off + 2 > len(raw):
                break
            lnk = struct.unpack_from(">H", raw, off)[0] + 1
            off += 2
            if j < 4 and 1 <= lnk <= cnt and lnk not in links:
                links.append(lnk)
        if stype == 8:
            stype = 1
        spaces.append({
            "id": i + 1,
            "x": round(px, 1),
            "y": round(py, 1),
            "z": round(pz, 1),
            "type": stype,
            "links": links,
            "flag": flag,
            "start": bool(flag & 0x80000000),
        })
    # Ensure start space has a link if empty (MP3 quirk from mp3board.c:1188)
    for sp in spaces:
        if sp["start"] and not sp["links"] and len(spaces) >= 1:
            sp["links"] = [1]
    return spaces


# ---------------------------------------------------------------------------
# HSF Static Board Mesh Extractor
# ---------------------------------------------------------------------------

SKY_KEYWORDS = ("sky", "sora", "cloud", "kumo", "dome", "haikei", "starbg", "spacebg", "enkei")


def extract_hsf_into(raw, out_dir, tex_list, vertices_out, indices_out, submeshes_out, space_bounds, slot_idx):
    if len(raw) < 176 or raw[:8] != b"HSFV037\x00":
        return 0
    secs = {nm: struct.unpack_from(">ii", raw, 8 + i * 8) for i, nm in enumerate(HSF_SECTION_ORDER)}
    str_ofs = secs["string"][0]
    sym_ofs, sym_cnt = secs["symbol"]

    def get_str(o):
        if o < 0 or str_ofs + o >= len(raw):
            return ""
        end = raw.find(b"\x00", str_ofs + o)
        return raw[str_ofs + o:(end if end >= 0 else len(raw))].decode("latin1", errors="replace")

    def get_sym(idx):
        return struct.unpack_from(">I", raw, sym_ofs + idx * 4)[0] if 0 <= idx < sym_cnt else 0

    skel_ofs, skel_cnt = secs["skeleton"]
    skel_override = {}
    for i in range(skel_cnt):
        o = skel_ofs + i * 40
        skel_override[get_str(struct.unpack_from(">I", raw, o)[0])] = struct.unpack_from(">9f", raw, o + 4)

    obj_ofs, obj_cnt = secs["object"]
    objs = []
    for i in range(obj_cnt):
        o = obj_ofs + i * HSF_OBJ_SIZE
        nm_o, otype, _, flags = struct.unpack_from(">IIII", raw, o)
        parent = struct.unpack_from(">i", raw, o + 0x10)[0]
        base = struct.unpack_from(">9f", raw, o + 0x1C)
        name = get_str(nm_o)
        xf = skel_override.get(name, base)
        mi = None
        if otype == 2:
            f_i, v_i, n_i, c_i, st_i, m_i, a_i = struct.unpack_from(">iiiiiii", raw, o + 0x104)
            mi = {"face": f_i, "vertex": v_i, "normal": n_i, "color": c_i, "st": st_i}
        objs.append({"idx": i, "name": name, "type": otype, "flags": flags, "parent": parent, "xf": xf, "mi": mi})

    visited = [False] * obj_cnt
    topo = []

    def visit(idx):
        if visited[idx]:
            return
        p = objs[idx]["parent"]
        if 0 <= p < obj_cnt and not visited[p]:
            visit(p)
        visited[idx] = True
        topo.append(idx)

    for i in range(obj_cnt):
        visit(i)

    bind_world = [None] * obj_cnt
    for idx in topo:
        ob = objs[idx]
        xf = ob["xf"]
        M = mat4_trs(xf[0:3], xf[3:6], xf[6:9])
        p = ob["parent"]
        bind_world[idx] = mat4_mul(bind_world[p], M) if 0 <= p < obj_cnt else M

    # Palettes & Bitmaps -> PNG files on disk
    pal_ofs, pal_cnt = secs["palette"]
    palettes = []
    if pal_cnt > 0:
        pal_base = pal_ofs + pal_cnt * 16
        for i in range(pal_cnt):
            _, _, psize, dofs = struct.unpack_from(">IiII", raw, pal_ofs + i * 16)
            avail = max(0, (len(raw) - (pal_base + dofs)) // 2)
            cnt_read = min(avail, max(psize, ((psize + 0xF) & ~0xF) * 2))
            vals = struct.unpack_from(">%dH" % cnt_read, raw, pal_base + dofs) if cnt_read > 0 else ()
            palettes.append((psize, vals))

    bmp_ofs, bmp_cnt = secs["bitmap"]
    local_tex_map = {}  # local bmp_idx -> global tex_idx
    if bmp_cnt > 0:
        bmp_base = bmp_ofs + bmp_cnt * 32
        for i in range(bmp_cnt):
            o = bmp_ofs + i * 32
            nm_o, max_lod, dfmt, psize, sx, sy, palsz = struct.unpack_from(">IIBBhhh", raw, o)
            tint = struct.unpack_from(">4B", raw, o + 0x10)
            pal_idx, _, dofs = struct.unpack_from(">iII", raw, o + 0x14)
            pal_vals = None
            if 0 <= pal_idx < len(palettes):
                pal_vals = palettes[pal_idx][1]
                if palsz <= 0:
                    palsz = palettes[pal_idx][0]
            if sx <= 0 or sy <= 0 or sx > 2048 or sy > 2048:
                continue
            rgba = decode_gx_bitmap(dfmt, psize, sx, sy, raw[bmp_base + dofs:], pal_vals, palsz, tint)
            if rgba is None:
                continue
            g_idx = len(tex_list)
            fname = f"tex_{g_idx}.png"
            png_bytes = encode_png_rgba(sx, sy, rgba)
            with open(os.path.join(out_dir, fname), "wb") as f:
                f.write(png_bytes)
            has_alpha = any(rgba[k] < 245 for k in range(3, len(rgba), 4))
            tex_list.append({
                "idx": g_idx, "file": fname, "width": sx, "height": sy, "fmt": dfmt,
                "hasAlpha": has_alpha,
                "_rgba": rgba,  # stripped before JSON save
            })
            local_tex_map[i] = g_idx

    # Attributes & Materials
    attr_ofs, attr_cnt = secs["attribute"]
    attributes = []
    for i in range(attr_cnt):
        o = attr_ofs + i * 132
        sx, sy, tx, ty = struct.unpack_from(">4f", raw, o + 0x28)
        wrap_s, wrap_t = struct.unpack_from(">II", raw, o + 0x64)
        bmp_idx = struct.unpack_from(">i", raw, o + 0x80)[0]
        attributes.append({
            "scale": [sx if sx != 0.0 else 1.0, sy if sy != 0.0 else 1.0],
            "trans": [tx, ty],
            "wrapS": 1 if wrap_s == 1 else 0,
            "wrapT": 1 if wrap_t == 1 else 0,
            "bitmap": local_tex_map.get(bmp_idx, -1),
        })

    mat_ofs, mat_cnt = secs["material"]
    materials = []
    for i in range(mat_cnt):
        o = mat_ofs + i * 60
        nm_o = struct.unpack_from(">I", raw, o)[0]
        _, vtx_mode = struct.unpack_from(">HB", raw, o + 0x08)
        col_rgb = struct.unpack_from(">3B", raw, o + 0x0E)
        inv_alpha = struct.unpack_from(">f", raw, o + 0x1C)[0]
        mflags, anum, asym = struct.unpack_from(">III", raw, o + 0x30)
        tex_idx = -1
        wrap_s = wrap_t = 0
        uv_scale = [1.0, 1.0]
        uv_trans = [0.0, 0.0]
        if anum > 0:
            aidx = get_sym(asym)
            if 0 <= aidx < len(attributes):
                at = attributes[aidx]
                tex_idx = at["bitmap"]
                wrap_s, wrap_t = at["wrapS"], at["wrapT"]
                uv_scale, uv_trans = at["scale"], at["trans"]
        materials.append({
            "name": get_str(nm_o),
            "vtxMode": vtx_mode,
            "color": [round(col_rgb[0] / 255.0, 3), round(col_rgb[1] / 255.0, 3), round(col_rgb[2] / 255.0, 3)],
            "alpha": round(max(0.0, min(1.0, 1.0 - inv_alpha)), 3),
            "nocull": bool(mflags & 2),
            "texture": tex_idx,
            "wrapS": wrap_s,
            "wrapT": wrap_t,
            "uvScale": uv_scale,
            "uvTrans": uv_trans,
        })

    has_global_cenv = secs["cenv"][1] > 0

    def parse_vec_bufs(sec_name, elem_fmt, elem_size):
        bofs, bcnt = secs[sec_name]
        if bcnt <= 0:
            return []
        dbase = bofs + bcnt * 12
        out = []
        stride = len(elem_fmt)
        for i in range(bcnt):
            _, cnt, dofs = struct.unpack_from(">IiI", raw, bofs + i * 12)
            start = dbase + dofs
            if cnt <= 0 or start + cnt * elem_size > len(raw):
                out.append([])
                continue
            vals = struct.unpack_from(">" + elem_fmt * cnt, raw, start)
            out.append([vals[k:k + stride] for k in range(0, len(vals), stride)])
        return out

    vtx_bufs = parse_vec_bufs("vertex", "fff", 12)
    if has_global_cenv:
        nrm_bufs = parse_vec_bufs("normal", "fff", 12)
    else:
        raw_s8 = parse_vec_bufs("normal", "bbb", 3)
        nrm_bufs = []
        for nb in raw_s8:
            conv = []
            for nx, ny, nz in nb:
                ln = math.sqrt(nx * nx + ny * ny + nz * nz)
                conv.append((nx / ln, ny / ln, nz / ln) if ln > 1e-6 else (0.0, 1.0, 0.0))
            nrm_bufs.append(conv)
    st_bufs = parse_vec_bufs("st", "ff", 8)
    clr_bufs = parse_vec_bufs("color", "BBBB", 4)

    face_ofs, face_cnt = secs["face"]
    face_hdrs = []
    strip_base = 0
    if face_cnt > 0:
        face_data_base = face_ofs + face_cnt * 12
        for i in range(face_cnt):
            _, fcnt, dofs = struct.unpack_from(">IiI", raw, face_ofs + i * 12)
            fstart = face_data_base + dofs
            face_hdrs.append((fcnt, fstart))
            strip_base = fstart + fcnt * 48

    # Space extent heuristic for tagging sky domes so overhead camera isn't blocked
    sp_max_y = space_bounds["max"][1] if space_bounds else 1000.0
    sp_rad = space_bounds["radius"] if space_bounds else 3500.0
    sp_cx = space_bounds["center"][0] if space_bounds else 0.0
    sp_cz = space_bounds["center"][2] if space_bounds else 0.0

    tris_added = 0
    for ob in objs:
        if ob["type"] != 2 or ob["mi"] is None or (ob["flags"] & 0x0400):
            continue
        mi = ob["mi"]
        if not (0 <= mi["face"] < len(face_hdrs)) or not (0 <= mi["vertex"] < len(vtx_bufs)):
            continue
        fcnt, fstart = face_hdrs[mi["face"]]
        vbuf = vtx_bufs[mi["vertex"]]
        if fcnt <= 0 or not vbuf:
            continue
        nbuf = nrm_bufs[mi["normal"]] if 0 <= mi["normal"] < len(nrm_bufs) else []
        sbuf = st_bufs[mi["st"]] if 0 <= mi["st"] < len(st_bufs) else []
        cbuf = clr_bufs[mi["color"]] if 0 <= mi["color"] < len(clr_bufs) else []

        M = bind_world[ob["idx"]]
        invM = mat4_inv_affine(M)
        v_world = [mat4_pt(M, p) for p in vbuf]
        n_world = [mat4_nrm(invM, n) for n in nbuf]

        # Classify if this object is a sky/enclosing dome (never tag spatial board chunks that overlap playable spaces!)
        nm_low = ob["name"].lower()
        max_y_obj = max(p[1] for p in v_world)
        min_y_obj = min(p[1] for p in v_world)
        r_vals = [math.hypot(p[0] - sp_cx, p[2] - sp_cz) for p in v_world]
        max_r_obj = max(r_vals)
        min_r_obj = min(r_vals)
        is_chunk_node = nm_low.startswith("c") and nm_low.count("_") == 2
        is_sky_obj = (
            any(kw in nm_low for kw in SKY_KEYWORDS)
            or (not is_chunk_node and min_r_obj > sp_rad * 1.10 and (
                (max_y_obj > sp_max_y + 2400.0 and max_r_obj > max(4200.0, sp_rad * 1.45))
                or (max_r_obj > max(6500.0, sp_rad * 2.1) and (max_y_obj - min_y_obj) > 2000.0)
            ))
        )

        mat_groups = {}
        for fi in range(fcnt):
            fo = fstart + fi * 48
            ftype, fmat = struct.unpack_from(">hh", raw, fo)
            ptype = ftype & 7
            mat_idx = fmat & 0xFFF
            tris = mat_groups.setdefault(mat_idx, [])
            if ptype == 2:
                inds = struct.unpack_from(">12h", raw, fo + 4)
                tris.append((inds[0:4], inds[4:8], inds[8:12]))
            elif ptype == 3:
                inds = struct.unpack_from(">16h", raw, fo + 4)
                tris.append((inds[0:4], inds[4:8], inds[12:16]))
                tris.append((inds[0:4], inds[12:16], inds[8:12]))
            elif ptype == 4:
                inds = struct.unpack_from(">12h", raw, fo + 4)
                scount, sidx = struct.unpack_from(">II", raw, fo + 0x1C)
                seq = [inds[0:4], inds[8:12], inds[4:8]]
                so = strip_base + sidx * 8
                for si in range(scount):
                    if so + si * 8 + 8 <= len(raw):
                        seq.append(struct.unpack_from(">4h", raw, so + si * 8))
                for k in range(len(seq) - 2):
                    a, b, c = seq[k], seq[k + 1], seq[k + 2]
                    if a[0] == b[0] or b[0] == c[0] or a[0] == c[0]:
                        continue
                    tris.append((a, b, c) if (k & 1) else (a, c, b))

        for mat_idx, tris in mat_groups.items():
            if not tris:
                continue
            mat_obj = materials[mat_idx] if 0 <= mat_idx < len(materials) else {
                "name": "", "vtxMode": 1, "color": [0.85, 0.85, 0.85], "alpha": 1.0,
                "nocull": False, "texture": -1, "wrapS": 0, "wrapT": 0,
                "uvScale": [1.0, 1.0], "uvTrans": [0.0, 0.0],
            }
            use_vcol = bool(mat_obj["vtxMode"] == 5 and cbuf)
            us, vs = mat_obj["uvScale"]
            ut, vt = mat_obj["uvTrans"]
            vert_map = {}
            idx_start = len(indices_out)

            for tri in tris:
                tri_vi = []
                valid = True
                for corner in tri:
                    vi, ni, ci, sti = corner
                    if not (0 <= vi < len(v_world)):
                        valid = False
                        break
                    key = (vi, ni, ci if use_vcol else -1, sti)
                    out_v = vert_map.get(key)
                    if out_v is None:
                        p = v_world[vi]
                        n = n_world[ni] if 0 <= ni < len(n_world) else (0.0, 1.0, 0.0)
                        st = sbuf[sti] if 0 <= sti < len(sbuf) else (0.0, 0.0)
                        u = st[0] * us + ut
                        v = st[1] * vs + vt
                        if use_vcol and 0 <= ci < len(cbuf):
                            col = cbuf[ci]
                        else:
                            col = (255, 255, 255, 255)
                        out_v = len(vertices_out)
                        vert_map[key] = out_v
                        vertices_out.append((p[0], p[1], p[2], n[0], n[1], n[2], u, v, col[0], col[1], col[2], col[3]))
                    tri_vi.append(out_v)
                if valid:
                    indices_out.extend(tri_vi)
                    tris_added += 1

            idx_count = len(indices_out) - idx_start
            if idx_count > 0:
                t_info = tex_list[mat_obj["texture"]] if 0 <= mat_obj["texture"] < len(tex_list) else None
                is_translucent = bool(mat_obj["alpha"] < 0.98 or (t_info and t_info.get("hasAlpha")))
                submeshes_out.append({
                    "name": f"s{slot_idx}_{ob['name']}_{mat_idx}",
                    "indexOffset": idx_start,
                    "indexCount": idx_count,
                    "texture": mat_obj["texture"],
                    "color": mat_obj["color"],
                    "alpha": mat_obj["alpha"],
                    "nocull": mat_obj["nocull"],
                    "wrapS": mat_obj["wrapS"],
                    "wrapT": mat_obj["wrapT"],
                    "isSky": is_sky_obj or ("sky" in mat_obj["name"].lower()),
                    "translucent": is_translucent,
                })
    return tris_added


# ---------------------------------------------------------------------------
# Software Top-Down Orthographic Baker (for HSF 3D boards -> overhead.png)
# ---------------------------------------------------------------------------

def bake_overhead_png(vertices, indices, submeshes, tex_list, space_bounds, out_path, w=512, h=384):
    """Render a real top-down orthographic textured image of the 3D board into overhead.png."""
    rgba = bytearray(w * h * 4)
    # Dark obsidian-slate backdrop
    for i in range(0, len(rgba), 4):
        rgba[i] = 18
        rgba[i + 1] = 12
        rgba[i + 2] = 28
        rgba[i + 3] = 255
    zbuf = [-1e9] * (w * h)

    # Frame around playable spaces with generous margin
    if space_bounds:
        cx = space_bounds["center"][0]
        cz = space_bounds["center"][2]
        span_x = max(1200.0, (space_bounds["max"][0] - space_bounds["min"][0]) * 1.38)
        span_z = max(900.0, (space_bounds["max"][2] - space_bounds["min"][2]) * 1.38)
    else:
        cx = cz = 0.0
        span_x = span_z = 6000.0

    scale = min((w - 16) / span_x, (h - 16) / span_z)
    ox = w * 0.5 - cx * scale
    oy = h * 0.5 - cz * scale

    # Render opaque submeshes first, then translucent overlays (alpha-blended without writing zbuf)
    ordered_sms = [sm for sm in submeshes if not sm.get("translucent")] + [sm for sm in submeshes if sm.get("translucent")]
    for sm in ordered_sms:
        if sm.get("isSky") or sm.get("alpha", 1.0) < 0.15:
            continue
        is_trans = bool(sm.get("translucent"))
        mat_alpha = sm.get("alpha", 1.0)
        t_idx = sm["texture"]
        tex = tex_list[t_idx] if 0 <= t_idx < len(tex_list) else None
        t_rgba = tex["_rgba"] if tex else None
        tw = tex["width"] if tex else 0
        th = tex["height"] if tex else 0
        mc = sm["color"]
        mr, mg, mb = mc[0], mc[1], mc[2]
        wrap_s = sm.get("wrapS", 0)
        wrap_t = sm.get("wrapT", 0)

        i0 = sm["indexOffset"]
        i1 = i0 + sm["indexCount"]
        for k in range(i0, i1, 3):
            va = vertices[indices[k]]
            vb = vertices[indices[k + 1]]
            vc = vertices[indices[k + 2]]

            # Project XZ -> screen pixel
            ax, ay = va[0] * scale + ox, va[2] * scale + oy
            bx, by = vb[0] * scale + ox, vb[2] * scale + oy
            cx_, cy_ = vc[0] * scale + ox, vc[2] * scale + oy

            minx = max(0, int(min(ax, bx, cx_)))
            maxx = min(w - 1, int(max(ax, bx, cx_)) + 1)
            miny = max(0, int(min(ay, by, cy_)))
            maxy = min(h - 1, int(max(ay, by, cy_)) + 1)
            if minx > maxx or miny > maxy:
                continue

            denom = (by - cy_) * (ax - cx_) + (cx_ - bx) * (ay - cy_)
            if abs(denom) < 1e-4:
                continue
            inv_d = 1.0 / denom

            # Flat directional lighting boost from average normal
            ny = max(0.35, min(1.0, (va[4] + vb[4] + vc[4]) * 0.333 * 0.55 + 0.55))
            # Vertex color tint
            vcr = (va[8] + vb[8] + vc[8]) * (1.0 / 765.0)
            vcg = (va[9] + vb[9] + vc[9]) * (1.0 / 765.0)
            vcb = (va[10] + vb[10] + vc[10]) * (1.0 / 765.0)
            fr = ny * mr * vcr
            fg = ny * mg * vcg
            fb = ny * mb * vcb

            for py in range(miny, maxy + 1):
                pyf = py + 0.5
                row_i = py * w
                for px in range(minx, maxx + 1):
                    pxf = px + 0.5
                    w0 = ((by - cy_) * (pxf - cx_) + (cx_ - bx) * (pyf - cy_)) * inv_d
                    if w0 < -1e-4:
                        continue
                    w1 = ((cy_ - ay) * (pxf - cx_) + (ax - cx_) * (pyf - cy_)) * inv_d
                    if w1 < -1e-4:
                        continue
                    w2 = 1.0 - w0 - w1
                    if w2 < -1e-4:
                        continue
                    yv = w0 * va[1] + w1 * vb[1] + w2 * vc[1]
                    if space_bounds and yv > space_bounds["max"][1] + 950.0 and abs(va[4] + vb[4] + vc[4]) > 1.2:
                        # Skip high indoor atrium ceilings/roof beams directly above the top playable floor in overhead 2D map
                        if max(abs(va[0] - cx), abs(vb[0] - cx)) < span_x * 0.48 and max(abs(va[2] - cz), abs(vb[2] - cz)) < span_z * 0.48:
                            continue
                    pidx = row_i + px
                    if yv <= zbuf[pidx]:
                        continue
                    if t_rgba is not None:
                        u = w0 * va[6] + w1 * vb[6] + w2 * vc[6]
                        v = w0 * va[7] + w1 * vb[7] + w2 * vc[7]
                        u = (u % 1.0) if wrap_s else max(0.0, min(0.9999, u))
                        v = (v % 1.0) if wrap_t else max(0.0, min(0.9999, v))
                        tx_ = int(u * tw) % tw
                        ty_ = int(v * th) % th
                        ti = (ty_ * tw + tx_) * 4
                        ta = (t_rgba[ti + 3] / 255.0) * mat_alpha
                        if ta < 0.12:
                            continue
                        r = min(255, int(t_rgba[ti] * fr))
                        g = min(255, int(t_rgba[ti + 1] * fg))
                        b = min(255, int(t_rgba[ti + 2] * fb))
                    else:
                        ta = mat_alpha
                        r = min(255, int(255 * fr))
                        g = min(255, int(255 * fg))
                        b = min(255, int(255 * fb))
                    o4 = pidx * 4
                    if is_trans and ta < 0.95:
                        inv_a = 1.0 - ta
                        rgba[o4] = int(r * ta + rgba[o4] * inv_a)
                        rgba[o4 + 1] = int(g * ta + rgba[o4 + 1] * inv_a)
                        rgba[o4 + 2] = int(b * ta + rgba[o4 + 2] * inv_a)
                        rgba[o4 + 3] = 255
                    else:
                        zbuf[pidx] = yv
                        rgba[o4] = r
                        rgba[o4 + 1] = g
                        rgba[o4 + 2] = b
                        rgba[o4 + 3] = 255

    with open(out_path, "wb") as f:
        f.write(encode_png_rgba(w, h, rgba))


# ---------------------------------------------------------------------------
# HD Picture Board Extractor (MP1 / MP2 / MP3: MP3C / MP3B + CAM1 -> 3D Mesh)
# ---------------------------------------------------------------------------

def decode_mp3_picture(pic_raw):
    if not pic_raw or len(pic_raw) < 32:
        return 0, 0, None
    tag = pic_raw[:4]
    if tag == b"MP3C":
        cols, rows, tw, th = struct.unpack_from(">4H", pic_raw, 4)
        full_w, full_h = cols * tw, rows * th
        tile_bytes = (tw * th) // 2
        out = bytearray(full_w * full_h * 4)
        for r in range(rows):
            for c in range(cols):
                idx = r * cols + c
                off = 32 + idx * tile_bytes
                tile_rgba = decode_gx_bitmap(7, 4, tw, th, pic_raw[off:off + tile_bytes])
                if tile_rgba is None:
                    continue
                for y in range(th):
                    src_i = y * tw * 4
                    dst_i = ((r * th + y) * full_w + c * tw) * 4
                    out[dst_i:dst_i + tw * 4] = tile_rgba[src_i:src_i + tw * 4]
        return full_w, full_h, out
    if tag == b"MP3B":
        full_w, full_h, tw, th = struct.unpack_from(">4H", pic_raw, 4)
        cols = full_w // tw
        rows = full_h // th
        tile_bytes = tw * th * 2
        out = bytearray(full_w * full_h * 4)
        for r in range(rows):
            for c in range(cols):
                idx = r * cols + c
                off = 32 + idx * tile_bytes
                tile_rgba = decode_gx_bitmap(4, 16, tw, th, pic_raw[off:off + tile_bytes])
                if tile_rgba is None:
                    continue
                for y in range(th):
                    src_i = y * tw * 4
                    dst_i = ((r * th + y) * full_w + c * tw) * 4
                    out[dst_i:dst_i + tw * 4] = tile_rgba[src_i:src_i + tw * 4]
        return full_w, full_h, out
    return 0, 0, None


def build_pic3d_mesh(cam_raw, spaces):
    """Project the MP1/MP2/MP3 picture camera frustum onto ground plane y=ground_y as a 16x12 3D grid."""
    if cam_raw and len(cam_raw) >= 40 and cam_raw[:4] == b"CAM1":
        pic_w, pic_h, fov, ex, ey, ez, lx, ly, lz = struct.unpack_from(">9f", cam_raw, 4)
    else:
        pic_w, pic_h, fov = 1152.0, 864.0, 15.0
        ex, ey, ez = 0.0, 15000.0, 15000.0
        lx, ly, lz = 0.0, 0.0, 0.0

    # Camera basis matching mp3board.c PicCamSet
    zx, zy, zz = lx - ex, ly - ey, lz - ez
    zlen = math.sqrt(zx * zx + zy * zy + zz * zz) or 1.0
    zx, zy, zz = zx / zlen, zy / zlen, zz / zlen
    # camX = normalize(camZ x (0, 1, 0)) = (-zz, 0, zx)
    xx, xy, xz = -zz, 0.0, zx
    xlen = math.sqrt(xx * xx + xz * xz) or 1.0
    xx, xy, xz = xx / xlen, 0.0, xz / xlen
    # camY = camX x camZ
    yx = xy * zz - xz * zy
    yy = xz * zx - xx * zz
    yz = xx * zy - xy * zx

    focal = (pic_h * 0.5) / math.tan(math.radians(fov * 0.5))
    ys = sorted(s["y"] for s in spaces) if spaces else [0.0]
    ground_y = ys[0] - 4.0  # sit cleanly just beneath all board spaces

    # Subdivided 16x12 grid so perspective homography across the board plane has zero warp!
    cols, rows = 16, 12
    vertices = []
    for r in range(rows + 1):
        v = r / rows
        py = v * pic_h
        dy_cam = (pic_h * 0.5 - py) / focal
        for c in range(cols + 1):
            u = c / cols
            px = u * pic_w
            dx_cam = (px - pic_w * 0.5) / focal
            # Ray dir in world space: camZ + dx_cam * camX + dy_cam * camY
            rx = zx + dx_cam * xx + dy_cam * yx
            ry = zy + dx_cam * xy + dy_cam * yy
            rz = zz + dx_cam * xz + dy_cam * yz
            t = (ground_y - ey) / ry if abs(ry) > 1e-6 else 10000.0
            wx = ex + rx * t
            wz = ez + rz * t
            vertices.append((wx, ground_y, wz, 0.0, 1.0, 0.0, u, v, 255, 255, 255, 255))

    indices = []
    stride = cols + 1
    for r in range(rows):
        for c in range(cols):
            i0 = r * stride + c
            i1 = i0 + 1
            i2 = i0 + stride
            i3 = i2 + 1
            indices.extend([i0, i2, i1, i1, i2, i3])

    submeshes = [{
        "name": "board_picture_plane",
        "indexOffset": 0,
        "indexCount": len(indices),
        "texture": 0,
        "color": [1.0, 1.0, 1.0],
        "alpha": 1.0,
        "nocull": True,
        "wrapS": 0,
        "wrapT": 0,
        "isSky": False,
    }]
    return vertices, indices, submeshes, {
        "picW": pic_w, "picH": pic_h, "fov": fov,
        "eye": [round(ex, 1), round(ey, 1), round(ez, 1)],
        "look": [round(lx, 1), round(ly, 1), round(lz, 1)],
    }


# ---------------------------------------------------------------------------
# Compact Binary Mesh Writer (BM3D v1: 36B/vertex + u32 indices)
# ---------------------------------------------------------------------------

def write_mesh_bin(path, vertices, indices):
    v_cnt = len(vertices)
    i_cnt = len(indices)
    buf = bytearray(16 + v_cnt * 36 + i_cnt * 4)
    struct.pack_into("<4sIII", buf, 0, b"BM3D", 1, v_cnt, i_cnt)
    off = 16
    pack_v = struct.Struct("<8f4B").pack_into
    for v in vertices:
        pack_v(buf, off, *v)
        off += 36
    if i_cnt > 0:
        struct.pack_into("<%dI" % i_cnt, buf, off, *indices)
    with open(path, "wb") as f:
        f.write(buf)
    return len(buf)


def compute_bounds_from_spaces(spaces, vertices):
    pts = [(s["x"], s["y"], s["z"]) for s in spaces] if spaces else [(v[0], v[1], v[2]) for v in vertices]
    if not pts:
        return {"min": [-1000, 0, -1000], "max": [1000, 100, 1000], "center": [0, 50, 0], "radius": 1414.0}
    mn = [min(p[a] for p in pts) for a in range(3)]
    mx = [max(p[a] for p in pts) for a in range(3)]
    ctr = [(mn[a] + mx[a]) * 0.5 for a in range(3)]
    rad = max(math.sqrt((p[0] - ctr[0]) ** 2 + (p[1] - ctr[1]) ** 2 + (p[2] - ctr[2]) ** 2) for p in pts)
    return {
        "min": [round(x, 1) for x in mn],
        "max": [round(x, 1) for x in mx],
        "center": [round(x, 1) for x in ctr],
        "radius": round(max(400.0, rad), 1),
    }


# ---------------------------------------------------------------------------
# Per-Board Worker
# ---------------------------------------------------------------------------

def extract_one_board(args):
    board_id, game, board_custom, board_idx, name, mode, slots, data_dir, out_root = args
    t0 = time.time()
    bin_path = os.path.join(data_dir, f"{board_id}.bin")
    if not os.path.isfile(bin_path):
        return {"id": board_id, "ok": False, "error": "missing archive"}

    out_dir = os.path.join(out_root, board_id)
    os.makedirs(out_dir, exist_ok=True)

    # 1. Always extract real board spaces from slot 0
    spaces = parse_board_spaces(read_archive_single(bin_path, 0))
    space_bounds = compute_bounds_from_spaces(spaces, []) if spaces else None

    vertices = []
    indices = []
    submeshes = []
    tex_list = []
    pic_cam = None

    if mode == "hsf3d":
        for slot in slots:
            raw = read_archive_single(bin_path, slot)
            if raw and len(raw) >= 176 and raw[:8] == b"HSFV037\x00":
                extract_hsf_into(raw, out_dir, tex_list, vertices, indices, submeshes, space_bounds, slot)
        bounds = space_bounds or compute_bounds_from_spaces([], vertices)
        bake_overhead_png(vertices, indices, submeshes, tex_list, bounds, os.path.join(out_dir, "overhead.png"))
    else:
        pic_raw = read_archive_single(bin_path, slots[0])
        cam_raw = read_archive_single(bin_path, 4)
        fw, fh, rgba = decode_mp3_picture(pic_raw)
        if rgba is None:
            return {"id": board_id, "ok": False, "error": "failed to decode MP3C/MP3B picture"}
        # Clean 2x downsample for ultra-crisp, fast-loading WebGL2 texture (e.g. 1152x864)
        tw, th, tex_rgba = downsample_rgba_2x(fw, fh, rgba) if fw >= 1400 else (fw, fh, rgba)
        with open(os.path.join(out_dir, "tex_0.png"), "wb") as f:
            f.write(encode_png_rgba(tw, th, tex_rgba))
        tex_list.append({"idx": 0, "file": "tex_0.png", "width": tw, "height": th, "fmt": 7})
        # Crisp 2x smaller overhead preview (e.g. 576x432)
        ow, oh, ov_rgba = downsample_rgba_2x(tw, th, tex_rgba) if tw >= 800 else (tw, th, tex_rgba)
        with open(os.path.join(out_dir, "overhead.png"), "wb") as f:
            f.write(encode_png_rgba(ow, oh, ov_rgba))
        vertices, indices, submeshes, pic_cam = build_pic3d_mesh(cam_raw, spaces)
        bounds = space_bounds or compute_bounds_from_spaces([], vertices)

    mesh_bytes = write_mesh_bin(os.path.join(out_dir, "mesh.bin"), vertices, indices)

    # Strip temporary raw pixel buffers from texture metadata
    clean_tex = [{k: v for k, v in t.items() if k != "_rgba"} for t in tex_list]
    tri_count = len(indices) // 3

    meta = {
        "id": board_id,
        "name": name,
        "game": game,
        "board_custom": board_custom,
        "board_idx": board_idx,
        "mode": mode,
        "bounds": bounds,
        "picCam": pic_cam,
        "meshFile": "mesh.bin",
        "overheadFile": "overhead.png",
        "textures": clean_tex,
        "submeshes": submeshes,
        "spaces": spaces,
        "stats": {
            "vertices": len(vertices),
            "triangles": tri_count,
            "textures": len(clean_tex),
            "submeshes": len(submeshes),
            "spaces": len(spaces),
            "meshBytes": mesh_bytes,
        },
    }
    with open(os.path.join(out_dir, "meta.json"), "w", encoding="utf-8") as f:
        json.dump(meta, f, separators=(",", ":"))

    return {
        "id": board_id,
        "ok": True,
        "name": name,
        "game": game,
        "board_custom": board_custom,
        "board_idx": board_idx,
        "mode": mode,
        "vertices": len(vertices),
        "triangles": tri_count,
        "textures": len(clean_tex),
        "spaces": len(spaces),
        "meshBytes": mesh_bytes,
        "sec": round(time.time() - t0, 2),
    }


def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    app_root = os.path.dirname(script_dir)
    default_data = os.path.abspath(os.path.join(app_root, "..", "MP4-Bowser-agy", "files", "data"))
    default_out = os.path.join(app_root, "assets", "boards")

    ap = argparse.ArgumentParser(description="Extract real 3D meshes & textures for all 46 Ultimate MP4 boards")
    ap.add_argument("--data-dir", default=default_data, help="Path to MP4-Bowser-agy/files/data")
    ap.add_argument("--out-dir", default=default_out, help="Output directory (default assets/boards)")
    ap.add_argument("--only", nargs="*", help="Extract only specific board IDs (e.g. w01 w31 w71)")
    ap.add_argument("--workers", type=int, default=max(1, min(8, os.cpu_count() or 4)), help="Parallel workers")
    args = ap.parse_args()

    os.makedirs(args.out_dir, exist_ok=True)
    targets = [b for b in BOARD_REGISTRY if not args.only or b[0] in args.only]
    jobs = [(*b, args.data_dir, args.out_dir) for b in targets]

    t_all = time.time()
    print(f"Extracting {len(jobs)} boards from {args.data_dir} using {args.workers} workers...", flush=True)
    results = []
    if args.workers > 1 and len(jobs) > 1:
        with concurrent.futures.ProcessPoolExecutor(max_workers=args.workers) as pool:
            for res in pool.map(extract_one_board, jobs):
                results.append(res)
                if res["ok"]:
                    print(
                        f"  [OK] {res['id']} (MP{res['game']}) {res['name']:<28} | {res['mode']:<5} | "
                        f"{res['triangles']:6d} tris, {res['textures']:3d} tex, {res['spaces']:3d} sp ({res['sec']:.1f}s)",
                        flush=True,
                    )
                else:
                    print(f"  [ERR] {res['id']}: {res.get('error')}", flush=True)
    else:
        for job in jobs:
            res = extract_one_board(job)
            results.append(res)
            print(f"  [{'OK' if res['ok'] else 'ERR'}] {res['id']} {res.get('name', '')}", flush=True)

    ok_map = {r["id"]: r for r in results if r["ok"]}
    if args.only:
        for b_id, b_game, b_cust, b_idx, b_name, b_mode, _ in BOARD_REGISTRY:
            if b_id not in ok_map:
                mp = os.path.join(args.out_dir, b_id, "meta.json")
                if os.path.exists(mp):
                    with open(mp, "r", encoding="utf-8") as mf:
                        md = json.load(mf)
                    st = md.get("stats", {})
                    ok_map[b_id] = {
                        "id": b_id, "ok": True, "name": b_name, "game": b_game,
                        "board_custom": b_cust, "board_idx": b_idx, "mode": b_mode,
                        "triangles": st.get("triangles", 0), "textures": st.get("textures", 0),
                        "spaces": st.get("spaces", 0),
                    }
    ok_boards = [ok_map[b[0]] for b in BOARD_REGISTRY if b[0] in ok_map]
    # Build lookup maps for instant runtime board matching
    by_custom = {}
    by_mp4 = {}
    for r in ok_boards:
        if r["board_custom"]:
            by_custom[str(r["board_custom"])] = r["id"]
        else:
            by_mp4[str(r["board_idx"])] = r["id"]

    manifest = {
        "version": 1,
        "count": len(ok_boards),
        "byCustom": by_custom,
        "byMp4Index": by_mp4,
        "boards": [
            {
                "id": r["id"], "name": r["name"], "game": r["game"],
                "board_custom": r["board_custom"], "board_idx": r["board_idx"],
                "mode": r["mode"], "triangles": r["triangles"],
                "textures": r["textures"], "spaces": r["spaces"],
            }
            for r in ok_boards
        ],
    }
    manifest_path = os.path.join(args.out_dir, "manifest.json")
    with open(manifest_path, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)

    total_tris = sum(r["triangles"] for r in ok_boards)
    total_tex = sum(r["textures"] for r in ok_boards)
    print(
        f"\nDone in {time.time() - t_all:.1f}s: {len(ok_boards)}/{len(results)} boards extracted "
        f"({total_tris:,} total triangles, {total_tex:,} decoded GX textures). Manifest -> {manifest_path}",
        flush=True,
    )
    return 0 if all(r["ok"] for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())
