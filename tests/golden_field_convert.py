#!/usr/bin/env python3
"""Reference converters (Golden -> PS2 view) for the field pack route: ENV, CMR, kind-1 P00 container, the empty P01 stand-in and the PM1/PM2/PM3 validator.

Layouts and rules are specified in docs/golden_mode/specs/re/field-env-cmr-p01-pm-golden-vs-ps2.md. Pure functions over bytes: no file access.
"""
import struct

# ----------------------------------------------------------------------------- kind-1 archive (PS2 .P00/.P01 container)


def kind1_members(data):
    """0x100 entry header {name[0xFC], u32 size}, payload padded to 0x40, a zero name ends the archive."""
    out, o = {}, 0
    while o + 0x100 <= len(data):
        name = data[o:o + 0xFC].split(b'\0')[0]
        if not name:
            break
        size, = struct.unpack_from('<I', data, o + 0xFC)
        out[name.decode('latin1')] = data[o + 0x100:o + 0x100 + size]
        o += 0x100 + ((size + 0x3F) & ~0x3F)
    return out


def build_kind1(members):
    """members: iterable of (name, bytes) in the order to keep. Ends with one zero header."""
    out = bytearray()
    for name, payload in members:
        raw = name.encode('latin1')
        if len(raw) >= 0xFC:
            raise ValueError('member name too long: %s' % name)
        out += raw.ljust(0xFC, b'\0') + struct.pack('<I', len(payload)) + payload
        out += b'\0' * (((len(payload) + 0x3F) & ~0x3F) - len(payload))
    out += b'\0' * 0x100
    return bytes(out)


# ----------------------------------------------------------------------------- ENV (FldEnvironmentLoad 0x153D60 / Golden 0x6576C0)

ENV_MAGIC = 0x23456789
ENV_PS2_SIZE = 1024
ENV_PS2_READ_END = 0x37C            # the PS2 loader reads nothing at or beyond this offset
ENV_PS2_VERSION = 0x10008           # newest version the PS2 loader has a gate for
ENV_GOLDEN_VERSION = 0x10014
# (offset, length, first version that reads it, name) as read by the PS2 loader; every offset is the same in Golden's loader.
ENV_FIELDS = (
    (0x08, 4, 0x10000, 'env_state_bytes (primary, secondary, tertiary, intensity)'),
    (0x0C, 4, 0x10000, 'colour rgb + flag byte at +0x0F (==1)'),
    (0x10, 8, 0x10000, 'floats +0x10 (camera far-ish), +0x14 (fov-ish)'),
    (0x18, 4, 0x10004, 'float: camera scale, >1 or ==50 adjusts the camera'),
    (0x1C, 0x14, 0x10000, 'colour value vec4 +0x1C, colour target vec4 +0x2C'),
    (0x40, 0x40, 0x10000, 'transform (8 qwords)'),
    (0x80, 0x70, 0x10000, 'resource list 5 block: vec4, vec4, 8 qwords, vec4 (+0xE0), 8 qwords (+0xF0)'),
    (0x130, 12, 0x10001, 'vec3 stored in every field frame'),
    (0x13C, 0x84, 0x10002, 'resource list 4 block (same shape as 0x80..0xFF)'),
    (0x1F0, 12, 0x10003, 'vec3 for the clump lights / list 1,3 clumps and list 4,5 +0x1F0'),
    (0x1FC, 4, 0x10004, 'rgb at +0x1FC..0x1FE, valid when byte +0x1FF == 0xFF'),
    (0x200, 4, 0x10005, 'float (defaults to +0x14 below 0x10005)'),
    (0x204, 4 * 0x24, 0x10006, 'rain: 4 entries x 0x24 {flag, s32, f32 x4, s32 x3} (task FldRainTaskCreate)'),
    (0x294, 4 * 0x38, 0x10007, 'fog: 4 entries x 0x38 (task FldFogTaskCreate), PS2-only: Golden zeroes it'),
    (0x374, 8, 0x10008, 'mipmap floats (float param, fixed param)'),
)


def env_check(data):
    """Return (version, problems) for an ENV of either game."""
    problems = []
    if len(data) < ENV_PS2_READ_END:
        problems.append('shorter than 0x37C')
        return None, problems
    magic, version = struct.unpack_from('<II', data, 0)
    if magic != ENV_MAGIC:
        problems.append('bad magic %#x' % magic)
    if not 0x10000 <= version <= ENV_GOLDEN_VERSION:
        problems.append('unknown version %#x' % version)
    return version, problems


def env_golden_to_ps2(data):
    """Golden ENV (1,504 B, version 0x10014) -> the 1,024 B version 0x10008 file the PS2 loader consumes.

    Offsets 0x00..0x293 and 0x374..0x37B are copied (same layout, same gates). The PS2 fog block 0x294..0x373 is zero (Golden keeps its fog
    elsewhere, at 0x39C, and no installed ENV uses it); everything from 0x37C on is dropped (Golden-only fields the PS2 never reads).
    """
    version, problems = env_check(data)
    if problems:
        raise ValueError('; '.join(problems))
    out = bytearray(ENV_PS2_SIZE)
    out[0:0x294] = data[0:0x294]
    out[0x374:0x37C] = data[0x374:0x37C]
    struct.pack_into('<I', out, 4, ENV_PS2_VERSION)
    return bytes(out)


ENV_FOG_OFFSET = 0x294
ENV_FOG_STRIDE = 0x38
ENV_FOG_COUNT = 4
# PS2 shipped fog parameter table (numeric constants, field ENV name -> {entry index: 0x38 byte record}). EMPTY: no retail PS2 ENV carries a fog
# record the PS2 loader applies (section 2 of the spec); the merge below exists so a future entry can be added without touching the converter.
ENV_FOG_TABLE = {}


def env_merge_fog(ps2_env, entries):
    """Merge PS2-format fog records into a converted (1,024 B) ENV and make sure the PS2 loader applies them.
    entries: {index 0..3: 0x38 byte record whose first word (the active flag) is non-zero}. Version is raised to at least 0x10007 (the fog gate)."""
    out = bytearray(ps2_env)
    for i, rec in entries.items():
        if not 0 <= i < ENV_FOG_COUNT or len(rec) != ENV_FOG_STRIDE or struct.unpack_from('<I', rec, 0)[0] == 0:
            raise ValueError('bad fog record %r' % (i,))
        o = ENV_FOG_OFFSET + ENV_FOG_STRIDE * i
        out[o:o + ENV_FOG_STRIDE] = rec
    if entries and struct.unpack_from('<I', out, 4)[0] < 0x10007:
        struct.pack_into('<I', out, 4, 0x10007)
    return bytes(out)


def env_state_candidates(requested_state, available_states):
    """The Golden ENV state (the number after the last underscore of f%03d_%03d.ENV) that stands in for a PS2 request.

    Exact; else the same base state (state mod 100) with the next lower hundreds (901 -> 801, 903 -> 803); else the numerically nearest state, lower first.
    Returns None when the pack holds no ENV at all (then the PS2 loader's own 'file not found' path applies and the environment stays unchanged).
    """
    avail = set(available_states)
    if requested_state in avail:
        return requested_state
    x, h = requested_state % 100, requested_state // 100
    for hh in range(h - 1, -1, -1):
        if hh * 100 + x in avail:
            return hh * 100 + x
    if not avail:
        return None
    return min(avail, key=lambda s: (abs(s - requested_state), s > requested_state))


# ----------------------------------------------------------------------------- CMR (FldCamReadRecord 0x154BE0)

CMR_MAGIC = 0x34567890
CMR_PS2_SIZE = 1024
CMR_PS2_READ_END = 0x250            # +0x210..0x24F (64 B) is read from version 0x10002


def cmr_check(data):
    problems = []
    if len(data) < CMR_PS2_READ_END:
        problems.append('shorter than 0x250')
        return None, problems
    magic, version = struct.unpack_from('<II', data, 0)
    if magic != CMR_MAGIC:
        problems.append('bad magic %#x' % magic)
    if version not in (0x10000, 0x10001, 0x10002):
        problems.append('unknown version %#x' % version)
    return version, problems


def cmr_golden_to_ps2(data):
    """Golden CMR (608 B = 0x260, version 0x10002; or the 1,024 B version 0x10001 file, unchanged) -> 1,024 B: bytes 0..0x24F, rest zero.
    (The 16 B at 0x250 of the 608 B files repeat the file header and are never read.)"""
    version, problems = cmr_check(data)
    if problems:
        raise ValueError('; '.join(problems))
    out = bytearray(CMR_PS2_SIZE)
    out[0:CMR_PS2_READ_END] = data[0:CMR_PS2_READ_END]
    return bytes(out)


# ----------------------------------------------------------------------------- which Golden arc serves a PS2 P00 id

def golden_arc_for_ps2_p00(fid, golden_arcs):
    """fid 'f040_001' -> the Golden 'fdNNN_MMM.arc' that holds that pack's members, or None.
    Exact id first; the dungeon floors 40..49 are merged by Golden into ONE pack per floor with minor 000 (fd040_000.arc = the union of the PS2 f040_000/001/002
    packs, same member names); a PS2 minor that Golden dropped (f067_003) falls back to the nearest lower minor of the same major (bands 60 and up only)."""
    major, minor = int(fid[1:4]), int(fid[5:8])
    have = set(golden_arcs)
    name = 'fd%03d_%03d.arc' % (major, minor)
    if name in have:
        return name
    if 40 <= major <= 49:
        name = 'fd%03d_000.arc' % major
        return name if name in have else None
    lower = [m for m in range(minor - 1, -1, -1) if 'fd%03d_%03d.arc' % (major, m) in have]
    return 'fd%03d_%03d.arc' % (major, lower[0]) if lower and major >= 60 else None


# ----------------------------------------------------------------------------- P00 / P01

def p00_from_golden_members(members, drop_prefixes=()):
    """Golden fdNNN_MMM.arc members (dict name -> bytes, PAK v2 already unpacked) -> the kind-1 P00 bytes.

    ENV and CMR are converted; every other member passes through under its own name (the PS2 loader looks members up BY NAME:
    f%03d.bf, n%03d_%03d.bin/.bf, h%03d_%03d.bin, f%03d_%03d.HBN, f%03d_%03d_%03d.FBN, f%03d_%03d.ENV/.CMR); extra Golden members are never requested.
    The ENV variants are listed in Golden's order; an ENV whose version is not understood is dropped.
    """
    out = []
    for name, payload in members.items():
        low = name.lower()
        if any(low.startswith(p) for p in drop_prefixes):
            continue
        if low.endswith('.env'):
            try:
                payload = env_golden_to_ps2(payload)
            except ValueError:
                continue
        elif low.endswith('.cmr'):
            try:
                payload = cmr_golden_to_ps2(payload)
            except ValueError:
                continue
        out.append((name, payload))
    return build_kind1(out)


def empty_rws(rw_stamp=0x1C020037):
    """Variant A, the designed 'resource without scene' state: a valid stream holding one empty extension chunk (type 3, size 0). The scenery
    walker skips it (default case), finds no clump, and PollLoads 0x1510C0 then sets the resource flag 0x10000000 that the field/resource
    managers already test. UNWITNESSED on the port."""
    return struct.pack('<III', 0x03, 0, rw_stamp)


def minimal_rws(rw_stamp=0x1C020037):
    """The smallest RenderWare 3.7.0.2 stream the PS2 scenery consumer (FldResource_ParseChunks 0x150CE0) walks without finding a texture
    dictionary or a world: a native TexDictionary (0x16) with zero textures followed by one empty Clump (0x10): one frame, no atomic, no
    geometry. UNWITNESSED on the port: see the spec section on P01 for the null-scene risk."""
    def chunk(ctype, body):
        return struct.pack('<III', ctype, len(body), rw_stamp) + body

    texdict = chunk(0x16, chunk(0x01, struct.pack('<HH', 0, 6)) + chunk(0x03, b''))
    frame = struct.pack('<12f', 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0) + struct.pack('<iI', -1, 0)   # RwFrame record: matrix 48 B, parent -1, flags 0
    framelist = chunk(0x0E, chunk(0x01, struct.pack('<I', 1) + frame) + chunk(0x03, b''))
    geomlist = chunk(0x1A, chunk(0x01, struct.pack('<I', 0)) + chunk(0x03, b''))
    clump = chunk(0x10, chunk(0x01, struct.pack('<III', 0, 0, 0)) + framelist + geomlist + chunk(0x03, b''))
    return texdict + clump


def rws_top_chunks(data):
    out, o = [], 0
    while o + 12 <= len(data):
        t, s, lib = struct.unpack_from('<III', data, o)
        out.append((t, s, lib))
        o += 12 + s
    return out, o == len(data)


def p01_stand_in(field_name, variant='A'):
    """kind-1 P01 for field 'f008_003' holding only the empty scenery stream (no RMD members, no EPL: the object loaders then find nothing).
    variant 'A' = empty_rws (no clump), 'B' = minimal_rws (texture dictionary + one empty clump)."""
    return build_kind1([(field_name + '.rws', empty_rws() if variant == 'A' else minimal_rws())])


# ----------------------------------------------------------------------------- PM1 / PM2 / PM3 (evtPolygonMovieBind 0x28FC40)

PM_MAGIC = {'PM1': b'PMD1', 'PM2': b'PMD2', 'PM3': b'PMD3'}
PM_CODES = {'PM1': {1, 2, 3, 6, 7, 8, 9, 10, 11, 12, 22, 23, 27}, 'PM2': {0, 1, 4, 5, 13, 14, 15, 16, 17, 18, 19, 20, 21, 24, 25, 26}, 'PM3': {4}}
PM_FIXED = {('PM1', 1): 32, ('PM1', 3): 32, ('PM1', 7): 16, ('PM1', 2): 16, ('PM2', 0): 36, ('PM2', 4): 60, ('PM2', 13): 48, ('PM2', 21): 20,
            ('PM2', 26): 304, ('PM3', 4): 60}   # (kind, code) -> element size; the first record field is the code, then {size, count, offset}
PM_VARIANT = {'PM1': 3, 'PM2': 12, 'PM3': 12}


def pm_check(kind, data):
    """Problems the PS2 reader/binder would hit: magic, variant word, unknown record code (the binder's default asserts), element size, bounds."""
    problems = []
    if len(data) < 0x20:
        return ['shorter than the 0x20 byte header']
    hdr = struct.unpack_from('<8I', data, 0)
    if data[8:12] != PM_MAGIC[kind]:
        problems.append('magic %r' % data[8:12])
    if hdr[5] != PM_VARIANT[kind]:
        problems.append('variant word %d' % hdr[5])
    n = hdr[4]
    if 0x20 + 16 * n > len(data):
        return problems + ['record table beyond the file']
    for i in range(n):
        code, size, count, off = struct.unpack_from('<4I', data, 0x20 + 16 * i)
        if code not in PM_CODES[kind]:
            problems.append('unknown record code %d' % code)
            continue
        if (kind, code) in PM_FIXED:
            if size != PM_FIXED[(kind, code)]:
                problems.append('code %d element size %d' % (code, size))
            end = off + size * count
        else:
            end = off + size
        if end > len(data):
            problems.append('code %d block ends %d beyond the file %d' % (code, end, len(data)))
    return problems

# ----------------------------------------------------------------------------- ENV state selection: PS2 FldEnvResolveState 0x154720 against Golden FUN_00659580

def ps2_env_state(kind, state, cond, period, flag_8a, flag_f52=False, band_state=None):
    """The PS2 resolver (retail 0x154720; kind = field major id, state = base state, cond = weather/day condition 0..4, period = time slot 0..5)."""
    env = state
    if kind == 0x1C and state == 2:
        return 3 if flag_f52 else 2
    if 0x14 <= kind < 0x28:
        return state
    if band_state is not None:
        return band_state
    if kind == 4:
        return state
    if kind == 6 and state < 6:
        env = 1
    elif kind == 7 and state != 1:
        env = 2
    elif kind == 8:
        if state == 2:
            env = 1
        if 2 < env <= 8:
            return env
    elif kind == 9 and state not in (1, 4):
        return state
    elif kind == 10 and state == 4:
        env = 3
    elif kind == 11 and state == 2:
        return state
    elif kind == 12 and state == 4:
        return state
    elif kind == 13 and state != 8:
        return state
    elif kind in (14, 15, 16):
        return state
    elif kind == 17 and state == 2:
        env = 1
    if flag_8a and not (kind == 7 and state in (2, 3) and period != 5):
        if cond in (0, 2):
            return env + 800
        if cond in (1, 3, 4):
            return env + 900
        return env
    if cond == 0:
        return env + (100 if period == 4 else 200 if period == 5 else 0)
    if cond == 2:
        return env + (400 if period < 5 else 500 if period == 5 else 0)
    if cond in (1, 3, 4):
        return env + (600 if period < 5 else 700 if period == 5 else 0)
    return env


GOLDEN_WINTER_REMAP = {(1, 2): (1, 1), (6, 0x12): (6, 0xF), (6, 0x13): (6, 0xE), (6, 0x14): (6, 9), (7, 4): (7, 1), (8, 0xC): (8, 1), (8, 0xD): (8, 2),
                       (8, 0xE): (8, 9), (9, 5): (9, 1), (10, 5): (10, 1), (10, 6): (10, 2), (0xD, 9): (0xD, 8), (0x11, 5): (0x11, 1), (0x11, 6): (0x11, 3)}


def golden_env_state(kind, state, cond, period, flag_8a, winter, flag_f12=False, band_state=None):
    """Golden's resolver (FUN_00659580 of the 2020 i386 build, read from the disassembly; kind = field major id, cond 0..7, period = time slot 0..5,
    winter = the current date lies in January 1 .. February 29 (FUN_004f0390(date, 1,1, 2,29)), flag_8a = flag 0x8A, flag_f12 = the Golden flag at +0x1E0 bit 0x40000).
    Differences from the PS2: with flag 0x8A only conditions 0/2 add +800 (+810 at period 5) and the others keep the base state (no +900 variant exists);
    conditions 5 (+450) and 7 (+150/+250) are new; conditions 3 and the winter rain use +650/+750 instead of +600/+700 / +400/+500; kind 8 state 5 and kind 17 have own rules."""
    if winter and (kind, state) in GOLDEN_WINTER_REMAP:      # FUN_00660670: inside January 1 .. February 29 some (kind, state) pairs are renamed first
        kind, state = GOLDEN_WINTER_REMAP[(kind, state)]
    env = state
    if kind == 0x1C:
        if state == 2:
            return 3 if flag_f12 else 2
        return state
    if 0x14 <= kind < 0x28:
        return state
    if band_state is not None:
        return band_state
    if kind in (4, 14, 15, 16, 18, 100):
        return state
    if kind == 6 and state <= 5:
        env = 1
    elif kind == 8:
        if state == 5:
            q = winter
            if period == 5:
                return 205 if not q else 755
            return 5 if not q else 655
        if 3 <= state <= 8:
            return state
        if state == 0xF:
            return 3
        if state == 0xB:
            return state
    elif kind == 9 and state not in (1, 4):
        return state
    elif kind == 10 and state == 4:
        env = 3
    elif kind == 11 and state == 2:
        return 2
    elif kind == 12:
        if state == 4:
            return 4
        if state == 3:
            return 3
    elif kind == 13 and state != 8:
        return state
    elif kind == 17:
        if state in (8, 9):
            return state
    if flag_8a:
        if cond in (0, 2):
            return env + 800 + (10 if period == 5 else 0)
        return env
    if cond in (0, 6):
        return env + (100 if period == 4 else 200 if period == 5 else 0)
    if cond in (1, 4):
        return env + (600 if period < 5 else 700 if period == 5 else 0)
    if cond in (2, 3):
        snow = winter if cond == 2 else True
        if snow:
            return env + (650 if period < 5 else 750 if period == 5 else 0)
        return env + (400 if period < 5 else 500 if period == 5 else 0)
    if cond == 5:
        return env + 450
    if cond == 7:
        return env + (150 if period < 5 else 250 if period == 5 else 0)
    return env
