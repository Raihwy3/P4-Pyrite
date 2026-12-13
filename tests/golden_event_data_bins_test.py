#!/usr/bin/env python3
"""docs/golden_mode/specs/re/community-bin-golden-vs-ps2.md, fishing-bin-golden-vs-ps2.md and golden-community-bin-ps2-map.json,
golden-fishing-bin-ps2-map.json: the two PS2 event archives EVENT_DATA/COMMUNITY.BIN (cmmRankUp.c: rank-up screen: 7 effect members, a
texture, a message bank and one SPR set, all looked up BY NAME) and EVENT/FISHING.BIN (the fishing task 0x24B870: five effect members and one
SPR set, looked up by name), as executable models with the two reference converters `golden_to_ps2_community` and `golden_to_ps2_fishing`
(Golden's archives -> the PS2 archives with the PS2 member names), and checks of the committed data tables against the documents. Reads only
committed documents. When the environment names the owner's files (P4PC_COMMUNITY_PS2, P4PC_COMMUNITY_GOLDEN, P4PC_FISHING_PS2,
P4PC_FISHING_GOLDEN) the models and converters are also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP_C = RE_DIR / 'golden-community-bin-ps2-map.json'
DOC_C = RE_DIR / 'community-bin-golden-vs-ps2.md'
MAP_F = RE_DIR / 'golden-fishing-bin-ps2-map.json'
DOC_F = RE_DIR / 'fishing-bin-golden-vs-ps2.md'

ENTRY = 0x100
ALIGN = 0x40
ROOT = 0x90
PART = 0xC0
SPR_HEADER = 0x20
SPRITE_BYTES = 0x80
TMX_HEADER = 0x40
PSM_BYTES = {0x13: 1.0, 0x14: 0.5}
MAX_VERSION = 210            # sltiu 0xD3 at 0x484D38 (the assert is a no-op in retail, see event-icon-bin-golden-vs-ps2.md)
MAX_KIND = 32                # sltiu 0x21 at 0x484DD8

# COMMUNITY.BIN: the PS2 members in file order; the first nine names are looked up by cmmRankUp.c, the SPR through the name pointer at 0x763750
PS2_COMMUNITY = ['CMY01_02.EPL', 'CMY02_01.EPL', 'CMY04_06.EPL', 'CMY05_05.EPL', 'c_card_gra.tmx', 'rank_up01.spr', 'msg_RANKUP.bmd',
                 'P_GET3.EPL', 'E_KIRA.EPL', 'E_KIRA2.EPL']
GOLDEN_COMMUNITY = ['CMY01_02.EPL', 'CMY02_01.EPL', 'CMY04_06.EPL', 'CMY05_05.EPL', 'c_card_gra.tmx', 'com_rank01x2.spr', 'msg_RANKUP.bmd',
                    'P_GET3.EPL', 'E_KIRA.EPL', 'E_KIRA2.EPL', 'CARD_30.EPL', 'CARD_EF04.EPL', 'CARD_EF06.EPL', 'CARD_EF07.EPL', 'TAROT_01.tmx']
RANK_SPR_SHAPE = (4, 48)     # PS2 rank_up01.spr: textures, sprites

# FISHING.BIN
PS2_FISHING = ['TURI_HIT.EPL', 'TURI_HR.EPL', 'TURI_IN.EPL', 'TURI_UKI.EPL', 'TURI_H.EPL', 'fish_game01.spr']
GOLDEN_FISHING = ['SPRAY_02.EPL', 'SPRAY_01.EPL', 'FLOAT_01.EPL', 'WAVE_01.EPL', 'WAVE_02.EPL', 'WAVE_03.EPL', 'WAVE_04.EPL', 'WAVE_05.EPL',
                  'WAVE_06.EPL', 'fish_game01.spr', 'SPRAY_03.EPL', 'SPRAY_04.EPL', 'FLOAT_WV.EPL', 'msg_FishingTutorial.bmd', 'fishing.spr']
FISH_SPR_SHAPE = (6, 20)


class Refused(Exception):
    pass


# ---- containers ---------------------------------------------------------------------------

def parse_ps2_archive(data):
    """H_Cdvd_ParseArchive kind 1: entries {name[0xFC], u32 size, payload}, payload padded to 0x40, ends at a NUL name byte."""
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


def lookup_by_name(members, name):
    """0x455F70: normalized, upper-cased base name in the cdvd cache; no match -> None (the PS2 then hands a null pointer on)."""
    want = name.replace('\\', '/').split('/')[-1].upper()
    for n, payload in members:
        if n.upper() == want:
            return payload
    return None


# ---- EPL (file form in m8f-epl-ep.md; builder rules from event-icon-bin-golden-vs-ps2.md) -----------

def parse_epl(epl):
    if len(epl) < ROOT:
        raise Refused('shorter than the 0x90 root')
    count, = struct.unpack_from('<i', epl, 0x80)
    array, = struct.unpack_from('<I', epl, 0x88)
    first, = struct.unpack_from('<I', epl, 0x8C)
    if count < 0 or first != 0 or array + count * PART > len(epl):
        raise Refused('bad part count/array/list head')
    parts = []
    for i in range(count):
        base = array + i * PART
        flags, = struct.unpack_from('<I', epl, base + 0x98)
        ref, = struct.unpack_from('<I', epl, base + 0x90)
        if flags & 1:
            if ref >= i:
                raise Refused('clone of a part that does not exist yet')
            parts.append((i, None))
            continue
        if ref + 0x2C > len(epl):
            raise Refused('descriptor outside the root span')
        ver, kind, _, _, sub, _, po, pl, _, ak, _, ao, al, _ = struct.unpack_from('<IHHIHHIIIHHIII', epl, ref)
        if po and ref + po + pl > len(epl) or ao and ref + ao + al > len(epl):
            raise Refused('primary/adjunct span outside the root span')
        adj = epl[ref + ao:ref + ao + al] if ao else b''
        parts.append((i, dict(version=ver, kind=kind, sub=sub, adjunct_kind=ak, adjunct=adj, primary_len=pl)))
    return parts


def part_verdict(d):
    if d['kind'] > MAX_KIND:
        return 'kind %d is outside the constructor table' % d['kind']
    if d['version'] > MAX_VERSION:
        return 'EP version %d: not the PS2 parameter layout' % d['version']
    if d['adjunct_kind'] == 3 and not d['adjunct'].startswith(bytes.fromhex('f000f0f0')):
        return 'kind-3 adjunct is not a PS2 model resource'
    return None


def epl_verdict(epl):
    for i, d in parse_epl(epl):
        if d is not None:
            why = part_verdict(d)
            if why:
                return 'part %d: %s' % (i, why)
    return None


def empty_epl():
    """Stand-in effect: a 0x90-byte root with zero parts and the array at 0x90 (every walker of the built tree is a bnez loop)."""
    root = bytearray(ROOT)
    struct.pack_into('<i', root, 0x80, 0)
    struct.pack_into('<I', root, 0x88, ROOT)
    struct.pack_into('<I', root, 0x8C, 0)
    return bytes(root)


def epl_or_empty(epl):
    """Use the Golden effect when the PS2 builder accepts it, else the empty effect (a null or unbuildable member would crash the builder)."""
    return epl if epl_verdict(epl) is None else empty_epl()


# ---- TMX0 / SPR0 -----------------------------------------------------------------------------

def tmx_payload_bytes(w, h, psm):
    if psm not in PSM_BYTES:
        raise Refused('psm 0x%x not modelled' % psm)
    return int(w * h * PSM_BYTES[psm])


def palette_bytes(psm):
    return 0x400 if psm == 0x13 else 0x40


def make_tmx(w, h, psm, flag=0):
    pal, pix = bytes(palette_bytes(psm)), bytes(tmx_payload_bytes(w, h, psm))
    head = bytearray(TMX_HEADER)
    struct.pack_into('<HHI', head, 0, 2, flag, TMX_HEADER + len(pal) + len(pix))
    head[8:12] = b'TMX0'
    struct.pack_into('<HHHH', head, 0x10, 1, w, h, psm)
    return bytes(head) + pal + pix


def check_tmx(tmx):
    if len(tmx) < TMX_HEADER or tmx[0] != 2 or tmx[1] != 0 or tmx[8:11] != b'TMX':
        raise Refused('not a TMX0 member')
    total, = struct.unpack_from('<I', tmx, 4)
    if total != len(tmx):
        raise Refused('TMX size field %d != member size %d' % (total, len(tmx)))
    return tmx


def check_bmd(bmd):
    """BMD (MSG1): {u32 7, u32 file size, 'MSG1', ...}; the size field equals the member size in both games."""
    if len(bmd) < 0x20 or bmd[8:12] != b'MSG1' or struct.unpack_from('<I', bmd, 4)[0] != len(bmd):
        raise Refused('not an MSG1 bank')
    return bmd


def sprite_entry(tex=0, rect=(0, 0, 0, 0), mode=4):
    e = bytearray(SPRITE_BYTES)
    struct.pack_into('<i', e, 0x14, tex)
    struct.pack_into('<I', e, 0x18, mode)
    struct.pack_into('<4I', e, 0x54, *rect)
    e[0x64:0x74] = b'\x80' * 16
    return bytes(e)


def write_spr(textures, sprite_entries):
    tc, sc = len(textures), len(sprite_entries)
    sprites_at = SPR_HEADER + 8 * (tc + sc)
    pos = (sprites_at + SPRITE_BYTES * sc + 15) // 16 * 16
    offs = []
    for t in textures:
        offs.append(pos)
        pos = (pos + len(t) + 15) // 16 * 16
    out = bytearray(pos)
    out[8:12] = b'SPR0'
    struct.pack_into('<II', out, 0, 1, 0)
    struct.pack_into('<I', out, 0x0C, SPR_HEADER)
    struct.pack_into('<I', out, 0x10, len(out) - 4)
    struct.pack_into('<hhII', out, 0x14, tc, sc, SPR_HEADER, SPR_HEADER + 8 * tc)
    for i, o in enumerate(offs):
        struct.pack_into('<II', out, SPR_HEADER + 8 * i, 0, o)
        out[o:o + len(textures[i])] = textures[i]
    for i, e in enumerate(sprite_entries):
        struct.pack_into('<II', out, SPR_HEADER + 8 * (tc + i), 0, sprites_at + SPRITE_BYTES * i)
        out[sprites_at + SPRITE_BYTES * i:sprites_at + SPRITE_BYTES * (i + 1)] = e
    return bytes(out)


def spr_shape(spr):
    if len(spr) < SPR_HEADER:
        raise Refused('short SPR0')
    return struct.unpack_from('<HH', spr, 0x14)


def blank_spr(tex_count, sprite_count):
    return write_spr([make_tmx(16, 16, 0x14) for _ in range(tex_count)], [sprite_entry(0, (0, 0, 1, 1)) for _ in range(sprite_count)])


# ---- COMMUNITY.BIN -----------------------------------------------------------------------------

def golden_to_ps2_community(golden_archive):
    """Golden event_data/community.bin (the SAME kind-1 container as the PS2 file, 15 members) -> the PS2 archive: the 10 PS2 names in PS2
    order. Effects the PS2 builder accepts, the c_card_gra.tmx and the message bank are carried as they are; rank_up01.spr is a blank shell with
    the PS2 shape (Golden's com_rank01x2.spr is a different, doubled sprite set); the five Golden-only members are dropped."""
    members = parse_ps2_archive(golden_archive)
    if [n for n, _ in members] != GOLDEN_COMMUNITY:
        raise Refused('Golden members are not the fifteen known members in order')
    by = dict(members)
    out = []
    for n in PS2_COMMUNITY:
        if n.endswith('.EPL'):
            out.append((n, epl_or_empty(by[n])))
        elif n == 'c_card_gra.tmx':
            out.append((n, check_tmx(by[n])))
        elif n == 'msg_RANKUP.bmd':
            out.append((n, check_bmd(by[n])))
        else:
            out.append((n, blank_spr(*RANK_SPR_SHAPE)))
    return write_ps2_archive(out)


def ps2_rankup_load(archive):
    """cmmRankUp.c 0x25B240 + the effect callers 0x257900..: acquire (kind 1), then by-name lookups; a missing member is a null pointer."""
    members = parse_ps2_archive(archive)
    got = {}
    for n in ('event_data/msg_RANKUP.bmd', 'event_data/c_card_gra.tmx', 'event_data/rank_up01.spr', 'event_data/CMY01_02.EPL',
              'event_data/CMY02_01.EPL', 'event_data/CMY04_06.EPL', 'event_data/CMY05_05.EPL', 'event_data/P_GET3.EPL',
              'event_data/E_KIRA.EPL', 'event_data/E_KIRA2.EPL'):
        p = lookup_by_name(members, n)
        if p is None:
            raise Refused('%s is not in the archive' % n)
        got[n.split('/')[-1]] = p
    return got


# ---- FISHING.BIN -------------------------------------------------------------------------------

def golden_to_ps2_fishing(golden_pak2):
    """Golden event/fishing.bin (PAK v2, 15 members, a different fishing implementation) -> the PS2 archive: the five TURI_*.EPL names the PS2
    fishing task looks up are EMPTY effects (Golden has no effect of those names, and mapping SPRAY/FLOAT/WAVE to the PS2 roles is not
    knowable from the data); fish_game01.spr is a blank shell with the PS2 shape (Golden's file of that name is a different sprite set)."""
    members = parse_pak2(golden_pak2)
    if [n for n, _ in members] != GOLDEN_FISHING:
        raise Refused('Golden members are not the fifteen known members in order')
    out = []
    for n in PS2_FISHING:
        out.append((n, blank_spr(*FISH_SPR_SHAPE) if n.endswith('.spr') else empty_epl()))
    return write_ps2_archive(out)


def ps2_fishing_load(archive):
    """0x24B870: state 2 acquire (kind 1), state 4 `0x455F70('fish_game01.spr')` -> SPR object, then on demand `0x455F70('event/TURI_*.EPL')` ->
    0x25FE50 (build); a missing name hands a null to the builder."""
    members = parse_ps2_archive(archive)
    spr = lookup_by_name(members, 'fish_game01.spr')
    if spr is None:
        raise Refused('fish_game01.spr is not in the archive')
    effects = {}
    for n in ('TURI_HIT', 'TURI_HR', 'TURI_IN', 'TURI_UKI', 'TURI_H'):
        p = lookup_by_name(members, 'event/%s.EPL' % n)
        if p is None:
            raise Refused('%s.EPL is not in the archive' % n)
        effects[n] = p
    return spr, effects


# ---- synthetic vectors -------------------------------------------------------------------------

def particle_epl(adjunct_kind=1, version=210, kind=1, adj=bytes(8), parts=1):
    """A synthetic EPL root with `parts` identical non-clone parts: part i = 0xC0 bytes at 0x90 + 0xC0 i, descriptor 0x2C at 0x90 + 0xC0 n + 0x40 i."""
    n = parts
    desc_at = ROOT + PART * n
    out = bytearray(desc_at + 0x40 * n + 0x40 * n)
    struct.pack_into('<i', out, 0x80, n)
    struct.pack_into('<II', out, 0x88, ROOT, 0)
    for i in range(n):
        d = desc_at + 0x40 * i
        base = ROOT + PART * i
        struct.pack_into('<I', out, base + 0x90, d)
        struct.pack_into('<I', out, base + 0x98, 0)
        adj_at = 0x2C
        struct.pack_into('<IHHIHHIIIHHIII', out, d, version, kind, 0, 0, 2, 0, 0, 0, 0, adjunct_kind, 0, adj_at, len(adj), 0)
        out[d + adj_at:d + adj_at + len(adj)] = adj
    return bytes(out)


def synthetic_golden_community(rank_name='com_rank01x2.spr'):
    mem = []
    for n in GOLDEN_COMMUNITY:
        if n.endswith('.EPL'):
            mem.append((n, particle_epl()))
        elif n.endswith('.tmx'):
            mem.append((n, make_tmx(64, 64, 0x14)))
        elif n.endswith('.spr'):
            mem.append((n, blank_spr(3, 27)))
        else:
            b = bytearray(0x40)
            struct.pack_into('<II', b, 0, 7, len(b))
            b[8:12] = b'MSG1'
            mem.append((n, bytes(b)))
    return write_ps2_archive(mem)


def synthetic_golden_fishing():
    mem = []
    for n in GOLDEN_FISHING:
        if n.endswith('.spr'):
            mem.append((n, blank_spr(4, 38)))
        elif n.endswith('.bmd'):
            mem.append((n, bytes(16)))
        else:
            mem.append((n, particle_epl()))
    return make_pak2(mem)


class Community(unittest.TestCase):
    def test_converter_output_is_the_ps2_archive(self):
        out = golden_to_ps2_community(synthetic_golden_community())
        self.assertEqual([n for n, _ in parse_ps2_archive(out)], PS2_COMMUNITY)
        got = ps2_rankup_load(out)
        self.assertEqual(spr_shape(got['rank_up01.spr']), RANK_SPR_SHAPE)
        self.assertEqual(got['c_card_gra.tmx'], make_tmx(64, 64, 0x14))
        self.assertEqual(got['CMY01_02.EPL'], particle_epl())

    def test_unbuildable_effect_becomes_empty(self):
        g = parse_ps2_archive(synthetic_golden_community())
        g = [(n, particle_epl(version=220) if n == 'P_GET3.EPL' else p) for n, p in g]
        out = dict(parse_ps2_archive(golden_to_ps2_community(write_ps2_archive(g))))
        self.assertEqual(out['P_GET3.EPL'], empty_epl())
        self.assertEqual(out['E_KIRA.EPL'], particle_epl())
        self.assertIsNone(epl_verdict(out['P_GET3.EPL']))

    def test_refusals(self):
        g = parse_ps2_archive(synthetic_golden_community())
        with self.assertRaises(Refused):
            golden_to_ps2_community(write_ps2_archive(g[:-1]))
        bad = [(n, b'\x00' * 40 if n == 'msg_RANKUP.bmd' else p) for n, p in g]
        with self.assertRaises(Refused):
            golden_to_ps2_community(write_ps2_archive(bad))
        bad = [(n, b'\x00' * 100 if n == 'c_card_gra.tmx' else p) for n, p in g]
        with self.assertRaises(Refused):
            golden_to_ps2_community(write_ps2_archive(bad))

    def test_missing_member_is_a_null_pointer(self):
        out = golden_to_ps2_community(synthetic_golden_community())
        short = write_ps2_archive([(n, p) for n, p in parse_ps2_archive(out) if n != 'rank_up01.spr'])
        with self.assertRaises(Refused):
            ps2_rankup_load(short)

    def test_size_formula(self):
        out = golden_to_ps2_community(synthetic_golden_community())
        want = sum(ENTRY + (len(p) + ALIGN - 1) // ALIGN * ALIGN for _, p in parse_ps2_archive(out)) + ENTRY
        self.assertEqual(len(out), want)


class Fishing(unittest.TestCase):
    def test_converter_output_loads(self):
        out = golden_to_ps2_fishing(synthetic_golden_fishing())
        self.assertEqual([n for n, _ in parse_ps2_archive(out)], PS2_FISHING)
        spr, effects = ps2_fishing_load(out)
        self.assertEqual(spr_shape(spr), FISH_SPR_SHAPE)
        self.assertEqual(set(effects.values()), {empty_epl()})
        self.assertEqual(len(effects), 5)

    def test_refusals(self):
        g = parse_pak2(synthetic_golden_fishing())
        with self.assertRaises(Refused):
            golden_to_ps2_fishing(make_pak2(g[:-1]))
        with self.assertRaises(Refused):
            ps2_fishing_load(write_ps2_archive([(n, p) for n, p in parse_ps2_archive(golden_to_ps2_fishing(synthetic_golden_fishing())) if n != 'TURI_IN.EPL']))

    def test_empty_effect_has_zero_parts(self):
        self.assertEqual(parse_epl(empty_epl()), [])
        self.assertIsNone(epl_verdict(empty_epl()))


class EplRules(unittest.TestCase):
    def test_rules(self):
        self.assertIsNone(epl_verdict(particle_epl()))
        self.assertIsNone(epl_verdict(particle_epl(adjunct_kind=4, adj=bytes(4))))   # a particle without texture adjunct builds (texture handle stays -1)
        self.assertIsNotNone(epl_verdict(particle_epl(version=220)))
        self.assertIsNotNone(epl_verdict(particle_epl(kind=33)))
        self.assertIsNotNone(epl_verdict(particle_epl(adjunct_kind=3, adj=b'OMG.0000')))
        self.assertIsNone(epl_verdict(particle_epl(adjunct_kind=3, adj=bytes.fromhex('f000f0f002000000'))))


class DataTables(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.c = json.loads(MAP_C.read_text(encoding='utf-8'))
        cls.f = json.loads(MAP_F.read_text(encoding='utf-8'))
        cls.dc = DOC_C.read_text(encoding='utf-8')
        cls.df = DOC_F.read_text(encoding='utf-8')

    def test_community_table(self):
        c = self.c
        self.assertEqual([m['name'] for m in c['ps2']['members']], PS2_COMMUNITY)
        self.assertEqual([m['name'] for m in c['golden']['members']], GOLDEN_COMMUNITY)
        for side in ('ps2', 'golden'):
            s = c[side]
            pos = sum(ENTRY + (m['size'] + ALIGN - 1) // ALIGN * ALIGN for m in s['members'])
            self.assertEqual(s['terminator_at'], pos)
            self.assertEqual(s['size'] if side == 'ps2' else s['data_e']['size'], pos + ENTRY)
        rank = [m for m in c['ps2']['members'] if m['name'] == 'rank_up01.spr'][0]
        self.assertEqual((rank['textures'], rank['sprites']), RANK_SPR_SHAPE)
        self.assertEqual(c['golden_data_vs_data_e_differing_members'], ['msg_RANKUP.bmd'])
        for m in c['golden']['members']:
            if m['name'].endswith('.EPL') and m['name'] in PS2_COMMUNITY:
                self.assertIsNone(m['ps2_builder_verdict'], m['name'])

    def test_fishing_table(self):
        f = self.f
        self.assertEqual([m['name'] for m in f['ps2']['members']], PS2_FISHING)
        self.assertEqual([m['name'] for m in f['golden']['members']], GOLDEN_FISHING)
        pos = sum(ENTRY + (m['size'] + ALIGN - 1) // ALIGN * ALIGN for m in f['ps2']['members'])
        self.assertEqual(f['ps2']['size'], pos + ENTRY)
        self.assertEqual(f['golden']['data_e']['size'], 4 + sum(36 + m['size'] for m in f['golden']['members']))
        spr = [m for m in f['ps2']['members'] if m['name'].endswith('.spr')][0]
        self.assertEqual((spr['textures'], spr['sprites']), FISH_SPR_SHAPE)
        self.assertEqual(set(PS2_FISHING) & set(GOLDEN_FISHING), {'fish_game01.spr'})

    def test_documents(self):
        # the converted sizes quoted in the documents
        self.assertTrue('97,152' in self.dc and '7,104' in self.df)
        self.assertEqual((self.c['converted']['size'], self.f['converted']['size']), (97152, 7104))
        for needle in ('0x25B240', '0x455F70', '0x25FE50', 'cmmRankUp.c', 'event_data/community.bin', 'golden_to_ps2_community', '284,096',
                       self.c['ps2']['sha256'], self.c['golden']['data_e']['sha256']):
            self.assertTrue(needle in self.dc, needle)
        for needle in ('0x24B870', '0x455F70', '0x25FE50', 'event/fishing.bin', 'golden_to_ps2_fishing', '91,712', 'TURI_UKI.EPL',
                       self.f['ps2']['sha256'], self.f['golden']['data_e']['sha256']):
            self.assertTrue(needle in self.df, needle)


@unittest.skipUnless(all(os.environ.get(k) for k in ('P4PC_COMMUNITY_PS2', 'P4PC_COMMUNITY_GOLDEN', 'P4PC_FISHING_PS2', 'P4PC_FISHING_GOLDEN')),
                     'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        import hashlib
        c, f = json.loads(MAP_C.read_text(encoding='utf-8')), json.loads(MAP_F.read_text(encoding='utf-8'))
        cp = Path(os.environ['P4PC_COMMUNITY_PS2']).read_bytes()
        cg = Path(os.environ['P4PC_COMMUNITY_GOLDEN']).read_bytes()
        fp = Path(os.environ['P4PC_FISHING_PS2']).read_bytes()
        fg = Path(os.environ['P4PC_FISHING_GOLDEN']).read_bytes()
        self.assertEqual(hashlib.sha256(cp).hexdigest(), c['ps2']['sha256'])
        self.assertEqual(hashlib.sha256(cg).hexdigest(), c['golden']['data_e']['sha256'])
        self.assertEqual(hashlib.sha256(fp).hexdigest(), f['ps2']['sha256'])
        self.assertEqual(hashlib.sha256(fg).hexdigest(), f['golden']['data_e']['sha256'])
        # community: the converted archive has the PS2 member list; every PS2 EPL builds; shapes and sizes follow the table
        out = golden_to_ps2_community(cg)
        self.assertEqual(hashlib.sha256(out).hexdigest(), c['converted']['sha256'])
        self.assertEqual(len(out), c['converted']['size'])
        got = ps2_rankup_load(out)
        pm = dict(parse_ps2_archive(cp))
        self.assertEqual(list(pm), PS2_COMMUNITY)
        self.assertEqual(spr_shape(pm['rank_up01.spr']), RANK_SPR_SHAPE)
        self.assertEqual(spr_shape(got['rank_up01.spr']), RANK_SPR_SHAPE)
        for n in PS2_COMMUNITY:
            if n.endswith('.EPL'):
                self.assertIsNone(epl_verdict(pm[n]), n)
                self.assertIsNone(epl_verdict(got[n]), n)
        self.assertEqual(got['c_card_gra.tmx'], pm['c_card_gra.tmx'])
        # fishing
        out = golden_to_ps2_fishing(fg)
        self.assertEqual(hashlib.sha256(out).hexdigest(), f['converted']['sha256'])
        self.assertEqual(len(out), f['converted']['size'])
        spr, effects = ps2_fishing_load(out)
        pf = dict(parse_ps2_archive(fp))
        self.assertEqual(list(pf), PS2_FISHING)
        self.assertEqual(spr_shape(pf['fish_game01.spr']), FISH_SPR_SHAPE)
        self.assertEqual(spr_shape(spr), FISH_SPR_SHAPE)


if __name__ == '__main__':
    unittest.main()
