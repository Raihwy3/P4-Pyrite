#!/usr/bin/env python3
"""docs/golden_mode/specs/re/bf-proc-index-golden-vs-ps2.md and golden-bf-proc-index-map.json: the procedure-table index compatibility of Golden's BF scripts with their PS2 twins.

Always: the reader and classifier on synthetic BF bytes, the committed map and the document.
With owner data named in the environment:
  P4PC_GOLDEN_DIR          the Steam install: Golden's field/script/dungeon.bf procedure list is re-read and compared with the map
  P4PC_PS2_DUNGEON_BF      the PS2 disc's FIELD/SCRIPT/DUNGEON.BF (extracted): its list is re-read and compared with the map."""
import json
import os
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_bf_proc_index as P  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-bf-proc-index-map.json'
DOC = RE_DIR / 'bf-proc-index-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_reader_and_classifier(self):
        a = P.build_bf(['x', 'y', 'z'])
        self.assertEqual(P.proc_names(a), ['x', 'y', 'z'])
        self.assertEqual(P.classify(['x', 'y'], ['x', 'y', 'z']), 'golden-appends')
        self.assertEqual(P.classify(['x', 'y', 'z'], ['x', 'y']), 'ps2-longer')
        self.assertEqual(P.classify(['x', 'y'], ['x', 'q', 'y']), 'diverge')
        self.assertEqual(P.classify(['x'], ['x']), 'identical')
        self.assertEqual(P.first_difference(['x', 'y', 'z'], ['x', 'q', 'y', 'z']), 1)
        self.assertEqual(P.moved(['x', 'y', 'z'], ['x', 'q', 'y', 'z']), [1, 2])
        self.assertEqual(P.index_map(['a', 'b'], ['b']), [None, 0])
        with self.assertRaises(ValueError):
            P.proc_names(bytes(200))

    def test_reorder_keeps_every_call_target(self):
        import struct
        names = ['a', 'b', 'c', 'd']
        d = bytearray(P.build_bf(names, code_words=5))
        w, n, o = P.sections(bytes(d))[2]
        for pc, k in enumerate((3, 0, 2)):
            struct.pack_into('<Hh', d, o + 4 * pc, P.OP_CALL, k)
        struct.pack_into('<Hh', d, o + 12, P.OP_RUN, 1)
        nb, order, missing = P.reorder(bytes(d), ['c', 'x', 'a'])
        self.assertEqual((order, missing), (['c', 'x', 'a', 'b', 'd'], ['x']))
        before = [(names[a], op) for pc, op, a in P.calls(bytes(d))]
        after = [(order[a], op) for pc, op, a in P.calls(nb)]
        self.assertEqual(before, after)
        self.assertEqual(P.proc_names(nb), order)
        self.assertEqual(len(nb), len(d) + 32)           # one stub entry: every section behind the table moved by one entry
        self.assertEqual(P.sections(nb)[2][2], P.sections(bytes(d))[2][2] + 32)

    def test_census(self):
        c = self.m['census']
        self.assertEqual(sum(c['classes'].values()), c['ps2_named_scripts'])
        self.assertEqual(c['classes']['identical'], 488)
        self.assertEqual(c['classes']['golden-appends'] + c['classes']['diverge'], len(self.m['not_identical']) - c['classes'].get('empty', 0) - c['classes'].get('no-golden-twin', 0))
        for name, row in self.m['not_identical'].items():
            self.assertIn(row['cls'], ('golden-appends', 'diverge', 'empty', 'no-golden-twin', 'ps2-longer'), name)

    def test_dungeon_bf(self):
        d = self.m['dungeon_bf']
        ps2, gold = d['ps2'], d['golden']
        self.assertEqual((len(ps2), len(gold)), (69, 90))
        self.assertEqual(P.classify(ps2, gold), 'diverge')
        # the engine entries 0..6 sit at the same indices (0 and 1 are renamed), index 7 is where the two lists part
        self.assertEqual(ps2[:2], ['dng_upstair', 'dng_downstair'])
        self.assertEqual(gold[:2], ['dng_go_stair', 'dng_back_stair'])
        self.assertEqual(ps2[2:7], gold[2:7])
        self.assertEqual(ps2[7], 'castle_05F_door')
        self.assertEqual(gold[7], 'encount_trap')
        self.assertEqual(d['shared_prefix'], 7)
        moved = P.moved(ps2, gold)
        self.assertEqual(moved[0], 0)
        self.assertEqual(len([i for i in range(7, 69) if P.index_map(ps2, gold)[i] == i]), 0)

    def test_document(self):
        for needle in ('dng_upstair', 'dng_go_stair', 'castle_05F_door', 'encount_trap', 'sdl%02d_%02d_%s', 'COMU07', 'golden-bf-proc-index-map.json', 'golden_bf_proc_index.py', 'by index', '488', '64'):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealGolden(unittest.TestCase):
    def test_dungeon_bf(self):
        import formats
        m = json.loads(MAP.read_text(encoding='utf-8'))
        f = open(STEAM / 'data.cpk', 'rb')
        entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(f))}
        o, s, x = entries['field/script/dungeon.bf']
        f.seek(o)
        raw = f.read(s)
        data = formats.crilayla(raw) if x != s else raw
        self.assertEqual(P.proc_names(data), m['dungeon_bf']['golden'])
        # the adapter keeps every call: after the permutation to the PS2 order each CALL / RUN reaches the procedure of the same name
        nb, order, missing = P.reorder(data, m['dungeon_bf']['ps2'], {'dng_upstair': 'dng_go_stair', 'dng_downstair': 'dng_back_stair'})
        names = P.proc_names(data)
        before = [(names[a], op) for pc, op, a in P.calls(data)]
        after = [(order[a], op) for pc, op, a in P.calls(nb)]
        self.assertEqual(before, after)
        self.assertEqual(order[:7], ['dng_go_stair', 'dng_back_stair', 'dng_tbox', 'dng_door', 'dng_decease_2', 'dng_escape', 'dng_afterBattle'])
        self.assertEqual(missing, ['box_open_hpdamage', 'box_open_spdamage', 'box_open_encount', 'itembox_open_eff', 'box_item_lost', 'box_open_succeed',
                                   'box_open_bonus', 'box_open_047_1', 'box_open_063_1', 'box_open_146', 'diminish_HP', 'diminish_SP'])
        self.assertEqual(sorted(set(P.proc_names(nb))), sorted(set(names) | set(missing)))
        self.assertEqual(len(order), 69 + len([n for n in names if n not in order[:69]]))
        self.assertEqual(P.sections(nb)[0][1], len(order))


@unittest.skipUnless(os.environ.get('P4PC_PS2_DUNGEON_BF') and Path(os.environ['P4PC_PS2_DUNGEON_BF']).is_file(), 'the PS2 DUNGEON.BF is not named in the environment')
class RealPs2(unittest.TestCase):
    def test_dungeon_bf(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        self.assertEqual(P.proc_names(Path(os.environ['P4PC_PS2_DUNGEON_BF']).read_bytes()), m['dungeon_bf']['ps2'])


if __name__ == '__main__':
    unittest.main()
