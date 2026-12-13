#!/usr/bin/env python3
"""docs/golden_mode/specs/re/bustup-golden-vs-ps2.md and golden-bustup-ps2-map.json: Golden's RGBA32 bust-ups as the PS2 portrait loader's 8-bit BINs.

Always: container/TMX/CLUT vectors, the geometric transform and the palette on synthetic images, the committed map and the document.
With owner data named in the environment:
  P4PC_GOLDEN_DIR     the Steam install: the container sizes of the 1,010 bust-ups are re-read from the CPK table of contents, and bustup/b33_1_0.bin is converted
  P4PC_PS2_BUSTUP     the PS2's BUSTUP/B33_1_0.BIN (extracted from the disc): the converted portrait is compared with it (silhouette overlap)."""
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

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-bustup-ps2-map.json'
DOC = RE_DIR / 'bustup-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def disc_image(w, h, cx, cy, r, colour=(200, 40, 40, 128)):
    px = []
    for y in range(h):
        for x in range(w):
            px.append(colour if (x - cx) ** 2 + (y - cy) ** 2 <= r * r else (0, 0, 0, 0))
    return px


class Container(unittest.TestCase):
    def test_pak_v1_round_trip_and_the_ps2_sizes(self):
        body = bytes(range(256)) * (132160 // 256) + bytes(132160 % 256)
        strip = bytes(33856)
        both = B.build_pak_v1([('b33_1_0.tmx', body), ('m33_1_0.tmx', strip)])
        self.assertEqual(len(both), 166784)                           # the size of 837 of the 844 PS2 BUSTUP BINs
        self.assertEqual([(n, o, s) for n, o, s in B.pak_v1(both)], [('b33_1_0.tmx', 256, 132160), ('m33_1_0.tmx', 132672, 33856)])
        only = B.build_pak_v1([('b4_26_1.tmx', body)])
        self.assertEqual(len(only), 132672)                           # the four body-only PS2 files
        self.assertEqual(B.pak_v1(both)[1][1] % 64, 0)
        with self.assertRaises(B.BustupError):
            B.pak_v1(both[:300])

    def test_tmx_header(self):
        pal = [(i, 255 - i, 7, min(i, 0x80)) for i in range(256)]
        t = B.build_tmx_psmt8(8, 4, bytes(range(32)), pal)
        self.assertEqual(len(t), 0x40 + 1024 + 32)
        self.assertEqual(t[8:12], b'TMX0')
        self.assertEqual(struct.unpack_from('<HHI', t, 0), (2, 0, len(t)))
        p = B.parse_tmx(t)
        self.assertEqual((p['palette_count'], p['palette_format'], p['w'], p['h'], p['pixel'], p['mips']), (1, 0, 8, 4, 0x13, 0))
        self.assertEqual(p['tail'], bytes((0, 0, 0, 0xFF)) + bytes(36))        # the same 40 bytes in all 1,684 members of the PS2 files
        g = B.build_tmx_rgba32(2, 2, bytes(16))
        self.assertEqual((B.parse_tmx(g)['pixel'], B.parse_tmx(g)['palette_count'], len(g)), (0, 0, 0x40 + 16))
        with self.assertRaises(B.BustupError):
            B.parse_tmx(bytes(64))

    def test_clut_swizzle(self):
        self.assertEqual([B.clut_swizzle(i) for i in (0, 7, 8, 15, 16, 23, 24, 31, 32, 40)], [0, 7, 16, 23, 8, 15, 24, 31, 32, 48])
        self.assertEqual(sorted(B.clut_swizzle(i) for i in range(256)), list(range(256)))
        self.assertTrue(all(B.clut_swizzle(B.clut_swizzle(i)) == i for i in range(256)))

    def test_psmt8_decode_round_trip(self):
        pal = [(i, i, i, min(i, 0x80)) for i in range(256)]
        t = B.build_tmx_psmt8(4, 2, bytes((0, 1, 8, 16, 17, 24, 200, 255)), pal)
        w, h, px = B.tmx_psmt8_rgba(t)
        self.assertEqual((w, h), (4, 2))
        self.assertEqual([p[0] for p in px], [0, 1, 8, 16, 17, 24, 200, 255])
        self.assertEqual([p[3] for p in px], [0, 2, 16, 32, 34, 48, 255, 255])       # GS alpha 0x80 doubles to 255
        with self.assertRaises(B.BustupError):
            B.tmx_psmt8_rgba(B.build_tmx_rgba32(1, 1, bytes(4)))


class Geometry(unittest.TestCase):
    def test_translation_and_scale(self):
        src = disc_image(64, 64, 32, 32, 12)
        # s = 0.5, destination 32 x 32 canvas, tx = 4, ty = -2: the disc centre (32, 32) lands at (20, 14), radius 6
        out = B.transform_body(src, 64, 64, 0.5, 4, -2, 32, 32)
        opaque = [(i % 32, i // 32) for i, p in enumerate(out) if p[3] > 64]
        cx = sum(x for x, _ in opaque) / len(opaque)
        cy = sum(y for _, y in opaque) / len(opaque)
        self.assertAlmostEqual(cx, 20, delta=0.6)
        self.assertAlmostEqual(cy, 14, delta=0.6)
        self.assertAlmostEqual(len(opaque), 3.14159 * 36, delta=18)
        self.assertEqual(out[0], (0, 0, 0, 0))

    def test_outside_is_transparent_and_colour_is_not_darkened_at_the_edge(self):
        src = disc_image(16, 16, 8, 8, 5, (10, 200, 90, 128))
        out = B.transform_body(src, 16, 16, 0.5, 0, 0, 8, 8)
        for p in out:
            if p[3]:
                self.assertEqual(p[:3], (10, 200, 90))          # non-premultiplied: the colour of a half-covered pixel is the source colour
                self.assertLessEqual(p[3], 128)
        self.assertTrue(any(0 < p[3] < 128 for p in out))

    def test_translation_off_the_canvas(self):
        src = disc_image(16, 16, 8, 8, 5)
        self.assertEqual([p for p in B.transform_body(src, 16, 16, 1.0, 100, 100, 8, 8) if p[3]], [])


class Palette(unittest.TestCase):
    def test_quantize(self):
        px = [(0, 0, 0, 0)] * 10 + [(255, 0, 0, 128)] * 5 + [(0, 255, 0, 64)] * 5 + [(10, 20, 30, 128)] * 3
        idx, pal = B.quantize(px)
        self.assertEqual(len(pal), 256)
        self.assertEqual(pal[0], (0, 0, 0, 0))
        self.assertEqual(list(idx[:10]), [0] * 10)
        self.assertTrue(all(i > 0 for i in idx[10:]))
        self.assertEqual({pal[i] for i in idx[10:15]}, {(255, 0, 0, 0x80)})
        self.assertEqual({pal[i][3] for i in idx[15:20]}, {64})                    # the GS alpha is carried unscaled
        self.assertLessEqual(max(a for *_, a in pal), 0x80)

    def test_many_colours_stay_within_255(self):
        px = [((i * 7) % 256, (i * 13) % 256, (i * 29) % 256, 128) for i in range(3000)]
        idx, pal = B.quantize(px)
        self.assertLessEqual(len({i for i in idx}), 256)
        err = sum(abs(px[n][0] - pal[i][0]) for n, i in enumerate(idx)) / len(px)
        self.assertLess(err, 24)


class Converter(unittest.TestCase):
    def test_golden_body_to_ps2(self):
        src = disc_image(1024, 1024, 512, 600, 200, (180, 160, 120, 128))
        tmx = B.golden_body_to_ps2(src, 0.4, 51, -40)
        p = B.parse_tmx(tmx)
        self.assertEqual((p['w'], p['h'], p['pixel'], p['palette_count'], len(tmx)), (512, 256, 0x13, 1, 132160))
        w, h, px = B.tmx_psmt8_rgba(tmx)
        self.assertEqual(px[0][3], 0)
        # centre (512, 600) -> (0.4 * 512 + 51, 0.4 * 600 - 40) = (255.8, 200)
        self.assertEqual(px[200 * 512 + 256][:3], (180, 160, 120))
        self.assertEqual(px[200 * 512 + 256][3], 255)                              # 0x80 doubles to 255 when decoded for display
        rows = [y for y in range(h) for x in range(w) if px[y * w + x][3] > 200]
        self.assertAlmostEqual(min(rows), 200 - 80, delta=2)
        self.assertEqual(len(B.ps2_bin('33_1_0', tmx)), 132672)

    def test_bin_names(self):
        t = B.build_tmx_psmt8(2, 2, bytes(4), [(0, 0, 0, 0)] * 256)
        names = [n for n, _, _ in B.pak_v1(B.ps2_bin('33_1_0', t, t))]
        self.assertEqual(names, ['b33_1_0.tmx', 'm33_1_0.tmx'])


class Committed(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_populations(self):
        p, g = self.m['ps2'], self.m['golden']
        self.assertEqual(p['files'], sum(p['shapes'].values()))
        self.assertEqual(p['shapes']['b512x256+m512x64'], 838)
        self.assertEqual(g['files'], 1010)
        self.assertEqual(sum(g['by_size'].values()), 1010)
        self.assertEqual(g['by_size']['5243084'], 1008)
        names = self.m['names']
        self.assertEqual(names['shared'] + names['ps2_only'], p['files'])
        self.assertEqual(names['shared'] + names['golden_only'], g['files'])

    def test_transform_table(self):
        t = self.m['transforms']
        self.assertGreaterEqual(len(t['by_character']), 40)
        for cid, row in t['by_character'].items():
            self.assertTrue(0.36 <= row['s'] <= 0.45, cid)
            self.assertTrue(30 <= row['tx'] <= 100, cid)
            self.assertTrue(-70 <= row['ty'] <= -10, cid)
            self.assertGreaterEqual(row['iou'], 0.8, cid)
        d = t['default']
        self.assertTrue(0.38 <= d['s'] <= 0.42 and 40 <= d['tx'] <= 70 and -50 <= d['ty'] <= -30)
        self.assertGreater(t['global_default_mean_iou'], 0.7)
        self.assertGreater(t['per_character_mean_iou'], t['global_default_mean_iou'])

    def test_document(self):
        for needle in ('PAK v1', 'PAK v2', '5,243,084', 'stripOffset', '0x3E', 'fclBankSlotConfigure', '0x5DD6C0', 'golden_body_to_ps2', 'CSM1', '0x80',
                       '1,010', '844', '782', 'b33_1_0', 'golden-bustup-ps2-map.json', 'golden_bustup.py'):
            self.assertIn(needle, self.doc, needle)


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealGolden(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import formats
        cls.formats = formats
        cls.f = open(STEAM / 'data.cpk', 'rb')
        cls.entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(cls.f))}
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))

    def test_sizes(self):
        sizes = {}
        for p, (o, s, x) in self.entries.items():
            if p.startswith('bustup/'):
                sizes[str(x)] = sizes.get(str(x), 0) + 1
        self.assertEqual(sizes, self.m['golden']['by_size'])

    @unittest.skipUnless(os.environ.get('P4PC_PS2_BUSTUP') and Path(os.environ['P4PC_PS2_BUSTUP']).is_file(), 'the PS2 B33_1_0.BIN is not named in the environment')
    def test_first_event_portrait(self):
        o, s, x = self.entries['bustup/b33_1_0.bin']
        self.f.seek(o)
        raw = self.f.read(s)
        data = self.formats.crilayla(raw) if x != s else raw
        var, ents = self.formats.pak_entries(data)
        self.assertEqual(var, 'pak-v2')
        members = {n: data[off:off + size] for n, off, size in ents}
        body = members['b33_1_0.tmx']
        t = B.parse_tmx(body)
        self.assertEqual((t['w'], t['h'], t['pixel']), (1024, 1024, 0))
        rgba = [tuple(body[B.TMX_HEADER + 4 * i:B.TMX_HEADER + 4 * i + 4]) for i in range(1024 * 1024)]
        row = self.m['transforms']['by_character']['33'] if '33' in self.m['transforms']['by_character'] else self.m['transforms']['default']
        out = B.golden_body_to_ps2(rgba, row['s'], row['tx'], row['ty'])
        ps2 = Path(os.environ['P4PC_PS2_BUSTUP']).read_bytes()
        pm = {n: ps2[off:off + size] for n, off, size in B.pak_v1(ps2)}
        w, h, a = B.tmx_psmt8_rgba(out)
        w2, h2, b = B.tmx_psmt8_rgba(pm['b33_1_0.tmx'])
        self.assertEqual((w, h), (w2, h2))
        inter = sum(1 for p, q in zip(a, b) if p[3] > 8 and q[3] > 8)
        union = sum(1 for p, q in zip(a, b) if p[3] > 8 or q[3] > 8)
        self.assertGreater(inter / union, 0.85)
        self.assertEqual(len(out), len(pm['b33_1_0.tmx']))


if __name__ == '__main__':
    unittest.main()
