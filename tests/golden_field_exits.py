#!/usr/bin/env python3
"""Reference model: the exits of a field - which procedure each field event table entry runs and which fields / screens that procedure (and what it calls) can lead to.

docs/golden_mode/specs/re/field-exits-and-town-routes-golden-vs-ps2.md and golden-field-exits-map.json explain the rules.  Pure functions over bytes.  No game data in this file."""
import golden_bf_proc_index as P
import golden_dungeon_entries as D
import golden_first_days_calendar as F

CMD_CALL_FIELD = 48          # COMM 48 (major, minor, entrance, 0): change to the field (the scheduler's jump, the same handler 0x176450)
CMD_CALL_EVENT = 50          # COMM 50 (event, part, 0)
CMD_CALL_LMAP = 59           # CALL_LMAP: the town map screen (the destination is chosen on the map, not by the script)
CMD_CALL_TV = 60             # CALL_TV


def _layout(data):
    table = P.proc_table(data)
    order = sorted(range(len(table)), key=lambda k: table[k][1])
    n_words = P.sections(data)[P.SECTION_CODE][1]
    end = {}
    for pos, k in enumerate(order):
        end[k] = table[order[pos + 1]][1] if pos + 1 < len(order) else n_words
    calls = {}
    for pc, op, a in P.calls(data):
        for k in order:
            if table[k][1] <= pc < end[k]:
                calls.setdefault(k, []).append(a)
                break
    return table, end, calls


def reach(data, entry):
    """dict(fields = sorted (major, minor, entrance) of every COMM 48 with literal arguments, lmap, tv, event) over the CALL / RUN closure of procedure `entry`."""
    table, end, calls = _layout(data)
    fields, flags, seen, stack = set(), set(), set(), [entry]
    while stack:
        k = stack.pop()
        if k in seen or not 0 <= k < len(table):
            continue
        seen.add(k)
        for cmd, args in F.commands(data, table[k][1], end[k]):
            if cmd == CMD_CALL_FIELD and args:
                fields.add(tuple(args[:3]))
            elif cmd == CMD_CALL_LMAP:
                flags.add('lmap')
            elif cmd == CMD_CALL_TV:
                flags.add('tv')
            elif cmd == CMD_CALL_EVENT:
                flags.add('event')
        stack.extend(calls.get(k, []))
    return dict(fields=sorted(fields), lmap='lmap' in flags, tv='tv' in flags, event='event' in flags)


def exits(table_bytes, script_bytes):
    """[(entry index, panel, procedure name or None, reach dict or None)] of a field's event table read against the script of the SAME pack."""
    names = P.proc_names(script_bytes)
    out = []
    for i, e in enumerate(D.event_table(table_bytes)):
        proc = e[3]
        if 0 <= proc < len(names):
            out.append((i, e[2], names[proc], reach(script_bytes, proc)))
        else:
            out.append((i, e[2], None, None))
    return out
