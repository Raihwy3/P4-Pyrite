#!/usr/bin/env python3
"""docs/golden_mode/specs/re/bf-scheduler-golden-only-commands-table.md and golden-bf-scheduler-commands-map.json: the Golden-only BF commands of the day
scheduler (150, 151, 164, 188), of dungeon.bf (4152, 4153, 4154, 4162, 4163, 12363) and of the PS2-named event scripts (132, 12355, 12360) as (1) exact
models of the 2020 i386 handlers over a small world, (2) the STAGE-A table entries (the same handlers in the world the PS2 guest has), (3) the difficulty
applier of command 151 (mode_init) over the mode table, and (4) a BF call-site scanner. Reads only committed documents; on the owner PC (the Steam install
present, and P4PC_SLUS naming the PS2 executable) it also scans the real scheduler files and checks the real mode table."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-bf-scheduler-commands-map.json'
DOC = RE_DIR / 'bf-scheduler-golden-only-commands-table.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))
SLUS = Path(os.environ['P4PC_SLUS']) if os.environ.get('P4PC_SLUS') else None

# commands already in the field.bf stage-A table (bf-field-golden-only-commands-table.md and golden_bf_field.c)
FIELD_TABLE = {141, 144, 145, 146, 147, 154, 155, 156, 4147, 4149, 4150, 4151, 4155, 4167, 4168, 16385, 16386, 16387}
STAGE_A_IDS = {150: 2, 151: 0, 164: 0, 188: 0, 132: 2, 4152: 0, 4153: 0, 4154: 0, 4162: 0, 4163: 1, 12355: 2, 12360: 1, 12363: 0}
PS2_GROUPS = (121, 51, 276, 61)


class Refused(Exception):
    pass


# ---- BF scanner -------------------------------------------------------------------------

def bf_code(data):
    secs = {}
    for i in range(5):
        t, w, n, o = struct.unpack_from('<4I', data, 32 + i * 16)
        secs[t] = (w, n, o)
    if 2 not in secs:
        raise Refused('no code section')
    _, n, o = secs[2]
    return data[o:o + n * 4], n


def scan_calls(data):
    """[(word pc, command id, immediate pushes before it)] for every COMM (op 8); PUSHI/PUSHF carry one payload word."""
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
            out.append((pc, arg & 0xFFFF, hist[-6:]))
            hist = []
        pc += 1
    return out, n


def make_bf(words):
    code = b''
    for op, arg, payload in words:
        code += struct.pack('<Hh', op, arg)
        if payload is not None:
            code += struct.pack('<i', payload)
    head = bytearray(32 + 5 * 16)
    struct.pack_into('<4I', head, 32 + 16 * 2, 2, 4, len(code) // 4, len(head))
    return bytes(head) + code


def implemented(command, ps2_present=None):
    if command in FIELD_TABLE or command in STAGE_A_IDS:
        return True
    if ps2_present is not None:
        return ps2_present(command)
    group, index = command >> 12, command & 0xFFF
    return group < 4 and index < PS2_GROUPS[group]


def missing_calls(data, ps2_present=None, stage_a=True):
    """Calls neither in the PS2 table nor in the field.bf stage-A table; with stage_a=True also not in this document's table."""
    calls, _ = scan_calls(data)
    return [(pc, cmd) for pc, cmd, _ in calls if not (cmd in FIELD_TABLE or (stage_a and cmd in STAGE_A_IDS)) and not (ps2_present(cmd) if ps2_present else
            (cmd >> 12) < 4 and (cmd & 0xFFF) < PS2_GROUPS[cmd >> 12])]


# ---- exact models (2020 i386 handlers over a small world) -------------------------------------

class World:
    def __init__(self):
        self.result = None             # ctx+0x110, type byte ctx+0x53 = 0 whenever written
        self.floor_alive = False       # [0xDCABC0]
        self.field_map = False         # [0xA08D9C]+8
        self.array = [0] * 10          # 0xDC6DE0
        self.flags = set()             # the global flag block
        self.difficulty = 0            # second bit area +0x1FC
        self.entry_table = None        # [0xDC6618]: list of 23 records [flags, id, a, b] (None = no play data)
        self.args_consumed = 0
        self.tasks = {}


def exact_4152_4153_4154_4162(w):
    """Floor task gone: result 0 (the four handlers share the prologue 'if (!floor task) { ctx[0x110] = 0; return 1 }'; 4154 tests the task first the same way)."""
    w.result = 0
    return 1


def exact_4163(w, key):
    return 1                           # no field map: the entity walk does not run; nothing written


def exact_12355(w, i0, i1):
    if 0 <= i0 < 10:                   # unsigned compare: a negative index is out of range
        w.array[i0] = i1 & 0xFFFFFFFF
    return 1


def exact_12360(w, i0):
    w.result = 0xFFFFFFFF if i0 >= 10 else w.array[i0] if i0 >= 0 else None   # None: the dword in front of the array (another variable of the build)
    return 1


def exact_12363(w):
    """0x54C830: ensure an entry with id 0x20 exists in the 23-record table (16 bytes each) and mark it (bit 2 set)."""
    if w.entry_table is None:
        return 1
    t = w.entry_table
    if any(r[1] == 0x20 for r in t):
        return 1
    saved = next((list(r) for r in t if r[1] == 0x1F), [0, 0, 0, 0])
    for r in t:
        if r[1] == 0x20:
            r[0] &= ~4
    slot = next((r for r in t if r[1] == 0), None)
    if slot is not None:
        slot[:] = saved
        slot[1] = 0x20
        slot[0] |= 4
    return 1


def exact_150(w, i0, i1):
    """0x76B0E0: no BF result; the effect is on the trophy block (absent in the guest)."""
    return 1


def exact_164_188(w):
    return 1                           # the fade tasks do not exist in the guest; see the doc


def exact_151(w, selection=2):
    """The result of the finished task: the stored difficulty selection; the applier runs on the chosen preset (apply_mode)."""
    w.result = selection
    return 1


def exact_132(w, i0, i1):
    return 1


# ---- stage-A entries --------------------------------------------------------------------------

def stage_a(command, w, *args):
    """The table entry: consume the arguments, optionally set the result, return 1; never yields."""
    w.args_consumed = STAGE_A_IDS[command]
    if command in (4152, 4153, 4154, 4162):
        w.result = 0
    elif command == 12355:
        return exact_12355(w, *args)
    elif command == 12360:
        w.result = 0xFFFFFFFF if args[0] >= 10 else w.array[args[0]] if args[0] >= 0 else 0
    return 1


# ---- the difficulty applier of command 151 (0x719780) -------------------------------------------

def parse_names(blob):
    """modeTable.bin: eight named tables; returns {name: payload offset} by scanning the NUL-terminated names (32-byte name slots, 4-byte aligned)."""
    names = {}
    for n in ('modeInitTitleName.dat', 'modeCustomTitleName.dat', 'modeListTable.dat', 'modePresetTable_SAFETY.dat', 'modePresetTable_EASY.dat',
              'modePresetTable_NORMAL.dat', 'modePresetTable_HARD.dat', 'modePresetTable_RISKY.dat'):
        i = blob.find(n.encode() + b'\0')
        if i < 0:
            raise Refused('table ' + n)
        names[n] = i
    return names


def preset_flags(blob, name):
    """The flag ids a preset sets: in the preset block (name slot, then the 64-byte body `24, 6, 0, 0, f0..f5`) the six column values; 0 = none."""
    names = parse_names(blob)
    i = names['modePresetTable_%s.dat' % name]
    # name slot = 32 bytes after the name start rounded: the body starts after 'name\0' padded to 4, then {0, 64} header words, then the body
    j = i + ((len(name) + len('modePresetTable_.dat') + 1 + 3) & ~3)
    hdr = struct.unpack_from('<2i', blob, j)
    if hdr[1] != 64:
        raise Refused('preset header')
    body = struct.unpack_from('<10i', blob, j + 8)
    return [x for x in body[4:10] if x]


def apply_mode(w, presets, selection):
    """0x719780: clear every column flag, set the chosen preset's flags, store selection + 1."""
    for f in presets['flags']:
        w.flags.discard(f)
    for f in presets['presets'][('SAFETY', 'EASY', 'NORMAL', 'HARD', 'RISKY')[selection]]:
        w.flags.add(f)
    w.difficulty = selection + 1


class BfSchedulerTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.map = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    # -- the committed numbers ---------------------------------------------------------------
    def test_census_numbers(self):
        c = self.map['census']
        self.assertEqual(c['ps2_named_missing_commands'], [132, 140, 150, 151, 164, 188, 4152, 4153, 4154, 4162, 4163, 4166, 12355, 12359, 12360, 12363, 12365])
        self.assertEqual((c['scripts_scanned'], c['scripts_ps2_named']), (1079, 621))
        for cmd in c['ps2_named_missing_commands']:
            self.assertIn(str(cmd), self.doc)

    def test_scheduler_table(self):
        s = self.map['scheduler']
        self.assertEqual(s['calls']['scheduler_04.bf'], 4613)
        self.assertEqual(s['missing']['scheduler_04.bf'], [[30473, 151], [30972, 150]])
        self.assertEqual(s['missing']['scheduler_02.bf'], [[32343, 188]])
        self.assertEqual(s['missing']['scheduler_03.bf'], [[1015, 164]])
        for month in ('01', '05', '06', '07', '08', '09', '10', '11', '12'):
            self.assertEqual(s['missing']['scheduler_%s.bf' % month], [])
        self.assertIn([31727, 141], s['stage_a_table_hits']['scheduler_02.bf'])
        self.assertEqual(sorted({c for v in s['stage_a_table_hits'].values() for _, c in v}), [141, 144, 145, 146, 147, 4147, 16385, 16386, 16387])

    def test_registry_arities_equal_the_stage_a_table(self):
        by_id = {r['id']: r for r in self.map['commands']}
        for cmd, arity in STAGE_A_IDS.items():
            self.assertEqual(by_id[cmd]['arity'], arity, cmd)
        self.assertEqual(self.map['stage_a'], {str(k): v for k, v in {
            150: [2, None], 151: [0, None], 164: [0, None], 188: [0, None], 132: [2, None], 4152: [0, 0], 4153: [0, 0], 4154: [0, 0], 4162: [0, 0],
            4163: [1, None], 12355: [2, None], 12360: [1, 'array'], 12363: [0, None]}.items()})
        self.assertIsNone(by_id[12365]['handler'])         # no 2020 handler: stays refused

    def test_golden_only_ids_are_outside_the_ps2_table(self):
        for cmd in STAGE_A_IDS:
            self.assertFalse((cmd >> 12) < 4 and (cmd & 0xFFF) < PS2_GROUPS[cmd >> 12], cmd)

    # -- scanner ------------------------------------------------------------------------------
    def test_scanner_on_a_synthetic_scheduler_proc(self):
        # PROC 89; PUSHIS 0; COMM 102; COMM 151; PUSHIS 0; COMM 112; ...; PUSHIS 0; PUSHIS 43; COMM 150
        words = [(7, 89, None), (29, 0, None), (8, 102, None), (8, 151, None), (29, 0, None), (8, 112, None), (29, 0, None), (29, 43, None), (8, 150, None), (9, 0, None)]
        data = make_bf(words)
        self.assertEqual(missing_calls(data, stage_a=False), [(3, 151), (8, 150)])
        self.assertEqual(missing_calls(data), [])
        calls, _ = scan_calls(data)
        self.assertEqual(calls[-1][2], [0, 43])            # the two immediate pushes of 150: i1 = 0, i0 = 43 (0x2B)
        # an immediate word that looks like a command is data
        self.assertEqual(missing_calls(make_bf([(0, 5, 0x6097), (8, 3, None)])), [])

    # -- exact models and the stage-A specialisation ----------------------------------------
    def test_floor_queries_absent_branch(self):
        for cmd in (4152, 4153, 4154, 4162):
            a, b = World(), World()
            self.assertEqual(exact_4152_4153_4154_4162(a), 1)
            self.assertEqual(stage_a(cmd, b), 1)
            self.assertEqual((a.result, b.result), (0, 0))
        a, b = World(), World()
        self.assertEqual(exact_4163(a, 0x1234), stage_a(4163, b, 0x1234))
        self.assertEqual((a.result, b.result), (None, None))

    def test_array_pair_is_exact(self):
        a, b = World(), World()
        for i0, i1 in ((0, 7), (9, 0xFFFFFFFF), (10, 5), (-1, 9), (3, 1 << 32 | 5)):
            exact_12355(a, i0, i1)
            stage_a(12355, b, i0, i1)
        self.assertEqual(a.array, b.array)
        self.assertEqual(a.array[0], 7)
        self.assertEqual(a.array[9], 0xFFFFFFFF)
        self.assertEqual(a.array[3], 5)
        for i0 in (0, 9, 10, 25):
            exact_12360(a, i0)
            stage_a(12360, b, i0)
            self.assertEqual(a.result, b.result)
        exact_12360(a, 10)
        self.assertEqual(a.result, 0xFFFFFFFF)
        exact_12360(a, -1)
        self.assertIsNone(a.result)                         # the build reads the dword in front of the array
        stage_a(12360, b, -1)
        self.assertEqual(b.result, 0)                       # labelled: the stage-A native array has nothing in front of it

    def test_12363_is_idempotent_and_absent_safe(self):
        w = World()
        self.assertEqual(exact_12363(w), 1)                 # no play data: nothing
        w.entry_table = [[0, 0x1F, 1, 2]] + [[0, 0, 0, 0] for _ in range(22)]
        exact_12363(w)
        self.assertEqual(sum(1 for r in w.entry_table if r[1] == 0x20), 1)
        snapshot = [list(r) for r in w.entry_table]
        exact_12363(w)
        self.assertEqual(w.entry_table, snapshot)
        self.assertEqual(next(r for r in w.entry_table if r[1] == 0x20)[0] & 4, 4)

    def test_pure_noops(self):
        for fn, args in ((exact_150, (43, 0)), (exact_164_188, ()), (exact_132, (3, 0))):
            w = World()
            self.assertEqual(fn(w, *args), 1)
            self.assertIsNone(w.result)
        for cmd in (150, 164, 188, 132):
            w = World()
            self.assertEqual(stage_a(cmd, w), 1)
            self.assertIsNone(w.result)
            self.assertEqual(w.args_consumed, STAGE_A_IDS[cmd])

    def test_mode_init_default_is_the_empty_state(self):
        presets = self.map['mode_presets']
        self.assertEqual(presets['default_selection'], 2)
        w = World()
        w.flags = {4100, 4103, 4105}                         # whatever an earlier selection left
        apply_mode(w, presets, presets['default_selection'])
        self.assertEqual(w.flags, set())                    # NORMAL sets nothing and clears every column flag
        self.assertEqual(w.difficulty, 3)
        w2 = World()
        apply_mode(w2, presets, 4)
        self.assertEqual(w2.flags, {4100, 4103, 4105, 4107, 4108})
        self.assertEqual(w2.difficulty, 5)
        # the stage-A entry on a fresh game (all flags clear) equals the applier's NORMAL result except for the difficulty word
        fresh = World()
        exact_151(fresh)
        self.assertEqual(fresh.flags, set())
        self.assertEqual(fresh.result, 2)
        self.assertTrue(all(4100 <= f <= 4109 for v in presets['presets'].values() for f in v))

    def test_trophy_switch_summary(self):
        t = self.map['trophy_switch']
        self.assertEqual(t['plain_plus_0x2e'] + len(t['counters']) + 1 + len(t['by_value']), t['cases'])
        self.assertEqual(t['plain'] + 1, t['plain_plus_0x2e'])

    def test_snapshot_trigger_addendum(self):
        s = self.map['snapshot_trigger']
        self.assertEqual((s['copy_site'], s['modes'], s['state_dword_values']), (0x643C24, [0x1E, 0x1F], [1, 2]))
        for needle in ('0x643C24', '0x1E', '0x1F', '0x21EB4A28', '4149', 'retry'):
            self.assertIn(needle, self.doc)

    def test_doc_mentions_every_entry(self):
        for cmd in STAGE_A_IDS:
            self.assertIn(str(cmd), self.doc)
        for needle in ('mode_init', '0x71DEB0', '0x76B0E0', '0x4F4630', '0x4F90D0', 'scheduler_04', '30473', '30972', '12365'):
            self.assertIn(needle, self.doc)

    # -- real files (owner PC only) ----------------------------------------------------------
    def _real(self):
        if not STEAM.joinpath('data.cpk').exists() or SLUS is None or not SLUS.exists():
            self.skipTest('no Steam install / PS2 executable on this machine')
        sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
        import census_scripts
        import formats
        groups = census_scripts.elf_groups(str(SLUS))

        def present(a):
            g, i = a >> 12, a & 0xFFF
            return a >= 0 and g < 4 and i < len(groups[g]) and bool(groups[g][i])
        return formats, present

    def test_real_scheduler_files(self):
        formats, present = self._real()
        files = {}
        with open(STEAM / 'data.cpk', 'rb') as f:
            r = formats.file_reader(f)
            for p, off, st, ex in formats.cpk_entries(r):
                if p.lower().startswith('scheduler/') and p.lower().endswith('.bf'):
                    d = r(off, st)
                    files[p.lower().split('/')[-1]] = formats.crilayla(d) if st != ex else d
        self.assertEqual(len(files), 12)
        s = self.map['scheduler']
        for name, data in files.items():
            calls, _ = scan_calls(data)
            self.assertEqual(len(calls), s['calls'][name], name)
            miss = [[pc, cmd] for pc, cmd in missing_calls(data, present, stage_a=False)]
            self.assertEqual(miss, s['missing'][name], name)
            self.assertEqual([[pc, cmd] for pc, cmd, _ in calls if cmd in FIELD_TABLE and not present(cmd)], s['stage_a_table_hits'].get(name, []), name)
            for pc, cmd in miss:
                self.assertIn(cmd, STAGE_A_IDS)
        # the two April calls have the shapes the document reads
        calls = {pc: (cmd, h) for pc, cmd, h in scan_calls(files['scheduler_04.bf'])[0]}
        self.assertEqual(calls[30972], (150, [0, 43]))

    def test_real_mode_table(self):
        formats, present = self._real()
        presets = self.map['mode_presets']
        with open(STEAM / 'data.cpk', 'rb') as f:
            r = formats.file_reader(f)
            arc = None
            for p, off, st, ex in formats.cpk_entries(r):
                if p.lower() == 'init_free.bin':
                    d = r(off, st)
                    d = formats.crilayla(d) if st != ex else d
                    ver, entries = formats.pak_entries(d)
                    for nm, o, s in entries:
                        if nm.lower() == 'title/mode_custom.arc':
                            arc = d[o:o + s]
        self.assertIsNotNone(arc)
        ver, members = formats.pak_entries(arc)
        self.assertEqual([m[0] for m in members], presets['arc_members'])
        blob = next(arc[o:o + s] for n, o, s in members if n == 'modeTable.bin')
        self.assertEqual(sorted(parse_names(blob)), sorted(presets['table_names']))
        for name, flags in presets['presets'].items():
            self.assertEqual(sorted(set(preset_flags(blob, name)) & set(presets['flags'])), sorted(flags), name)


if __name__ == '__main__':
    unittest.main()
