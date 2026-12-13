#!/usr/bin/env python3
"""docs/golden_mode/specs/re/minimap-spr-golden-vs-ps2.md and golden-minimap-spr-ps2-map.json: the PS2 map UI sprite files `smap/i_mini_map01.spr` and
`smap/fld_map_01.spr` (loaded from the disc by path through the SPR object loader 0x46AEA0, task 0x2AC400) and `smap/symbol/smap_p.tmx` (texture upload by name)
against Golden's init_free.bin members: the SPR0 shape comparison, the pass-through check of fld_map_01.spr (same shape; the differing bytes are in fields the draw
does not read) and the stage-a shell for i_mini_map01.spr (`blank_minimap_spr`: the PS2 table shape with the PS2 sprite rectangles on transparent textures).
Reads only committed documents. When the environment names the owner's files (P4PC_MAP_DIR with ps2_*.spr / gold_*.spr / *_smap_p.tmx as written by the
measurement script) the checks are also run on them."""
import hashlib
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-minimap-spr-ps2-map.json'
DOC = RE_DIR / 'minimap-spr-golden-vs-ps2.md'

SPR_HEADER = 0x20
SPRITE_BYTES = 0x80
TMX_HEADER = 0x40
PSM_BYTES = {0x13: 1.0, 0x14: 0.5}
# fields of a sprite entry the draw function 0x46B380 reads: mode word +0x18 (bit 0 flip, bit 1 flip, bit 3 colour scale), +0x2C (blend bits), +0x44/+0x48 (offset),
# +0x54..+0x60 (rectangle), +0x64..+0x73 (corner colours), +0x74/+0x76 (size override); everything else is not read by that function
DRAW_READS = [(0x14, 4), (0x18, 4), (0x2C, 4), (0x44, 8), (0x54, 16), (0x64, 16), (0x74, 4)]


class Refused(Exception):
    pass


def palette_bytes(psm):
    return 0x400 if psm == 0x13 else 0x40


def make_tmx(w, h, psm, flag=0):
    pal, pix = bytes(palette_bytes(psm)), bytes(int(w * h * PSM_BYTES[psm]))
    head = bytearray(TMX_HEADER)
    struct.pack_into('<HHI', head, 0, 2, flag, TMX_HEADER + len(pal) + len(pix))
    head[8:12] = b'TMX0'
    struct.pack_into('<HHHH', head, 0x10, 1, w, h, psm)
    return bytes(head) + pal + pix


def parse_tmx(tmx):
    if len(tmx) < TMX_HEADER or tmx[0] != 2 or tmx[1] != 0 or tmx[8:11] != b'TMX':
        raise Refused('not a TMX0 member')
    flag, total = struct.unpack_from('<HI', tmx, 2)
    pal, w, h, psm = struct.unpack_from('<HHHH', tmx, 0x10)
    if psm not in PSM_BYTES or total != len(tmx) or total != TMX_HEADER + palette_bytes(psm) + int(w * h * PSM_BYTES[psm]):
        raise Refused('TMX size does not match its header')
    return dict(w=w, h=h, psm=psm, flag=flag)


def parse_spr(spr):
    """The PS2 SPR object loader (state machine 0x46AB90): `tc` texture entries and `sc` sprite entries read sequentially from 0x20; sprite entries are 0x80 bytes."""
    if len(spr) < SPR_HEADER or spr[8:12] != b'SPR0':
        raise Refused('not an SPR0 member')
    tc, sc = struct.unpack_from('<hh', spr, 0x14)
    if tc < 0 or sc < 0 or SPR_HEADER + 8 * (tc + sc) > len(spr):
        raise Refused('table outside the member')
    tex, sprites = [], []
    for i in range(tc):
        off, = struct.unpack_from('<I', spr, SPR_HEADER + 8 * i + 4)
        if off + TMX_HEADER > len(spr):
            raise Refused('texture outside the member')
        size, = struct.unpack_from('<I', spr, off + 4)
        if off + size > len(spr):
            raise Refused('texture outside the member')
        tex.append(parse_tmx(spr[off:off + size]))
    for i in range(sc):
        off, = struct.unpack_from('<I', spr, SPR_HEADER + 8 * (tc + i) + 4)
        if off + SPRITE_BYTES > len(spr):
            raise Refused('sprite outside the member')
        e = spr[off:off + SPRITE_BYTES]
        sprites.append(dict(offset=off, tex=struct.unpack_from('<i', e, 0x14)[0], mode=struct.unpack_from('<I', e, 0x18)[0],
                            rect=list(struct.unpack_from('<4I', e, 0x54)), raw=e))
    return tex, sprites


def write_spr(textures, sprite_entries):
    tc, sc = len(textures), len(sprite_entries)
    sprites_at = SPR_HEADER + 8 * (tc + sc)
    pos = (sprites_at + SPRITE_BYTES * sc + 15) // 16 * 16
    offs = []
    for t in textures:
        offs.append(pos)
        pos = (pos + len(t) + 15) // 16 * 16
    out = bytearray(pos)
    out[8:12] = b'SPR0'
    struct.pack_into('<II', out, 0, 1, 0)
    struct.pack_into('<I', out, 0x0C, SPR_HEADER)
    struct.pack_into('<I', out, 0x10, len(out) - 4)
    struct.pack_into('<hhII', out, 0x14, tc, sc, SPR_HEADER, SPR_HEADER + 8 * tc)
    for i, o in enumerate(offs):
        struct.pack_into('<II', out, SPR_HEADER + 8 * i, 0, o)
        out[o:o + len(textures[i])] = textures[i]
    for i, e in enumerate(sprite_entries):
        struct.pack_into('<II', out, SPR_HEADER + 8 * (tc + i), 0, sprites_at + SPRITE_BYTES * i)
        out[sprites_at + SPRITE_BYTES * i:sprites_at + SPRITE_BYTES * (i + 1)] = e
    return bytes(out)


def sprite_entry(tex, rect, mode=4):
    e = bytearray(SPRITE_BYTES)
    struct.pack_into('<i', e, 0x14, tex)
    struct.pack_into('<I', e, 0x18, mode)
    struct.pack_into('<4I', e, 0x54, *rect)
    e[0x64:0x74] = b'\x80' * 16
    return bytes(e)


def blank_minimap_spr(shape):
    """Stage-a shell with the PS2 table shape: the PS2 textures (size, psm) transparent, the PS2 sprite entries (texture index, rectangle, mode word)."""
    return write_spr([make_tmx(w, h, int(psm, 16)) for w, h, psm in shape['textures']],
                     [sprite_entry(t, r, m) for t, r, m in shape['sprites']])


def draw_fields(entry):
    """The bytes of a sprite entry the draw function reads, without the mode word (compared separately: its bit 2 is not read by 0x46B380)."""
    return b''.join(entry[off:off + n] for off, n in DRAW_READS if off != 0x18)


def compare_pass_through(a, b):
    """fld_map_01.spr: same table shape (texture headers, sprite count) and, per sprite, the same texture index, rectangle and draw-read fields; the mode word may differ in
    bit 2 only. Returns the list of (sprite, what) differences beyond that (empty = the draw cannot tell the two files apart)."""
    ta, sa = parse_spr(a)
    tb, sb = parse_spr(b)
    if ta != tb or len(sa) != len(sb):
        raise Refused('different table shape')
    bad = []
    for k, (x, y) in enumerate(zip(sa, sb)):
        if x['tex'] != y['tex'] or x['rect'] != y['rect']:
            raise Refused('sprite %d has another texture or rectangle' % k)
        if x['mode'] & ~4 != y['mode'] & ~4:
            bad.append((k, 'mode'))
        if draw_fields(x['raw']) != draw_fields(y['raw']):
            bad.append((k, 'draw'))
    return bad


class Model(unittest.TestCase):
    SHAPE = dict(textures=[[128, 128, '0x14'], [64, 64, '0x13'], [64, 64, '0x14']], sprites=[[0, [1, 1, 89, 87], 4], [1, [1, 1, 31, 30], 5], [2, [0, 0, 0, 0], 4]])

    def test_shell(self):
        s = blank_minimap_spr(self.SHAPE)
        tex, sprites = parse_spr(s)
        self.assertEqual([(t['w'], t['h'], t['psm']) for t in tex], [(128, 128, 0x14), (64, 64, 0x13), (64, 64, 0x14)])
        self.assertEqual([(x['tex'], x['rect'], x['mode']) for x in sprites], [(0, [1, 1, 89, 87], 4), (1, [1, 1, 31, 30], 5), (2, [0, 0, 0, 0], 4)])
        self.assertEqual(len(s) % 16, 0)

    def test_refusals(self):
        s = blank_minimap_spr(self.SHAPE)
        with self.assertRaises(Refused):
            parse_spr(s[:30])
        with self.assertRaises(Refused):
            parse_spr(b'\0' * 12 + b'XXXX' + s[16:])
        with self.assertRaises(Refused):
            parse_spr(s[:300])

    def test_pass_through_check(self):
        a = blank_minimap_spr(self.SHAPE)
        self.assertEqual(compare_pass_through(a, a), [])
        # mode bit 2 and bytes the draw does not read may differ
        b = bytearray(a)
        _, sp = parse_spr(a)
        o = sp[1]['offset']
        struct.pack_into('<I', b, o + 0x18, 1)
        struct.pack_into('<I', b, o + 0x10, 0xDEADBEEF)
        self.assertEqual(compare_pass_through(a, bytes(b)), [])
        # but another flip bit is a difference, another rectangle a refusal
        c = bytearray(a)
        struct.pack_into('<I', c, o + 0x18, 2)
        self.assertEqual(compare_pass_through(a, bytes(c)), [(1, 'mode')])
        d = bytearray(a)
        struct.pack_into('<I', d, o + 0x54, 7)
        with self.assertRaises(Refused):
            compare_pass_through(a, bytes(d))


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_numbers(self):
        m = self.m
        p, g = m['mini_map']['ps2'], m['mini_map']['golden']
        self.assertEqual((p['size'], g['size']), (17680, 273696))
        self.assertEqual((len(p['textures']), len(p['sprites'])), (3, 14))
        self.assertEqual((len(g['textures']), len(g['sprites'])), (4, 13))
        self.assertTrue(all(t[3] == 1 for t in g['textures']))               # every Golden texture is a doubled one
        self.assertTrue(all(t[3] == 0 for t in p['textures']))
        shell = blank_minimap_spr(dict(textures=[t[:3] for t in p['textures']], sprites=p['sprites']))
        self.assertEqual(len(shell), m['mini_map']['shell_size'])
        self.assertEqual(hashlib.sha256(shell).hexdigest(), m['mini_map']['shell_sha256'])
        f = m['fld_map']
        self.assertEqual((f['ps2']['size'], f['golden']['size']), (28896, 28896))
        self.assertEqual(f['differing_bytes'], 33)
        self.assertEqual(f['texture_bytes_identical'], True)
        self.assertEqual(f['shape'], dict(textures=4, sprites=20))
        self.assertEqual(m['smap_p']['identical'], True)

    def test_document(self):
        for needle in ('0x2AC400', '0x46AEA0', '0x46B380', '0x2B07A0', '17,680', '273,696', '28,896', 'blank_minimap_spr', 'smap_p.tmx', 'fld_map_01.spr',
                       self.m['mini_map']['ps2']['sha256'], self.m['mini_map']['golden']['sha256'], self.m['fld_map']['golden']['sha256']):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_MAP_DIR'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        d = Path(os.environ['P4PC_MAP_DIR'])
        m = json.loads(MAP.read_text(encoding='utf-8'))
        rd = lambda n: (d / n).read_bytes()
        sha = lambda b: hashlib.sha256(b).hexdigest()
        pm, gm = rd('ps2_i_mini_map01.spr'), rd('gold_i_mini_map01x2.spr')
        self.assertEqual((sha(pm), sha(gm)), (m['mini_map']['ps2']['sha256'], m['mini_map']['golden']['sha256']))
        tex, sprites = parse_spr(pm)
        shape = dict(textures=[[t['w'], t['h'], hex(t['psm'])] for t in tex], sprites=[[x['tex'], x['rect'], x['mode']] for x in sprites])
        self.assertEqual(shape['textures'], [t[:3] for t in m['mini_map']['ps2']['textures']])
        shell = blank_minimap_spr(shape)
        self.assertEqual(sha(shell), m['mini_map']['shell_sha256'])
        self.assertEqual(parse_spr(shell)[1][5]['rect'], sprites[5]['rect'])
        fa, fb = rd('ps2_fld_map_01.spr'), rd('gold_fld_map_01.spr')
        self.assertEqual((sha(fa), sha(fb)), (m['fld_map']['ps2']['sha256'], m['fld_map']['golden']['sha256']))
        self.assertEqual(compare_pass_through(fa, fb), [])
        self.assertEqual(sum(1 for x, y in zip(fa, fb) if x != y), m['fld_map']['differing_bytes'])
        self.assertEqual(rd('ps2_smap_p.tmx'), rd('gold_smap_p.tmx'))


if __name__ == '__main__':
    unittest.main()
