#!/usr/bin/env python3
"""docs/golden_mode/specs/re/event-pm2-node-payloads-golden-vs-ps2.md and golden-event-pm-payloads-map.json: the payload words of the PM2 node classes 0x06, 0x07, 0x1C, 0x24, 0x37, 0x38, 0x39.

Always: the decoders on synthetic records, the committed map and the document.
With owner data named in the environment:
  P4PC_GOLDEN_DIR      the Steam install: the census of every PM2 file of data.cpk / data_e.cpk is re-read and compared with the map
  P4PC_PS2_EVENT_DIR   a directory holding extracted PS2 files (EVENT/Exxx/*.PM2): the PS2 census is re-read"""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_event_pm as E  # noqa: E402
import golden_event_pm_payload as X  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-event-pm-payloads-map.json'
DOC = RE_DIR / 'event-pm2-node-payloads-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))
PS2_DIR = os.environ.get('P4PC_PS2_EVENT_DIR')


def record(typ, frame=0, u04=0, words=()):
    """A 60-byte record: type, id (= frame), u04, then the words from +0x14 (raw 32-bit values)."""
    b = bytearray(60)
    struct.pack_into('<3H', b, 0, typ, frame, u04)
    for i, w in enumerate(words):
        struct.pack_into('<I', b, 0x14 + 4 * i, w & 0xFFFFFFFF)
    return bytes(b)


def f32(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def pm2_file(records):
    """A minimal PM2 with one code-4 record table (header variant 12)."""
    blob = b''.join(records)
    head = bytearray(0x20 + 16)
    head[8:12] = b'PMD2'
    struct.pack_into('<II', head, 0x10, 1, 12)
    struct.pack_into('<4I', head, 0x20, 4, 60, len(records), len(head))
    return bytes(head) + blob


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_fade(self):
        r = X.fade(record(0x06, 12, 20, (0x30001, 1)))
        self.assertEqual(r, dict(frame=12, mode=1, kind=3, frames=20, colour=1))
        r = X.fade(record(0x06, 0, 0, (0xFFFF0000,)))
        self.assertEqual((r['mode'], r['kind'], r['colour']), (0, -1, 0))

    def test_shake(self):
        self.assertEqual(X.shake(record(0x07, 100, 10, (200,))), dict(frame=100, length=10, amplitude=200))
        self.assertEqual(X.shake(record(0x07, 130, 0, (0,))), dict(frame=130, length=0, amplitude=0))

    def test_rumble(self):
        r = X.rumble(record(0x1C, 5, 0, (0, 0x00D20005, 0)))
        self.assertEqual((r['kind'], r['a'], r['b'], r['c'], r['d']), (0, 5, 210, 5, 0))
        r = X.rumble(record(0x1C, 5, 0, (0, 0x00B5000A, 0xA)))
        self.assertEqual((r['a'], r['b'], r['c']), (10, 181, 10))
        self.assertEqual(X.rumble(record(0x1C, 5, 0, (1,)))['kind'], 1)

    def test_filter_noise_clip(self):
        r = X.filter_row(record(0x37, 3, 0, (72 | (1 << 8) | (155 << 16) | (40 << 24),)))
        self.assertEqual((r['row'], r['type'], r['index'], r['frames']), (72, 1, 155, 40))
        self.assertTrue(X.noise(record(0x38, 0, 0, (1,)))['on'])
        self.assertFalse(X.noise(record(0x38, 0, 0, (0,)))['on'])
        c = X.clip(record(0x39, 1, 0, (f32(100.0), f32(10000.0))))
        self.assertEqual((c['near'], c['far']), (100.0, 10000.0))

    def test_census(self):
        data = pm2_file([record(0x06, 1, 10, (0x10001,)), record(0x07, 2, 5, (50,)), record(0x24, 3), record(0x39, 4, 0, (f32(20.0), f32(7000.0))), record(0x01, 5)])
        c = X.census(data)
        self.assertEqual(sorted(c), [0x06, 0x07, 0x39])
        self.assertEqual(c[0x07][0]['amplitude'], 50)
        self.assertEqual(len(X.raw_records(data)), 5)
        self.assertEqual(E.records(data)[0], b'PMD2')

    def test_handlers(self):
        self.assertEqual(X.HANDLERS[0x07], 0x28A560)
        for t, a in X.HANDLERS.items():
            self.assertEqual(E.HANDLERS[t], a)

    def test_map(self):
        m = self.m
        self.assertEqual(m['track_kinds'], ['0x06', '0x0A', '0x24', '0x27', '0x2B'])
        p, g = m['census']['ps2'], m['census']['gold']
        self.assertEqual((p['files_scanned'], g['files_scanned']), (866, 1164))
        self.assertEqual((p['records_0x24'], g['records_0x24']), (0, 0))
        self.assertEqual({k: (p[k]['records'], p[k]['files']) for k in ('0x06', '0x07', '0x1C', '0x37', '0x38', '0x39')},
                         {'0x06': (2366, 862), '0x07': (52, 39), '0x1C': (42, 31), '0x37': (20, 13), '0x38': (110, 61), '0x39': (70, 26)})
        self.assertEqual({k: (g[k]['records'], g[k]['files']) for k in ('0x06', '0x07', '0x1C', '0x37', '0x38', '0x39')},
                         {'0x06': (3209, 1146), '0x07': (108, 58), '0x1C': (45, 34), '0x37': (34, 16), '0x38': (111, 62), '0x39': (45, 29)})
        self.assertEqual(p['0x1C']['kinds'], [0])
        self.assertEqual(g['0x1C']['kinds'], [0])
        self.assertEqual(sorted(set(g['0x37']['rows']) - set(p['0x37']['rows'])), [142, 221])
        self.assertEqual(max(p['0x37']['rows']), 172)
        self.assertLessEqual(max(g['0x37']['rows']), 255)
        self.assertEqual(g['0x37']['frames'], [0, 40])
        self.assertEqual(p['0x37']['frames'], [0])
        self.assertEqual((p['0x38']['on'], p['0x38']['off'], g['0x38']['on'], g['0x38']['off']), (61, 49, 61, 50))
        self.assertEqual((p['0x07']['stop_records'], g['0x07']['stop_records']), (6, 7))
        self.assertEqual((min(p['0x39']['near']), max(p['0x39']['far'])), (10.0, 49800.0))
        self.assertEqual(max(g['0x07']['amplitudes']), 400)
        self.assertEqual(sorted(set(k for m_, k, c in p['0x06']['modes'] if m_ == 0)), [-1, 0, 1])
        self.assertEqual(sorted(set(k for m_, k, c in g['0x06']['modes'] if m_ == 0)), [-1, 0, 1, 2, 3])
        self.assertEqual(sorted(set(k for m_, k, c in g['0x06']['modes'] if m_ == 1)), [1, 2, 3])

    def test_document(self):
        for needle in ('evtCmdRangeFlag', '0x28A560', 'sdkPadStartSequence', 'option flag 0x39', 'FUN_00161460', 'FILTER.FLD', '74,752', 'FldNoiseTaskCreate', 'RwCameraSetNearClipPlane',
                       'RwCameraSetFarClipPlane', '0x3E8180', '0x3E81C0', 'evtNodeLoadRecords24', 'cutinDrawTaskCreate', '142', '221', 'golden-event-pm-payloads-map.json',
                       'golden_event_pm_payload.py', 'MT_Scene_StartShake', 'func_00122520', 'func_00122640'):
            self.assertTrue(needle in self.doc, needle)


def _census_of(files):
    out = {}
    n = 0
    for data in files:
        try:
            c = X.census(data)
        except ValueError:
            continue
        n += 1
        for t, rows in c.items():
            e = out.setdefault('0x%02X' % t, dict(records=0, files=0))
            e['records'] += len(rows)
            e['files'] += 1
    return n, out


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealGolden(unittest.TestCase):
    def test_census(self):
        import formats
        m = json.loads(MAP.read_text(encoding='utf-8'))['census']['gold']
        seen = {}
        for name in ('data.cpk', 'data_e.cpk'):
            f = open(STEAM / name, 'rb')
            rd = formats.file_reader(f)
            for p, o, s, x in formats.cpk_entries(rd):
                if p.lower().endswith('.pm2'):
                    raw = rd(o, s)
                    seen[p.lower()] = formats.crilayla(raw) if x != s else raw
            f.close()
        n, c = _census_of(seen.values())
        self.assertEqual(n, m['files_scanned'])
        for k, v in c.items():
            self.assertEqual((v['records'], v['files']), (m[k]['records'], m[k]['files']), k)


@unittest.skipUnless(PS2_DIR and (Path(PS2_DIR) / 'EVENT').is_dir(), 'P4PC_PS2_EVENT_DIR not set')
class RealPs2(unittest.TestCase):
    def test_census(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))['census']['ps2']
        files = [p.read_bytes() for p in sorted((Path(PS2_DIR) / 'EVENT').rglob('*.PM2'))]
        n, c = _census_of(files)
        self.assertEqual(n, m['files_scanned'])
        for k, v in c.items():
            self.assertEqual((v['records'], v['files']), (m[k]['records'], m[k]['files']), k)


if __name__ == '__main__':
    unittest.main()
