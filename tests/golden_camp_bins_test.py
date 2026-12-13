#!/usr/bin/env python3
"""docs/golden_mode/specs/re/camp-bins-golden-vs-ps2.md and golden-camp-bins-ps2-map.json: the PS2 camp resources that Golden has no
same-named member for: DATA/CAMP/ICON.BIN (the memory-card save icon, looked up by name 'camp/icon.ico' by the save writer 0x4647C0) and
DATA/INIT/CAMP.BIN (six SPR0 sprite sets loaded by the cmpMain task 0x12D190 and found by name by other tasks), as executable models,
two synthesizers (`synthesize_camp_icon_bin`, `synthesize_init_camp_bin`: stage-a stand-ins with the PS2 shapes) and checks of the committed
data table against the document. Reads only committed documents; no Golden or retail bytes. When the environment names the owner's files
(P4PC_CAMP_ICON_PS2, P4PC_CAMP_BIN_PS2, P4PC_CAMP_ARC_GOLDEN) the models are also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-camp-bins-ps2-map.json'
DOC = RE_DIR / 'camp-bins-golden-vs-ps2.md'

ENTRY = 0x100
ALIGN = 0x40
SPR_HEADER = 0x20
SPRITE_BYTES = 0x80
TMX_HEADER = 0x40
PSM_BYTES = {0x13: 1.0, 0x14: 0.5}
# 0x12D320 stores the six names at task state +4..+0x18 in this order; 0x12D190 loads each with 0x46B000 ('init/<name>') in a loop 0..5
CAMP_NAMES = ['c_equip_01.spr', 'c_equip_help_02.spr', 'c_tittle_01.spr', 'c_top_01.spr', 'fld_01.spr', 'noiz.spr']
CAMP_SHAPES = {'c_equip_01.spr': (6, 98), 'c_equip_help_02.spr': (21, 208), 'c_tittle_01.spr': (3, 33), 'c_top_01.spr': (4, 76),
               'fld_01.spr': (11, 38), 'noiz.spr': (1, 4)}


class Refused(Exception):
    pass


# ---- the PS2 archive (kind 1) ---------------------------------------------------------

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


def lookup_by_name(members, name):
    """0x455F70: normalized, upper-cased base name in the cdvd cache; no match -> None (the PS2 then uses a null pointer)."""
    want = name.replace('\\', '/').split('/')[-1].upper()
    for n, payload in members:
        if n.upper() == want:
            return payload
    return None


# ---- CAMP/ICON.BIN: the PS2 memory-card icon ------------------------------------------

def rle_decode(b):
    """PS2 icon texture compression: u16 code; code >= 0xFF00 = (0x10000 - code) literal halfwords follow; otherwise `code` repeats of the next halfword."""
    o, out = 0, []
    while o < len(b):
        c, = struct.unpack_from('<H', b, o)
        o += 2
        if c >= 0xFF00:
            k = 0x10000 - c
            out += struct.unpack_from('<%dH' % k, b, o)
            o += 2 * k
        else:
            w, = struct.unpack_from('<H', b, o)
            o += 2
            out += [w] * c
    return out


def parse_ps2_icon(ico):
    """The PS2 icon.ico layout as decoded from the real file: {magic 0x10000, shapes, texture type, f32 1.0, vertex count}, vertices
    (per vertex: shapes x 8 bytes position, 8 normal, 4 uv, 4 colour), animation header {id, frame length, f32 speed, play offset,
    frame count}, frames {shape id, key count, keys of 2 f32}, then {u32 size, texture}: type 0xF = RLE (decodes to 128 x 128 halfwords)."""
    if len(ico) < 20:
        raise Refused('short icon')
    magic, shapes, ttype, one, nv = struct.unpack_from('<IIIfI', ico, 0)
    if magic != 0x10000 or shapes < 1 or nv % 3:
        raise Refused('bad icon header')
    o = 20 + nv * (8 * shapes + 8 + 4 + 4)
    aid, flen, speed, poff, frames = struct.unpack_from('<IIfII', ico, o)
    o += 20
    for _ in range(frames):
        _sid, keys = struct.unpack_from('<II', ico, o)
        o += 8 + 8 * keys
    size, = struct.unpack_from('<I', ico, o)
    o += 4
    if ttype == 0xF:
        if o + size != len(ico):
            raise Refused('compressed texture does not end at the end of the file')
        pix = rle_decode(ico[o:o + size])
    elif ttype == 7:
        pix = list(struct.unpack_from('<16384H', ico, o))
        size = 0x8000
    else:
        raise Refused('texture type 0x%x' % ttype)
    if len(pix) != 128 * 128:
        raise Refused('texture is %d halfwords' % len(pix))
    return dict(shapes=shapes, ttype=ttype, vertices=nv, frame_length=flen, frames=frames, texture_bytes=size, end=o + size)


def minimal_ps2_icon():
    """One shape, one triangle, one animation frame, a solid opaque black 128 x 128 texture (one RLE run): 136 bytes."""
    vert = struct.pack('<4h4h2h4B', 0, 0, 0, 0, 0, 0, 0x1000, 0, 0, 0, 128, 128, 128, 255)
    anim = struct.pack('<IIfII', 1, 101, 1.0, 1, 1) + struct.pack('<IIff', 0, 1, 1.0, 1.0)
    rle = struct.pack('<HH', 128 * 128, 0x8000)
    return struct.pack('<IIIfI', 0x10000, 1, 0xF, 1.0, 3) + vert * 3 + anim + struct.pack('<I', len(rle)) + rle


def synthesize_camp_icon_bin():
    """Stage-a stand-in for DATA/CAMP/ICON.BIN: the PS2 kind-1 archive with the one member 'icon.ico' (a minimal, structurally valid icon)."""
    return write_ps2_archive([('icon.ico', minimal_ps2_icon())])


def ps2_save_icon(archive):
    """0x465124..0x465168: lookup 'camp/icon.ico' by name, then 0x432288(handle, 'BASLUS-21782Save%d/icon.ico', data, size) writes it. A
    missing member would pass a null pointer; the port's memcard layer additionally requires a non-empty icon.ico."""
    members = parse_ps2_archive(archive)
    ico = lookup_by_name(members, 'camp/icon.ico')
    if ico is None:
        raise Refused('camp/icon.ico is not in the archive')
    return ico


# ---- TMX0 / SPR0 (same framing in both games) ------------------------------------------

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
    """What the PS2 SPR object loader 0x46AB90 reads first: texture count (u16 +0x14) and sprite count (u16 +0x16); the magic is not compared."""
    if len(spr) < SPR_HEADER:
        raise Refused('short SPR0')
    return struct.unpack_from('<HH', spr, 0x14)


def blank_spr(tex_count, sprite_count):
    return write_spr([make_tmx(16, 16, 0x14) for _ in range(tex_count)], [sprite_entry(0, (0, 0, 1, 1)) for _ in range(sprite_count)])


# ---- INIT/CAMP.BIN -----------------------------------------------------------------------

def ps2_camp_load(archive):
    """0x12D190 (cmpMain.c): states 0..2. State 0: AcquireDirectory('init/camp.bin', kind 1); state 1: after the ready test, for i in 0..5
    `0x46B000(names[i])` (a null result would hit the no-op assert and continue); state 2: every object must report ready (0x46A750), then
    the archive handle is destroyed (the sprite objects point into the cached members). Returns [(name, (textures, sprites))]."""
    members = parse_ps2_archive(archive)
    out = []
    for n in CAMP_NAMES:
        p = lookup_by_name(members, 'init/' + n)
        if p is None:
            raise Refused('init/%s is not in the archive' % n)
        out.append((n, spr_shape(p)))
    return out


def synthesize_init_camp_bin():
    """Stage-a stand-in for DATA/INIT/CAMP.BIN: the six PS2 members in PS2 order, each a valid blank SPR0 with the PS2 table shape."""
    return write_ps2_archive([(n, blank_spr(*CAMP_SHAPES[n])) for n in CAMP_NAMES])


class Icon(unittest.TestCase):
    def test_minimal_icon_parses(self):
        ico = minimal_ps2_icon()
        self.assertEqual(len(ico), 136)
        p = parse_ps2_icon(ico)
        self.assertEqual((p['shapes'], p['ttype'], p['vertices'], p['frames'], p['texture_bytes']), (1, 0xF, 3, 1, 4))
        self.assertEqual(p['end'], len(ico))
        self.assertEqual(rle_decode(ico[-4:]), [0x8000] * 16384)

    def test_rle(self):
        self.assertEqual(rle_decode(struct.pack('<HH', 3, 7)), [7, 7, 7])
        self.assertEqual(rle_decode(struct.pack('<HHH', 0xFFFE, 1, 2)), [1, 2])

    def test_parser_refuses(self):
        ico = minimal_ps2_icon()
        with self.assertRaises(Refused):
            parse_ps2_icon(ico[:-1])
        bad = bytearray(ico)
        struct.pack_into('<I', bad, 0, 1)
        with self.assertRaises(Refused):
            parse_ps2_icon(bytes(bad))
        bad = bytearray(ico)
        struct.pack_into('<I', bad, 16, 4)        # vertex count not a multiple of 3
        with self.assertRaises(Refused):
            parse_ps2_icon(bytes(bad))

    def test_archive_and_lookup(self):
        a = synthesize_camp_icon_bin()
        self.assertEqual(len(a), ENTRY + 192 + ENTRY)            # 136 bytes padded to 0x40, plus the terminator
        self.assertEqual([n for n, _ in parse_ps2_archive(a)], ['icon.ico'])
        self.assertEqual(ps2_save_icon(a), minimal_ps2_icon())
        self.assertEqual(lookup_by_name(parse_ps2_archive(a), 'CAMP\\ICON.ICO'), minimal_ps2_icon())
        with self.assertRaises(Refused):
            ps2_save_icon(write_ps2_archive([('other.bin', b'x')]))


class InitCamp(unittest.TestCase):
    def test_blank_shapes(self):
        for n, (t, s) in CAMP_SHAPES.items():
            self.assertEqual(spr_shape(blank_spr(t, s)), (t, s))
        self.assertEqual(sum(s for _, s in CAMP_SHAPES.values()), 457)
        self.assertEqual(sum(t for t, _ in CAMP_SHAPES.values()), 46)

    def test_synthesized_archive_loads_like_the_ps2(self):
        a = synthesize_init_camp_bin()
        loaded = ps2_camp_load(a)
        self.assertEqual([n for n, _ in loaded], CAMP_NAMES)
        self.assertEqual([sh for _, sh in loaded], [CAMP_SHAPES[n] for n in CAMP_NAMES])
        # every table position that the PS2 UI addresses exists: sprite count of each set equals the PS2 count
        members = parse_ps2_archive(a)
        self.assertEqual([n for n, _ in members], CAMP_NAMES)
        self.assertEqual(len(a) % ALIGN, 0)

    def test_missing_member_refused(self):
        a = write_ps2_archive([(n, blank_spr(*CAMP_SHAPES[n])) for n in CAMP_NAMES[:-1]])
        with self.assertRaises(Refused):
            ps2_camp_load(a)


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_icon_numbers(self):
        i = self.m['camp_icon']
        self.assertEqual(i['size'], ENTRY + (i['member']['size'] + ALIGN - 1) // ALIGN * ALIGN + ENTRY)
        self.assertEqual(i['terminator_at'], i['size'] - ENTRY)
        ic = i['icon']
        self.assertEqual((ic['magic'], ic['shapes'], ic['texture_type'], ic['vertices']), ('0x10000', 1, '0xf', 984))
        self.assertEqual(ic['anim_header_at'], 20 + ic['vertices'] * ic['vertex_stride'])
        self.assertEqual(ic['texture_at'] + 4 + ic['texture_compressed_bytes'], i['member']['size'])      # texture_at = the u32 size field
        self.assertFalse(self.m['golden_icon_ico_anywhere'])

    def test_camp_numbers(self):
        c = self.m['init_camp']
        self.assertEqual([x['name'] for x in c['members']], CAMP_NAMES)
        self.assertEqual({x['name']: (x['textures'], x['sprites']) for x in c['members']}, CAMP_SHAPES)
        self.assertEqual(c['terminator_at'], c['size'] - ENTRY)
        pos = 0
        for x in c['members']:
            pos += ENTRY + (x['size'] + ALIGN - 1) // ALIGN * ALIGN
        self.assertEqual(pos, c['terminator_at'])
        self.assertEqual((c['textures_total'], c['sprites_total']), (46, 457))

    def test_golden_arc(self):
        g = self.m['golden_camp_arc']
        names = [x['name'] for x in g['members']]
        self.assertEqual(g['pak'], 'pak-v2')
        self.assertFalse(set(n.lower() for n in CAMP_NAMES) & set(n.lower() for n in names))
        self.assertIn('c_main01x2.spr', names)
        big = [x for x in g['members'] if x['name'] == 'c_main01x2.spr'][0]
        self.assertEqual((big['textures'], big['sprites']), (32, 844))

    def test_document(self):
        for needle in ('0x4647C0', '0x2A4B10', '0x12D190', '0x12D320', '0x455F70', '0x46B000', 'camp/icon.ico', 'BASLUS-21782Save',
                       'cmpMain.c', '54,080', '535,168', 'c_main01x2.spr', 'synthesize_camp_icon_bin', 'synthesize_init_camp_bin',
                       self.m['camp_icon']['sha256'], self.m['init_camp']['sha256'], self.m['golden_camp_arc']['sha256']):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_CAMP_ICON_PS2') and os.environ.get('P4PC_CAMP_BIN_PS2'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        import hashlib
        m = json.loads(MAP.read_text(encoding='utf-8'))
        icon = Path(os.environ['P4PC_CAMP_ICON_PS2']).read_bytes()
        camp = Path(os.environ['P4PC_CAMP_BIN_PS2']).read_bytes()
        self.assertEqual(hashlib.sha256(icon).hexdigest(), m['camp_icon']['sha256'])
        self.assertEqual(hashlib.sha256(camp).hexdigest(), m['init_camp']['sha256'])
        ico = ps2_save_icon(icon)
        p = parse_ps2_icon(ico)
        self.assertEqual((p['vertices'], p['texture_bytes'], p['end']), (984, 29866, len(ico)))
        self.assertEqual(write_ps2_archive([('icon.ico', ico)]), icon)
        members = parse_ps2_archive(camp)
        self.assertEqual(parse_ps2_archive(write_ps2_archive(members)), members)      # the real padding bytes are not zero
        self.assertEqual(len(write_ps2_archive(members)), len(camp))
        self.assertEqual([(n, spr_shape(b)) for n, b in members], [(n, CAMP_SHAPES[n]) for n in CAMP_NAMES])
        self.assertEqual(ps2_camp_load(camp), ps2_camp_load(synthesize_init_camp_bin()))


if __name__ == '__main__':
    unittest.main()
