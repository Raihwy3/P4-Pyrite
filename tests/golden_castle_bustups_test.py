#!/usr/bin/env python3
"""docs/golden_mode/specs/re/castle-bustups-golden-vs-ps2.md and golden-castle-bustups-map.json: the bust-up request control of the message text and the portraits the first dungeon's scenes ask for.

Always: the control decoder on synthetic banks, the variant rule, the committed map and the document.
With owner data named in the environment:
  P4PC_GOLDEN_DIR   the Steam install: the PM1 message banks of the castle events and the dungeon script banks are re-read and every requested portrait file is checked"""
import json
import os
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_castle_bustups as B  # noqa: E402
import golden_message_ps2 as M  # noqa: E402
from golden_message_ps2_test import build_bank, ctl  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-castle-bustups-map.json'
DOC = RE_DIR / 'castle-bustups-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_variant_rule(self):
        self.assertEqual([B.variant_for_window(f) for f in range(4)], [1, 3, 2, 4])      # flags 0 -> 1, bit 0 -> 3, bit 1 -> 2, both -> 4
        self.assertEqual(B.variant_for_window(0x10), 1)             # only the two low bits count
        self.assertEqual(B.descriptor(37, 1, 0), 0x250100)
        self.assertEqual(B.descriptor(2, 12, 3), 0x020C03)
        self.assertEqual(B.name(37, 1, 0), 'bustup/b37_1_0.bin')
        self.assertEqual(B.files((2, 12, 0xFFFF, 1)), ['bustup/b2_12_%d.bin' % k for k in (1, 2, 3, 4)])
        self.assertEqual(B.files((3, 3, 3, 1)), ['bustup/b3_3_3.bin'])

    def test_control_decoder(self):
        page1 = b'Hi' + ctl(B.REQUEST_CONTROL & 255, 37, 1, 0, 1) + b'x'
        page2 = ctl(B.REQUEST_CONTROL & 255, 3, 3, 3, 1)
        bank = build_bank([('msg', 0xFFFF, [page1, page2, ctl(B.REQUEST_CONTROL & 255, 37, 1, 0, 1)])])
        r = B.requests(bank)
        self.assertEqual(r, {(37, 1, 0, 1): 2, (3, 3, 3, 1): 1})
        self.assertEqual(B.requests(build_bank([('msg', 0xFFFF, [b'plain'])])), {})

    def test_map(self):
        m = self.m
        self.assertEqual(len(m['requests']['ps2']), len(m['requests']['gold']))
        self.assertEqual(m['requests']['ps2'], m['requests']['gold'])        # the same triples in both games
        self.assertEqual((m['counts']['requests'], m['counts']['files']), (41, 80))
        self.assertEqual(m['missing'], {'ps2': [], 'gold': []})
        self.assertEqual(sorted({r[0] for r in m['requests']['gold']}), [2, 3, 4, 8, 36, 37, 38, 39])
        self.assertTrue(all(m['transform_fitted'][str(n)] for n in (2, 3, 4, 8, 36, 37, 38, 39)))

    def test_document(self):
        for needle in ('F5 86', '0x270100', 'fclBankSlotConfigure', '0x104510', 'calGetDayWindowFlags', 'E172', 'golden-castle-bustups-map.json', 'golden_castle_bustups.py', '41', '80'):
            self.assertTrue(needle in self.doc, needle)


_ENTRIES = {}


def _golden_has(name):
    import formats
    for cpk in ('data_e.cpk', 'data.cpk'):
        if cpk not in _ENTRIES:
            f = open(STEAM / cpk, 'rb')
            _ENTRIES[cpk] = (f, {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(f))})
        if name in _ENTRIES[cpk][1]:
            return True
    return False


def _golden_file(name):
    import formats
    for cpk in ('data_e.cpk', 'data.cpk'):
        if cpk not in _ENTRIES:
            f = open(STEAM / cpk, 'rb')
            _ENTRIES[cpk] = (f, {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(f))})
        f, entries = _ENTRIES[cpk]
        if name in entries:
            o, s, x = entries[name]
            f.seek(o)
            raw = f.read(s)
            return formats.crilayla(raw) if x != s else raw
    return None


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealGolden(unittest.TestCase):
    def test_castle_requests(self):
        import golden_event_pm as E
        m = json.loads(MAP.read_text(encoding='utf-8'))
        triples = set()
        for n in (172, 173, 174, 177, 178, 179, 180):
            k = 'e%03d_001' % n
            pm1 = _golden_file('event/e%03d/%s.pm1' % (n // 10 * 10, k))
            blob = None
            for c, sz, cn, o in E.records(pm1)[2]:
                if c == 6:
                    blob = pm1[o:o + sz * max(cn, 1)]
            triples |= {r[:3] for r in B.requests(blob)}
        import golden_message_corpus as C
        for nm in ('field/script/dungeon.bf', 'field/script/dungeon01.bf', 'field/script/dungeon00.bf'):
            blob = C.bf_message(_golden_file(nm))
            triples |= {r[:3] for r in B.requests(blob)}
        self.assertEqual(sorted(list(t) for t in triples), m['requests']['gold'])
        for t in triples:
            for f in B.files(t):
                self.assertTrue(_golden_has(f), f)


if __name__ == '__main__':
    unittest.main()
