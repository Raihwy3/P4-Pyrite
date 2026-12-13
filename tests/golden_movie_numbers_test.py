#!/usr/bin/env python3
"""docs/golden_mode/specs/re/movie-numbers-golden-vs-ps2.md and golden-movie-numbers-map.json: the movie numbers the BF command MOVIE_PLAY (100) passes.

Always: the committed tables, the call-site list, the route function and the document.
With owner data named in the environment: P4PC_PS2_ELF re-reads the PS2 table (23 rows at 0x712C50); P4PC_GOLDEN_I386 (the 2020 i386 P4G.exe) re-reads the Golden table
(rows at 0xA62370); P4PC_GOLDEN_DIR re-scans the scheduler files of the install for command 100."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import golden_movie_numbers as M  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-movie-numbers-map.json'
DOC = RE_DIR / 'movie-numbers-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))
SCHEDULER_FILES = {'scheduler/scheduler_%02d.bf' % n for n in (1, 2, 3, 8, 10, 12)}


class Tables(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_ps2_table_is_indexed_by_the_script_number(self):
        rows = self.m['ps2_table']
        self.assertEqual(len(rows), M.PS2_ROWS)
        for r in rows:
            stem = r['path'].split('/')[-1].rsplit('.', 1)[0]
            self.assertEqual(stem.upper(), M.ps2_name(r['n']).upper(), r['n'])          # no shift: row 14 is P4CT014 ... row 20 is P4CT020
        self.assertEqual(rows[0]['path'].lower(), 'sfd/p3ctop.sfd')
        self.assertEqual(rows[13]['path'].lower(), 'sfd/p3ct030_01.sfd')
        self.assertTrue(all((r['width'], r['height']) == (640, 448) for r in rows))

    def test_golden_table(self):
        rows = {r['n']: r['path'] for r in self.m['golden_table']}
        for n in range(0, 50):
            stem = rows[n].split('/')[-1].rsplit('.', 1)[0]
            want = M.golden_name(n)
            if want is None:
                self.assertIn(stem, ('P4CT000', 'P3CT000'), n)
            else:
                self.assertEqual(stem, want, n)
        self.assertEqual((rows[21], rows[43], rows[44]), ('movie/P4CTOP1.mp4', 'movie/P4CTOP3.mp4', 'movie/P4CT043.mp4'))
        self.assertEqual(rows[50], 'movie/CHLIVE001.mp4')

    def test_same_numbers_same_movies_for_1_to_20(self):
        for n in list(range(1, 13)) + list(range(14, 21)) + [21]:
            self.assertEqual(M.ps2_name(n), M.golden_name(n), n)
        self.assertEqual((M.ps2_name(22), M.golden_name(22)), ('P4CTOP2', None))       # Golden kept the row, dropped the movie
        self.assertEqual(M.stage_a_route(22), ('ps2-row', 22, 'P4CTOP3'))

    def test_route(self):
        self.assertEqual(M.stage_a_route(5), ('ps2-row', 5, 'P4CT005'))
        self.assertEqual(M.stage_a_route(14), ('ps2-row', 14, 'P4CT014'))
        self.assertEqual(M.stage_a_route(13)[0], 'filler')
        self.assertEqual(M.stage_a_route(0)[0], 'filler')
        for n in (31, 36, 40):
            self.assertEqual(M.stage_a_route(n), ('golden-only', None, 'P4CT%03d' % n))
        self.assertEqual(M.stage_a_route(44), ('golden-only', None, 'P4CT043'))
        self.assertEqual(M.stage_a_route(43), ('golden-only', None, 'P4CTOP3'))
        self.assertEqual(M.stage_a_route(26)[0], 'refuse')
        self.assertEqual(M.stage_a_route(-1)[0], 'refuse')

    def test_procedure_dates(self):
        self.assertEqual(M.procedure_date('sdl08_30_PM_D'), (8, 30, 'PM', 'D'))
        self.assertIsNone(M.procedure_date('scheduler_chk_marie_d'))
        self.assertTrue(M.calendar_order(4, 11) < M.calendar_order(8, 23) < M.calendar_order(3, 21))

    def test_every_golden_only_call_is_after_the_first_dungeon(self):
        calls = [c for c in self.m['golden_bf_call_sites'] if c['number'] >= M.GOLDEN_ONLY_MIN]
        self.assertEqual(sorted({c['number'] for c in calls}), [31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 44])
        self.assertEqual(len(calls), 13)
        dated = [M.procedure_date(c['procedure']) for c in calls]
        self.assertEqual(sum(1 for x in dated if x is None), 2)                      # the two scheduler_chk_marie_d calls (Marie route, January/February files)
        first = min(M.calendar_order(mo, dy) for mo, dy, _, _ in (x for x in dated if x))
        self.assertGreaterEqual(first, M.calendar_order(8, 23))                      # nothing before August 23: no stage-A (April-May) path reaches them
        self.assertEqual({c['file'] for c in calls}, SCHEDULER_FILES)
        self.assertEqual(self.m['golden_bf_call_sites_in_arcs']['numbers'], {'3': 22, '7': 22, '11': 25, '14': 25, '15': 25, '16': 25, '17': 22})

    def test_direct_callers(self):
        self.assertEqual({c['number'] for c in self.m['golden_direct_callers']}, {17, 39, 41, 42, 43})

    def test_document(self):
        for needle in ('0x712C50', '0xA62370', 'SeqMovie_Start', 'sequenceRequest', 'P4CT043', 'P4CTOP3', 'sdl08_30_PM_D', 'sdl03_21_PM_B', '0x731EF0', '0x1472',
                       'no shift', 'golden-movie-numbers-map.json', 'golden_movie_numbers.py'):
            self.assertIn(needle, self.doc, needle)


def elf_va_to_offset(elf, va):
    phoff, = struct.unpack_from('<I', elf, 28)
    entsize, num = struct.unpack_from('<HH', elf, 42)
    for i in range(num):
        t, off, v, _, fsz = struct.unpack_from('<5I', elf, phoff + i * entsize)
        if t == 1 and v <= va < v + fsz:
            return off + va - v
    raise ValueError('va')


@unittest.skipUnless(os.environ.get('P4PC_PS2_ELF') and Path(os.environ['P4PC_PS2_ELF']).is_file(), 'PS2 executable not named in the environment')
class RealElf(unittest.TestCase):
    def test_table(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        elf = Path(os.environ['P4PC_PS2_ELF']).read_bytes()
        base = elf_va_to_offset(elf, 0x712C50)
        for r in m['ps2_table']:
            w = struct.unpack_from('<10I', elf, base + 0x28 * r['n'])
            name = elf[elf_va_to_offset(elf, w[1]):][:40].split(bytes((0,)))[0].decode()
            self.assertEqual((name, w[3], w[4]), (r['path'], r['width'], r['height']), r['n'])


@unittest.skipUnless(os.environ.get('P4PC_GOLDEN_I386') and Path(os.environ['P4PC_GOLDEN_I386']).is_file(), 'the 2020 i386 executable is not named in the environment')
class RealI386(unittest.TestCase):
    def test_table(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        exe = Path(os.environ['P4PC_GOLDEN_I386']).read_bytes()
        pe = struct.unpack_from('<I', exe, 0x3C)[0]
        nsec = struct.unpack_from('<H', exe, pe + 6)[0]
        opt = struct.unpack_from('<H', exe, pe + 20)[0]
        base = struct.unpack_from('<I', exe, pe + 24 + 28)[0]
        secs = [struct.unpack_from('<IIII', exe, pe + 24 + opt + i * 40 + 8) for i in range(nsec)]

        def off(va):
            for vs, rva, rs, ro in secs:
                if base + rva <= va < base + rva + max(vs, rs):
                    return ro + va - (base + rva)
            raise ValueError(hex(va))
        for r in m['golden_table']:
            o = off(0xA62370 + 0x50 * r['n'])
            self.assertEqual(exe[o:o + 0x50].split(bytes((0,)))[0].decode(), r['path'], r['n'])


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealInstall(unittest.TestCase):
    def test_scheduler_call_sites(self):
        sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
        import formats
        import golden_bf_scheduler_test as B
        m = json.loads(MAP.read_text(encoding='utf-8'))
        f = open(STEAM / 'data.cpk', 'rb')
        entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(f))}
        found = []
        for p in sorted(SCHEDULER_FILES):
            o, s, x = entries[p]
            f.seek(o)
            raw = f.read(s)
            data = formats.crilayla(raw) if x != s else raw
            calls, _ = B.scan_calls(data)
            found += [(p, pc, h[-1]) for pc, cmd, h in calls if cmd == 100 and h and h[-1] >= M.GOLDEN_ONLY_MIN]
        want = [(c['file'], c['pc'], c['number']) for c in m['golden_bf_call_sites'] if c['number'] >= M.GOLDEN_ONLY_MIN]
        self.assertEqual(sorted(found), sorted(want))


if __name__ == '__main__':
    unittest.main()
