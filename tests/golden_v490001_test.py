#!/usr/bin/env python3
"""docs/golden_mode/specs/re/v490001-afs-golden-vs-ps2.md and golden-v490001-ps2-map.json: the field voice bank `sound/v490001.afs` (loaded by the field data
task through the ADXF partition loader, partition id 6, into a caller-sized 0x414-byte area) as an executable model, Golden's two AWB banks, the member-index ->
wave-id identity rule with its measured evidence, and the reference conversion `golden_to_ps2_afs` (the PS2 AFS layout over the first 374 waves; a longer table
overruns the area). Reads only committed documents. When the environment names the owner's files (P4PC_V49_PS2 = the PS2 AFS, P4PC_V49_EN / P4PC_V49_JP = the
Golden AWB files) the models also run on them."""
import hashlib
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-v490001-ps2-map.json'
DOC = RE_DIR / 'v490001-afs-golden-vs-ps2.md'

SECTOR = 2048
FILE_MAX = 0x1000
PTINFO_FIXED = 284
TABLE_AT = 282
AREA_BYTES = 0x414           # k_fldData.c 0x15D730: (*DAT_008873F4)(1, 0x414, 0x40000) passed to 0x45B1C0(task, 6, area, "sound/v490001.afs")
PTID = 6
PS2_COUNT = 374
TOLERANCE = 48               # samples at 48 kHz (2 samples at 24 kHz) for "same duration"


class Refused(Exception):
    pass


def sectors(size):
    return (size + SECTOR - 1) // SECTOR


def ptinfo_bytes(count):
    """ADXF_GetPtStat: size stored for a type-0 (16-bit sizes) partition of `count` members."""
    return ((count * 2 + PTINFO_FIXED) >> 2) << 2


def capacity(area_bytes):
    """How many members a caller-sized ptinfo area holds: the 16-bit sector table starts at ptinfo + 282 and ADXF does not check the end."""
    return (area_bytes - TABLE_AT) // 2


def parse_afs(data):
    """Header of the PS2 AFS: count, then {offset, size} per member, then the name table offset and size; members are contiguous in whole sectors (what ADXF assumes)."""
    if data[:3] != b'AFS':
        raise Refused('not AFS')
    count, = struct.unpack_from('<I', data, 4)
    if count > FILE_MAX:
        raise Refused('too many files')
    ents = [struct.unpack_from('<II', data, 8 + 8 * i) for i in range(count)]
    name_off, name_size = struct.unpack_from('<II', data, 8 + 8 * count)
    pos = ents[0][0]
    for off, size in ents:
        if off != pos:
            raise Refused('members are not contiguous')
        pos += sectors(size) * SECTOR
    return dict(count=count, entries=ents, name_table=(name_off, name_size), members_end=pos)


def adx_header(wave):
    if wave[:2] != b'\x80\x00':
        raise Refused('not ADX')
    off, enc, bsz, bits, ch = struct.unpack_from('>HBBBB', wave, 2)
    rate, samples = struct.unpack_from('>II', wave, 8)
    return dict(channels=ch, rate=rate, samples=samples, enc=enc, block=bsz, bits=bits)


def parse_awb(data):
    """AFS2 wave slices: start = align_up(offset[i]), end = the next raw offset."""
    if data[:4] != b'AFS2':
        raise Refused('not AFS2')
    _, osz, idsz, _ = struct.unpack_from('<BBBB', data, 4)
    if (osz, idsz) != (4, 2) and (osz, idsz) != (4, 4):
        raise Refused('unsupported field widths')
    count, align = struct.unpack_from('<II', data, 8)
    align &= 0xFFFF
    ids = [int.from_bytes(data[16 + idsz * i:16 + idsz * (i + 1)], 'little') for i in range(count)]
    base = 16 + idsz * count
    offsets = [struct.unpack_from('<I', data, base + 4 * i)[0] for i in range(count + 1)]
    waves = [data[-(-offsets[i] // align) * align:offsets[i + 1]] for i in range(count)]
    return ids, waves


def make_awb(waves, align=32):
    count = len(waves)
    head = b'AFS2' + bytes([2, 4, 2, 0]) + struct.pack('<II', count, align)
    pos = len(head) + 2 * count + 4 * (count + 1)
    raw, starts = [], []
    for w in waves:
        raw.append(pos)
        starts.append(-(-pos // align) * align)
        pos = starts[-1] + len(w)
    raw.append(pos)
    out = bytearray(head + b''.join(struct.pack('<H', i) for i in range(count)) + b''.join(struct.pack('<I', o) for o in raw))
    for w, start in zip(waves, starts):
        out += bytes(start - len(out)) + w
    return bytes(out)


def golden_to_ps2_afs(waves, count=PS2_COUNT, area_bytes=AREA_BYTES):
    """PS2-layout partition (header, {offset,size} table, name table offset/size, members contiguous in whole sectors) of the FIRST `count` waves, never more."""
    if count > len(waves):
        raise Refused('fewer Golden waves than the PS2 member count')
    if count > capacity(area_bytes):
        raise Refused('more members than the ptinfo area holds')
    first = -(-(8 + 8 * count + 8) // SECTOR) * SECTOR
    table = bytearray(b'AFS\0' + struct.pack('<I', count))
    body = bytearray()
    pos = first
    for w in waves[:count]:
        table += struct.pack('<II', pos, len(w))
        padded = len(w) + (-len(w)) % SECTOR
        body += w + bytes(padded - len(w))
        pos += padded
    table += struct.pack('<II', 0, 0)
    return bytes(table) + bytes(first - len(table)) + bytes(body)


def same_duration(ps2_samples, golden_samples):
    """PS2 24 kHz against Golden 48 kHz: the same take has exactly twice the samples (to TOLERANCE)."""
    return abs(golden_samples - 2 * ps2_samples) <= TOLERANCE


def runs_of_difference(ps2_samples, golden_samples):
    runs, start = [], None
    for i, (a, b) in enumerate(zip(ps2_samples, golden_samples)):
        if not same_duration(a, b):
            start = i if start is None else start
        elif start is not None:
            runs.append((start, i - 1))
            start = None
    if start is not None:
        runs.append((start, len(ps2_samples) - 1))
    return runs


def synthetic_adx(samples, rate=48000):
    head = bytes.fromhex('800000240312040100000000' + '00000000' + '01f4040000000000000000000000000000002863294352490000')
    return bytearray(head)[:0] or (b'\x80\x00\x00\x24\x03\x12\x04\x01' + struct.pack('>II', rate, samples) + bytes(32))


class Model(unittest.TestCase):
    def test_capacity(self):
        self.assertEqual(capacity(AREA_BYTES), 381)
        self.assertEqual(ptinfo_bytes(374), 1032)
        self.assertLessEqual(ptinfo_bytes(374), AREA_BYTES)
        self.assertLessEqual(PS2_COUNT, capacity(AREA_BYTES))
        self.assertGreater(ptinfo_bytes(984), AREA_BYTES)       # the Golden bank as is would overrun the area
        self.assertGreater(984, capacity(AREA_BYTES))

    def test_conversion_roundtrip(self):
        waves = [synthetic_adx(1000 + i) + bytes([i % 251]) * (i % 70) for i in range(PS2_COUNT + 10)]
        awb = make_awb(waves)
        ids, back = parse_awb(awb)
        self.assertEqual(ids, list(range(len(waves))))
        self.assertEqual(back, waves)
        afs = golden_to_ps2_afs(back)
        toc = parse_afs(afs)
        self.assertEqual(toc['count'], PS2_COUNT)
        for (off, size), w in zip(toc['entries'], waves):
            self.assertEqual(afs[off:off + size], w)
            self.assertEqual(off % SECTOR, 0)
        self.assertEqual(toc['entries'][0][0], 4096)

    def test_never_more_than_the_ps2_count(self):
        waves = [synthetic_adx(100)] * 984
        self.assertEqual(parse_afs(golden_to_ps2_afs(waves))['count'], 374)
        with self.assertRaises(Refused):
            golden_to_ps2_afs(waves, 984)
        with self.assertRaises(Refused):
            golden_to_ps2_afs(waves[:100])

    def test_evidence_functions(self):
        ps2 = [100, 200, 300, 400, 500]
        gold = [200, 400, 777, 800, 1400]
        self.assertEqual(runs_of_difference(ps2, gold), [(2, 2), (4, 4)])
        self.assertTrue(same_duration(100, 200 + TOLERANCE))
        self.assertFalse(same_duration(100, 200 + TOLERANCE + 1))
        with self.assertRaises(Refused):
            parse_afs(b'AFS\0' + struct.pack('<I', 2) + struct.pack("<IIII", 2048, 100, 6144, 100) + struct.pack('<II', 0, 0))   # member 1 is not where ADXF expects it


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_numbers(self):
        m = self.m
        p = m['ps2']
        self.assertEqual((p['members'], p['size'], p['first_member_offset']), (PS2_COUNT, 8652800, 4096))
        self.assertEqual(p['area_bytes'], AREA_BYTES)
        self.assertEqual(p['capacity'], capacity(AREA_BYTES))
        self.assertEqual(p['ptinfo_bytes'], ptinfo_bytes(PS2_COUNT))
        self.assertEqual((p['channels'], p['rate']), (1, 24000))
        for tag in ('en', 'jp'):
            g = m['golden'][tag]
            self.assertEqual((g['waves'], g['channels'], g['rate']), (984, 1, 48000))
            self.assertTrue(g['ids_contiguous'])
            self.assertGreater(g['ptinfo_bytes_as_is'], AREA_BYTES)
        e = m['evidence']['en']
        self.assertEqual(e['same_duration'] + e['different'], PS2_COUNT)
        self.assertEqual(e['same_duration'], 273)
        self.assertEqual(sum(b - a + 1 for a, b in e['difference_runs']), e['different'])
        self.assertEqual(m['evidence']['jp']['same_duration'], 1)
        self.assertEqual(m['golden']['extra_waves'], 984 - PS2_COUNT)
        self.assertEqual(len(m['converted']['sha256']), 64)

    def test_document(self):
        for needle in ('0x15D730', '0x45B1C0', '0x45B030', '0x414', '381', '374', '984', 'sound/v490001.afs', 'golden_to_ps2_afs', '273', '101',
                       self.m['ps2']['sha256'], self.m['golden']['en']['sha256'], self.m['golden']['jp']['sha256']):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_V49_PS2') and os.environ.get('P4PC_V49_EN'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        sha = lambda b: hashlib.sha256(b).hexdigest()
        ps2 = Path(os.environ['P4PC_V49_PS2']).read_bytes()
        en = Path(os.environ['P4PC_V49_EN']).read_bytes()
        self.assertEqual(sha(ps2), m['ps2']['sha256'])
        self.assertEqual(sha(en), m['golden']['en']['sha256'])
        toc = parse_afs(ps2)
        self.assertEqual(toc['count'], PS2_COUNT)
        pm = [adx_header(ps2[o:o + 32]) for o, s in toc['entries']]
        self.assertTrue(all((h['channels'], h['rate']) == (1, 24000) for h in pm))
        ids, waves = parse_awb(en)
        self.assertEqual(ids, list(range(984)))
        gm = [adx_header(w[:32]) for w in waves]
        self.assertTrue(all((h['channels'], h['rate']) == (1, 48000) for h in gm))
        a, b = [h['samples'] for h in pm], [h['samples'] for h in gm[:PS2_COUNT]]
        self.assertEqual(sum(1 for x, y in zip(a, b) if same_duration(x, y)), m['evidence']['en']['same_duration'])
        self.assertEqual([list(r) for r in runs_of_difference(a, b)], m['evidence']['en']['difference_runs'])
        out = golden_to_ps2_afs(waves)
        self.assertEqual((len(out), sha(out)), (m['converted']['size'], m['converted']['sha256']))
        self.assertEqual(parse_afs(out)['count'], PS2_COUNT)
        if os.environ.get('P4PC_V49_JP'):
            jp = Path(os.environ['P4PC_V49_JP']).read_bytes()
            self.assertEqual(sha(jp), m['golden']['jp']['sha256'])
            _, jw = parse_awb(jp)
            c = [adx_header(w[:32])['samples'] for w in jw[:PS2_COUNT]]
            self.assertEqual(sum(1 for x, y in zip(a, c) if same_duration(x, y)), m['evidence']['jp']['same_duration'])


if __name__ == '__main__':
    unittest.main()
