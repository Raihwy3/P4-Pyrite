#!/usr/bin/env python3
"""docs/golden_mode/specs/re/logo-bin-golden-vs-ps2.md and golden-logo-bin-ps2-map.json: the PS2 boot logo archive (logoDraw.c 0x12BC38:
archive kind 1, then two TMX0 members uploaded BY NAME) as an executable model, Golden's same-container file with differently named and
much larger logos, and the stage-a stand-in `synthesize_logo_bin` (two blank TMX0 with the PS2 names and shapes), plus checks of the committed
data table against the document. Reads only committed documents. When the environment names the owner's files (P4PC_LOGO_PS2,
P4PC_LOGO_GOLDEN) the model is also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-logo-bin-ps2-map.json'
DOC = RE_DIR / 'logo-bin-golden-vs-ps2.md'

ENTRY = 0x100
ALIGN = 0x40
TMX_HEADER = 0x40
PSM_BYTES = {0x13: 1.0, 0x14: 0.5}
PS2_LOGOS = [('atlus_logo01.tmx', 512, 128), ('cri_logo01.tmx', 1024, 512)]       # name, width, height (psm 0x14, 4-bit)
GOLDEN_NAMES = ['atluslogo.tmx', 'crilogo.tmx', 'p_logo_vita.tmx', 'caution_vita.tmx', 'P_studio_logo.tmx']


class Refused(Exception):
    pass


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
    want = name.replace('\\', '/').split('/')[-1].upper()
    for n, payload in members:
        if n.upper() == want:
            return payload
    return None


def tmx_payload_bytes(w, h, psm):
    if psm not in PSM_BYTES:
        raise Refused('psm 0x%x not modelled' % psm)
    return int(w * h * PSM_BYTES[psm])


def palette_bytes(psm):
    return 0x400 if psm == 0x13 else 0x40


def make_tmx(w, h, psm=0x14, flag=0):
    """TMX0: {u16 2, u16 flag, u32 total} 'TMX0' ... width/height/psm as u16 at 0x12/0x14/0x16, palette, pixels; all transparent."""
    pal, pix = bytes(palette_bytes(psm)), bytes(tmx_payload_bytes(w, h, psm))
    head = bytearray(TMX_HEADER)
    struct.pack_into('<HHI', head, 0, 2, flag, TMX_HEADER + len(pal) + len(pix))
    head[8:12] = b'TMX0'
    struct.pack_into('<HHHH', head, 0x10, 1, w, h, psm)
    return bytes(head) + pal + pix


def parse_tmx(tmx):
    """The checks of 0x464100: byte 0 == 2, byte 1 == 0, the TMX magic and a modelled psm; the size field must match the member."""
    if len(tmx) < TMX_HEADER or tmx[0] != 2 or tmx[1] != 0 or tmx[8:11] != b'TMX':
        raise Refused('not a TMX0 member')
    flag, total = struct.unpack_from('<HI', tmx, 2)
    pal, w, h, psm = struct.unpack_from('<HHHH', tmx, 0x10)
    if psm not in PSM_BYTES or total != len(tmx) or total != TMX_HEADER + palette_bytes(psm) + tmx_payload_bytes(w, h, psm):
        raise Refused('TMX size does not match its header')
    return dict(flag=flag, width=w, height=h, psm=psm)


def ps2_logo_load(archive):
    """logoDraw.c 0x12BC38: AcquireDirectory('title/logo.bin', 1); after ready, `0x4667D0('title/atlus_logo01.tmx')` at 0x12BCC8 and
    `0x4667D0('title/cri_logo01.tmx')` at 0x12BD64 (texture uploads, by name; a missing name is a null payload). Returns the two TMX headers."""
    members = parse_ps2_archive(archive)
    out = []
    for name, _w, _h in PS2_LOGOS:
        p = lookup_by_name(members, 'title/' + name)
        if p is None:
            raise Refused('title/%s is not in the archive' % name)
        out.append(parse_tmx(p))
    return out


def synthesize_logo_bin():
    """Stage-a stand-in for DATA/TITLE/LOGO.BIN: the PS2 archive with the two PS2 names, each a transparent TMX0 of the PS2 shape."""
    return write_ps2_archive([(n, make_tmx(w, h)) for n, w, h in PS2_LOGOS])


class Model(unittest.TestCase):
    def test_sizes(self):
        self.assertEqual(len(make_tmx(512, 128)), 0x40 + 0x40 + 512 * 128 // 2)
        self.assertEqual(len(make_tmx(512, 128)), 32896)
        self.assertEqual(len(make_tmx(1024, 512)), 262272)

    def test_synthesized_archive_loads_like_the_ps2(self):
        a = synthesize_logo_bin()
        self.assertEqual([n for n, _ in parse_ps2_archive(a)], [n for n, _, _ in PS2_LOGOS])
        heads = ps2_logo_load(a)
        self.assertEqual([(h['width'], h['height'], h['psm']) for h in heads], [(512, 128, 0x14), (1024, 512, 0x14)])
        # the PS2 file size: 0x100 + 32,896 padded + 0x100 + 262,272 padded + terminator = 295,936
        self.assertEqual(len(a), 295936)

    def test_missing_name_refused(self):
        a = write_ps2_archive([('atlus_logo01.tmx', make_tmx(512, 128))])
        with self.assertRaises(Refused):
            ps2_logo_load(a)
        a = write_ps2_archive([('atluslogo.tmx', make_tmx(512, 128)), ('cri_logo01.tmx', make_tmx(1024, 512))])
        with self.assertRaises(Refused):
            ps2_logo_load(a)

    def test_tmx_refusals(self):
        t = make_tmx(512, 128)
        with self.assertRaises(Refused):
            parse_tmx(t[:-1])
        with self.assertRaises(Refused):
            parse_tmx(b'\x01' + t[1:])
        with self.assertRaises(Refused):
            parse_tmx(make_tmx(16, 16, 0x13)[:0x40] + b'x')


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_numbers(self):
        m = self.m
        ps2 = m['ps2']
        self.assertEqual([(x['name'], x['width'], x['height']) for x in ps2['members']], PS2_LOGOS)
        self.assertTrue(all(x['psm'] == '0x14' and x['flag'] == 0 and x['size'] == x['total'] for x in ps2['members']))
        pos = sum(ENTRY + (x['size'] + ALIGN - 1) // ALIGN * ALIGN for x in ps2['members'])
        self.assertEqual(ps2['terminator_at'], pos)
        self.assertEqual(ps2['size'], pos + ENTRY)
        self.assertEqual(ps2['size'], 295936)
        self.assertEqual(len(synthesize_logo_bin()), ps2['size'])
        g = m['golden']
        self.assertEqual([x['name'] for x in g['members']], GOLDEN_NAMES)
        self.assertEqual([x['flag'] for x in g['members']], [1] * 5)
        self.assertEqual((g['members'][0]['width'], g['members'][0]['height']), (2048, 1024))
        self.assertFalse(set(n.lower() for n, _, _ in PS2_LOGOS) & set(x['name'].lower() for x in g['members']))

    def test_document(self):
        for needle in ('0x12BC38', '0x12BCC8', '0x12BD64', '0x4667D0', 'logoDraw.c', 'title/logo.bin', '295,936', '4,194,432', 'synthesize_logo_bin',
                       self.m['ps2']['sha256'], self.m['golden']['sha256']):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_LOGO_PS2') and os.environ.get('P4PC_LOGO_GOLDEN'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        import hashlib
        m = json.loads(MAP.read_text(encoding='utf-8'))
        p = Path(os.environ['P4PC_LOGO_PS2']).read_bytes()
        g = Path(os.environ['P4PC_LOGO_GOLDEN']).read_bytes()
        self.assertEqual(hashlib.sha256(p).hexdigest(), m['ps2']['sha256'])
        self.assertEqual(hashlib.sha256(g).hexdigest(), m['golden']['sha256'])
        heads = ps2_logo_load(p)
        self.assertEqual([(h['width'], h['height']) for h in heads], [(w, h) for _, w, h in PS2_LOGOS])
        self.assertEqual(len(synthesize_logo_bin()), len(p))
        self.assertEqual([h for h in ps2_logo_load(synthesize_logo_bin())], heads)
        gm = parse_ps2_archive(g)
        self.assertEqual([n for n, _ in gm], GOLDEN_NAMES)
        self.assertEqual(parse_ps2_archive(write_ps2_archive(gm)), gm)


if __name__ == '__main__':
    unittest.main()
