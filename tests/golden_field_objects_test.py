#!/usr/bin/env python3
"""docs/golden_mode/specs/re/field-object-metadata-golden-vs-ps2.md and golden-field-objects-map.json: Golden's P3FieldPos bone names -> the PS2 field-object entries.

Always: name-decoder vectors, the placement/archive/movie rules, a synthetic RenderWare user-data stream, the committed map and the document.
With the Golden install (P4PC_GOLDEN_DIR, default the Steam path): re-reads all 170 field models of data.cpk and checks the committed per-field object rows
(1,003 objects) and that every type-0 object resolves to a member of its model archive."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import golden_field_objects as fo  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-field-objects-map.json'
DOC = RE_DIR / 'field-object-metadata-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def chunk(t, payload):
    return struct.pack('<III', t, len(payload), 0x1C020037) + payload


def user_data(arrays):
    out = struct.pack('<I', len(arrays))
    for name, val in arrays:
        raw = name.encode() + b'\0'
        out += struct.pack('<I', len(raw)) + raw + struct.pack('<III', 1, 1, val & 0xFFFFFFFF)
    return out


class NameDecoder(unittest.TestCase):
    def dec(self, name):
        return fo.p3_parse_name(name)

    def test_model_objects(self):
        r = self.dec('P3FieldPos_01_f_031_on_r3_Bone')
        self.assertEqual((r['resid'], r['type'], r['id'], r['anim'], r['flags']), (1, 0, 31, 1, 0x10))
        r = self.dec('P3FieldPos_02_f_003_door_atari_Bone')
        self.assertEqual((r['resid'], r['id'], r['anim'], r['flags']), (2, 3, 0, 2))           # door_atari replaces the door bit
        r = self.dec('P3FieldPos_01_f_002_on_door_Bone')
        self.assertEqual((r['id'], r['anim'], r['flags']), (2, 1, 1))
        r = self.dec('P3FieldPos_02_f_032_dobj_Bone')
        self.assertEqual((r['id'], r['flags']), (32, 0x200000))
        r = self.dec('P3FieldPos_03_f_007_pl02_r2_Bone')
        self.assertEqual((r['id'], r['player'], r['flags']), (7, 2, 0x80 | 0x8))
        r = self.dec('P3FieldPos_17_f_021_on_mist_4_Bone')                                       # mist adds nothing
        self.assertEqual((r['id'], r['anim'], r['flags']), (21, 1, 0))
        r = self.dec('P3FieldPos_05_f_011_r3_Bone')
        self.assertEqual((r['anim'], r['flags']), (0, 0x10))

    def test_other_types(self):
        # (resid, type, flags, id or None): the id of e/el/h/t/r names without digits is read from the '_Bone' suffix by the loader (meaningless, not asserted)
        cases = {'P3FieldPos_06_sp146_Bone': (206, 5, 0x400, 146), 'P3FieldPos_08_w_Bone': (8, 7, 0x1000, 0), 'P3FieldPos_09_c_Bone': (209, 4, 0x200, 0),
                 'P3FieldPos_10_s_Bone': (10, 3, 0x100, 0), 'P3FieldPos_11_e_Bone': (11, 6, 0x800, None), 'P3FieldPos_12_el1_Bone': (12, 8, 0x40, None),
                 'P3FieldPos_12_el2_Bone': (12, 8, 0x2000, None), 'P3FieldPos_13_cr021_ed_Bone': (213, 11, 0x10000, 21), 'P3FieldPos_14_cr022_st_Bone': (214, 10, 0x8000, 22),
                 'P3FieldPos_14_cr022_no_Bone': (214, 12, 0x20000, 22), 'P3FieldPos_15_h_Bone': (15, 13, 0x40000, None), 'P3FieldPos_16_r_021_Bone': (16, 15, 0x100000, 21)}
        for name, (resid, typ, flags, ident) in cases.items():
            r = self.dec(name)
            self.assertEqual((r['resid'], r['type'], r['flags']), (resid, typ, flags), name)
            if ident is not None:
                self.assertEqual(r['id'], ident, name)

    def test_rejects(self):
        self.assertIsNone(self.dec('floor_Bone'))
        self.assertIsNone(self.dec('P3FieldPos01_f_031_Bone'))
        self.assertIsNone(self.dec('P3FieldPos_01x_f_031_Bone'))


class Placement(unittest.TestCase):
    def test_pose(self):
        rows, pos = fo.ps2_pose((800.0, 0.0, -201.0), (0.0, math_pi_half(), 0.0))
        self.assertEqual([round(x, 3) for x in pos], [800.0, -0.0, 201.0])
        self.assertEqual([[round(x, 3) for x in r] for r in rows], [[0, 0, 1], [0, 1, 0], [-1, 0, 0]])     # PS2 f006_001 Resid 7 frame
        rows, pos = fo.ps2_pose((0.0, 0.0, 0.0), (0.0, 0.0, 0.0))
        self.assertEqual(rows, [[1, 0, 0], [0, 1, 0], [0, 0, 1]])

    def test_record_layout(self):
        r = dict(resid=9, bone=51, type=0, id=15, anim=1, flags=0x10, player=0, rows=[[1.0, 0, 0], [0, 1.0, 0], [0, 0, 1.0]], pos=(1.0, 2.0, 3.0))
        b = fo.pack_record(r)
        self.assertEqual(len(b), 112)
        self.assertEqual(struct.unpack_from('<HHBxHxxI', b, 0), (9, 51, 0, 15, 1))
        self.assertEqual(struct.unpack_from('<4f', b, 0x40), (1.0, 2.0, 3.0, 1.0))
        self.assertEqual(struct.unpack_from('<I', b, 0x60)[0], 0x10)

    def test_ps2_entry(self):
        e = fo.ps2_entry(fo.p3_parse_name('P3FieldPos_01_f_031_on_r3_Bone'))
        self.assertEqual(e, dict(type=0, flags=0, resid=1, id=31))                  # 'on' = animated
        e = fo.ps2_entry(fo.p3_parse_name('P3FieldPos_02_f_003_door_atari_Bone'))
        self.assertEqual(e, dict(type=0, flags=3, resid=2, id=3))                   # static + collision
        self.assertIsNone(fo.ps2_entry(fo.p3_parse_name('P3FieldPos_08_w_Bone')))    # Golden-only type
        self.assertIsNone(fo.ps2_entry(dict(type=0, id=0, resid=3, anim=0, flags=0)))   # Id 0 = anchor only

    def test_model_archive(self):
        self.assertEqual(fo.rmd_arc_for(8, 3), 'field/pack/f008_003_rmd.arc')
        self.assertEqual(fo.rmd_arc_for(1, 2), 'field/pack/f001_001_rmd.arc')              # winter variant -> base
        self.assertEqual(fo.rmd_arc_for(17, 6), 'field/pack/f017_003_rmd.arc')
        self.assertEqual(fo.rmd_arc_for(8, 14), 'field/pack/f008_009_rmd.arc')
        self.assertEqual(fo.rmd_arc_for(61, 2), 'field/pack/f041_000_rmd.arc')            # dungeon runtime id
        self.assertEqual(fo.rmd_arc_for(44, 1), 'field/pack/f044_000_rmd.arc')            # dungeon file id
        self.assertEqual(fo.object_model_member('f041_013.AMD', 2), 'm041_002.AMD')

    def test_movie_numbers(self):
        self.assertEqual([fo.ps2_table_row_for_number(n) for n in (1, 12, 14, 20)], [1, 12, 13, 19])
        self.assertIsNone(fo.ps2_table_row_for_number(13))
        self.assertIsNone(fo.ps2_table_row_for_number(31))
        self.assertEqual(fo.movie_number_to_name(14), 'P4CT014')
        self.assertIsNone(fo.movie_number_to_name(0))
        self.assertEqual(sorted(fo.PS2_MOVIE_ROWS), list(range(23)))


def math_pi_half():
    import math
    return math.pi / 2


class SyntheticStreams(unittest.TestCase):
    def test_ps2_user_data_reader(self):
        arrays = [('per3FieldObjectType', 0), ('per3FieldObjectId', 31), ('per3FieldObjectAnim', 1), ('per3FieldObjectCollis', 0), ('per3FieldObjectResid', 2)]
        frame = struct.pack('<9f3fiI', 1, 0, 0, 0, 1, 0, 0, 0, 1, 5.0, 6.0, 7.0, -1, 0)
        frames = chunk(1, struct.pack('<I', 2) + frame + frame)
        ext_empty, ext_obj = chunk(3, b''), chunk(3, chunk(0x11F, user_data(arrays)))
        clump = chunk(0x10, chunk(1, struct.pack('<III', 1, 0, 0)) + chunk(0x0E, frames + ext_empty + ext_obj))
        got = fo.ps2_rws_objects(chunk(0x16, b'') + clump)
        self.assertEqual(len(got), 1)
        g = got[0]
        self.assertEqual((g['clump'], g['frame'], g['Type'], g['Id'], g['Anim'], g['Collis'], g['Resid']), (0, 1, 0, 31, 1, 0, 2))
        self.assertEqual([round(x, 1) for x in g['pos']], [5.0, 6.0, 7.0])

    def test_gmo_bones(self):
        def cmd(t, payload):
            return struct.pack('<HHI', t, 0, 8 + len(payload)) + payload

        def bone(name, cmds):
            nm = name.encode() + b'\0'
            h = 16 + len(nm)
            h = (h + 3) & ~3
            body = nm.ljust(h - 16, b'\0') + b''
            kids = b''.join(cmds)
            return struct.pack('<HHIII', 4, h, h + len(kids), h, h) + body + kids

        b1 = bone('root_Bone', [cmd(0x8048, struct.pack('<3f', 1, 2, 3)), cmd(0x8049, struct.pack('<3f', 0, 1.5, 0))])
        b2 = bone('P3FieldPos_01_f_031_on_r3_Bone', [cmd(0x8041, struct.pack('<I', 0x41000)), cmd(0x8048, struct.pack('<3f', 4, 5, 6))])
        model_kids = b1 + b2
        model = struct.pack('<HHIII', 3, 16, 16 + len(model_kids), 16, 16) + model_kids
        root = struct.pack('<HHIII', 2, 16, 16 + len(model), 16, 16) + model
        gmo = b'OMG.00.1PSP' + b'\0' * 5 + root
        bones = fo.gmo_bones(gmo)
        self.assertEqual([b['name'] for b in bones], ['root_Bone', 'P3FieldPos_01_f_031_on_r3_Bone'])
        self.assertEqual(tuple(round(x, 3) for x in bones[0]['t']), (1.0, 2.0, 3.0))
        self.assertEqual(tuple(round(x, 3) for x in bones[1]['t']), (4.0, 5.0, 6.0))
        self.assertEqual(bones[1]['parent_ref'], 0x41000)
        amd = b'CHNK' + struct.pack('<I', 1) + b'MODEL_DATA'.ljust(16, b'\0') + struct.pack('<II', 0x101, len(gmo)) + gmo
        rec = fo.object_records(amd)
        self.assertEqual(len(rec), 1)
        self.assertEqual((rec[0]['resid'], rec[0]['id'], rec[0]['bone'], rec[0]['pos']), (1, 31, 1, (4.0, -5.0, -6.0)))


class MapAndDoc(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))

    def test_totals(self):
        m = self.m
        rows = [r for v in m['objects_by_field'].values() for r in v]
        self.assertEqual((m['golden_fields'], len(m['objects_by_field']), m['golden_objects'], len(rows)), (170, 170, 1003, 1003))
        self.assertEqual(sum(m['golden_type_counts'].values()), 1003)
        self.assertEqual(m['golden_type_counts']['0'], 791)
        self.assertEqual(sum(1 for r in rows if r[2] == 0), 791)
        self.assertEqual(sum(m['name_shapes'].values()), 1003)
        self.assertEqual(m['ps2'], dict(p01_files=142, rws=451, objects=872, type_counts={'0': 781, '1': 91}, rws_with_shadow_collis=400, rws_with_camera_collis=4))
        self.assertEqual(m['comparison']['t0: Golden type 0, same id'], 404)
        self.assertEqual(sum(m['position'].values()), 404)
        self.assertEqual(m['position']['P3FieldPos pose == PS2 frame position'], 379)

    def test_verdicts(self):
        m = self.m
        self.assertEqual(len(m['not_in_golden_17']), 17)
        self.assertIn('Resid 11', m['not_in_golden_17']['m007_311'])
        self.assertEqual(sum(1 for v in m['not_in_golden_17'].values() if v.startswith('used by no')), 16)
        self.assertEqual(m['ps2_bf_0x100d_calls']['args'], {'(-1,102)': 18})
        self.assertEqual(set(m['voice_partitions_absent_in_golden']), {'V095001', 'V095002', 'V095003', 'V220001', 'V451001', 'V452001'})
        self.assertEqual(m['voice_partitions_absent_in_golden'], fo.VOICE_PARTITIONS_ABSENT_IN_GOLDEN)
        self.assertEqual(m['winter_base'], {'%d_%03d' % k: '%d_%03d' % v for k, v in fo.WINTER_BASE.items()})
        self.assertNotIn('13', m['movie_play']['ps2_numbers'])
        self.assertEqual(m['movie_play']['ps2_numbers']['14'], 20)

    def test_doc(self):
        doc = DOC.read_text(encoding='utf-8')
        for token in ('P3FieldPos', 'FUN_0084F1D0', 'FUN_00828EA0', '0xDF8', 'FldResource_RequestEntryLoads', 'WINTER_BASE', 'm007_311', 'V220001', 'MOVIE_PLAY', 'not witnessed'.capitalize()):
            self.assertIn(token, doc)


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class InstalledData(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import formats
        cls.formats = formats
        cls.f = open(STEAM / 'data.cpk', 'rb')
        cls.read = staticmethod(formats.file_reader(cls.f))
        cls.entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(cls.read)}
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))

    @classmethod
    def tearDownClass(cls):
        cls.f.close()

    def members(self, path):
        o, s, x = self.entries[path]
        d = self.read(o, s)
        if s != x:
            d = self.formats.crilayla(d)
        return {n: d[off:off + size] for n, off, size in self.formats.pak_entries(d)[1]}

    def test_every_field_model_matches_the_committed_rows(self):
        total = 0
        for field, rows in self.m['objects_by_field'].items():
            mem = self.members('field/pack/f%s.arc' % field)
            got = []
            for name in sorted(mem):
                if name.lower().startswith('f') and name.lower().endswith('.amd'):
                    for r in fo.object_records(mem[name]):
                        got.append([name.rsplit('.', 1)[0].lower(), r['resid'], r['type'], r['id'], r['anim'], r['flags'], r['player']])
            self.assertEqual(sorted(got), sorted(rows), field)
            total += len(got)
        self.assertEqual(total, 1003)

    def test_every_type0_object_resolves_to_a_model_member(self):
        cache = {}
        n = 0
        for field, rows in self.m['objects_by_field'].items():
            if not any(r[2] == 0 for r in rows):
                continue
            major, minor = int(field[:3]), int(field[4:])
            arc = fo.rmd_arc_for(major, minor)
            if arc not in cache:
                cache[arc] = {k.lower() for k in self.members(arc)}
            for stem, resid, typ, ident, anim, flags, player in rows:
                if typ == 0:
                    self.assertIn(fo.object_model_member(stem + '.AMD', ident).lower(), cache[arc], (field, stem, ident))
                    n += 1
        self.assertEqual(n, 791)


if __name__ == '__main__':
    unittest.main()
