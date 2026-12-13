#!/usr/bin/env python3
"""Reference model: the event PM1 / PM2 / PM3 record containers and the 60-byte code-4 timeline records.

docs/golden_mode/specs/re/event-pm2-pm3-records-golden-vs-ps2.md and golden-event-pm-records-map.json explain the rules.  Pure functions over bytes.  No game data in this file."""
import struct

RECORD_TABLE = 0x20
SCENE_CODE = 4
SCENE_RECORD = 60

# PM2 record codes a file can carry (the binder 0x28FC40 asserts on any other code) and the codes that occur in the PS2 and Golden data.
PM2_CODES = (0, 1, 4, 5, 13, 14, 15, 16, 17, 18, 19, 20, 21, 24, 25, 26)
PM2_CODES_IN_DATA = (0, 4, 21, 26)
PM3_CODES = (4,)
PM1_CODES = (1, 2, 3, 6, 7, 8, 9, 10, 11, 12, 22, 23, 27)

# the event dispatch table at 0x63C420 of the PS2 executable (type -> handler address; 0 = no handler)
HANDLER_TABLE = 0x63C420
HANDLER_ENTRIES = 0x3A
HANDLERS = {0x01: 0x288170, 0x04: 0x2894B0, 0x05: 0x289FB0, 0x06: 0x28A7C0, 0x07: 0x28A560, 0x0A: 0x28A850, 0x13: 0x28A3B0, 0x1C: 0x28A6A0, 0x21: 0x288AF0, 0x24: 0x28A8E0,
            0x25: 0x2891D0, 0x2F: 0x288F20, 0x30: 0x288170, 0x31: 0x2890B0, 0x32: 0x28A2A0, 0x33: 0x289780, 0x34: 0x2898B0, 0x35: 0x289B10, 0x36: 0x28A100, 0x37: 0x289C90,
            0x38: 0x289D70, 0x39: 0x289EC0}
# types the scene builder (mtMiscBuildScene 0x296850) turns into nodes; every type in the data is one of them
BUILDER_TYPES = (0x01, 0x04, 0x05, 0x06, 0x07, 0x0A, 0x13, 0x1C, 0x21, 0x22, 0x24, 0x25, 0x26, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39)
PM2_TYPES_IN_DATA = (0x01, 0x04, 0x06, 0x07, 0x0A, 0x1C, 0x21, 0x22, 0x25, 0x26, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39)
PM3_TYPES_IN_DATA = (0x05, 0x13)


def records(data):
    """(magic, variant word, [(code, size, count, offset)]) of a PM1 / PM2 / PM3 file; ValueError for a file that is not one."""
    if len(data) < RECORD_TABLE or data[8:12] not in (b'PMD1', b'PMD2', b'PMD3'):
        raise ValueError('not a PM file')
    n, variant = struct.unpack_from('<II', data, 0x10)
    if RECORD_TABLE + 16 * n > len(data):
        raise ValueError('record table beyond the file')
    return bytes(data[8:12]), variant, [struct.unpack_from('<4I', data, RECORD_TABLE + 16 * i) for i in range(n)]


def scene_records(data):
    """The 60-byte code-4 records of a PM2 / PM3 file as dicts (header variant 12 layout)."""
    magic, variant, recs = records(data)
    out = []
    for code, size, count, off in recs:
        if code != SCENE_CODE:
            continue
        if size != SCENE_RECORD:
            raise ValueError('code 4 with size %d' % size)
        for i in range(count):
            b = off + i * SCENE_RECORD
            typ, rid, w04 = struct.unpack_from('<3H', data, b)
            group, = struct.unpack_from('<H', data, b + 8)
            path, = struct.unpack_from('<h', data, b + 0x0A)
            pos = struct.unpack_from('<4h', data, b + 0x0C)
            out.append(dict(type=typ, id=rid, u04=w04, group=group, path=path, position=pos, subkind=data[b + 0x14], payload=struct.unpack_from('<7i', data, b + 0x18)))
    return out


def type_counts(data):
    c = {}
    for r in scene_records(data):
        c[r['type']] = c.get(r['type'], 0) + 1
    return c


def is_built(type_):
    return type_ in BUILDER_TYPES


def has_handler(type_):
    return type_ in HANDLERS


def build_pm(magic, entries, variant=12):
    """A synthetic PM file: entries = [(code, size, [element bytes...])]."""
    head = bytearray(RECORD_TABLE)
    head[8:12] = magic
    struct.pack_into('<II', head, 0x10, len(entries), variant)
    off = RECORD_TABLE + 16 * len(entries)
    table, body = bytearray(), bytearray()
    for code, size, elems in entries:
        table += struct.pack('<4I', code, size, len(elems), off + len(body))
        for e in elems:
            if len(e) != size:
                raise ValueError('element size')
            body += e
    return bytes(head) + bytes(table) + bytes(body)


def scene_record(typ, rid, subkind=0, position=(0, 0, 0, 0), group=0, path=0, payload=()):
    b = bytearray(SCENE_RECORD)
    struct.pack_into('<3H', b, 0, typ, rid, 0)
    struct.pack_into('<Hh', b, 8, group, path)
    struct.pack_into('<4h', b, 0x0C, *position)
    b[0x14] = subkind
    for i, v in enumerate(payload):
        struct.pack_into('<i', b, 0x18 + 4 * i, v)
    return bytes(b)
