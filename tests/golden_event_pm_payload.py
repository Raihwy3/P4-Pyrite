#!/usr/bin/env python3
"""Reference model: the payload words of the PM2 node classes 0x06, 0x07, 0x1C, 0x24, 0x37, 0x38 and 0x39 (what each handler reads from its node).

docs/golden_mode/specs/re/event-pm2-node-payloads-golden-vs-ps2.md and golden-event-pm-payloads-map.json explain the rules.  Pure functions over 60-byte code-4 records.  No game data in this file.

Record offsets (event-pm2-pm3-records-golden-vs-ps2.md): +0 u16 type, +2 u16 id (copied to node +0, the frame the node fires at), +4 u16 (node +2: a duration or a range length),
+0x14 word (node +0x10), +0x18 word (node +0x14), +0x1C (node +0x18), +0x20 (node +0x1C) ..."""
import struct

import golden_event_pm as E

RECORD = 60
HANDLERS = {0x06: 0x28A7C0, 0x07: 0x28A560, 0x1C: 0x28A6A0, 0x24: 0x28A8E0, 0x37: 0x289C90, 0x38: 0x289D70, 0x39: 0x289EC0}
# the node classes whose per-frame state is a key-frame track updated by evtUpdateCutin (0x28AAF0 evtResetEventScene sends the kinds 6, 0xA, 0x27, 0x2B and 0x24 there)
TRACK_KINDS = (0x06, 0x0A, 0x24, 0x27, 0x2B)


def _w(rec, off):
    return struct.unpack_from('<I', rec, off)[0]


def type_of(rec):
    return struct.unpack_from('<H', rec, 0)[0]


def fade(rec):
    """Class 0x06 (screen fade, evtUpdateCutin case 6): fires at frame = id; mode = s16 at +0x14 (0: continue from the faded state through 0x122640, 1: start a fade through 0x122520),
    kind = s16 at +0x16 (the fade colour / style; -1 is taken as 0 in mode 0; 7 only sets a work flag), duration = u16 at +4 (frames; 0 = the fade code's default 30), custom colour index = s8 at +0x18 (1..2)."""
    mode, kind = struct.unpack_from('<hh', rec, 0x14)
    return dict(frame=struct.unpack_from('<H', rec, 2)[0], mode=mode, kind=kind, frames=struct.unpack_from('<H', rec, 4)[0], colour=struct.unpack_from('<b', rec, 0x18)[0])


def shake(rec):
    """Class 0x07 (evtCmdRangeFlag 0x28A560): the node is active for the frames [id, id + u16 at +4) (a length of 0 = the single frame id); at the first frame it starts a screen shake
    MT_Scene_StartShake(length, amplitude) with amplitude = s16 at +0x14; length 0 with amplitude 0 stops the shake (MT_Scene_StopShake) and clears the node flag 2."""
    return dict(frame=struct.unpack_from('<H', rec, 2)[0], length=struct.unpack_from('<H', rec, 4)[0], amplitude=struct.unpack_from('<h', rec, 0x14)[0])


def rumble(rec):
    """Class 0x1C (evtNodeDrawOrRumble 0x28A6A0): sub-kind byte at +0x14: 0 = start a pad rumble datEntryDrawGatedByFlag39(a, b, c or a, d) (gated by option flag 39) with the four s16 at
    +0x18 (a), +0x1A (b), +0x1C (c; 0 means a) and +0x1E (d), 1 = datStopPadRumble()."""
    a, b, c, d = struct.unpack_from('<4h', rec, 0x18)
    return dict(frame=struct.unpack_from('<H', rec, 2)[0], kind=rec[0x14], a=a, b=b, c=c if c else a, d=d)


def filter_row(rec):
    """Class 0x37 (evtCmdScreenColor 0x289C90): FUN_00161460(row = byte +0x14, type = byte +0x15, duration = byte +0x17) sets the colour filter row (FILTER.FLD: 256 rows of 0x124 bytes) with a
    cross-fade of `duration` frames (0 = at once) and FldFilterSetIndex(byte +0x16) stores the filter strength index."""
    return dict(frame=struct.unpack_from('<H', rec, 2)[0], row=rec[0x14], type=rec[0x15], index=rec[0x16], frames=rec[0x17])


def noise(rec):
    """Class 0x38 (evtCmdTaskHandle 0x289D70): byte +0x14 non-zero creates the field noise task (FldNoiseTaskCreate, kept at event work +0x768, an earlier one is destroyed first), zero destroys it."""
    return dict(frame=struct.unpack_from('<H', rec, 2)[0], on=rec[0x14] != 0)


def clip(rec):
    """Class 0x39 (evtCmdCamPos 0x289EC0): the camera clip planes: RwCameraSetNearClipPlane(float at +0x14) (0x3E8180 stores camera +0x80) and RwCameraSetFarClipPlane(float at +0x18) (0x3E81C0, +0x84)."""
    near, far = struct.unpack_from('<2f', rec, 0x14)
    return dict(frame=struct.unpack_from('<H', rec, 2)[0], near=near, far=far)


DECODERS = {0x06: fade, 0x07: shake, 0x1C: rumble, 0x37: filter_row, 0x38: noise, 0x39: clip}


def raw_records(data):
    """The 60-byte code-4 records of a PM2 / PM3 file as bytes."""
    magic, variant, recs = E.records(data)
    out = []
    for code, size, count, off in recs:
        if code == E.SCENE_CODE and size == RECORD:
            for i in range(count):
                out.append(bytes(data[off + i * RECORD:off + (i + 1) * RECORD]))
    return out


def census(data, classes=tuple(DECODERS)):
    """{class: [decoded dict, ...]} of one PM2 file."""
    out = {}
    for rec in raw_records(data):
        t = type_of(rec)
        if t in classes:
            out.setdefault(t, []).append(DECODERS[t](rec))
    return out
