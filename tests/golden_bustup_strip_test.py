#!/usr/bin/env python3
"""docs/golden_mode/specs/re/bustup-strip-golden-vs-ps2.md and golden-bustup-strip-map.json: Golden's bust-up strip (the blink overlay) as the PS2 loader's 512 x 64 strip member.

Always: the draw geometry, the blink cycle, the converter on a synthetic strip (the patch lands where the rule says), the committed map and the document.
With owner data named in the environment:
  P4PC_GOLDEN_I386    the 2020 i386 P4G.exe: the 55-row strip table at 0x9D2390 and the blink table at 0x99C700 are re-read
  P4PC_GOLDEN_DIR     the Steam install: only one table name has a bust-up file; bustup/b33_1_0.bin's strip is converted (shape, box)
  P4PC_PS2_BUSTUP     the PS2's BUSTUP/B33_1_0.BIN: the converted strip's patch box is compared with the PS2 strip's."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_bustup as B  # noqa: E402
import golden_bustup_strip as S  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-bustup-strip-map.json'
DOC = RE_DIR / 'bustup-strip-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def pe_offset(exe, va):
    pe = struct.unpack_from('<I', exe, 0x3C)[0]
    nsec = struct.unpack_from('<H', exe, pe + 6)[0]
    opt = struct.unpack_from('<H', exe, pe + 20)[0]
    base = struct.unpack_from('<I', exe, pe + 24 + 28)[0]
    for i in range(nsec):
        vs, rva, rs, ro = struct.unpack_from('<IIII', exe, pe + 24 + opt + i * 40 + 8)
        if base + rva <= va < base + rva + max(vs, rs):
            return ro + va - (base + rva)
    raise ValueError(hex(va))


def rect_strip(x0, y0, x1, y1, colour=(210, 60, 60, 128)):
    px = [(0, 0, 0, 0)] * (S.GOLDEN_STRIP[0] * S.GOLDEN_STRIP[1])
    for y in range(y0, y1):
        for x in range(x0, x1):
            px[y * S.GOLDEN_STRIP[0] + x] = colour
    return px


def box(w, h, px):
    xs = [i % w for i, p in enumerate(px) if p[3] > 8]
    ys = [i // w for i, p in enumerate(px) if p[3] > 8]
    return (min(xs), max(xs) + 1, min(ys), max(ys) + 1)


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_geometry(self):
        self.assertEqual(S.strip_units(33, 1, 0, {}), 100)
        self.assertEqual(S.strip_texel_row(33, 1, 0, {}), 200)
        self.assertEqual(S.strip_texel_row(8, 1, 1, {(8, 1, 1): 32}), 264)
        lo, hi = S.strip_window(0.395, -40, 200)
        self.assertAlmostEqual(lo, 58.23, 1)
        self.assertAlmostEqual(hi, 220.25, 1)
        # the strip texture covers rows 0..255: the window (162 rows) lies inside for the default transform
        self.assertTrue(0 <= lo and hi <= 256)

    def test_blink_cycle(self):
        c = S.blink_cycle()
        self.assertEqual(c, [(1, 2), (0, 100), (1, 2), (0, 2), (1, 2), (0, 80), (1, 3)])
        self.assertEqual(S.blink_period(), 189)
        self.assertEqual(S.TICK_TABLE, tuple(self.m['blink']['tick_table']))
        # the strip is drawn for 7 of 189 units per period: a blink, not the resting face
        self.assertEqual(sum(d for f, d in c[1:] if f), 7)

    def test_converter_places_the_patch(self):
        s, tx, ty, off = 0.4, 50, -40, 200
        px = rect_strip(400, 100, 500, 140)
        out = S.golden_strip_to_ps2(px, s, tx, ty, off)
        self.assertEqual(len(out), 64 + 1024 + 512 * 64)            # 33,856: the PS2 strip member
        w, h, rgba = B.tmx_psmt8_rgba(out)
        self.assertEqual((w, h), (512, 64))
        x0, x1, y0, y1 = box(w, h, rgba)
        self.assertLessEqual(abs(x0 - (400 * s + tx)), 1.5)
        self.assertLessEqual(abs(x1 - (500 * s + tx)), 1.5)
        self.assertLessEqual(abs(y0 - ((100 + off) * s + ty - 62)), 1.5)
        self.assertLessEqual(abs(y1 - ((140 + off) * s + ty - 62)), 1.5)
        body = B.build_tmx_psmt8(512, 256, bytes(512 * 256), [(0, 0, 0, 0)] * 256)
        bin2 = S.ps2_bin_with_strip('1_2_3', body, out)
        self.assertEqual(len(bin2), 166784)
        self.assertEqual([n for n, o, sz in B.pak_v1(bin2)], ['b1_2_3.tmx', 'm1_2_3.tmx'])

    def test_empty_strip_stays_transparent(self):
        out = S.golden_strip_to_ps2([(0, 0, 0, 0)] * (1024 * 256), 0.395, 57, -40, 200)
        w, h, rgba = B.tmx_psmt8_rgba(out)
        self.assertFalse(any(p[3] for p in rgba))
        self.assertEqual(len(out), 33856)

    def test_map(self):
        m = self.m
        self.assertEqual(len(m['table']), 55)
        self.assertEqual(m['table'][0]['name'], 'b2_1_1')
        self.assertEqual(m['table'][0]['w8'], 0)
        self.assertTrue(all(r['w8'] == 32 for r in m['table'][1:]))
        self.assertTrue(all(r['w4'] == 0 and r['w6'] == 0 and r['w10'] == 0 for r in m['table']))
        self.assertEqual(m['table_names_present_in_data_cpk'], ['b2_1_1'])
        self.assertEqual(m['geometry']['default_top_texels'], 200)
        self.assertEqual(m['blink']['period_units'], 189)
        v = m['validation']
        self.assertEqual(v['window']['at_least_90_percent_inside'], v['window']['non_empty'])
        self.assertGreater(v['iou']['offset_200_better'], 0.95 * v['iou']['with_ps2_twin'])
        self.assertGreater(v['box']['within_6px_x'], 0.9 * v['box']['pairs'])
        self.assertGreater(v['box']['within_6px_y'], 0.8 * v['box']['pairs'])

    def test_document(self):
        for needle in ('0x776C20', '0x9D2390', '0x5DD680', '0x99C700', '200 texels', '100 screen units', '512 x 64', '33,856', 'golden_bustup_strip.py', 'golden-bustup-strip-map.json',
                       'blink', 'b2_1_1', '189', 'empty', '166,784'):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_GOLDEN_I386') and Path(os.environ['P4PC_GOLDEN_I386']).is_file(), 'the 2020 i386 executable is not named in the environment')
class RealI386(unittest.TestCase):
    def test_table_and_ticks(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        exe = Path(os.environ['P4PC_GOLDEN_I386']).read_bytes()
        o = pe_offset(exe, 0x9D2390)
        for r in m['table']:
            row = exe[o + 12 * r['index']:o + 12 * r['index'] + 12]
            self.assertEqual(('b%d_%d_%d' % (row[2], row[1], row[0]), struct.unpack_from('<hhhh', row, 4)), (r['name'], (r['w4'], r['w6'], r['w8'], r['w10'])))
        t = struct.unpack_from('<4i', exe, pe_offset(exe, 0x99C700))
        self.assertEqual(t, (3, 100, 2, 2))


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealInstall(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import formats
        cls.formats = formats
        cls.f = open(STEAM / 'data.cpk', 'rb')
        cls.entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(cls.f))}
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))

    def read(self, name):
        o, s, x = self.entries[name]
        self.f.seek(o)
        raw = self.f.read(s)
        return self.formats.crilayla(raw) if x != s else raw

    def transform(self, n):
        t = json.loads((RE_DIR / 'golden-bustup-ps2-map.json').read_text(encoding='utf-8'))['transforms']
        return t['by_character'].get(str(n), t['default'])

    def test_only_one_table_name_has_a_file(self):
        have = [r['name'] for r in self.m['table'] if 'bustup/%s.bin' % r['name'] in self.entries]
        self.assertEqual(have, self.m['table_names_present_in_data_cpk'])

    @unittest.skipUnless(os.environ.get('P4PC_PS2_BUSTUP') and Path(os.environ['P4PC_PS2_BUSTUP']).is_file(), 'the PS2 B33_1_0.BIN is not named in the environment')
    def test_first_event_strip(self):
        data = self.read('bustup/b33_1_0.bin')
        var, ents = self.formats.pak_entries(data)
        members = {n: data[off:off + size] for n, off, size in ents}
        strip = members['m33_1_0.tmx']
        t = B.parse_tmx(strip)
        self.assertEqual((t['w'], t['h'], t['pixel']), (1024, 256, 0))
        rgba = [tuple(strip[B.TMX_HEADER + 4 * i:B.TMX_HEADER + 4 * i + 4]) for i in range(1024 * 256)]
        row = self.transform(33)
        out = S.golden_strip_to_ps2(rgba, row['s'], row['tx'], row['ty'], S.strip_texel_row(33, 1, 0, {}))
        ps2 = Path(os.environ['P4PC_PS2_BUSTUP']).read_bytes()
        pm = {n: ps2[off:off + size] for n, off, size in B.pak_v1(ps2)}
        w, h, a = B.tmx_psmt8_rgba(out)
        w2, h2, b = B.tmx_psmt8_rgba(pm['m33_1_0.tmx'])
        self.assertEqual((w, h), (w2, h2))
        ba, bb = box(w, h, a), box(w2, h2, b)
        self.assertLessEqual(abs((ba[0] + ba[1]) / 2 - (bb[0] + bb[1]) / 2), 8)
        self.assertLessEqual(abs((ba[2] + ba[3]) / 2 - (bb[2] + bb[3]) / 2), 8)
        self.assertEqual(len(out), len(pm['m33_1_0.tmx']))


if __name__ == '__main__':
    unittest.main()
