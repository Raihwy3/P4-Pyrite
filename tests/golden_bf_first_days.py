#!/usr/bin/env python3
"""Reference for docs/golden_mode/specs/re/bf-first-days-golden-only-commands.md: which Golden-only BF commands the scripts of the first days (the field scripts of the fields 1..12,
the dungeon scripts, the first event scripts) still call after the stage-A table of bf-scheduler-golden-only-commands-table.md, and the stage-A answer proposed for each.

Pure functions over script bytes. The 'known' table is a literal copy of the command ids the stage-A table answered when this document was written (so that later additions to that table do
not change the census): the PS2 table (common 0..120, field 4096 + 0..50, battle AI 8192 + 0..275, event 12288 + 0..60), the field.bf table and the scheduler table.
"""
import struct

PS2_GROUPS = (121, 51, 276, 61)
FIELD_TABLE = frozenset({141, 144, 145, 146, 147, 154, 155, 156, 4147, 4149, 4150, 4151, 4155, 4167, 4168, 16385, 16386, 16387})
SCHEDULER_TABLE = frozenset({150, 151, 164, 188, 132, 4152, 4153, 4154, 4162, 4163, 12355, 12360, 12363})
KNOWN = FIELD_TABLE | SCHEDULER_TABLE

# command -> (argument count, shape, result, absent-world answer). args / shape / feature from the 2020 handler catalogue (bf-handler-catalogue-i386.md, bf-field-commands-i386.md); the
# result column says what the scripts do with the result; 'answer' is the stage-A entry (consume the arguments, give the result).
ANSWERS = {
    125: dict(args=0, bank='common', shape='spawn-or-wait', feature='cmp_calendar', result=None, answer='consume 0, return 1 (the calendar view is not shown)'),
    126: dict(args=0, bank='common', shape='wait-by-name', feature='fcl_trade', result=None, answer='return 1 (no task named fcl_trade exists: the wrapper returns 1 when the task is gone)'),
    127: dict(args=0, bank='common', shape='wait-by-name', feature='fcl_costume', result=None, answer='return 1 (no task named fcl_costume)'),
    128: dict(args=1, bank='common', shape='spawn-or-wait', feature='fcl_book_store', result=None, answer='consume 1, return 1 (the book store is not shown)'),
    130: dict(args=0, bank='common', shape='spawn-or-wait', feature='cmp_book', result=None, answer='consume 0, return 1 (the book view is not shown)'),
    138: dict(args=0, bank='common', shape='direct', feature='costume state of the current actor (table at 0xD854E4 + 0x44 * costume, 8-entry list)', result=0,
              answer='result 2 (the handler gives 2 when the actor is not in its list; the scripts test 0, then 1, else the default branch)'),
    140: dict(args=2, bank='common', shape='direct, multi-frame', feature='unit action (bf-quiz-channel-and-unentered-commands.md)', result=None, answer='consume 2, return 1 (that document; already specified)'),
    176: dict(args=0, bank='common', shape='direct', feature='bit 2 of the dword at +0x3C of the block referenced by 0x4DDC32C', result=1, answer='result 0 (the block is absent)'),
    189: dict(args=0, bank='common', shape='no handler in the 2020 build (id newer than it)', feature='album (procedure album_read_event of f007.bf)', result=None, answer='OPEN: consume 0, return 1 if the script must run; the pinned 2023 body is not in the repository'),
    190: dict(args=0, bank='common', shape='no handler in the 2020 build', feature='album (same procedure)', result=None, answer='OPEN: as 189'),
    191: dict(args=2, bank='common', shape='no handler in the 2020 build', feature='album (procedure album_read_bgm_play)', result=None, answer='OPEN: consume 2, return 1 (args pushed 9, 31 before the call)'),
    4156: dict(args=0, bank='field', shape='direct', feature='resets the party animation records of 27 entities', result=None, answer='consume 0, return 1'),
    4158: dict(args=0, bank='field', shape='task start', feature='room/party selection task ("RoomRack Setting")', result=None, answer='consume 0, return 1 (the selection is not started)'),
    4159: dict(args=0, bank='field', shape='wait-by-name', feature='"RoomRack Setting"', result=None, answer='return 1 (no such task)'),
    4160: dict(args=2, bank='field', shape='direct', feature='turn an entity towards (mode 0) or away from (mode 1) the player; the pair 4160/4161 is the most used field command', result=None,
              answer='consume 2, return 1 (no turn is started)'),
    4161: dict(args=1, bank='field', shape='wait', feature='waits until the turn started by 4160 has finished (yields while the controller state is 5 or 6)', result=None, answer='consume 1, return 1'),
    4164: dict(args=2, bank='field', shape='direct', feature='sets a flag dword in the private block of the entity controller owner task', result=None, answer='consume 2, return 1'),
    4165: dict(args=1, bank='field', shape='direct', feature='picks an animation/action for an entity (36-byte rows at 0x21EB4A40)', result=None, answer='consume 1, return 1'),
    4175: dict(args=0, bank='field', shape='direct', feature='a dword of the structure referenced by the task object at 0xDCABB0', result=1, answer='result 0 (the object is absent: documented 0)'),
    12356: dict(args=1, bank='event', shape='spawn-or-wait', feature='evtEvent / evtEdit', result=None, answer='consume 1, return 1 (the stage-A owner already answers it with the no-task branch)'),
    12357: dict(args=4, bank='event', shape='spawn-or-wait', feature='cmmShowSequence', result=None, answer='consume 4, return 1 (the stage-A owner already answers it with the no-task branch)'),
    12364: dict(args=3, bank='event', shape='no handler in the 2020 build', feature='unknown (f007.bf; called as 12364(0, 2, 0), the result is ANDed / compared with 0)', result=1,
               answer='OPEN: consume 3, result 0 (both script uses assume a flag result; the value that keeps the early branch is not known)'),
}


def bf_code(data):
    secs = {}
    for i in range(5):
        t, w, n, o = struct.unpack_from('<4I', data, 32 + i * 16)
        secs[t] = (w, n, o)
    _, n, o = secs[2]
    return data[o:o + n * 4], n


def scan_calls(data):
    """[(word pc, command id, next op is PUSHREG)] for every COMM (op 8)."""
    code, n = bf_code(data)
    pc, out = 0, []
    while pc < n:
        op, arg = struct.unpack_from('<Hh', code, pc * 4)
        if op in (0, 1):
            pc += 2
            continue
        if op == 8:
            nxt = pc + 1
            nop = struct.unpack_from('<H', code, nxt * 4)[0] if nxt < n else None
            out.append((pc, arg & 0xFFFF, nop == 4))
        pc += 1
    return out


def ps2_has(command):
    group, index = command >> 12, command & 0xFFF
    return group < 4 and index < PS2_GROUPS[group]


def missing(data):
    """Calls that neither the PS2 table nor the stage-A tables at the time of writing answer: [(pc, command, result_read)]."""
    return [(pc, c, r) for pc, c, r in scan_calls(data) if c not in KNOWN and not ps2_has(c)]


def census(scripts):
    """{name: bytes} -> {command: dict(calls, result_read_sites, scripts={name: calls})}"""
    out = {}
    for name, data in scripts.items():
        for pc, c, r in missing(data):
            e = out.setdefault(c, dict(calls=0, result_read_sites=0, scripts={}))
            e['calls'] += 1
            e['result_read_sites'] += 1 if r else 0
            e['scripts'][name] = e['scripts'].get(name, 0) + 1
    return out
