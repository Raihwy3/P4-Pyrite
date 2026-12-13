#!/usr/bin/env python3
"""docs/golden_mode/specs/re/bgm-golden-vs-ps2.md and golden-bgm-ps2-map.json: the PS2 BGM tracks against Golden's snd00_bgm cue sheet by length.
Reads only committed documents; on the owner PC (the Steam install: P4PC_GOLDEN_DIR or the default path) it also parses the real ACB and checks the committed
cue -> wave table and the identity-cue lengths."""
import json
import os
from pathlib import Path
import re
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-bgm-ps2-map.json'
DOC = RE_DIR / 'bgm-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))
UTF_SIZES = (1, 1, 2, 2, 4, 4, 8, 8, 4, 8, 4, 8, 16)
UTF_FORMATS = ('>B', '>b', '>H', '>h', '>I', '>i', '>Q', '>q', '>f', '>d')


def utf_table(packet):
    """Rows of an @UTF packet; the row width is the sum of the row columns (ACB headers carry a row width field that disagrees with the columns). Data cells -> (offset, length)."""
    if packet[:4] != b'@UTF':
        out, m = bytearray(packet), 0x655F
        for i in range(len(out)):
            out[i] ^= m & 0xFF
            m = (m * 0x4115) & 0xFFFFFFFF
        packet = bytes(out)
    assert packet[:4] == b'@UTF'
    size, = struct.unpack_from('>I', packet, 4)
    d = packet[8:8 + size]
    rows_off, strings_off, data_off = struct.unpack_from('>HII', d, 2)
    columns, _width, row_count = struct.unpack_from('>HHI', d, 16)

    def string(o):
        s = strings_off + o
        return d[s:d.index(b'\0', s)].decode('utf-8', 'replace')
    spec, cur, rcur = [], 24, 0
    for _ in range(columns):
        flags = d[cur]
        storage, kind = flags & 0xF0, flags & 15
        name = string(struct.unpack_from('>I', d, cur + 1)[0])
        cur += 5
        if storage & 0x20:
            spec.append((name, 'c', kind, cur))
            cur += UTF_SIZES[kind]
        elif storage & 0x40:
            spec.append((name, 'r', kind, rcur))
            rcur += UTF_SIZES[kind]
        else:
            spec.append((name, 'z', kind, 0))

    def value(kind, o):
        if kind < 10:
            return struct.unpack_from(UTF_FORMATS[kind], d, o)[0]
        if kind == 10:
            return string(struct.unpack_from('>I', d, o)[0])
        if kind == 11:
            s, n = struct.unpack_from('>II', d, o)
            return (data_off + s, n)
        return d[o:o + 16].hex()
    rows = []
    for r in range(row_count):
        base = rows_off + r * rcur
        rows.append({n: (value(k, o) if s == 'c' else value(k, base + o) if s == 'r' else None) for n, s, k, o in spec})
    return rows, d


def sub(d, cell):
    return utf_table(d[cell[0]:cell[0] + cell[1]])


class BgmTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.map = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')
        cls.rows = {r['track']: r for r in cls.map['tracks']}

    def test_counts(self):
        m = self.map
        self.assertEqual(len(m['tracks']), 107)
        self.assertEqual(m['counts'], {'same': 35, 'recut': 21, 'none': 32, 'variant': 19})
        self.assertEqual(sum(m['counts'].values()), 107)
        self.assertEqual(sorted(k for k in self.rows if k.isdigit() is False), ['DUMMY', 'THEME'])
        numbers = sorted(int(k) for k in self.rows if k.isdigit())
        self.assertEqual([n for n in range(1, 116) if n not in numbers], [49, 57, 58, 59, 64, 65, 66, 67, 68, 69])

    def test_same_class_is_number_and_length(self):
        for r in self.rows.values():
            if r['class'] == 'same':
                self.assertAlmostEqual(r['identity_sec'], r['ps2_sec'], delta=0.6)
                self.assertEqual(r['identity_cue'], int(r['track']))
            if r['class'] == 'recut':
                self.assertGreater(abs(r['identity_sec'] - r['ps2_sec']), 0.6)
            if r['class'] in ('variant', 'none'):
                self.assertNotIn('identity_cue', r)
        self.assertEqual(self.rows['19']['class'], 'same')                  # the title music
        self.assertEqual(self.rows['19']['identity_wave'], 47)

    def test_cue_wave_table(self):
        cw = self.map['cue_to_wave']
        self.assertEqual(len(cw), 60)
        runs = [(1, 5, 30), (6, 6, 29), (7, 44, 35), (45, 45, 32), (46, 48, 73), (49, 52, 83), (53, 53, 76), (54, 54, 28), (55, 59, 77), (61, 61, 82)]
        expected = {c: w0 + (c - c0) for c0, c1, w0 in runs for c in range(c0, c1 + 1)}
        self.assertEqual({int(k): v for k, v in cw.items()} | {60: None}, expected | {60: None})
        self.assertEqual(cw['45'], cw['3'])                                 # one wave, two cues
        self.assertEqual(self.map['golden_bgm_cues'], 60)
        self.assertNotIn('60', cw)                                          # cue 60 is BGM060_ENV380, an ambience

    def test_equal_length_groups(self):
        groups = sorted(sorted(v) for v in self.map['ps2_equal_length_groups'].values())
        self.assertEqual(groups, [['16', '55'], ['52', '88'], ['60', '78'], ['63', 'DUMMY'], ['72', '73'], ['74', '75'], ['82', '83']])

    def test_unclaimed_cues(self):
        un = self.map['golden_bgm_cues_not_same_as_ps2']
        same = {r['identity_cue'] for r in self.rows.values() if r['class'] == 'same'}
        self.assertTrue(set(un).isdisjoint(same))
        self.assertEqual(len(un) + len(same), 60)

    def test_doc_numbers(self):
        for needle in ('snd00_bgm', 'BGM_001', 'BGM060_ENV380', '35', '21', '19', '32', 'cue 19', 'wave 47', 'length fingerprint', 'DUMMY'):
            self.assertIn(needle, self.doc)

    def test_real_acb(self):
        path = STEAM / 'data.cpk'
        if not path.exists():
            self.skipTest('no Steam install')
        sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
        import formats
        with open(path, 'rb') as f:
            r = formats.file_reader(f)
            data = None
            for p, off, st, ex in formats.cpk_entries(r):
                if p.lower() == 'sound/adx2/bgm/snd00_bgm.acb':
                    data = r(off, st)
        self.assertIsNotNone(data)
        header, d = utf_table(data)
        h = header[0]
        (cues, dc), (names, dn), (waves, dw) = [sub(d, h[x]) for x in ('CueTable', 'CueNameTable', 'WaveformTable')]
        self.assertEqual((len(cues), len(waves)), (900, 871))
        by_index = {n['CueIndex']: n['CueName'] for n in names}
        bgm = {c['CueId']: i for i, c in enumerate(cues) if re.fullmatch(r'BGM_\d{3}', by_index.get(i, ''))}
        self.assertEqual(len(bgm), 60)
        self.assertEqual(sorted(bgm), sorted(int(k) for k in self.map['cue_to_wave']))
        # the cue -> wave table: follow cue -> sequence -> track -> note-on -> wave
        (syn, dsy), (seq, dsq), (trk, dtk), (ev, dev) = [sub(d, h[x]) for x in ('SynthTable', 'SequenceTable', 'TrackTable', 'TrackEventTable')]
        for cue, idx in bgm.items():
            c = cues[idx]
            self.assertEqual(c['ReferenceType'], 3)
            track_ids = dsq[seq[c['ReferenceIndex']]['TrackIndex'][0]:][:seq[c['ReferenceIndex']]['TrackIndex'][1]]
            wave = None
            for i in range(0, len(track_ids) - 1, 2):
                tx, = struct.unpack_from('>H', track_ids, i)
                cmd = dev[ev[trk[tx]['EventIndex']]['Command'][0]:][:ev[trk[tx]['EventIndex']]['Command'][1]]
                p = 0
                while p + 3 <= len(cmd):
                    op, ln = struct.unpack_from('>HB', cmd, p)
                    if op == 2000 and ln >= 4:
                        t, x = struct.unpack_from('>HH', cmd, p + 3)
                        if t == 2:
                            items = dsy[syn[x]['ReferenceItems'][0]:][:syn[x]['ReferenceItems'][1]]
                            t, x = struct.unpack_from('>HH', items, 0)
                        if t == 1:
                            wave = waves[x]
                    if op == 0:
                        break
                    p += 3 + ln
            self.assertIsNotNone(wave, cue)
            self.assertEqual(wave['StreamAwbId'], self.map['cue_to_wave'][str(cue)], cue)
            if self.rows.get('%02d' % cue) and self.rows['%02d' % cue]['class'] == 'same':
                self.assertAlmostEqual(wave['NumSamples'] / wave['SamplingRate'], self.rows['%02d' % cue]['identity_sec'], places=2)


if __name__ == '__main__':
    unittest.main()
