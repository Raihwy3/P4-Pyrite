#!/usr/bin/env python3
"""docs/golden_mode/specs/re/fld-data-task-golden-vs-ps2.md and golden-fld-data-ps2-map.json: the PS2 field data task (k_fldData.c, task function 0x15D730)
read list, the FLD_SMAP.BIN texture archive (PS2 kind-1 archive of 24 TMX0 vs Golden's PAK v2 of 30) with the converter `golden_to_ps2_fld_smap`, and the
layout checks of COMUTBL.BIN (0x84-byte rows), ENEMY.BIN (12 rows of 0x40 + one of 0x20) and DUNGEON.BIN (0x10-byte rows) with the PS2 loaders' bounds.
Reads only committed documents. When the environment names the owner's files (P4PC_FLD_DIR = a directory with ps2_*.bin / gold_*.bin as written by the
measurement script) the checks are also run on them."""
import hashlib
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-fld-data-ps2-map.json'
DOC = RE_DIR / 'fld-data-task-golden-vs-ps2.md'

ENTRY = 0x100
ALIGN = 0x40
TMX_HEADER = 0x40
PSM_BYTES = {0x13: 1.0, 0x14: 0.5}

# k_fldData.c task function 0x15D730, state 0 (the acquires, in code order: (name, kind, how the data is used))
FLD_DATA_READS = [
    ('field/base.RMD', 0, 'model from memory: mdlCreateModelObjectFromMemory(4, 2000, ptr, size)'),
    ('field/fld_smap.bin', 1, 'archive of 30 named TMX0 textures, uploaded by name (0x4667D0 x30)'),
    ('field/script/field.bf', 0, 'copied into a heap block of its own size (DAT_00764374/70)'),
    ('field/table/dungeon.bin', 0, 'copied to the fixed buffer 0x7E3720; assert size <= 0xBFF (line 0xB3, a no-op in retail)'),
    ('sound/v490001.afs', 0, 'sound bank by name via 0x45B1C0(task, 6, buffer, name)'),
    ('field/fldEff_rainA.tmx', 0, 'raw file, copied by the effect code'),
    ('field/fldEff_rainB.tmx', 0, ''),
    ('field/fldEff_tvA.tmx', 0, ''),
    ('field/fldEff_tvB.tmx', 0, ''),
    ('field/script/support.bf', 0, 'copied to a heap block (DAT_0076436c/68)'),
    ('field/F_ICON01.EPL', 0, ''), ('field/F_ICON02.EPL', 0, ''), ('field/F_ICON03.EPL', 0, ''),
]
# loaded by their own helpers, only if the file exists (0x454570 existence test: absent = skipped, treated as loaded)
FLD_DATA_OPTIONAL = [('field/table/comutbl.bin', 0x15CF70, 'k_fldNpcTable.c'), ('field/table/enemy.bin', 0x161510, 'k_enemy.c')]

# the 30 names of the table at 0x5F0C10 (each uploaded as 'field/<name>', 0x4667D0 with the full path)
PS2_SMAP_NAMES = ['smap01.tmx', 'smap02.tmx', 'smap02_01.tmx', 'smap02_02.tmx', 'smap03.tmx', 'smap04.tmx', 'smap05.tmx', 'smap06.tmx', 'smap07.tmx',
                  'smap08.tmx', 'smap09.tmx', 'smap09_01.tmx', 'smap09_02.tmx', 'smap10.tmx', 'smap10_01.tmx', 'smap10_02.tmx', 'smap11.tmx',
                  'smap11_01.tmx', 'smap11_02.tmx', 'smap12.tmx', 'smap12_01.tmx', 'smap12_02.tmx', 'smap13.tmx', 'smap13_01.tmx', 'smap13_02.tmx',
                  'smap13_03.tmx', 'smap14.tmx', 'smap14_01.tmx', 'smap14_02.tmx', 'smap14_03.tmx']
COMU_ROW = 0x84        # k_fldNpcTable.c: count = size / 0x84 (0x15D000)
DUNGEON_ROW = 0x10     # 0x159A60: row = base + id * 0x10 (u16 +0, u16 +2, u8 +8, u8 +9, u16 +10)
DUNGEON_BOUND = 0xBFF  # 0x15D730 state 2: size > 0xBFF asserts (no-op in retail); the fixed buffer starts at 0x7E3720
ENEMY_SIZE = 800       # 0x1615A0 copies the whole file to 0x7E7B20; rows at +class*0x180 + type*0x40 (2 x 6 x 0x40), one 0x20 row at +0x300


class Refused(Exception):
    pass


# ---- containers -----------------------------------------------------------------------

def parse_ps2_archive(data):
    buf = data + bytes(ENTRY)
    out = []
    off = 0
    while buf[off] != 0:
        name = buf[off:off + 0xFC].split(b'\0')[0].decode('latin1')
        size, = struct.unpack_from('<I', buf, off + 0xFC)
        if off + ENTRY + size > len(data):
            raise Refused('member outside the archive')
        out.append((name, buf[off + ENTRY:off + ENTRY + size]))
        off += ENTRY + (size + ALIGN - 1) // ALIGN * ALIGN
    return out


def write_ps2_archive(members):
    out = bytearray()
    for name, payload in members:
        out += name.encode().ljust(0xFC, b'\0') + struct.pack('<I', len(payload)) + payload
        out += bytes(-len(payload) % ALIGN)
    return bytes(out) + bytes(ENTRY)


def parse_pak2(data):
    count, = struct.unpack_from('<I', data, 0)
    off = 4
    out = []
    for _ in range(count):
        name = data[off:off + 32].split(b'\0')[0].decode('latin1')
        size, = struct.unpack_from('<I', data, off + 32)
        out.append((name, data[off + 36:off + 36 + size]))
        off += 36 + size
    if off != len(data):
        raise Refused('trailing bytes after the last PAK v2 member')
    return out


def make_pak2(members):
    return struct.pack('<I', len(members)) + b''.join(n.encode().ljust(32, b'\0') + struct.pack('<I', len(p)) + p for n, p in members)


def palette_bytes(psm):
    return 0x400 if psm == 0x13 else 0x40


def make_tmx(w, h, psm=0x14, flag=0):
    pal, pix = bytes(palette_bytes(psm)), bytes(int(w * h * PSM_BYTES[psm]))
    head = bytearray(TMX_HEADER)
    struct.pack_into('<HHI', head, 0, 2, flag, TMX_HEADER + len(pal) + len(pix))
    head[8:12] = b'TMX0'
    struct.pack_into('<HHHH', head, 0x10, 1, w, h, psm)
    return bytes(head) + pal + pix


def parse_tmx(tmx):
    """The checks of the PS2 TMX parser 0x464100: byte 0 == 2, byte 1 == 0 (the asserts are no-ops), the TMX magic and a modelled psm; the size must match."""
    if len(tmx) < TMX_HEADER or tmx[0] != 2 or tmx[1] != 0 or tmx[8:11] != b'TMX':
        raise Refused('not a TMX0 member')
    flag, total = struct.unpack_from('<HI', tmx, 2)
    pal, w, h, psm = struct.unpack_from('<HHHH', tmx, 0x10)
    if psm not in PSM_BYTES or total != len(tmx) or total != TMX_HEADER + palette_bytes(psm) + int(w * h * PSM_BYTES[psm]):
        raise Refused('TMX size does not match its header')
    return dict(w=w, h=h, psm=psm, flag=flag)


# ---- FLD_SMAP.BIN ---------------------------------------------------------------------

def ps2_fld_smap_load(archive):
    """The 30 uploads of 0x15D730 state 1 by full name 'field/<name>'; a name absent from the archive is tolerated by the PS2 (its retail archive has 24 of the 30),
    so the result is the dict of names found with their TMX header."""
    members = dict((n.lower(), p) for n, p in parse_ps2_archive(archive))
    return {n: parse_tmx(members[n.lower()]) for n in PS2_SMAP_NAMES if n.lower() in members}


def golden_to_ps2_fld_smap(golden_pak):
    """Golden init_free.bin::field/fld_smap.bin (PAK v2, 30 members, the same 30 names in the same order as the PS2 table) -> the PS2 kind-1 archive with
    the same names and the TMX0 payloads unchanged (flag 0, 4-bit; 14 of the 24 PS2 names are twice the PS2 size in both directions: the PS2 draw code uses normalized
    UVs and screen sizes, so the resolution does not matter)."""
    members = parse_pak2(golden_pak)
    if [n for n, _ in members] != PS2_SMAP_NAMES:
        raise Refused('Golden members are not the 30 table names in order')
    for n, p in members:
        t = parse_tmx(p)
        if t['flag'] != 0 or t['psm'] != 0x14:
            raise Refused('%s is not a plain 4-bit TMX0' % n)
    return write_ps2_archive(members)


# ---- COMUTBL.BIN / ENEMY.BIN / DUNGEON.BIN -----------------------------------------------

def comu_rows(data):
    """0x15D000: count = size / 0x84 (integer division; both games' files carry a 12-byte zero tail); row +0 is an s16 id, -1 = group sentinel."""
    n = len(data) // COMU_ROW
    return [data[i * COMU_ROW:(i + 1) * COMU_ROW] for i in range(n)]


def visible_bbox(tmx):
    """Bounding box (x0, y0, x1, y1), normalized, of the pixels that are not palette index 0 and have palette alpha > 0 (4-bit TMX0, pixels low nibble first)."""
    t = parse_tmx(tmx)
    w, h = t['w'], t['h']
    pix = tmx[TMX_HEADER + 0x40:]
    alpha = [tmx[TMX_HEADER + 4 * i + 3] for i in range(16)]
    xs, ys = [], []
    for y in range(h):
        for x in range(w):
            v = (pix[(y * w + x) // 2] >> (4 * ((y * w + x) & 1))) & 15
            if v and alpha[v]:
                xs.append(x)
                ys.append(y)
    return (min(xs) / w, min(ys) / h, (max(xs) + 1) / w, (max(ys) + 1) / h) if xs else None


def check_comutbl(data):
    rows = comu_rows(data)
    if len(data) % COMU_ROW != 12 or data[len(rows) * COMU_ROW:] != bytes(12):
        raise Refused('not N * 0x84 + a 12-byte zero tail')
    if not any(struct.unpack_from('<h', r, 0)[0] == -1 for r in rows):
        raise Refused('no group sentinel row')
    return len(rows)


def comu_max_flag(rows):
    """Flag ids of a row (tested with 0x106330 on the bit array at 0x79B1CC): 5 pairs of s32 at +0x0C/+0x10 (stride 8) and 12 s32 at +0x34; -1 = unused."""
    best = -1
    for r in rows:
        v = [struct.unpack_from('<i', r, 12 + 8 * i)[0] for i in range(5)] + [struct.unpack_from('<i', r, 16 + 8 * i)[0] for i in range(5)]
        v += [struct.unpack_from('<i', r, 0x34 + 4 * i)[0] for i in range(12)]
        best = max([best] + v)
    return best


def check_enemy(data):
    if len(data) != ENEMY_SIZE:
        raise Refused('ENEMY.BIN must be 800 bytes: 12 rows of 0x40 and one of 0x20')
    return struct.unpack('<200I', data)


def word_class(x):
    return 'z' if x == 0 else ('i' if x < 1 << 20 or x >= 0xFFF00000 else 'f')


def enemy_same_layout(a, b):
    """Every word is an integer, a float or zero in both files at the same position (zero fits both)."""
    for x, y in zip(check_enemy(a), check_enemy(b)):
        cx, cy = word_class(x), word_class(y)
        if cx != cy and 'z' not in (cx, cy):
            return False
    return True


def check_dungeon(data):
    if len(data) % DUNGEON_ROW or len(data) > DUNGEON_BOUND:
        raise Refused('not 0x10-byte rows, or larger than the fixed buffer bound 0xBFF')
    return len(data) // DUNGEON_ROW


class Model(unittest.TestCase):
    def synthetic_smap(self, sizes):
        return make_pak2([(n, make_tmx(*sizes.get(n, (64, 64)))) for n in PS2_SMAP_NAMES])

    def test_name_table(self):
        self.assertEqual(len(PS2_SMAP_NAMES), 30)
        self.assertEqual(len(set(PS2_SMAP_NAMES)), 30)

    def test_converter_and_loader(self):
        g = self.synthetic_smap({'smap01.tmx': (64, 64), 'smap02_01.tmx': (128, 128)})
        a = golden_to_ps2_fld_smap(g)
        self.assertEqual([n for n, _ in parse_ps2_archive(a)], PS2_SMAP_NAMES)
        got = ps2_fld_smap_load(a)
        self.assertEqual(sorted(got), sorted(PS2_SMAP_NAMES))
        self.assertEqual(got['smap02_01.tmx']['w'], 128)

    def test_ps2_tolerates_absent_names(self):
        members = [m for m in parse_ps2_archive(golden_to_ps2_fld_smap(self.synthetic_smap({}))) if m[0] not in ('smap10_01.tmx', 'smap14_03.tmx')]
        got = ps2_fld_smap_load(write_ps2_archive(members))
        self.assertEqual(len(got), 28)

    def test_converter_refusals(self):
        g = parse_pak2(self.synthetic_smap({}))
        with self.assertRaises(Refused):
            golden_to_ps2_fld_smap(make_pak2(g[1:]))
        with self.assertRaises(Refused):
            golden_to_ps2_fld_smap(make_pak2([(g[0][0], make_tmx(64, 64, 0x14, flag=1))] + g[1:]))
        with self.assertRaises(Refused):
            golden_to_ps2_fld_smap(make_pak2([(g[0][0], make_tmx(16, 16, 0x13))] + g[1:]))
        with self.assertRaises(Refused):
            golden_to_ps2_fld_smap(make_pak2([(g[0][0], g[0][1][:-1])] + g[1:]))

    def test_table_checks(self):
        rows = bytes([0x33, 0]) + bytes(130)
        good = rows * 3 + bytes([0xFF, 0xFF]) + bytes(130) + bytes(12)
        self.assertEqual(check_comutbl(good), 4)
        with self.assertRaises(Refused):
            check_comutbl(good[:-1])
        with self.assertRaises(Refused):
            check_comutbl(rows * 4 + bytes(12))              # no sentinel
        self.assertEqual(check_enemy(bytes(800))[0], 0)
        with self.assertRaises(Refused):
            check_enemy(bytes(801))
        self.assertEqual(check_dungeon(bytes(2880)), 180)
        with self.assertRaises(Refused):
            check_dungeon(bytes(3200))
        self.assertTrue(enemy_same_layout(bytes(800), bytes(800)))
        a = struct.pack('<I', 0x42c80000) + bytes(796)
        b = struct.pack('<I', 7) + bytes(796)
        self.assertFalse(enemy_same_layout(a, b))


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_fld_smap(self):
        s = self.m['fld_smap']
        self.assertEqual(s['name_table_0x5F0C10'], PS2_SMAP_NAMES)
        self.assertEqual([x['name'] for x in s['golden']['members']], PS2_SMAP_NAMES)
        ps2 = [x['name'] for x in s['ps2']['members']]
        self.assertEqual(len(ps2), 24)
        self.assertTrue(set(ps2) < set(PS2_SMAP_NAMES))
        absent = sorted(set(PS2_SMAP_NAMES) - set(ps2))
        self.assertEqual(absent, ['smap10_01.tmx', 'smap12_01.tmx', 'smap13_01.tmx', 'smap13_03.tmx', 'smap14_01.tmx', 'smap14_03.tmx'])
        self.assertEqual(s['ps2']['size'], sum(ENTRY + (x['size'] + ALIGN - 1) // ALIGN * ALIGN for x in s['ps2']['members']) + ENTRY)
        self.assertEqual(s['ps2']['size'], 49408)
        self.assertEqual(s['golden']['size'], 4 + sum(36 + x['size'] for x in s['golden']['members']))
        self.assertEqual(s['golden']['size'], 146236)
        self.assertEqual(s['converted_size'], sum(ENTRY + (x['size'] + ALIGN - 1) // ALIGN * ALIGN for x in s['golden']['members']) + ENTRY)
        ratio = {x['name']: x['tmx'][0] // y['tmx'][0] for x in s['golden']['members'] for y in s['ps2']['members'] if x['name'] == y['name']}
        self.assertEqual(sorted(set(ratio.values())), [1, 2])
        self.assertEqual((sum(1 for v in ratio.values() if v == 2), sum(1 for v in ratio.values() if v == 1)), (14, 10))
        self.assertTrue(all(x['tmx'][2] == '0x14' and x['tmx'][3] == 0 for x in s['golden']['members'] + s['ps2']['members']))

    def test_tables(self):
        c = self.m['comutbl']
        self.assertEqual((c['ps2']['size'], c['ps2']['rows'], c['ps2']['tail']), (41856, 317, 12))
        self.assertEqual((c['golden']['size'], c['golden']['rows'], c['golden']['tail']), (59808, 453, 12))
        self.assertEqual(c['ps2']['rows'] * COMU_ROW + 12, c['ps2']['size'])
        self.assertEqual(c['golden']['rows'] * COMU_ROW + 12, c['golden']['size'])
        e = self.m['enemy']
        self.assertEqual((e['ps2']['size'], e['golden']['size']), (800, 800))
        self.assertEqual(e['identical_rows'], [0, 4, 5, 6, 10, 11])
        d = self.m['dungeon']
        self.assertEqual((d['ps2']['size'], d['golden']['size']), (2560, 2880))
        self.assertEqual((d['ps2']['rows'], d['golden']['rows']), (160, 180))
        self.assertEqual(d['same_index_rows'], 158)
        self.assertEqual(d['differing_rows'], [6, 85])
        self.assertLessEqual(d['golden']['size'], DUNGEON_BOUND)
        self.assertEqual(d['appended_rows'], 20)

    def test_document(self):
        for needle in ('0x15D730', 'k_fldData.c', '0x5F0C10', '0x4667D0', '0x15D000', '0x84', '0x1615A0', '0x159A60', '0xBFF', 'golden_to_ps2_fld_smap',
                       '146,236', '49,408', '59,808', '41,856', '2,880', '2,560', 'smap10_01.tmx', self.m['fld_smap']['ps2']['sha256'],
                       self.m['fld_smap']['golden']['sha256'], self.m['comutbl']['golden']['sha256'], self.m['enemy']['golden']['sha256'],
                       self.m['dungeon']['golden']['sha256']):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_FLD_DIR'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        d = Path(os.environ['P4PC_FLD_DIR'])
        m = json.loads(MAP.read_text(encoding='utf-8'))
        rd = lambda n: (d / n).read_bytes()
        sha = lambda b: hashlib.sha256(b).hexdigest()
        p, g = rd('ps2_fld_smap.bin'), rd('gold_fld_smap.bin')
        self.assertEqual((sha(p), sha(g)), (m['fld_smap']['ps2']['sha256'], m['fld_smap']['golden']['sha256']))
        self.assertEqual(len(ps2_fld_smap_load(p)), 24)
        out = golden_to_ps2_fld_smap(g)
        self.assertEqual((len(out), sha(out)), (m['fld_smap']['converted_size'], m['fld_smap']['converted_sha256']))
        self.assertEqual(len(ps2_fld_smap_load(out)), 30)
        # every PS2 texture has the same normalized layout in the Golden one: the bounding boxes of the visible pixels agree to 3 texels of a 64-pixel texture
        gm = dict(parse_pak2(g))
        for n, pl in parse_ps2_archive(p):
            self.assertIn(n, gm)
            a, b = visible_bbox(pl), visible_bbox(gm[n])
            self.assertLessEqual(max(abs(x - y) for x, y in zip(a, b)), 0.05, n)
        cp, cg = rd('ps2_comutbl.bin'), rd('gold_comutbl.bin')
        self.assertEqual((check_comutbl(cp), check_comutbl(cg)), (317, 453))
        self.assertEqual((sha(cp), sha(cg)), (m['comutbl']['ps2']['sha256'], m['comutbl']['golden']['sha256']))
        self.assertEqual(comu_max_flag(comu_rows(cp)), m['comutbl']['ps2']['max_flag'])
        self.assertEqual(comu_max_flag(comu_rows(cg)), m['comutbl']['golden']['max_flag'])
        ep, eg = rd('ps2_enemy.bin'), rd('gold_enemy.bin')
        self.assertTrue(enemy_same_layout(ep, eg))
        self.assertEqual([r for r in range(12) if ep[r * 64:r * 64 + 64] == eg[r * 64:r * 64 + 64]], m['enemy']['identical_rows'])
        dp, dg = rd('ps2_dungeon.bin'), rd('gold_dungeon.bin')
        self.assertEqual((check_dungeon(dp), check_dungeon(dg)), (160, 180))
        self.assertEqual(dg[:6 * 16], dp[:6 * 16])
        self.assertEqual(sum(1 for i in range(160) if dp[i * 16:i * 16 + 16] == dg[i * 16:i * 16 + 16]), m['dungeon']['same_index_rows'])


if __name__ == '__main__':
    unittest.main()
