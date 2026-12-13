#!/usr/bin/env python3
"""docs/golden_mode/specs/re/init-bin-members-golden-vs-ps2.md and golden-init-members-ps2-map.json: the PS2 help-bank archive read BY NAME
(0x2BDF20), Golden's init/datMsg.pak (PAK v2, 13 members) and the conversion golden_to_ps2_datmsg, the three field icon EPLs
(same structure, one re-authored texture each) and the Golden-only members, as executable models with synthetic vectors plus checks
of the committed data table against the document. Reads only committed documents. When the environment names the owner's files
(P4PC_INITM_DIR = a directory holding datmsg.pak files named ps2_datmsg.pak and gold_datmsg.pak) the models also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-init-members-ps2-map.json'
DOC = RE_DIR / 'init-bin-members-golden-vs-ps2.md'
ENTRY = 0x100
ALIGN = 0x40
PS2_NAMES = ['datWeaponHelp.bmd', 'datArmorHelp.bmd', 'datAccessoryHelp.bmd', 'datAddEffectHelp.bmd', 'datItemHelp.bmd', 'datEventItemHelp.bmd',
             'datSkillHelp.bmd', 'datMaterialHelp.bmd', 'datQuestHelp.bmd']


class Refused(Exception):
    pass


def parse_ps2_archive(data):
    buf = data + bytes(ENTRY)
    out, off = [], 0
    while buf[off] != 0:
        name = buf[off:off + 0xFC].split(b'\0')[0].decode('latin1')
        size, = struct.unpack_from('<I', buf, off + 0xFC)
        out.append((name, buf[off + ENTRY:off + ENTRY + size]))
        off += ENTRY + (size + ALIGN - 1) // ALIGN * ALIGN
    return out


def write_ps2_archive(members):
    out = bytearray()
    for name, payload in members:
        out += name.encode().ljust(0xFC, b'\0') + struct.pack('<I', len(payload)) + payload + bytes(-len(payload) % ALIGN)
    return bytes(out) + bytes(ENTRY)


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


def make_pak2(members):
    return struct.pack('<I', len(members)) + b''.join(n.encode().ljust(32, b'\0') + struct.pack('<I', len(p)) + p for n, p in members)


def lookup_by_name(members, name):
    want = name.upper()
    for n, p in members:
        if n.upper() == want:
            return p
    return None


def is_msg1(payload):
    return len(payload) >= 32 and payload[0] == 7 and payload[8:12] == b'MSG1'


def golden_to_ps2_datmsg(golden_pak):
    """PAK v2 -> PS2 archive: the nine names the PS2 looks up (all must be MSG1 members), in the Golden order; extra members dropped."""
    members = parse_pak2(golden_pak)
    have = dict(members)
    for n in PS2_NAMES:
        if n not in have or not is_msg1(have[n]):
            raise Refused('missing or non-MSG1 member ' + n)
    return write_ps2_archive([(n, p) for n, p in members if n in PS2_NAMES])


def msg1(size=64, dialogs=1):
    b = bytearray(size)
    b[0] = 7
    struct.pack_into('<I', b, 4, size)
    b[8:12] = b'MSG1'
    struct.pack_into('<I', b, 24, dialogs)
    return bytes(b)


def synthetic_golden(extra=('datSkillCardHelp.bmd', 'datDressHelp.bmd')):
    names = PS2_NAMES[:4] + list(extra) + PS2_NAMES[4:]
    return make_pak2([(n, msg1(64 + 16 * i)) for i, n in enumerate(names)])


class Datmsg(unittest.TestCase):
    def test_conversion_keeps_the_nine_names_and_drops_the_extras(self):
        arc = golden_to_ps2_datmsg(synthetic_golden())
        parsed = parse_ps2_archive(arc)
        self.assertEqual(sorted(n for n, _ in parsed), sorted(PS2_NAMES))
        for n in PS2_NAMES:
            self.assertTrue(is_msg1(lookup_by_name(parsed, n.lower())))      # case-insensitive by-name lookup finds every bank
        self.assertEqual(len(arc), sum(ENTRY + (len(p) + ALIGN - 1) // ALIGN * ALIGN for _, p in parsed) + ENTRY)

    def test_refusals(self):
        pak = make_pak2([(n, msg1()) for n in PS2_NAMES[:-1]])
        with self.assertRaises(Refused):
            golden_to_ps2_datmsg(pak)
        pak = make_pak2([(n, msg1() if n != PS2_NAMES[0] else bytes(64)) for n in PS2_NAMES])
        with self.assertRaises(Refused):
            golden_to_ps2_datmsg(pak)


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_datmsg(self):
        d = self.m['datmsg']
        ps2, gold = d['ps2'], d['golden']
        self.assertEqual(sorted(x['name'] for x in ps2['members']), sorted(PS2_NAMES))
        self.assertEqual(sorted(d['ps2_lookup_names']), sorted(PS2_NAMES))
        self.assertEqual(ps2['size'], sum(ENTRY + (x['size'] + ALIGN - 1) // ALIGN * ALIGN for x in ps2['members']) + ENTRY)
        self.assertEqual(ps2['terminator_offset'] + ENTRY, ps2['size'])
        self.assertEqual(gold['size'], 4 + 36 * len(gold['members']) + sum(x['size'] for x in gold['members']))
        self.assertEqual(len(gold['members']), 13)
        self.assertEqual([x['name'] for x in gold['members'] if x['name'] in PS2_NAMES], [x['name'] for x in ps2['members']])
        for x in ps2['members'] + gold['members']:
            self.assertEqual((x['type'], x['magic']), (7, 'MSG1'))
        self.assertEqual([x['name'] for x in gold['members'] if x['name'] not in PS2_NAMES],
                         ['datSkillCardHelp.bmd', 'datDressHelp.bmd', 'datItem2Help.bmd', 'datWeapon2Help.bmd'])

    def test_field_icons(self):
        for x in self.m['f_icon']:
            self.assertEqual(x['ps2_size'], x['golden_size'])
            self.assertTrue(x['root_equal'])
            self.assertEqual(x['builder_reasons'], [])
            self.assertEqual(len(x['parts']), 2)
            for p in x['parts']:
                self.assertEqual((p['version'], p['kind'], p['primary_len']), (210, 7, 152))
                self.assertTrue(p['primary_equal'])
            self.assertFalse(x['parts'][0]['adjunct_equal'])             # the re-authored texture
            self.assertEqual(x['parts'][0]['adjunct_len'], 5184)
            self.assertTrue(x['parts'][1]['adjunct_equal'])

    def test_golden_only_members_build(self):
        names = [x['name'] for x in self.m['golden_only_init_members']]
        self.assertIn('insect/insect.bin', names)
        self.assertEqual(len(names), 10)
        for x in self.m['golden_only_init_members']:
            self.assertEqual(x.get('builder_reasons', []), [], x['name'])

    def test_document(self):
        for needle in ('0x2BDF20', '0x2BC010', '0x63F520', '0x15D9C4', 'golden_to_ps2_datmsg', '213,248', '306,488', '13** members',
                       'datWeapon2Help.bmd', 'insect/insect.bin', 'route as is', self.m['datmsg']['ps2']['sha256'], self.m['datmsg']['golden']['sha256']):
            self.assertIn(needle, self.doc, needle)


@unittest.skipUnless(os.environ.get('P4PC_INITM_DIR'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real(self):
        d = Path(os.environ['P4PC_INITM_DIR'])
        ps2 = (d / 'ps2_datmsg.pak').read_bytes()
        gold = (d / 'gold_datmsg.pak').read_bytes()
        arc = golden_to_ps2_datmsg(gold)
        conv = dict(parse_ps2_archive(arc))
        real = dict(parse_ps2_archive(ps2))
        self.assertEqual(sorted(conv), sorted(real))
        for n in PS2_NAMES:
            self.assertTrue(is_msg1(real[n]) and is_msg1(conv[n]))


if __name__ == '__main__':
    unittest.main()
