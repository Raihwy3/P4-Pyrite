#!/usr/bin/env python3
"""docs/golden_mode/specs/re/bf-field-golden-only-commands-table.md and golden-bf-field-only-commands-map.json: the ten Golden-only BF commands that Golden's
field.bf calls and the PS2 interpreter table lacks (4149, 4150, 4151, 4155, 4167, 4168 of the field bank; 141, 154, 155, 156 of the common bank; 12 call sites in
field.bf) as (1) an EXACT model of each handler over a small world (what the 2020 i386 build does, from the handler bodies and the sibling documents
bf-field-commands-i386.md / bf-first-dungeon-commands-i386.md), (2) the STAGE-A table entries (the same handlers specialised to the world the PS2 guest has:
no Golden field map, floor task, party-costume task, scheduler task or network task, no play-data snapshot), (3) the play-data block layout recovered from its
initialiser 0x72B6C0, and (4) a BF call-site scanner. Reads only committed documents; when P4PC_FIELD_BF names Golden's field.bf the scanner also runs on it."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-bf-field-only-commands-map.json'
DOC = RE_DIR / 'bf-field-golden-only-commands-table.md'

PLAY_DATA_SIZE = 0xA344
PLAY_DATA_BASE = 0x4DDC3B0
SNAPSHOT_BASE = 0x4DE66F8        # immediately after the live block (+0xA348)
# the pointers 0x72B6C0 publishes: global address -> address of the structure inside the block
PLAY_DATA_POINTERS = {
    0x4DF0A3C: 0x4DDC3B0, 0xD854B4: 0x4DDC3C0, 0xD854DC: 0x4DDC3F0, 0xDC54E8: 0x4DDD034, 0x4E1CE40: 0x4DDD55C, 0x4E1CE4C: 0x4DDD89C, 0xD85418: 0x4DDDC9C,
    0xDC6618: 0x4DDDCA8, 0xDC661C: 0x4DDDE20, 0xDC8DD4: 0x4DDDED0, 0xDC71F8: 0x4DDE8D0, 0xDC728C: 0x4DE18D0, 0xC522F0: 0x4DE18F0, 0xC522F4: 0x4DE19B8,
    0xDC7284: 0x4DE1B2C, 0x4E5DC78: 0x4DE5AD0, 0x4E0A838: 0x4DE5B50, 0x4E0A834: 0x4DE5C50}
LANGUAGE_WORD = 0x4DE66CC
OPS = ['PUSHI', 'PUSHF', 'PUSHIX', 'PUSHIF', 'PUSHREG', 'POPIX', 'POPFX', 'PROC', 'COMM', 'END', 'JUMP', 'CALL', 'RUN', 'GOTO', 'ADD', 'SUB', 'MUL', 'DIV', 'MINUS',
       'NOT', 'OR', 'AND', 'EQ', 'NEQ', 'S', 'L', 'SE', 'LE', 'IF', 'PUSHIS']
COMMANDS = {141: 'sdlScheduler start', 154: 'scene state enter', 155: 'scene state return', 156: 'ADN_SERVER_CASH request', 4149: 'play-data restore',
            4150: 'floor scan A', 4151: 'floor scan B', 4155: 'field task end flag', 4167: 'party costume talk start', 4168: 'party costume talk absent?'}
PARAMS = {141: 0, 154: 0, 155: 0, 156: 0, 4149: 0, 4150: 0, 4151: 0, 4155: 0, 4167: 4, 4168: 0}


class Refused(Exception):
    pass


# ---- BF scanner -------------------------------------------------------------------------

def bf_code(data):
    """The code section of a BF file: header table of five {type, width, count, offset} records at 32; type 2 = code, 4-byte words."""
    secs = {}
    for i in range(5):
        t, w, n, o = struct.unpack_from('<4I', data, 32 + i * 16)
        secs[t] = (w, n, o)
    if 2 not in secs:
        raise Refused('no code section')
    _, n, o = secs[2]
    return data[o:o + n * 4], n


def scan_calls(data, ids=COMMANDS):
    """[(word pc, command id, up to 6 immediate pushes before it)]: PUSHI/PUSHF take the next word, COMM is op 8 with the packed command id (group << 12 | index)."""
    code, n = bf_code(data)
    pc, hist, out = 0, [], []
    while pc < n:
        op, arg = struct.unpack_from('<Hh', code, pc * 4)
        if op in (0, 1):
            hist.append(struct.unpack_from('<i', code, pc * 4 + 4)[0])
            pc += 2
            continue
        if op == 29:
            hist.append(arg)
        if op == 8:
            if arg in ids:
                out.append((pc, arg, hist[-6:]))
            hist = []
        pc += 1
    return out


def make_bf(words):
    """A tiny BF file for tests: words = [(op, arg, payload or None)], section table with the code section only."""
    code = b''
    for op, arg, payload in words:
        code += struct.pack('<Hh', op, arg)
        if payload is not None:
            code += struct.pack('<i', payload)
    head = bytearray(32 + 5 * 16)
    for i in range(5):
        struct.pack_into('<4I', head, 32 + 16 * i, 0, 0, 0, 0)
    struct.pack_into('<4I', head, 32 + 16 * 2, 2, 4, len(code) // 4, len(head))
    return bytes(head) + code


# ---- exact models (the 2020 i386 handlers over a small world) ---------------------------------

class World:
    def __init__(self):
        self.live = bytearray(PLAY_DATA_SIZE)
        self.snapshot = bytearray(PLAY_DATA_SIZE)          # 0x4DE66F8 (written by 0x72D9E0: memcpy live -> snapshot)
        self.floor_alive = False                            # 0xDCABC0 is a live task
        self.floor_slots = [[None] * 16 for _ in range(24)]  # each None or dict(alive, b04, ba8)
        self.row_mask = [0] * 24                            # halfwords at [0x4E0A8B8]
        self.task_state_3ff = None                          # the task at [0x21EB4A28]: its state word, None = no task
        self.flag_ddbe48 = 0
        self.costume_task = None                            # dict(mode, d10, h14, h16) of 'party costume talk'
        self.sdl_scheduler = None                           # dict(bit0) of the 'sdlScheduler' task
        self.adn_task = None                                # dict(state2) of 'ADN_SERVER_CASH'
        self.adn_global = 0                                 # [0x4E5DC6C]
        self.entities = []                                  # field map entities: dict(ptr168, check) ; None = no field map
        self.mode = None
        self.result = None


def exact_4149(w):
    w.live[:] = w.snapshot
    return 1


def _scan(w, test):
    if not w.floor_alive:
        w.result = 0
        return 1
    for row in range(24):
        for slot in range(16):
            o = w.floor_slots[row][slot]
            if o and o['alive'] and test(o) and (w.row_mask[row] >> slot) & 1:
                w.result = 1
                return 1
    w.result = 0
    return 1


def exact_4150(w):
    return _scan(w, lambda o: o['ba8'] == 1)


def exact_4151(w):
    return _scan(w, lambda o: o['b04'] == 6)


def update_3ff(w):
    """0x6563F0, run by the engine: the cache behind 4155."""
    if w.task_state_3ff is not None:
        w.flag_ddbe48 = int(w.task_state_3ff == 0x3FF)


def exact_4155(w):
    w.result = int(w.flag_ddbe48 == 1)
    return 1


def exact_4167(w, i0, i1, i2, i3):
    if w.costume_task is not None:
        return 1
    mode = {m: m + 5 for m in range(7)}.get(i0)
    t = dict(mode=None if mode is None else mode, d10=0, h14=0, h16=0)
    if i1:
        t['d10'] = i1
    t['h14'], t['h16'] = i2 & 0xFFFF, i3 & 0xFFFF
    w.costume_task = t
    return 1


def exact_4168(w):
    return 1 if w.costume_task is None else 0


def exact_156(w):
    if w.adn_global and w.adn_task is not None:
        w.adn_task['state2'] = 0x16
    return 1


def exact_141(w):
    if w.entities is not None and any(e['ptr168'] and e['check'] == 0 for e in w.entities):
        return 0                                           # the gate yields; next frame again
    if w.sdl_scheduler is not None:
        w.sdl_scheduler['bit0'] = 1
    w.mode = (0, 2)
    return 1


SCENE_FLAG_PRESENT = 0x10


class PlayState:
    """The state 154/155 swap: item count bytes, equipment halfwords of party slots 1..10 except 5, the money-like dword, the 256 flags 0x200..0x2FF."""
    def __init__(self):
        self.items = bytearray(0xA00)
        self.equip = {s: (0, 0, 0, 0) for s in range(1, 11) if s != 5}
        self.money = 0
        self.flags = 0                                      # 256-bit mask as an int
        self.scene_present = False
        self.block = None                                   # staging block (None = zero block)

    def capture(self):
        return (bytes(self.items), dict(self.equip), self.money, self.flags)

    def apply(self, s):
        self.items = bytearray(s[0])
        self.equip = dict(s[1])
        self.money = s[2]
        self.flags = s[3]


def zero_state():
    return (bytes(0xA00), {s: (0, 0, 0, 0) for s in range(1, 11) if s != 5}, 0, 0)


DEFAULT_STATE = zero_state()          # the real default table (0x99D150) is not copied here; the model only needs 'some fixed default'


def exact_154(p):
    s = p.block if p.block is not None else zero_state()
    p.block = p.capture()
    p.apply(s if p.scene_present else DEFAULT_STATE)
    return 1


def exact_155(p):
    t = p.capture()
    p.apply(p.block if p.block is not None else zero_state())
    p.block = t
    p.scene_present = True
    return 1


# ---- stage-A table entries ----------------------------------------------------------------------
# The PS2 guest has none of the Golden objects the handlers look at, so each command takes its own "object absent" branch; 4149, 154 and 155 would otherwise
# need a Golden play-data domain and are labelled no-ops. (id, params, result or None, return)

STAGE_A = {
    141: dict(params=0, ret=1, result=None, note='gate passes (no field map); scheduler task absent; mode switch not modelled'),
    154: dict(params=0, ret=1, result=None, note='labelled deviation: no scene state swap'),
    155: dict(params=0, ret=1, result=None, note='labelled deviation: no scene state swap'),
    156: dict(params=0, ret=1, result=None, note='task absent: no-op'),
    4149: dict(params=0, ret=1, result=None, note='labelled deviation: no snapshot exists, nothing is restored'),
    4150: dict(params=0, ret=1, result=0, note='floor task gone'),
    4151: dict(params=0, ret=1, result=0, note='floor task gone'),
    4155: dict(params=0, ret=1, result=0, note='no task, flag never set'),
    4167: dict(params=4, ret=1, result=None, note='task not created (labelled deviation: no party costume talk)'),
    4168: dict(params=0, ret=1, result=None, note='task absent'),
}


def run_stage_a(cmd):
    """-> (params, return value, BF result or None)."""
    e = STAGE_A[cmd]
    return e['params'], e['ret'], e['result']


def specialisation_holds(cmd):
    """The stage-A entry equals the exact model run in the PS2 guest's world (empty), where the exact model is defined; 4149/154/155 are the labelled exceptions."""
    w = World()
    if cmd == 4150:
        r = exact_4150(w)
    elif cmd == 4151:
        r = exact_4151(w)
    elif cmd == 4155:
        r = exact_4155(w)
    elif cmd == 4167:
        r = exact_4167(w, 0, 0, 0, 0)
        return r == 1 and w.costume_task is not None          # the exact handler CREATES the task: stage A skips it on purpose
    elif cmd == 4168:
        r = exact_4168(w)
    elif cmd == 156:
        r = exact_156(w)
    elif cmd == 141:
        w.entities = None
        r = exact_141(w)
    else:
        raise Refused('labelled exception')
    e = STAGE_A[cmd]
    return r == e['ret'] and (w.result if e['result'] is not None else None) == e['result']


class Model(unittest.TestCase):
    def test_scanner(self):
        bf = make_bf([(29, 0, None), (29, 7, None), (8, 4149, None), (0, 0, 1234), (8, 5, None), (29, 1, None), (8, 4155, None), (8, 141, None), (9, 0, None)])
        self.assertEqual(scan_calls(bf), [(2, 4149, [0, 7]), (7, 4155, [1]), (8, 141, [])])
        with self.assertRaises(Refused):
            scan_calls(bytes(200))

    def test_4150_4151(self):
        w = World()
        self.assertEqual(exact_4150(w), 1)
        self.assertEqual(w.result, 0)                         # floor task gone
        w.floor_alive = True
        w.floor_slots[3][5] = dict(alive=True, b04=6, ba8=1)
        self.assertEqual(exact_4150(w), 1)
        self.assertEqual(w.result, 0)                         # bit not set in the row mask
        w.row_mask[3] = 1 << 5
        exact_4150(w)
        self.assertEqual(w.result, 1)
        w.floor_slots[3][5]['ba8'] = 0
        exact_4150(w)
        self.assertEqual(w.result, 0)
        exact_4151(w)
        self.assertEqual(w.result, 1)
        w.floor_slots[3][5]['alive'] = False
        exact_4151(w)
        self.assertEqual(w.result, 0)

    def test_4155_and_cache(self):
        w = World()
        exact_4155(w)
        self.assertEqual(w.result, 0)
        w.task_state_3ff = 0x3FF
        exact_4155(w)
        self.assertEqual(w.result, 0)                         # the cache is only refreshed by the engine pass
        update_3ff(w)
        exact_4155(w)
        self.assertEqual(w.result, 1)
        w.task_state_3ff = 5
        update_3ff(w)
        exact_4155(w)
        self.assertEqual(w.result, 0)

    def test_costume_pair(self):
        w = World()
        self.assertEqual(exact_4168(w), 1)
        exact_4167(w, 3, 0, 0x1234, 0x5678)
        self.assertEqual(w.costume_task, dict(mode=8, d10=0, h14=0x1234, h16=0x5678))
        self.assertEqual(exact_4168(w), 0)                    # yields while the task exists
        exact_4167(w, 6, 99, 1, 2)
        self.assertEqual(w.costume_task['mode'], 8)           # a second start does nothing
        w2 = World()
        exact_4167(w2, 9, 7, 0, 0)
        self.assertIsNone(w2.costume_task['mode'])            # mode outside 0..6: nothing stored
        self.assertEqual(w2.costume_task['d10'], 7)

    def test_156_and_141(self):
        w = World()
        self.assertEqual(exact_156(w), 1)
        w.adn_task = dict(state2=0)
        exact_156(w)
        self.assertEqual(w.adn_task['state2'], 0)             # global zero
        w.adn_global = 1
        exact_156(w)
        self.assertEqual(w.adn_task['state2'], 0x16)
        w = World()
        w.entities = [dict(ptr168=1, check=0)]
        self.assertEqual(exact_141(w), 0)
        self.assertIsNone(w.mode)
        w.entities = [dict(ptr168=1, check=1), dict(ptr168=0, check=0)]
        w.sdl_scheduler = dict(bit0=0)
        self.assertEqual(exact_141(w), 1)
        self.assertEqual((w.sdl_scheduler['bit0'], w.mode), (1, (0, 2)))

    def test_4149(self):
        w = World()
        w.snapshot[100] = 7
        w.live[100] = 1
        exact_4149(w)
        self.assertEqual(w.live, w.snapshot)

    def test_swap_pair(self):
        p = PlayState()
        p.items[5] = 9
        p.money = 1234
        p.flags = 1 << 7
        player = p.capture()
        exact_154(p)                                          # first entry: default state, player state staged
        self.assertEqual(p.capture(), DEFAULT_STATE)
        self.assertEqual(p.block, player)
        p.items[7] = 3                                        # play in the scene
        scene = p.capture()
        exact_155(p)                                          # back: the player's state, scene staged
        self.assertEqual(p.capture(), player)
        self.assertEqual(p.block, scene)
        self.assertTrue(p.scene_present)
        exact_154(p)                                          # scene present: the scene's state comes back
        self.assertEqual(p.capture(), scene)
        self.assertEqual(p.block, player)

    def test_stage_a_is_the_specialisation(self):
        for cmd in (141, 156, 4150, 4151, 4155, 4167, 4168):
            self.assertTrue(specialisation_holds(cmd), cmd)
        for cmd in (4149, 154, 155):
            with self.assertRaises(Refused):
                specialisation_holds(cmd)
        for cmd, e in STAGE_A.items():
            self.assertEqual(run_stage_a(cmd)[0], PARAMS[cmd])
            self.assertEqual(e['ret'], 1)                     # no stage-A entry yields: a yield without the object would hang the script

    def test_play_data_layout(self):
        offs = {g: a - PLAY_DATA_BASE for g, a in PLAY_DATA_POINTERS.items()}
        self.assertEqual(offs[0xD854DC], 0x40)
        self.assertEqual(offs[0xDC54E8], 0xC84)
        self.assertEqual(offs[0x4E1CE40], 0x11AC)
        self.assertEqual(offs[0x4E0A838], 0x97A0)
        self.assertEqual(offs[0x4E0A834], 0x98A0)
        self.assertEqual(SNAPSHOT_BASE - PLAY_DATA_BASE, PLAY_DATA_SIZE + 4)
        self.assertEqual(LANGUAGE_WORD - PLAY_DATA_BASE, 0xA31C)
        self.assertLess(LANGUAGE_WORD - PLAY_DATA_BASE, PLAY_DATA_SIZE)
        # the 154/155 staging block (0x29F dwords) fits before the end of the block
        self.assertLessEqual(offs[0x4E0A834] + 0x29F * 4, LANGUAGE_WORD - PLAY_DATA_BASE)


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_census(self):
        c = self.m['field_bf']
        self.assertEqual(len(c['calls']), 12)
        self.assertEqual(sorted(set(x['command'] for x in c['calls'])), sorted(COMMANDS))
        self.assertEqual(c['calls'][0], dict(pc=50, command=4149, pushes=[0]))
        self.assertEqual([x['command'] for x in c['calls']][:6], [4149, 4155, 4167, 4168, 4150, 4151])
        self.assertEqual(c['size'], 215762)
        self.assertEqual(c['total_calls'], 2168)
        for x in c['calls']:
            self.assertEqual(x['command'] >> 12, 1 if x['command'] >= 4096 else 0)

    def test_table(self):
        t = self.m['table']
        self.assertEqual(sorted(int(k) for k in t), sorted(COMMANDS))
        for k, e in t.items():
            self.assertEqual(e['params'], PARAMS[int(k)])
            self.assertEqual((e['stage_a']['params'], e['stage_a']['ret'], e['stage_a']['result']), (STAGE_A[int(k)]['params'], 1, STAGE_A[int(k)]['result']))

    def test_layout(self):
        L = self.m['play_data']
        self.assertEqual((L['base'], L['size'], L['snapshot']), (hex(PLAY_DATA_BASE), PLAY_DATA_SIZE, hex(SNAPSHOT_BASE)))
        self.assertEqual({int(k, 16): v for k, v in L['offsets'].items()}, {g: a - PLAY_DATA_BASE for g, a in PLAY_DATA_POINTERS.items()})

    def test_document(self):
        for needle in ('0x72B6C0', '0x72D9E0', '0x68C1D0', '0xA344', '0x4DDC3B0', '0x4DE66F8', '4149', '4150', '4151', '4155', '4167', '4168', '154', '155', '156', '141',
                       'golden_bf_field_only_test.py', '0x6563F0', '0xDDBE48', '6,656'):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_FIELD_BF'), 'owner file not named in the environment')
class RealFile(unittest.TestCase):
    def test_real(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        data = Path(os.environ['P4PC_FIELD_BF']).read_bytes()
        self.assertEqual(len(data), m['field_bf']['size'])
        calls = scan_calls(data)
        self.assertEqual([dict(pc=pc, command=c, pushes=p) for pc, c, p in calls], m['field_bf']['calls'])


if __name__ == '__main__':
    unittest.main()
