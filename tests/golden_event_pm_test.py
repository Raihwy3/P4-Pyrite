#!/usr/bin/env python3
"""docs/golden_mode/specs/re/event-pm2-pm3-records-golden-vs-ps2.md and golden-event-pm-records-map.json: the event PM2 / PM3 60-byte timeline records.

Always: the record walker on synthetic bytes, the committed map and the document.
With owner data named in the environment:
  P4PC_PS2_ELF     the PS2 executable: the handler table at 0x63C420 is re-read and compared with the map
  P4PC_GOLDEN_DIR  the Steam install: the PM2 / PM3 files of E101_001 and E105_001 are re-read (record types, header variant)."""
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
import golden_field_labels as L  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-event-pm-records-map.json'
DOC = RE_DIR / 'event-pm2-pm3-records-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_walker(self):
        a = E.scene_record(0x21, 1, subkind=30, position=(1, -2, 3, 4))
        b = E.scene_record(1, 0x82, subkind=2, group=5, path=-1, payload=(0, 0, 0, 0, 0, 0x00640064))
        data = E.build_pm(b'PMD2', [(0, 36, [bytes(36)]), (4, 60, [a, b])])
        magic, variant, recs = E.records(data)
        self.assertEqual((magic, variant, [r[:3] for r in recs]), (b'PMD2', 12, [(0, 36, 1), (4, 60, 2)]))
        r = E.scene_records(data)
        self.assertEqual([(x['type'], x['id'], x['subkind']) for x in r], [(0x21, 1, 30), (1, 0x82, 2)])
        self.assertEqual(r[0]['position'], (1, -2, 3, 4))
        self.assertEqual((r[1]['group'], r[1]['path'], r[1]['payload'][5]), (5, -1, 0x00640064))
        self.assertEqual(E.type_counts(data), {0x21: 1, 1: 1})
        with self.assertRaises(ValueError):
            E.records(bytes(64))
        with self.assertRaises(ValueError):
            E.scene_records(E.build_pm(b'PMD2', [(4, 16, [bytes(16)])]))

    def test_every_type_in_the_data_is_built(self):
        for t in E.PM2_TYPES_IN_DATA + E.PM3_TYPES_IN_DATA:
            self.assertTrue(E.is_built(t), hex(t))
        self.assertEqual(sorted(E.HANDLERS), sorted(set(self.m['handler_table']['populated']) & set(E.HANDLERS)))
        self.assertEqual(sorted(self.m['handler_table']['populated']), sorted(E.HANDLERS))

    def test_map_histogram(self):
        h = self.m['histogram']
        types2 = sorted(int(k.split(':')[1], 16) for k in h if k.startswith('PM2'))
        types3 = sorted(int(k.split(':')[1], 16) for k in h if k.startswith('PM3'))
        self.assertEqual(types2, list(E.PM2_TYPES_IN_DATA))
        self.assertEqual(types3, list(E.PM3_TYPES_IN_DATA))
        for k, v in h.items():
            self.assertEqual(sorted(v), ['gold', 'ps2'], k)               # every type occurs in both games
        self.assertEqual((h['PM2:0x31']['ps2']['records'], h['PM2:0x31']['gold']['records']), (13, 266))
        self.assertEqual((h['PM2:0x21']['ps2']['files'], h['PM2:0x21']['gold']['files']), (841, 1124))
        self.assertEqual(self.m['binder']['present_in_data'], dict(pm2=list(E.PM2_CODES_IN_DATA), pm3=list(E.PM3_CODES)))
        self.assertEqual(self.m['record']['size'], 60)

    def test_map_classes(self):
        by = {c['type']: c for c in self.m['classes']}
        self.assertEqual(by[0x01]['handler'], by[0x30]['handler'])         # types 1 and 0x30 share the resource command handler
        self.assertEqual(by[0x21]['handler'], '0x288af0')
        self.assertIsNone(by[0x22]['handler'])
        self.assertIsNone(by[0x26]['handler'])
        for t, c in by.items():
            if t in E.HANDLERS:
                self.assertEqual(int(c['handler'], 16), E.HANDLERS[t], hex(t))

    def test_document(self):
        for needle in ('0x28FC40', '0x296850', '0x63C420', '0x294610', 'evtRequestFieldRoom', 'EvtSceneRecord', 'PM3', 'mtMiscCollectType5Records', 'mtMiscCollectType19Records',
                       'evtNodeLoadRecords30', 'golden-event-pm-records-map.json', 'golden_event_pm.py', 'identical', 'variant word is 12', '0x31', 'sub-kind'):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_PS2_ELF') and Path(os.environ['P4PC_PS2_ELF']).is_file(), 'the PS2 executable is not named in the environment')
class RealPs2(unittest.TestCase):
    def test_handler_table(self):
        img = L.Image(Path(os.environ['P4PC_PS2_ELF']).read_bytes())
        got = {t: img.u32(E.HANDLER_TABLE + 4 * t) for t in range(E.HANDLER_ENTRIES)}
        self.assertEqual({t: a for t, a in got.items() if a}, E.HANDLERS)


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
    def test_first_event(self):
        pm2 = _golden_file('event/e100/e101_001.pm2')
        magic, variant, recs = E.records(pm2)
        self.assertEqual((magic, variant), (b'PMD2', 12))
        self.assertEqual([(c, s, n) for c, s, n, o in recs], [(0, 36, 1), (4, 60, 14), (21, 20, 43)])
        types = [r['type'] for r in E.scene_records(pm2)]
        self.assertEqual(types, [1] * 9 + [4, 4, 6, 6, 0x21])
        for t in types:
            self.assertTrue(E.is_built(t))
        cam = [r for r in E.scene_records(pm2) if r['type'] == 0x21]
        self.assertEqual((cam[0]['id'], cam[0]['subkind']), (1, 30))
        pm3 = _golden_file('event/e100/e101_001.pm3')
        self.assertEqual([(c, s, n) for c, s, n, o in E.records(pm3)[2]], [(4, 60, 1)])
        self.assertEqual([r['type'] for r in E.scene_records(pm3)], [0x13])

    def test_all_types_known(self):
        # a sample of the install: the PM2 / PM3 of the first days; every record type is one the builder knows
        for n in ('e102_001', 'e104_001', 'e105_001', 'e106_001', 'e107_001', 'e110_001'):
            for ext, allowed in (('pm2', E.PM2_TYPES_IN_DATA), ('pm3', E.PM3_TYPES_IN_DATA)):
                data = _golden_file('event/%s0/%s.%s' % (n[:3], n, ext))
                for r in E.scene_records(data):
                    self.assertIn(r['type'], allowed, (n, ext))


if __name__ == '__main__':
    unittest.main()
