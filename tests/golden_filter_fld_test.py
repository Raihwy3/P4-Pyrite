#!/usr/bin/env python3
"""docs/golden_mode/specs/re/filter-fld-golden-vs-ps2.md and golden-filter-fld-ps2-map.json: the PS2 field screen-filter table
(fldSky.c: 256 records of 292 bytes, `u32 mode` + 72 RGBA words, addressed by index; loader 0x1605A0 copies exactly 0x12400 bytes) as an
executable model, the validating pass-through `golden_to_ps2_filter` (Golden's init_free.bin::field/FILTER.FLD is the same layout) and checks
of the committed data table against the document. Reads only committed documents. When the environment names the owner's files
(P4PC_FILTER_GOLDEN, P4PC_FILTER_PS2) the model is also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-filter-fld-ps2-map.json'
DOC = RE_DIR / 'filter-fld-golden-vs-ps2.md'

RECORD = 292                 # 0x124: the index multiply at 0x160720 / 0x1614A0 is ((i*9)*8 + i) * 4
RECORDS = 256
SIZE = RECORD * RECORDS      # 0x12400, the byte count copied by 0x1605A0
COLOURS = 72                 # 9 columns x 8 rows
ALPHAS = (0x00, 0x80, 0xFF)


class Refused(Exception):
    pass


def parse_filter(data):
    if len(data) != SIZE:
        raise Refused('size %d is not 0x12400' % len(data))
    out = []
    for i in range(RECORDS):
        w = struct.unpack_from('<%dI' % (1 + COLOURS), data, i * RECORD)
        out.append((w[0], list(w[1:])))
    return out


def make_filter(records):
    return b''.join(struct.pack('<%dI' % (1 + COLOURS), m, *c) for m, c in records)


def ps2_record_offset(index):
    """0x160720: v = index*9; v = v*8 + index; offset = v*4 = index * 292."""
    return ((index * 9) * 8 + index) * 4


def ps2_cell(colours, col, row):
    """0x160980..: the four corner words of a cell (words 1, 2 and 10, 11 of the record for cell (0, 0)): row stride 9 words."""
    return [colours[row * 9 + col], colours[row * 9 + col + 1], colours[(row + 1) * 9 + col], colours[(row + 1) * 9 + col + 1]]


def golden_to_ps2_filter(data):
    """Golden init_free.bin::field/FILTER.FLD -> the PS2 DATA/FIELD/FILTER.FLD: the same layout; validates and returns the bytes unchanged."""
    recs = parse_filter(data)
    for i, (mode, colours) in enumerate(recs):
        if mode > 3:
            raise Refused('record %d: mode %d' % (i, mode))
        for c in colours:
            if (c >> 24) not in ALPHAS:
                raise Refused('record %d: alpha 0x%02x' % (i, c >> 24))
    return bytes(data)


def synthetic():
    recs = []
    for i in range(RECORDS):
        recs.append((1 if i == 241 else 0, [0x80000000 | (i << 8) | k for k in range(COLOURS)] if i else [0] * COLOURS))
    return make_filter(recs)


class Model(unittest.TestCase):
    def test_sizes(self):
        self.assertEqual(SIZE, 0x12400)
        self.assertEqual(SIZE, 74752)
        self.assertEqual(len(synthetic()), SIZE)
        self.assertEqual([ps2_record_offset(i) for i in (0, 1, 2, 255)], [0, 292, 584, 255 * 292])

    def test_round_trip(self):
        d = synthetic()
        self.assertEqual(make_filter(parse_filter(d)), d)
        self.assertEqual(golden_to_ps2_filter(d), d)

    def test_cell_corners(self):
        recs = parse_filter(synthetic())
        c = recs[5][1]
        self.assertEqual(ps2_cell(c, 0, 0), [c[0], c[1], c[9], c[10]])
        self.assertEqual(len(recs[5][1]), 72)

    def test_refusals(self):
        d = synthetic()
        with self.assertRaises(Refused):
            golden_to_ps2_filter(d[:-4])
        bad = bytearray(d)
        struct.pack_into('<I', bad, 7 * RECORD, 4)
        with self.assertRaises(Refused):
            golden_to_ps2_filter(bytes(bad))
        bad = bytearray(d)
        struct.pack_into('<I', bad, 7 * RECORD + 8, 0x40000000)
        with self.assertRaises(Refused):
            golden_to_ps2_filter(bytes(bad))


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_numbers(self):
        m = self.m
        self.assertEqual((m['record_bytes'], m['records']), (RECORD, RECORDS))
        self.assertEqual((m['ps2']['size'], m['golden']['size']), (SIZE, SIZE))
        self.assertEqual(m['ps2']['nonzero_modes'], {'241': 1})
        self.assertEqual(m['golden']['nonzero_modes'], {'241': 1})
        self.assertEqual(m['ps2']['all_zero_records'], [0])
        self.assertEqual(m['golden']['all_zero_records'], [0, 252, 253, 254, 255])
        self.assertEqual(m['differing_records'], [28, 252, 253, 254, 255])
        self.assertEqual(m['equal_records'], 251)
        self.assertEqual(set(m['differing_words'].values()), {72})

    def test_document(self):
        for needle in ('0x1605A0', '0x1604A0', '0x160720', '0x16149C', 'fldSky.c', '74,752', '292', '251 of the 256', 'init_free.bin',
                       'golden_to_ps2_filter', self.m['ps2']['sha256'], self.m['golden']['sha256']):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_FILTER_GOLDEN') and os.environ.get('P4PC_FILTER_PS2'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        import hashlib
        m = json.loads(MAP.read_text(encoding='utf-8'))
        g = Path(os.environ['P4PC_FILTER_GOLDEN']).read_bytes()
        p = Path(os.environ['P4PC_FILTER_PS2']).read_bytes()
        self.assertEqual(hashlib.sha256(g).hexdigest(), m['golden']['sha256'])
        self.assertEqual(hashlib.sha256(p).hexdigest(), m['ps2']['sha256'])
        self.assertEqual(golden_to_ps2_filter(g), g)
        self.assertEqual(golden_to_ps2_filter(p), p)
        gr, pr = parse_filter(g), parse_filter(p)
        self.assertEqual([i for i in range(RECORDS) if gr[i] != pr[i]], m['differing_records'])
        self.assertEqual([gr[i][0] for i in range(RECORDS)], [pr[i][0] for i in range(RECORDS)])
        self.assertEqual(make_filter(gr), g)


if __name__ == '__main__':
    unittest.main()
