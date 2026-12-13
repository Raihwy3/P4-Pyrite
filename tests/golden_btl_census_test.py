#!/usr/bin/env python3
"""docs/golden_mode/specs/re/btl-volume-golden-vs-ps2.md and golden-btl-census-map.json: the PS2 battle volume (BTL.CVM) against Golden's files, the enemy PAC containers and the enemies of the first dungeon.

Always: the committed census (derived id sets, counts), the ENCOUNT.TBL decoder on a synthetic table, the document.
With owner data: P4PC_PS2_BTL_DIR (a directory holding BATTLE/ENCOUNT.TBL extracted from the BTL volume) re-derives the first-dungeon enemy set; the Golden install (P4PC_GOLDEN_DIR) re-checks
the name sets (enemy pacs, persona models, skill pacs, boss files, the pac member shapes) and the init_free.bin battle tables."""
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import golden_btl_census as C  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-btl-census-map.json'
DOC = RE_DIR / 'btl-volume-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))
PS2_BTL = os.environ.get('P4PC_PS2_BTL_DIR')


def synthetic_table():
    t = bytearray(C.TOTAL)
    struct.pack_into('<5H', t, 16 * 24 + 8, 5, 5, 38, 0, 0)               # formation 16
    struct.pack_into('<5H', t, 882 * 24 + 8, 17, 0, 0, 0, 0)              # formation 882
    sel = C.OFFSETS[1] + 8 * 10
    struct.pack_into('<H', t, sel, 1)
    struct.pack_into('<H', t, sel + 6, 1)
    g = C.OFFSETS[3] + 1 * 248 + 8
    struct.pack_into('<4H', t, g, 16, 10, 882, 5)
    struct.pack_into('<2H', t, g + 59 * 4, 0x6161, 0x0303)                 # the padding pair
    return bytes(t)


class Committed(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_layout(self):
        self.assertEqual(C.OFFSETS, (0, 21888, 23488, 23688, 37576, 63676))
        self.assertEqual(self.m['ps2_encount_tbl']['size'], C.TOTAL)
        self.assertEqual(self.m['ps2_encount_tbl']['trailing_zero_bytes'], C.TOTAL - C.OFFSETS[5])

    def test_decoder_on_a_synthetic_table(self):
        t = synthetic_table()
        self.assertEqual(C.selector(t, 8), (1, 1))
        self.assertEqual(C.group_formations(t, 1), [16, 882])                 # weight 0 and the padding pair are dropped
        self.assertEqual(C.step_enemies(t, 8), (1, [16, 882], [5, 17, 38]))
        self.assertEqual(C.step_enemies(t, 6), (0, [], []))

    def test_class_census(self):
        cl = self.m['ps2_btl_classes']
        self.assertEqual(sum(c['files'] for c in cl.values()), self.m['ps2_btl_total_files'])
        self.assertEqual(self.m['ps2_btl_total_files'], 1750)
        self.assertEqual((cl['MODEL_BTL/PACK']['files'], cl['MODEL_BTL/PERSONA']['files'], cl['MODEL_BTL/ENEMY']['files'], cl['BATTLE/BOSS']['files'], cl['BATTLE/CUTIN']['files']),
                         (336, 256, 14, 16, 131))
        self.assertEqual(cl['BATTLE (root)']['files'], 10)

    def test_enemy_pacs(self):
        e = self.m['enemy_pac']
        self.assertEqual((len(e['ps2_ids']), len(e['golden_ids']), len(e['both']), len(e['ps2_only']), len(e['golden_only'])), (336, 332, 311, 25, 21))
        self.assertEqual(e['ps2_only'], [0] + list(range(0x116, 0x120)) + list(range(0x140, 0x148)) + list(range(0x14A, 0x150)))
        self.assertEqual(e['golden_only'], list(range(0x150, 0x165)))
        self.assertEqual(set(e['both']) | set(e['ps2_only']), set(e['ps2_ids']))
        self.assertEqual(C.ps2_pac_name(0x0DB), 'MODEL_BTL/PACK/EM0DB.PAC')
        self.assertEqual(C.golden_pac_name(0x0DB), 'model/pack/em0db.pac')
        self.assertEqual(self.m['enemy_acx']['ps2_ids'], [0x100 + i for i in (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 18)])

    def test_other_classes(self):
        p = self.m['persona_models']
        self.assertEqual((len(p['ps2_ids']), len(p['golden_ids']), p['golden_only']), (256, 243, []))
        self.assertEqual(p['ps2_only'], [0] + list(range(226, 232)) + list(range(250, 256)))
        self.assertEqual((self.m['boss']['golden_same_names'], len(self.m['boss']['ps2'])), (16, 16))
        self.assertEqual(self.m['cutin']['golden_same_names'], 126)
        self.assertEqual(len(self.m['cutin']['ps2_only']), 5)
        self.assertEqual((self.m['skill']['ps2_files'], self.m['skill']['golden_pacs']), (976, 511))

    def test_first_dungeon(self):
        f = self.m['first_dungeon_encounters']
        self.assertEqual(f['enemy_ids'], [5, 9, 13, 17, 38, 70, 71, 79, 87, 174, 178, 195, 219, 230, 239])
        self.assertTrue(f['all_have_ps2_and_golden_pac'])
        both = set(self.m['enemy_pac']['both'])
        self.assertTrue(set(f['enemy_ids']) <= both)
        self.assertEqual({s['step']: s['weighted_group'] for s in f['steps']}, {6: 0, 7: 0, 8: 1, 9: 0, 10: 48, 11: 45, 12: 46, 13: 47, 14: 49, 15: 0, 16: 0, 17: 0, 18: 1, 19: 1})
        self.assertEqual(sorted({e for s in f['steps'] for e in s.get('enemies', [])}), f['enemy_ids'])

    def test_document(self):
        for needle in ('BTL.CVM', 'MODEL_BTL/PACK', 'PAK v2', 'kind-1', '311', 'ENCOUNT.TBL', 'em0db', 'ES001', 'init_free.bin', 'acb', 'not verified'):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(PS2_BTL and (Path(PS2_BTL) / 'BATTLE' / 'ENCOUNT.TBL').is_file(), 'P4PC_PS2_BTL_DIR not set')
class Ps2Table(unittest.TestCase):
    def test_first_dungeon_chain(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        data = (Path(PS2_BTL) / 'BATTLE' / 'ENCOUNT.TBL').read_bytes()
        self.assertEqual(hashlib.sha256(data).hexdigest(), m['ps2_encount_tbl']['sha256'])
        for s in m['first_dungeon_encounters']['steps']:
            wg, fs, en = C.step_enemies(data, s['step'])
            self.assertEqual(wg, s['weighted_group'])
            self.assertEqual((fs, en), (s.get('formations', []), s.get('enemies', [])), s['step'])


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not available')
class GoldenNames(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import formats
        cls.formats = formats
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        f = open(STEAM / 'data.cpk', 'rb')
        rd = formats.file_reader(f)
        cls.rd = staticmethod(rd)
        cls.ents = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(rd)}

    def get(self, p):
        o, s, x = self.ents[p.lower()]
        d = self.rd(o, s)
        return self.formats.crilayla(d) if x != s else d

    def test_name_sets(self):
        e = self.m['enemy_pac']
        gem = sorted(int(re.match(r'model/pack/em([0-9a-f]{3})\.pac$', p).group(1), 16) for p in self.ents if re.match(r'model/pack/em[0-9a-f]{3}\.pac$', p))
        self.assertEqual(gem, e['golden_ids'])
        gps = sorted(int(re.match(r'model/persona/ps([0-9a-f]{3})', p).group(1), 16) for p in self.ents if p.startswith('model/persona/'))
        self.assertEqual(gps, self.m['persona_models']['golden_ids'])
        self.assertEqual(len([p for p in self.ents if re.match(r'skill/[0-9a-f]{3}\.pac$', p)]), self.m['skill']['golden_pacs'])
        self.assertEqual(sorted(p.split('/')[-1] for p in self.ents if p.startswith('battle/boss/'))[:2], ['e200.bin', 'e201.bin'])

    def test_pac_member_shapes_of_the_first_dungeon_enemies(self):
        for enemy in self.m['first_dungeon_encounters']['enemy_ids']:
            var, es = self.formats.pak_entries(self.get(C.golden_pac_name(enemy)))
            self.assertEqual(var, 'pak-v2')
            self.assertEqual([n.split('.')[-1].lower() for n, o, s in es], ['se', 'amd'], enemy)

    def test_battle_tables_in_init_free(self):
        var, es = self.formats.pak_entries(self.get('init_free.bin'))
        names = {n for n, o, s in es}
        for t in self.m['golden_battle_tables_in_init_free']:
            self.assertIn(t, names)


if __name__ == '__main__':
    unittest.main()
