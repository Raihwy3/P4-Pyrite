#!/usr/bin/env python3
"""docs/golden_mode/specs/re/boot-chain-survey-b10.md and golden-survey-b10-ps2-map.json: the classification of the remaining same-name / renamed Golden files of the
boot chain (FLD_EFFECT.BIN, FLD_LMAP*.BIN, TRAEST.EPL, PSC_BASIC.BIN, the card TMX, P4STAFF.BIN) and the one exact converter among them, `golden_to_ps2_fld_effect`
(the Golden archive without its third member is byte-identical to the PS2 file). Reads only committed documents. When the environment names the owner's files
(P4PC_SURVEY_PS2_FLD_EFFECT, P4PC_SURVEY_GOLDEN_FLD_EFFECT) the converter is also run on them."""
import hashlib
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-survey-b10-ps2-map.json'
DOC = RE_DIR / 'boot-chain-survey-b10.md'
ENTRY = 0x100
ALIGN = 0x40
FLD_EFFECT_PS2_MEMBERS = ['ENCONT_N.EPL', 'F_HAKEN.EPL']
FLD_EFFECT_GOLDEN_MEMBERS = ['ENCONT_N.EPL', 'F_HAKEN.EPL', 'P_HAKEN.EPL']


class Refused(Exception):
    pass


def parse_ps2_archive(data):
    buf = data + bytes(ENTRY)
    out, off = [], 0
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


def golden_to_ps2_fld_effect(golden):
    """Golden field/fld_effect.bin (data.cpk): the same kind-1 container with one more member -> the PS2 archive: the two PS2 members in PS2 order."""
    members = parse_ps2_archive(golden)
    if [n for n, _ in members] != FLD_EFFECT_GOLDEN_MEMBERS:
        raise Refused('Golden members are not the three known ones in order')
    return write_ps2_archive(members[:2])


SPR_HEADER = 0x20
SPRITE_BYTES = 0x80
TMX_HEADER = 0x40
LMAP_AREA_NAMES = ['l_map_s_dou.spr', 'l_map_s_inaba.spr', 'l_map_s_jyu.spr', 'l_map_s_same.spr', 'l_map_s_yaso.spr']     # the PS2 order (alphabetical)


def parse_pak2(data):
    count, = struct.unpack_from('<I', data, 0)
    off, out = 4, []
    for _ in range(count):
        name = data[off:off + 32].split(b'\0')[0].decode('latin1')
        size, = struct.unpack_from('<I', data, off + 32)
        out.append((name, data[off + 36:off + 36 + size]))
        off += 36 + size
    if off != len(data):
        raise Refused('trailing bytes after the last PAK v2 member')
    return out


def parse_one_texture_spr(spr):
    """SPR0 with exactly one TMX0 texture: -> (texture bytes, [sprite entry bytes])."""
    if spr[8:12] != b'SPR0':
        raise Refused('not an SPR0 member')
    tc, sc = struct.unpack_from('<hh', spr, 0x14)
    if tc != 1:
        raise Refused('expected one texture')
    off, = struct.unpack_from('<I', spr, SPR_HEADER + 4)
    size, = struct.unpack_from('<I', spr, off + 4)
    entries = []
    for i in range(sc):
        eo, = struct.unpack_from('<I', spr, SPR_HEADER + 8 * (tc + i) + 4)
        entries.append(spr[eo:eo + SPRITE_BYTES])
    return spr[off:off + size], entries


def write_one_texture_spr(tex, entries):
    tc, sc = 1, len(entries)
    sprites_at = SPR_HEADER + 8 * (tc + sc)
    pos = (sprites_at + SPRITE_BYTES * sc + 63) // 64 * 64        # the PS2 files start the texture at a 0x40 boundary
    out = bytearray(pos + len(tex))
    out[8:12] = b'SPR0'
    struct.pack_into('<II', out, 0, 1, 0)
    struct.pack_into('<I', out, 0x0C, SPR_HEADER)
    struct.pack_into('<I', out, 0x10, len(out) - 4)
    struct.pack_into('<hhII', out, 0x14, tc, sc, SPR_HEADER, SPR_HEADER + 8 * tc)
    struct.pack_into('<II', out, SPR_HEADER, 0, pos)
    out[pos:] = tex
    for i, e in enumerate(entries):
        struct.pack_into('<II', out, SPR_HEADER + 8 * (tc + i), 0, sprites_at + SPRITE_BYTES * i)
        out[sprites_at + SPRITE_BYTES * i:sprites_at + SPRITE_BYTES * (i + 1)] = e
    return bytes(out)


def downscale_tmx8_2x(tmx):
    """Doubled 8-bit TMX0 (flag 1, 0x13) -> the PS2 texture: every other pixel of every other row (index decimation keeps the 256-entry palette valid), flag 0."""
    if tmx[:2] != b'\0' or tmx[8:11] != b'TMX':
        raise Refused('not a TMX0')
    flag, total = struct.unpack_from('<HI', tmx, 2)
    pal, w, h, psm = struct.unpack_from('<HHHH', tmx, 0x10)
    if psm != 0x13 or flag != 1 or w % 2 or h % 2 or total != len(tmx) or total != TMX_HEADER + 0x400 + w * h:
        raise Refused('not a doubled 8-bit TMX0')
    pix = tmx[TMX_HEADER + 0x400:]
    out = bytearray()
    for y in range(0, h, 2):
        out += pix[y * w:(y + 1) * w][0::2]
    head = bytearray(tmx[:TMX_HEADER + 0x400])
    struct.pack_into('<HI', head, 2, 0, TMX_HEADER + 0x400 + len(out))
    struct.pack_into('<HH', head, 0x12, w // 2, h // 2)
    return bytes(head) + bytes(out)


def golden_to_ps2_lmap_area(golden_arc):
    """Golden field/lmap_spr/l_map_NN.arc (PAK v2, 10 members) -> the PS2 FLD_LMAP(N+1).BIN: the five PS2 names, in PS2 order, each the Golden SPR with its (identical)
    sprite entries and the texture downscaled 2 x 2 -> 1 with the doubled flag cleared."""
    members = dict(parse_pak2(golden_arc))
    out = []
    for name in LMAP_AREA_NAMES:
        if name not in members:
            raise Refused('missing %s' % name)
        tex, entries = parse_one_texture_spr(members[name])
        out.append((name, write_one_texture_spr(downscale_tmx8_2x(tex), entries)))
    return write_ps2_archive(out)


def lmap_arc_for(ps2_area_file_index):
    """FLD_LMAPk.BIN (k = 2..7) -> the Golden arc number (measured by art similarity: k - 1)."""
    if not 2 <= ps2_area_file_index <= 7:
        raise Refused('no Golden arc')
    return ps2_area_file_index - 1


class Model(unittest.TestCase):
    def synthetic(self):
        return write_ps2_archive([(n, bytes([i + 1]) * (100 + 70 * i)) for i, n in enumerate(FLD_EFFECT_GOLDEN_MEMBERS)])

    def test_converter(self):
        out = golden_to_ps2_fld_effect(self.synthetic())
        self.assertEqual([n for n, _ in parse_ps2_archive(out)], FLD_EFFECT_PS2_MEMBERS)
        self.assertEqual(parse_ps2_archive(out), parse_ps2_archive(self.synthetic())[:2])
        with self.assertRaises(Refused):
            golden_to_ps2_fld_effect(write_ps2_archive(parse_ps2_archive(self.synthetic())[:2]))

    def test_lmap_converter(self):
        def tex(w, h, flag):
            head = bytearray(TMX_HEADER + 0x400)
            struct.pack_into('<HHI', head, 0, 2, flag, TMX_HEADER + 0x400 + w * h)
            head[8:12] = b'TMX0'
            struct.pack_into('<HHHH', head, 0x10, 1, w, h, 0x13)
            return bytes(head) + bytes((x * 7 + y) % 251 for y in range(h) for x in range(w))
        ent = lambda r: struct.pack('<I', 0) * 5 + struct.pack('<i', 0) + struct.pack('<I', 4) + bytes(0x54 - 0x1C) + struct.pack('<4I', *r) + bytes(0x80 - 0x64)
        members = [(n, write_one_texture_spr(tex(16, 16, 1), [ent((1, 1, 15, 15)), ent((0, 0, 0, 0))])) for n in LMAP_AREA_NAMES + ['l_map_s_okina.spr']]
        arc = struct.pack('<I', len(members)) + b''.join(n.encode().ljust(32, b'\0') + struct.pack('<I', len(p)) + p for n, p in members)
        out = parse_ps2_archive(golden_to_ps2_lmap_area(arc))
        self.assertEqual([n for n, _ in out], LMAP_AREA_NAMES)
        t, entries = parse_one_texture_spr(out[0][1])
        self.assertEqual(struct.unpack_from('<HHHH', t, 0x10), (1, 8, 8, 0x13))
        self.assertEqual(struct.unpack_from('<H', t, 2)[0], 0)
        self.assertEqual(len(t), TMX_HEADER + 0x400 + 64)
        self.assertEqual(entries, parse_one_texture_spr(members[0][1])[1])
        self.assertEqual(t[TMX_HEADER + 0x400:TMX_HEADER + 0x400 + 8], bytes((x * 14 + 0) % 251 for x in range(8)))      # row 0, every other pixel
        with self.assertRaises(Refused):
            downscale_tmx8_2x(tex(16, 16, 0))
        with self.assertRaises(Refused):
            golden_to_ps2_lmap_area(struct.pack('<I', 0))

    def test_lmap_mapping(self):
        self.assertEqual([lmap_arc_for(k) for k in range(2, 8)], [1, 2, 3, 4, 5, 6])
        with self.assertRaises(Refused):
            lmap_arc_for(8)


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_fld_effect(self):
        f = self.m['fld_effect']
        self.assertEqual([n for n, _ in f['ps2']['members']], FLD_EFFECT_PS2_MEMBERS)
        self.assertEqual([n for n, _ in f['golden']['members']], FLD_EFFECT_GOLDEN_MEMBERS)
        pos = sum(ENTRY + (s + ALIGN - 1) // ALIGN * ALIGN for _, s in f['ps2']['members']) + ENTRY
        self.assertEqual(pos, f['ps2']['size'])
        self.assertEqual(f['golden']['size'], sum(ENTRY + (s + ALIGN - 1) // ALIGN * ALIGN for _, s in f['golden']['members']) + ENTRY)
        self.assertTrue(f['first_two_members_identical'] and f['converted_equals_ps2'])

    def test_lmap(self):
        m = self.m['fld_lmap']
        self.assertEqual(sorted(x['name'] for x in m['ps2_common']['members']), ['l_map_color.spr', 'l_map_font.spr', 'l_map_itamask.spr', 'l_map_mask.spr', 'l_map_telop.spr'])
        self.assertEqual(sum(x['spr'][1] for x in m['ps2_common']['members']), 39)
        golden_names = [x['name'] for x in m['golden_arc_example']['members']]
        self.assertEqual(len(golden_names), 10)
        ps2_area = [x['name'] for x in m['ps2_area_example']['members']]
        self.assertTrue(set(ps2_area) < set(golden_names))
        self.assertTrue(all(x['spr'][2][0][3] == 1 and x['spr'][2][0][:2] == [1024, 1024] for x in m['golden_arc_example']['members'][1:]))
        self.assertTrue(all(x['spr'][2][0][3] == 0 and x['spr'][2][0][:2] == [512, 512] for x in m['ps2_area_example']['members']))
        self.assertEqual(m['mapping_by_art_similarity'], {'FLD_LMAP%d.BIN' % k: 'l_map_0%d.arc' % lmap_arc_for(k) for k in range(2, 8)})

    def test_others(self):
        t = self.m['traest']
        self.assertEqual((t['ps2']['size'], t['golden']['size'], t['ps2']['parts'], t['golden']['parts']), (58496, 52224, 25, 20))
        p = self.m['psc_basic']
        self.assertEqual((p['ps2']['entries'], p['golden']['entries'], p['ps2']['size'], p['golden']['size']), (10, 7, 242456, 235008))
        c = self.m['card_tmx']
        self.assertEqual([x['size'] for x in c['ps2']], [33856] * 3)
        self.assertEqual([x['size'] for x in c['golden']], [263232, 525376])
        for x in c['ps2'] + c['golden']:
            self.assertEqual(x['size'], 0x40 + 0x400 + x['width'] * x['height'])
        s = self.m['staff']
        self.assertEqual(s['ps2']['size'], sum(ENTRY + (z + ALIGN - 1) // ALIGN * ALIGN for _, z in s['ps2']['members']) + ENTRY)
        self.assertEqual(s['golden']['size'], sum(ENTRY + (z + ALIGN - 1) // ALIGN * ALIGN for _, z in s['golden']['members']) + ENTRY)

    def test_document(self):
        for needle in ('golden_to_ps2_fld_effect', 'golden_to_ps2_lmap_area', 'byte-identical', 'l_map_0(k-1).arc', 'p4gstaff.bin', 'psc_basic.bin', 'w_c00.tmx', 'TRAEST.EPL', '0x14EC50', '0x64E590',
                       self.m['fld_effect']['ps2']['sha256']):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_SURVEY_PS2_LMAP2') and os.environ.get('P4PC_SURVEY_GOLDEN_LMAP01'), 'owner files not named in the environment')
class RealLmap(unittest.TestCase):
    def test_real(self):
        ps2 = parse_ps2_archive(Path(os.environ['P4PC_SURVEY_PS2_LMAP2']).read_bytes())
        out = parse_ps2_archive(golden_to_ps2_lmap_area(Path(os.environ['P4PC_SURVEY_GOLDEN_LMAP01']).read_bytes()))
        self.assertEqual([n for n, _ in out], [n for n, _ in ps2])
        self.assertEqual([len(p) for _, p in out], [len(p) for _, p in ps2])             # the member sizes equal the PS2's exactly
        for (_, a), (_, b) in zip(out, ps2):
            ta, ea = parse_one_texture_spr(a)
            tb, eb = parse_one_texture_spr(b)
            key = lambda e: (struct.unpack_from('<i', e, 0x14)[0], struct.unpack_from('<I', e, 0x18)[0], struct.unpack_from('<4I', e, 0x54))
            self.assertEqual([key(e) for e in ea], [key(e) for e in eb])                  # same texture index, mode word and rectangle per sprite
            self.assertEqual(struct.unpack_from('<HHHH', ta, 0x10), struct.unpack_from('<HHHH', tb, 0x10))      # same width, height, psm


@unittest.skipUnless(os.environ.get('P4PC_SURVEY_PS2_FLD_EFFECT') and os.environ.get('P4PC_SURVEY_GOLDEN_FLD_EFFECT'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        p = Path(os.environ['P4PC_SURVEY_PS2_FLD_EFFECT']).read_bytes()
        g = Path(os.environ['P4PC_SURVEY_GOLDEN_FLD_EFFECT']).read_bytes()
        self.assertEqual(hashlib.sha256(p).hexdigest(), m['fld_effect']['ps2']['sha256'])
        self.assertEqual(hashlib.sha256(g).hexdigest(), m['fld_effect']['golden']['sha256'])
        self.assertEqual(golden_to_ps2_fld_effect(g), p)


if __name__ == '__main__':
    unittest.main()
