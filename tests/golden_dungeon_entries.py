#!/usr/bin/env python3
"""Reference model: how the PS2 engine enters a BF script by procedure index (DUNGEON.BF constants 0..6, the data-driven field event table), the closure of a procedure over CALL / RUN and the
commands it reaches, and the field-transition (TRAEST) effect task.

docs/golden_mode/specs/re/dungeon-floor-entries-golden-vs-ps2.md and golden-dungeon-entries-map.json explain the rules.  Pure functions over bytes.  No game data in this file."""
import struct

import golden_bf_proc_index as P
import golden_first_days_calendar as F

# ---- the engine's constant entries into field/script/dungeon.bf (the step task's script buffer) --------------------------------------------------------------------------
# index -> (call site function, PS2 name, Golden name)
DUNGEON_ENTRIES = {
    0: ('FldStepAreaTriggerRun 0x171280', 'dng_upstair', 'dng_go_stair'),
    1: ('FldStepAreaAltTriggerRun 0x1714B0', 'dng_downstair', 'dng_back_stair'),
    2: ('FldEvent_RunTriggerHold 0x171C60', 'dng_tbox', 'dng_tbox'),
    3: ('FldEvent_RunTriggerAndReset 0x171A80', 'dng_door', 'dng_door'),
    4: (None, 'dng_decease_2', 'dng_decease_2'),
    5: ('FldCampTriggerRun 0x170BC0', 'dng_escape', 'dng_escape'),
    6: ('FldEvent_FieldToBattle 0x172E00', 'dng_afterBattle', 'dng_afterBattle'),
}

# BF command id ranges the PS2 interpreter has (the four tables of 121 / 51 / 276 / 61 entries: ids 0.., 0x1000.., 0x2000.., 0x3000..)
PS2_COMMAND_RANGES = ((0, 121), (4096, 4147), (8192, 8192 + 276), (12288, 12288 + 61))


def ps2_has(command):
    return any(a <= command < b for a, b in PS2_COMMAND_RANGES)


def closure(data, entry):
    """(sorted procedure indices reached from `entry` over CALL / RUN, {command id: count} of every COMM inside them)."""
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
    seen, stack, comms = set(), [entry], {}
    while stack:
        k = stack.pop()
        if k in seen or not 0 <= k < len(table):
            continue
        seen.add(k)
        for cmd, _args in F.commands(data, table[k][1], end[k]):
            comms[cmd] = comms.get(cmd, 0) + 1
        stack.extend(calls.get(k, []))
    return sorted(seen), comms


def non_ps2(commands):
    return sorted(c for c in commands if not ps2_has(c))


# ---- the field event table (hNNN_MMM.bin member of a field pack): 44-byte entries ----------------------------------------------------------------------------------------
EVENT_ENTRY = 44


def event_table(data):
    """[(kind, type, panel, procedure index, flag ids)] of a field event table; the index addresses the field script fNNN.bf of the SAME pack."""
    out = []
    for i in range(len(data) // EVENT_ENTRY):
        e = data[i * EVENT_ENTRY:(i + 1) * EVENT_ENTRY]
        flags = struct.unpack_from('<3i', e, 0)
        panel, = struct.unpack_from('<H', e, 0xE)
        proc, = struct.unpack_from('<i', e, 0x10)
        out.append((e[0xC], e[0xD], panel, proc, flags))
    return out


def entry_name(entry, proc_names):
    proc = entry[3]
    return proc_names[proc] if 0 <= proc < len(proc_names) else None


# ---- TRAEST: the field transition effect ------------------------------------------------------------------------------------------------------------------------------
TRAEST_FILE = 'field/TRAEST.EPL'
TRAEST_FRAMES = {0: 83, 1: 50}      # FldRc_CreateTransitionTask 0x14EC50 variant -> duration handed to the effect child (0x53, 0x32)
TRAEST_BF_COMMAND = 4136            # FLD_EFFECT_TRAESTO_START: the only call site creates variant 1
TRAEST_CALL_SITES = {1: 'K_Cmd_FLD_EFFECT_TRAESTO_START 0x1786F0'}


def traest_frames(variant):
    return TRAEST_FRAMES.get(variant)
