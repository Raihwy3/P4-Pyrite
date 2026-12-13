#!/usr/bin/env python3
"""docs/golden_mode/specs/re/field-env-cmr-p01-pm-golden-vs-ps2.md and golden-field-env-cmr-pm-map.json: the ENV/CMR/P00/P01/PM reference converters.

Synthetic cases always run. With the Golden install (P4PC_GOLDEN_DIR, default the Steam path) every installed fd arc ENV/CMR is converted and checked,
and every PM1/PM2/PM3 of data_e.cpk/data.cpk is validated (no PS2 data is read here)."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_field_convert as cv  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-field-env-cmr-pm-map.json'
DOC = RE_DIR / 'field-env-cmr-p01-pm-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def fake_env(version=cv.ENV_GOLDEN_VERSION, size=1504, fill=0xAB):
    d = bytearray([fill]) * size
    struct.pack_into('<II', d, 0, cv.ENV_MAGIC, version)
    d[0x294:0x374] = b'\0' * 0xE0
    return bytes(d)


class Converters(unittest.TestCase):
    def test_kind1_roundtrip(self):
        blob = cv.build_kind1([('f008_003.ENV', b'e' * 1024), ('f008_003_001.FBN', b'b' * 100)])
        m = cv.kind1_members(blob)
        self.assertEqual(list(m), ['f008_003.ENV', 'f008_003_001.FBN'])
        self.assertEqual(m['f008_003_001.FBN'], b'b' * 100)
        self.assertEqual(len(blob) % 0x40, 0)

    def test_env_golden_to_ps2(self):
        g = fake_env()
        o = cv.env_golden_to_ps2(g)
        self.assertEqual(len(o), 1024)
        self.assertEqual(struct.unpack_from('<II', o, 0), (cv.ENV_MAGIC, 0x10008))
        self.assertEqual(o[8:0x294], g[8:0x294])             # same layout, same gates
        self.assertEqual(o[0x374:0x37C], g[0x374:0x37C])     # mipmap floats
        self.assertEqual(o[0x294:0x374], b'\0' * 0xE0)       # PS2 fog block empty
        self.assertEqual(o[0x37C:], b'\0' * (1024 - 0x37C))  # Golden-only tail dropped
        with self.assertRaises(ValueError):
            cv.env_golden_to_ps2(b'\0' * 1504)

    def test_env_fog_merge(self):
        o = cv.env_golden_to_ps2(fake_env())
        rec = struct.pack('<I', 1) + bytes(range(1, cv.ENV_FOG_STRIDE - 3))
        rec = rec[:cv.ENV_FOG_STRIDE].ljust(cv.ENV_FOG_STRIDE, b'\0')
        m = cv.env_merge_fog(o, {2: rec})
        self.assertEqual(len(m), 1024)
        self.assertEqual(m[0x294 + 2 * 0x38:0x294 + 3 * 0x38], rec)
        self.assertEqual(m[0x294:0x294 + 2 * 0x38], b'\0' * 0x70)
        self.assertEqual(struct.unpack_from('<I', m, 4)[0], 0x10008)
        low = bytearray(o)
        struct.pack_into('<I', low, 4, 0x10006)
        self.assertEqual(struct.unpack_from('<I', cv.env_merge_fog(bytes(low), {0: rec}), 4)[0], 0x10007)
        with self.assertRaises(ValueError):
            cv.env_merge_fog(o, {0: bytes(0x38)})
        self.assertEqual(cv.ENV_FOG_TABLE, {})

    def test_env_fields_cover_the_ps2_read_range(self):
        ends = max(o + l for o, l, v, n in cv.ENV_FIELDS)
        self.assertEqual(ends, cv.ENV_PS2_READ_END)
        gates = [v for o, l, v, n in cv.ENV_FIELDS]
        self.assertEqual(max(gates), cv.ENV_PS2_VERSION)

    def test_golden_env_resolver(self):
        g = cv.golden_env_state
        self.assertEqual(g(6, 1, 0, 5, False, False), 201)
        self.assertEqual((g(6, 1, 1, 2, False, False), g(6, 1, 1, 5, False, False)), (601, 701))
        self.assertEqual((g(6, 1, 0, 5, True, False), g(6, 1, 2, 3, True, False)), (811, 801))   # flag 0x8A: conditions 0/2 add +800 (+810 at period 5)
        self.assertEqual(g(6, 1, 1, 3, True, False), 1)                                          # ... the others keep the base state: no +900 variant
        self.assertEqual((g(6, 1, 5, 2, False, False), g(6, 1, 7, 2, False, False), g(6, 1, 7, 5, False, False)), (451, 151, 251))
        self.assertEqual((g(6, 1, 2, 3, False, True), g(6, 1, 2, 3, False, False), g(6, 1, 3, 3, False, False)), (651, 401, 651))
        self.assertEqual((g(8, 5, 0, 5, False, True), g(8, 5, 0, 5, False, False), g(8, 5, 0, 2, False, True), g(8, 5, 0, 2, False, False)), (755, 205, 655, 5))
        self.assertEqual((g(0x1C, 2, 0, 0, False, False, flag_f12=True), g(0x1C, 2, 0, 0, False, False)), (3, 2))
        self.assertEqual(g(6, 0x12, 0, 5, False, True), 215)                                     # winter rename (6, 0x12) -> (6, 0xF)
        self.assertEqual(cv.ps2_env_state(6, 1, 1, 3, True, False), 901)                         # the PS2 resolver's +900 that Golden never asks for
        self.assertEqual(cv.ps2_env_state(6, 1, 2, 5, False, False), 501)

    def test_golden_arc_for_ps2_p00(self):
        have = {'fd006_001.arc', 'fd040_000.arc', 'fd047_000.arc', 'fd067_001.arc', 'fd067_002.arc'}
        f = cv.golden_arc_for_ps2_p00
        self.assertEqual(f('f006_001', have), 'fd006_001.arc')
        self.assertEqual([f('f040_001', have), f('f040_002', have), f('f047_002', have)], ['fd040_000.arc', 'fd040_000.arc', 'fd047_000.arc'])
        self.assertEqual(f('f067_003', have), 'fd067_002.arc')
        self.assertIsNone(f('f013_007', have))

    def test_env_state_alias(self):
        have = {1, 101, 151, 301, 401, 601, 651, 801}
        self.assertEqual(cv.env_state_candidates(401, have), 401)
        self.assertEqual(cv.env_state_candidates(901, have), 801)       # the 28 packs without a +900 variant
        self.assertEqual(cv.env_state_candidates(201, have), 101)       # 201 -> lower hundreds with the same base state: 101
        self.assertEqual(cv.env_state_candidates(850, have), 801)       # nearest
        self.assertIsNone(cv.env_state_candidates(901, set()))

    def test_cmr_golden_to_ps2(self):
        g = bytearray(608)
        struct.pack_into('<II', g, 0, cv.CMR_MAGIC, 0x10002)
        g[0x10:0x250] = bytes(range(256)) * 2 + bytes(0x240 - 512)
        g[0x250:0x260] = bytes(g[:16])
        o = cv.cmr_golden_to_ps2(bytes(g))
        self.assertEqual(len(o), 1024)
        self.assertEqual(o[:0x250], bytes(g[:0x250]))
        self.assertEqual(o[0x250:], b'\0' * (1024 - 0x250))
        with self.assertRaises(ValueError):
            cv.cmr_golden_to_ps2(b'\0' * 608)

    def test_p00_conversion_by_name(self):
        members = {'f008.bf': b'bf' * 10, 'f008_003.ENV': fake_env(), 'f008_003.CMR': bytes(1024), 'f008_003_000.FBN': b'x' * 1024, 'h008_003.bin': b'h' * 64}
        # CMR of zeros has no magic: dropped; a valid one is converted
        g = bytearray(608)
        struct.pack_into('<II', g, 0, cv.CMR_MAGIC, 0x10002)
        members['f008_003.CMR'] = bytes(g)
        out = cv.kind1_members(cv.p00_from_golden_members(members))
        self.assertEqual(list(out), ['f008.bf', 'f008_003.ENV', 'f008_003.CMR', 'f008_003_000.FBN', 'h008_003.bin'])
        self.assertEqual(len(out['f008_003.ENV']), 1024)
        self.assertEqual(len(out['f008_003.CMR']), 1024)
        self.assertEqual(out['f008_003_000.FBN'], b'x' * 1024)

    def test_rws_stand_ins_walk_exactly(self):
        for variant, expect in (('A', [0x03]), ('B', [0x16, 0x10])):
            blob = cv.kind1_members(cv.p01_stand_in('f008_003', variant))['f008_003.rws']
            chunks, exact = cv.rws_top_chunks(blob)
            self.assertTrue(exact)
            self.assertEqual([c[0] for c in chunks], expect)
            self.assertTrue(all(c[2] == 0x1C020037 for c in chunks))

    def test_pm_check(self):
        def pm(magic, variant, recs, payload=b''):
            head = struct.pack('<8I', 0, 0, int.from_bytes(magic, 'little'), 0, len(recs), variant, 0, 0)
            table = b''.join(struct.pack('<4I', *r) for r in recs)
            body = head + table
            return body + payload.ljust(256, b'\0')
        base = 0x20 + 16 * 2
        good = pm(b'PMD3', 12, [(4, 60, 1, base), (4, 60, 0, base + 60)])
        self.assertEqual(cv.pm_check('PM3', good), [])
        self.assertTrue(cv.pm_check('PM3', pm(b'PMD1', 12, [(4, 60, 1, base)])))
        self.assertIn('unknown record code 99', cv.pm_check('PM3', pm(b'PMD3', 12, [(99, 60, 1, base)])))
        self.assertTrue(any('element size' in p for p in cv.pm_check('PM3', pm(b'PMD3', 12, [(4, 64, 1, base)]))))
        self.assertTrue(any('beyond the file' in p for p in cv.pm_check('PM3', pm(b'PMD3', 12, [(4, 60, 1000, base)]))))

    def test_map_and_doc(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        doc = DOC.read_text(encoding='utf-8')
        self.assertEqual(m['env']['validation_problems'], 0)
        self.assertEqual(m['pm']['PM1']['counts']['compared'], 861)
        self.assertEqual(m['pm']['PM2']['golden_problem_kinds'], {})
        self.assertEqual(len(m['env_fields']), len(cv.ENV_FIELDS))
        rr = m['rmd_relocation']
        self.assertEqual(len(rr['models']), 51)
        self.assertEqual(sum(rr['counts'].values()), 51)
        self.assertEqual(rr['ps2_models_in_a_P01_pack'] + rr['ps2_models_only_in_field_rmd_dir'], 51)
        self.assertEqual(sum(rr['resolution_counts'].values()), 51)
        self.assertEqual((rr['resolution_counts']['confirmed'], rr['resolution_counts']['not-in-golden']), (9, 17))
        self.assertIn('f013_007', m['p00_relocation'])
        self.assertIn('byte-identical', m['p00_relocation']['dungeon_floors_40_49'])
        for token in ('0x10014', '0x10008', 'FldEnvironmentLoad', 'FldCamReadRecord', 'ParseArchive', 'e550_080', 'UNWITNESSED', 'fog'):
            self.assertIn(token, doc)


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class InstalledFiles(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import formats  # tools/golden_mode/formats.py
        cls.formats = formats
        cls.cpks = {}
        for name in ('data.cpk', 'data_e.cpk'):
            p = STEAM / name
            if p.is_file():
                f = open(p, 'rb')
                r = formats.file_reader(f)
                cls.cpks[name] = (f, r, {path.lower(): (off, st, ex) for path, off, st, ex in formats.cpk_entries(r)})

    @classmethod
    def tearDownClass(cls):
        for f, r, e in cls.cpks.values():
            f.close()

    def read(self, name, path):
        f, r, e = self.cpks[name]
        off, st, ex = e[path]
        d = r(off, st)
        return self.formats.crilayla(d) if st != ex else d

    def test_every_fd_arc_env_and_cmr_converts(self):
        e = self.cpks['data.cpk'][2]
        n_env = n_cmr = 0
        for path in e:
            if path.startswith('field/pack/fd') and path.endswith('.arc'):
                d = self.read('data.cpk', path)
                for name, off, size in self.formats.pak_entries(d)[1]:
                    low = name.lower()
                    if low.endswith('.env'):
                        o = cv.env_golden_to_ps2(d[off:off + size])
                        self.assertEqual(len(o), 1024)
                        n_env += 1
                    elif low.endswith('.cmr'):
                        self.assertEqual(len(cv.cmr_golden_to_ps2(d[off:off + size])), 1024)
                        n_cmr += 1
        self.assertGreater(n_env, 500)
        self.assertGreater(n_cmr, 100)

    def test_every_pm_file_validates(self):
        e_all = {}
        for name in ('data.cpk', 'data_e.cpk'):
            for path in self.cpks[name][2]:
                if path.endswith(('.pm1', '.pm2', '.pm3')):
                    e_all[path] = name
        problems = {}
        for path, name in e_all.items():
            kind = path[-3:].upper()
            for p in cv.pm_check(kind, self.read(name, path)):
                problems.setdefault(path, []).append(p)
        # the single known short file (e550_080.pm1: header declares 16 bytes more than the file holds)
        self.assertEqual(sorted(problems), ['event/e550/e550_080.pm1'])
        self.assertGreater(len(e_all), 2000)


if __name__ == '__main__':
    unittest.main()
