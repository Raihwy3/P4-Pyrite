#!/usr/bin/env python3
"""docs/golden_mode/specs/re/field-labels-and-room-reload-golden-vs-ps2.md and golden-field-labels-map.json: the area-name lookup of both games, the PM2 field header and the same-field reload rule.

Always: the reader and the rule on synthetic bytes, the committed map and the document.
With owner data named in the environment:
  P4PC_PS2_ELF        the PS2 executable (SLUS_217.82): the area table is re-read and compared with the map
  P4PC_GOLDEN_I386    the 2020 i386 P4G.exe: the same
  P4PC_GOLDEN_DIR     the Steam install: the PM2 headers of the first-days events and the FBN members of fd008_002 are re-read
  P4PC_PS2_EVENT_DIR  an extracted PS2 `EVENT` directory (E100/E105_001.PM2 ...): the PS2 headers are re-read."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_field_labels as L  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-field-labels-map.json'
DOC = RE_DIR / 'field-labels-and-room-reload-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def build_pm2(major, minor, map_state, env_state, f1=1, f2=2, tail=9):
    """A minimal PM2: header (0x20 bytes, record count at +0x10, variant 12 at +0x14), one record entry, one 36-byte code-0 record."""
    head = bytearray(0x20)
    head[8:12] = b'PMD2'
    struct.pack_into('<II', head, 0x10, 1, 12)
    entry = struct.pack('<4I', 0, 36, 1, 0x30)
    rec = bytearray(struct.pack('<9I', 0, f1, f2, 0, major, minor, 0, 0, tail))
    struct.pack_into('<B', rec, 0x1A, map_state)
    struct.pack_into('<h', rec, 0x1C, env_state)
    return bytes(head) + entry + bytes(rec)


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_pm2_field_header(self):
        h = L.pm2_field_header(build_pm2(8, 2, 7, 0))
        self.assertEqual((h['major'], h['minor'], h['map_state'], h['env_state'], h['variant']), (8, 2, 7, 0, 12))
        h = L.pm2_field_header(build_pm2(17, 3, 1, 403, f1=764, f2=775))
        self.assertEqual((h['major'], h['minor'], h['map_state'], h['env_state'], h['frame_a'], h['frame_b']), (17, 3, 1, 403, 764, 775))
        # the state words of the header sit at word 6 (+0x18): map state in byte +0x1A, env state in +0x1C
        self.assertEqual(L.pm2_field_header(build_pm2(7, 2, 11, 0))['words'][6] >> 16, 11)
        with self.assertRaises(ValueError):
            L.pm2_field_header(bytes(0x80))

    def test_extents_of_packed_arrays(self):
        self.assertEqual(L._extents([100, 120, 120, 0, 130]), {100: 10, 120: 5, 130: 24})
        self.assertEqual(L._extents([0, 5000, 5100]), {5000: 40, 5100: 24})

    def test_same_field_rule(self):
        cur = dict(major=8, minor=2, map_state=7, env_state=0)
        # the witness: E105 loaded (8,2) with map state 7; the scheduler jump asks (8,2) with map state 0
        r = L.field_request(cur, 8, 2, 0, 0)
        self.assertEqual((r['action'], r['files'], r['reads'], r['fbn']), ('same-field-keep', ['P00'], ['FBN'], 0))
        self.assertEqual(L.fbn_member(8, 2, 0), 'f008_002_000.FBN')
        self.assertEqual(L.fbn_member(8, 2, 7), 'f008_002_007.FBN')
        # nothing differs: only the load task's own P00
        r = L.field_request(cur, 8, 2, 7, 0)
        self.assertEqual((r['action'], r['files'], r['reads']), ('same-field-keep', ['P00'], []))
        # another env state: the ENV is reloaded
        r = L.field_request(cur, 8, 2, 7, 801)
        self.assertEqual((r['reads'], r['env']), (['ENV'], 801))
        # another field, or nothing loaded: a new scene (P01 and the model arc follow)
        self.assertEqual(L.field_request(cur, 7, 2, 11, 0)['action'], 'new-scene')
        self.assertEqual(L.field_request(None, 8, 2, 7, 0)['files'], ['P00', 'P01', 'arc'])
        # a generated dungeon floor (band A: majors 0x28..0x3B, minor 0) is never kept
        fl = dict(major=0x28, minor=0, map_state=0, env_state=0)
        self.assertEqual(L.field_request(fl, 0x28, 0, 0, 0)['action'], 'new-scene')
        self.assertTrue(L.band_a(0x28, 0) and L.band_a(0x3B, 0) and not L.band_a(0x3C, 0) and not L.band_a(0x28, 1) and not L.band_a(8, 0))

    def test_map_areas(self):
        for side in ('ps2', 'golden'):
            a = self.m['areas'][side]
            self.assertEqual({k: v[1] for k, v in a['7'].items()}, {'1': 'Dojima Residence', '2': 'Living Room', '3': 'Your Room'})
            self.assertEqual(a['8']['1'][1], 'Shopping District, North')
            self.assertEqual(a['8']['2'][1], 'Shopping District, South')
            self.assertNotIn('3', a['8'])                      # the Velvet Room has no banner entry
            self.assertEqual(a['6']['6'][1], 'Class 2-2')
            self.assertEqual(a['9']['1'][1], 'Food Court')
        # the two executables name the shared rows with the same index
        for major, row in self.m['areas']['ps2'].items():
            for minor, v in row.items():
                self.assertEqual(self.m['areas']['golden'][major][minor], v, (major, minor))
        self.assertEqual(self.m['areas']['golden']['8']['9'][1], 'Tatsuhime Shrine')
        self.assertEqual(self.m['areas']['golden']['11']['1'][1], 'Okina Station Front')

    def test_map_events(self):
        ev = self.m['events']
        for side in ('ps2', 'gold'):
            self.assertEqual(self.field(ev['E101_001'][side]), (8, 3, 1, 0))
            self.assertEqual(self.field(ev['E102_001'][side]), (8, 3, 1, 0))
            self.assertEqual(self.field(ev['E104_001'][side]), (17, 3, 1, 403))
            self.assertEqual(self.field(ev['E105_001'][side]), (8, 2, 7, 0))
            self.assertEqual(self.field(ev['E106_001'][side]), (7, 2, 11, 0))
        self.assertEqual(len(ev), 81)

    @staticmethod
    def field(r):
        return (r['major'], r['minor'], r['map_state'], r['env_state'])

    def test_map_scheduler_and_fields(self):
        diffs = {d[0]: (d[1], d[2]) for d in self.m['scheduler_jump_diffs']}
        self.assertEqual(diffs['sdl04_11_PM_B'], ([], [[8, 2, 8]]))             # the Golden scheduler's own jump after E105
        self.assertEqual(diffs['sdl06_15_PM_C'], ([[6, 6, 2]], [[11, 1, 0]]))
        self.assertEqual(len(diffs), 81)
        gone = {tuple(p) for p, n in self.m['golden_only_event_fields']}
        self.assertTrue({(7, 4), (8, 14), (8, 15), (9, 5), (6, 19)} <= gone)
        f = self.m['fbn_coverage']
        self.assertEqual(f['ps2'], {'fbn_ok': 831, 'fbn_missing': 33})
        self.assertEqual(f['gold']['nopack'], 12)
        self.assertEqual(f['gold_no_pack'], [[6, 19], [7, 4], [8, 14], [9, 5]])
        self.assertIn('Yasogami High School', self.m['fields']['6'])

    def test_document(self):
        for needle in ('Shopping District, South', 'Velvet Room', 'Scene data cashe hit!! major=8 minor=2', '0x5F51E0', '0x95DE38', '0x285CC0', '0x144C90', '0x144E10', '0x144ED0', 'evtRequestFieldRoom',
                       'map state', 'f008_002_000.FBN', 'Yasogami High School', '(8, 2, 8)', 'golden-field-labels-map.json', 'golden_field_labels.py', 'fieldRoomFileExists'):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_PS2_ELF') and Path(os.environ['P4PC_PS2_ELF']).is_file(), 'the PS2 executable is not named in the environment')
class RealPs2(unittest.TestCase):
    def test_area_table(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))['areas']['ps2']
        t = L.area_table(L.Image(Path(os.environ['P4PC_PS2_ELF']).read_bytes()), False)
        self.assertEqual({str(a): {str(b): list(v) for b, v in r.items()} for a, r in t.items()}, m)


@unittest.skipUnless(os.environ.get('P4PC_GOLDEN_I386') and Path(os.environ['P4PC_GOLDEN_I386']).is_file(), 'the Golden i386 executable is not named in the environment')
class RealGoldenExe(unittest.TestCase):
    def test_area_table(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))['areas']['golden']
        t = L.area_table(L.Image(Path(os.environ['P4PC_GOLDEN_I386']).read_bytes()), True)
        self.assertEqual({str(a): {str(b): list(v) for b, v in r.items()} for a, r in t.items()}, m)


def _golden_file(name):
    import formats
    for cpk in ('data_e.cpk', 'data.cpk'):
        f = open(STEAM / cpk, 'rb')
        entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(f))}
        if name in entries:
            o, s, x = entries[name]
            f.seek(o)
            raw = f.read(s)
            f.close()
            return formats.crilayla(raw) if x != s else raw
        f.close()
    return None


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealGolden(unittest.TestCase):
    def test_event_headers(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))['events']
        for k in ('E101_001', 'E102_001', 'E104_001', 'E105_001', 'E106_001'):
            n = k.lower()
            h = L.pm2_field_header(_golden_file('event/%s0/%s.pm2' % (n[:3], n)))
            want = m[k]['gold']
            self.assertEqual((h['major'], h['minor'], h['map_state'], h['env_state']), (want['major'], want['minor'], want['map_state'], want['env_state']), k)

    def test_fbn_members_of_the_shopping_district(self):
        import formats
        data = _golden_file('field/pack/fd008_002.arc')
        variant, entries = formats.pak_entries(data)
        names = {n.lower() for n, _o, _s in entries}
        self.assertIn(L.fbn_member(8, 2, 0).lower(), names)
        self.assertIn(L.fbn_member(8, 2, 7).lower(), names)
        self.assertIn('f008_002.cmr', names)


@unittest.skipUnless(os.environ.get('P4PC_PS2_EVENT_DIR') and (Path(os.environ['P4PC_PS2_EVENT_DIR']) / 'E100' / 'E105_001.PM2').is_file(), 'the extracted PS2 EVENT directory is not named in the environment')
class RealPs2Events(unittest.TestCase):
    def test_event_headers(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))['events']
        base = Path(os.environ['P4PC_PS2_EVENT_DIR'])
        for k in ('E101_001', 'E102_001', 'E104_001', 'E105_001', 'E106_001'):
            h = L.pm2_field_header((base / (k[:3] + '0') / (k + '.PM2')).read_bytes())
            want = m[k]['ps2']
            self.assertEqual((h['major'], h['minor'], h['map_state'], h['env_state']), (want['major'], want['minor'], want['map_state'], want['env_state']), k)


if __name__ == '__main__':
    unittest.main()
