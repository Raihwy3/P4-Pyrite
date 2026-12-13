#!/usr/bin/env python3
"""Reference model: how a dungeon door is found and opened (the PS2 interaction scan), where the first dream door of the fog dream is, which BF procedure it runs,
the party-wipe procedure of field.bf and the time slot step rule.

docs/golden_mode/specs/re/dream-door-and-game-over-golden-vs-ps2.md and golden-dream-door-map.json explain the rules.  Pure functions over bytes and numbers.  No game data in this file."""
import math
import struct

import golden_bf_proc_index as P
import golden_dungeon_entries as D
import golden_dungeon_floors as G
import golden_first_days_calendar as F

# ---- FldEvent_ScanNearbyEntries 0x171610 (acquire handler 6 of the 11-entry trigger table at 0x5F17D0; run handler 0x171A80 starts dungeon.bf procedure 3) ----
CELL = 1200.0
HALF_CELL = 600.0
SCAN_DISTANCE = 250.0        # K_FldEvent_ArePosWithinDist (0x14C4C0): the 3-D length of (player - object) is < 250
SCAN_FOV = 120.0             # K_FldEvent_IsPosWithinFov (0x14BFF0): the cone angle; the function halves it
PAD_CROSS = 0x40             # D_008C024E & 0x40
UNK28_VISIBLE = 2            # resource word +0x28, bit 1: the resource is drawn / scanned
USERDATA_DOOR = 'per4DungeonDoor'
USERDATA_COLLIS = 'per4DungeonDoorCollis'
TILE2_OFFSET = 0x5F          # frame state: grid at +0x54, 0x100 per row, 0x10 per cell; the second tile byte is cell +0xB


def cell_of(x, z):
    """The grid cell a world position falls in (the C code truncates the quotient toward zero): (column, row)."""
    return int((x + HALF_CELL) / CELL), int((z + HALF_CELL) / CELL)


def tile2_state(tile2):
    """The door state encoded in the second tile byte: the low nibble = the cell has a door slot, the high nibble = it has been opened (FldEvent_StepGridCell)."""
    if not tile2 & 0xF:
        return 'none'
    return 'open' if tile2 & 0xF0 else 'closed'


def open_tile2(tile2):
    """FldEvent_StepGridCell 0x174C20: byte |= (byte << 4) & 0xF0."""
    return (tile2 | ((tile2 << 4) & 0xF0)) & 0xFF


def scan_accepts(visible, userdata, tile2, distance):
    """The per-object tests of one pass of the scan, without the cone test: the resource is visible (+0x28 bit 1), its clump carries the user data, its cell is a closed door
    cell (low nibble set, high nibble clear) and the object is nearer than 250. `userdata` is the set of user data names the clump (or, in Golden, the native door object) answers."""
    return bool(visible & UNK28_VISIBLE) and USERDATA_DOOR in userdata and tile2_state(tile2) == 'closed' and distance < SCAN_DISTANCE


def collis_accepts(visible, userdata, tile2, distance):
    """The same tests of the second pass, for the hit object (per4DungeonDoorCollis); a miss there is the assertion k_fldEvent.c 0x2F3."""
    return bool(visible & UNK28_VISIBLE) and USERDATA_COLLIS in userdata and tile2_state(tile2) == 'closed' and distance < SCAN_DISTANCE


def distance3(a, b):
    return math.sqrt(sum((a[i] - b[i]) ** 2 for i in range(3)))


def part_point(inst, local):
    """World position of a point given in the local space of a part instance (an instances() row of golden_dungeon_floors.Board): the instance rotation about +Y, then the position."""
    rows, pos = G.part_matrix(inst)
    return G.apply_rows(rows, pos, local)


def cell_record(cells, col, row):
    """The 16 bytes of cell (col, row) of the 0x1800-byte cell array of a MAP file (24 rows x 16 columns x 16 bytes)."""
    o = row * 0x100 + col * 0x10
    return cells[o:o + 16]


def map_cells(map_bytes):
    """FIELD/MAP/F06n_00m.MAP: u32 header (room << 16 | field number), then the 0x1800-byte cell array."""
    return map_bytes[4:4 + 0x1800]


def tile2_of(cells, col, row):
    return cell_record(cells, col, row)[0xB]


# ---- the time slot step (calendarStepTimeSlot 0x120F70) ----
SLOT_NAMES = ('AM_A', 'AM_B', 'PM_A', 'PM_B', 'PM_C', 'PM_D')


def next_time_slot(slot, day_has_entry):
    """(day advance 0/1, next slot): slot 5 (PM_D) -> next day, slot 0; a day without a calendar entry: +1; a day with entries: AM_A -> PM_B, PM_B -> PM_D, else +1."""
    if slot == 5:
        return 1, 0
    if not day_has_entry:
        return 0, slot + 1
    if slot == 0:
        return 0, 3
    if slot == 3:
        return 0, 5
    return 0, slot + 1


# ---- BF readers ----
def procedure_index(data, name):
    for k, (n, _pc) in enumerate(P.proc_table(data)):
        if n == name:
            return k
    return None


def closure_by_name(data, name):
    """(procedure names reached, {command: count}) over CALL / RUN from the named procedure."""
    k = procedure_index(data, name)
    procs, comms = D.closure(data, k)
    table = P.proc_table(data)
    return [table[i][0] for i in procs], comms


def literal_commands(data, name):
    """[(command, args or None)] of the named procedure's own words (no closure)."""
    table = sorted(P.proc_table(data), key=lambda t: t[1])
    n_words = P.sections(data)[P.SECTION_CODE][1]
    for i, (n, pc) in enumerate(table):
        if n == name:
            end = table[i + 1][1] if i + 1 < len(table) else n_words
            return F.commands(data, pc, end)
    return None
