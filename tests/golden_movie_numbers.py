#!/usr/bin/env python3
"""Reference model: MOVIE_PLAY numbers (BF command 100) in the PS2 and Golden movie definition tables, and the stage-A route.

docs/golden_mode/specs/re/movie-numbers-golden-vs-ps2.md and golden-movie-numbers-map.json explain the rules.  No game data in this file."""
import re

PS2_ROWS = 23                       # MovieDefinition rows at 0x712C50, stride 0x28: the script number IS the row (SeqMovie_Start -> mwPlayerCreate(0, n))
PS2_FILLER_ROWS = (0, 13)           # sfd/P3CTOP.sfd, sfd/P3CT030_01.sfd: Persona 3 leftovers no script plays
PS2_TITLE_ROWS = (21, 22)           # P4CTOP1, P4CTOP2: the title attract alternates them (datCalendar 0x15 / 0x16)
PS2_STAFF_ROLL_ROW = 17             # edSrStartPlayback: row 0x11 when data flag 0x1472 is set
GOLDEN_TABLE_ROWS = 64              # rows known (0..49 movies and placeholders, 50.. the channel movies); the table has no end marker the BF handler checks
GOLDEN_ONLY_MIN = 23                # the first row the PS2 table does not have


def golden_name(n):
    """The Golden table's file stem for row n (the path 'movie/<stem>.mp4' the exe stores; the install ships '<stem>.usm', '_E' variants for 017, 042, TOP3)."""
    if n in (0, 22) or 23 <= n <= 30 or 45 <= n <= 49:
        return None                 # 'P4CT000' placeholder rows (no such file)
    if n == 13:
        return None                 # 'P3CT000'
    if 1 <= n <= 20 and n != 13:
        return 'P4CT%03d' % n
    if n == 21:
        return 'P4CTOP1'
    if 31 <= n <= 42:
        return 'P4CT%03d' % n
    if n == 43:
        return 'P4CTOP3'
    if n == 44:
        return 'P4CT043'
    return None


def ps2_name(n):
    if not 0 <= n < PS2_ROWS:
        return None
    if n == 0:
        return 'P3CTOP'
    if n == 13:
        return 'P3CT030_01'
    if n == 21:
        return 'P4CTOP1'
    if n == 22:
        return 'P4CTOP2'
    return 'P4CT%03d' % n


def stage_a_route(n):
    """What the stage-A guest does for a BF MOVIE_PLAY(n): (verdict, PS2 row, Golden stem).

    'ps2-row'    : the PS2 handler plays row n; the VFS serves the same-name Golden movie (P4CTOP2 -> P4CTOP3 alias, deviation row)
    'filler'     : rows 0 and 13 (no script plays them)
    'golden-only': no PS2 row (n >= 23): the PS2 table read would run past the table; refuse by name before SeqMovie_Start (or, in a later milestone,
                   route by the pending Golden stem through a spare PS2 row)"""
    if n < 0:
        return 'refuse', None, None
    if n in PS2_FILLER_ROWS:
        return 'filler', n, None
    if n < PS2_ROWS:
        stem = golden_name(n) if n != 22 else 'P4CTOP3'
        return 'ps2-row', n, stem
    stem = golden_name(n)
    return ('golden-only', None, stem) if stem else ('refuse', None, None)


PROCEDURE = re.compile(r'^sdl(\d\d)_(\d\d)_(AM|PM)_([A-D])$')


def procedure_date(name):
    """'sdl08_30_PM_D' -> (8, 30, 'PM', 'D'); None for other procedure names (for example scheduler_chk_marie_d)."""
    m = PROCEDURE.match(name or '')
    return (int(m.group(1)), int(m.group(2)), m.group(3), m.group(4)) if m else None


def calendar_order(month, day):
    """Position in the game year (April 1 first): April = 0 .. March = 11."""
    return ((month - 4) % 12, day)
