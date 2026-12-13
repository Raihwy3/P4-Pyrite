#!/usr/bin/env python3
"""docs/golden_mode/specs/re/event-icon-bin-golden-vs-ps2.md and golden-event-icon-ps2-map.json: the PS2 EVENT/ICON.BIN
archive (name lookup, iconInit 0x26D840 / iconSet 0x26DA30), the EPL file form, the PS2 builder acceptance rules
(mdlEffectBuildFromResource 0x484BB0) and the Golden -> PS2 conversion (golden_to_ps2_icon) as executable models with
synthetic vectors, plus checks of the committed data table against the document. Reads only committed documents; no
Golden or retail bytes. When the environment names the owner's extracted files (P4PC_ICON_GOLDEN = init.bin event/icon.bin
member, P4PC_ICON_PS2 = EVENT/ICON.BIN) the same models are also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-event-icon-ps2-map.json'
DOC = RE_DIR / 'event-icon-bin-golden-vs-ps2.md'

MEMBERS = 26
ENTRY = 0x100
ALIGN = 0x40
ROOT = 0x90
PART = 0xC0
MAX_VERSION = 210            # `sltiu v0, 0xD3` at 0x484D38 / 0x4851B8 / 0x4852F8 (assert is a no-op in retail, see the document)
MAX_KIND = 32                # `sltiu v0, 0x21` at 0x484DD8; kind 33 has no row in the constructor table (0x713480, stride 0x40)
PS2_MODEL_HEAD = bytes.fromhex('f000f0f002000000')   # first 8 bytes of every PS2 kind-3 model adjunct in ICON.BIN
GMO_MAGIC = b'OMG.'
NAMES = ['_ICON%d.EPL' % (i + 1) for i in range(MEMBERS)]
ICON_CLEAR_KIND = 10         # iconSet 0x26DA30: kind 10 clears the current icon instead of loading _ICON11.EPL


class Refused(Exception):
    pass


# ---- containers -----------------------------------------------------------------------

def parse_ps2_archive(data):
    """H_Cdvd_ParseArchive kind 1: entries {name[0xFC], u32 size, payload}, payload padded to 0x40, ends at a NUL name byte."""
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


def lookup_by_name(archive_members, name):
    """0x455F70: the cdvd cache is searched by the normalized, upper-cased path: case-insensitive; no match -> 0 (null)."""
    want = name.replace('\\', '/').split('/')[-1].upper()
    for n, payload in archive_members:
        if n.upper() == want:
            return payload
    return None


# ---- EPL file form (m8f-epl-ep.md: root 0x90, part 0xC0, descriptor 0x2C) --------------

def parse_epl(epl):
    """Checked decode of the indexed file form; returns [(part_index, descriptor-or-None)] with descriptor = dict."""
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
        if flags & 1:                       # clone of an earlier part: 0x90 is a part index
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
    """Builder acceptance of one non-clone part. None = builds; otherwise the reason. Rules from 0x484BB0, 0x713480 and 0x4ABE80."""
    if d['kind'] > MAX_KIND:
        return 'kind %d is outside the constructor table (row 33 is data: the indirect call would jump to garbage)' % d['kind']
    if d['version'] > MAX_VERSION:
        return 'EP version %d: the assert is a no-op, but the parameter layout is not the PS2 one' % d['version']
    if d['adjunct_kind'] == 3 and not d['adjunct'].startswith(PS2_MODEL_HEAD[:4]):
        return 'kind-3 adjunct is not a PS2 model resource (%r)' % d['adjunct'][:4]
    if d['adjunct_kind'] in (5, 6):
        return 'nested EP/EPL adjunct (not modelled)'
    return None


def epl_verdict(epl):
    for i, d in parse_epl(epl):
        if d is not None:
            why = part_verdict(d)
            if why:
                return 'part %d: %s' % (i, why)
    return None


def empty_epl(template=None):
    """Stand-in effect: a 0x90-byte root with zero parts, array offset 0x90 (the builder's part loop then runs zero times)."""
    root = bytearray(template[:ROOT] if template is not None and len(template) >= ROOT else bytes(ROOT))
    struct.pack_into('<i', root, 0x80, 0)
    struct.pack_into('<I', root, 0x88, ROOT)
    struct.pack_into('<I', root, 0x8C, 0)
    return bytes(root)


# ---- conversion (section 6) -----------------------------------------------------------

def golden_to_ps2_icon(golden_pak):
    """Golden event/icon.bin (PAK v2) -> PS2 EVENT/ICON.BIN archive. Names/order must be the PS2 table; buildable EPLs are
    carried byte for byte, an unbuildable one is replaced by the empty effect. Returns (archive_bytes, replaced_names)."""
    members = parse_pak2(golden_pak)
    if [n for n, _ in members] != NAMES:
        raise Refused('Golden members are not _ICON1.EPL .. _ICON26.EPL in order')
    out, replaced = [], []
    for name, payload in members:
        why = epl_verdict(payload)
        if why:
            replaced.append(name)
            payload = empty_epl(payload)
        out.append((name, payload))
    return write_ps2_archive(out), replaced


# ---- synthetic vectors ----------------------------------------------------------------

def tmx(w, h, psm=0x14):
    """{u32 2, u32 total} + TMX0 header (w/h/psm as u16 at member offsets 0x12/0x14/0x16) + 16-colour palette + 4-bit pixels: 0x80 + w*h/2 bytes."""
    head = b'TMX0' + bytes(4) + struct.pack('<HHHH', 1, w, h, psm) + bytes(0x28)
    body = bytes(0x40) + bytes(w * h // 2)
    return struct.pack('<II', 2, 8 + len(head) + len(body)) + head + body


def particle_epl(kind=1, version=210, adjunct_kind=1, adjunct=None, clones=0, trailer=0):
    """One real part (+`clones` clone parts) with a 0x2C descriptor, a 0xE8-byte primary and the adjunct, as in the committed members."""
    adjunct = tmx(64, 64) if adjunct is None else adjunct
    parts = 1 + clones
    array = ROOT
    desc = ROOT + parts * PART
    primary = bytes(0xE8)
    po = 0x2C
    ao = (po + len(primary) + 0x1F) // 0x20 * 0x20
    blob = bytearray(desc + ao + len(adjunct))
    struct.pack_into('<i', blob, 0x80, parts)
    struct.pack_into('<I', blob, 0x88, array)
    for i in range(parts):
        base = array + i * PART
        if i == 0:
            struct.pack_into('<I', blob, base + 0x90, desc)
        else:
            struct.pack_into('<I', blob, base + 0x90, 0)
            struct.pack_into('<I', blob, base + 0x98, 1)
        blob[base + 0x9c:base + 0x9c + 6] = b'P-TEST'
    struct.pack_into('<IHHIHHIIIHHIII', blob, desc, version, kind, 0, 0, 1, 0, po, len(primary), 0, adjunct_kind, 0, ao, len(adjunct), 0)
    blob[desc + po:desc + po + len(primary)] = primary
    blob[desc + ao:desc + ao + len(adjunct)] = adjunct
    return bytes(blob) + bytes(trailer)


def model_epl(gmo):
    head = GMO_MAGIC + b'00.1PSP\0' if gmo else PS2_MODEL_HEAD
    return particle_epl(kind=26, version=220 if gmo else 210, adjunct_kind=3, adjunct=head + bytes(0x100))


def synthetic_golden(model_slots=(2, 3, 21)):
    members = []
    for i, name in enumerate(NAMES):
        if i in model_slots:
            members.append((name, model_epl(True)))
        elif i in (0, 1, 10, 15, 24):
            members.append((name, particle_epl(adjunct=tmx(128, 128), trailer=16)))
        else:
            members.append((name, particle_epl(trailer=16)))
    return make_pak2(members)


# ---- tests ----------------------------------------------------------------------------

class Containers(unittest.TestCase):
    def test_ps2_archive_round_trip_and_lookup_is_by_name(self):
        arc = write_ps2_archive([(NAMES[0], b'a' * 70), (NAMES[1], b'b' * 64)])
        self.assertEqual(len(arc), ENTRY + 128 + ENTRY + 64 + ENTRY)       # 70 -> 128, 64 stays, terminator header
        parsed = parse_ps2_archive(arc)
        self.assertEqual([n for n, _ in parsed], NAMES[:2])
        self.assertEqual(lookup_by_name(parsed, 'event/_ICON2.EPL'), b'b' * 64)
        self.assertEqual(lookup_by_name(parsed, 'EVENT\\_icon1.epl'), b'a' * 70)   # case-insensitive
        self.assertIsNone(lookup_by_name(parsed, 'event/_ICON3.EPL'))

    def test_golden_pak2_round_trip_and_size_formula(self):
        members = [(n, bytes(16 * (i + 1))) for i, n in enumerate(NAMES)]
        pak = make_pak2(members)
        self.assertEqual(len(pak), 4 + MEMBERS * 36 + sum(len(p) for _, p in members))
        self.assertEqual(parse_pak2(pak), members)
        with self.assertRaises(Refused):
            parse_pak2(pak + b'\0')


class EplBuilderRules(unittest.TestCase):
    def test_plain_particle_builds(self):
        self.assertIsNone(epl_verdict(particle_epl()))
        self.assertIsNone(epl_verdict(particle_epl(clones=2, trailer=16)))

    def test_bigger_texture_builds(self):
        self.assertIsNone(epl_verdict(particle_epl(adjunct=tmx(128, 128))))

    def test_trailer_is_ignored(self):
        a = particle_epl()
        self.assertEqual(parse_epl(a)[0][1]['kind'], parse_epl(a + bytes(16))[0][1]['kind'])

    def test_ps2_model_builds_golden_model_does_not(self):
        self.assertIsNone(epl_verdict(model_epl(False)))
        self.assertIn('EP version 220', epl_verdict(model_epl(True)))

    def test_version_220_alone_is_flagged_even_though_the_assert_is_a_no_op(self):
        self.assertIn('version 220', epl_verdict(particle_epl(version=220)))

    def test_kind_33_is_refused(self):
        self.assertIn('kind 33', epl_verdict(particle_epl(kind=33)))

    def test_structural_refusals(self):
        bad = bytearray(particle_epl())
        struct.pack_into('<i', bad, 0x80, -1)
        with self.assertRaises(Refused):
            parse_epl(bytes(bad))
        bad = bytearray(particle_epl())
        struct.pack_into('<I', bad, 0x88, len(bad))
        with self.assertRaises(Refused):
            parse_epl(bytes(bad))
        bad = bytearray(particle_epl())
        struct.pack_into('<I', bad, 0x8C, 0x1234)      # serialized list head must be zero
        with self.assertRaises(Refused):
            parse_epl(bytes(bad))
        with self.assertRaises(Refused):
            parse_epl(bytes(0x40))

    def test_empty_epl_has_zero_parts(self):
        e = empty_epl(particle_epl())
        self.assertEqual(len(e), ROOT)
        self.assertEqual(parse_epl(e), [])
        self.assertIsNone(epl_verdict(e))


class Conversion(unittest.TestCase):
    def test_converter_replaces_exactly_the_model_members(self):
        arc, replaced = golden_to_ps2_icon(synthetic_golden())
        self.assertEqual(replaced, ['_ICON3.EPL', '_ICON4.EPL', '_ICON22.EPL'])
        parsed = parse_ps2_archive(arc)
        self.assertEqual([n for n, _ in parsed], NAMES)
        gold = dict(parse_pak2(synthetic_golden()))
        for name, payload in parsed:
            if name in replaced:
                self.assertEqual(len(payload), ROOT)
            else:
                self.assertEqual(payload, gold[name])                  # buildable members are carried byte for byte
            self.assertIsNone(epl_verdict(payload))

    def test_converter_output_survives_the_name_lookup_for_every_index(self):
        arc, _ = golden_to_ps2_icon(synthetic_golden())
        parsed = parse_ps2_archive(arc)
        for kind in range(MEMBERS):
            if kind == ICON_CLEAR_KIND:
                continue                                              # iconSet(…, 10) never loads _ICON11.EPL
            self.assertIsNotNone(lookup_by_name(parsed, 'event/_ICON%d.EPL' % (kind + 1)), kind)

    def test_converter_refuses_a_wrong_member_list(self):
        pak = make_pak2([(n, particle_epl()) for n in NAMES[:-1]])
        with self.assertRaises(Refused):
            golden_to_ps2_icon(pak)
        pak = make_pak2([(n, particle_epl()) for n in reversed(NAMES)])
        with self.assertRaises(Refused):
            golden_to_ps2_icon(pak)

    def test_archive_size_matches_the_ps2_formula(self):
        arc, _ = golden_to_ps2_icon(synthetic_golden())
        total = sum(ENTRY + (len(p) + ALIGN - 1) // ALIGN * ALIGN for _, p in parse_ps2_archive(arc)) + ENTRY
        self.assertEqual(len(arc), total)


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_member_list(self):
        members = self.m['members']
        self.assertEqual([x['name'] for x in members], NAMES)
        self.assertEqual([x['index'] for x in members], list(range(MEMBERS)))

    def test_sizes_add_up(self):
        m = self.m
        self.assertEqual(m['ps2']['size'], sum(ENTRY + (x['ps2_size'] + ALIGN - 1) // ALIGN * ALIGN for x in m['members']) + ENTRY)
        self.assertEqual(m['golden']['size'], 4 + MEMBERS * 36 + sum(x['golden_size'] for x in m['members']))
        self.assertEqual(m['ps2']['terminator_offset'] + ENTRY, m['ps2']['size'])

    def test_classes(self):
        counts = {}
        for x in self.m['members']:
            counts[x['class']] = counts.get(x['class'], 0) + 1
        self.assertEqual(counts, self.m['classes'])
        self.assertEqual(sum(counts.values()), MEMBERS)
        for x in self.m['members']:
            if x['class'] == 'identical':
                self.assertEqual(x['ps2_sha256'], x['golden_sha256'])
            elif x['class'] == 'identical-plus-16-byte-trailer':
                self.assertEqual(x['golden_size'], x['ps2_size'] + 16)
                self.assertEqual(x['common_prefix_bytes'], x['ps2_size'])
            elif x['class'] == 'retuned-128px-texture':
                self.assertEqual(x['golden_kind1_textures'], [[128, 128, '0x14', 8320]])
                self.assertNotIn([128, 128, '0x14', 8320], x['ps2_kind1_textures'])
            elif x['class'] == 'model-gmo-v220':
                self.assertEqual(x['golden_versions'], [220])
                self.assertEqual(x['golden_kinds'], [26])
                self.assertTrue(x['golden_model_head'].startswith(GMO_MAGIC.hex()))
                self.assertTrue(x['ps2_model_head'].startswith(PS2_MODEL_HEAD.hex()))

    def test_verdicts_follow_the_rules(self):
        bad = []
        for x in self.m['members']:
            builds = (max(x['golden_versions']) <= MAX_VERSION and max(x['golden_kinds']) <= MAX_KIND and
                      not (x['golden_model_head'] and x['golden_model_head'].startswith(GMO_MAGIC.hex())))
            self.assertEqual(x['verdict'], 'builds' if builds else 'unbuildable', x['name'])
            if not builds:
                bad.append(x['name'])
        self.assertEqual(bad, self.m['unbuildable_members'])
        for x in self.m['members']:                                   # every PS2 member builds with the PS2 builder
            self.assertLessEqual(max(x['ps2_versions']), MAX_VERSION)
            self.assertLessEqual(max(x['ps2_kinds']), MAX_KIND)

    def test_document_states_the_key_facts(self):
        for needle in ('0x26D840', '0x26DA30', '0x26D890', '0x455F70', '0x46D730', '0x484BB0', '0x63B4F0',
                       '427,116', '265,536', '_ICON3.EPL', '_ICON4.EPL', '_ICON22.EPL', 'golden_to_ps2_icon',
                       'empty effect', 'jr $ra'):
            self.assertIn(needle, self.doc, needle)
        self.assertIn(self.m['golden']['sha256'], self.doc)
        self.assertIn(self.m['ps2']['sha256'], self.doc)


@unittest.skipUnless(os.environ.get('P4PC_ICON_GOLDEN') and os.environ.get('P4PC_ICON_PS2'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real_files(self):
        golden = Path(os.environ['P4PC_ICON_GOLDEN']).read_bytes()
        ps2 = Path(os.environ['P4PC_ICON_PS2']).read_bytes()
        m = json.loads(MAP.read_text(encoding='utf-8'))
        import hashlib
        self.assertEqual(hashlib.sha256(golden).hexdigest(), m['golden']['sha256'])
        self.assertEqual(hashlib.sha256(ps2).hexdigest(), m['ps2']['sha256'])
        ps2_members = parse_ps2_archive(ps2)
        self.assertEqual([n for n, _ in ps2_members], NAMES)
        again = write_ps2_archive(ps2_members)                        # same layout; the PS2's padding bytes are stale (not zero), nothing reads them
        self.assertEqual(len(again), len(ps2))
        self.assertEqual(parse_ps2_archive(again), ps2_members)
        for (n, p), x in zip(ps2_members, m['members']):
            self.assertIsNone(epl_verdict(p), n)                      # the PS2's own EPLs satisfy the builder rules
            self.assertEqual(len(p), x['ps2_size'])
        arc, replaced = golden_to_ps2_icon(golden)
        self.assertEqual(replaced, m['unbuildable_members'])
        out = dict(parse_ps2_archive(arc))
        gold = dict(parse_pak2(golden))
        for x in m['members']:
            if x['name'] in replaced:
                self.assertEqual(len(out[x['name']]), ROOT)
            else:
                self.assertEqual(out[x['name']], gold[x['name']])
        # the 17 PS2-identical members carry the PS2 bytes as a prefix
        ps2d = dict(ps2_members)
        for x in m['members']:
            if x['class'].startswith('identical'):
                self.assertTrue(out[x['name']].startswith(ps2d[x['name']]))


if __name__ == '__main__':
    unittest.main()
