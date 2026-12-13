#!/usr/bin/env python3
"""docs/golden_mode/specs/re/dream-door-and-game-over-golden-vs-ps2.md and golden-dream-door-map.json: the door interaction scan, the first dream door, the party wipe procedure, the time slot step.

Always: the cell / door-state / scan rules and the time slot rule on synthetic numbers, the committed map and the document.
With owner data named in the environment:
  P4PC_GOLDEN_DIR       the Steam install: f068_001.MAP, the part-2 bones, dungeon.bf (procedure 3 / first_door), field.bf (procedure 0) and DUNGEON.BIN row 159 are re-read
  P4PC_PS2_FIELD_DIR    a directory holding extracted PS2 files (FIELD/MAP/F068_001.MAP, FIELD/TABLE/DUNGEON.BIN): the same board and row are compared"""
import hashlib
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
import golden_dream_door as X  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-dream-door-map.json'
DOC = RE_DIR / 'dream-door-and-game-over-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))
PS2_DIR = os.environ.get('P4PC_PS2_FIELD_DIR')


def synthetic_bf():
    """first_door: COMM 4133, COMM 4104, COMM 8412 / other: COMM 4150, CALL 0 (a closure that reaches a non-PS2 id)."""
    d = bytearray(P.build_bf(['first_door', 'other'], code_words=8))
    w, n, o = P.sections(bytes(d))[P.SECTION_PROCS]
    for k, pc in enumerate((0, 4)):
        struct.pack_into('<I', d, o + k * w + 24, pc)
    w, n, o = P.sections(bytes(d))[P.SECTION_CODE]
    words = [(8, 4133), (8, 4104), (8, 8412), (14, 0), (8, 4150), (P.OP_CALL, 0), (14, 0), (14, 0)]
    for i, (op, a) in enumerate(words):
        struct.pack_into('<Hh', d, o + 4 * i, op, a)
    return bytes(d)


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_cells(self):
        self.assertEqual(X.cell_of(8400.0, 1800.0), (7, 2))
        self.assertEqual(X.cell_of(8390.1, 1988.9), (7, 2))
        self.assertEqual(X.cell_of(0.0, 0.0), (0, 0))
        self.assertEqual(X.cell_of(599.9, 599.9), (0, 0))
        self.assertEqual(X.cell_of(600.0, 600.0), (1, 1))

    def test_door_state(self):
        self.assertEqual(X.tile2_state(0x00), 'none')
        self.assertEqual(X.tile2_state(0x01), 'closed')
        self.assertEqual(X.tile2_state(0x04), 'closed')
        self.assertEqual(X.tile2_state(0x11), 'open')
        self.assertEqual(X.tile2_state(0x10), 'none')
        self.assertEqual(X.open_tile2(0x01), 0x11)
        self.assertEqual(X.open_tile2(0x04), 0x44)
        self.assertEqual(X.open_tile2(0x44), 0x44)
        self.assertEqual(X.open_tile2(0x00), 0x00)

    def test_scan(self):
        door = {X.USERDATA_DOOR}
        hit = {X.USERDATA_COLLIS}
        self.assertTrue(X.scan_accepts(2, door, 0x01, 188.9))
        self.assertTrue(X.scan_accepts(0xA, door, 0x01, 249.9))
        self.assertFalse(X.scan_accepts(8, door, 0x01, 188.9))            # not visible (flags 8): the far dump
        self.assertFalse(X.scan_accepts(2, door, 0x01, 250.0))
        self.assertFalse(X.scan_accepts(2, door, 0x11, 100.0))            # already opened
        self.assertFalse(X.scan_accepts(2, door, 0x00, 100.0))            # no door slot in the cell
        self.assertFalse(X.scan_accepts(2, set(), 0x01, 100.0))           # no per4DungeonDoor answer: a refresh-only hook
        self.assertFalse(X.scan_accepts(2, hit, 0x01, 100.0))
        self.assertTrue(X.collis_accepts(2, hit, 0x01, 188.9))
        self.assertFalse(X.collis_accepts(2, door, 0x01, 188.9))
        self.assertAlmostEqual(X.distance3((8390.1, 0.0, 1988.9), (8400.0, 0.0, 1800.0)), 189.2, delta=0.1)

    def test_door_world(self):
        inst = dict(x=9000.0, y=0.0, z=1800.0, angle=270.0)
        p = X.part_point(inst, (0.0, 0.0, 600.0))
        self.assertAlmostEqual(p[0], 8400.0, delta=0.01)
        self.assertAlmostEqual(p[2], 1800.0, delta=0.01)
        self.assertEqual(X.cell_of(p[0], p[2]), (7, 2))

    def test_time_slot(self):
        self.assertEqual(X.next_time_slot(5, True), (1, 0))
        self.assertEqual(X.next_time_slot(5, False), (1, 0))
        self.assertEqual([X.next_time_slot(s, False) for s in range(5)], [(0, 1), (0, 2), (0, 3), (0, 4), (0, 5)])
        self.assertEqual([X.next_time_slot(s, True) for s in range(5)], [(0, 3), (0, 2), (0, 3), (0, 5), (0, 5)])
        self.assertEqual(X.SLOT_NAMES[3], 'PM_B')
        self.assertEqual(X.SLOT_NAMES[5], 'PM_D')

    def test_bf_readers(self):
        d = synthetic_bf()
        self.assertEqual(X.procedure_index(d, 'first_door'), 0)
        self.assertEqual(X.procedure_index(d, 'nope'), None)
        procs, comms = X.closure_by_name(d, 'first_door')
        self.assertEqual(procs, ['first_door'])
        self.assertEqual(sorted(comms), [4104, 4133, 8412])
        procs, comms = X.closure_by_name(d, 'other')
        self.assertEqual(procs, ['first_door', 'other'])
        self.assertEqual(X.D.non_ps2(comms), [4150])
        self.assertEqual([c for c, a in X.literal_commands(d, 'first_door')], [4133, 4104, 8412])

    def test_map(self):
        m = self.m
        s = m['scan']
        self.assertEqual((s['distance'], s['fov'], s['pad']), (250.0, 120.0, 0x40))
        self.assertEqual(s['strings']['per4DungeonDoor'], ['0x5F0690', '0x5F1770'])
        d = m['dream']
        self.assertEqual((d['step'], d['row_ps2'], d['row_golden'], d['rows_equal']), (159, [68, 1], [68, 1], True))
        self.assertEqual((d['map']['bytes'], d['map']['header'], d['map']['equal_in_both']), (6656, [1, 68], True))
        self.assertEqual(d['door_cells'], {'7,1': 4, '7,2': 1, '8,1': 2, '8,2': 0})
        self.assertEqual(d['door_world'], [8400.0, 1800.0])
        self.assertEqual(d['door_cell'], [7, 2])
        self.assertEqual(sorted((o['resid'], o['id'], o['collis']) for o in d['objects_ps2']), [(1, 1, 0), (2, 3, 1)])
        self.assertEqual(sorted((o['resid'], o['id'], o['flags']) for o in d['objects_golden']), [(1, 1, 1), (2, 3, 2)])
        self.assertEqual(d['bones_golden'], ['P3FieldPos_01_f_001_on_door_Bone', 'P3FieldPos_02_f_003_door_atari_Bone'])
        self.assertEqual(d['rmd_userdata_ps2']['m048_001.RMD'], {'per4DungeonDoor': 1, 'per4DungeonDoorCollis': 0})
        self.assertEqual(d['rmd_userdata_ps2']['m048_003.RMD'], {'per4DungeonDoor': 0, 'per4DungeonDoorCollis': 1})
        for tag in ('ps2', 'golden'):
            self.assertEqual(d['bf'][tag]['non_ps2'], [])
            self.assertEqual(d['bf'][tag]['closure'], ['first_door'])
            self.assertIn(8412, d['bf'][tag]['first_door_commands'])
            self.assertIn(4104, d['bf'][tag]['first_door_commands'])
        self.assertIn(34, d['bf']['golden']['first_door_commands'])
        self.assertNotIn(34, d['bf']['ps2']['first_door_commands'])
        self.assertEqual(d['find_something_golden']['non_ps2'], [4150, 4152, 4153, 4154, 4162])
        self.assertIn(4163, d['generic_door']['golden'])
        self.assertNotIn(4163, d['generic_door']['ps2'])
        g = m['game_over']
        self.assertEqual((g['ps2']['proc_index'], g['golden']['proc_index']), (0, 0))
        self.assertEqual(g['ps2']['commands'], [50, 79, 102])
        self.assertEqual(g['golden']['non_ps2'], [4149, 4155])
        self.assertEqual(m['time_slot_rule']['table']['True']['3'], [0, 5])
        self.assertEqual(m['time_slot_rule']['table']['False']['3'], [0, 4])

    def test_area_quads(self):
        a = self.m['area_quads']
        self.assertEqual({k: (v['n'], len(v['areas'])) for k, v in a.items()},
                         {'8_003': (1, 0), '17_003': (0, 0), '8_002': (15, 15), '7_001': (5, 5), '7_002': (11, 11), '7_003': (9, 9), '100_003': (0, 0), '68_001': (3, 3)})
        names = [x['name'] for x in a['8_002']['areas']]
        self.assertEqual(names.count('call_lmap'), 3)
        self.assertIn('velvet_room', names)
        self.assertEqual([x['name'] for x in a['68_001']['areas']], ['first_mes_1', 'first_mes_2', 'first_mes_3'])
        self.assertEqual([x['flags'][0] for x in a['68_001']['areas']], [3100, 3101, 3102])
        self.assertEqual([x['name'] for x in a['7_003']['areas']][:2], ['door_living_room', 'check_bedclothes'])
        for rows in a.values():
            for x in rows['areas']:
                self.assertLess(x['x'][0], x['x'][1])
                self.assertLess(x['z'][0], x['z'][1])

    def test_document(self):
        for needle in ('FldEvent_ScanNearbyEntries', '0x171610', 'per4DungeonDoorCollis', '0x2F3', '8400, 1800', 'first_door', 'step **159**', '8412', 'btlScriptStartEncounter', '4105', '0xEE',
                       'dng_decease', 'field.bf', 'calendarStepTimeSlot', '0x120F70', 'PM_B', 'PM_D', 'find_something', '4154() == 1', 'area_quads', 'first_mes_1', 'golden-dream-door-map.json',
                       'golden_dream_door.py', '0x14FD14', '0x14FDD8', 'only the band A branch calls it is wrong'):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealGolden(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import formats
        cls.formats = formats
        cls.files = {}
        for name in ('data.cpk', 'data_e.cpk'):
            f = open(STEAM / name, 'rb')
            cls.files[name] = (f, {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(f))})
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))

    @classmethod
    def tearDownClass(cls):
        for f, _ in cls.files.values():
            f.close()

    def get(self, path):
        for f, entries in self.files.values():
            if path in entries:
                o, s, x = entries[path]
                f.seek(o)
                raw = f.read(s)
                return self.formats.crilayla(raw) if x != s else raw
        raise KeyError(path)

    def pak(self, path):
        data = self.get(path)
        return {n: data[o:o + s] for n, o, s in self.formats.pak_entries(data)[1]}

    def test_board_and_row(self):
        board = self.get('field/map/f068_001.map')
        self.assertEqual(len(board), 6656)
        self.assertEqual(hashlib.sha256(board).hexdigest(), self.m['dream']['map']['sha256'])
        cells = X.map_cells(board)
        for key, want in self.m['dream']['door_cells'].items():
            c, r = (int(v) for v in key.split(','))
            self.assertEqual(X.tile2_of(cells, c, r), want, key)
        self.assertEqual(X.tile2_state(X.tile2_of(cells, 7, 2)), 'closed')
        self.assertEqual(struct.unpack_from('<I', board, 0)[0] >> 16, 1)
        table = self.pak('init_free.bin')['field/table/dungeon.bin']
        self.assertEqual(struct.unpack_from('<2H', table, 159 * 16), (68, 1))

    def test_part2_bones(self):
        import golden_dungeon_floors as G
        names = [b['name'] for b in G.amd_bones(self.pak('field/pack/f048_001.arc')['f048_002.AMD'])[1] if b['name'].startswith('P3FieldPos')]
        self.assertEqual(names, self.m['dream']['bones_golden'])

    def test_scripts(self):
        d = self.get('field/script/dungeon.bf')
        self.assertEqual(P.proc_table(d)[3][0], 'dng_door')
        procs, comms = X.closure_by_name(d, 'first_door')
        self.assertEqual(procs, ['first_door'])
        self.assertEqual(X.D.non_ps2(comms), [])
        self.assertEqual([c for c, a in X.literal_commands(d, 'first_door')], self.m['dream']['bf']['golden']['first_door_commands'])
        self.assertIn(4163, [c for c, a in X.literal_commands(d, 'dng_door')])
        f = self.pak('init_free.bin')['field/script/field.bf']
        self.assertEqual(P.proc_table(f)[0][0], 'dng_decease')
        self.assertEqual(P.proc_table(f)[1][0], 'order_party')
        procs, comms = X.closure_by_name(f, 'dng_decease')
        self.assertEqual(X.D.non_ps2(comms), [4149, 4155])


@unittest.skipUnless(PS2_DIR and (Path(PS2_DIR) / 'FIELD' / 'MAP' / 'F068_001.MAP').is_file(), 'P4PC_PS2_FIELD_DIR not set')
class RealPs2(unittest.TestCase):
    def test_board_and_row(self):
        board = (Path(PS2_DIR) / 'FIELD' / 'MAP' / 'F068_001.MAP').read_bytes()
        m = json.loads(MAP.read_text(encoding='utf-8'))
        self.assertEqual(hashlib.sha256(board).hexdigest(), m['dream']['map']['sha256'])
        table = (Path(PS2_DIR) / 'FIELD' / 'TABLE' / 'DUNGEON.BIN').read_bytes()
        self.assertEqual(struct.unpack_from('<2H', table, 159 * 16), (68, 1))


if __name__ == '__main__':
    unittest.main()
