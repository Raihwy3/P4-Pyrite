#!/usr/bin/env python3
"""Reference model: the procedure table of a BF script (FLW0) and whether a Golden script keeps the procedure INDICES of its PS2 twin.

docs/golden_mode/specs/re/bf-proc-index-golden-vs-ps2.md and golden-bf-proc-index-map.json explain the rules.  No game data in this file."""
import struct

SECTION_PROCS = 0
SECTION_CODE = 2
PROC_NAME_BYTES = 24


def sections(data):
    if len(data) < 32 + 5 * 16 or data[8:12] != b'FLW0':
        raise ValueError('not a BF script')
    out = {}
    for i in range(5):
        kind, width, count, offset = struct.unpack_from('<4I', data, 32 + 16 * i)
        out[kind] = (width, count, offset)
    return out


def proc_table(data):
    """[(name, word pc)] in TABLE order (the order a CALL / RUN operand and the engine's by-index entry use)."""
    width, count, offset = sections(data)[SECTION_PROCS]
    out = []
    for k in range(count):
        base = offset + k * width
        out.append((data[base:base + PROC_NAME_BYTES].split(bytes((0,)))[0].decode('latin1'), struct.unpack_from('<I', data, base + PROC_NAME_BYTES)[0]))
    return out


def proc_names(data):
    return [n for n, _ in proc_table(data)]


def classify(ps2, golden):
    """identical | golden-appends | diverge (neither list is a prefix of the other) | ps2-longer"""
    if ps2 == golden:
        return 'identical'
    if golden[:len(ps2)] == ps2:
        return 'golden-appends'
    if ps2[:len(golden)] == golden:
        return 'ps2-longer'
    return 'diverge'


def first_difference(ps2, golden):
    for i, (a, b) in enumerate(zip(ps2, golden)):
        if a != b:
            return i
    return None


def index_map(ps2, golden):
    """PS2 index -> Golden index of the procedure of the same name (None when Golden has none)."""
    pos = {n: i for i, n in enumerate(golden)}
    return [pos.get(n) for n in ps2]


def moved(ps2, golden):
    """PS2 indices whose same-name Golden procedure sits at another index (or is missing)."""
    return [i for i, j in enumerate(index_map(ps2, golden)) if j != i]


def build_bf(names, code_words=4):
    """A minimal synthetic BF (for tests): header, five section descriptors, a procedure table with 32-byte entries and a code section of NOP-like words."""
    count = len(names)
    table = b''.join(n.encode('latin1').ljust(PROC_NAME_BYTES, bytes((0,))) + struct.pack('<II', 0, 0) for n in names)
    head = bytearray(32 + 5 * 16)
    head[8:12] = b'FLW0'
    off = len(head)
    desc = {SECTION_PROCS: (32, count, off), SECTION_CODE: (4, code_words, off + len(table))}
    for i, k in enumerate((0, 1, 2, 3, 4)):
        w, n, o = desc.get(k, (0, 0, 0))
        struct.pack_into('<4I', head, 32 + 16 * i, k, w, n, o)
    return bytes(head) + table + bytes(code_words * 4)


# ---- the adapter a mismatch needs: Golden's script in the PS2's procedure order -------------------------------------------

OP_PUSHI = 0
OP_PUSHF = 1
OP_CALL = 11
OP_RUN = 12


def calls(data):
    """[(word pc, op, operand)] of every CALL and RUN (the operands that index the procedure table)."""
    width, count, offset = sections(data)[SECTION_CODE]
    out, pc = [], 0
    while pc < count:
        op, arg = struct.unpack_from('<Hh', data, offset + 4 * pc)
        if op in (OP_PUSHI, OP_PUSHF):
            pc += 2
            continue
        if op in (OP_CALL, OP_RUN):
            out.append((pc, op, arg))
        pc += 1
    return out


def smallest_proc(data):
    """Name of the procedure with the shortest body (the stub a missing PS2 index points at: it only returns)."""
    table = sorted(proc_table(data), key=lambda t: t[1])
    n_words = sections(data)[SECTION_CODE][1]
    best = None
    for i, (name, pc) in enumerate(table):
        end = table[i + 1][1] if i + 1 < len(table) else n_words
        if best is None or end - pc < best[0]:
            best = (end - pc, name)
    return best[1]


def reorder(data, ps2_names, aliases=None, stub=None):
    """Golden script bytes with its procedure table in the PS2's order, so that an engine entry by INDEX reaches the procedure the PS2 expects there.

    Table index i (< len(ps2_names)) holds the Golden procedure named ps2_names[i] (or aliases[ps2_names[i]]); a name Golden lacks gets a table entry named like the PS2's that points at the body of
    `stub` (default: the shortest procedure); the Golden procedures the PS2 has no name for follow, in Golden's order.  Every CALL / RUN operand is renumbered so each call reaches the same procedure
    as before.  The table grows by the number of stubs: the sections behind it (and the header's +4 word) move by that many 32-byte entries.  Returns (new bytes, new names, names that got a stub).
    RUN operands are renumbered with CALL (the same table index; unverified for RUN: see the document)."""
    aliases = aliases or {}
    secs = sections(data)
    width, count, offset = secs[SECTION_PROCS]
    names = proc_names(data)
    entries = [data[offset + k * width:offset + (k + 1) * width] for k in range(count)]
    wanted = [aliases.get(n, n) for n in ps2_names]
    stub = stub or smallest_proc(data)
    stub_pc = proc_table(data)[names.index(stub)][1]
    new_entries, new_names, stubbed, new_index = [], [], [], {}
    for pname, gname in zip(ps2_names, wanted):
        if gname in names:
            old = names.index(gname)
            new_index[old] = len(new_entries)
            new_entries.append(entries[old])
            new_names.append(gname)
        else:
            e = bytearray(entries[names.index(stub)])
            e[:PROC_NAME_BYTES] = pname.encode('latin1').ljust(PROC_NAME_BYTES, bytes((0,)))[:PROC_NAME_BYTES]
            struct.pack_into('<I', e, PROC_NAME_BYTES, stub_pc)
            new_entries.append(bytes(e))
            new_names.append(pname)
            stubbed.append(pname)
    for old, n in enumerate(names):
        if old not in new_index:
            new_index[old] = len(new_entries)
            new_entries.append(entries[old])
            new_names.append(n)
    shift = (len(new_entries) - count) * width
    body = bytearray(data)
    head = bytearray(data[:offset])
    tail = bytearray(data[offset + count * width:])
    # descriptors: the table's count, the offsets of the sections behind it; the header word at +4 is an offset behind the table (end of the code/text part): moved as well
    for i in range(5):
        kind, w, n, o = struct.unpack_from('<4I', head, 32 + 16 * i)
        if kind == SECTION_PROCS:
            n = len(new_entries)
        elif o > offset:
            o += shift
        struct.pack_into('<4I', head, 32 + 16 * i, kind, w, n, o)
    word4 = struct.unpack_from('<I', head, 4)[0]
    if word4 > offset:
        struct.pack_into('<I', head, 4, word4 + shift)
    out = bytearray(head) + b''.join(new_entries) + tail
    cwidth, ccount, coffset = sections(bytes(out))[SECTION_CODE]
    for pc, op, arg in calls(data):
        if 0 <= arg < count:
            struct.pack_into('<h', out, coffset + 4 * pc + 2, new_index[arg])
    return bytes(out), new_names, stubbed
