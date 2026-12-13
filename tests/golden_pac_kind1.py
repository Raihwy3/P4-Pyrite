#!/usr/bin/env python3
"""Reference model: the PS2 kind-1 archive read by H_Cdvd_GetArchiveEntry (0x455EA0) and the re-wrapping of a Golden model PAC (PAK v2 {SE, AMD}) into it ({AMD, SE}).

docs/golden_mode/specs/re/dream-door-and-game-over-golden-vs-ps2.md section 9 explains why.  Pure functions over bytes.  No game data in this file."""
import struct

ENTRY_HEADER = 0x100       # per member: the name in the first 0xFC bytes, the u32 size at +0xFC
ALIGN = 0x40


def archive_entry(data, index):
    """H_Cdvd_GetArchiveEntry: (offset of the member data, size) of member `index`, walking the headers exactly as the PS2 does (size read as s32, data rounded up to 0x40 with the C division)."""
    pos = 0
    for _ in range(index):
        size, = struct.unpack_from('<i', data, pos + 0xFC)
        pos += ENTRY_HEADER + _c_div(size + 0x3F, 64) * 64
    size, = struct.unpack_from('<i', data, pos + 0xFC)
    return pos + ENTRY_HEADER, size


def _c_div(a, b):
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b > 0) else -q


def kind1(members):
    """[(name, bytes)] -> the kind-1 archive: a 0x100-byte header (name, size) and the data padded with zeros to a multiple of 0x40 per member."""
    out = bytearray()
    for name, body in members:
        header = bytearray(ENTRY_HEADER)
        raw = name.encode('latin1')[:0xFB]
        header[:len(raw)] = raw
        struct.pack_into('<I', header, 0xFC, len(body))
        out += header + body + bytes((-len(body)) % ALIGN)
    return bytes(out)


def rewrap_pac(pak_members):
    """The members of a Golden model PAC as [(name, bytes)] (the `.AMD` member and the `.se` member, in any order) -> the PS2 model PAC: entry 0 = the AMD, entry 1 = the SE
    (an empty member when the PAC has none)."""
    amd = [m for m in pak_members if m[0].lower().endswith('.amd')]
    se = [m for m in pak_members if m[0].lower().endswith('.se')]
    if len(amd) != 1 or len(se) > 1:
        raise ValueError('a model PAC holds one AMD and at most one SE')
    se_name = se[0][0] if se else amd[0][0].rsplit('.', 1)[0] + '.se'
    return kind1([amd[0], (se_name, se[0][1] if se else b'')])
