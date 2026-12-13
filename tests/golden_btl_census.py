#!/usr/bin/env python3
"""Reference for docs/golden_mode/specs/re/btl-volume-golden-vs-ps2.md: decoding of the PS2 BATTLE/ENCOUNT.TBL selector -> formation -> enemy chain, enemy PAC id <-> file name rules.

Pure functions over bytes. ENCOUNT.TBL layout (battle_tables.md, PS2 column): block 0 formations 912 x 24 bytes (five u16 enemy ids at +8, 0 = none), block 1 selectors by field
step 160 x 10 (u16 weighted group at +0, u16 record group at +6), block 2 200 bytes, block 3 weighted groups 56 x 248 (8-byte header, then 60 x (u16 formation, u16 weight): the
two day lists of 30; the last pair of every group is padding), block 4 record groups 75 x 348; 68 trailing zero bytes (63,744 bytes in all)."""
import struct

BLOCK_SIZES = (912 * 24, 160 * 10, 200, 56 * 248, 75 * 348)
OFFSETS = tuple(sum(BLOCK_SIZES[:i]) for i in range(len(BLOCK_SIZES) + 1))
TOTAL = 63744


def block(data, i):
    return data[OFFSETS[i]:OFFSETS[i + 1]]


def formation_enemies(data, formation):
    return [e for e in struct.unpack_from('<5H', data, formation * 24 + 8) if e]


def selector(data, step):
    r = block(data, 1)[step * 10:step * 10 + 10]
    return struct.unpack_from('<H', r, 0)[0], struct.unpack_from('<H', r, 6)[0]


def group_formations(data, group):
    """Formation ids with a positive weight in a weighted group (the last of the 60 pairs is padding, ids >= 912 are never formations)."""
    ent = struct.unpack_from('<120H', block(data, 3)[group * 248:(group + 1) * 248], 8)
    return sorted({ent[i * 2] for i in range(59) if ent[i * 2 + 1] > 0 and ent[i * 2] < 912})


def step_enemies(data, step):
    """DUNGEON.BIN step -> (weighted group, sorted formations, sorted enemy ids); group 0 = no random encounters (not verified against the guest)."""
    wg, _rg = selector(data, step)
    if wg == 0:
        return 0, [], []
    fs = group_formations(data, wg)
    return wg, fs, sorted({e for f in fs for e in formation_enemies(data, f)})


def ps2_pac_name(enemy):
    return 'MODEL_BTL/PACK/EM%03X.PAC' % enemy


def golden_pac_name(enemy):
    return 'model/pack/em%03x.pac' % enemy
