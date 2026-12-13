#!/usr/bin/env python3
"""docs/golden_mode/specs/re/bf-first-days-golden-only-commands.md and golden-bf-first-days-map.json: the Golden-only BF commands that the scripts of the first days still call.

Always: the committed census and answer table (ids, argument counts, document), the scanner on synthetic scripts.
With the Golden install (P4PC_GOLDEN_DIR, default the Steam path): re-scans the 70 scripts and checks the committed census call site by call site."""
import json
import os
from pathlib import Path
import re
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import golden_bf_first_days as F  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-bf-first-days-map.json'
DOC = RE_DIR / 'bf-first-days-golden-only-commands.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def make_bf(words):
    code = b''
    for op, arg, payload in words:
        code += struct.pack('<Hh', op, arg)
        if payload is not None:
            code += struct.pack('<i', payload)
    head = bytearray(32 + 5 * 16)
    struct.pack_into('<4I', head, 32 + 16 * 2, 2, 4, len(code) // 4, len(head))
    return bytes(head) + code


class Committed(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_answers_cover_the_census(self):
        census = {int(c) for c in self.m['census']}
        self.assertEqual(census, set(F.ANSWERS))
        self.assertEqual({int(c): a for c, a in self.m['answers'].items()}, F.ANSWERS)
        self.assertEqual(len(census), 22)
        self.assertEqual(sum(e['calls'] for e in self.m['census'].values()), 555)
        for c, e in self.m['census'].items():
            self.assertEqual(sum(s['calls'] for s in e['scripts'].values()), e['calls'], c)

    def test_known_ids_are_not_in_the_census(self):
        for c in map(int, self.m['census']):
            self.assertNotIn(c, F.KNOWN)
            self.assertFalse(F.ps2_has(c), c)
        self.assertEqual(sorted(F.SCHEDULER_TABLE), self.m['known_ids_at_writing']['scheduler_table'])

    def test_argument_counts(self):
        # the 2020 handler registry (bf-handler-catalogue-i386.md, bf-field-commands-i386.md)
        want = {125: 0, 126: 0, 127: 0, 128: 1, 130: 0, 138: 0, 140: 2, 176: 0, 4156: 0, 4158: 0, 4159: 0, 4160: 2, 4161: 1, 4164: 2, 4165: 1, 4175: 0, 12356: 1, 12357: 4}
        for c, n in want.items():
            self.assertEqual(F.ANSWERS[c]['args'], n, c)
        self.assertEqual({F.ANSWERS[c]['shape'] for c in (126, 127, 4159)}, {'wait-by-name'})
        # results are read only where the document says so
        reads = {int(c): e['result_read_sites'] for c, e in self.m['census'].items() if e['result_read_sites']}
        self.assertEqual(reads, {138: 4, 176: 3, 4175: 1, 12364: 6})
        self.assertEqual({c for c, a in F.ANSWERS.items() if a['result'] is not None}, set(reads))

    def test_the_first_free_field_and_the_pair(self):
        sc = {n: v['calls'] for n, v in self.m['census']['126']['scripts'].items()}
        self.assertEqual(sc, {'f008.bf': 11})
        self.assertEqual(self.m['census']['4160']['scripts']['n006_005.bf'], {'calls': 72, 'packs': 1})
        self.assertEqual(self.m['census']['4160']['calls'], self.m['census']['4161']['calls'])
        self.assertEqual(self.m['census']['4160']['calls'], 212)

    def test_document(self):
        for c in self.m['census']:
            self.assertTrue(('| %s |' % c) in self.doc, c)
        for needle in ('f008.bf', 'consume 2, return 1', 'wait-by-name', 'RoomRack Setting', '22 ids, 555 call sites', 'cannot start', '4160 / 4161'):
            self.assertTrue(needle in self.doc, needle)


class Scanner(unittest.TestCase):
    def test_missing_and_result_read(self):
        # COMM 4160, COMM 138 then PUSHREG (result read), COMM 4152 (answered by the scheduler table), COMM 12 (PS2)
        bf = make_bf([(8, 4160, None), (8, 138, None), (4, 0, None), (8, 4152, None), (8, 12, None), (8, 12364, None)])
        self.assertEqual(F.missing(bf), [(0, 4160, False), (1, 138, True), (5, 12364, False)])
        cen = F.census({'a.bf': bf, 'b.bf': bf})
        self.assertEqual(cen[4160]['calls'], 2)
        self.assertEqual(cen[138]['result_read_sites'], 2)
        self.assertEqual(cen[12364]['scripts'], {'a.bf': 1, 'b.bf': 1})

    def test_immediate_words_are_skipped(self):
        bf = make_bf([(0, 0, 4160), (8, 4161, None)])      # PUSHI with payload 4160 must not be read as a command
        self.assertEqual(F.missing(bf), [(2, 4161, False)])


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not available')
class Installed(unittest.TestCase):
    def test_census_equals_the_committed_one(self):
        import formats
        m = json.loads(MAP.read_text(encoding='utf-8'))
        with open(STEAM / 'data.cpk', 'rb') as f, open(STEAM / 'data_e.cpk', 'rb') as fe:
            rd, rde = formats.file_reader(f), formats.file_reader(fe)
            ents = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(rd)}
            ents_e = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(rde)}

            def get(p, e=ents, r=rd):
                o, s, x = e[p.lower()]
                d = r(o, s)
                return formats.crilayla(d) if x != s else d
            scripts = {}
            for maj in range(1, 13):
                for mi in range(0, 12):
                    p = 'field/pack/fd%03d_%03d.arc' % (maj, mi)
                    if p in ents:
                        b = get(p)
                        var, es = formats.pak_entries(b)
                        for n, o, s in es:
                            if n.endswith('.bf'):
                                scripts['%s::%s' % (p, n)] = b[o:o + s]
            for p in m['scanned']['other']:
                scripts[p] = get(p, ents_e, rde) if p.lower() in ents_e else get(p)
            self.assertEqual(len(scripts), m['scanned']['scripts'])
            self.assertEqual(sum(1 for k in scripts if '::' in k), m['scanned']['field_pack_scripts'])
            by = {}
            for key, data in scripts.items():
                for pc, c, r in F.missing(data):
                    e = by.setdefault(c, dict(calls=0, result_read_sites=0, scripts={}))
                    e['calls'] += 1
                    e['result_read_sites'] += 1 if r else 0
                    nm = key.split('::')[-1]
                    s = e['scripts'].setdefault(nm, dict(calls=0, packs=set()))
                    s['calls'] += 1
                    s['packs'].add(key)
            got = {str(c): dict(calls=e['calls'], result_read_sites=e['result_read_sites'],
                                scripts={n: dict(calls=v['calls'], packs=len(v['packs'])) for n, v in sorted(e['scripts'].items())}) for c, e in sorted(by.items())}
            self.assertEqual(got, m['census'])


if __name__ == '__main__':
    unittest.main()
