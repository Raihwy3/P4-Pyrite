#!/usr/bin/env python3
"""docs/golden_mode/specs/re/dungeon-floor-entries-golden-vs-ps2.md and golden-dungeon-entries-map.json: the engine entries into DUNGEON.BF, the field event tables and the TRAEST transition task.

Always: the closure and event-table readers on synthetic bytes, the committed map and the document.
With owner data named in the environment:
  P4PC_GOLDEN_DIR       the Steam install: Golden's dungeon.bf closures of the seven entries and the field event table of fd008_002 are re-read
  P4PC_PS2_DUNGEON_BF   the PS2 disc's FIELD/SCRIPT/DUNGEON.BF (extracted): its closures are re-read"""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_bf_proc_index as P  # noqa: E402
import golden_dungeon_entries as D  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-dungeon-entries-map.json'
DOC = RE_DIR / 'dungeon-floor-entries-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def synthetic_bf():
    """e0: CALL 1, COMM 63, RUN 2 / e1: COMM 4097 / e2: COMM 4150, COMM 4136 (4150 is not a PS2 command)."""
    d = bytearray(P.build_bf(['e0', 'e1', 'e2'], code_words=8))
    w, n, o = P.sections(bytes(d))[P.SECTION_PROCS]
    for k, pc in enumerate((0, 3, 5)):
        struct.pack_into('<I', d, o + k * w + 24, pc)
    w, n, o = P.sections(bytes(d))[P.SECTION_CODE]
    words = [(P.OP_CALL, 1), (8, 63), (P.OP_RUN, 2), (8, 4097), (14, 0), (8, 4150), (8, 4136), (14, 0)]
    for i, (op, a) in enumerate(words):
        struct.pack_into('<Hh', d, o + 4 * i, op, a)
    return bytes(d)


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_closure(self):
        data = synthetic_bf()
        procs, comms = D.closure(data, 0)
        self.assertEqual(procs, [0, 1, 2])
        self.assertEqual(sorted(comms), [63, 4097, 4136, 4150])
        self.assertEqual(D.non_ps2(comms), [4150])
        self.assertEqual(D.closure(data, 1)[0], [1])
        self.assertEqual(D.closure(data, 7)[0], [])
        self.assertTrue(D.ps2_has(4146) and not D.ps2_has(4147) and D.ps2_has(120) and not D.ps2_has(121) and D.ps2_has(12348) and not D.ps2_has(12349))

    def test_event_table(self):
        e0 = bytearray(44)
        struct.pack_into('<3i', e0, 0, 5, -1, -1)
        e0[0xC], e0[0xD] = 1, 2
        struct.pack_into('<H', e0, 0xE, 53)
        struct.pack_into('<i', e0, 0x10, 1)
        e1 = bytearray(e0)
        struct.pack_into('<i', e1, 0x10, 9)
        t = D.event_table(bytes(e0) + bytes(e1) + bytes(20))        # a trailing partial entry is ignored (count = size / 44)
        self.assertEqual(t, [(1, 2, 53, 1, (5, -1, -1)), (1, 2, 53, 9, (5, -1, -1))])
        self.assertEqual([D.entry_name(x, ['a', 'b']) for x in t], ['b', None])

    def test_traest(self):
        self.assertEqual((D.traest_frames(0), D.traest_frames(1), D.traest_frames(2)), (83, 50, None))
        self.assertEqual(D.TRAEST_BF_COMMAND, 4136)
        self.assertTrue(D.ps2_has(D.TRAEST_BF_COMMAND))
        self.assertEqual(list(D.TRAEST_CALL_SITES), [1])

    def test_map_entries(self):
        e = self.m['entries']
        self.assertEqual([x['index'] for x in e], list(range(7)))
        for x in e:
            if x['index'] != 4:
                self.assertIsNotNone(x['site'])
        self.assertIsNone(e[4]['site'])
        # the names of the shared prefix are the ones the other map records
        pm = json.loads((RE_DIR / 'golden-bf-proc-index-map.json').read_text(encoding='utf-8'))['dungeon_bf']
        for i, (site, ps2, gold) in D.DUNGEON_ENTRIES.items():
            self.assertEqual((pm['ps2'][i], pm['golden'][i]), (ps2, gold))
            self.assertEqual(self.m['closure']['ps2:%d' % i]['name'], ps2)
            self.assertEqual(self.m['closure']['gold:%d' % i]['name'], gold)

    def test_map_closures(self):
        c = self.m['closure']
        self.assertEqual([c['ps2:%d' % i]['procs'] for i in range(7)], [2, 1, 25, 21, 1, 4, 5])
        self.assertEqual([c['gold:%d' % i]['procs'] for i in range(7)], [4, 3, 27, 38, 1, 1, 2])
        self.assertEqual(self.m['entry_words_ps2'], [107, 107, 242, 244, 11, 262, 951])
        self.assertEqual(self.m['entry_words_gold'], [3, 3, 306, 285, 3, 315, 216])
        for i in range(7):
            self.assertEqual(c['ps2:%d' % i]['non_ps2'], [])
            self.assertEqual(c['gold:%d' % i]['not_in_stage_a_tables'], [])
        self.assertEqual(c['gold:3']['non_ps2'], [4150, 4152, 4153, 4154, 4162, 4163])
        self.assertEqual(c['gold:5']['non_ps2'], [4150, 4151])
        for side in ('ps2', 'gold'):
            self.assertIn(4136, c['%s:5' % side]['commands'])        # the escape procedure plays the transition effect
        self.assertEqual(c['ps2:4']['commands'], [50, 79, 102])      # the PS2 game over: CALL_EVENT, CALL_TITLE, DATE_DISP
        self.assertEqual(c['gold:4']['commands'], [])
        self.assertEqual((self.m['table_sizes_ps2'], self.m['table_sizes_gold']), (69, 90))

    def test_map_event_table_census(self):
        t = self.m['field_event_table']['census']
        self.assertEqual((t['fields'], t['ps2_entries'], t['gold_entries'], t['matched']), (45, 220, 230, 192))
        self.assertEqual((t['same_name'], t['diff_name'], t['same_index']), (185, 7, 71))
        self.assertNotIn('same_index_diff_name', t)             # the same index never names a different procedure: the indices that differ are the ones a mixed table / script would misdirect

    def test_map_castle(self):
        c = self.m['castle']
        self.assertEqual(c['procedures'], {'eve_dressroom_chie': [172, 173, 174], 'eve_dressroom_yukiko': [177], 'eve_danceroom_yukiko': [178, 179, 180]})
        ev = c['events']
        self.assertEqual(sorted(ev), ['E172_001', 'E173_001', 'E174_001', 'E177_001', 'E178_001', 'E179_001', 'E180_001'])
        for k, row in ev.items():
            self.assertEqual(row['ps2']['field'], row['gold']['field'], k)
            self.assertEqual(row['ps2']['dialogs'], row['gold']['dialogs'], k)
        self.assertEqual(ev['E173_001']['gold']['field'], [23, 3, 3, 0])
        self.assertEqual([r[0] for r in ev['E173_001']['gold']['refused']], [43, 45])
        self.assertEqual(sum(len(r['gold']['refused']) for r in ev.values()), 2)
        self.assertEqual([k for k, r in ev.items() if r['gold']['bf_script']], ['E174_001', 'E180_001'])
        banks = c['banks']
        self.assertEqual({k: (v['dialogs'], v['clean'], v['refused']) for k, v in banks.items()},
                         {'field/script/dungeon.bf': (251, 251, 0), 'field/script/dungeon01.bf': (28, 28, 0), 'field/script/dungeon00.bf': (1, 1, 0)})

    def test_document(self):
        for needle in ('0x171280', '0x1714B0', '0x171C60', '0x171A80', '0x170BC0', '0x172E00', '0x15C440', 'dng_go_stair', 'goto_stair', 'common_floor_change', 'dng_decease_2', 'h<MMM>_<mmm>.bin', '0x160000', '0x1727F0',
                       'TRAEST', '0x14EC50', '0x14E2A0', '4136', '83', '50', 'golden-dungeon-entries-map.json', 'golden_dungeon_entries.py', '4150', '4163', 'eve_dressroom_chie', 'E172', 'E450_002', 'fclBankQueueRequest'):
            self.assertTrue(needle in self.doc, needle)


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
    def test_dungeon_closures(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))['closure']
        data = _golden_file('field/script/dungeon.bf')
        for i in range(7):
            procs, comms = D.closure(data, i)
            self.assertEqual(len(procs), m['gold:%d' % i]['procs'], i)
            self.assertEqual(sorted(comms), m['gold:%d' % i]['commands'], i)
            self.assertEqual(D.non_ps2(comms), m['gold:%d' % i]['non_ps2'], i)
        names = P.proc_names(data)
        self.assertEqual(sorted(names[k] for k in D.closure(data, 0)[0]), sorted(['dng_go_stair', 'get_reach_level', 'common_floor_change', 'goto_stair']))

    def test_field_event_table(self):
        import formats
        arc = _golden_file('field/pack/fd008_002.arc')
        variant, entries = formats.pak_entries(arc)
        by = {n.lower(): (o, s) for n, o, s in entries}
        o, s = by['h008_002.bin']
        table = D.event_table(arc[o:o + s])
        o, s = by['f008.bf']
        names = P.proc_names(arc[o:o + s])
        got = [D.entry_name(e, names) for e in table]
        self.assertEqual(len(table), 15)
        self.assertEqual(got[0], 'call_lmap')
        self.assertEqual(got[5], 'velvet_room')
        self.assertEqual(table[0][3], names.index('call_lmap'))


@unittest.skipUnless(os.environ.get('P4PC_PS2_DUNGEON_BF') and Path(os.environ['P4PC_PS2_DUNGEON_BF']).is_file(), 'the PS2 DUNGEON.BF is not named in the environment')
class RealPs2(unittest.TestCase):
    def test_dungeon_closures(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))['closure']
        data = Path(os.environ['P4PC_PS2_DUNGEON_BF']).read_bytes()
        for i in range(7):
            procs, comms = D.closure(data, i)
            self.assertEqual(len(procs), m['ps2:%d' % i]['procs'], i)
            self.assertEqual(sorted(comms), m['ps2:%d' % i]['commands'], i)


if __name__ == '__main__':
    unittest.main()
