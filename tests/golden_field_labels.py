#!/usr/bin/env python3
"""Reference model: the area-name lookup of both executables (which field is which place), the PM2 header record an event reads its field from, and the engine's same-field reload rule.

docs/golden_mode/specs/re/field-labels-and-room-reload-golden-vs-ps2.md and golden-field-labels-map.json explain the rules.  Pure functions over bytes (the executables are read only when a test names them in the
environment).  No game data in this file."""
import struct

# ---- the area-name lookup ----------------------------------------------------------------------------------------------------------------------------------------
# PS2 (SLUS_217.82, virtual addresses): pointer table [major] -> u16 array [minor] -> name index; names are 26-byte slots from NAMES.  Function family 0x18A040 (the area banner / place cursor).
PS2_MAJOR_TABLE = 0x5F51E0
PS2_NAMES = 0x5F2210
PS2_NAME_SLOT = 26
# Golden (the 2020 i386 P4G.exe): the same pointer table [major] -> u16 array [minor]; the names are a pointer array (one per language, the English one first used here).
GOLDEN_MAJOR_TABLE = 0x95DE38
GOLDEN_NAME_POINTERS = 0x9F7690
MAJORS = 70


class Image:
    """Virtual-address reads over an ELF (PS2) or a PE (Golden i386) image held as bytes."""

    def __init__(self, data):
        self.d = data
        self.segs = []
        if data[:4] == b'\x7fELF':
            phoff, = struct.unpack_from('<I', data, 0x1C)
            phentsize, phnum = struct.unpack_from('<HH', data, 0x2A)
            for i in range(phnum):
                t, off, va, _pa, fs, _ms, _fl, _al = struct.unpack_from('<8I', data, phoff + i * phentsize)
                if t == 1:
                    self.segs.append((va, off, fs))
        elif data[:2] == b'MZ':
            pe, = struct.unpack_from('<I', data, 0x3C)
            nsec, = struct.unpack_from('<H', data, pe + 6)
            opt, = struct.unpack_from('<H', data, pe + 20)
            base, = struct.unpack_from('<I', data, pe + 24 + 28)
            for i in range(nsec):
                o = pe + 24 + opt + 40 * i
                vs, va, rs, rp = struct.unpack_from('<4I', data, o + 8)
                self.segs.append((base + va, rp, max(vs, rs) if rs else vs))
        else:
            raise ValueError('neither an ELF nor a PE image')

    def off(self, va):
        for v, o, n in self.segs:
            if v <= va < v + n:
                return o + va - v
        raise ValueError('address 0x%X is not mapped' % va)

    def u32(self, va):
        return struct.unpack_from('<I', self.d, self.off(va))[0]

    def u16(self, va):
        return struct.unpack_from('<H', self.d, self.off(va))[0]

    def cstr(self, va):
        o = self.off(va)
        return self.d[o:self.d.index(b'\0', o)].decode('latin1')


def _extents(pointers):
    """{array address: length in u16} - the arrays are packed one after the other, so an array ends where the next one starts (capped at 40)."""
    vals = sorted(set(v for v in pointers if v))
    out = {}
    for i, v in enumerate(vals):
        out[v] = min((vals[i + 1] - v) // 2, 40) if i + 1 < len(vals) else 24
    return out


def _plausible(text):
    return len(text) > 1 and text.isascii() and text.isprintable()


def area_table(image, golden):
    """{major: {minor: (name index, name)}} of every (major, minor) the table names."""
    table = GOLDEN_MAJOR_TABLE if golden else PS2_MAJOR_TABLE
    pointers = {m: image.u32(table + 4 * m) for m in range(MAJORS)}
    ext = _extents(pointers.values())

    def name(i):
        if golden:
            return image.cstr(image.u32(GOLDEN_NAME_POINTERS + 4 * i))
        o = image.off(PS2_NAMES + PS2_NAME_SLOT * i)
        return image.d[o:o + PS2_NAME_SLOT].split(b'\0')[0].decode('latin1')

    out = {}
    for major, ptr in pointers.items():
        if not ptr:
            continue
        for minor in range(1, ext[ptr]):
            idx = image.u16(ptr + 2 * minor)
            if not 0 < idx < 960:
                continue
            try:
                text = name(idx)
            except (ValueError, struct.error):
                continue
            if _plausible(text):
                out.setdefault(major, {})[minor] = (idx, text)
    return out


# ---- the PM2 header record -------------------------------------------------------------------------------------------------------------------------------------------
PM_RECORD_TABLE = 0x20          # records {u32 code, u32 size, u32 count, u32 offset} from +0x20; record count at +0x10, variant word at +0x14
PM2_HEADER_CODE = 0


def pm_records(data):
    """(magic, variant, [(code, size, count, offset)]) of a PM1/PM2/PM3 file."""
    n, = struct.unpack_from('<I', data, 0x10)
    variant, = struct.unpack_from('<I', data, 0x14)
    recs = [struct.unpack_from('<4I', data, PM_RECORD_TABLE + 16 * i) for i in range(n)]
    return bytes(data[8:12]), variant, recs


def pm2_field_header(data):
    """The code-0 record (nine words) of a PM2 file as the event player's field request reads it (`evtRequestFieldRoom`, 0x285CC0): major +0x10, minor +0x14, map state = the BYTE at +0x1A, env state = the s16 at +0x1C.
    Words 1 and 2 are the frame numbers copied into the event work (start / limit), word 8 is copied but not used by the request."""
    magic, variant, recs = pm_records(data)
    if magic != b'PMD2':
        raise ValueError('not a PM2 file')
    for code, size, count, off in recs:
        if code == PM2_HEADER_CODE and size == 36 and count == 1:
            w = struct.unpack_from('<9I', data, off)
            env, = struct.unpack_from('<h', data, off + 0x1C)
            return dict(words=w, major=w[4], minor=w[5], map_state=data[off + 0x1A], env_state=env, frame_a=w[1], frame_b=w[2], variant=variant)
    raise ValueError('no code-0 record')


# ---- the field request / same-field reload rule ------------------------------------------------------------------------------------------------------------------------
def band_a(major, minor):
    """FldMap_IsInBandA (0x14A1xx): generated dungeon floors - majors 0x28..0x3B with minor 0."""
    return 0x28 <= major < 0x3C and minor == 0


def field_request(current, major, minor, map_state, env_state=0):
    """What the engine reads when a field load task asks (major, minor) with a map state and env state while `current` ({major, minor, map_state, env_state} or None) is loaded.

    Every field load task opens `field/pack/f<MMM>_<mmm>.p00` first (`FldLoadTaskCreate` 0x156640 -> `FldResource_OpenPrimaryFile`): the field script (`fNNN.bf`, whose `fNNN_MMM_init` procedure runs), the camera, the `.ENV`
    and `.FBN` members.  Then `fieldSceneLoad` (0x144C90):
      the same (major, minor), not a band-A floor -> the scene is KEPT (the guest prints `Scene data cashe hit!! major=%d minor=%d`; flag 1: resource lists, scenery, clumps stay); nothing else is requested
      from the disc except what the next two calls need;
      otherwise the scene is unloaded and rebuilt (`Scene data load...`; `.p01` and the model arc follow).
    fieldSceneRequestRoom (0x144E10): a kept scene whose map state differs -> state 0x1E: the FBN part table `f<MMM>_<mmm>_<state>.FBN` is read from the open P00 and applied (`FldFbnApplyTable`).
    fieldSceneRequestSecondaryRoom (0x144ED0): a kept scene whose env state differs -> flag 4: the `.ENV` of the new state is loaded (states 0x28 / 0x29).
    An env state of 0 is resolved from the calendar by the caller (FldEnvStateFromCalendar / FldEnvResolveState); pass the resolved value."""
    keep = (current is not None and current['major'] == major and current['minor'] == minor and not band_a(major, minor))
    if not keep:
        return dict(action='new-scene', files=['P00', 'P01', 'arc'], reads=['FBN', 'ENV'], fbn=map_state, env=env_state)
    reads = []
    if current['map_state'] != map_state:
        reads.append('FBN')
    if current['env_state'] != env_state:
        reads.append('ENV')
    return dict(action='same-field-keep', files=['P00'], reads=reads, fbn=map_state if 'FBN' in reads else None, env=env_state if 'ENV' in reads else None)


def fbn_member(major, minor, map_state):
    return 'f%03d_%03d_%03d.FBN' % (major, minor, map_state)
