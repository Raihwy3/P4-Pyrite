#!/usr/bin/env python3
"""docs/golden_mode/specs/re/model-kinds-golden-vs-ps2.md and golden-model-kinds-map.json: the model KIND table of the generic model-path callback in both games.

Always: the reference table, the committed map (jump-table groups, facilityp ids) and the document.
With owner data named in the environment:
  P4PC_PS2_ELF        the PS2 executable (SLUS_217.82): the 12-entry jump table at 0x747B40 is re-read (which kinds share a handler)
  P4PC_GOLDEN_I386    the 2020 i386 P4G.exe: the 11-entry jump table at 0x73D37C is re-read
  P4PC_GOLDEN_DIR     the Steam install: every non-placeholder PS2 facility model id has a Golden persona model of the same id (CPK table of contents)."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_model_kinds as K  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-model-kinds-map.json'
DOC = RE_DIR / 'model-kinds-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def elf_va_to_offset(elf, va):
    phoff, = struct.unpack_from('<I', elf, 0x1C)
    entsize, num = struct.unpack_from('<HH', elf, 0x2A)
    for i in range(num):
        t, off, v, _, fsz = struct.unpack_from('<5I', elf, phoff + i * entsize)
        if t == 1 and v <= va < v + fsz:
            return off + va - v
    raise ValueError(hex(va))


def pe_va_to_offset(exe, va):
    pe = struct.unpack_from('<I', exe, 0x3C)[0]
    nsec = struct.unpack_from('<H', exe, pe + 6)[0]
    opt = struct.unpack_from('<H', exe, pe + 20)[0]
    base = struct.unpack_from('<I', exe, pe + 24 + 28)[0]
    for i in range(nsec):
        vs, rva, rs, ro = struct.unpack_from('<IIII', exe, pe + 24 + opt + i * 40 + 8)
        if base + rva <= va < base + rva + max(vs, rs):
            return ro + va - (base + rva)
    raise ValueError(hex(va))


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_groups_match_the_reference_table(self):
        # kinds that share a handler in the exe: {0, 4, 6} on the PS2 (no name), {4, 6} in Golden (kind 0 never reaches the table), {7, 10} the weapon format
        self.assertEqual(self.m['ps2']['groups'], [[0, 4, 6], [1], [2], [3], [5], [7, 10], [8], [9], [11]])
        self.assertEqual(self.m['golden']['groups'], [[1], [2], [3], [4, 6], [5], [7, 10], [8], [9], [11]])
        self.assertEqual(groups_of(self.m['ps2']['targets']), self.m['ps2']['groups'])
        self.assertEqual(K.groups(self.m['golden']['targets']), self.m['golden']['groups'])
        no_name = {k for k, r in K.KINDS.items() if not r['ps2']}
        self.assertEqual(no_name, {0, 4, 6})
        self.assertEqual(K.KINDS[7]['ps2'], K.KINDS[10]['ps2'])

    def test_names(self):
        self.assertEqual(K.ps2_name(9, 0x0100), 'model/field/fc_01_00.RMD')
        self.assertEqual(K.golden_name(9, 0x0100), 'model/field/fc_01_00.AMD')
        self.assertEqual(K.ps2_name(2, 0x111), 'model_btl/enemy/em111.RMD')
        self.assertEqual(K.golden_name(2, 0x111), 'model/enemy/em111.AMD')
        self.assertEqual(K.ps2_name(8, 1), 'model/symbol/es001.RMD')
        self.assertEqual(K.golden_name(8, 2), 'model/symbol/es002.AMD')
        self.assertEqual(K.ps2_name(11, 0xB4), 'model/facilityp/fp0B4.RMD')
        self.assertEqual(K.golden_name(11, 0xB4), 'model/persona/ps0B4.AMD')
        self.assertEqual(K.golden_name(7, 0x1F), K.golden_name(10, 0x1F))
        self.assertIsNone(K.golden_name(4, 0xFF01))
        self.assertIsNone(K.golden_name(6, 1))
        self.assertIsNone(K.golden_name(1, 1))

    def test_facility_ids(self):
        f = self.m['facilityp']
        self.assertEqual(f['ps2_files'], 256)
        self.assertEqual(len(f['real_ids']) + f['ps2_dummy_files'], 256)
        self.assertTrue(set(f['real_ids']) <= set(f['golden_persona_ids']))
        self.assertEqual(sorted(set(f['golden_persona_ids']) - set(f['real_ids'])), f['golden_persona_not_real_fp'])
        self.assertEqual(K.parse_fp_name('MODEL/FACILITYP/FP0B4.RMD'), 0xB4)
        self.assertIsNone(K.parse_fp_name('MODEL/FACILITYP/FP0B4.RMD_'))

    def test_call_sites(self):
        cs = self.m['ps2']['kind_call_sites']
        self.assertEqual(cs['11']['task'], 'CmbEffModelDraw')
        self.assertEqual(cs['11']['source'], 'y_fclModel.c')
        self.assertEqual(sorted(cs['8']['ids']), [1, 2])
        self.assertEqual(cs['4']['route'], 'memory')

    def test_document(self):
        for needle in ('0x2308A0', '0x73D240', '0x747B40', '0x73D37C', 'facilityp', 'CmbEffModelDraw', 'kind 9', 'golden_model_game.c', 'model/persona/ps', 'es003', 'golden_model_kinds.py',
                       'golden-model-kinds-map.json'):
            self.assertTrue(needle in self.doc, needle)


def groups_of(targets):
    return K.groups(targets)


@unittest.skipUnless(os.environ.get('P4PC_PS2_ELF') and Path(os.environ['P4PC_PS2_ELF']).is_file(), 'PS2 executable not named in the environment')
class RealElf(unittest.TestCase):
    def test_jump_table(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        elf = Path(os.environ['P4PC_PS2_ELF']).read_bytes()
        t = K.ps2_jump_table(elf, lambda va: elf_va_to_offset(elf, va))
        self.assertEqual(t, m['ps2']['targets'])
        self.assertEqual(K.groups(t), m['ps2']['groups'])


@unittest.skipUnless(os.environ.get('P4PC_GOLDEN_I386') and Path(os.environ['P4PC_GOLDEN_I386']).is_file(), 'the 2020 i386 executable is not named in the environment')
class RealI386(unittest.TestCase):
    def test_jump_table(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        exe = Path(os.environ['P4PC_GOLDEN_I386']).read_bytes()
        t = K.golden_jump_table(exe, lambda va: pe_va_to_offset(exe, va))
        self.assertEqual(t, m['golden']['targets'])
        self.assertEqual(K.groups(t), m['golden']['groups'])


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealInstall(unittest.TestCase):
    def test_persona_models_cover_the_facility_ids(self):
        import formats
        m = json.loads(MAP.read_text(encoding='utf-8'))
        f = open(STEAM / 'data.cpk', 'rb')
        entries = {p.lower() for p, o, s, x in formats.cpk_entries(formats.file_reader(f))}
        self.assertFalse([p for p in entries if p.startswith('model/facilityp')])
        for i in m['facilityp']['real_ids']:
            self.assertIn('model/persona/ps%03x.amd' % i, entries, hex(i))
        self.assertEqual(sorted(i for i in range(256) if 'model/persona/ps%03x.amd' % i in entries), m['facilityp']['golden_persona_ids'])
        for i in (1, 2, 3):
            self.assertIn('model/symbol/es%03x.amd' % i, entries)


if __name__ == '__main__':
    unittest.main()
