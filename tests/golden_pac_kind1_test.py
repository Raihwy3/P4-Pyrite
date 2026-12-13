#!/usr/bin/env python3
"""docs/golden_mode/specs/re/dream-door-and-game-over-golden-vs-ps2.md section 9: the PS2 kind-1 archive reader and the re-wrap of the Golden model PACs.

Always: the reader and the writer on synthetic members and the document.
With the Golden install (P4PC_GOLDEN_DIR): the PS2 reader applied to the raw bc001.pac gives the refused pair of the encounter 532 harness (size 16,777,307, head 89580000 019E5B00 0001A85B 000001B9),
and all 494 model/pack PACs re-wrap into {AMD, SE} archives whose entry 0 is the AMD member."""
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_pac_kind1 as K  # noqa: E402

DOC = ROOT / 'docs' / 'golden_mode' / 'specs' / 're' / 'dream-door-and-game-over-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


class Model(unittest.TestCase):
    def test_round_trip(self):
        a, b = bytes(range(200)), b'SE' * 40
        arc = K.kind1([('x.AMD', a), ('x.se', b)])
        self.assertEqual(len(arc), 0x100 + 256 + 0x100 + 128)
        o, s = K.archive_entry(arc, 0)
        self.assertEqual((o, s, arc[o:o + s]), (0x100, 200, a))
        o, s = K.archive_entry(arc, 1)
        self.assertEqual((o, s, arc[o:o + s]), (0x100 + 256 + 0x100, 80, b))
        self.assertEqual(arc[:5], b'x.AMD')

    def test_empty_se(self):
        arc = K.rewrap_pac([('bc005.AMD', b'CHNK' + bytes(60))])
        o, s = K.archive_entry(arc, 1)
        self.assertEqual(s, 0)
        self.assertEqual(arc[0x100:0x104], b'CHNK')

    def test_order(self):
        arc = K.rewrap_pac([('bc001.se', b'S' * 10), ('bc001.AMD', b'CHNK' + bytes(12))])
        o, s = K.archive_entry(arc, 0)
        self.assertEqual((s, arc[o:o + 4]), (16, b'CHNK'))
        o, s = K.archive_entry(arc, 1)
        self.assertEqual((s, arc[o:o + 10]), (10, b'S' * 10))
        with self.assertRaises(ValueError):
            K.rewrap_pac([('a.se', b''), ('b.se', b'')])

    def test_garbage_pair_of_a_pak(self):
        # a PAK v2 read as kind-1: the u32 at +0xFC is data of the first member, the pointer is +0x100
        raw = bytes(0xFC) + struct.pack('<I', 0x0100005B) + bytes(range(16)) + bytes(64)
        self.assertEqual(K.archive_entry(raw, 0), (0x100, 0x0100005B))

    def test_document(self):
        doc = DOC.read_text(encoding='utf-8')
        for needle in ('H_Cdvd_GetArchiveEntry', '0x455EA0', '0x477FB0', 'kind-1', '16777307', '0x0100005B', 'golden_pac_kind1.py', '494'):
            self.assertTrue(needle in doc, needle)


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealGolden(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import formats
        cls.formats = formats
        cls.f = open(STEAM / 'data.cpk', 'rb')
        cls.read = staticmethod(formats.file_reader(cls.f))
        cls.entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(cls.read)}

    @classmethod
    def tearDownClass(cls):
        cls.f.close()

    def get(self, path):
        o, s, x = self.entries[path]
        d = self.read(o, s)
        return self.formats.crilayla(d) if s != x else d

    def test_refused_pair(self):
        raw = self.get('model/pack/bc001.pac')
        o, s = K.archive_entry(raw, 0)
        self.assertEqual((o, s), (0x100, 16777307))
        self.assertEqual(raw[o:o + 16].hex(), '89580000019e5b000001a85b000001b9')

    def test_all_pacs(self):
        pacs = sorted(k for k in self.entries if k.startswith('model/pack/') and k.endswith('.pac'))
        self.assertEqual(len(pacs), 494)
        no_se = []
        for k in pacs:
            raw = self.get(k)
            variant, es = self.formats.pak_entries(raw)
            self.assertEqual(variant, 'pak-v2', k)
            members = [(n, raw[o:o + s]) for n, o, s in es]
            if len(members) == 1:
                no_se.append(k)
            arc = K.rewrap_pac(members)
            o, s = K.archive_entry(arc, 0)
            self.assertEqual(arc[o:o + 4], b'CHNK', k)
            self.assertEqual(s, [m for m in members if m[0].lower().endswith('.amd')][0][1].__len__(), k)
            o1, s1 = K.archive_entry(arc, 1)
            self.assertEqual(s1, sum(len(m[1]) for m in members if m[0].lower().endswith('.se')), k)
        self.assertEqual(no_se, ['model/pack/bc005.pac'])


if __name__ == '__main__':
    unittest.main()
