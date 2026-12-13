#!/usr/bin/env python3
"""docs/golden_mode/specs/re/ps-model-bin-golden-vs-ps2.md and golden-ps-model-ps2-map.json: the PS2 persona model parameter table
(DATA/FACILITY/PS_MODEL.BIN: two banks of 256 x 32-byte rows plus 5 x 16-byte light rows each; the g_data.c loader 0x104A60, the per-bank
copy 0x104900, the fusion/combine model task y_fclModel.c 0x34A4F0..) as an executable model, the reference converter
golden_to_ps2_ps_model (Golden's cmbroot.arc member ps_model.bin -> the PS2 file), and checks of the committed data table against the
document. Reads only committed documents. When the environment names the owner's files (P4PC_PSMODEL_GOLDEN, P4PC_PSMODEL_PS2) the
model and the converter are also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-ps-model-ps2-map.json'
DOC = RE_DIR / 'ps-model-bin-golden-vs-ps2.md'

ROW = 32           # persona row (set 'A' array)
LIGHT = 16         # light row (set 'B' array): 4 floats
HEAD = 0x20        # two 16-byte bank headers {nA, nB, ptrA, ptrB}
PS2_SIZE = HEAD + 2 * (256 * ROW + 5 * LIGHT)          # 16,576
ROW_FMT = '<hhhhffHhIIhh'
FIELDS = ('dx', 'dy', 'dz', 'motion', 'scale', 'rot', 'w10', 'light', 'colorA', 'colorB', 'sx', 'sy')

# the 21 persona ids the PS2 code (0x34A078..0x34A16C) tests in this order (chain of beq to the same target), and the three values
# it hard-codes in the persona-dependent block at 0x349638..0x349690 (0x1B -> 10.0, 0xA1 -> 7.0, 0x8D -> the float at gp-0x7AE8 = -1.6)
PS2_CODE_LIST = [0x4, 0xB, 0x16, 0x2D, 0x53, 0x6B, 0x9A, 0x57, 0xA6, 0xBA, 0xBD, 0x15, 0x43, 0x68, 0x8D, 0x93, 0x71, 0x7D, 0x8A, 0xA3, 0x39]
PS2_CODE_SPECIAL = [(0x1B, 10.0), (0xA1, 7.0), (0x8D, -1.6)]
HDR_JUNK = (0x40A178, 0x40A128, 0x40C1C8, 0x40C178)   # header words 2,3,6,7 of both files: leftovers, overwritten by the PS2 loader


class Refused(Exception):
    pass


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def parse_ps_model(data):
    """The two banks as the PS2 loader sees them. Returns (banks, tail) where banks = [(rows, lights), (rows, lights)]. Anything after
    the second bank is `tail` (the PS2 loader never reads it)."""
    if len(data) < HEAD:
        raise Refused('short header')
    n0, n1, _p0, _p1, m0, m1, _p2, _p3 = struct.unpack_from('<8I', data, 0)
    sizes = [(n0, n1), (m0, m1)]
    end = HEAD + (n0 + m0) * ROW + (n1 + m1) * LIGHT
    if end > len(data):
        raise Refused('counts run past the file')
    o = HEAD
    banks = []
    for na, nb in sizes:
        rows = [struct.unpack_from(ROW_FMT, data, o + ROW * i) for i in range(na)]
        o += na * ROW
        lights = [struct.unpack_from('<4f', data, o + LIGHT * i) for i in range(nb)]
        o += nb * LIGHT
        banks.append((rows, lights))
    return banks, data[end:]


def ps2_load_table(data):
    """0x104A60: ReadSync the file, then build the in-memory table: a copy whose bank headers get the runtime pointers and whose arrays
    follow each other (A0, B0, A1, B1). Only the counts of the header and the sum of the array sizes are read from the file. Returns
    [(nA, nB, A bytes, B bytes)] for the two banks."""
    n0, n1, _p0, _p1, m0, m1, _p2, _p3 = struct.unpack_from('<8I', data, 0)
    o = HEAD
    out = []
    for na, nb in ((n0, n1), (m0, m1)):
        a = data[o:o + na * ROW]
        o += na * ROW
        b = data[o:o + nb * LIGHT]
        o += nb * LIGHT
        out.append((na, nb, a, b))
    return out


def ps2_get_bank(table, sel):
    """0x104900(sel): a private copy {nA, nB, ptrA, ptrB} + A + B of the selected bank (the selector is the byte stored at task +0x28)."""
    if sel & 0xFFFF > 1:
        raise Refused('bank selector %d' % sel)
    na, nb, a, b = table[sel & 0xFFFF]
    return struct.pack('<IIII', na, nb, 0x10, 0x10 + len(a)) + a + b


def ps2_row_reads(bank_bytes, persona):
    """The fields the PS2 fusion model task (0x3493B0.., 0x34A4F0..) reads from row `persona` of a bank copy."""
    na, nb, pa, pb = struct.unpack_from('<IIII', bank_bytes, 0)
    if persona >= na:
        raise Refused('persona row out of range')
    r = struct.unpack_from(ROW_FMT, bank_bytes, pa + ROW * persona)
    d = dict(zip(FIELDS, r))
    d['light_rgba_a'] = tuple(struct.pack('>I', r[8]))     # (c >> 24, c >> 16, c >> 8, c) & 0xFF = four colour bytes, divided by 255
    d['light_rgba_b'] = tuple(struct.pack('>I', r[9]))
    d['screen_x'] = r[10] / 640.0
    d['screen_y'] = r[11] / 448.0
    return d


def ps2_light_row(bank_bytes, light_index):
    """0x349960..0x3499E4: index -1 = the task's own default 16 bytes (None here); an index below nB selects that row; anything else row 0."""
    na, nb, pa, pb = struct.unpack_from('<IIII', bank_bytes, 0)
    if light_index == -1:
        return None
    i = light_index if light_index < nb else 0
    return struct.unpack_from('<4f', bank_bytes, pb + LIGHT * i)


def golden_tail(tail):
    """Golden's 96 extra bytes: u32 21, 21 x u16 persona ids; u32 3, three {u32 persona id, f32 value}; then 22 bytes (see the spec)."""
    if len(tail) != 96:
        raise Refused('unexpected tail size %d' % len(tail))
    cnt, = struct.unpack_from('<I', tail, 0)
    ids = list(struct.unpack_from('<%dH' % cnt, tail, 4)) if cnt == 21 else None
    if ids is None:
        raise Refused('persona list count %d' % cnt)
    o = 4 + 2 * cnt
    sc, = struct.unpack_from('<I', tail, o)
    if sc != 3:
        raise Refused('special count %d' % sc)
    sp = [(struct.unpack_from('<I', tail, o + 4 + 8 * i)[0], struct.unpack_from('<f', tail, o + 8 + 8 * i)[0]) for i in range(sc)]
    return ids, sp, tail[o + 4 + 8 * sc:]


def golden_to_ps2_ps_model(data):
    """Golden facility/cmbroot.arc::ps_model.bin -> the PS2 DATA/FACILITY/PS_MODEL.BIN (16,576 bytes). The two files share the layout, the
    counts (2 x 256 rows, 2 x 5 light rows) and the header words; Golden appends a 96-byte tail the PS2 loader never reads. The tail is
    checked against what the PS2 code hard-codes (the 21-id list and the three special values) and then dropped. A file that is already
    PS2-sized passes unchanged after the same structural checks."""
    banks, tail = parse_ps_model(data)
    n0, n1, _a, _b, m0, m1, _c, _d = struct.unpack_from('<8I', data, 0)
    if (n0, n1, m0, m1) != (256, 5, 256, 5):
        raise Refused('counts %s differ from the PS2 table shape' % ((n0, n1, m0, m1),))
    w = struct.unpack_from('<8I', data, 0)
    if (w[2], w[3], w[6], w[7]) != HDR_JUNK:
        raise Refused('unexpected header words')
    for rows, lights in banks:
        for r in rows:
            if not -1 <= r[7] < 5:
                raise Refused('light row index %d' % r[7])
            if not 0 <= r[3] < 16:
                raise Refused('motion index %d' % r[3])
    if tail:
        ids, sp, _rest = golden_tail(tail)
        if ids != PS2_CODE_LIST:
            raise Refused('persona list differs from the PS2 code list')
        if [(i, f32(v)) for i, v in sp] != [(i, f32(v)) for i, v in PS2_CODE_SPECIAL]:
            raise Refused('special values differ from the PS2 code constants')
    return bytes(data[:PS2_SIZE])


def make_table(rows0, lights0, rows1, lights1, tail=b''):
    """Synthetic file builder: rows are tuples of ROW_FMT, lights 4-float tuples."""
    out = struct.pack('<8I', len(rows0), len(lights0), HDR_JUNK[0], HDR_JUNK[1], len(rows1), len(lights1), HDR_JUNK[2], HDR_JUNK[3])
    # the 8 words above are both 16-byte bank headers
    for rows, lights in ((rows0, lights0), (rows1, lights1)):
        out += b''.join(struct.pack(ROW_FMT, *r) for r in rows)
        out += b''.join(struct.pack('<4f', *l) for l in lights)
    return out + tail


def synthetic(n=256, nl=5, tail=b''):
    rows0 = [(i, -i, 0, 1 + (i & 1), 1.0 + i / 100.0, 0.0, 230, 4 if i & 1 else -1, 0x11223344 + i, 0x55667788, 0, 0) for i in range(n)]
    rows1 = [(-i, i, 5, 4, 1.5, -25.0, 255, 4, 0xDCDCDCFF, 0x502828FF, 200, -10) for i in range(n)]
    lights = [(0.5, -0.5, 0.25, 0.0)] * nl
    return make_table(rows0, lights, rows1, lights, tail)


def synthetic_tail():
    t = struct.pack('<I', 21) + struct.pack('<21H', *PS2_CODE_LIST) + struct.pack('<I', 3)
    for i, v in PS2_CODE_SPECIAL:
        t += struct.pack('<If', i, v)
    t += struct.pack('<II', 1, 113) + struct.pack('<IIIH', 256, 5, 0x40A178, 0xA128)
    assert len(t) == 96
    return t


class Model(unittest.TestCase):
    def test_sizes(self):
        self.assertEqual(PS2_SIZE, 16576)
        self.assertEqual(len(synthetic()), PS2_SIZE)
        self.assertEqual(len(synthetic(tail=synthetic_tail())), PS2_SIZE + 96)

    def test_parse_and_loader(self):
        d = synthetic()
        banks, tail = parse_ps_model(d)
        self.assertEqual(tail, b'')
        self.assertEqual(len(banks[0][0]), 256)
        self.assertEqual(len(banks[1][1]), 5)
        t = ps2_load_table(d)
        self.assertEqual([(x[0], x[1]) for x in t], [(256, 5), (256, 5)])
        b0 = ps2_get_bank(t, 0)
        self.assertEqual(len(b0), 16 + 256 * ROW + 5 * LIGHT)
        r = ps2_row_reads(b0, 3)
        self.assertEqual((r['dx'], r['dy'], r['motion']), (3, -3, 2))
        r1 = ps2_row_reads(ps2_get_bank(t, 1), 3)
        self.assertEqual((r1['motion'], r1['screen_x'], r1['screen_y']), (4, 200 / 640.0, -10 / 448.0))
        self.assertEqual(r1['light_rgba_a'], (0xDC, 0xDC, 0xDC, 0xFF))
        with self.assertRaises(Refused):
            ps2_row_reads(b0, 256)
        with self.assertRaises(Refused):
            ps2_get_bank(t, 2)
        with self.assertRaises(Refused):
            parse_ps_model(d[:-1])

    def test_light_row_selection(self):
        t = ps2_load_table(synthetic())
        b = ps2_get_bank(t, 0)
        self.assertIsNone(ps2_light_row(b, -1))
        self.assertEqual(ps2_light_row(b, 4), (0.5, -0.5, 0.25, 0.0))
        self.assertEqual(ps2_light_row(b, 9), ps2_light_row(b, 0))

    def test_tail_is_not_read_by_the_loader(self):
        d = synthetic()
        e = synthetic(tail=synthetic_tail())
        self.assertEqual(ps2_load_table(d), ps2_load_table(e))

    def test_converter(self):
        d = synthetic()
        e = synthetic(tail=synthetic_tail())
        self.assertEqual(golden_to_ps2_ps_model(e), d)
        self.assertEqual(golden_to_ps2_ps_model(d), d)
        t = synthetic_tail()
        bad = bytearray(t)
        bad[4] ^= 1                       # first persona id
        with self.assertRaises(Refused):
            golden_to_ps2_ps_model(synthetic(tail=bytes(bad)))
        bad = bytearray(t)
        struct.pack_into('<f', bad, 4 + 42 + 4 + 4, 11.0)
        with self.assertRaises(Refused):
            golden_to_ps2_ps_model(synthetic(tail=bytes(bad)))
        with self.assertRaises(Refused):
            golden_to_ps2_ps_model(synthetic(tail=t[:-1]))
        with self.assertRaises(Refused):
            golden_to_ps2_ps_model(synthetic(n=255))
        rows = [(0, 0, 0, 1, 1.0, 0.0, 255, 7, 0, 0, 0, 0)] * 256       # light row 7 does not exist
        with self.assertRaises(Refused):
            golden_to_ps2_ps_model(make_table(rows, [(0, 0, 0, 0)] * 5, rows, [(0, 0, 0, 0)] * 5))

    def test_code_constants(self):
        self.assertEqual(len(PS2_CODE_LIST), 21)
        self.assertEqual(len(set(PS2_CODE_LIST)), 21)
        self.assertTrue(all(0 <= i < 256 for i in PS2_CODE_LIST))


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_sizes(self):
        m = self.m
        self.assertEqual(m['ps2']['size'], PS2_SIZE)
        self.assertEqual(m['golden']['size'], PS2_SIZE + m['golden']['tail_size'])
        self.assertEqual(m['golden']['tail_size'], 96)
        self.assertEqual(m['ps2']['header'], m['golden']['header'])
        self.assertEqual(m['ps2']['header'][0:2] + m['ps2']['header'][4:6], [256, 5, 256, 5])
        self.assertTrue(m['same_header'])
        self.assertEqual(m['same_light_rows'], [True, True])

    def test_field_statistics(self):
        d = self.m['field_diff_rows']
        for b in ('0', '1'):
            self.assertEqual(set(d[b]), set(FIELDS))
            self.assertTrue(all(0 <= v <= 256 for v in d[b].values()))
        # the fields the PS2 never reads (w10) and the screen offsets of bank 0 do not change what the PS2 shows
        self.assertEqual(d['0']['sx'], 0)
        self.assertEqual(d['0']['sy'], 0)
        self.assertEqual(d['1']['sx'], 0)
        self.assertEqual(d['1']['sy'], 256)
        self.assertEqual(d['1']['light'], 0)
        h = self.m['value_histograms']
        self.assertEqual(h['bank0']['motion']['ps2'], {'1': 36, '2': 220})
        self.assertEqual(h['bank1']['motion']['golden'], {'4': 256})
        for b in ('bank0', 'bank1'):
            for n, v in h[b].items():
                self.assertEqual(sum(v['ps2'].values()), 256)
                self.assertEqual(sum(v['golden'].values()), 256)

    def test_tail(self):
        t = self.m['tail']
        self.assertEqual(t['ids'], PS2_CODE_LIST)
        self.assertEqual(self.m['ps2_code_list_0x34A078'], PS2_CODE_LIST)
        self.assertEqual([(i, f32(v)) for i, v in t['special']], [(i, f32(v)) for i, v in PS2_CODE_SPECIAL])
        self.assertEqual(len(bytes.fromhex(t['rest_hex'])), 22)

    def test_document(self):
        for needle in ('0x104A60', '0x104900', '0x104A00', '0x2BDF20', '0x34A078', '0x349638', '0x349960', '16,576', '16,672', 'ps_model.bin',
                       'cmbroot.arc', 'golden_to_ps2_ps_model', self.m['ps2']['sha256'], self.m['golden']['sha256']):
            self.assertIn(needle, self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_PSMODEL_GOLDEN') and os.environ.get('P4PC_PSMODEL_PS2'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        import hashlib
        g = Path(os.environ['P4PC_PSMODEL_GOLDEN']).read_bytes()
        p = Path(os.environ['P4PC_PSMODEL_PS2']).read_bytes()
        m = json.loads(MAP.read_text(encoding='utf-8'))
        self.assertEqual(hashlib.sha256(g).hexdigest(), m['golden']['sha256'])
        self.assertEqual(hashlib.sha256(p).hexdigest(), m['ps2']['sha256'])
        c = golden_to_ps2_ps_model(g)
        self.assertEqual(len(c), PS2_SIZE)
        self.assertEqual(hashlib.sha256(c).hexdigest(), m['golden']['prefix_sha256'])
        self.assertEqual(golden_to_ps2_ps_model(p), p)
        self.assertEqual(c[:HEAD], p[:HEAD])
        # the PS2 loader builds the same table from the full Golden file and from the converted one
        self.assertEqual(ps2_load_table(g), ps2_load_table(c))
        gb, pb = parse_ps_model(g)[0], parse_ps_model(p)[0]
        self.assertEqual([b[1] for b in gb], [b[1] for b in pb])
        ids, sp, rest = golden_tail(parse_ps_model(g)[1])
        self.assertEqual(ids, PS2_CODE_LIST)
        self.assertEqual(rest.hex(), m['tail']['rest_hex'])
        for b in (0, 1):
            diff = {n: 0 for n in FIELDS}
            for i in range(256):
                for k, n in enumerate(FIELDS):
                    if gb[b][0][i][k] != pb[b][0][i][k]:
                        diff[n] += 1
            self.assertEqual(diff, m['field_diff_rows'][str(b)], b)
        tg, tp = ps2_load_table(c), ps2_load_table(p)
        for b in (0, 1):
            bg, bp = ps2_get_bank(tg, b), ps2_get_bank(tp, b)
            self.assertEqual(len(bg), len(bp))
            for persona in range(256):
                rg = ps2_row_reads(bg, persona)
                self.assertIn(rg['light'], range(-1, 5))
                self.assertEqual(ps2_light_row(bg, rg['light']) is None, rg['light'] == -1)


if __name__ == '__main__':
    unittest.main()
