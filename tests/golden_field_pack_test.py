#!/usr/bin/env python3
"""docs/golden_mode/specs/re/field-pack-golden-vs-ps2.md and golden-field-pack-ps2-map.json: the Golden fdNNN_NNN.arc per-floor packs against the PS2 Fnnn_mmm.P00 packs.
Reads only committed documents; on the owner PC (the Steam install: P4PC_GOLDEN_DIR or the default path) it re-reads the arc listing and one pack."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-field-pack-ps2-map.json'
DOC = RE_DIR / 'field-pack-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def kind1_members(data):
    """The kind-1 archive of the PS2 packs: 0x100 header {name[0xFC], u32 size}, payload padded to 0x40, zero name ends it."""
    out, o = {}, 0
    while o + 0x100 <= len(data):
        name = data[o:o + 0xFC].split(b'\0')[0]
        if not name:
            break
        size, = struct.unpack_from('<I', data, o + 0xFC)
        out[name.decode('latin1')] = data[o + 0x100:o + 0x100 + size]
        o += 0x100 + ((size + 0x3F) & ~0x3F)
    return out


class FieldPackTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.map = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_kind1_reader(self):
        def member(name, payload):
            head = name.encode().ljust(0xFC, b'\0') + struct.pack('<I', len(payload))
            return head + payload + b'\0' * (((len(payload) + 0x3F) & ~0x3F) - len(payload))
        blob = member('f004_001.CMR', b'a' * 1024) + member('f004_001_001.FBN', b'b' * 100) + b'\0' * 0x100
        m = kind1_members(blob)
        self.assertEqual(list(m), ['f004_001.CMR', 'f004_001_001.FBN'])
        self.assertEqual(len(m['f004_001.CMR']), 1024)
        self.assertEqual(m['f004_001_001.FBN'], b'b' * 100)

    def test_tallies(self):
        c = self.map['compare']
        self.assertEqual(self.map['p00_compared'] + self.map['p00_without_golden_fd'], self.map['ps2']['p00'])
        self.assertEqual(c['fbn']['identical'] + c['fbn']['size_differs'], 642)
        self.assertEqual(c['hbn']['identical'] + c['hbn']['same_size_differs'] + c['hbn']['size_differs'], 257)
        self.assertEqual(c['env']['size_change'], [1024, 1504])
        self.assertEqual(c['cmr']['size_change'], [1024, 608])
        self.assertEqual(c['bf']['identical'], 0)
        self.assertGreater(c['fbn']['identical'] / 642, 0.94)
        self.assertEqual(self.map['golden']['shared_ids'], 137)
        self.assertEqual(self.map['golden']['fd_arcs'], 161)
        self.assertEqual(self.map['rmd_names']['common'], 324)

    def test_doc_states_the_route(self):
        for needle in ('fdNNN_MMM.arc', '.P00', '.P01', 'ENV', 'CMR', '1,504', '608', 'refused by name', 'RenderWare'):
            self.assertIn(needle, self.doc)

    def test_real_golden_arc_member_names(self):
        path = STEAM / 'data.cpk'
        if not path.exists():
            self.skipTest('no Steam install')
        sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
        import formats
        with open(path, 'rb') as f:
            r = formats.file_reader(f)
            arcs = {p.split('/')[-1].lower(): (off, st, ex) for p, off, st, ex in formats.cpk_entries(r) if p.lower().startswith('field/pack/')}
            self.assertEqual(len(arcs), self.map['golden']['pack_files'])
            self.assertEqual(sum(1 for k in arcs if k.startswith('fd') and k.endswith('.arc')), self.map['golden']['fd_arcs'])
            off, st, ex = arcs['fd004_001.arc']
            d = r(off, st)
            d = formats.crilayla(d) if st != ex else d
            names = [n for n, o, s in formats.pak_entries(d)[1]]
        self.assertEqual(names, ['f004_001.CMR', 'f004_001.ENV', 'f004_001_001.FBN', 'f004_001_002.FBN', 'n004_001.bin', 'h004_001.bin'])


if __name__ == '__main__':
    unittest.main()
