#!/usr/bin/env python3
"""docs/golden_mode/specs/re/dungeon-floors-golden-vs-ps2.md and golden-dungeon-floors-ps2-map.json: the PS2 dungeon board generator, the part instantiation, and how Golden's floor
parts (f04n_00k.arc AMD files) map onto the PS2 .rws parts.

Always: the committed tables and measurements, the generator model on a set of seeds (every finished board is checked for connector consistency, cell counts, part set), the rotation and
placement rules, the Golden arc split, a synthetic RenderWare part stream and the document.
With owner data named in the environment:
  P4PC_PS2_ELF          the PS2 executable: the tables are re-read from it and equal the committed ones;
  P4PC_PS2_FIELD_DIR    a directory holding extracted PS2 files (FIELD/PACK/F04n_000.P01, F06n_00m.P01, FIELD/MAP/F06n_00m.MAP, FIELD/TABLE/DUNGEON.BIN): the part clump roles, the DUNGEON.BIN rows, the
                        fixed boards and the (x, -y, -z) fit of the Golden part against the PS2 part are re-measured;
  P4PC_GOLDEN_DIR       the Golden install (default the Steam path); P4PC_GOLDEN_FULL=1 re-measures every one of the 85 parts with a twin (default: floor 40, the first dungeon)."""
import hashlib
import json
import math
import os
from pathlib import Path
import re
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import golden_dungeon_floors as D  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
DOC = RE_DIR / 'dungeon-floors-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))
PS2_ELF = os.environ.get('P4PC_PS2_ELF')
PS2_DIR = os.environ.get('P4PC_PS2_FIELD_DIR')
FULL = os.environ.get('P4PC_GOLDEN_FULL') == '1'


def chunk(t, payload, ver=0x1C020037):
    return struct.pack('<III', t, len(payload), ver) + payload


class Tables(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = D.load_map()
        cls.t = D.Tables.from_map(cls.m)

    def test_sizes_and_templates(self):
        self.assertEqual(len(self.t.templates), 15 * 0x56)
        self.assertEqual([self.t.template(i)[0] for i in range(1, 15)], list(range(1, 15)))          # the template id is the part number
        self.assertEqual(self.t.template(0)[0], 0xFF)                                                    # template 0 is a sentinel (255)
        foot = {i: (self.t.template(i)[1], self.t.template(i)[2]) for i in range(1, 15)}
        self.assertEqual({i: f for i, f in foot.items() if f != (1, 1)}, {2: (2, 2), 7: (2, 2), 8: (2, 2), 9: (3, 3), 10: (3, 3), 11: (3, 3), 12: (3, 3), 13: (3, 3), 14: (3, 3)})
        for row in self.m['templates']:
            t = self.t.template(row['part'])
            self.assertEqual((row['w'], row['h']), (t[1], t[2]))
            self.assertEqual(row['mask'], [list(t[0x18 + r * 5:0x1D + r * 5]) for r in range(5)])

    def test_presets_and_floor_map(self):
        self.assertEqual([self.t.preset(i)[:2] for i in range(3)], [(8, 9), (9, 10), (8, 9)])
        self.assertEqual(self.t.preset(1)[2], [1, 2, 3, 5, 7, 6, 8, 11, 12, 4])
        self.assertEqual(list(self.t.fmap[:9]), [1, 2, 0, 1, 0, 2, 2, 1, 1])                             # floors 40..48 -> preset
        for maj in range(40, 49):
            f = self.m['floors'][str(maj)]
            self.assertEqual(f['ordinary'], self.t.load_list(maj))
            self.assertEqual(f['special'], self.t.load_list(maj + 20))
            self.assertEqual(self.t.preset_for_major(maj), self.t.preset_for_major(maj + 20))
            # band B adds exactly part 4, which only the fixed rooms use; band A loads the ordinary parts
            self.assertEqual(set(f['special']) - set(f['ordinary']), {4})
            # every part the guest loads has a Golden AMD of the same number (and a PS2 rws)
            self.assertLessEqual(set(f['special']), set(f['golden_parts']), maj)
            if 'ps2_rws_parts' in f:
                self.assertLessEqual(set(f['special']), set(f['ps2_rws_parts']), maj)
            self.assertEqual(set(f['golden_hit']), set(f['golden_parts']))
            self.assertEqual(set(f['golden_cam']), set(f['golden_parts']))
        self.assertEqual(self.m['floors']['49']['preset'], 2)          # Golden-only floor: preset 2

    def test_step_ranges(self):
        self.assertEqual(self.m['ps2_tables']['step_ranges_0x5F05D0'][:4], [6, 0x15, 0x29, 0x3D])
        self.assertEqual(D.step_dungeon(self.t, 6), (1, 0))
        self.assertEqual(D.step_dungeon(self.t, 0x14), (1, 14))
        self.assertEqual(D.step_dungeon(self.t, 0x15), (2, 0))
        self.assertIsNone(D.step_dungeon(self.t, 5))

    def test_dungeon_rows(self):
        db = self.m['dungeon_bin']
        self.assertEqual((db['ps2_rows'], db['golden_rows'], db['golden_differing_rows']), (160, 180, [6, 85]))
        rows = db['rows']
        self.assertEqual(rows[6][:4], [40, 0, 40, 70])             # the first auto floor of the first dungeon: 40..70 cells
        self.assertEqual(rows[10][:2], [60, 1])                    # a fixed band-B room
        fd = self.m['first_dungeon_steps']
        self.assertEqual([r['step'] for r in fd], list(range(5, 20)))
        self.assertEqual({r['kind'] for r in fd if r['major'] == 40}, {'auto-generated floor (band A)'})
        self.assertEqual([r['step'] for r in fd if r['major'] == 60], [10])


class Generator(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = D.load_map()
        cls.t = D.Tables.from_map(cls.m)

    def test_rng(self):
        r = D.Rng(1)
        first = [r.next() for _ in range(5)]
        self.assertEqual(first, [D.Rng(1).next() for _ in range(1)] + first[1:])           # deterministic
        self.assertTrue(all(0 <= v < 2 ** 31 for v in first))                              # random() >> 1
        self.assertNotEqual(first, [D.Rng(2).next() for _ in range(5)])
        # a straight re-implementation of BSD random() (type 3) agrees
        s = [1]
        for i in range(1, 31):
            s.append((s[-1] * 1103515245 + 12345) & 0xFFFFFFFF)
        f, rr, out = 3, 0, []
        for _ in range(310 + 5):
            s[f] = (s[f] + s[rr]) & 0xFFFFFFFF
            out.append(s[f] >> 1)
            f, rr = f + 1, rr + 1
            if f >= 31:
                f = 0
            if rr >= 31:
                rr = 0
        self.assertEqual(out[310:], first)

    def test_rotation_follows_the_connector_bits(self):
        b = D.Board(self.t, 40)
        # part 3 (tile 3 = 0x99): passages N and E at rotation 0; one quarter turn moves N -> W and E -> N (bit << 1)
        self.assertEqual(b.template(3, 0)[0x32] & 0xF, 0x9)
        self.assertEqual(b.template(3, 1)[0x32] & 0xF, 0x3)           # N|W
        self.assertEqual(b.template(3, 2)[0x32] & 0xF, 0x6)           # W|S
        self.assertEqual(b.template(3, 3)[0x32] & 0xF, 0xC)           # S|E
        self.assertEqual(b.template(3, 1)[0x32] >> 4, 0x3)            # exits rotate with the passages
        # the same turn applied to the world: Rotate(Y, +90 deg) takes north (-Z) to west (-X) and east (+X) to north (-Z)
        rows = D.rot_y_rows(90)
        n = D.apply_rows(rows, (0, 0, 0), (0, 0, -1))
        e = D.apply_rows(rows, (0, 0, 0), (1, 0, 0))
        self.assertAlmostEqual(n[0], -1)
        self.assertAlmostEqual(n[2], 0)
        self.assertAlmostEqual(e[2], -1)
        # a 3 x 3 room turns its 3 x 3 cells and its flag grid as a ring; a 2 x 2 room moves its mask origin
        t12 = [b.template(12, r) for r in range(4)]
        self.assertEqual([(t[1], t[2]) for t in t12], [(3, 3)] * 4)
        self.assertEqual([D.s8(b.template(2, r)[0x16]) for r in range(4)], [-2, -2, -1, -1])
        self.assertEqual([D.s8(b.template(2, r)[0x17]) for r in range(4)], [-2, -1, -1, -2])

    def boards(self):
        rows = self.m['dungeon_bin']['rows']
        for maj, step in ((40, 6), (40, 14), (41, 24), (42, 41)):
            amin, amax = rows[step][2], rows[step][3]
            self.assertEqual(rows[step][:2], [maj, 0])
            for seed in (1, 7919, 123456, 0xDEADBEEF):
                yield maj, seed, amin, amax, D.Board(self.t, maj).generate(maj - 40, seed, amin, amax)

    def test_finished_boards(self):
        n = 0
        for maj, seed, amin, amax, b in self.boards():
            lst = self.t.load_list(maj)
            with self.subTest(major=maj, seed=seed):
                self.assertEqual(D.check_board(b), [])
                inst = b.instances()
                self.assertTrue(set(i['part'] for i in inst) <= set(lst) | {6})                     # only loaded parts (6 is in the list; the goal turns a 5 into a 6)
                self.assertEqual(len(b.occupied()), b.cnt['area'])
                self.assertTrue(amin <= b.cnt['area'] <= amax)
                self.assertGreaterEqual(b.cnt['id2'], 1)
                self.assertGreaterEqual(b.cnt['big'], 2)
                self.assertEqual(b.cnt['placed'], len(inst))
                gc, gr = b.goal
                self.assertEqual(b.g(gr, gc, 0x58), 6)
                self.assertEqual(sum(1 for i in inst if i['part'] == 6), 1)
                sc, sr = b.start
                self.assertEqual(b.g(sr, sc, 0x58), lst[self.t.preset(b.preset)[0] - 1])           # the start room = the last ordinary entry (10 / 12 / 14)
                # the border ring is blocked, the clearance ring never overlaps parts
                for c in range(16):
                    self.assertNotEqual(b.g(0, c, 0x54), 1)
                    self.assertNotEqual(b.g(23, c, 0x54), 1)
                # footprint cells = w * h per instance
                self.assertEqual(sum(i['w'] * i['h'] for i in inst), b.cnt['area'])
                n += 1
        self.assertEqual(n, 16)

    def test_deterministic(self):
        a = D.Board(self.t, 40).generate(0, 99, 40, 70)
        b = D.Board(self.t, 40).generate(0, 99, 40, 70)
        self.assertEqual(a.m, b.m)
        self.assertNotEqual(a.m, D.Board(self.t, 40).generate(0, 100, 40, 70).m)

    def test_instantiation_formulas(self):
        b = D.Board(self.t, 40).generate(0, 7919, 40, 70)
        for i in b.instances():
            self.assertEqual(i['x'], 1200.0 * i['col'] + (i['w'] - 1) * 600.0)
            self.assertEqual(i['z'], 1200.0 * i['row'] + (i['h'] - 1) * 600.0)
            self.assertEqual(i['y'], 0.0)
            self.assertEqual(i['angle'], ((i['rot'] + 4) & 3) * 90.0)
            rows, pos = D.part_matrix(i)
            self.assertEqual(pos, (i['x'], i['y'], i['z']))
            # a unit step in part space stays a unit step
            v = D.apply_rows(rows, (0, 0, 0), (1, 0, 0))
            self.assertAlmostEqual(math.sqrt(sum(c * c for c in v)), 1.0)

    def test_fixed_board_summary(self):
        fb = {r['name']: r for r in self.m['fixed_boards']}
        self.assertEqual(len(fb), 21)
        self.assertTrue(all(r['golden_identical'] for r in fb.values() if r['name'] != 'F067_003'))
        self.assertEqual(fb['F060_001']['parts'], [1, 2, 3, 6, 7, 8, 11, 12])
        self.assertEqual(fb['F060_001']['exit_problems'], 0)
        self.assertEqual(sum(1 for r in fb.values() if r['exit_problems']), 5)
        self.assertFalse(fb['F067_003']['golden_identical'])


class PartMapping(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = D.load_map()

    def test_golden_arc_split(self):
        for maj in range(40, 50):
            f = self.m['floors'][str(maj)]
            parts = f['golden_parts']
            self.assertEqual(parts, sorted(parts))
            self.assertEqual({int(p): D.golden_arc_index(parts, int(p)) for p in f['golden_arc_of_part']}, {int(p): a for p, a in f['golden_arc_of_part'].items()})
            for p in parts:
                mem = D.golden_members(maj, p, parts)
                self.assertEqual(mem['scenery'], 'f%03d_%03d.AMD' % (maj, p))
                self.assertEqual(mem['arc'], 'field/pack/f%03d_%03d.arc' % (maj, D.golden_arc_index(parts, p)))
                if maj < 49:
                    self.assertEqual(D.golden_members(maj + 20, p, parts)['arc'], mem['arc'])               # band B asks the pack of major - 20
        f40 = self.m['floors']['40']
        self.assertEqual({int(p): a for p, a in f40['golden_arc_of_part'].items()}, {1: 0, 2: 1, 3: 2, 4: 0, 5: 1, 6: 2, 7: 0, 8: 1, 11: 2, 12: 0})
        self.assertEqual(D.part_pack_major(60), 40)
        self.assertEqual(D.part_pack_major(40), 40)

    def test_transform(self):
        self.assertEqual(D.golden_to_ps2_part((1.0, 2.0, 3.0)), (1.0, -2.0, -3.0))
        rows = [[1, 0, 0], [0, -1, 0], [0, 0, -1]]
        det = rows[0][0] * (rows[1][1] * rows[2][2] - rows[1][2] * rows[2][1])
        self.assertEqual(det, 1)                                  # a proper rotation: no winding change
        # the object rule of the field-object spec is the same flip applied to a bone translation
        self.assertEqual(self.m['transform']['determinant'], 1)

    def test_measurements(self):
        ms = self.m['measured']
        self.assertEqual(ms['parts_with_scenery_and_golden_twin'], 85)
        self.assertEqual(ms['best_extra_flip_is_identity_in'], 84)       # the one exception is f048_008
        self.assertEqual(ms['scenery_voxel_jaccard_25_floor_40']['count'], 10)
        self.assertGreaterEqual(ms['scenery_voxel_jaccard_25_floor_40']['min'], 0.85)
        self.assertEqual(ms['hbn_differing_same_counts'], ['40_3', '41_3', '43_3', '44_3', '45_3', '46_3', '47_3'])
        roles = {tuple(r['ps2_clump_roles']) for r in self.m['parts'].values()}
        self.assertEqual(roles, {('main', 'shadow', 'object'), ('main', 'shadow', 'object', 'object')})
        self.assertEqual(len(self.m['parts']), 100)

    def test_rws_roles_on_a_synthetic_stream(self):
        def clump(tags=b'', verts=4):
            frame = struct.pack('<9f3fi', 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, -1) + struct.pack('<I', 0)
            fl = chunk(0xE, chunk(1, struct.pack('<I', 1) + frame) + chunk(3, b''))
            hdr = struct.pack('<4I', 0x02, 2, verts, 1) + bytes(16)           # flags (positions), 2 triangles of 8 bytes, vertices, 1 morph target
            geom = hdr + struct.pack('<4fII', 0, 0, 0, 1, 1, 0) + b''.join(struct.pack('<3f', i, 0, 0) for i in range(verts))
            gl = chunk(0x1A, chunk(1, struct.pack('<I', 1)) + chunk(0xF, chunk(1, geom) + chunk(3, tags)))
            at = chunk(0x14, chunk(1, struct.pack('<4I', 0, 0, 5, 0)) + chunk(3, b''))
            return chunk(0x10, chunk(1, struct.pack('<3I', 1, 0, 0)) + fl + gl + at + chunk(3, b''))
        stream = clump() + clump(b'per3ShadowCollis') + clump() + clump(b'per4CameraCollis')
        cl = D.rws_clumps(stream)
        self.assertEqual(D.rws_roles(cl), ['main', 'shadow', 'object', 'camera'])
        self.assertEqual(len(D.rws_world_vertices(cl[0])), 4)
        self.assertEqual(D.rws_world_vertices(cl[0])[3], (3.0, 0.0, 0.0))

    def test_document(self):
        text = DOC.read_text(encoding='utf-8')
        for needle in ('FldBoardGenerate', '0x1582F0', '0x1599D0', '(x, -y, -z)', '1200', 'FIELD/MAP', 'modulo 3', 'per3ShadowCollis', 'DUNGEON.BIN', 'PS2 part space',
                       'Yukiko', 'f040_000.arc', 'golden_dungeon_floors'):
            self.assertTrue(needle in text, needle)


def have_ps2():
    return bool(PS2_DIR) and Path(PS2_DIR).is_dir()


class ElfTables(unittest.TestCase):
    @unittest.skipUnless(PS2_ELF and Path(PS2_ELF).is_file(), 'P4PC_PS2_ELF not set')
    def test_tables_equal_the_executable(self):
        t = D.Tables.from_elf(Path(PS2_ELF).read_bytes())
        c = D.Tables.from_map()
        self.assertEqual((t.tile, t.templates, t.presets, t.fmap), (c.tile, c.templates, c.presets, c.fmap))
        self.assertEqual(t.step_ranges[:11], c.step_ranges[:11])


@unittest.skipUnless(have_ps2(), 'P4PC_PS2_FIELD_DIR not set')
class Ps2Data(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = D.load_map()
        cls.t = D.Tables.from_map(cls.m)
        cls.dir = Path(PS2_DIR)

    @staticmethod
    def kind1(data):
        out, o = {}, 0
        while o + 0x100 <= len(data):
            name = data[o:o + 0xFC].split(b'\0')[0]
            if not name:
                break
            size, = struct.unpack_from('<I', data, o + 0xFC)
            out[name.decode('latin1')] = data[o + 0x100:o + 0x100 + size]
            o += 0x100 + ((size + 0x3F) & ~0x3F)
        return out

    def test_dungeon_bin(self):
        data = (self.dir / 'FIELD' / 'TABLE' / 'DUNGEON.BIN').read_bytes()
        self.assertEqual(hashlib.sha256(data).hexdigest(), self.m['dungeon_bin']['ps2_sha256'])
        rows = D.dungeon_rows(data)
        self.assertEqual([[r['major'], r['minor'], r['amin'], r['amax'], r['flags'], r['tail']] for r in rows], self.m['dungeon_bin']['rows'])

    def test_p01_parts_and_roles(self):
        for maj in range(40, 49):
            k = self.kind1((self.dir / 'FIELD' / 'PACK' / ('F%03d_000.P01' % maj)).read_bytes())
            parts = sorted(int(re.match(r'f\d+_(\d+)\.rws', n).group(1)) for n in k if n.endswith('.rws'))
            self.assertEqual(parts, self.m['floors'][str(maj)]['ps2_rws_parts'])
            self.assertLessEqual(set(self.t.load_list(maj + 20)), set(parts))
            for n, data in k.items():
                if n.endswith('.rws'):
                    roles = D.rws_roles(D.rws_clumps(data))
                    self.assertEqual(roles[:3], ['main', 'shadow', 'object'], (maj, n))
        # band B rooms carry the same parts as the base floor
        for maj, info in self.m['band_b'].items():
            for room in info['rooms']:
                a = (self.dir / 'FIELD' / 'PACK' / ('F%03d_%03d.P01' % (int(maj), room))).read_bytes()
                b = (self.dir / 'FIELD' / 'PACK' / ('F%03d_000.P01' % (int(maj) - 20))).read_bytes()
                self.assertEqual(hashlib.sha256(a).hexdigest(), hashlib.sha256(b).hexdigest(), (maj, room))

    def test_fixed_boards(self):
        for rec in self.m['fixed_boards']:
            data = (self.dir / 'FIELD' / 'MAP' / (rec['name'] + '.MAP')).read_bytes()
            self.assertEqual((len(data), hashlib.sha256(data).hexdigest()), (rec['size'], rec['sha256']))
            self.assertEqual(struct.unpack_from('<I', data, 0)[0] >> 16, int(rec['name'][5:8]))          # header: (room << 16) | a field number
            b = D.Board.from_map_bytes(self.t, int(rec['name'][1:4]), data)
            inst = b.instances()
            self.assertEqual((len(inst), len(b.occupied()), sorted({i['part'] for i in inst}), len(D.check_board(b))),
                             (rec['anchors'], rec['cells'], rec['parts'], rec['exit_problems']), rec['name'])
            allowed = set(self.t.load_list(int(rec['name'][1:4])))
            self.assertLessEqual({i['part'] for i in inst}, allowed)


def read_golden(path):
    import formats
    f = open(path, 'rb')          # stays open for the life of the test class
    rd = formats.file_reader(f)
    ents = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(rd)}

    def get(p):
        o, s, x = ents[p.lower()]
        d = rd(o, s)
        return formats.crilayla(d) if x != s else d
    return ents, get


@unittest.skipUnless(have_ps2() and (STEAM / 'data.cpk').is_file(), 'P4PC_PS2_FIELD_DIR / the Golden install not available')
class GoldenData(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import formats
        cls.formats = formats
        cls.m = D.load_map()
        cls.t = D.Tables.from_map(cls.m)
        cls.dir = Path(PS2_DIR)
        cls.ents, getter = read_golden(STEAM / 'data.cpk')
        cls.get = staticmethod(getter)

    def arc_members(self, major, k):
        name = 'field/pack/f%03d_%03d.arc' % (major, k)
        data = self.get(name)
        var, es = self.formats.pak_entries(data)
        return {n: data[o:o + s] for n, o, s in es}

    def test_arc_split_and_member_sets(self):
        for maj in range(40, 50):
            seen = {}
            for k in range(3):
                for n in self.arc_members(maj, k):
                    mm = re.match(r'f\d+_(\d+)\.AMD$', n)
                    if mm:
                        seen[int(mm.group(1))] = k
            f = self.m['floors'][str(maj)]
            self.assertEqual(sorted(seen), f['golden_parts'], maj)
            self.assertEqual({p: D.golden_arc_index(f['golden_parts'], p) for p in f['golden_parts']}, seen, maj)
            self.assertLessEqual(set(self.t.load_list(maj + 20) if maj < 49 else self.t.preset(2)[2][:9]), set(seen))

    def fit(self, maj, part, arcs):
        k = self.kind1((self.dir / 'FIELD' / 'PACK' / ('F%03d_000.P01' % maj)).read_bytes())
        cl = D.rws_clumps(k['f%03d_%03d.rws' % (maj, part)])
        roles = D.rws_roles(cl)
        ps2 = [v for c, r in zip(cl, roles) if r == 'object' for v in D.rws_world_vertices(c)]
        amd = arcs['f%03d_%03d.AMD' % (maj, part)]
        gold = [v for _n, vs in D.golden_part_vertices(amd) for v in vs]
        pk = D.voxel_set(ps2)
        return D.jaccard(pk, D.voxel_set(gold)), pk, gold

    kind1 = staticmethod(Ps2Data.kind1)

    def test_floor_40_parts_fit_the_flip(self):
        arcs = {}
        for k in range(3):
            arcs.update(self.arc_members(40, k))
        committed = self.m['parts']
        for part in self.m['floors']['40']['golden_parts']:
            j, pk, gold = self.fit(40, part, arcs)
            self.assertAlmostEqual(j, committed['40_%d' % part]['scenery']['jaccard_25'], places=3, msg=part)
            self.assertGreaterEqual(j, 0.85, part)
            # no other flip fits better (parts that are symmetric in x or z fit equally well); the height flip is always far worse
            for flip in (lambda v: (-v[0], v[1], v[2]), lambda v: (v[0], v[1], -v[2]), lambda v: (-v[0], v[1], -v[2])):
                self.assertLessEqual(D.jaccard(pk, D.voxel_set([flip(v) for v in gold])), j + 1e-9, part)
            self.assertLess(D.jaccard(pk, D.voxel_set([(v[0], -v[1], v[2]) for v in gold])), j - 0.4, part)
            # footprint: the template's w x h cells at 1200 units
            w, h = D.part_footprint(self.t, part)
            xs = [v[0] for v in gold]
            zs = [v[2] for v in gold]
            self.assertLessEqual(max(abs(min(xs)), abs(max(xs))), 600 * w + 800)
            self.assertGreaterEqual(max(abs(min(xs)), abs(max(xs))), 600 * w - 1)
            self.assertGreaterEqual(max(abs(min(zs)), abs(max(zs))), 600 * h - 1)

    @unittest.skipUnless(FULL, 'P4PC_GOLDEN_FULL=1 re-measures all parts')
    def test_all_parts_against_the_committed_measurements(self):
        for maj in range(40, 49):
            arcs = {}
            for k in range(3):
                arcs.update(self.arc_members(maj, k))
            for part in self.m['floors'][str(maj)]['golden_parts']:
                key = '%d_%d' % (maj, part)
                if 'scenery' not in self.m['parts'].get(key, {}):
                    continue
                j, _pk, _g = self.fit(maj, part, arcs)
                self.assertAlmostEqual(j, self.m['parts'][key]['scenery']['jaccard_25'], places=3, msg=key)

    def test_fixed_boards_are_identical_in_golden(self):
        for rec in self.m['fixed_boards']:
            gname = 'field/map/%s.map' % rec['name'].lower()
            if rec['golden_identical']:
                self.assertEqual(hashlib.sha256(self.get(gname)).hexdigest(), rec['sha256'], rec['name'])
            else:
                self.assertNotIn(gname, self.ents)
        # Golden-only boards (floor 69) have another size
        self.assertEqual(len(self.get('field/map/f069_001.map')), 6212)

    def test_hbn_and_object_rows_of_floor_40(self):
        arcs = {}
        for k in range(3):
            arcs.update(self.arc_members(40, k))
        gp00 = self.formats.pak_entries(self.get('field/pack/fd040_000.arc'))
        data = self.get('field/pack/fd040_000.arc')
        g_hbn = {n: data[o:o + s] for n, o, s in gp00[1] if n.endswith('.HBN')}
        ps = self.kind1((self.dir / 'FIELD' / 'PACK' / 'F040_000.P00').read_bytes())
        for part in self.m['floors']['40']['golden_parts']:
            n = 'f040_%03d.HBN' % part
            a, b = ps[n], g_hbn[n]
            rec = self.m['parts']['40_%d' % part]['hbn']
            self.assertEqual((len(a), len(b), a == b), (rec['ps2_size'], rec['golden_size'], rec['identical']), n)
            self.assertEqual(a[8:0x48], b[8:0x48])             # the header counts and strides are equal even when the file differs


if __name__ == '__main__':
    unittest.main()
