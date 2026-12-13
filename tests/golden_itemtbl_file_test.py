#!/usr/bin/env python3
"""docs/golden_mode/specs/re/itemtbl-bin-golden-vs-ps2.md and golden-itemtbl-ps2-map.json: the PS2 boot-time load of INIT/ITEMTBL.BIN
(task 0x1117C0 copies the WHOLE file over the static item table at 0x79BF00) as an executable model, Golden's two-section file, and the
reference converter `golden_to_ps2_itemtbl` (Golden init_free.bin::init/itemtbl.bin -> the PS2-shaped file: section 0 cut to the PS2 domain),
plus checks of the committed data table against the document. Reads only committed documents. When the environment names the owner's files
(P4PC_ITEMTBL_GOLDEN, P4PC_ITEMTBL_GOLDEN_JP, P4PC_ITEMTBL_PS2) the model is also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-itemtbl-ps2-map.json'
DOC = RE_DIR / 'itemtbl-bin-golden-vs-ps2.md'

ROW = 68                     # P4ItemRow
HEADER = 16                  # {u32 rows, 1, 256, 1}
PS2_ROWS = 1536
GOLDEN_ROWS = 2560
PS2_SIZE = HEADER + PS2_ROWS * ROW       # 104,464
TABLE_BASE = 0x79BF00        # the memcpy destination of 0x111858 (lui 0x7A, addiu -0x4100); rows start at +0x10 (0x79BF10, gp-0x4E50 after 0x104C50)


class Refused(Exception):
    pass


def header(rows):
    return struct.pack('<4I', rows, 1, 256, 1)


def parse_sections(data):
    """Golden: section 0 = header + rows x 68, section 1 = header + rows x name width (names by item ID); the file ends after section 1.
    PS2: section 0 only. Returns (rows0, rows1_or_None, name_width)."""
    if len(data) < HEADER:
        raise Refused('short file')
    r0, a, b, c = struct.unpack_from('<4I', data, 0)
    if (a, b, c) != (1, 256, 1):
        raise Refused('section 0 header words')
    end0 = HEADER + r0 * ROW
    if end0 > len(data):
        raise Refused('section 0 runs past the file')
    if end0 == len(data):
        return r0, None, 0
    r1, a, b, c = struct.unpack_from('<4I', data, end0)
    if (a, b, c) != (1, 256, 1) or r1 != r0:
        raise Refused('section 1 header')
    rest = len(data) - end0 - HEADER
    if rest % r1:
        raise Refused('section 1 size is not a multiple of its row count')
    return r0, r1, rest // r1


def ps2_boot_copy(file_bytes, region_rows=PS2_ROWS):
    """0x111830..0x111874: when the read is ready, memcpy(0x79BF00, file data, file size from the handle), destroy the handle, 0x104C50.
    Returns the number of bytes written past the end of the PS2-sized table region (the file size is not clamped)."""
    return max(0, len(file_bytes) - (HEADER + region_rows * ROW))


def golden_to_ps2_itemtbl(data):
    """Golden init/itemtbl.bin (two sections, 2,560 rows) -> the PS2-shaped file: header {1536, 1, 256, 1} and the first 1,536 rows of
    section 0 (same P4ItemRow layout); the names section and the Golden-only rows 1536..2559 are not part of the PS2 file."""
    r0, r1, width = parse_sections(data)
    if r0 < PS2_ROWS:
        raise Refused('fewer than %d rows' % PS2_ROWS)
    if r0 != GOLDEN_ROWS:
        raise Refused('row count %d is not the measured Golden domain' % r0)
    if r1 is None or not 16 <= width <= 32:
        raise Refused('names section missing or odd (width %d)' % width)
    return header(PS2_ROWS) + data[HEADER:HEADER + PS2_ROWS * ROW]


def synthetic_golden(rows=GOLDEN_ROWS, width=24):
    s0 = b''.join(bytes([i & 255]) * ROW for i in range(rows))
    s1 = b''.join(b'item%d' % i + bytes(width - len(b'item%d' % i)) for i in range(rows))
    return header(rows) + s0 + header(rows) + s1


def synthetic_ps2():
    return header(PS2_ROWS) + b''.join(bytes([i & 255]) * ROW for i in range(PS2_ROWS))


class Model(unittest.TestCase):
    def test_sizes(self):
        self.assertEqual(PS2_SIZE, 104464)
        self.assertEqual(len(synthetic_ps2()), PS2_SIZE)
        self.assertEqual(len(synthetic_golden()), HEADER + GOLDEN_ROWS * ROW + HEADER + GOLDEN_ROWS * 24)
        self.assertEqual(len(synthetic_golden()), 235552)

    def test_sections(self):
        self.assertEqual(parse_sections(synthetic_ps2()), (PS2_ROWS, None, 0))
        self.assertEqual(parse_sections(synthetic_golden()), (GOLDEN_ROWS, GOLDEN_ROWS, 24))
        self.assertEqual(parse_sections(synthetic_golden(width=22))[2], 22)
        with self.assertRaises(Refused):
            parse_sections(synthetic_ps2()[:HEADER + 10])
        with self.assertRaises(Refused):
            parse_sections(struct.pack('<4I', 5, 2, 256, 1))

    def test_unconverted_file_overflows_the_ps2_table(self):
        self.assertEqual(ps2_boot_copy(synthetic_ps2()), 0)
        self.assertEqual(ps2_boot_copy(synthetic_golden()), 235552 - PS2_SIZE)

    def test_converter(self):
        g = synthetic_golden()
        out = golden_to_ps2_itemtbl(g)
        self.assertEqual(len(out), PS2_SIZE)
        self.assertEqual(out, synthetic_ps2())
        self.assertEqual(ps2_boot_copy(out), 0)
        self.assertEqual(parse_sections(out), (PS2_ROWS, None, 0))
        for bad in (synthetic_golden(rows=2559), synthetic_golden(rows=1536), synthetic_golden(width=40), synthetic_ps2(), g[:-1]):
            with self.assertRaises(Refused):
                golden_to_ps2_itemtbl(bad)


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_numbers(self):
        m = self.m
        self.assertEqual(m['ps2']['size'], PS2_SIZE)
        self.assertEqual(m['ps2']['header'], [PS2_ROWS, 1, 256, 1])
        for k, width in (('golden_data_e', 24), ('golden_data', 22)):
            g = m[k]
            self.assertEqual(g['header0'], [GOLDEN_ROWS, 1, 256, 1])
            self.assertEqual(g['header1'], [GOLDEN_ROWS, 1, 256, 1])
            self.assertEqual(g['size'], HEADER + GOLDEN_ROWS * ROW + HEADER + GOLDEN_ROWS * width)
            self.assertEqual(g['name_width'], width)
        self.assertEqual(m['section0_data_equals_data_e'], True)
        self.assertEqual(m['identical_rows'] + m['differing_rows'], PS2_ROWS)
        self.assertEqual((m['identical_rows'], m['differing_rows']), (1182, 354))
        self.assertEqual(m['golden_only_rows_nonzero'], 1024)
        self.assertEqual(m['converted']['size'], PS2_SIZE)
        self.assertEqual(sum(m['differing_words_by_offset'].values()) >= m['differing_rows'], True)

    def test_document(self):
        for needle in ('0x1117C0', '0x111858', '0x79BF00', '0x104C50', '0x111AE0', '0x1113B0', '104,464', '235,552', '1,182', '354',
                       'golden_to_ps2_itemtbl', 'init_free.bin', self.m['ps2']['sha256'], self.m['golden_data_e']['sha256']):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(all(os.environ.get(k) for k in ('P4PC_ITEMTBL_GOLDEN', 'P4PC_ITEMTBL_GOLDEN_JP', 'P4PC_ITEMTBL_PS2')),
                     'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        import hashlib
        m = json.loads(MAP.read_text(encoding='utf-8'))
        g = Path(os.environ['P4PC_ITEMTBL_GOLDEN']).read_bytes()
        gj = Path(os.environ['P4PC_ITEMTBL_GOLDEN_JP']).read_bytes()
        p = Path(os.environ['P4PC_ITEMTBL_PS2']).read_bytes()
        self.assertEqual(hashlib.sha256(g).hexdigest(), m['golden_data_e']['sha256'])
        self.assertEqual(hashlib.sha256(gj).hexdigest(), m['golden_data']['sha256'])
        self.assertEqual(hashlib.sha256(p).hexdigest(), m['ps2']['sha256'])
        self.assertEqual(parse_sections(p), (PS2_ROWS, None, 0))
        self.assertEqual(parse_sections(g), (GOLDEN_ROWS, GOLDEN_ROWS, 24))
        self.assertEqual(parse_sections(gj), (GOLDEN_ROWS, GOLDEN_ROWS, 22))
        out = golden_to_ps2_itemtbl(g)
        self.assertEqual(out, golden_to_ps2_itemtbl(gj))                 # section 0 is the same in both locales
        self.assertEqual(len(out), PS2_SIZE)
        self.assertEqual(hashlib.sha256(out).hexdigest(), m['converted']['sha256'])
        rows = lambda d: [d[HEADER + i * ROW:HEADER + (i + 1) * ROW] for i in range(PS2_ROWS)]
        same = sum(1 for a, b in zip(rows(p), rows(out)) if a == b)
        self.assertEqual((same, PS2_ROWS - same), (m['identical_rows'], m['differing_rows']))
        self.assertEqual(ps2_boot_copy(g), len(g) - PS2_SIZE)
        self.assertEqual(ps2_boot_copy(out), 0)


if __name__ == '__main__':
    unittest.main()
