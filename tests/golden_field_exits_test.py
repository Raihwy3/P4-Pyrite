#!/usr/bin/env python3
"""docs/golden_mode/specs/re/field-exits-and-town-routes-golden-vs-ps2.md and golden-field-exits-map.json: the exits of the Dojima house, the shopping district and Junes.

Always: the reach reader on synthetic bytes, the committed map and the document.
With owner data named in the environment:
  P4PC_GOLDEN_DIR  the Steam install: the exit tables of f008_002 / f007_002 / f009_004 are re-read from the fdNNN_MMM.arc packs and compared with the map"""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_bf_proc_index as P  # noqa: E402
import golden_field_exits as X  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-field-exits-map.json'
DOC = RE_DIR / 'field-exits-and-town-routes-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def synthetic_bf():
    """e0: push 0 8 2 8, COMM 48, CALL 1 / e1: COMM 59, COMM 60 / e2: COMM 50 (no targets)."""
    d = bytearray(P.build_bf(['e0', 'e1', 'e2'], code_words=10))
    w, n, o = P.sections(bytes(d))[P.SECTION_PROCS]
    for k, pc in enumerate((0, 6, 8)):
        struct.pack_into('<I', d, o + k * w + 24, pc)
    w, n, o = P.sections(bytes(d))[P.SECTION_CODE]
    words = [(29, 0), (29, 8), (29, 2), (29, 8), (8, 48), (P.OP_CALL, 1), (8, 59), (8, 60), (8, 50), (14, 0)]
    for i, (op, a) in enumerate(words):
        struct.pack_into('<Hh', d, o + 4 * i, op, a)
    return bytes(d)


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_reach(self):
        data = synthetic_bf()
        r = X.reach(data, 0)
        self.assertEqual(r, dict(fields=[(8, 2, 8)], lmap=True, tv=True, event=False))
        self.assertEqual(X.reach(data, 1), dict(fields=[], lmap=True, tv=True, event=False))
        self.assertEqual(X.reach(data, 2), dict(fields=[], lmap=False, tv=False, event=True))
        self.assertEqual(X.reach(data, 9), dict(fields=[], lmap=False, tv=False, event=False))

    def test_exits(self):
        e = bytearray(44)
        e[0xC], e[0xD] = 1, 2
        struct.pack_into('<H', e, 0xE, 48)
        struct.pack_into('<i', e, 0x10, 0)
        e2 = bytearray(e)
        struct.pack_into('<i', e2, 0x10, 65535)
        rows = X.exits(bytes(e) + bytes(e2), synthetic_bf())
        self.assertEqual(rows[0][:3], (0, 48, 'e0'))
        self.assertEqual(rows[0][3]['fields'], [(8, 2, 8)])
        self.assertEqual(rows[1], (1, 48, None, None))

    def test_map_tables(self):
        f = self.m['fields']
        self.assertEqual({k: len(v) for k, v in f.items()},
                         {'f007_001:ps2': 3, 'f007_001:gold': 5, 'f007_002:ps2': 8, 'f007_002:gold': 11, 'f007_003:ps2': 7, 'f007_003:gold': 9,
                          'f008_001:ps2': 19, 'f008_001:gold': 20, 'f008_002:ps2': 13, 'f008_002:gold': 15, 'f009_004:ps2': 2, 'f009_004:gold': 2})

        def row(key, proc):
            return [r for r in f[key] if r['proc'] == proc][0]
        self.assertEqual(row('f008_002:ps2', 'call_street_02')['fields'], [[8, 1, 0]])
        self.assertEqual(row('f008_002:gold', 'call_street_02')['fields'], [[8, 1, 0]])
        self.assertTrue(row('f008_002:ps2', 'call_lmap')['lmap'])
        self.assertEqual(row('f008_002:gold', 'call_lmap')['fields'], [[7, 1, 0], [8, 1, 0], [8, 1, 2], [8, 2, 0], [8, 2, 1], [8, 2, 9], [8, 9, 0], [10, 2, 0]])
        self.assertEqual(row('f007_001:gold', 'myhouse_entrance')['fields'], [[7, 2, 1]])
        self.assertEqual(row('f007_002:gold', 'upstair_myroom')['fields'], [[7, 3, 0]])
        self.assertEqual(row('f007_003:ps2', 'door_living_room')['fields'], [[7, 2, 0]])
        self.assertEqual(row('f009_004:gold', 'go_foodcourt')['fields'], [[9, 4, 1]])
        self.assertEqual(row('f008_001:gold', 'call_street2shrine')['fields'], [[8, 9, 0]])
        # in the shopping districts every panel-0 entry is a map exit
        for key in ('f008_002:ps2', 'f008_001:ps2', 'f008_002:gold', 'f008_001:gold'):
            self.assertTrue(all(r['lmap'] for r in f[key] if r['panel'] == 0), key)

    def test_map_day(self):
        d = self.m['d11_pm_b']
        self.assertEqual(d['ps2'], [['E104', 1], ['E105', 1], ['E105', 2]])
        self.assertEqual(d['gold'], [['E104', 1], ['E105', 1], ['jump', 8, 2, 8]])
        self.assertEqual(self.m['e105_002']['field'], [7, 1])
        self.assertFalse(self.m['e105_002']['golden_scheduler_uses'])

    def test_document(self):
        for needle in ('0x172360', 'COMM 48 (major, minor, entrance, 0)', 'CALL_LMAP', 'call_street_02', 'call_street2shrine', 'E105_002', '(8, 2, 8, 0)', 'push:1100,150', 'skipfield:9:4', 'choose:3',
                       'Enter the TV', 'golden-field-exits-map.json', 'golden_field_exits.py', 'go_foodcourt', 'myhouse_entrance'):
            self.assertTrue(needle in self.doc, needle)


def _golden_pack(major, minor):
    import formats
    name = 'field/pack/fd%03d_%03d.arc' % (major, minor)
    for cpk in ('data_e.cpk', 'data.cpk'):
        f = open(STEAM / cpk, 'rb')
        entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(f))}
        if name in entries:
            o, s, x = entries[name]
            f.seek(o)
            raw = f.read(s)
            f.close()
            data = formats.crilayla(raw) if x != s else raw
            variant, es = formats.pak_entries(data)
            return data, {n.lower(): (o2, s2) for n, o2, s2 in es}
        f.close()
    return None, None


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealGolden(unittest.TestCase):
    def test_exit_tables(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))['fields']
        for major, minor in ((8, 2), (7, 2), (9, 4)):
            data, mem = _golden_pack(major, minor)
            o, s = mem['h%03d_%03d.bin' % (major, minor)]
            o2, s2 = mem['f%03d.bf' % major]
            rows = X.exits(data[o:o + s], data[o2:o2 + s2])
            want = m['f%03d_%03d:gold' % (major, minor)]
            self.assertEqual(len(rows), len(want))
            for r, w in zip(rows, want):
                self.assertEqual((r[0], r[1], r[2]), (w['entry'], w['panel'], w['proc']))
                self.assertEqual([list(x) for x in r[3]['fields']] if r[3] else None, w['fields'])


if __name__ == '__main__':
    unittest.main()
