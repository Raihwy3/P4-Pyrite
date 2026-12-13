#!/usr/bin/env python3
"""docs/golden_mode/specs/re/movies-golden-vs-ps2.md and golden-movies-ps2-map.json: the PS2 and Golden movie id tables, the by-name correspondence and the P4CTOP2 verdict.
Reads only committed documents; on the owner PC (P4PC_SLUS, P4PC_P4G_2020 and the Steam install) it also reads both executables' tables and the Golden USM headers."""
import hashlib
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-movies-ps2-map.json'
DOC = RE_DIR / 'movies-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))
P4G_2020 = [Path(os.environ['P4PC_P4G_2020'])] if os.environ.get('P4PC_P4G_2020') else []
P4G_2020_SHA = '045df0f213fd65fd2477a7a394bbfb2e2e717b451adb5433995abf728019dfda'
SLUS = Path(os.environ['P4PC_SLUS']) if os.environ.get('P4PC_SLUS') else None


def elf_segments(d):
    phoff, = struct.unpack_from('<I', d, 0x1C)
    entsize, num = struct.unpack_from('<HH', d, 0x2A)
    out = []
    for i in range(num):
        t, off, va, _pa, fs, _ms, _fl, _al = struct.unpack_from('<8I', d, phoff + i * entsize)
        if t == 1:
            out.append((va, off, fs))
    return out


class MoviesTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.map = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_tables_and_the_id_shift(self):
        ps2, gold = self.map['ps2_table']['names'], self.map['golden_table']['names']
        self.assertEqual((len(ps2), len(gold)), (23, 36))
        self.assertEqual(ps2[13], 'P4CT014')                     # no P4CT013 on the PS2 disc
        self.assertEqual(gold[14], 'P4CT014')
        self.assertEqual((ps2.index('P4CTOP1'), ps2.index('P4CTOP2')), (20, 21))
        self.assertEqual((gold.index('P4CTOP1'), gold.index('P4CTOP3')), (34, 35))
        self.assertNotIn('P4CTOP2', gold)
        for row in self.map['rows']:
            if row['golden_id'] is not None:
                self.assertEqual(gold[row['golden_id']], row['name'])
        shifted = [r['name'] for r in self.map['rows'] if r['golden_id'] is not None and r['golden_id'] != r['ps2_id']]
        self.assertEqual(shifted, ['P4CT%03d' % i for i in range(14, 21)] + ['P4CTOP1'])

    def test_same_name_same_movie(self):
        close = [r for r in self.map['rows'] if r.get('ratio')]
        self.assertEqual(len(close), 20)
        far = sorted(r['name'] for r in close if not 0.97 <= r['ratio'] <= 1.0)
        self.assertEqual(far, ['P4CT001', 'P4CT012', 'P4CT018'])    # re-cut scenes
        self.assertTrue(all(0.88 < r['ratio'] <= 1.0 for r in close))
        v = self.map['verdict']
        self.assertEqual(v['top1_ratio'], 0.993)
        self.assertEqual((v['top2_frames'], v['top3_frames']), (3276, 2817))
        sr = v['staff_roll']
        self.assertTrue(0.97 < sr['golden_frames'] / sr['ps2_frames'] < 1.1)
        self.assertEqual(self.map['golden_table']['language_variants']['P4CTOP3'], 'P4CTOP3_E')

    def test_golden_files(self):
        files = self.map['golden_files']
        self.assertEqual(len(files), 38)
        for needed in ('P4CTOP1.usm', 'P4CTOP3.usm', 'P4CTOP3_E.usm', 'P4CT042_E.usm'):
            self.assertIn(needed, files)
        self.assertNotIn('P4CTOP2.usm', files)
        self.assertNotIn('P4CT000.usm', files)
        self.assertEqual(self.map['golden_frames']['P4CT013.usm'], 1)

    def test_doc_names_the_verdict(self):
        for needle in ('P4CTOP2', 'P4CTOP3', '0x5BC186', '0x961788', 'by name', 'P4SR', 'P4CT042'):
            self.assertIn(needle, self.doc)

    def test_real_ps2_table(self):
        if SLUS is None or not SLUS.exists():
            self.skipTest('no PS2 executable')
        d = SLUS.read_bytes()
        segs = elf_segments(d)

        def off(va):
            return next(o + va - v for v, o, s in segs if v <= va < v + s)
        names = []
        for i in range(23):
            o = off(0x5BC186 + 0x30 * i)
            names.append(d[o:o + 0x20].split(b'\0')[0].decode().rsplit('.', 1)[0])
        self.assertEqual(names, self.map['ps2_table']['names'])

    def test_real_golden_table_and_usm_headers(self):
        cpk = STEAM / 'data_movie.cpk'
        d = next((p.read_bytes() for p in P4G_2020 if p.exists() and hashlib.sha256(p.read_bytes()).hexdigest() == P4G_2020_SHA), None)
        if d is None or not cpk.exists():
            self.skipTest('no 2020 P4G.exe / Steam install')
        pe = struct.unpack_from('<I', d, 0x3C)[0]
        nsec, = struct.unpack_from('<H', d, pe + 6)
        optsz, = struct.unpack_from('<H', d, pe + 20)
        base, = struct.unpack_from('<I', d, pe + 24 + 28)
        secs = []
        for i in range(nsec):
            o = pe + 24 + optsz + 40 * i
            _vsz, rva, rsz, raw = struct.unpack_from('<4I', d, o + 8)
            secs.append((rva, raw, rsz))

        def off(va):
            r = va - base
            return next(raw + r - rva for rva, raw, rsz in secs if rva <= r < rva + rsz)

        def cstr(va):
            o = off(va)
            return d[o:d.index(b'\0', o)].decode('latin1')
        names = []
        for i in range(36):
            names.append(cstr(struct.unpack_from('<I', d, off(0x961788 + 4 * i))[0]).rsplit('.', 1)[0])
        self.assertEqual(names, self.map['golden_table']['names'])
        sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
        import formats
        frames = {}
        with open(cpk, 'rb') as f:
            r = formats.file_reader(f)
            for p, o, st, ex in formats.cpk_entries(r):
                name = p.split('/')[-1]
                head = r(o, 0x2000)
                pos = 0
                while pos + 8 <= len(head):
                    size, = struct.unpack_from('>I', head, pos + 4)
                    body = head[pos + 8:pos + 8 + size]
                    pay = body[body[1]:size - struct.unpack_from('>H', body, 2)[0]]
                    if pay[:4] == b'@UTF':
                        try:
                            row = formats.utf_table(pay)[0]
                        except Exception:
                            row = {}
                        if 'total_frames' in row:
                            frames[name] = row['total_frames']
                            break
                    pos += 8 + size
        self.assertEqual(frames, self.map['golden_frames'])


if __name__ == '__main__':
    unittest.main()
