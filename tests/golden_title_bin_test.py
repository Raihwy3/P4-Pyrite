#!/usr/bin/env python3
"""docs/golden_mode/specs/re/title-bin-golden-vs-ps2.md and golden-title-bin-ps2-map.json: the PS2 title archive (titleDraw.c: task 0x12AA70, model loader
0x1246D0, sprite list 0x25EF20/0x25F110, BGM 0x1284BC) as an executable loader model, Golden's same-container file with differently named members, and the
stage-a converter `golden_to_ps2_title` (PS2 archive with the PS2 names: blank SPR shells of the PS2 shape, 15 model members, a silent ADX of the PS2 header),
plus checks of the committed data table against the document. Reads only committed documents. When the environment names the owner's files
(P4PC_TITLE_PS2, P4PC_TITLE_GOLDEN, P4PC_TITLE_BASE_AMD) the model and the converter are also run on them."""
import hashlib
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-title-bin-ps2-map.json'
DOC = RE_DIR / 'title-bin-golden-vs-ps2.md'

ENTRY = 0x100
ALIGN = 0x40
SPR_HEADER = 0x20
SPRITE_BYTES = 0x80
TMX_HEADER = 0x40
PSM_BYTES = {0x13: 1.0, 0x14: 0.5}

# what the PS2 title task reads, in the order of its own code (all BY NAME from the archive 'title/title.bin', kind 1)
PS2_SPRITES = [('tittle_bg01.spr', 1, 1), ('p4_tittle01.spr', 8, 16)]     # name, texture count, sprite count (sprite list order: list 0 = bg, list 1 = p4)
PS2_MODEL_NAMES = ['tc0%d.RMD' % i for i in range(1, 9)] + ['tc0%ds.RMD' % i for i in range(1, 8)]    # 0x1246D0: slots 0..7, then 8..14
PS2_ADX = 'TITLE_S.ADX'
PS2_ORDER = ['p4_tittle01.spr', 'tittle_bg01.spr'] + PS2_MODEL_NAMES + [PS2_ADX]      # member order of the PS2 file
GOLDEN_AMD_NAMES = ['fc00%d_title01.AMD' % i for i in range(1, 9)]
GOLDEN_ORDER = GOLDEN_AMD_NAMES + ['PERSONA4theGOLDENmoji.tmx', 'PRESS_ANY_BUTTONmoji.tmx', 'P4Glogo.tmx', 'Index_Corporationlogo.tmx', 'title.plg',
                                   'p4g_menu01spr.spr']
# the PS2 ADX header (0x28 bytes): ADX magic 0x8000, data offset 0x24, encoding 3, frame 18 bytes, 4 bits, 2 channels, 24,000 Hz, 232,024 samples, '(c)CRI'
ADX_HEADER_HEX = '800000240312040200005dc000038a5801f404000000000000160016001600160000286329435249'
ADX_SAMPLES = 232024
CHNK_MAGIC = b'CHNK\x01\x00\x00\x00MODEL_DATA'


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


def lookup_by_name(members, name):
    """0x455F70: upper-cased normalized path, case-insensitive; the directory part comes from the archive's own directory ('title/')."""
    want = name.replace('\\', '/').split('/')[-1].upper()
    for n, payload in members:
        if n.upper() == want:
            return payload
    return None


# ---- TMX0 / SPR0 (the shell builder shared with the battle-panel and logo stand-ins) ---------

def tmx_payload_bytes(w, h, psm):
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


def parse_tmx(tmx):
    if len(tmx) < TMX_HEADER or tmx[0] != 2 or tmx[1] != 0 or tmx[8:11] != b'TMX':
        raise Refused('not a TMX0 member')
    total, = struct.unpack_from('<I', tmx, 4)
    pal, w, h, psm = struct.unpack_from('<HHHH', tmx, 0x10)
    if psm not in PSM_BYTES or total != len(tmx) or total != TMX_HEADER + palette_bytes(psm) + tmx_payload_bytes(w, h, psm):
        raise Refused('TMX size does not match its header')
    return dict(w=w, h=h, psm=psm)


def parse_spr(spr):
    """The PS2 SPR object loader (state machine 0x46AB90) as the battle-panel spec models it: header, `tc` texture entries and `sc` sprite entries read
    sequentially from 0x20."""
    if len(spr) < SPR_HEADER or spr[8:12] != b'SPR0':
        raise Refused('not an SPR0 member')
    tc, sc = struct.unpack_from('<hh', spr, 0x14)
    if tc < 0 or sc < 0 or SPR_HEADER + 8 * (tc + sc) > len(spr):
        raise Refused('table outside the member')
    tex, sprites = [], []
    for i in range(tc):
        off, = struct.unpack_from('<I', spr, SPR_HEADER + 8 * i + 4)
        size, = struct.unpack_from('<I', spr, off + 4)
        if off + size > len(spr):
            raise Refused('texture outside the member')
        tex.append(parse_tmx(spr[off:off + size]))
    for i in range(sc):
        off, = struct.unpack_from('<I', spr, SPR_HEADER + 8 * (tc + i) + 4)
        if off + SPRITE_BYTES > len(spr):
            raise Refused('sprite outside the member')
        sprites.append(struct.unpack_from('<i', spr, off + 0x14)[0])
    return tex, sprites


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


def sprite_entry(tex=0, rect=(0, 0, 1, 1), mode=4):
    e = bytearray(SPRITE_BYTES)
    struct.pack_into('<i', e, 0x14, tex)
    struct.pack_into('<I', e, 0x18, mode)
    struct.pack_into('<4I', e, 0x54, *rect)
    e[0x64:0x74] = b'\x80' * 16
    return bytes(e)


def blank_spr(tex_count, sprite_count):
    return write_spr([make_tmx(16, 16, 0x14) for _ in range(tex_count)], [sprite_entry() for _ in range(sprite_count)])


# ---- the silent BGM -------------------------------------------------------------------

def silent_adx():
    """TITLE_S.ADX stand-in: the PS2 header values, `ceil(samples / 32)` all-zero 2-channel frames (scale 0: silence) and the 0x8001 end frame.
    261,094 bytes, exactly the PS2 file size."""
    header = bytes.fromhex(ADX_HEADER_HEX)
    frames = -(-ADX_SAMPLES // 32)
    return header + bytes(36 * frames) + bytes.fromhex('8001000e') + bytes(14)


def parse_adx(a):
    if a[0:2] != b'\x80\x00':
        raise Refused('no ADX magic')
    off, enc, fsz, bits, ch = struct.unpack_from('>HBBBB', a, 2)
    rate, total = struct.unpack_from('>II', a, 8)
    if a[off - 2:off + 4] != b'(c)CRI':
        raise Refused('no copyright marker at the data offset')
    if (enc, fsz, bits, ch) != (3, 18, 4, 2):
        raise Refused('not the ADX shape the title music has')
    return dict(rate=rate, samples=total, data_at=off + 4, frames=(len(a) - off - 4 - 18) // (fsz * ch))


# ---- the PS2 title task: what it reads and when ----------------------------------------

def ps2_title_load(archive):
    """Model of the reads: state 1 acquires 'title/title.bin' (kind 1, 0x12AB48); state 3 first builds the two-name sprite list (0x25EF20: 'title/tittle_bg01.spr',
    'title/p4_tittle01.spr') and polls it (0x25F110: by-name lookup 0x455F70, object from memory 0x46AF60), then the model loader 0x1246D0 looks up the 15 model
    names (a missing name leaves a null payload that goes into 0x477F10) and creates a model per slot; the BGM is looked up at the title timeline's frame 0x55
    (0x1284BC). Returns the shapes the code will see; raises Refused where the PS2 code would run on a null payload."""
    members = parse_ps2_archive(archive)
    out = dict(sprites={}, models={}, adx=None)
    for name, tcount, scount in PS2_SPRITES:
        p = lookup_by_name(members, 'title/' + name)
        if p is None:
            raise Refused('title/%s is not in the archive' % name)
        tex, sprites = parse_spr(p)
        out['sprites'][name] = (len(tex), len(sprites))
        if len(sprites) < scount:
            raise Refused('%s has %d sprites, the title draws indices up to %d' % (name, len(sprites), scount - 1))
    for name in PS2_MODEL_NAMES:
        p = lookup_by_name(members, 'title/' + name)
        if p is None:
            raise Refused('title/%s is not in the archive' % name)
        out['models'][name] = len(p)
    p = lookup_by_name(members, 'title/' + PS2_ADX)
    if p is None:
        raise Refused('title/%s is not in the archive' % PS2_ADX)
    out['adx'] = parse_adx(p)
    return out


# ---- the converter --------------------------------------------------------------------

def golden_to_ps2_title(golden_archive, base_amd, models='inert'):
    """Golden title/title.bin (kind 1, the same container) -> the PS2 archive with the 17 PS2 names in PS2 order.

    Sprites: blank shells of the PS2 table shape (the Golden menu atlas p4g_menu01spr.spr is a different layout). BGM: the silent ADX of the PS2 size.
    Models (`models`): 'golden' = tc0N.RMD carries Golden's own fc00N_title01.AMD (identical in every locale pack), tc0Ns.RMD (the PS2 ground shadow models, no
    Golden counterpart) carry `base_amd` (Golden's field/base.AMD of init_free.bin, 1,248 bytes); 'inert' = all fifteen carry `base_amd`. The port builds native
    models from AMD payloads only (the PS2 RMD parser is refused in Golden mode), so a PS2-format RMD is NOT an option."""
    members = parse_ps2_archive(golden_archive)
    names = [n for n, _ in members]
    if names != GOLDEN_ORDER:
        raise Refused('Golden members are not the six known groups in order')
    gm = dict(members)
    for n in GOLDEN_AMD_NAMES:
        if not gm[n].startswith(CHNK_MAGIC):
            raise Refused('%s is not an AMD (CHNK MODEL_DATA)' % n)
    if not base_amd.startswith(CHNK_MAGIC):
        raise Refused('base AMD is not an AMD')
    if models not in ('inert', 'golden'):
        raise Refused('models must be inert or golden')
    out = []
    for name in PS2_ORDER:
        if name.endswith('.spr'):
            shape = {n: (t, s) for n, t, s in PS2_SPRITES}[name]
            out.append((name, blank_spr(*shape)))
        elif name == PS2_ADX:
            out.append((name, silent_adx()))
        elif name.endswith('s.RMD') or models == 'inert':
            out.append((name, base_amd))
        else:
            out.append((name, gm[GOLDEN_AMD_NAMES[int(name[2:4]) - 1]]))
    return write_ps2_archive(out)


def synthetic_golden():
    """A stand-in for the Golden archive with the known names (member contents are synthetic: only the headers the converter checks)."""
    members = [(n, CHNK_MAGIC + bytes([i]) * 64) for i, n in enumerate(GOLDEN_AMD_NAMES)]
    members += [(n, b'\0' * 64) for n in GOLDEN_ORDER[8:]]
    return write_ps2_archive(members)


BASE = CHNK_MAGIC + b'base' * 16


class Model(unittest.TestCase):
    def test_silent_adx(self):
        a = silent_adx()
        self.assertEqual(len(a), 261094)
        self.assertEqual(parse_adx(a), dict(rate=24000, samples=232024, data_at=0x28, frames=7251))
        self.assertEqual(a[0x28:-18], bytes(len(a) - 0x28 - 18))
        self.assertEqual(a[-18:-14], b'\x80\x01\x00\x0e')

    def test_shells_have_the_ps2_shape(self):
        for name, t, s in PS2_SPRITES:
            tex, sprites = parse_spr(blank_spr(t, s))
            self.assertEqual((len(tex), len(sprites)), (t, s))
            self.assertTrue(all(x == dict(w=16, h=16, psm=0x14) for x in tex))

    def test_converter_both_modes_load_like_the_ps2(self):
        for mode in ('inert', 'golden'):
            a = golden_to_ps2_title(synthetic_golden(), BASE, mode)
            self.assertEqual([n for n, _ in parse_ps2_archive(a)], PS2_ORDER)
            r = ps2_title_load(a)
            self.assertEqual(r['sprites'], dict((n, (t, s)) for n, t, s in PS2_SPRITES))
            self.assertEqual(sorted(r['models']), sorted(PS2_MODEL_NAMES))
            self.assertLess(len(a), 2552320)       # smaller than the PS2 file: the buffer is sized from the volume entry
        g = dict(parse_ps2_archive(golden_to_ps2_title(synthetic_golden(), BASE, 'golden')))
        gold = dict(parse_ps2_archive(synthetic_golden()))
        for i in range(1, 9):
            self.assertEqual(g['tc0%d.RMD' % i], gold['fc00%d_title01.AMD' % i])
        for i in range(1, 8):
            self.assertEqual(g['tc0%ds.RMD' % i], BASE)
        inert = dict(parse_ps2_archive(golden_to_ps2_title(synthetic_golden(), BASE, 'inert')))
        self.assertTrue(all(inert[n] == BASE for n in PS2_MODEL_NAMES))

    def test_as_is_golden_archive_is_refused_by_name(self):
        with self.assertRaises(Refused):
            ps2_title_load(synthetic_golden())          # no PS2 name exists in it: 0x455F70 returns 0 and 0x477F10 gets a null payload

    def test_missing_pieces_refused(self):
        a = golden_to_ps2_title(synthetic_golden(), BASE)
        for drop in PS2_ORDER:
            with self.assertRaises(Refused):
                ps2_title_load(write_ps2_archive([m for m in parse_ps2_archive(a) if m[0] != drop]))
        with self.assertRaises(Refused):
            golden_to_ps2_title(write_ps2_archive(parse_ps2_archive(synthetic_golden())[1:]), BASE)
        with self.assertRaises(Refused):
            golden_to_ps2_title(synthetic_golden(), b'RMD0')
        with self.assertRaises(Refused):
            golden_to_ps2_title(synthetic_golden(), BASE, 'native')
        short = [(n, blank_spr(1, 1) if n.endswith('.spr') else b'x') for n in PS2_ORDER]
        with self.assertRaises(Refused):
            ps2_title_load(write_ps2_archive(short))           # p4_tittle01.spr with 1 sprite: indices up to 15 are drawn


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_ps2_numbers(self):
        p = self.m['ps2']
        self.assertEqual([x['name'] for x in p['members']], PS2_ORDER)
        pos = sum(ENTRY + (x['size'] + ALIGN - 1) // ALIGN * ALIGN for x in p['members'])
        self.assertEqual(p['terminator_at'], pos)
        self.assertEqual(p['size'], pos + ENTRY)
        self.assertEqual(p['size'], 2552320)
        shapes = {x['name']: (x['textures'], x['sprites']) for x in p['members'] if 'textures' in x}
        self.assertEqual(shapes, {n: (t, s) for n, t, s in PS2_SPRITES})
        adx = [x for x in p['members'] if x['name'] == PS2_ADX][0]
        self.assertEqual(adx['size'], len(silent_adx()))
        self.assertEqual(adx['samples'], ADX_SAMPLES)

    def test_golden_numbers(self):
        g = self.m['golden']
        self.assertEqual([x['name'] for x in g['data_e']['members']], GOLDEN_ORDER)
        self.assertEqual([x['name'] for x in g['data']['members']], GOLDEN_ORDER)
        for a, b in zip(g['data_e']['members'][:8], g['data']['members'][:8]):
            self.assertEqual((a['size'], a['sha256']), (b['size'], b['sha256']))      # the eight AMDs are identical in both packs
        for tag in ('data_e', 'data'):
            pos = sum(ENTRY + (x['size'] + ALIGN - 1) // ALIGN * ALIGN for x in g[tag]['members'])
            self.assertEqual(g[tag]['terminator_at'], pos)
            self.assertEqual(g[tag]['size'], pos + ENTRY)
        self.assertEqual(g['data_e']['size'], 21758528)
        self.assertGreater(g['data_e']['size'], 8 * 2 ** 20)

    def test_output_sizes(self):
        o = self.m['converter']
        base = o['base_amd_size']
        amd = [x['size'] for x in self.m['golden']['data_e']['members'][:8]]
        fixed = [len(blank_spr(t, s)) for _, t, s in PS2_SPRITES] + [len(silent_adx())]

        def size(sizes):
            return sum(ENTRY + (n + ALIGN - 1) // ALIGN * ALIGN for n in sizes) + ENTRY
        self.assertEqual(o['inert_size'], size(fixed + [base] * 15))
        self.assertEqual(o['golden_size'], size(fixed + amd + [base] * 7))
        self.assertLess(o['golden_size'], self.m['ps2']['size'])

    def test_document(self):
        for needle in ('0x12AA70', '0x1246D0', '0x12AB48', '0x1284BC', '0x25EF20', '0x25F110', '0x455F70', '0x477F10', '0x47AFD0', '0x479940', '0x47A510',
                       'titleDraw.c', 'title/title.bin', '2,552,320', '21,758,528', 'golden_to_ps2_title', 'silent_adx', 'tc01.RMD', 'TITLE_S.ADX',
                       'fc001_title01.AMD', 'inert', 'U08', 'U09', self.m['ps2']['sha256'], self.m['golden']['data_e']['sha256']):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_TITLE_PS2') and os.environ.get('P4PC_TITLE_GOLDEN'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        m = json.loads(MAP.read_text(encoding='utf-8'))
        p = Path(os.environ['P4PC_TITLE_PS2']).read_bytes()
        g = Path(os.environ['P4PC_TITLE_GOLDEN']).read_bytes()
        self.assertEqual(hashlib.sha256(p).hexdigest(), m['ps2']['sha256'])
        self.assertEqual(hashlib.sha256(g).hexdigest(), m['golden']['data_e']['sha256'])
        r = ps2_title_load(p)
        self.assertEqual(r['adx'], dict(rate=24000, samples=232024, data_at=0x28, frames=7251))
        pm = dict(parse_ps2_archive(p))
        self.assertEqual(pm[PS2_ADX][:0x28], bytes.fromhex(ADX_HEADER_HEX))
        self.assertEqual(pm[PS2_ADX][-18:-14], b'\x80\x01\x00\x0e')
        self.assertEqual(len(silent_adx()), len(pm[PS2_ADX]))
        for name, t, s in PS2_SPRITES:
            tex, sprites = parse_spr(pm[name])
            self.assertEqual((len(tex), len(sprites)), (t, s))
        self.assertEqual(parse_ps2_archive(write_ps2_archive(parse_ps2_archive(p))), parse_ps2_archive(p))
        gm = parse_ps2_archive(g)
        self.assertEqual([n for n, _ in gm], GOLDEN_ORDER)
        base = Path(os.environ['P4PC_TITLE_BASE_AMD']).read_bytes() if os.environ.get('P4PC_TITLE_BASE_AMD') else BASE
        for mode in ('inert', 'golden'):
            out = golden_to_ps2_title(g, base, mode)
            ps2_title_load(out)
            if os.environ.get('P4PC_TITLE_BASE_AMD'):
                self.assertEqual(len(out), m['converter'][mode + '_size'])
        out = dict(parse_ps2_archive(golden_to_ps2_title(g, base, 'golden')))
        for i in range(8):
            self.assertEqual(hashlib.sha256(out['tc0%d.RMD' % (i + 1)]).hexdigest(), m['golden']['data_e']['members'][i]['sha256'])


if __name__ == '__main__':
    unittest.main()
