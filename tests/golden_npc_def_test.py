#!/usr/bin/env python3
"""docs/golden_mode/specs/re/npc-def-dat-golden-vs-ps2.md and golden-npc-def-ps2-map.json: the PS2 NPC definition table (0x231380:
4-byte rows {u16 id, i16 flags}, linear search, flag bits 0..3 choose the model variant 1..4) as an executable model, the
comparison of Golden's larger table, and checks of the committed data table against the document. Reads only committed documents.
When the environment names the owner's files (P4PC_NPCDEF_GOLDEN, P4PC_NPCDEF_PS2) the model is also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-npc-def-ps2-map.json'
DOC = RE_DIR / 'npc-def-dat-golden-vs-ps2.md'


class Refused(Exception):
    pass


def parse_npc_def(data):
    if len(data) < 8:
        raise Refused('short header')
    payload, count = struct.unpack_from('<II', data, 0)
    if 8 + 4 * count > len(data) or payload != 4 * count:
        raise Refused('header does not match the rows')
    rows = [struct.unpack_from('<Hh', data, 8 + 4 * i) for i in range(count)]
    if [r[0] for r in rows] != sorted(r[0] for r in rows):
        raise Refused('rows are not sorted by id')
    return rows


def make_npc_def(rows):
    return struct.pack('<II', 4 * len(rows), len(rows)) + b''.join(struct.pack('<Hh', i, f) for i, f in rows)


def lookup_flags(rows, npc_id):
    """0x231380: the first row with the id; 0 when absent (the flag register starts at 0)."""
    for i, f in rows:
        if i == npc_id:
            return f
    return 0


def ps2_variant(flags, v):
    """Model variant 1..4 (0 when flags <= 0); `v` = bits 0..1 of the season helper 0x110D60 (0..3)."""
    if flags <= 0:
        return 0
    if v & 1:
        a = 1 if flags & 0xC else 0
    else:
        a = 0 if flags & 3 else 1
    if v & 2:
        return 2 * a + (2 if flags & 0xA else 1)
    return 2 * a + (1 if flags & 5 else 2)


def ps2_model_path(prefix, npc_id, variant):
    return '%s%s/n%d_%d.RMD' % (prefix, 'npc2' if npc_id >= 0xC50 else 'npc', npc_id, variant)


class Model(unittest.TestCase):
    def test_round_trip_and_checks(self):
        rows = [(1, 15), (2, 5), (3, 10)]
        self.assertEqual(parse_npc_def(make_npc_def(rows)), rows)
        with self.assertRaises(Refused):
            parse_npc_def(make_npc_def(rows)[:-2])
        with self.assertRaises(Refused):
            parse_npc_def(make_npc_def([(2, 5), (1, 5)]))
        with self.assertRaises(Refused):
            parse_npc_def(bytes(4))

    def test_variant_table(self):
        # hand-checked against 0x231440..0x2314D8; columns = season value v 0..3
        self.assertEqual([ps2_variant(5, v) for v in range(4)], [1, 3, 1, 3])
        self.assertEqual([ps2_variant(10, v) for v in range(4)], [2, 4, 2, 4])
        self.assertEqual([ps2_variant(15, v) for v in range(4)], [1, 3, 2, 4])
        self.assertEqual([ps2_variant(48, v) for v in range(4)], [4, 2, 3, 1])   # Golden-only flags: low nibble 0
        self.assertEqual(ps2_variant(0, 0), 0)
        self.assertEqual(ps2_variant(-1, 3), 0)
        for f in range(1, 64):
            for v in range(4):
                self.assertIn(ps2_variant(f, v), (1, 2, 3, 4))

    def test_high_bits_never_change_the_variant(self):
        for f in range(1, 16):
            for hi in (0x10, 0x20, 0x30):
                for v in range(4):
                    self.assertEqual(ps2_variant(f | hi, v), ps2_variant(f, v))

    def test_model_path(self):
        self.assertEqual(ps2_model_path('model/', 79, 2), 'model/npc/n79_2.RMD')
        self.assertEqual(ps2_model_path('model/', 0xC50, 1), 'model/npc2/n3152_1.RMD')

    def test_lookup(self):
        rows = [(1, 15), (5, 5)]
        self.assertEqual(lookup_flags(rows, 5), 5)
        self.assertEqual(lookup_flags(rows, 6), 0)
        self.assertEqual(ps2_variant(lookup_flags(rows, 6), 0), 0)


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_sizes(self):
        for side in ('ps2', 'golden'):
            s = self.m[side]
            self.assertEqual(s['size'], 8 + 4 * s['rows'])
            self.assertEqual(s['header'], [4 * s['rows'], s['rows']])
        self.assertEqual(self.m['golden']['size'] - self.m['ps2']['size'], 224)
        self.assertEqual(len(self.m['golden_only_ids']), self.m['golden']['rows'] - self.m['ps2']['rows'])

    def test_histograms(self):
        for side in ('ps2', 'golden'):
            self.assertEqual(sum(self.m['flag_value_histogram'][side].values()), self.m[side]['rows'])
        self.assertTrue(self.m['ps2_ids_all_in_golden'])
        self.assertTrue(self.m['shared_low_nibble_equal'])
        self.assertEqual(set(self.m['flag_value_histogram']['ps2']), {'5', '10', '15'})

    def test_document(self):
        for needle in ('0x231380', '0x231330', '0x6358D0', '0x6358F0', '0x635910', '0xC50', 'ps2_variant', '56 Golden-only',
                       '1,284', '1,508', self.m['ps2']['sha256'], self.m['golden']['sha256']):
            self.assertIn(needle, self.doc, needle)
        for i in self.m['golden_only_low_nibble_zero']:
            self.assertIn(str(i), self.doc)


@unittest.skipUnless(os.environ.get('P4PC_NPCDEF_GOLDEN') and os.environ.get('P4PC_NPCDEF_PS2'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        import hashlib
        g = Path(os.environ['P4PC_NPCDEF_GOLDEN']).read_bytes()
        p = Path(os.environ['P4PC_NPCDEF_PS2']).read_bytes()
        m = json.loads(MAP.read_text(encoding='utf-8'))
        self.assertEqual(hashlib.sha256(g).hexdigest(), m['golden']['sha256'])
        self.assertEqual(hashlib.sha256(p).hexdigest(), m['ps2']['sha256'])
        gr, pr = parse_npc_def(g), parse_npc_def(p)
        self.assertEqual(make_npc_def(pr), p)
        self.assertEqual(make_npc_def(gr), g)
        for i, f in pr:
            gf = lookup_flags(gr, i)
            for v in range(4):
                self.assertEqual(ps2_variant(gf, v), ps2_variant(f, v), (i, v))
        self.assertEqual([i for i, _ in gr if i not in dict(pr)], m['golden_only_ids'])


if __name__ == '__main__':
    unittest.main()
