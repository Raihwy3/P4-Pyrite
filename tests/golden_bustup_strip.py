#!/usr/bin/env python3
"""Reference model: Golden's bust-up STRIP (`m<N_M_K>.tmx`, the blink overlay) and how it becomes the PS2 loader's 512 x 64 strip member.

docs/golden_mode/specs/re/bustup-strip-golden-vs-ps2.md and golden-bustup-strip-map.json explain the rules.  Builds on golden_bustup.py (container, TMX0, CLUT, the per-character transform of the body).  No game data
in this file."""
import golden_bustup as B

GOLDEN_STRIP = (1024, 256)          # the strip texture: RGBA32, the body's texels (1,024 wide), 256 rows
GOLDEN_UNIT = 0.5                   # the draw scale: one texel is half a screen unit (body 1024 -> 512 units, strip 1024 x 256 -> 512 x 128)
GOLDEN_DEFAULT_UNITS = 100          # the strip's top edge below the body's top edge, screen units (slot +0x220 = 100 + the table row's word at +8)
PS2_STRIP_ROW = B.PS2_STRIP_DEFAULT_ROW   # 62: the strip's top row on the PS2 body

# Golden's 55-row strip table at 0x9D2390 (12-byte rows {u8 K, u8 M, u8 N, u8 0, i16 w4, i16 w6, i16 w8, i16 w10}); the lookup key is the file name b<N>_<M>_<K>.  w4 / w6 (all 0) move the body and the strip,
# w8 is added to 100.  Row 0 (N = 2, M = 1, K = 1: the PS2's only table row, value 62 = its default) has w8 = 0, the 54 others 32.
ROW_BASE = 100


def strip_units(n, m, k, table):
    """Screen units of the strip's top edge below the body's top for the file b<n>_<m>_<k>: ROW_BASE + the row's w8 (0 when the name has no row)."""
    return ROW_BASE + table.get((n, m, k), 0)


def strip_texel_row(n, m, k, table):
    """The same in Golden texels (the strip texture starts that many body rows down)."""
    return int(round(strip_units(n, m, k, table) / GOLDEN_UNIT))


def strip_window(s, ty, off_texels, dest_rows=B.PS2_STRIP[1], top=PS2_STRIP_ROW):
    """The strip rows (Golden texels, may be fractional) that land inside the PS2 strip window (PS2 body rows top .. top + dest_rows): (first, last_exclusive)."""
    return ((top - ty) / s - off_texels, (top + dest_rows - ty) / s - off_texels)


def transform_strip(src, sw, sh, s, tx, ty, off_texels):
    """The Golden strip on the PS2 strip canvas (512 x 64): destination (X, y) is PS2 body row 62 + y, i.e. the source at ((X - tx) / s, (62 + y - ty) / s - off_texels)."""
    return B.transform_body(src, sw, sh, s, tx, ty, dw=B.PS2_STRIP[0], dh=B.PS2_STRIP[1], dest_row0=PS2_STRIP_ROW, src_row0=float(off_texels))


def golden_strip_to_ps2(rgba, s, tx, ty, off_texels):
    """Golden strip (1024 x 256 RGBA32, GS alpha) -> the PS2 strip TMX0 (512 x 64, 8-bit, 255 colours + transparent index 0)."""
    px = transform_strip(rgba, GOLDEN_STRIP[0], GOLDEN_STRIP[1], s, tx, ty, off_texels)
    idx, pal = B.quantize(px)
    return B.build_tmx_psmt8(B.PS2_STRIP[0], B.PS2_STRIP[1], idx, pal)


def ps2_bin_with_strip(name_suffix, body_tmx, strip_tmx):
    """The two-member PAK v1 BIN: b<suffix>.tmx then m<suffix>.tmx (the shape of 838 of the 844 PS2 files: 166,784 bytes)."""
    return B.ps2_bin(name_suffix, body_tmx, strip_tmx)


# ---- the blink animation (identical tick table in both games) ------------------------------------------------------------

TICK_TABLE = (3, 100, 2, 2, 2, 80)  # PS2 0x5DD680 and Golden 0x99C700 (+ the two words after the 4-word load): the duration, in half frame-deltas, of the state selected by the counter
FRAME_DELTA = 1.0                   # Golden: dword at 0xA66C24, scaled by 0.5 (0x99A6E8) per draw: one tick unit = two frame-deltas


def blink_cycle():
    """The strip's visibility cycle after the start command (slot +0x50 = 1, flag +0x54 = 1, counter +0x5C = 0, timer +0x58 = 2.0): a list of (strip drawn, duration in tick units) for one full
    period.  Every time the timer runs out the flag flips, the counter advances modulo 6 and the timer is loaded with TICK_TABLE[counter]; the strip is drawn while the flag is set."""
    flag, counter, timer = 1, 0, 2
    out = [(flag, timer)]
    for _ in range(len(TICK_TABLE)):
        flag = 0 if flag else 1
        counter = (counter + 1) % len(TICK_TABLE)
        out.append((flag, TICK_TABLE[counter]))
    return out


def blink_period():
    c = blink_cycle()
    return sum(d for f, d in c[1:])
