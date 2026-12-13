#!/usr/bin/env python3
"""docs/golden_mode/specs/re/btlpanel-bin-golden-vs-ps2.md and golden-btlpanel-ps2-map.json: the PS2 battle panel loader
(btlPanel.c, task 0x202890: archive kind 1 chosen by flag 0x1438, 12 SPR members looked up BY NAME, then 4 cached common
sprites), the PS2 SPR0 object loader (0x46AB90 state machine), Golden's PAK v2 pack and two conversions: the generated
PS2-shape stand-in (`blank_spr`, `golden_to_ps2_btlpanel`) and the 2x-downscale adapter for the seven actor-panel sprites
(`golden_actor_to_ps2`), as executable models with synthetic vectors, plus checks of the committed data table against the
document. Reads only committed documents; no Golden or retail bytes. When the environment names the owner's extracted
packs (P4PC_PANEL_GOLDEN = battle/panel/btlpanel.bin member of data_e.cpk, P4PC_PANEL_PS2 = BATTLE/PANEL/BTLPANEL.BIN) the
same models are also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-btlpanel-ps2-map.json'
DOC = RE_DIR / 'btlpanel-bin-golden-vs-ps2.md'

ENTRY = 0x100
ALIGN = 0x40
SPR_HEADER = 0x20
SPRITE_BYTES = 0x80
TMX_HEADER = 0x40
# the PS2 name table at 0x626720: 12 slots, slot 4 is NULL; slots 8..11 are loaded unconditionally
PS2_SLOT_NAMES = ['b_p_k01.spr', 'b_p_k02.spr', 'b_p_k03.spr', 'b_p_k04.spr', None, 'b_p_k06.spr', 'b_p_k07.spr', 'b_p_k08.spr',
                  'battle_01.spr', 'b_cammand01.spr', 'corsol_01.spr', 'b_badsta01.spr']
# slots 12..15 (name table at 0x626750): common sprites found by name among the already loaded sprite objects
PS2_CACHED = ['init/c_equip_01.spr', 'init/c_equip_help_02.spr', 'init/c_top_01.spr', 'init/noiz.spr']
OPENING_NAME = 'b_p_k01_op.spr'      # slot 0 when flag 0x1438 is set (archive btlpnlop.bin)
PS2_ARCHIVE_MEMBERS = ['b_p_k01.spr', 'b_p_k02.spr', 'b_p_k03.spr', 'b_p_k04.spr', 'dummy.dat', 'b_p_k06.spr', 'b_p_k07.spr',
                       'b_p_k08.spr', 'battle_01.spr', 'b_cammand01.spr', 'corsol_01.spr', 'b_badsta01.spr']
GOLDEN_MEMBERS = ['b_p_k01x2.spr', 'b_p_k02x2.spr', 'b_p_k03x2.spr', 'b_p_k04x2.spr', 'dummy.dat', 'b_p_k06x2.spr', 'b_p_k07x2.spr',
                  'b_p_k08x2.spr', 'b_badsta01x2.spr', 'p4p_com01x2.spr']
PS2_SHAPES = {   # (texture count, sprite count) of each PS2 member, from the committed data table
    'b_p_k01.spr': (2, 2), 'b_p_k02.spr': (2, 2), 'b_p_k03.spr': (2, 2), 'b_p_k04.spr': (2, 2), 'b_p_k06.spr': (2, 2),
    'b_p_k07.spr': (2, 2), 'b_p_k08.spr': (2, 2), 'battle_01.spr': (4, 15), 'b_cammand01.spr': (14, 85),
    'corsol_01.spr': (11, 90), 'b_badsta01.spr': (4, 29)}
PSM_BYTES = {0x13: 1.0, 0x14: 0.5}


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


# ---- TMX0 and SPR0 --------------------------------------------------------------------

def tmx_payload_bytes(w, h, psm):
    if psm not in PSM_BYTES:
        raise Refused('psm 0x%x not modelled' % psm)
    return int(w * h * PSM_BYTES[psm])


def palette_bytes(psm):
    return 0x400 if psm == 0x13 else 0x40


def make_tmx(w, h, psm, flag=0, pixels=None, palette=None):
    """{u16 2, u16 flag, u32 total} 'TMX0' ... 0x40-byte header (width/height/psm as u16 at 0x12/0x14/0x16), palette, pixels."""
    pal = palette if palette is not None else bytes(palette_bytes(psm))
    pix = pixels if pixels is not None else bytes(tmx_payload_bytes(w, h, psm))
    head = bytearray(TMX_HEADER)
    struct.pack_into('<HHI', head, 0, 2, flag, TMX_HEADER + len(pal) + len(pix))
    head[8:12] = b'TMX0'
    struct.pack_into('<HHHH', head, 0x10, 1, w, h, psm)
    return bytes(head) + pal + pix


def parse_tmx(tmx):
    """The checks of 0x464100: byte 0 == 2, byte 1 == 0 (the assert is a no-op; the halfword at +2 is not read), magic, psm."""
    if len(tmx) < TMX_HEADER or tmx[0] != 2 or tmx[1] != 0 or tmx[8:11] != b'TMX':
        raise Refused('not a TMX0 member')
    flag, total = struct.unpack_from('<HI', tmx, 2)
    pal, w, h, psm = struct.unpack_from('<HHHH', tmx, 0x10)
    if psm not in PSM_BYTES:
        raise Refused('psm 0x%x not modelled' % psm)
    if total != len(tmx) or total != TMX_HEADER + palette_bytes(psm) + tmx_payload_bytes(w, h, psm):
        raise Refused('TMX size does not match its header')
    return dict(flag=flag, w=w, h=h, psm=psm, palette=tmx[TMX_HEADER:TMX_HEADER + palette_bytes(psm)], pixels=tmx[TMX_HEADER + palette_bytes(psm):])


def parse_spr(spr):
    """Checked decode of SPR0 as the PS2 object loader reads it (state machine 0x46AB90): 0x20-byte header, `tc` 8-byte texture
    entries and `sc` 8-byte sprite entries read sequentially from 0x20 (the header's table offsets are not read), entry word 1
    = member offset; sprite entries are 0x80 bytes."""
    if len(spr) < SPR_HEADER or spr[8:12] != b'SPR0':
        raise Refused('not an SPR0 member')       # the PS2 loader itself does not compare the magic
    tc, sc = struct.unpack_from('<hh', spr, 0x14)
    if tc < 0 or sc < 0 or SPR_HEADER + 8 * (tc + sc) > len(spr):
        raise Refused('table outside the member')
    tex, sprites = [], []
    for i in range(tc):
        off, = struct.unpack_from('<I', spr, SPR_HEADER + 8 * i + 4)
        size, = struct.unpack_from('<I', spr, off + 4)
        if off + size > len(spr):
            raise Refused('texture outside the member')
        tex.append(dict(offset=off, **parse_tmx(spr[off:off + size])))
    for i in range(sc):
        off, = struct.unpack_from('<I', spr, SPR_HEADER + 8 * (tc + i) + 4)
        if off + SPRITE_BYTES > len(spr):
            raise Refused('sprite outside the member')
        e = spr[off:off + SPRITE_BYTES]
        w = struct.unpack_from('<32I', e, 0)
        sprites.append(dict(raw=e, tex=struct.unpack_from('<i', e, 0x14)[0], x0=w[21], y0=w[22], x1=w[23], y1=w[24]))
    return tex, sprites


def write_spr(textures, sprite_entries):
    """Layout of both games' SPR0 files: header, texture table, sprite table, sprite entries, then textures at 16-byte alignment."""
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
        assert len(e) == SPRITE_BYTES
        struct.pack_into('<II', out, SPR_HEADER + 8 * (tc + i), 0, sprites_at + SPRITE_BYTES * i)
        out[sprites_at + SPRITE_BYTES * i:sprites_at + SPRITE_BYTES * (i + 1)] = e
    return bytes(out)


def sprite_entry(tex=0, rect=(0, 0, 0, 0), mode=4):
    """A 0x80-byte sprite entry with the fields both games share: texture index (+0x14), mode word 4 (+0x18), rectangle (+0x54..+0x60), 0x80 colour bytes (+0x64..)."""
    e = bytearray(SPRITE_BYTES)
    struct.pack_into('<i', e, 0x14, tex)
    struct.pack_into('<I', e, 0x18, mode)
    struct.pack_into('<4I', e, 0x54, *rect)
    e[0x64:0x74] = b'\x80' * 16
    return bytes(e)


# ---- the stand-in (stage A) -----------------------------------------------------------

def blank_spr(tex_count, sprite_count):
    """A valid SPR0 with the PS2 table shape: `tex_count` transparent 16 x 16 4-bit textures and `sprite_count` 1 x 1 sprites on texture 0."""
    return write_spr([make_tmx(16, 16, 0x14) for _ in range(tex_count)], [sprite_entry(0, (0, 0, 1, 1)) for _ in range(sprite_count)])


def golden_to_ps2_btlpanel(golden_pak, opening=False):
    """Golden battle/panel/btlpanel.bin (or btlpnlop.bin with opening=True) -> the PS2 archive kind 1 with the 12 PS2 member
    names, in PS2 order. Members that cannot be mapped to Golden art are blank shells with the PS2 table shape."""
    members = parse_pak2(golden_pak)
    names = [n for n, _ in members]
    expect = list(GOLDEN_MEMBERS)
    if opening:
        expect[0] = OPENING_NAME
    if names != expect:
        raise Refused('Golden members are not the ten known members in order')
    out = []
    for ps2_name in PS2_ARCHIVE_MEMBERS:
        if ps2_name == 'dummy.dat':
            out.append((ps2_name, bytes(8)))
            continue
        name = OPENING_NAME if (opening and ps2_name == 'b_p_k01.spr') else ps2_name
        out.append((name, blank_spr(*PS2_SHAPES[ps2_name])))
    return write_ps2_archive(out)


# ---- the actor-panel adapter (stage B, optional) --------------------------------------

def downscale_tmx_2x(tmx):
    """Golden 'x2' texture (header halfword +2 = 1, both dimensions doubled) -> PS2 texture of half size, flag 0: every other pixel of
    every other row (index decimation keeps the palette valid). Pixel order is linear, 4-bit pixels low nibble first."""
    t = parse_tmx(tmx)
    if t['flag'] != 1 or t['w'] % 2 or t['h'] % 2:
        raise Refused('not a doubled texture')
    w, h, psm, pix = t['w'], t['h'], t['psm'], t['pixels']
    out = bytearray()
    for y in range(0, h, 2):
        if psm == 0x13:
            row = pix[y * w:(y + 1) * w]
            out += row[0::2]
        else:
            row = pix[y * w // 2:(y + 1) * w // 2]
            px = []
            for b in row:
                px += [b & 15, b >> 4]
            sub = px[0::2]
            out += bytes(sub[i] | (sub[i + 1] << 4) for i in range(0, len(sub), 2))
    return make_tmx(w // 2, h // 2, psm, 0, bytes(out), t['palette'])


def golden_actor_to_ps2(golden_spr):
    """Golden b_p_k0Nx2.spr (3 sprites: an unused label, face, silhouette; two doubled 8-bit textures) -> PS2 b_p_k0N.spr (2 sprites,
    two half-size textures): PS2 sprite i is Golden sprite i + 1 (equal 125 x 125 rectangles), textures downscaled 2x."""
    tex, sprites = parse_spr(golden_spr)
    if len(tex) != 2 or len(sprites) != 3 or sprites[0]['tex'] != -1:
        raise Refused('not an actor panel sprite')
    textures = [downscale_tmx_2x(golden_spr[t['offset']:t['offset'] + (TMX_HEADER + len(t['palette']) + len(t['pixels']))]) for t in tex]
    return write_spr(textures, [s['raw'] for s in sprites[1:]])


# ---- synthetic vectors ----------------------------------------------------------------

def synthetic_actor_x2():
    pix0 = bytes((x + y) & 255 for y in range(256) for x in range(256))
    t0 = make_tmx(256, 256, 0x13, 1, pix0, bytes(range(256)) * 4)
    t1 = make_tmx(256, 256, 0x13, 1)
    label = bytearray(SPRITE_BYTES)
    struct.pack_into('<i', label, 0x14, -1)
    return write_spr([t0, t1], [bytes(label), sprite_entry(0, (2, 2, 126, 126)), sprite_entry(1, (2, 2, 126, 126))])


def synthetic_golden_pack(opening=False):
    members = []
    for i, n in enumerate(GOLDEN_MEMBERS):
        if opening and i == 0:
            n = OPENING_NAME
        members.append((n, synthetic_actor_x2() if n.startswith('b_p_k') else (bytes(32) if n.endswith('.dat') else b'SPR-big')))
    return make_pak2(members)


# ---- tests ----------------------------------------------------------------------------

class SprModel(unittest.TestCase):
    def test_blank_spr_has_the_ps2_shape_and_loads(self):
        for name, (tc, sc) in PS2_SHAPES.items():
            tex, spr = parse_spr(blank_spr(tc, sc))
            self.assertEqual((len(tex), len(spr)), (tc, sc), name)
            for t in tex:
                self.assertEqual((t['w'], t['h'], t['psm'], t['flag']), (16, 16, 0x14, 0))
            for s in spr:
                self.assertTrue(0 <= s['tex'] < tc)

    def test_layout_matches_the_committed_files(self):
        raw = write_spr([make_tmx(128, 128, 0x13), make_tmx(128, 128, 0x14)], [sprite_entry(0, (1, 1, 125, 125)), sprite_entry(1, (1, 1, 125, 125))])
        self.assertEqual(struct.unpack_from('<II', raw, 0x18), (SPR_HEADER, SPR_HEADER + 16))
        self.assertEqual(struct.unpack_from('<I', raw, 0x10)[0], len(raw) - 4)     # the member size minus 4, as in both games
        self.assertEqual(struct.unpack_from('<I', raw, SPR_HEADER + 4)[0] % 16, 0)  # textures start 16-byte aligned
        self.assertEqual(len(make_tmx(128, 128, 0x13)), 17472)                     # the PS2 member's first texture
        self.assertEqual(len(make_tmx(128, 128, 0x14)), 8320)
        self.assertEqual(len(make_tmx(256, 256, 0x13, 1)), 66624)                  # Golden's doubled texture

    def test_refusals(self):
        with self.assertRaises(Refused):
            parse_spr(bytes(0x40))
        good = bytearray(blank_spr(1, 1))
        struct.pack_into('<hh', good, 0x14, 100, 100)
        with self.assertRaises(Refused):
            parse_spr(bytes(good))
        with self.assertRaises(Refused):
            parse_tmx(bytes([3]) + bytes(0x80))
        with self.assertRaises(Refused):
            make_tmx(16, 16, 0x99)


class Adapter(unittest.TestCase):
    def test_downscale_8bit_keeps_every_other_pixel_and_the_palette(self):
        src = make_tmx(4, 4, 0x13, 1, bytes(range(16)), bytes(range(256)) * 4)
        out = parse_tmx(downscale_tmx_2x(src))
        self.assertEqual((out['w'], out['h'], out['flag']), (2, 2, 0))
        self.assertEqual(out['pixels'], bytes([0, 2, 8, 10]))
        self.assertEqual(out['palette'], bytes(range(256)) * 4)

    def test_downscale_4bit(self):
        px = bytes([0x10, 0x32, 0x54, 0x76] * 2 + [0x98, 0xBA, 0xDC, 0xFE] * 2)       # 8 x 2 pixels low nibble first, then rows 2,3
        src = make_tmx(8, 4, 0x14, 1, px, bytes(range(64)))
        out = parse_tmx(downscale_tmx_2x(src))
        self.assertEqual((out['w'], out['h']), (4, 2))
        self.assertEqual(out['pixels'], bytes([0x20, 0x64, 0xA8, 0xEC]))

    def test_downscale_refuses_an_undoubled_texture(self):
        with self.assertRaises(Refused):
            downscale_tmx_2x(make_tmx(8, 8, 0x13, 0))

    def test_actor_conversion_has_the_ps2_shape(self):
        out = golden_actor_to_ps2(synthetic_actor_x2())
        tex, spr = parse_spr(out)
        self.assertEqual([(t['w'], t['h'], t['flag']) for t in tex], [(128, 128, 0)] * 2)
        self.assertEqual([(s['tex'], s['x0'], s['y0'], s['x1'], s['y1']) for s in spr], [(0, 2, 2, 126, 126), (1, 2, 2, 126, 126)])
        self.assertEqual(len(out), len(write_spr([make_tmx(128, 128, 0x13), make_tmx(128, 128, 0x13)], [sprite_entry(), sprite_entry()])))

    def test_actor_conversion_refuses_other_members(self):
        with self.assertRaises(Refused):
            golden_actor_to_ps2(blank_spr(2, 2))


class Archive(unittest.TestCase):
    def test_converter_emits_the_twelve_ps2_names_in_order(self):
        for opening in (False, True):
            arc = golden_to_ps2_btlpanel(synthetic_golden_pack(opening), opening)
            parsed = parse_ps2_archive(arc)
            want = list(PS2_ARCHIVE_MEMBERS)
            if opening:
                want[0] = OPENING_NAME
            self.assertEqual([n for n, _ in parsed], want)
            for name, payload in parsed:
                if name == 'dummy.dat':
                    self.assertEqual(len(payload), 8)
                    continue
                tex, spr = parse_spr(payload)
                key = 'b_p_k01.spr' if name == OPENING_NAME else name
                self.assertEqual((len(tex), len(spr)), PS2_SHAPES[key], name)

    def test_names_are_looked_up_case_insensitively_by_full_path(self):
        parsed = dict((n.upper(), p) for n, p in parse_ps2_archive(golden_to_ps2_btlpanel(synthetic_golden_pack())))
        for name in PS2_SLOT_NAMES:
            if name:
                self.assertIn(name.upper(), parsed)
        self.assertIsNone(PS2_SLOT_NAMES[4])             # the null slot: no member is ever looked up for it

    def test_converter_refuses_a_foreign_pack(self):
        with self.assertRaises(Refused):
            golden_to_ps2_btlpanel(make_pak2([('x.spr', b'')]))
        with self.assertRaises(Refused):
            golden_to_ps2_btlpanel(synthetic_golden_pack(False), True)


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_ps2_members(self):
        ps2 = self.m['ps2']
        self.assertEqual([x['name'] for x in ps2['btlpanel']['members']], PS2_ARCHIVE_MEMBERS)
        self.assertEqual(sum(ENTRY + (x['size'] + ALIGN - 1) // ALIGN * ALIGN for x in ps2['btlpanel']['members']) + ENTRY, ps2['btlpanel']['size'])
        self.assertEqual(ps2['terminator_offset'] + ENTRY, ps2['btlpanel']['size'])
        self.assertEqual(ps2['btlpanel']['size'], ps2['btlpnlop']['size'])
        differ = [(a['name'], b['name']) for a, b in zip(ps2['btlpanel']['members'], ps2['btlpnlop']['members']) if a['sha256'] != b['sha256']]
        self.assertEqual(differ, [('b_p_k01.spr', OPENING_NAME)])
        for x in ps2['btlpanel']['members']:
            if x['name'] in PS2_SHAPES:
                self.assertEqual((len(x['textures']), x['sprites']), PS2_SHAPES[x['name']], x['name'])

    def test_golden_members(self):
        g = self.m['gold']
        self.assertEqual([x['name'] for x in g['btlpanel']['members']], GOLDEN_MEMBERS)
        self.assertEqual(4 + 36 * 10 + sum(x['size'] for x in g['btlpanel']['members']), g['btlpanel']['size'])
        for x in g['btlpanel']['members']:
            flags = [t[3] for t in x.get('textures', [])]
            if x['name'] == 'p4p_com01x2.spr':                          # 13 doubled textures and one 16 x 16 16-bit texture without the flag
                self.assertEqual((flags.count(1), flags.count(0)), (13, 1))
            else:
                self.assertTrue(all(f == 1 for f in flags), x['name'])  # every other Golden texture is a doubled ('x2') one
        actors = [x for x in g['btlpanel']['members'] if x['name'].startswith('b_p_k')]
        self.assertEqual(len(actors), 7)
        for x in actors:
            self.assertEqual((x['sprites'], [t[:3] for t in x['textures']]), (3, [[256, 256, '0x13']] * 2))

    def test_common_sprite_totals(self):
        ps2_sprites = sum(x['sprites'] for x in self.m['ps2']['btlpanel']['members'] if x['name'] in ('battle_01.spr', 'b_cammand01.spr', 'corsol_01.spr'))
        gold_sprites = [x['sprites'] for x in self.m['gold']['btlpanel']['members'] if x['name'] == 'p4p_com01x2.spr'][0]
        self.assertEqual((ps2_sprites, gold_sprites), (190, 193))

    def test_document_states_the_key_facts(self):
        for needle in ('0x202B60', '0x202890', '0x46B000', '0x46AB90', '0x455F70', '0x106330', '0x1438', '0x626720',
                       'b_p_k01_op.spr', 'p4p_com01x2.spr', 'golden_to_ps2_btlpanel', 'golden_actor_to_ps2', '543,744',
                       'init/noiz.spr', 'blank_spr'):
            self.assertIn(needle, self.doc, needle)
        self.assertIn(self.m['ps2']['btlpanel']['sha256'], self.doc)
        self.assertIn(self.m['gold']['btlpanel']['sha256'], self.doc)


@unittest.skipUnless(os.environ.get('P4PC_PANEL_GOLDEN') and os.environ.get('P4PC_PANEL_PS2'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real_files(self):
        import hashlib
        golden = Path(os.environ['P4PC_PANEL_GOLDEN']).read_bytes()
        ps2 = Path(os.environ['P4PC_PANEL_PS2']).read_bytes()
        m = json.loads(MAP.read_text(encoding='utf-8'))
        self.assertEqual(hashlib.sha256(golden).hexdigest(), m['gold']['btlpanel']['sha256'])
        self.assertEqual(hashlib.sha256(ps2).hexdigest(), m['ps2']['btlpanel']['sha256'])
        ps2_members = dict(parse_ps2_archive(ps2))
        self.assertEqual(list(ps2_members), PS2_ARCHIVE_MEMBERS)
        for name, (tc, sc) in PS2_SHAPES.items():
            tex, spr = parse_spr(ps2_members[name])                  # the PS2 loader model accepts every real PS2 member
            self.assertEqual((len(tex), len(spr)), (tc, sc), name)
        gold_members = dict(parse_pak2(golden))
        for k in ('b_p_k01', 'b_p_k02', 'b_p_k03', 'b_p_k04', 'b_p_k06', 'b_p_k07', 'b_p_k08'):
            conv = golden_actor_to_ps2(gold_members[k + 'x2.spr'])
            ctex, cspr = parse_spr(conv)
            ptex, pspr = parse_spr(ps2_members[k + '.spr'])
            self.assertEqual([(t['w'], t['h']) for t in ctex], [(t['w'], t['h']) for t in ptex], k)
            self.assertEqual([(s['x1'] - s['x0'], s['y1'] - s['y0']) for s in cspr], [(s['x1'] - s['x0'], s['y1'] - s['y0']) for s in pspr], k)
        arc = golden_to_ps2_btlpanel(golden)
        self.assertEqual([n for n, _ in parse_ps2_archive(arc)], PS2_ARCHIVE_MEMBERS)


if __name__ == '__main__':
    unittest.main()
