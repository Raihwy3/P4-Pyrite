#!/usr/bin/env python3
"""Reference model: a Golden bust-up (`bustup/bN_M_K.bin`, RGBA32) as the PS2 portrait loader wants it (`BUSTUP/BN_M_K.BIN`, 8-bit).

docs/golden_mode/specs/re/bustup-golden-vs-ps2.md and golden-bustup-ps2-map.json explain the rules.  Pure Python (no numpy/PIL): the container, the TMX header, the
PS2 CLUT order, the geometric transform of the body, a median-cut palette and the writer.  No game data in this file."""
import struct

TMX_HEADER = 0x40
PS2_BODY = (512, 256)
PS2_STRIP = (512, 64)
GOLDEN_BODY = (1024, 1024)
GOLDEN_STRIP = (1024, 256)
PS2_STRIP_DEFAULT_ROW = 0x3E        # fclBankSlotConfigure: the strip row when the (first, second, third) id triple has no table entry
PS2_ALPHA_OPAQUE = 0x80             # the GS alpha: 0x80 = 1.0
PIXEL_PSMT8 = 0x13
PIXEL_RGBA32 = 0x00


class BustupError(ValueError):
    pass


# ---- PAK v1 (the PS2 BIN container) ----------------------------------------------------------------------------------

def pak_v1(data):
    """[(name, offset, size)] of a 252-byte-name pack: entries of (name[252], u32 size) then the payload padded to 64, ended by a zero header."""
    out, o = [], 0
    while o + 256 <= len(data) and data[o]:
        name = data[o:o + 252].split(bytes((0,)))[0]
        size, = struct.unpack_from('<I', data, o + 252)
        if o + 256 + size > len(data):
            raise BustupError('member span')
        out.append((name.decode('ascii'), o + 256, size))
        o += 256 + ((size + 63) & ~63)
    return out


def build_pak_v1(members):
    out = bytearray()
    for name, payload in members:
        out += name.encode('ascii').ljust(252, bytes((0,))) + struct.pack('<I', len(payload)) + payload
        out += bytes(-len(payload) % 64)
    return bytes(out) + bytes(256)


# ---- TMX0 ---------------------------------------------------------------------------------------------------------------

def parse_tmx(b):
    if b[8:12] != b'TMX0':
        raise BustupError('not TMX0')
    ident, user, size = struct.unpack_from('<HHI', b, 0)
    pal_count, pal_fmt, w, h, pix, mips = struct.unpack_from('<BBHHBB', b, 0x10)
    return {'id': ident, 'user': user, 'size': size, 'palette_count': pal_count, 'palette_format': pal_fmt, 'w': w, 'h': h, 'pixel': pix, 'mips': mips,
            'tail': b[0x18:TMX_HEADER]}


def build_tmx_psmt8(w, h, indices, palette):
    """TMX0, 8-bit with a 256-entry CLUT.  indices: w*h bytes; palette: 256 (r, g, b, a) with a in 0..0x80 (GS alpha), in LOGICAL order (swizzled here)."""
    if len(indices) != w * h or len(palette) != 256:
        raise BustupError('shape')
    clut = bytearray(1024)
    for i, (r, g, b, a) in enumerate(palette):
        clut[4 * clut_swizzle(i):4 * clut_swizzle(i) + 4] = bytes((r, g, b, a))
    tail = bytes(3) + bytes((0xFF,)) + bytes(36)
    head = struct.pack('<HHI4sI', 2, 0, TMX_HEADER + 1024 + w * h, b'TMX0', 0) + struct.pack('<BBHHBB', 1, 0, w, h, PIXEL_PSMT8, 0) + tail
    assert len(head) == TMX_HEADER, len(head)
    return head + bytes(clut) + bytes(indices)


def build_tmx_rgba32(w, h, rgba):
    tail = bytes(3) + bytes((0xFF,)) + bytes(36)
    return struct.pack('<HHI4sI', 2, 0, TMX_HEADER + 4 * w * h, b'TMX0', 0) + struct.pack('<BBHHBB', 0, 0, w, h, PIXEL_RGBA32, 0) + tail + bytes(rgba)


def clut_swizzle(i):
    """GS CSM1 order of a 256-entry CLUT: entries 8..15 swap with 16..23 inside every block of 32."""
    return (i & 0xE7) | ((i & 0x08) << 1) | ((i & 0x10) >> 1)


def tmx_psmt8_rgba(b):
    """(w, h, pixels) with pixels a list of (r, g, b, a) in 0..255 (the GS alpha doubled, capped), from an 8-bit TMX0."""
    t = parse_tmx(b)
    if t['pixel'] != PIXEL_PSMT8:
        raise BustupError('not PSMT8')
    w, h = t['w'], t['h']
    pal = [tuple(b[TMX_HEADER + 4 * clut_swizzle(i):TMX_HEADER + 4 * clut_swizzle(i) + 4]) for i in range(256)]
    px = b[TMX_HEADER + 1024:TMX_HEADER + 1024 + w * h]
    return w, h, [(p[0], p[1], p[2], min(255, 2 * p[3])) for p in (pal[i] for i in px)]


# ---- geometry -------------------------------------------------------------------------------------------------------------

def sample_bilinear(src, sw, sh, x, y):
    """Bilinear sample at (x, y) in source pixel centres of an RGBA source (list of 4-tuples, row-major) whose alpha is the GS convention (0x80 = opaque), returned
    premultiplied with alpha in 0..1; outside the source = transparent."""
    if x < -0.5 or y < -0.5 or x > sw - 0.5 or y > sh - 0.5:
        return (0.0, 0.0, 0.0, 0.0)
    x0, y0 = int(x // 1), int(y // 1)
    fx, fy = x - x0, y - y0
    out = [0.0, 0.0, 0.0, 0.0]
    for dy, wy in ((0, 1 - fy), (1, fy)):
        for dx, wx in ((0, 1 - fx), (1, fx)):
            xx, yy = min(max(x0 + dx, 0), sw - 1), min(max(y0 + dy, 0), sh - 1)
            p = src[yy * sw + xx]
            wgt = wx * wy
            a = min(1.0, p[3] / float(PS2_ALPHA_OPAQUE))
            out[0] += p[0] * a * wgt
            out[1] += p[1] * a * wgt
            out[2] += p[2] * a * wgt
            out[3] += a * wgt
    return tuple(out)


def transform_body(src, sw, sh, s, tx, ty, dw=PS2_BODY[0], dh=PS2_BODY[1], taps=2, dest_row0=0, src_row0=0.0):
    """The Golden body placed on the PS2 canvas: destination (X, Y) takes the source at ((X - tx) / s, (Y - ty) / s).  Box-filters with taps x taps samples per
    destination pixel (scale below 1 needs the average, not a point sample).  Returns RGBA, colours 0..255 non-premultiplied, alpha in the GS convention (0..0x80).
    dest_row0 / src_row0 (the strip): destination row Y is body row Y + dest_row0 and the source image starts src_row0 source rows below the body's top (default 0 = the body itself)."""
    out = []
    inv = 1.0 / s
    for Y in range(dh):
        for X in range(dw):
            acc = [0.0, 0.0, 0.0, 0.0]
            for j in range(taps):
                for i in range(taps):
                    sx = (X + (i + 0.5) / taps - tx) * inv - 0.5
                    sy = (Y + dest_row0 + (j + 0.5) / taps - ty) * inv - 0.5 - src_row0
                    p = sample_bilinear(src, sw, sh, sx, sy)
                    for k in range(4):
                        acc[k] += p[k]
            a = acc[3] / (taps * taps)
            if a <= 0:
                out.append((0, 0, 0, 0))
            else:
                n = taps * taps
                out.append((min(255, round(acc[0] / n / a)), min(255, round(acc[1] / n / a)), min(255, round(acc[2] / n / a)), min(PS2_ALPHA_OPAQUE, round(a * PS2_ALPHA_OPAQUE))))
    return out


# ---- palette --------------------------------------------------------------------------------------------------------------

def median_cut(pixels, colours=255):
    """Palette of at most `colours` (r, g, b, a) entries (a in the GS convention) for the non-transparent pixels, by median cut on the four channels."""
    opaque = [p for p in pixels if p[3] > 0]
    boxes = [opaque] if opaque else []
    while len(boxes) < colours:
        # split the box with the largest channel range (weighted by population)
        best, bi, bc = None, -1, 0
        for i, box in enumerate(boxes):
            if len(box) < 2:
                continue
            for c in range(4):
                lo = min(p[c] for p in box)
                hi = max(p[c] for p in box)
                score = (hi - lo) * len(box) ** 0.5
                if score > (best or -1):
                    best, bi, bc = score, i, c
        if bi < 0 or not best:
            break
        box = sorted(boxes.pop(bi), key=lambda p: p[bc])
        mid = len(box) // 2
        boxes += [box[:mid], box[mid:]]
    pal = []
    for box in boxes:
        n = len(box)
        pal.append(tuple(round(sum(p[c] for p in box) / n) for c in range(4)))
    return pal


def nearest(pal, p):
    best, bi = 1 << 60, 0
    for i, q in enumerate(pal):
        d = (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2 + (p[2] - q[2]) ** 2 + 2 * (p[3] - q[3]) ** 2
        if d < best:
            best, bi = d, i
    return bi


def quantize(pixels, colours=255):
    """(indices, palette256): index 0 is the transparent entry (0, 0, 0, 0); the other entries carry the pixels' GS alpha (0x80 = opaque) as they are."""
    pal = median_cut(pixels, colours)
    cache = {}
    idx = bytearray(len(pixels))
    for n, p in enumerate(pixels):
        if p[3] == 0:
            continue
        i = cache.get(p)
        if i is None:
            i = cache[p] = 1 + nearest(pal, p)
        idx[n] = i
    full = [(0, 0, 0, 0)] + [(r, g, b, min(PS2_ALPHA_OPAQUE, a)) for r, g, b, a in pal]
    full += [(0, 0, 0, 0)] * (256 - len(full))
    return bytes(idx), full


# ---- the converter --------------------------------------------------------------------------------------------------------

def golden_body_to_ps2(rgba, s, tx, ty):
    """Golden body (1024 x 1024 RGBA32 as stored: non-premultiplied, GS alpha 0x80 = opaque) -> the PS2 body TMX0 (512 x 256, 8-bit)."""
    px = transform_body(rgba, GOLDEN_BODY[0], GOLDEN_BODY[1], s, tx, ty)
    idx, pal = quantize(px)
    return build_tmx_psmt8(PS2_BODY[0], PS2_BODY[1], idx, pal)


def ps2_bin(name_suffix, body_tmx, strip_tmx=None):
    """`BN_M_K.BIN` for the suffix 'N_M_K': the PAK v1 with b<suffix>.tmx and, when given, m<suffix>.tmx."""
    members = [('b%s.tmx' % name_suffix, body_tmx)]
    if strip_tmx is not None:
        members.append(('m%s.tmx' % name_suffix, strip_tmx))
    return build_pak_v1(members)
