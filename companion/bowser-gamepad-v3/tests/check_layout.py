#!/usr/bin/env python3
"""Verify bridge/protocol 0xDC-byte big-endian layout against include/game/bowser_mode.h.

Uses gcc when installed, and falls back to an exact PowerPC/GameCube ABI C struct parser
in pure Python when gcc is not on PATH.
"""
import importlib.util
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
if ROOT not in sys.path:
    sys.path.insert(0, ROOT)

DEFAULT_BRIDGE = os.path.join(ROOT, "bridge.py")
DEFAULT_HEADER = "/run/media/deck/Games1/ultimate-mp4-handoff/marioparty4-agy/include/game/bowser_mode.h"

TYPE_INFO = {
    "char": (1, 1), "u8": (1, 1), "s8": (1, 1),
    "u16": (2, 2), "s16": (2, 2),
    "u32": (4, 4), "s32": (4, 4), "f32": (4, 4), "float": (4, 4),
}


def parse_struct_offsets_python(body: str, defs_map: dict) -> dict:
    """Exact 32-bit big-endian (GameCube PPC) C struct offset/size calculator."""
    off = 0
    max_align = 1
    out = {}
    for raw_stmt in body.split(";"):
        stmt = raw_stmt.strip()
        if not stmt:
            continue
        m = re.match(r"^(?:const\s+)?(\w+)\s+\*?(\w+)(.*)$", stmt)
        if not m:
            raise ValueError(f"Unparsed C field: {stmt!r}")
        ctype, fname, arr_part = m.groups()
        if "*" in stmt:
            sz, align = 4, 4
        else:
            sz, align = TYPE_INFO[ctype]
        max_align = max(max_align, align)
        if off % align:
            off += align - (off % align)
        out[fname] = off
        count = 1
        for dim in re.findall(r"\[([^\]]+)\]", arr_part):
            dim = dim.strip()
            count *= int(defs_map[dim]) if dim in defs_map else int(dim, 0)
        off += sz * count
    if off % max_align:
        off += max_align - (off % max_align)
    out["_size"] = off
    return out


def compute_c_offsets(header_text: str) -> dict:
    body = re.search(r"typedef struct bowser_mode_work \{(.*?)\} BowserModeWork;", header_text, re.S).group(1)
    body = re.sub(r"/\*.*?\*/", "", body, flags=re.S).replace("void *_board_state", "u32 _board_state")
    defs_map = {k: int(v, 0) for k, v in re.findall(r"^#define (BOWSER_\w+) (0x[0-9A-Fa-f]+|\d+)\b", header_text, re.M)}

    if shutil.which("gcc"):
        fields = re.findall(r"\b(\w+)(?:\[[^;]*\])?;", body)
        defs = "\n".join(l for l in header_text.splitlines() if re.match(r"#define BOWSER_(HERO|TRAP|CHOICE)_MAX ", l))
        src = (
            "#include <stdio.h>\n#include <stddef.h>\ntypedef unsigned char u8; typedef signed char s8;"
            "typedef unsigned short u16; typedef short s16; typedef unsigned int u32; typedef int s32;\n"
            + defs + "\ntypedef struct {" + body + "} W;\nint main(void){\n"
            + "".join('printf("%s %%d\\n",(int)offsetof(W,%s));\n' % (f, f) for f in fields)
            + 'printf("_size %d\\n",(int)sizeof(W));return 0;}\n'
        )
        with tempfile.TemporaryDirectory() as d:
            c, exe = os.path.join(d, "l.c"), os.path.join(d, "l")
            open(c, "w").write(src)
            subprocess.run(["gcc", "-o", exe, c], check=True)
            return {k: int(v) for k, v in (l.split() for l in subprocess.check_output([exe], text=True).splitlines())}
    return parse_struct_offsets_python(body, defs_map)


def run_check(bridge_path: str = DEFAULT_BRIDGE, header_path: str = DEFAULT_HEADER) -> int:
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location("bridge", bridge_path)
    b = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(b)
    h = open(header_path, encoding="latin-1").read()
    c_off = compute_c_offsets(h)

    want = dict(b.WORK_OFFSETS)
    want.update(
        pad_port=b.OFF_PAD_PORT, pad_inject=b.OFF_PAD_INJECT, human_ports=b.OFF_HUMAN_PORTS,
        inject_port=b.OFF_INJECT_PORT, app_beat=b.OFF_APP_BEAT, pad_synced=b.OFF_PAD_SYNCED,
        pause_req=b.OFF_PAUSE_REQ, taunt_req=b.OFF_TAUNT_REQ, ext=b.OFF_EXT, pad_sub_x=b.OFF_PAD_SUB,
    )

    def walk(base, fmt, names):
        off = base
        for n, f in zip(names, [x for cnt, x in re.findall(r"(\d*)([a-zA-Z])", fmt) for _ in range(int(cnt or 1))]):
            while f == "x":
                off += 1
            want[n] = off
            off += struct.calcsize(">" + f)

    walk(b.OFF_MG, b.MG_FMT, b.MG_FIELDS)
    walk(b.OFF_DBG, b.DBG_FMT, b.DBG_FIELDS)
    walk(b.OFF_BOARDX, b.BOARDX_FMT, b.BOARDX_FIELDS)
    walk(b.OFF_MP7X, b.MP7X_FMT, b.MP7X_FIELDS)

    sizes = {"mg_last": 2}
    bad = n = 0
    for name, off in want.items():
        c = c_off.get(name)
        if c is None:
            m = re.match(r"(.*?)(\d+)$", name)
            if m:
                c = c_off.get(m.group(1))
                c = None if c is None else c + int(m.group(2)) * sizes.get(m.group(1), 1)
        n += 1
        if c != off:
            bad += 1
            print("OFFSET MISMATCH %s: bridge 0x%X, header %s" % (name, off, "missing" if c is None else hex(c)))

    d = {k: int(v, 0) for k, v in re.findall(r"^#define (BOWSER_\w+) (0x[0-9A-Fa-f]+|\d+)\b", h, re.M)}
    pairs = [("version", b.LAYOUT_VERSION, d["BOWSER_MODE_VERSION"])]
    hc = {v: k for k, v in d.items() if k.startswith("BOWSER_CMD_") and v}
    for k, v in b.CMD.items():
        pairs.append(("cmd " + k, v in hc, True))
    pairs.append(("command count", len(b.CMD), len(hc)))
    ev = {v for k, v in d.items() if k.startswith("BOWSER_EVT_") and v}
    pairs.append(("events with no text in the app", sorted(ev - set(b.EVENTS)), []))
    pairs.append(("events only in the app", sorted(set(b.EVENTS) - ev), []))
    ph = {v for k, v in d.items() if k.startswith("BOWSER_PHASE_")}
    pairs.append(("phases", len(b.PHASES), len(ph)))
    for k, v in b.COSTS.items():
        pairs.append(("cost " + k, v, d.get("BOWSER_COST_" + k.upper())))
    pairs.append(("BP max", b.BP_MAX, d["BOWSER_BP_MAX"]))
    pairs.append(("record size 0xDC", b.RECORD_SIZE, c_off["_size"]))

    for name, got, exp in pairs:
        n += 1
        if got != exp:
            bad += 1
            print("MISMATCH %s: bridge %s, header %s" % (name, got, exp))

    print("%d checks, %d wrong. Record size in the header: 0x%X" % (n, bad, c_off["_size"]))
    return 1 if bad else 0


if __name__ == "__main__":
    bp = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_BRIDGE
    hp = sys.argv[2] if len(sys.argv) > 2 else DEFAULT_HEADER
    sys.exit(run_check(bp, hp))
