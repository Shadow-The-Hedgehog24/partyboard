"""Pure-Python ISO/IEC 18004 QR Code matrix encoder (Byte mode, EC Level M, versions 1-10).

Zero external dependencies: draws cleanly onto tkinter Canvas or exports SVG.
"""

# GF(256) with primitive polynomial 0x11D
_EXP = [0] * 512
_LOG = [0] * 256
_x = 1
for _i in range(255):
    _EXP[_i] = _x
    _LOG[_x] = _i
    _x <<= 1
    if _x & 0x100:
        _x ^= 0x11D
for _i in range(255, 512):
    _EXP[_i] = _EXP[_i - 255]


def _gf_mul(a: int, b: int) -> int:
    if a == 0 or b == 0:
        return 0
    return _EXP[_LOG[a] + _LOG[b]]


def _rs_gen_poly(degree: int) -> list:
    poly = [1]
    for i in range(degree):
        nxt = [0] * (len(poly) + 1)
        g = _EXP[i]
        for j, p in enumerate(poly):
            nxt[j] ^= p
            nxt[j + 1] ^= _gf_mul(p, g)
        poly = nxt
    return poly


def _rs_remainder(data: bytes, ec_len: int) -> bytes:
    gen = _rs_gen_poly(ec_len)
    rem = [0] * ec_len
    for b in data:
        factor = b ^ rem[0]
        rem = rem[1:] + [0]
        if factor:
            for i in range(ec_len):
                rem[i] ^= _gf_mul(gen[i + 1], factor)
    return bytes(rem)


# Version table for EC Level M (versions 1..10):
# version: (total_codewords, ec_per_block, [(num_blocks, data_cw_per_block), ...], align_centers)
_VER_M = {
    1:  (26,  10, [(1, 16)], []),
    2:  (44,  16, [(1, 28)], [6, 18]),
    3:  (70,  26, [(1, 44)], [6, 22]),
    4:  (100, 18, [(2, 32)], [6, 26]),
    5:  (134, 24, [(2, 43)], [6, 30]),
    6:  (172, 16, [(4, 27)], [6, 34]),
    7:  (196, 18, [(4, 31)], [6, 22, 38]),
    8:  (242, 22, [(2, 38), (2, 39)], [6, 24, 42]),
    9:  (292, 22, [(3, 36), (2, 37)], [6, 26, 46]),
    10: (346, 26, [(4, 43), (1, 44)], [6, 28, 50]),
}

# Precomputed 18-bit BCH version information for versions 7..10
_VER_BITS = {
    7: 0x07C94,
    8: 0x085BC,
    9: 0x09A99,
    10: 0x0A4D3,
}


def _format_bits(ec_level_bits: int, mask_id: int) -> int:
    # ec_level_bits: M = 0b00
    data = (ec_level_bits << 3) | mask_id
    rem = data << 10
    for i in range(4, -1, -1):
        if rem & (1 << (i + 10)):
            rem ^= 0x537 << i
    return ((data << 10) | rem) ^ 0x5412


def _choose_version(byte_len: int) -> int:
    for v in range(1, 11):
        _, _, groups, _ = _VER_M[v]
        cap = sum(n * d for n, d in groups)
        # Mode (4 bits) + CharCount (8 bits for v1..9, 16 bits for v10)
        hdr_bits = 4 + (8 if v <= 9 else 16)
        max_bytes = (cap * 8 - hdr_bits) // 8
        if byte_len <= max_bytes:
            return v
    raise ValueError("Text too long for QR versions 1-10 (%d bytes)" % byte_len)


def _encode_data(payload: bytes, ver: int) -> bytes:
    _, ec_len, groups, _ = _VER_M[ver]
    data_cap = sum(n * d for n, d in groups)

    bits = []

    def push(val: int, width: int):
        for i in range(width - 1, -1, -1):
            bits.append((val >> i) & 1)

    push(0b0100, 4)  # Byte mode
    push(len(payload), 8 if ver <= 9 else 16)
    for b in payload:
        push(b, 8)
    # Terminator (up to 4 zeros)
    rem_bits = data_cap * 8 - len(bits)
    push(0, min(4, max(0, rem_bits)))
    # Pad to byte boundary
    while len(bits) % 8:
        bits.append(0)
    codewords = bytearray()
    for i in range(0, len(bits), 8):
        v = 0
        for b in bits[i:i + 8]:
            v = (v << 1) | b
        codewords.append(v)
    pad_bytes = (0xEC, 0x11)
    pi = 0
    while len(codewords) < data_cap:
        codewords.append(pad_bytes[pi])
        pi ^= 1

    # Split into blocks and compute Reed-Solomon EC codewords
    data_blocks = []
    ec_blocks = []
    pos = 0
    for count, dlen in groups:
        for _ in range(count):
            blk = bytes(codewords[pos:pos + dlen])
            pos += dlen
            data_blocks.append(blk)
            ec_blocks.append(_rs_remainder(blk, ec_len))

    # Interleave data codewords, then EC codewords
    out = bytearray()
    max_d = max(len(b) for b in data_blocks)
    for i in range(max_d):
        for blk in data_blocks:
            if i < len(blk):
                out.append(blk[i])
    for i in range(ec_len):
        for blk in ec_blocks:
            out.append(blk[i])
    return bytes(out)


def _make_base_matrix(ver: int):
    size = 17 + 4 * ver
    grid = [[False] * size for _ in range(size)]
    func = [[False] * size for _ in range(size)]

    def set_func(r: int, c: int, val: bool):
        if 0 <= r < size and 0 <= c < size:
            grid[r][c] = val
            func[r][c] = True

    # Finder patterns + 1-module white separators
    def finder(r0: int, c0: int):
        for dr in range(-1, 8):
            for dc in range(-1, 8):
                r, c = r0 + dr, c0 + dc
                if 0 <= r < size and 0 <= c < size:
                    in_pat = 0 <= dr <= 6 and 0 <= dc <= 6
                    on_border = dr in (0, 6) or dc in (0, 6)
                    in_core = 2 <= dr <= 4 and 2 <= dc <= 4
                    set_func(r, c, in_pat and (on_border or in_core))

    finder(0, 0)
    finder(0, size - 7)
    finder(size - 7, 0)

    # Alignment patterns
    centers = _VER_M[ver][3]
    for r in centers:
        for c in centers:
            if func[r][c]:
                continue
            for dr in range(-2, 3):
                for dc in range(-2, 3):
                    val = max(abs(dr), abs(dc)) != 1
                    set_func(r + dr, c + dc, val)

    # Timing patterns
    for i in range(8, size - 8):
        if not func[6][i]:
            set_func(6, i, i % 2 == 0)
        if not func[i][6]:
            set_func(i, 6, i % 2 == 0)

    # Dark module
    set_func(size - 8, 8, True)

    # Reserve format info areas
    for i in range(9):
        if not func[8][i]:
            set_func(8, i, False)
        if not func[i][8]:
            set_func(i, 8, False)
    for i in range(8):
        set_func(8, size - 1 - i, False)
        set_func(size - 1 - i, 8, False)

    # Version info (versions 7+)
    if ver in _VER_BITS:
        vbits = _VER_BITS[ver]
        for i in range(18):
            bit = bool((vbits >> i) & 1)
            a = size - 11 + (i % 3)
            b = i // 3
            set_func(a, b, bit)
            set_func(b, a, bit)

    return grid, func


def _place_codewords(grid, func, codewords: bytes):
    size = len(grid)
    bits = []
    for cw in codewords:
        for i in range(7, -1, -1):
            bits.append(bool((cw >> i) & 1))
    idx = 0
    col = size - 1
    up = True
    while col > 0:
        if col == 6:
            col -= 1
        rows = range(size - 1, -1, -1) if up else range(size)
        for r in rows:
            for dc in (0, -1):
                c = col + dc
                if not func[r][c]:
                    grid[r][c] = bits[idx] if idx < len(bits) else False
                    idx += 1
        col -= 2
        up = not up


def _mask_cond(mask_id: int, r: int, c: int) -> bool:
    if mask_id == 0:
        return (r + c) % 2 == 0
    if mask_id == 1:
        return r % 2 == 0
    if mask_id == 2:
        return c % 3 == 0
    if mask_id == 3:
        return (r + c) % 3 == 0
    if mask_id == 4:
        return ((r // 2) + (c // 3)) % 2 == 0
    if mask_id == 5:
        return ((r * c) % 2) + ((r * c) % 3) == 0
    if mask_id == 6:
        return (((r * c) % 2) + ((r * c) % 3)) % 2 == 0
    return (((r + c) % 2) + ((r * c) % 3)) % 2 == 0


def _write_format(grid, mask_id: int):
    size = len(grid)
    fb = _format_bits(0b00, mask_id)  # EC Level M = 00
    coords_a = [
        (8, 0), (8, 1), (8, 2), (8, 3), (8, 4), (8, 5), (8, 7), (8, 8),
        (7, 8), (5, 8), (4, 8), (3, 8), (2, 8), (1, 8), (0, 8),
    ]
    coords_b = [
        (size - 1, 8), (size - 2, 8), (size - 3, 8), (size - 4, 8),
        (size - 5, 8), (size - 6, 8), (size - 7, 8),
        (8, size - 8), (8, size - 7), (8, size - 6), (8, size - 5),
        (8, size - 4), (8, size - 3), (8, size - 2), (8, size - 1),
    ]
    for i in range(15):
        bit = bool((fb >> (14 - i)) & 1)
        r1, c1 = coords_a[i]
        r2, c2 = coords_b[i]
        grid[r1][c1] = bit
        grid[r2][c2] = bit


def _penalty(grid) -> int:
    size = len(grid)
    score = 0
    # Rule 1: 5+ consecutive same-color modules in row/col
    for r in range(size):
        run = 1
        for c in range(1, size):
            if grid[r][c] == grid[r][c - 1]:
                run += 1
            else:
                if run >= 5:
                    score += 3 + (run - 5)
                run = 1
        if run >= 5:
            score += 3 + (run - 5)
    for c in range(size):
        run = 1
        for r in range(1, size):
            if grid[r][c] == grid[r - 1][c]:
                run += 1
            else:
                if run >= 5:
                    score += 3 + (run - 5)
                run = 1
        if run >= 5:
            score += 3 + (run - 5)
    # Rule 2: 2x2 blocks
    for r in range(size - 1):
        for c in range(size - 1):
            v = grid[r][c]
            if v == grid[r][c + 1] == grid[r + 1][c] == grid[r + 1][c + 1]:
                score += 3
    # Rule 4: dark ratio balance
    dark = sum(1 for row in grid for v in row if v)
    ratio = abs(dark * 100 / (size * size) - 50)
    score += int(ratio // 5) * 10
    return score


def generate_qr_matrix(text: str) -> list:
    """Return 2D list of booleans (True = dark module) for `text`."""
    payload = text.encode("utf-8")
    ver = _choose_version(len(payload))
    codewords = _encode_data(payload, ver)
    base_grid, func = _make_base_matrix(ver)
    _place_codewords(base_grid, func, codewords)

    size = len(base_grid)
    best_grid = None
    best_score = 10**9
    for mask_id in range(8):
        cand = [row[:] for row in base_grid]
        for r in range(size):
            for c in range(size):
                if not func[r][c] and _mask_cond(mask_id, r, c):
                    cand[r][c] = not cand[r][c]
        _write_format(cand, mask_id)
        sc = _penalty(cand)
        if sc < best_score:
            best_score = sc
            best_grid = cand
    return best_grid


def qr_to_svg(text: str, quiet: int = 4, fg: str = "#12060f", bg: str = "#fff7e0") -> str:
    matrix = generate_qr_matrix(text)
    n = len(matrix)
    dim = n + quiet * 2
    rects = [f'<rect width="{dim}" height="{dim}" fill="{bg}"/>']
    for r, row in enumerate(matrix):
        for c, val in enumerate(row):
            if val:
                rects.append(f'<rect x="{c + quiet}" y="{r + quiet}" width="1" height="1" fill="{fg}"/>')
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {dim} {dim}" shape-rendering="crispEdges">' + "".join(rects) + "</svg>"
