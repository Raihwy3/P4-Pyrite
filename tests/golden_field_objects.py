#!/usr/bin/env python3
"""Reference converter: Golden field-object metadata (bones named P3FieldPos_*) -> the PS2 field-object entry view.

Spec: docs/golden_mode/specs/re/field-object-metadata-golden-vs-ps2.md. Pure functions over bytes (no file access).

Golden keeps NO per3FieldObject* user data. Its model loader (2020 i386 FUN_0084f1d0, called by the model finaliser FUN_00828ea0 which stores the
result at model+0xDF8) builds a table of 112-byte records from the BONE NAMES of the field model fNNN_MMM.AMD: every bone whose name starts with
'P3FieldPos' is one placed object, the name encodes Resid/Type/Id/Anim/flags, the bone's local translation and rotation give the placement.
"""
import math
import struct

REC_SIZE = 0x70

# ----------------------------------------------------------------------------- name decoder (FUN_0084f1d0, byte offsets of the bone name)

TYPE_MODEL, TYPE_EFFECT_PS2, TYPE_FOBJ = 0, 1, 2   # PS2 Type values (FldResource_RequestEntryLoads 0x151710): RMD model, EPL effect, grmd fobj
# Golden record type byte (record +4) by the letter at name[14]; see p3_parse_name
FLAG_BIT0, FLAG_BIT1 = 0x1, 0x2          # door / door_atari (hit) roles from the '_door' suffix
FLAGS_NO_SUFFIX = 0x19700                # when any of these is set the generic suffix parse is skipped (types s, c(not cr), sp, w, cr+st, cr+ed)


def _digit_sum(b, i, n):
    """The decompiled 'x*10+y' arithmetic over raw bytes (no digit validation: -0x210 / -0x14d0 fold the ASCII bias)."""
    v = 0
    for k in range(n):
        v = v * 10 + b[i + k]
    return v - 48 * int('1' * n)


def p3_parse_name(name):
    """Bone name (str or bytes, without the NUL) -> dict(resid, type, id, anim, flags, player) or None when the record loop skips it.

    Pass 1 of the loader counts names starting with the ten characters 'P3FieldPos'; pass 2 fills a record only when name[10] == '_' and
    name[13] == '_'. Bytes beyond the end of the name read as 0 (the loader reads a stack copy of the NUL-terminated name).
    Record fields not set by the loader (id of types c/s, anim of sp) are uninitialised heap in the original: reported as 0 here.
    """
    b = name.encode('latin1') if isinstance(name, str) else bytes(name)
    b = b.split(b'\0')[0] + b'\0' * 48
    if b[0:10] != b'P3FieldPos' or b[10:11] != b'_' or b[13:14] != b'_':
        return None
    ch = lambda i: chr(b[i])
    rec = dict(resid=_digit_sum(b, 11, 2), type=0, id=0, anim=0, flags=0, player=0)
    t = ch(14)
    fl = 0
    if t == 'f':
        rec['type'] = 0
    elif t == 'g':
        rec['type'] = 2
    elif t == 's':
        if ch(15) == 'p':
            rec['type'] = 5
            fl |= 0x400
            rec['id'] = _digit_sum(b, 16, 3) & 0xFFFF
            rec['resid'] += 200
        else:
            rec['type'] = 3
            fl |= 0x100
    elif t == 'c':
        if ch(15) == 'r':
            rec['id'] = _digit_sum(b, 16, 3) & 0xFFFF
            rec['resid'] += 200
            if ch(19) == '_':
                if ch(20) == 's':
                    if ch(21) == 't':
                        fl |= 0x8000
                        rec['type'] = 10
                        if ch(22) == 'n' and ch(23) == 'o':
                            fl |= 0x20000
                elif ch(20) == 'e':
                    if ch(21) == 'd':
                        fl |= 0x10000
                        rec['type'] = 0xB
                elif ch(20) == 'n' and ch(21) == 'o':
                    fl |= 0x20000
                    rec['type'] = 0xC
        else:
            rec['type'] = 4
            fl |= 0x200
            rec['resid'] += 200
    elif t == 'e':
        if ch(15) == 'l':
            if ch(16) == '1':
                rec['type'] = 8
                fl |= 0x40
            elif ch(16) == '2':
                rec['type'] = 8
                fl |= 0x2000
        else:
            rec['type'] = 6
            fl |= 0x800
    elif t == 'w':
        rec['type'] = 7
        fl |= 0x1000
    elif t == 'b':
        rec['type'] = 9
        fl |= 0x4000
    elif t == 'h':
        rec['type'] = 0xD
        fl |= 0x40000
    elif t == 't':
        rec['type'] = 0xE
        fl |= 0x80000
    elif t == 'r':
        rec['type'] = 0xF
        fl |= 0x100000
    if fl & FLAGS_NO_SUFFIX == 0:
        rec['id'] = _digit_sum(b, 16, 3) & 0xFFFF
        rec['anim'] = 0
        rbit = lambda i: 1 << (((b[i] - 0x30) + 1) & 0x1F)
        if ch(19) == '_':
            c20 = ch(20)
            if c20 == 'o':
                if ch(21) == 'n':
                    rec['anim'] = 1
                    if ch(22) == '_':
                        c23 = ch(23)
                        if c23 == 'd':
                            if ch(24) == 'o':
                                if ch(25) == 'o':
                                    if ch(26) == 'r':
                                        fl |= FLAG_BIT0
                                        if b[27:33] == b'_atari':
                                            fl = (fl & ~FLAG_BIT0) | FLAG_BIT1
                                elif ch(25) == 'b' and ch(26) == 'j':
                                    fl |= 0x200000
                        elif c23 == 'r':
                            fl |= rbit(24)
                        elif c23 == 'p' and ch(24) == 'l':
                            rec['player'] = ((b[25] - 0x30) * 10 - 0x30 + b[26]) & 0xFF
                            fl |= 0x80
                            if ch(27) == '_' and ch(28) == 'r':
                                fl |= rbit(29)
            elif c20 == 'e':
                if ch(21) == 'l':
                    fl |= 0x40
            elif c20 == 'd':
                if ch(21) == 'o':
                    if ch(22) == 'o':
                        if ch(23) == 'r':
                            fl |= FLAG_BIT0
                            if b[24:30] == b'_atari':
                                fl = (fl & ~FLAG_BIT0) | FLAG_BIT1
                    elif ch(22) == 'b' and ch(23) == 'j':
                        fl |= 0x200000
            elif c20 == 'p':
                if ch(21) == 'l':
                    rec['player'] = ((b[22] - 0x30) * 10 - 0x30 + b[23]) & 0xFF
                    fl |= 0x80
                    if ch(24) == '_' and ch(25) == 'r':
                        fl |= rbit(26)
            elif c20 == 'r':
                fl |= rbit(21)
    rec['flags'] = fl & 0xFFFFFFFF
    return rec


# ----------------------------------------------------------------------------- AMD / GMO bone reader (only what the object table needs)

def amd_members(d):
    """CHNK archive: 'CHNK', u32 count, then name[16], u32 tag, u32 length, payload. Returns [(name, payload)]."""
    n, o, out = struct.unpack_from('<I', d, 4)[0], 8, []
    for _ in range(n):
        name = d[o:o + 16].split(b'\0')[0].decode('latin1')
        _, ln = struct.unpack_from('<II', d, o + 16)
        out.append((name, d[o + 24:o + 24 + ln]))
        o += 24 + ln
    return out


def gmo_bones(gmo):
    """GMO file ('OMG.00.1PSP', root block at +16) -> list of dict(index, name, parent_ref, t, e, s) for every type-4 (bone) block in file order.

    Block header: u16 type, u16 H (end of name), u32 S (size), u32 C (children start), u32 A; children from C to S. Commands (type & 0x8000):
    u16 type, u16 0, u32 size, payload at +8. Bone commands: 8041 parent ref, 8048 translation f32 x3, 8049 Euler f32 x3 (radians), 804C scale f32 x3.
    """
    if gmo[:11] != b'OMG.00.1PSP':
        raise ValueError('not a GMO')
    bones = []

    def walk(o, end):
        while o + 8 <= end:
            t, = struct.unpack_from('<H', gmo, o)
            if t & 0x8000:
                sz, = struct.unpack_from('<I', gmo, o + 4)
                if sz < 8:
                    return
                o += sz
                continue
            h, s, c, _a = struct.unpack_from('<HIII', gmo, o + 2)
            if s < 16:
                return
            if t == 4:
                b = dict(index=len(bones), name=gmo[o + 16:o + h].split(b'\0')[0].decode('latin1'), parent_ref=None, t=(0.0, 0.0, 0.0), e=(0.0, 0.0, 0.0), s=(1.0, 1.0, 1.0))
                bones.append(b)
                p = o + c
                while p + 8 <= o + s:
                    ct, = struct.unpack_from('<H', gmo, p)
                    if not ct & 0x8000:
                        break
                    csz, = struct.unpack_from('<I', gmo, p + 4)
                    if csz < 8:
                        break
                    if ct == 0x8041:
                        b['parent_ref'] = struct.unpack_from('<I', gmo, p + 8)[0]
                    elif ct == 0x8048:
                        b['t'] = struct.unpack_from('<3f', gmo, p + 8)
                    elif ct == 0x8049:
                        b['e'] = struct.unpack_from('<3f', gmo, p + 8)
                    elif ct == 0x804C:
                        b['s'] = struct.unpack_from('<3f', gmo, p + 8)
                    p += csz
            else:
                walk(o + c, o + s)
            o += s

    root_size, = struct.unpack_from('<I', gmo, 16 + 4)
    walk(16 + 0x10, 16 + root_size)      # the root (type 2) block's children start 0x10 after its start; the root size bounds the walk
    return bones


# ----------------------------------------------------------------------------- placement

def _rx(a):
    c, s = math.cos(a), math.sin(a)
    return [[1, 0, 0], [0, c, -s], [0, s, c]]


def _ry(a):
    c, s = math.cos(a), math.sin(a)
    return [[c, 0, s], [0, 1, 0], [-s, 0, c]]


def _rz(a):
    c, s = math.cos(a), math.sin(a)
    return [[c, -s, 0], [s, c, 0], [0, 0, 1]]


def _mm(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]


def ps2_pose(t, e):
    """P3FieldPos bone local translation t=(x,y,z) and Euler e=(ex,ey,ez) radians -> (rows, pos): the PS2 RwFrame view of the object.

    pos = (x, -y, -z): the loader FUN_0084F1D0 writes exactly this (record +0x40..+0x48) and it equals the PS2 frame position (measured on 480 objects).
    rows = [right, up, at] (RwMatrix row order) = Rx(ex) . Rz(ez) . Ry(ey) with column-convention elementary rotations. Measured against the PS2 frames:
    all 88 objects whose Euler is a pure Y rotation, a (+-pi, 0, +-pi) pair or zero match (tolerance 0.02); a general three-axis Euler order is NOT
    separable from this data (no type-0 object uses one), so treat any other Euler as unverified.
    """
    m = _mm(_mm(_rx(e[0]), _rz(e[2])), _ry(e[1]))
    return m, (t[0], -t[1], -t[2])


def object_records(amd):
    """Golden field model fNNN_MMM.AMD bytes -> [dict(resid, type, id, anim, flags, player, bone, t, e, rows, pos)] in loader order (bone index order)."""
    gmo = next(p for n, p in amd_members(amd) if n == 'MODEL_DATA')
    out = []
    for b in gmo_bones(gmo):
        r = p3_parse_name(b['name'])
        if r is None:
            continue
        r['bone'] = b['index']
        r['t'], r['e'] = tuple(b['t']), tuple(b['e'])
        r['rows'], r['pos'] = ps2_pose(b['t'], b['e'])
        out.append(r)
    return out


def pack_record(r):
    """The loader's 112-byte record (FUN_0084F1D0 layout; the Steam accessors read exactly these fields): +0 u16 resid, +2 u16 bone index, +4 u8 type,
    +6 u16 id, +8 u32 anim, +0x10 three rows of the 3x3 (each row padded with 0.0 to 4 floats), +0x40 translation (x, -y, -z) and 1.0, +0x5C u8 player,
    +0x60 u32 flags. Unwritten bytes are zero (the original leaves heap garbage there; no accessor reads them)."""
    b = bytearray(REC_SIZE)
    struct.pack_into('<HHBxHxxI', b, 0, r['resid'] & 0xFFFF, r['bone'] & 0xFFFF, r['type'] & 0xFF, r['id'] & 0xFFFF, r['anim'])
    for i in range(3):
        struct.pack_into('<4f', b, 0x10 + 0x10 * i, *r['rows'][i], 0.0)
    struct.pack_into('<4f', b, 0x40, *r['pos'], 1.0)
    b[0x5C] = r['player'] & 0xFF
    struct.pack_into('<I', b, 0x60, r['flags'])
    return bytes(b)


# ----------------------------------------------------------------------------- Golden record -> PS2 entry (FldResource_RequestEntryLoads 0x151710 view)

def ps2_entry(r):
    """What the PS2 entry table (FldResource +0x11C count, entries of 0x18 at +0x120: u16 type, u16 flags, u16 resid, RwFrame*, model, effect) holds for a
    Golden record, or None when the PS2 loader would not create an entry.

    The PS2 loader skips any frame whose per3FieldObjectId is 0 (the frame stays an anchor for FldResource_FindFrameForId / script-created models)
    and asserts Resid != 0. Golden types: 0 ('f') = model m<major>_<id> -> PS2 type 0; 2 ('g') = grmd fobj<id> -> PS2 type 2; every other Golden type
    (3 s, 4 c, 5 sp, 6 e, 7 w, 8 el, 9 b, 10..12 cr, 13 h, 14 t, 15 r) loads Golden-only assets (object.arc members, effects, markers): no PS2 entry
    (the PS2 type 1 = EPL effect has no Golden name letter at all).
    flags: PS2 +0x122 bit 1 (2) = Collis: Golden flags bit 1 (door_atari) or bit 21 (dobj); bit 0 (1) = 'static, layer weight 0' for type 0 = NOT Golden
    'on' (anim): the 134 matched objects that have either value agree in 117 + 17 cases only as the INVERSE for 87 %, see the spec.
    """
    if r['type'] not in (0, 2) or r['id'] == 0 or r['resid'] == 0:
        return None
    flags = 0
    if r['flags'] & (FLAG_BIT1 | 0x200000):
        flags |= 2
    if r['type'] == 0 and r['anim'] != 1:
        flags |= 1
    return dict(type=r['type'], flags=flags, resid=r['resid'], id=r['id'])


# ----------------------------------------------------------------------------- model archive of a field's objects (FUN_0067FA80 / FUN_00660670)

# FUN_00660670 (applied by the loader to (major, minor) before the archive name is built): inside the winter date window these field ids are renamed to
# the base field. Field ids 1_002, 6_018..20, 7_004, 8_012..14, 9_005, 10_005/6, 13_009, 17_005/6 are the winter variants (the PS2 resolver
# FUN_00660860 maps the other way); they have no *_rmd.arc of their own.
WINTER_BASE = {(1, 2): (1, 1), (6, 0x12): (6, 0xF), (6, 0x13): (6, 0xE), (6, 0x14): (6, 9), (7, 4): (7, 1), (8, 0xC): (8, 1), (8, 0xD): (8, 2),
               (8, 0xE): (8, 9), (9, 5): (9, 1), (10, 5): (10, 1), (10, 6): (10, 2), (13, 9): (13, 8), (17, 5): (17, 1), (17, 6): (17, 3)}


def rmd_arc_for(major, minor):
    """Object model archive of a field id: field/pack/f<MMM>_<mmm>_rmd.arc. Dungeon floors (Golden files f040..f049_*; runtime majors 60..69) share
    f04N_000_rmd.arc; winter variants use their base field's archive."""
    if 60 <= major < 70:
        major, minor = major - 20, 0
    elif 40 <= major < 50:
        minor = 0
    else:
        major, minor = WINTER_BASE.get((major, minor), (major, minor))
    return 'field/pack/f%03d_%03d_rmd.arc' % (major, minor)


def object_model_member(field_model_name, obj_id):
    """Member name inside the archive: m<major>_<id>.AMD where major is the number in the field MODEL's file name (fNNN_MMM.AMD), not the runtime id."""
    return 'm%03d_%03d.AMD' % (int(field_model_name[1:4]), obj_id)


# ----------------------------------------------------------------------------- movie numbers (MOVIE_PLAY, Common command 0x64)

PS2_MOVIE_ROWS = {0: 'P3CTOP'}
PS2_MOVIE_ROWS.update({n: 'P4CT%03d' % n for n in range(1, 13)})
PS2_MOVIE_ROWS.update({n - 1: 'P4CT%03d' % n for n in range(14, 21)})          # rows 13..19 = P4CT014..020 (no P4CT013 on the disc)
PS2_MOVIE_ROWS.update({20: 'P4CTOP1', 21: 'P4CTOP2', 22: 'P4SR'})


def movie_number_to_name(n):
    """MOVIE_PLAY(n) argument -> movie name, by NUMBER (both games' scripts pass the P4CTnnn number: PS2 scripts use 1..12 and 14..20, Golden scripts 0..20,
    31..40 and 44). 13 has no PS2 file (Golden ships a 1-frame placeholder); 0 is not a movie."""
    if n == 13 or n <= 0:
        return None
    return 'P4CT%03d' % n


def ps2_table_row_for_number(n):
    """PS2 movie table row (0x30-byte rows at 0x5BC170, name at +0x16) holding movie number n, or None."""
    name = movie_number_to_name(n)
    for row, nm in PS2_MOVIE_ROWS.items():
        if nm == name:
            return row
    return None


# ----------------------------------------------------------------------------- event voice partitions Golden lacks

VOICE_PARTITIONS_ABSENT_IN_GOLDEN = {
    'V095001': 'E095_001 has no Golden PM1/PM2/PM3 and no script: the event is removed; never requested',
    'V095002': 'E095_002 removed (as above)',
    'V095003': 'E095_003 removed (as above)',
    'V220001': 'E220_001 exists in Golden (432-byte PM1); the PS2 partition has ONE member: serve a one-member silent partition',
    'V451001': 'no PS2 PM for E451_001 either; Golden numbers its banks V451500/V451501 (119/78 waves) against the PS2 526 members: unrelated content',
    'V452001': 'no PS2 PM for E452_001 either; Golden V452500 has 45 waves against the PS2 1142 members: unrelated content',
}



# ----------------------------------------------------------------------------- PS2 side: per3FieldObject* user data of a P01 .rws (reference reader used for the measurements)

def _rw_chunks(d, o, end):
    while o + 12 <= end:
        t, s, _v = struct.unpack_from('<III', d, o)
        yield t, o, s
        o += 12 + s


def _user_data(body):
    """RenderWare user-data plugin (0x11F) body -> {array name: [values]} (type 1 int, 2 float, 3 string)."""
    n, o, out = struct.unpack_from('<I', body, 0)[0], 4, {}
    for _ in range(n):
        nl, = struct.unpack_from('<I', body, o)
        o += 4
        name = body[o:o + nl].split(b'\0')[0].decode('latin1')
        o += nl
        ty, cnt = struct.unpack_from('<II', body, o)
        o += 8
        vals = []
        for _ in range(cnt):
            if ty in (1, 2):
                vals.append(struct.unpack_from('<i' if ty == 1 else '<f', body, o)[0])
                o += 4
            elif ty == 3:
                ln, = struct.unpack_from('<I', body, o)
                o += 4
                vals.append(body[o:o + ln].split(b'\0')[0].decode('latin1'))
                o += ln
            else:
                raise ValueError('user data type %d' % ty)
        out[name] = vals
    return out


def ps2_rws_objects(rws):
    """P01 member fNNN_MMM.rws (RenderWare 3.7 stream, top-level 0x10 clumps) -> [dict(clump, frame, Type, Id, Anim, Collis, Resid, pos, rows, parent)] for every
    frame carrying the five per3FieldObject* int arrays, in clump/frame order (the order FldResource_RequestEntryLoads walks them). pos/rows are the LOCAL
    frame values (RwFrame: 3x3 rows right/up/at, position, parent index)."""
    out = []
    ci = 0
    for t, o, s in _rw_chunks(rws, 0, len(rws)):
        if t != 0x10:
            continue
        for t2, o2, s2 in _rw_chunks(rws, o + 12, o + 12 + s):
            if t2 != 0x0E:
                continue
            ch = list(_rw_chunks(rws, o2 + 12, o2 + 12 + s2))
            nf, = struct.unpack_from('<I', rws, ch[0][1] + 12)
            frames = []
            for i in range(nf):
                b = ch[0][1] + 16 + i * 56
                v = struct.unpack_from('<9f', rws, b)
                frames.append(([list(v[0:3]), list(v[3:6]), list(v[6:9])], struct.unpack_from('<3f', rws, b + 36), struct.unpack_from('<i', rws, b + 48)[0]))
            for i, (t3, o3, s3) in enumerate(c for c in ch[1:] if c[0] == 3):
                for t4, o4, s4 in _rw_chunks(rws, o3 + 12, o3 + 12 + s3):
                    if t4 == 0x11F:
                        ud = _user_data(rws[o4 + 12:o4 + 12 + s4])
                        if 'per3FieldObjectType' in ud:
                            rec = dict(clump=ci, frame=i, pos=frames[i][1], rows=frames[i][0], parent=frames[i][2])
                            for k in ('Type', 'Id', 'Anim', 'Collis', 'Resid'):
                                rec[k] = ud.get('per3FieldObject' + k, [0])[0]
                            out.append(rec)
        ci += 1
    return out
