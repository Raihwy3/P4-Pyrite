#!/usr/bin/env python3
"""Reference model of the PS2 dungeon floor machinery and of how Golden's floor parts map onto it.

Spec: docs/golden_mode/specs/re/dungeon-floors-golden-vs-ps2.md, data: golden-dungeon-floors-ps2-map.json. Pure functions over bytes (no file access except
load_map()); numpy is NOT needed (small hand-written matrix helpers), so the unit tests run everywhere.

What it contains
* Rng            the BSD random() the PS2 game links (srandom 0x3B6F00, random 0x3B7060): the dungeon generator is seeded, so a floor is a function of its seed.
* Board          a line-by-line model of the board generator (FldBoardGenerate 0x1582F0 with the growth routine 0x1579B0, the fit test 0x156CF0, the placement
                 0x157310, the flood 0x157700 and the template rotation 0x156800) over the same 16 x 24 x 16-byte cell memory. The PS2 guest runs the real code; this
                 model exists to PREDICT which parts a floor asks for, to check the part geometry against the cell connectors, and to test converters.
* instances()    the part instantiation (FldCellCreateGrid 0x1599D0 / 0x1587D0): which cells instantiate which part at which world position and rotation.
* part_matrix()  the world matrix the guest gives a cloned part (RenderWare row convention): Rotate(Y, ((rot + 4) & 3) * 90 deg) then translate.
* golden_part_vertices()  Golden's AMD part in PS2 part space ((x, -y, -z) of the bone-composed vertex with the root bone skipped).
* rws_clumps() / rws_roles()  the PS2 .rws part: clump roles as FldResource_PollLoads 0x1510C0 sorts them.
* parse_map()    FIELD/MAP/F06n_00m.MAP: the fixed boards of the band-B rooms (Golden's files are byte-identical).
"""
import json
import math
import re
import struct
from pathlib import Path

HERE = Path(__file__).resolve().parent
MAP_PATH = HERE.parent / 'docs' / 'golden_mode' / 'specs' / 're' / 'golden-dungeon-floors-ps2-map.json'

NROWS, NCOLS = 0x18, 0x10          # the cell grid: 24 rows x 16 columns
CELL, ROW = 0x10, 0x100            # 16 bytes per cell, 256 per row
FSIZE = 0x18F8                     # the floor block at 0x7D2510 (cell array at +0x54, 0x1800 bytes)
CELL_UNIT = 1200.0                 # world size of one cell (FldCellCreateGrid: 1200 * column + (width - 1) * 600)
HEIGHT_UNIT = 300.0                # cell +0x5D (signed) * 300 = world Y of the part (0 in every shipped board)

_MAP = None


def load_map():
    global _MAP
    if _MAP is None:
        _MAP = json.loads(MAP_PATH.read_text(encoding='utf-8'))
    return _MAP


# ----------------------------------------------------------------------------- tables

class Tables:
    """The PS2 static tables the generator reads (SLUS_217.82 .rodata): tile table 0x5F0000 (32 x 4 bytes), 15 templates of 0x56 bytes at 0x5F0080,
    3 presets of 12 bytes at 0x5F0590, the field -> preset map at 0x5F05B8 (index = major - 0x28), step ranges at 0x5F05CE."""

    def __init__(self, tile, templates, presets, fmap, step_ranges):
        self.tile, self.templates, self.presets, self.fmap = bytes(tile), bytes(templates), bytes(presets), bytes(fmap)
        self.step_ranges = list(step_ranges)
        assert len(self.tile) == 0x80 and len(self.templates) == 15 * 0x56 and len(self.presets) == 36

    @classmethod
    def from_map(cls, m=None):
        t = (m or load_map())['ps2_tables']
        return cls(bytes.fromhex(t['tile_table_0x5F0000']), bytes.fromhex(t['templates_0x5F0080']), bytes.fromhex(t['presets_0x5F0590']),
                   bytes.fromhex(t['field_preset_map_0x5F05B8']), t['step_ranges_0x5F05D0'])

    @classmethod
    def from_elf(cls, elf):
        """Read the tables from the PS2 executable bytes (program headers give the virtual -> file mapping)."""
        phoff, = struct.unpack_from('<I', elf, 0x1C)
        phentsize, phnum = struct.unpack_from('<HH', elf, 0x2A)
        segs = []
        for i in range(phnum):
            t, off, va, _pa, fs, _ms, _fl, _al = struct.unpack_from('<8I', elf, phoff + i * phentsize)
            if t == 1:
                segs.append((va, off, fs))

        def rd(va, n):
            for v, o, s in segs:
                if v <= va < v + s:
                    return elf[o + va - v:o + va - v + n]
            raise KeyError(hex(va))
        sr = struct.unpack_from('<13h', rd(0x5F05D0, 26))
        return cls(rd(0x5F0000, 0x80), rd(0x5F0080, 15 * 0x56), rd(0x5F0590, 36), rd(0x5F05B8, 20), sr)

    def preset(self, index):
        """-> (ordinary_count, special_count, list of 10 template ids). Ordinary parts are the ones band A (auto-generated floors, majors 40..59) loads; the
        special count adds the last entry (part 4, the 4-way crossing) that only the fixed band-B rooms (majors 60..79) use."""
        p = self.presets[index * 12:index * 12 + 12]
        return p[0], p[1], list(p[2:])

    def preset_for_major(self, major):
        """Preset index for a dungeon major: band A 40..59 -> map[major - 40]; band B 60..79 -> map[major - 60] (the same floors, +20)."""
        if 40 <= major < 60:
            return self.fmap[major - 40]
        if 60 <= major < 80:
            return self.fmap[major - 60]
        raise ValueError(major)

    def load_list(self, major):
        """The part numbers the guest loads (as f<MMM>_<part>.rws members) for a dungeon major, in load order."""
        o, s, lst = self.preset(self.preset_for_major(major))
        return lst[:o] if 40 <= major < 60 else lst[:s]

    def template(self, part):
        return bytearray(self.templates[part * 0x56:(part + 1) * 0x56])


def tables_from_map():
    return Tables.from_map()


# ----------------------------------------------------------------------------- the random generator

class Rng:
    """BSD random() (degree 31, separation 3) as the PS2 game links it: srandom fills r[0] = seed, r[i] = r[i-1] * 1103515245 + 12345 (i = 1..30), the
    front pointer starts at r[3] and the rear at r[0], 310 draws are discarded; random() adds the rear word into the front word and returns it >> 1."""

    def __init__(self, seed):
        s = [0] * 31
        s[0] = seed & 0xFFFFFFFF
        for i in range(1, 31):
            s[i] = (s[i - 1] * 0x41C64E6D + 0x3039) & 0xFFFFFFFF
        self.s, self.f, self.r = s, 3, 0
        for _ in range(0x136):
            self.next()

    def next(self):
        s = self.s
        s[self.f] = (s[self.f] + s[self.r]) & 0xFFFFFFFF
        v = s[self.f]
        self.f += 1
        if self.f >= 31:
            self.f = 0
            self.r += 1
        else:
            self.r += 1
            if self.r >= 31:
                self.r = 0
        return v >> 1


def s8(b):
    return b - 256 if b > 127 else b


# ----------------------------------------------------------------------------- the board generator

class Board:
    """Cell memory + generator state. Cell (row, col) field k lives at PAD + row * 0x100 + col * 0x10 + k with k in 0x54..0x63:
    0x54 occupancy (0 free, 1 part cell, 2 border / clearance), 0x55 flags (low nibble non-zero = anchor cell of a part: 1 + the template's flag bits;
    0x10 / 0x20 / 0x30 come from the template), 0x56 u16 instance handle (instantiation), 0x58 part number (= template id = part rws minor), 0x59 rotation 0..3,
    0x5A / 0x5B part width / height in cells, 0x5C instantiated flag, 0x5D signed height step (never written by the generator), 0x5E connector byte,
    0x5F second tile byte. Connector byte: low nibble = passages inside the cell, high nibble = exits to the neighbour cell; bit values N = 1, W = 2, S = 4,
    E = 8 (N = row - 1 = world -Z, W = -X). The floor header shares the block: +0x44 / +0x45 goal column / row, +0x46 / +0x47 start column / row,
    +0x49 start rotation, +0x4A / +0x4B minimum / maximum cell count. Neighbour reads that fall outside the grid read these bytes too (kept: PAD gives the same layout)."""
    PAD = 0x200

    def __init__(self, tables, major):
        self.t = tables
        self.major = major
        self.m = bytearray(self.PAD + FSIZE + self.PAD)
        self.cnt = dict(area=0, placed=0, id2=0, big=0, tries=0)
        self.fail = 0
        self.preset = 0
        self.rng = None
        self.attempts = 0

    # ---- cell access
    def a(self, row, col, k=0):
        return self.PAD + row * ROW + col * CELL + k

    def g(self, row, col, k):
        return self.m[self.a(row, col, k)]

    def sset(self, row, col, k, v):
        self.m[self.a(row, col, k)] = v & 0xFF

    def head(self, off):
        return self.m[self.PAD + off]

    def set_head(self, off, v):
        self.m[self.PAD + off] = v & 0xFF

    # ---- 0x156800: build the template's 3x3 cell bytes from the tile table and rotate it
    def template(self, part, rot):
        tp = self.t.template(part)
        for r in range(3):
            for c in range(3):
                o = 0x32 + r * 12 + c * 4
                ti = tp[4 + r * 3 + c]
                tp[o:o + 4] = self.t.tile[ti * 4:ti * 4 + 4]
        k = rot
        w, h = tp[1], tp[2]
        if w == 2 and h == 2:
            for _ in range(k):
                old = (bytes(tp[0x32:0x36]), bytes(tp[0x36:0x3A]), bytes(tp[0x3E:0x42]), bytes(tp[0x42:0x46]))
                tp[0x32:0x36], tp[0x36:0x3A], tp[0x42:0x46], tp[0x3E:0x42] = old[1], old[3], old[2], old[0]
                f = (tp[0xD], tp[0xE], tp[0x11], tp[0x10])
                tp[0xD], tp[0xE], tp[0x11], tp[0x10] = f[1], f[2], f[3], f[0]
        elif w == 3 and h == 3:
            ring = [0x32, 0x36, 0x3A, 0x46, 0x52, 0x4E, 0x4A, 0x3E]
            fring = [0xD, 0xE, 0xF, 0x12, 0x15, 0x14, 0x13, 0x10]
            for _ in range(2 * k):
                vals = [bytes(tp[o:o + 4]) for o in ring]
                for i, o in enumerate(ring):
                    tp[o:o + 4] = vals[(i + 1) % 8]
                fv = [tp[o] for o in fring]
                for i, o in enumerate(fring):
                    tp[o] = fv[(i + 1) % 8]
        for r in range(3):
            for c in range(3):
                o = 0x32 + r * 12 + c * 4
                for bo in (o, o + 1):
                    b = tp[bo]
                    lo = (b & 0xF) << k
                    hi = ((b & 0xF0) >> 4) << k
                    tp[bo] = (((lo & 0xF) | (lo >> 4)) | ((((hi & 0xF) | (hi >> 4)) << 4) & 0xFF)) & 0xFF
        if w == 2 and h == 2:
            if k == 3:
                tp[0x16], tp[0x17] = 0xFF, 0xFE
            elif k == 2:
                tp[0x16], tp[0x17] = 0xFF, 0xFF
            elif k == 1:
                tp[0x16], tp[0x17] = 0xFE, 0xFF
        outer = [0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x21, 0x26, 0x2B, 0x30, 0x2F, 0x2E, 0x2D, 0x2C, 0x27, 0x22, 0x1D]
        for _ in range(4 * k):
            vals = [tp[o] for o in outer]
            for i, o in enumerate(outer):
                tp[o] = vals[(i + 1) % 16]
        inner = [0x1E, 0x1F, 0x20, 0x25, 0x2A, 0x29, 0x28, 0x23]
        for _ in range(2 * k):
            vals = [tp[o] for o in inner]
            for i, o in enumerate(inner):
                tp[o] = vals[(i + 1) % 8]
        return tp

    # ---- 0x156CF0: can the template sit here (shifting up to w-1 columns left and h-1 rows up)? -> (ok, col, row)
    def fit(self, tp, col, row):
        w, h = tp[1], tp[2]
        ox, oy = s8(tp[0x16]), s8(tp[0x17])
        rshift, r0 = 0, row
        while True:
            if rshift >= h:
                return (0, col, row)
            cshift, c0 = 0, col
            while True:
                if cshift >= w:
                    rshift += 1
                    r0 -= 1
                    break
                if self._mask_blocked(tp, ox, oy, c0, r0):
                    cshift += 1
                    c0 -= 1
                    continue
                return (1, c0, r0) if self._edges_ok(tp, w, h, c0, r0) else (0, col, row)

    def _mask_blocked(self, tp, ox, oy, c0, r0):
        for my in range(5):
            for mx in range(5):
                mv = tp[0x18 + my * 5 + mx]
                if mv == 0:
                    continue
                cc, rr = ox + c0 + mx, oy + r0 + my
                if mv == 1 and self.g(rr, cc, 0x54) != 0:
                    return True
                if mv == 2 and (self.g(rr, cc, 0x54) == 1
                                or (self.g(rr, cc + 1, 0x54) == 1 and self.g(rr, cc + 1, 0x5E) & 0x20)
                                or (self.g(rr, cc - 1, 0x54) == 1 and self.g(rr, cc - 1, 0x5E) & 0x80)
                                or (self.g(rr + 1, cc, 0x54) == 1 and self.g(rr + 1, cc, 0x5E) & 0x10)
                                or (self.g(rr - 1, cc, 0x54) == 1 and self.g(rr - 1, cc, 0x5E) & 0x40)):
                    return True
        return False

    def _edges_ok(self, tp, w, h, c0, r0):
        for ty in range(h):
            rr = r0 + ty
            for tx in range(w):
                cc = c0 + tx
                eb = tp[0x32 + ty * 12 + tx * 4]
                if (rr == 0x16 and eb & 0x40) or (rr == 1 and eb & 0x10) or (cc == 0xE and eb & 0x80) or (cc == 1 and eb & 0x20):
                    return False
                for (dr, dc, need, opp) in ((-1, 0, 0x10, 0x40), (0, -1, 0x20, 0x80), (1, 0, 0x40, 0x10), (0, 1, 0x80, 0x20)):
                    if self.g(rr + dr, cc + dc, 0x54) != 0:
                        if self.g(rr + dr, cc + dc, 0x5E) & opp:
                            if not eb & need:
                                return False
                        elif eb & need:
                            return False
        return True

    # ---- 0x157310: put the template on the board
    def place(self, tp, col, row, rot):
        w, h = tp[1], tp[2]
        ox, oy = s8(tp[0x16]), s8(tp[0x17])
        if col + w - 1 >= 0x10 or row + h - 1 >= 0x18:
            raise AssertionError('k_fldDungeon.c 0x20B/0x20C')
        self.sset(row, col, 0x55, 1)
        placed = False
        for ty in range(h):
            for tx in range(w):
                if self.g(row + ty, col + tx, 0x54) == 0 and tp[0x18 + (tx - ox) + (ty - oy) * 5] == 1:
                    rr, cc = row + ty, col + tx
                    self.sset(rr, cc, 0x54, 1)
                    self.sset(rr, cc, 0x55, self.g(rr, cc, 0x55) | tp[0xD + tx + ty * 3])
                    self.sset(rr, cc, 0x5E, tp[0x32 + ty * 12 + tx * 4])
                    self.sset(rr, cc, 0x5A, w)
                    self.sset(rr, cc, 0x5B, h)
                    self.sset(rr, cc, 0x58, tp[0])
                    self.sset(rr, cc, 0x59, rot)
                    self.sset(rr, cc, 0x5F, tp[0x33 + ty * 12 + tx * 4])
                    placed = True
        if placed:
            for my in range(5):
                for mx in range(5):
                    rr, cc = oy + row + my, ox + col + mx
                    if rr < 0x18 and cc < 0x10 and self.g(rr, cc, 0x54) == 0 and tp[0x18 + mx + my * 5] != 0:
                        self.sset(rr, cc, 0x54, 2)
        self.cnt['placed'] += 1
        if tp[0] == 2:
            self.cnt['id2'] += 1
        if tp[0] > 8:
            self.cnt['big'] += 1
        self.cnt['area'] += w * h

    # ---- 0x157700: bounded flood over the low-nibble passages; res[0] = met a part 2, res[1] = met a part > 8
    def flood(self, col, row, frm, depth, limit, res):
        if not depth < limit or self.g(row, col, 0x54) != 1:
            return
        e = (~frm & 0xFF) & self.g(row, col, 0x5E)
        pid = self.g(row, col, 0x58)
        if pid == 2:
            res[0] = 1
        if pid > 8:
            res[1] = 1
        keep = pid in (7, 8) and limit == 4
        if e & 1:
            self.flood(col, row - 1, 4, depth + 1, limit, res)
        if e & 2:
            self.flood(col - 1, row, 8, depth if keep else depth + 1, limit, res)
        if e & 4:
            self.flood(col, row + 1, 1, depth + 1, limit, res)
        if e & 8:
            self.flood(col + 1, row, 2, depth if keep else depth + 1, limit, res)

    # ---- 0x1579B0: fill the neighbour cell (col, row) that the cell (scol, srow) opens to
    def grow(self, col, row, scol, srow):
        if not (self.g(row, col, 0x54) == 0 and self.fail != 1):
            return
        ordn, _spec, lst = self.t.preset(self.preset)
        if col == self.head(0x46) and row == self.head(0x47):
            rot = self.head(0x49)
            tp = self.template(lst[ordn - 1], rot)
            self.place(tp, col, row, rot)
            self.expand(tp, col, row)
            return
        self.cnt['tries'] = 0
        flag_a = flag_b = 0
        big = self.major in (0x2E, 0x42, 0x2C, 0x40)      # floors 44 and 46 (and their band-B twins) force part 1 / 2 more often
        while True:
            self.cnt['tries'] += 1
            if self.cnt['tries'] >= 0x33:
                self.fail = 1
                return
            res = [flag_a, flag_b]
            if scol == col and srow < row:
                self.flood(col, row - 1, 4, 0, 5, res)
            if scol < col and srow == row:
                self.flood(col - 1, row, 8, 0, 5, res)
            if scol == col and row < srow:
                self.flood(col, row + 1, 1, 0, 5, res)
            if col < scol and srow == row:
                self.flood(col + 1, row, 2, 0, 5, res)
            flag_a, flag_b = res
            sid = self.g(srow, scol, 0x58)
            if sid == 3 and big:
                flag_a = 1
            tidx = rot = None
            if self.rng.next() % 100 < 0x1E and flag_a == 0:
                tidx, rot = 1, self.rng.next() & 3
            elif sid == 2 and big:
                tidx, rot = 0, self.rng.next() & 3
            elif self.preset == 0 and sid == 2:
                tidx, rot = 0, self.rng.next() & 3
            elif sid >= 9:
                tidx = self.rng.next() % (ordn - 2)
                if self.preset == 0:
                    tidx = 0
                rot = self.rng.next() & 3
                if lst[tidx] == 6:
                    tidx = None
            else:
                tidx = self.rng.next() % (ordn - 2)
                if self.preset != 0 or (self.head(0x4A) >> 1) <= self.cnt['area'] or (tidx != 3 and tidx != 6):
                    if self.rng.next() % 100 < 0x32 and flag_b == 0:
                        tidx = ordn - 2
                    rot = self.rng.next() & 3
                    if not (lst[tidx] != 6 and not (tidx == 1 and flag_a == 1) and not (sid == 3 and lst[tidx] == 3)
                            and not (sid == 7 and lst[tidx] == 7) and not (sid == 8 and lst[tidx] == 8)):
                        tidx = None
                else:
                    tidx = None
            if tidx is None:
                continue
            placed = False
            for _ in range(4):
                tp = self.template(lst[tidx], rot)
                ok, pc, pr = self.fit(tp, col, row)
                if ok:
                    self.place(tp, pc, pr, rot)
                    placed, col, row = True, pc, pr
                    break
                rot = (rot + 1) % 4
            if placed:
                self.expand(tp, col, row)
                return
            if tidx == 1:
                flag_a = 1
            if ordn - 2 <= tidx:
                flag_b = 1

    def expand(self, tp, col, row):
        for ty in range(tp[2]):
            rr = row + ty
            for tx in range(tp[1]):
                cc = col + tx
                for d, (dr, dc) in enumerate(((-1, 0), (0, -1), (1, 0), (0, 1))):
                    if self.g(rr, cc, 0x5E) & (1 << (d + 4)):
                        self.grow(cc + dc, rr + dr, cc, rr)

    # ---- 0x1582F0: the driver. amin / amax are DUNGEON.BIN row bytes +8 / +9 (cell count bounds); floor_index = major - 0x28.
    def generate(self, floor_index, seed, amin, amax):
        self.rng = Rng(seed)
        self.set_head(0x4A, amin)
        self.set_head(0x4B, amax)
        self.preset = self.t.fmap[floor_index]
        ordn, _spec, lst = self.t.preset(self.preset)
        self.attempts, self.fail = 0, 1
        while self.fail == 1:
            self.attempts += 1
            self.fail = 0
            self.cnt.update(area=0, placed=0, id2=0, big=0)
            self.set_head(0x44, 0)
            self.set_head(0x45, 0)
            for i in range(self.PAD + 0x54, self.PAD + 0x54 + 0x1800):
                self.m[i] = 0
            for i in range(NCOLS):
                self.sset(0, i, 0x54, 2)
                self.sset(23, i, 0x54, 2)
            for i in range(NROWS):
                self.sset(i, 0, 0x54, 2)
                self.sset(i, 15, 0x54, 2)
            while True:
                sc = self.rng.next() % 0xB + 2
                sr = self.rng.next() % 0x13 + 2
                rot = self.rng.next() & 3
                self.set_head(0x46, sc)
                self.set_head(0x47, sr)
                self.set_head(0x49, rot)
                ok, c, r = self.fit(self.template(lst[ordn - 1], rot), sc, sr)
                if ok:
                    break
            self.set_head(0x46, c)
            self.set_head(0x47, r)
            self.grow(c, r, 0, 0)
            best, bc, br = 0, 0, 0
            for rr in range(NROWS):
                for cc in range(NCOLS):
                    if self.g(rr, cc, 0x54) == 1 and self.g(rr, cc, 0x58) == 5:
                        d = abs(c - cc) + abs(r - rr)
                        if best < d:
                            best, bc, br = d, cc, rr
            if best:
                self.set_head(0x44, bc)
                self.set_head(0x45, br)
                self.sset(br, bc, 0x58, 6)         # the farthest dead end becomes part 6 (the stairs up)
            else:
                self.fail = 1
            if self.cnt['id2'] == 0 or self.cnt['big'] < 2:
                self.fail = 1
            if self.head(0x4B) < self.cnt['area'] or self.cnt['area'] < self.head(0x4A):
                self.fail = 1
        return self

    @classmethod
    def from_map_bytes(cls, tables, major, data):
        """A fixed band-B board: FIELD/MAP/F06n_00m.MAP = u32 header ((room << 16) | 0x3C..0x44), then the 0x1800 cell bytes (the memcpy of the step loader), then zero padding."""
        b = cls(tables, major)
        b.m[b.PAD + 0x54:b.PAD + 0x54 + 0x1800] = data[4:4 + 0x1800]
        b.preset = tables.fmap[major - 60]
        return b

    # ---- results
    @property
    def start(self):
        return (self.head(0x46), self.head(0x47))

    @property
    def goal(self):
        return (self.head(0x44), self.head(0x45))

    def instances(self):
        """FldCellCreateGrid 0x1599D0 / 0x1587D0 over the finished board: every cell with occupancy 1 and a non-zero low flag nibble instantiates one part.
        -> [dict(part, col, row, w, h, rot, x, y, z, angle)] in row-major order (the instantiation order). x = 1200 * col + (w - 1) * 600 (the centre of the
        footprint, cell centres at multiples of 1200), z likewise with row and h, y = 300 * the signed cell +0x5D, angle = ((rot + 4) & 3) * 90 degrees about +Y."""
        out = []
        for r in range(NROWS):
            for c in range(NCOLS):
                if self.g(r, c, 0x54) == 1 and self.g(r, c, 0x55) & 0xF:
                    w, h, rot = self.g(r, c, 0x5A), self.g(r, c, 0x5B), self.g(r, c, 0x59)
                    out.append(dict(part=self.g(r, c, 0x58), col=c, row=r, w=w, h=h, rot=rot,
                                    x=CELL_UNIT * c + (w - 1) * 600.0, y=HEIGHT_UNIT * s8(self.g(r, c, 0x5D)), z=CELL_UNIT * r + (h - 1) * 600.0,
                                    angle=((rot + 4) & 3) * 90.0))
        return out

    def occupied(self):
        return {(r, c) for r in range(NROWS) for c in range(NCOLS) if self.g(r, c, 0x54) == 1}


def check_board(b):
    """Connector consistency of a finished board: an exit bit (high nibble) of a cell must meet the opposite exit bit of the neighbour cell, and a cell without
    the bit must not face an exit - except between two cells of the same multi-cell part (templates 2, 7..14 carry exits that point into their own part).
    -> list of problems. Fixed boards may carry exits at the outer grid edge (the door that leaves the floor)."""
    cells = b.occupied()
    errs = []

    def same_part(a, n):
        pa, pn = b.g(a[0], a[1], 0x58), b.g(n[0], n[1], 0x58)
        return (pa == pn or {pa, pn} == {5, 6}) and b.g(a[0], a[1], 0x59) == b.g(n[0], n[1], 0x59) and (b.g(a[0], a[1], 0x5A) > 1 or b.g(a[0], a[1], 0x5B) > 1)
    for (r, c) in sorted(cells):
        e = b.g(r, c, 0x5E)
        for d, (dr, dc, opp) in enumerate(((-1, 0, 0x40), (0, -1, 0x80), (1, 0, 0x10), (0, 1, 0x20))):
            n = (r + dr, c + dc)
            if n in cells and same_part((r, c), n):
                continue
            has = bool(e & (0x10 << d))
            if has and (n not in cells or not b.g(n[0], n[1], 0x5E) & opp):
                errs.append(('exit-unmatched', r, c, d))
            if not has and n in cells and b.g(n[0], n[1], 0x5E) & opp:
                errs.append(('neighbour-exit-into-wall', r, c, d))
    return errs


# ----------------------------------------------------------------------------- placement matrices (RenderWare row convention: v' = v * M)

def rot_y_rows(angle_deg):
    """RwMatrixRotate(Y axis (0,1,0), angle): right = (cos, 0, -sin), up = (0, 1, 0), at = (sin, 0, cos). Positive angles turn -Z (north) toward -X (west),
    which is the same turn as the connector rotation (N -> W -> S -> E) of Board.template()."""
    c, s = math.cos(math.radians(angle_deg)), math.sin(math.radians(angle_deg))
    return [[c, 0.0, -s], [0.0, 1.0, 0.0], [s, 0.0, c]]


def part_matrix(inst):
    """The world matrix of a cloned part instance (an instances() row): rows of the 3x3 (right, up, at) and the position. What the guest does: clone the
    resource clump, rotate every frame about +Y by the angle (post-concat, so child offsets turn with it), then add the position to every frame position."""
    return rot_y_rows(inst['angle']), (inst['x'], inst['y'], inst['z'])


def apply_rows(rows, pos, v):
    return tuple(v[0] * rows[0][i] + v[1] * rows[1][i] + v[2] * rows[2][i] + pos[i] for i in range(3))


def golden_to_ps2_part(v):
    """Golden part space (AMD bone-composed, root bone skipped) -> PS2 part space: (x, -y, -z), a half turn about X (determinant +1: no winding change).
    The skipped root bone is Golden's own Rz(pi) basis change, which together with the flip is the same as Golden's world position times Ry(pi)."""
    return (v[0], -v[1], -v[2])


def part_footprint(tables, part):
    t = tables.template(part)
    return t[1], t[2]


# ----------------------------------------------------------------------------- which parts, which Golden members

def golden_arc_index(parts_sorted, part):
    """Golden splits a floor's parts over field/pack/f<MMM>_000/001/002.arc by position in the SORTED part list modulo 3 (verified on floors 40..49)."""
    return parts_sorted.index(part) % 3


def golden_members(major, part, parts_sorted):
    """-> dict(arc, scenery, hit, camera) for the part's Golden files: scenery f<MMM>_<PPP>.AMD (PS2 untagged big clump = the visible object clump), hit
    h<MMM>_<PPP>.AMD (PS2 first untagged clump = the main slot: collision), camera h<MMM>_<PPP>_cam.AMD (PS2 per4CameraCollis: none in dungeon parts)."""
    n = 40 + (major - 40) % 20 if 40 <= major < 80 else major
    arc = 'field/pack/f%03d_%03d.arc' % (n, golden_arc_index(parts_sorted, part))
    return dict(arc=arc, scenery='f%03d_%03d.AMD' % (n, part), hit='h%03d_%03d.AMD' % (n, part), camera='h%03d_%03d_cam.AMD' % (n, part))


def part_pack_major(major):
    """Band B majors (60..79) read their parts from the pack of major - 20 (QueueFieldResources: var17 = major - 0x14)."""
    return major - 20 if 60 <= major < 80 else major


# ----------------------------------------------------------------------------- PS2 side: .rws part

def _chunks(d, o, end):
    while o + 12 <= end:
        t, s, v = struct.unpack_from('<III', d, o)
        yield t, o, s
        o += 12 + s


def rws_clumps(r):
    """P01 member f<MMM>_<PPP>.rws (RW 3.7 stream) -> [dict(frames=[(rot9, pos3, parent)], atomics=[(frame, geom)], geoms=[[(x, y, z)] or None], tags=set())]
    in stream order. Geometry positions are read for non-native geometries only (every dungeon part is one). tags are the material user-data keys the loader
    sorts on (per3ShadowCollis / per4CameraCollis)."""
    out = []
    for t, o, s in _chunks(r, 0, len(r)):
        if t != 0x10:
            continue
        b = r[o:o + 12 + s]
        c = dict(frames=[], atomics=[], geoms=[], tags=set(x.decode() for x in re.findall(rb'per[34](?:ShadowCollis|CameraCollis)', b)))
        for t2, p, ss in _chunks(b, 12, len(b)):
            if t2 == 0xE:
                nf, = struct.unpack_from('<I', b, p + 24)
                for i in range(nf):
                    q = p + 28 + i * 56
                    c['frames'].append((struct.unpack_from('<9f', b, q), struct.unpack_from('<3f', b, q + 36), struct.unpack_from('<i', b, q + 48)[0]))
            elif t2 == 0x1A:
                for t3, w, s3 in _chunks(b, p + 12 + 16, p + 12 + ss):
                    if t3 != 0xF:
                        continue
                    fl, nt, nv, _nm = struct.unpack_from('<4I', b, w + 24)
                    q, arr = w + 24 + 16, None
                    if not fl & 0x01000000:
                        if fl & 8:
                            q += 4 * nv
                        ntex = ((fl >> 16) & 0xFF) or (2 if fl & 0x80 else 1 if fl & 4 else 0)
                        q += 8 * nv * ntex + 8 * nt
                        has_pos, _has_nrm = struct.unpack_from('<II', b, q + 16)
                        q += 24
                        if has_pos:
                            arr = [struct.unpack_from('<3f', b, q + 12 * i) for i in range(nv)]
                    c['geoms'].append(arr)
            elif t2 == 0x14:
                fi, gi, _fl, _ = struct.unpack_from('<4I', b, p + 24)
                c['atomics'].append((fi, gi))
        out.append(c)
    return out


def rws_roles(clumps):
    """The slot each clump lands in (FldResource_PollLoads 0x1510C0): per3ShadowCollis -> 'shadow' (+0x10), per4CameraCollis -> 'camera' (+0x14), the first
    other clump -> 'main' (+0x8 / +0xC, the hit volume; not drawn in the plain field state), every further one -> 'object' (+0x1C.. list: the visible
    scenery, drawn). Order of the list = stream order."""
    roles, seen = [], False
    for c in clumps:
        if 'per3ShadowCollis' in c['tags']:
            roles.append('shadow')
        elif 'per4CameraCollis' in c['tags']:
            roles.append('camera')
        elif not seen:
            roles.append('main')
            seen = True
        else:
            roles.append('object')
    return roles


def _frame_world(c, i):
    chain = []
    while 0 <= i < len(c['frames']):
        chain.append(i)
        i = c['frames'][i][2]
    rows, pos = [[1.0, 0, 0], [0, 1.0, 0], [0, 0, 1.0]], [0.0, 0.0, 0.0]
    for i in chain:                       # local first, then parents (row vectors: v * local * parent)
        r, p, _ = c['frames'][i]
        lr = [list(r[0:3]), list(r[3:6]), list(r[6:9])]
        newr = [[sum(rows[a][k] * lr[k][b] for k in range(3)) for b in range(3)] for a in range(3)]
        pos = [sum(pos[k] * lr[k][b] for k in range(3)) + p[b] for b in range(3)]
        rows = newr
    return rows, pos


def rws_world_vertices(c):
    """Every atomic's geometry positions through its frame chain -> list of (x, y, z)."""
    out = []
    for fi, gi in c['atomics']:
        g = c['geoms'][gi] if gi < len(c['geoms']) else None
        if g is None:
            continue
        rows, pos = _frame_world(c, fi)
        out.extend(apply_rows(rows, pos, v) for v in g)
    return out


# ----------------------------------------------------------------------------- Golden side: AMD part

SZ = {0: 0, 1: 1, 2: 2, 3: 4}


def _amd_members(d):
    n, o, out = struct.unpack_from('<I', d, 4)[0], 8, []
    for _ in range(n):
        name = d[o:o + 16].split(b'\0')[0].decode('latin1')
        _t, ln = struct.unpack_from('<II', d, o + 16)
        out.append((name, d[o + 24:o + 24 + ln]))
        o += 24 + ln
    return out


def _gmo_walk(g, o, end, depth=0):
    while o + 8 <= end:
        t, h = struct.unpack_from('<HH', g, o)
        s = struct.unpack_from('<I', g, o + 4)[0]
        if h == 0 and t & 0x8000:
            yield (depth, 'cmd', t, o, s, None, 0, 0, 0)
            o += s
            continue
        if s < 16:
            return
        c, a = struct.unpack_from('<II', g, o + 8)
        name = g[o + 16:o + h].split(b'\0')[0].decode('latin1')
        yield (depth, 'blk', t, o, s, name, h, a, c)
        yield from _gmo_walk(g, o + c, o + s, depth + 1)
        o += s


def _euler_rows(ex, ey, ez):
    """Rx(ex) . Rz(ez) . Ry(ey) with the row-convention elementary rotations (the order the field-object spec measured on 88 PS2 objects)."""
    cx, sx, cy, sy, cz, sz = math.cos(ex), math.sin(ex), math.cos(ey), math.sin(ey), math.cos(ez), math.sin(ez)
    rx = [[1, 0, 0], [0, cx, sx], [0, -sx, cx]]
    ry = [[cy, 0, -sy], [0, 1, 0], [sy, 0, cy]]
    rz = [[cz, sz, 0], [-sz, cz, 0], [0, 0, 1]]

    def mm(a, b):
        return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    return mm(mm(rx, rz), ry)


def amd_bones(amd):
    """AMD -> (MODEL_DATA bytes, [dict(name, t, e, s, parent)]) in file order; parent = bone index or None for the root bone."""
    gm = dict(_amd_members(amd))['MODEL_DATA']
    rs = struct.unpack_from('<I', gm, 20)[0]
    bones, cur = [], None
    for dep, kind, t, p, s, name, h, a, c in _gmo_walk(gm, 16, 16 + rs):
        if kind == 'blk' and t == 4:
            cur = dict(name=name, t=(0.0, 0.0, 0.0), e=(0.0, 0.0, 0.0), s=(1.0, 1.0, 1.0), parent=None)
            bones.append(cur)
        elif kind == 'cmd' and cur is not None and dep == 3:
            if t == 0x8048:
                cur['t'] = struct.unpack_from('<3f', gm, p + 8)
            elif t == 0x8049:
                cur['e'] = struct.unpack_from('<3f', gm, p + 8)
            elif t == 0x804C:
                cur['s'] = struct.unpack_from('<3f', gm, p + 8)
            elif t == 0x8041:
                cur['parent'] = struct.unpack_from('<I', gm, p + 8)[0] & 0xFFF
    return gm, bones


def amd_arrays(amd):
    """AMD -> [(part name, [(x, y, z)])]: the dequantised positions of every vertex array block ('<bone>_<n>_Part' owns the array of '<bone>_Bone')."""
    gm = dict(_amd_members(amd))['MODEL_DATA']
    rs = struct.unpack_from('<I', gm, 20)[0]
    out, stack, part = [], {}, None
    for dep, kind, t, p, s, name, h, a, c in _gmo_walk(gm, 16, 16 + rs):
        for d in [d for d in stack if d > dep]:
            del stack[d]
        if kind == 'blk' and t == 5:
            part = name
        if kind == 'cmd' and t == 0x8015:
            mask = struct.unpack_from('<I', gm, p + 8)[0]
            if mask & 0x180:
                v = struct.unpack_from('<6f', gm, p + 12)
                stack[dep] = (v[:3], v[3:])
        if kind == 'blk' and t == 7:
            fmt, nv, _aux, extra = struct.unpack_from('<4I', gm, p + h)
            uv, col, nor, pos, wt = fmt & 3, (fmt >> 2) & 7, (fmt >> 5) & 3, (fmt >> 7) & 3, (fmt >> 9) & 3
            wcount = ((fmt >> 14) & 7) + 1 if wt else 0
            o, maxw, offs = 0, 1, {}

            def al(o, w):
                return (o + w - 1) // w * w
            if wt:
                w = SZ[wt]; o = al(o, w); o += w * wcount; maxw = max(maxw, w)
            if uv:
                w = SZ[uv]; o = al(o, w); o += w * 2 * (1 + extra); maxw = max(maxw, w)
            if col:
                w = 2 if col in (4, 5, 6) else 4; o = al(o, w); o += w; maxw = max(maxw, w)
            if nor:
                w = SZ[nor]; o = al(o, w); o += w * 3; maxw = max(maxw, w)
            if not pos:
                continue
            w = SZ[pos]; o = al(o, w); po = o; o += w * 3; maxw = max(maxw, w)
            stride = al(o, maxw)
            data = gm[p + a:p + c]
            if len(data) < stride * nv:
                continue
            q = None
            for d in sorted(stack, reverse=True):
                if d <= dep:
                    q = stack[d]
                    break
            off, sc = q if q else ((0, 0, 0), (1, 1, 1))
            pts = []
            for i in range(nv):
                base = i * stride + po
                if pos == 2:
                    raw = [x / 32768.0 for x in struct.unpack_from('<3h', data, base)]
                elif pos == 1:
                    raw = [x / 128.0 for x in struct.unpack_from('<3b', data, base)]
                else:
                    raw = list(struct.unpack_from('<3f', data, base))
                pts.append(tuple(raw[k] * sc[k] + off[k] for k in range(3)))
            out.append((part, pts))
    return out


def golden_part_vertices(amd):
    """Golden AMD part -> [(part name, [(x, y, z)])] in PS2 part space: each array through its bone chain (the root bone, which has no parent, is skipped),
    then golden_to_ps2_part()."""
    _gm, bones = amd_bones(amd)
    byname = {b['name'][:-5]: i for i, b in enumerate(bones) if b['name'].endswith('_Bone')}
    out = []
    for part, pts in amd_arrays(amd):
        i = byname.get(part.rsplit('_', 2)[0])
        chain = []
        while i is not None and bones[i]['parent'] is not None and len(chain) < 32:
            chain.append(i)
            i = bones[i]['parent']
        conv = []
        for v in pts:
            for bi in chain:                  # leaf first: v * L(leaf) * L(parent) ...
                b = bones[bi]
                rr = _euler_rows(*b['e'])
                v = tuple(sum(v[k] * b['s'][k] * rr[k][j] for k in range(3)) + b['t'][j] for j in range(3))
            conv.append(golden_to_ps2_part(v))
        out.append((part, conv))
    return out


def voxel_set(points, cell=25.0):
    return {tuple(int(round(c / cell)) for c in p) for p in points}


def jaccard(a, b):
    return len(a & b) / max(1, len(a | b))


# ----------------------------------------------------------------------------- DUNGEON.BIN rows

def dungeon_rows(data):
    """FIELD/TABLE/DUNGEON.BIN (16-byte rows) -> [dict(step, major, minor, amin, amax, flags, tail)]; the row index is the dungeon step (FldStepIndex)."""
    out = []
    for i in range(len(data) // 16):
        r = data[i * 16:i * 16 + 16]
        major, minor = struct.unpack_from('<HH', r, 0)
        out.append(dict(step=i, major=major, minor=minor, amin=r[8], amax=r[9], flags=struct.unpack_from('<H', r, 10)[0], tail=r[12:16].hex()))
    return out


def step_dungeon(tables, step):
    """FUN_0015A6B0 / 0015A7C0: step -> (dungeon number 1.., floor slot 0..19) using the ranges at 0x5F05D0 (first dungeon = steps 6..20), or None."""
    n = 0
    while n < len(tables.step_ranges) and tables.step_ranges[n] >= 0 and step >= tables.step_ranges[n]:
        n += 1
    if n == 0:
        return None
    return n, step - ([0] + tables.step_ranges)[n]
