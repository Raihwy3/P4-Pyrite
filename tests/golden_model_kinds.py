#!/usr/bin/env python3
"""Reference model: the generic model-path callback of the PS2 executable (0x2308A0) and of Golden's 2020 i386 image (0x73D240): the model KIND (type) table, the file name each kind builds, and the Golden file a PS2
request must be served from.

docs/golden_mode/specs/re/model-kinds-golden-vs-ps2.md and golden-model-kinds-map.json explain the rules.  No game data in this file."""
import re

# kind -> (label, PS2 name pattern after the base, Golden name pattern after 'model/', id meaning).  '%s' base: the PS2 builds '<base><pattern>' with base 'model_btl/' for kinds 2 and 3 (the BTL volume)
# and 'model/' for the others (the DATA volume); Golden always 'model/' and appends '.AMD'.
KINDS = {
    0: dict(label='none', ps2=None, golden=None, note='the PS2 jump table sends 0 to the no-name exit; Golden rejects it before the table (kind - 1 wraps above 10)'),
    1: dict(label='player', ps2='player/bc%03X.RMD', golden='player/bc%03X', note='costume / special-flag variants (_c1, _c9 on the PS2; _c<hex costume> in Golden); the PS2 also has a weapon branch for id 3'),
    2: dict(label='enemy', ps2='enemy/em%03X.RMD', golden='enemy/em%03X', base_ps2='model_btl/', note='packed route: model/pack/em%03x.pac'),
    3: dict(label='persona', ps2='persona/ps%03X.RMD', golden='persona/ps%03X', base_ps2='model_btl/', note='battle persona'),
    4: dict(label='memory', ps2=None, golden=None, note='no name from the callback in either game; the guest creates kind-4 models from a memory buffer (wrappers 0x477E80 / 0x477F10: the title and field clumps)'),
    5: dict(label='npc', ps2='npc/n%d_%d.RMD', golden='npc/n%d_%d', note='(id, variant) from event/npc_def.dat; ids above 0xC4F use npc2/'),
    6: dict(label='none', ps2=None, golden=None, note='no name in either game'),
    7: dict(label='weapon', ps2='weapon/wp%03X.RMD', golden='weapon/wp%03X', note='same format as kind 10'),
    8: dict(label='symbol', ps2='symbol/es%03X.RMD', golden='symbol/es%03X', note='shadow symbols of the dungeon: ids 1 and 2'),
    9: dict(label='field', ps2='field/fc_%02d_%02d.RMD', golden='field/fc_%02d_%02d', note='id = (major << 8) | minor: the party field models fc_<major>_<minor>'),
    10: dict(label='weapon', ps2='weapon/wp%03X.RMD', golden='weapon/wp%03X', note='same format as kind 7'),
    11: dict(label='facilityp', ps2='facilityp/fp%03X.RMD', golden=None, note='the combine (fusion) effect model: Golden ships no model/facilityp; the id is a persona id: use model/persona/ps%03x.amd'),
}

KIND_ALIAS = {11: 3}        # Golden serves a facility model from the persona model of the same id


def ps2_name(kind, ident):
    row = KINDS.get(kind)
    if not row or not row['ps2']:
        return None
    pat = row['ps2']
    base = row.get('base_ps2', 'model/')
    if kind == 9:
        return base + pat % (ident >> 8, ident & 255)
    if kind == 5:
        return None                    # (id, variant) needs the npc definition table: see model-npc in l1-directory-resource-routes.md
    return base + pat % ident


def golden_name(kind, ident):
    """The Golden member the stage-A route serves for a PS2 request of (kind, id); None where the callback builds no name or the kind needs more inputs (player costume, npc variant)."""
    kind = KIND_ALIAS.get(kind, kind)
    row = KINDS.get(kind)
    if not row or not row['golden'] or kind in (1, 5):
        return None
    pat = row['golden']
    if kind == 9:
        return 'model/' + (pat % (ident >> 8, ident & 255)) + '.AMD'
    return 'model/' + (pat % ident) + '.AMD'


def groups(targets):
    """{kind: handler target} -> sorted list of the sorted kind groups that share a handler."""
    out = {}
    for k, v in targets.items():
        out.setdefault(v, []).append(int(k))
    return sorted(sorted(g) for g in out.values())


def ps2_jump_table(elf, va_to_off):
    import struct
    base = va_to_off(0x747B40)
    return {str(i): hex(struct.unpack_from('<I', elf, base + 4 * i)[0]) for i in range(12)}


def golden_jump_table(exe, va_to_off):
    import struct
    base = va_to_off(0x73D37C)
    return {str(i + 1): hex(struct.unpack_from('<I', exe, base + 4 * i)[0]) for i in range(11)}


def facility_id_ok(ident, real_ids, persona_ids):
    """A PS2 FACILITYP/FPnnn.RMD that is not a placeholder has a Golden persona model of the same id."""
    return ident in real_ids and ident in persona_ids


_FP = re.compile(r'^MODEL/FACILITYP/FP([0-9A-F]{3})\.RMD$')


def parse_fp_name(name):
    m = _FP.match(name)
    return int(m.group(1), 16) if m else None
