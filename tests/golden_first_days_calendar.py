#!/usr/bin/env python3
"""Reference model: the day scheduler of the first days (SCHEDULER_04.BF, April): which events and field jumps each day slot starts.

docs/golden_mode/specs/re/first-days-calendar-golden.md and golden-first-days-calendar-map.json explain the rules.  Pure functions over the script bytes.  No game data in this file."""
import re
import struct

import golden_bf_proc_index as P

OP_PUSHI, OP_PUSHF, OP_PUSHREG, OP_COMM, OP_PUSHIS = 0, 1, 4, 8, 29
CMD_EVENT_START = 50       # 3 arguments: i0 = event number, i1 = part (the file E<n>_<part>), i2 = 0 (PS2 handler 0x1765C0, posts message 10)
CMD_FIELD_JUMP = 48        # 4 arguments: i0 = field major, i1 = minor, i2 = entrance, i3 = 0 (PS2 handler 0x176450, posts message 9)
ARGS = {CMD_EVENT_START: 3, CMD_FIELD_JUMP: 4}
SLOT = re.compile(r'^sdl(\d\d)_(\d\d)_(AM|PM)_([A-D])$')


def commands(data, start, end):
    """[(command, [i0, i1, ...] or None for a non-literal)] of the procedure words start .. end: a COMM takes its arguments from the pushes before it, the LAST pushed value is i0."""
    width, count, offset = P.sections(data)[P.SECTION_CODE]
    pc, stack, out = start, [], []
    while pc < end:
        op, arg = struct.unpack_from('<Hh', data, offset + 4 * pc)
        if op in (OP_PUSHI, OP_PUSHF):
            stack.append(struct.unpack_from('<i' if op == OP_PUSHI else '<f', data, offset + 4 * pc + 4)[0])
            pc += 2
            continue
        if op == OP_PUSHIS:
            stack.append(arg)
        elif op == OP_PUSHREG:
            stack.append(None)
        elif op == OP_COMM:
            n = ARGS.get(arg & 0xFFFF, 0)
            args = list(reversed(stack[-n:])) if n else []
            out.append((arg & 0xFFFF, args if None not in args and len(args) == n else None))
            stack = []
        pc += 1
    return out


def slots(data):
    """{'sdlMM_DD_AM_A': {'events': [(number, part)], 'jumps': [(major, minor, entrance)]}} of every day slot procedure of a scheduler file."""
    table = sorted(P.proc_table(data), key=lambda t: t[1])
    n_words = P.sections(data)[P.SECTION_CODE][1]
    out = {}
    for i, (name, pc) in enumerate(table):
        if not SLOT.match(name):
            continue
        end = table[i + 1][1] if i + 1 < len(table) else n_words
        ev, fj = [], []
        for cmd, args in commands(data, pc, end):
            if cmd == CMD_EVENT_START and args:
                ev.append((args[0], args[1]))
            elif cmd == CMD_FIELD_JUMP and args:
                fj.append((args[0], args[1], args[2]))
        out[name] = dict(events=ev, jumps=fj)
    return out


def event_files(number, part):
    """The names the PS2 event player asks for event (number, part): (PM directory, base, script name)."""
    base = 'E%03d_%03d' % (number, part)
    return 'EVENT/E%03d' % (number // 10 * 10), base, 'EVENT_DATA/SCRIPT/%sA.BF' % base
