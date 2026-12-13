#!/usr/bin/env python3
"""docs/golden_mode/specs/re/font0-fnt-golden-vs-ps2.md and golden-font0-ps2-map.json: the FNT container shared by the PS2
FONT0.FNT (504 glyphs of 32 x 32) and Golden's init.bin::system/font/font0.fnt (3,709 glyphs of 64 x 64), the PS2 slot loader's
reads (frFontSlotLoad 0x2716B0), the PS2 glyph decoder (0x26E1A0/0x26E1E0, no output bound: the 0x200-byte glyph buffer of
0x271FC0), and the Golden -> PS2 adapter (golden_to_ps2_fnt: glyph indices 0..503 downscaled 2x into a PS2-shaped FNT with a flat
8-level code tree) as executable models with synthetic vectors, plus checks of the committed data table against the document.
Reads only committed documents; no font bytes. When the environment names the owner's files (P4PC_FNT_GOLDEN = Golden
font0.fnt, P4PC_FNT_PS2 = FONT0.FNT) the same models are also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-font0-ps2-map.json'
DOC = RE_DIR / 'font0-fnt-golden-vs-ps2.md'

PS2_GLYPHS = 504
PS2_CELL = 32
PS2_PACKED = 512                    # the 0x200-byte glyph buffer allocated at 0x271FE0
PALETTE = bytes.fromhex('00000000101010802020208030303080404040805050508060606080707070808080808090909080'
                        'a0a0a080b0b0b080c0c0c080d0d0d080e0e0e080f0f0f080')


class Refused(Exception):
    pass


# ---- the container (both games) -------------------------------------------------------

def parse_fnt(b):
    """Same checks as p4_golden_font_open, with the cell size taken from the file."""
    u16 = lambda o: struct.unpack_from('<H', b, o)[0]
    u32 = lambda o: struct.unpack_from('<I', b, o)[0]
    if len(b) < 100 or u32(0) != 32:
        raise Refused('header')
    count, w, h, packed = u16(14), u16(16), u16(18), u16(20)
    if not count or not w or not h or w > 64 or h > 64 or (w * h) & 1 or packed != w * h // 2 or b[10] != 1 or b[22] != 1:
        raise Refused('cell/palette variant')
    p = 96
    n = u32(p)
    p += 4
    if n < count * 2 or p + n > len(b):
        raise Refused('metrics span')
    metrics = b[p:p + n]
    p += n
    n = u32(p)
    p += 4 + n
    p += count * 4
    if p + 32 > len(b):
        raise Refused('compression header span')
    hdr, tree, bits, nbits, ps, npos, pos_bytes, total = struct.unpack_from('<8I', b, p)
    if hdr != 32 or tree < 6 or tree % 6 or ps != packed or pos_bytes != (count + 1) * 4 or total != count * packed or npos != count + 1:
        raise Refused('compression header')
    p += 32
    tree_recs = [struct.unpack_from('<HHH', b, p + 6 * i) for i in range(tree // 6)]
    p += tree
    positions = struct.unpack_from('<%dI' % (count + 1), b, p)
    p += pos_bytes
    bitstream = b[p:p + bits]
    if len(bitstream) != bits or positions[0] != 0 or any(positions[i + 1] <= positions[i] for i in range(count)) or positions[-1] > bits * 8:
        raise Refused('positions/bits')
    for t in tree_recs:
        if t[1] and (t[1] >= len(tree_recs) or t[2] >= len(tree_recs)):
            raise Refused('tree branch')
    return dict(count=count, w=w, h=h, packed=packed, metrics=metrics, tree=tree_recs, positions=positions, bits=bitstream,
                palette=b[32:96], nbits_field=nbits)


def decode_glyph(f, g):
    """0x26E1E0 / p4_golden_font_glyph: walk the tree per bit (LSB first), leaf = record whose word at +2 is 0, byte at +4.
    There is NO bound on the output in the PS2 routine; the model returns the length so callers can compare with their buffer."""
    node, out = 0, bytearray()
    for bit in range(f['positions'][g], f['positions'][g + 1]):
        branch = (f['bits'][bit >> 3] >> (bit & 7)) & 1
        node = f['tree'][node][1 + branch]
        rec = f['tree'][node]
        if rec[1] == 0:
            out.append(rec[2] & 255)
            node = 0
    if node:
        raise Refused('glyph does not end at the root')
    return bytes(out)


def unpack_pixels(packed, w, h):
    px = []
    for byte in packed:
        px += [byte & 15, byte >> 4]
    return [px[y * w:(y + 1) * w] for y in range(h)]


def pack_pixels(rows):
    flat = [v for r in rows for v in r]
    return bytes(flat[i] | (flat[i + 1] << 4) for i in range(0, len(flat), 2))


# ---- the PS2 slot loader's view (0x2716B0) ---------------------------------------------

def ps2_slot_layout(b):
    """Offsets frFontSlotLoad computes: data offset u32 at 0 plus palette blocks (byte +0xA) * 0x40; metrics block (len u32 + data) only
    if byte +0x16 is set; aux block; the 4-byte-per-glyph map at +0x18; compression section after glyph count (u16 +0xE) * 4."""
    base = struct.unpack_from('<I', b, 0)[0] + b[10] * 64
    metrics_len = struct.unpack_from('<I', b, base)[0]
    aux_at = base + 4 + metrics_len
    aux_len = struct.unpack_from('<I', b, aux_at)[0]
    map_at = aux_at + 4 + aux_len
    count = struct.unpack_from('<H', b, 14)[0]
    return dict(metrics_at=base + 4, metrics_len=metrics_len, aux_len=aux_len, map_at=map_at, compression_at=map_at + count * 4)


def would_overflow_the_ps2_glyph_buffer(f, g):
    return len(decode_glyph(f, g)) > PS2_PACKED


# ---- encoder: flat tree ----------------------------------------------------------------

def flat_tree():
    """255 internal nodes (breadth first, root = record 0) + 256 leaves; an 8-bit symbol is coded MSB first."""
    recs = [None] * 511
    nxt = 1
    level = [0]
    for depth in range(8):
        new = []
        for node in level:
            kids = []
            for _ in range(2):
                kids.append(nxt)
                new.append(nxt)
                nxt += 1
            recs[node] = (0, kids[0], kids[1])
        level = new
    # `level` now holds 256 leaf indices in left-to-right order = symbol value
    for sym, node in enumerate(level):
        recs[node] = (0, 0, sym)
    return recs


def encode_symbols(data, out_bits, tree_leaf_of=None):
    for byte in data:
        for k in range(7, -1, -1):
            out_bits.append((byte >> k) & 1)


def build_fnt(glyph_packed, metrics, w, h):
    """A FNT with the PS2 file's layout: header 0x20, 64-byte palette, metrics block, empty aux, zero map, flat-tree compression."""
    count = len(glyph_packed)
    packed = w * h // 2
    assert all(len(g) == packed for g in glyph_packed) and len(metrics) == 2 * count
    bits = []
    positions = [0]
    for g in glyph_packed:
        encode_symbols(g, bits)
        positions.append(len(bits))
    stream = bytearray((len(bits) + 7) // 8)
    for i, v in enumerate(bits):
        if v:
            stream[i >> 3] |= 1 << (i & 7)
    tree = b''.join(struct.pack('<HHH', *r) for r in flat_tree())
    head = bytearray(32)
    struct.pack_into('<I', head, 0, 32)
    head[8:12] = bytes([1, 1, 1, 0])                   # as in both games' files: byte +10 = palette blocks
    struct.pack_into('<HHHH', head, 14, count, w, h, packed)
    head[22] = 1                                       # metrics flag
    file_size = 32 + 64 + 4 + len(metrics) + 4 + count * 4 + 32 + len(tree) + (count + 1) * 4 + len(stream)
    struct.pack_into('<I', head, 4, file_size - len(metrics) - 7)   # measured in both files; the PS2 loader does not read it
    body = bytes(head) + PALETTE
    body += struct.pack('<I', len(metrics)) + bytes(metrics) + struct.pack('<I', 0) + bytes(count * 4)
    comp = struct.pack('<8I', 32, len(tree), len(stream), len(bits), packed, count + 1, (count + 1) * 4, count * packed)
    return body + comp + tree + struct.pack('<%dI' % (count + 1), *positions) + bytes(stream)


# ---- the adapter -----------------------------------------------------------------------

def downscale_glyph(rows, bg_in=1):
    """64 x 64 -> 32 x 32: average each 2 x 2 block of ink = (value - background) and rescale 0..14 -> 0..15. Background 1 -> 0."""
    h, w = len(rows), len(rows[0])
    out = []
    for y in range(0, h, 2):
        line = []
        for x in range(0, w, 2):
            s = sum(max(rows[y + dy][x + dx] - bg_in, 0) for dy in (0, 1) for dx in (0, 1))
            line.append(min(15, (s * 15 + 2 * 14) // (4 * 14)))
        out.append(line)
    return out


def halve_metrics(metrics, count):
    out = bytearray()
    for g in range(count):
        left, right = struct.unpack_from('<bb', metrics, 2 * g)
        out += struct.pack('<bb', left // 2, (right + 1) // 2)
    return bytes(out)


def golden_to_ps2_fnt(golden, glyphs=PS2_GLYPHS):
    f = parse_fnt(golden)
    if f['w'] != 64 or f['h'] != 64 or f['count'] < glyphs or f['palette'] != PALETTE:
        raise Refused('not a Golden 64 x 64 font with the PS2 palette')
    packed = []
    for g in range(glyphs):
        rows = unpack_pixels(decode_glyph(f, g), 64, 64)
        packed.append(pack_pixels(downscale_glyph(rows)))
    return build_fnt(packed, halve_metrics(f['metrics'], glyphs), PS2_CELL, PS2_CELL)


# ---- synthetic vectors -----------------------------------------------------------------

def synthetic_golden(count=PS2_GLYPHS + 8, bar=lambda g: ((g * 7) % 29) * 2):
    """Golden-shaped font: 64 x 64 glyphs, background 1, a vertical bar of value 15 at column bar(g)."""
    glyphs = []
    for g in range(count):
        rows = [[1] * 64 for _ in range(64)]
        c = bar(g)
        for y in range(10, 50):
            rows[y][c] = 15
            rows[y][c + 1] = 15
        glyphs.append(pack_pixels(rows))
    metrics = b''.join(struct.pack('<bb', 6, 40 + g % 20) for g in range(count))
    return build_fnt(glyphs, metrics, 64, 64)


class Container(unittest.TestCase):
    def test_flat_tree_round_trip(self):
        data = [bytes((i * 37 + j) & 255 for j in range(512)) for i in range(5)]
        raw = build_fnt(data, bytes(10), 32, 32)
        f = parse_fnt(raw)
        self.assertEqual((f['count'], f['w'], f['h'], f['packed']), (5, 32, 32, 512))
        for g in range(5):
            self.assertEqual(decode_glyph(f, g), data[g])
        self.assertEqual(f['positions'][-1], 5 * 512 * 8)

    def test_ps2_layout_offsets(self):
        raw = build_fnt([bytes(512)] * 4, bytes(8), 32, 32)
        lay = ps2_slot_layout(raw)
        self.assertEqual((lay['metrics_at'], lay['metrics_len'], lay['aux_len']), (100, 8, 0))
        self.assertEqual(lay['compression_at'], lay['map_at'] + 16)
        self.assertEqual(raw[lay['compression_at']:lay['compression_at'] + 4], struct.pack('<I', 32))

    def test_real_ps2_layout_numbers(self):
        # PS2 FONT0.FNT: 504 glyphs -> metrics 1008 bytes, aux 0, map 2016 bytes: compression header at 32+64+4+1008+4+0+2016
        self.assertEqual(32 + 64 + 4 + 1008 + 4 + 0 + 504 * 4, 3128)

    def test_refusals(self):
        with self.assertRaises(Refused):
            parse_fnt(bytes(200))
        raw = bytearray(build_fnt([bytes(512)] * 2, bytes(4), 32, 32))
        raw[20:22] = struct.pack('<H', 100)
        with self.assertRaises(Refused):
            parse_fnt(bytes(raw))


class Overflow(unittest.TestCase):
    def test_a_golden_glyph_overruns_the_ps2_buffer(self):
        f = parse_fnt(synthetic_golden())
        self.assertEqual(len(decode_glyph(f, 0)), 2048)
        self.assertTrue(would_overflow_the_ps2_glyph_buffer(f, 0))
        g = parse_fnt(golden_to_ps2_fnt(synthetic_golden()))
        self.assertFalse(would_overflow_the_ps2_glyph_buffer(g, 0))
        self.assertEqual(len(decode_glyph(g, PS2_GLYPHS - 1)), 512)


class Adapter(unittest.TestCase):
    def test_downscale_keeps_the_bar_and_clears_the_background(self):
        rows = [[1] * 64 for _ in range(64)]
        for y in range(10, 50):
            rows[y][20] = rows[y][21] = 15
        out = downscale_glyph(rows)
        self.assertEqual(len(out), 32)
        self.assertTrue(all(v == 0 for v in out[0]))                 # background (value 1) becomes 0
        self.assertEqual(out[10][10], 15)                            # a 2-wide bar at an even column is one full pixel
        self.assertEqual(out[4][10], 0)
        half = [[1] * 64 for _ in range(64)]
        half[20][20] = 15
        self.assertEqual(downscale_glyph(half)[10][10], (15 * 14 + 28) // 56)   # one of four pixels inked

    def test_metrics_are_halved(self):
        m = struct.pack('<bb', 6, 41) + struct.pack('<bb', 0, 0)
        self.assertEqual(halve_metrics(m, 2), struct.pack('<bb', 3, 21) + struct.pack('<bb', 0, 0))

    def test_adapter_output_has_the_ps2_shape(self):
        out = golden_to_ps2_fnt(synthetic_golden())
        f = parse_fnt(out)
        self.assertEqual((f['count'], f['w'], f['h'], f['packed']), (PS2_GLYPHS, 32, 32, 512))
        self.assertEqual(len(f['metrics']), 2 * PS2_GLYPHS)
        self.assertEqual(f['palette'], PALETTE)
        lay = ps2_slot_layout(out)
        self.assertEqual(lay['compression_at'], 32 + 64 + 4 + 2 * PS2_GLYPHS + 4 + 4 * PS2_GLYPHS)
        px = unpack_pixels(decode_glyph(f, 3), 32, 32)
        self.assertEqual(px[20][(3 * 7) % 29], 15)

    def test_adapter_refuses_other_fonts(self):
        with self.assertRaises(Refused):
            golden_to_ps2_fnt(build_fnt([bytes(512)] * PS2_GLYPHS, bytes(2 * PS2_GLYPHS), 32, 32))
        with self.assertRaises(Refused):
            golden_to_ps2_fnt(synthetic_golden(count=100))


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_headers(self):
        for key in ('ps2_font0', 'ps2_font1', 'golden_en', 'golden_jp'):
            s = self.m[key]
            self.assertEqual((s['header_u32_0'], s['palette_blocks'], s['metrics_flag']), (32, 1, 1), key)
            self.assertEqual(s['packed_bytes'], s['cell'][0] * s['cell'][1] // 2)
            ch = s['compression_header']
            self.assertEqual((ch[0], ch[1], ch[4], ch[5], ch[6], ch[7]),
                             (32, 6 * s['tree_records'], s['packed_bytes'], s['glyph_count'] + 1, 4 * (s['glyph_count'] + 1), s['glyph_count'] * s['packed_bytes']), key)
            self.assertEqual(ch[2], s['bitstream_bytes'])
            self.assertEqual(s['compression_offset'], 96 + 4 + s['metrics_bytes'] + 4 + s['aux_bytes'] + s['map_bytes'])
            self.assertGreaterEqual(s['metrics_bytes'], 2 * s['glyph_count'])
        self.assertEqual(self.m['ps2_font0']['glyph_count'], PS2_GLYPHS)
        self.assertEqual(self.m['ps2_font0']['cell'], [32, 32])
        self.assertEqual(self.m['golden_en']['cell'], [64, 64])

    def test_comparison(self):
        c = self.m['comparison']
        self.assertTrue(c['identical_palette'])
        self.assertEqual((c['golden_background_index'], c['ps2_background_index']), (1, 0))
        self.assertEqual(c['golden_glyphs_beyond_ps2_count']['en'], self.m['golden_en']['glyph_count'] - PS2_GLYPHS)
        self.assertEqual(self.m['ps2_font0']['palette_sha256'], self.m['golden_en']['palette_sha256'])
        self.assertTrue(all(340 <= i < 504 for i in c['golden_inked_where_ps2_blank']))

    def test_document(self):
        for needle in ('0x2716B0', '0x26E1E0', '0x26E1A0', '0x271FE0', '0x2718B4', 'golden_to_ps2_fnt', '3,709', '3,619', '504',
                       '2,418,552', '2,376,930', '62,642', '23,040', 'FONT1.FNT', 'heap', self.m['ps2_font0']['sha256'], self.m['golden_en']['sha256']):
            self.assertIn(needle, self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_FNT_GOLDEN') and os.environ.get('P4PC_FNT_PS2'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        import hashlib
        g = Path(os.environ['P4PC_FNT_GOLDEN']).read_bytes()
        p = Path(os.environ['P4PC_FNT_PS2']).read_bytes()
        m = json.loads(MAP.read_text(encoding='utf-8'))
        self.assertIn(hashlib.sha256(g).hexdigest(), (m['golden_en']['sha256'], m['golden_jp']['sha256']))
        self.assertEqual(hashlib.sha256(p).hexdigest(), m['ps2_font0']['sha256'])
        pf, gf = parse_fnt(p), parse_fnt(g)
        self.assertEqual((pf['count'], pf['w'], pf['h']), (504, 32, 32))
        self.assertEqual((gf['w'], gf['h']), (64, 64))
        self.assertEqual(pf['palette'], PALETTE)
        self.assertEqual(gf['palette'], PALETTE)
        for gl in range(PS2_GLYPHS):
            self.assertEqual(len(decode_glyph(pf, gl)), 512)
            self.assertEqual(len(decode_glyph(gf, gl)), 2048)
        self.assertTrue(would_overflow_the_ps2_glyph_buffer(gf, 33))
        out = golden_to_ps2_fnt(g)
        of = parse_fnt(out)
        self.assertEqual((of['count'], of['w'], of['h']), (504, 32, 32))
        self.assertEqual(ps2_slot_layout(out)['compression_at'], ps2_slot_layout(p)['compression_at'])   # same offsets as the real PS2 file
        for gl in range(PS2_GLYPHS):
            self.assertEqual(len(decode_glyph(of, gl)), 512)
        # the adapted 'A' keeps its ink: more than 5 % of the cell is above the background
        px = unpack_pixels(decode_glyph(of, 33), 32, 32)
        self.assertGreater(sum(1 for r in px for v in r if v > 4), 32 * 32 * 0.05)


if __name__ == '__main__':
    unittest.main()
