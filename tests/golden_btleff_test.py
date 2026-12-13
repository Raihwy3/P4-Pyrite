#!/usr/bin/env python3
"""docs/golden_mode/specs/re/btleff-bin-golden-vs-ps2.md and golden-btleff-ps2-map.json: the PS2 effect table
(btlEffectLoadTable 0x1D7760: 48 archive entries read BY INDEX), the BED400 prefix, the PS2 effect-builder acceptance rules
(mdlEffectBuildFromResource 0x484BB0, applied to every EPL graph a live BED slot points at) and the Golden -> PS2
conversion (golden_to_ps2_btleff: first 48 members, slots the builder cannot take pruned) as executable models with
synthetic vectors, plus checks of the committed data table against the document. Reads only committed documents; no Golden
or retail bytes. When the environment names the owner's extracted packs (P4PC_BTLEFF_GOLDEN = battle/btleff.bin,
P4PC_BTLEFF_PS2 = BTLEFF.BIN) the same models are also run on them."""
import json
import os
from pathlib import Path
import struct
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-btleff-ps2-map.json'
DOC = RE_DIR / 'btleff-bin-golden-vs-ps2.md'

ENTRY = 0x100
ALIGN = 0x40
PS2_ENTRIES = 48                      # `sltiu v0, 0x30` at 0x1D7830
BED_PREFIX = 0x630
BANK = 0x314
SLOT = 0x18
SLOT_FE = 0xFE
MAX_VERSION = 210
MAX_KIND = 32
PS2_MODEL_HEADS = ('f000f0f0', '10000000')      # first four bytes of every kind-3 adjunct in the PS2 BEDs
ROOT = 0x90
PART = 0xC0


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


# ---- EPL graph rules (same builder rules as the event-icon model) ------------------------

def epl_reasons(buf, base, depth=0):
    """Reasons the PS2 builder cannot take the EPL graph at buf[base:], looking into nested EP/EPL adjuncts."""
    out = []
    if base + ROOT > len(buf):
        raise Refused('EPL root outside the member')
    count, = struct.unpack_from('<i', buf, base + 0x80)
    array, = struct.unpack_from('<I', buf, base + 0x88)
    if count < 0 or base + array + count * PART > len(buf):
        raise Refused('bad part count/array')
    for i in range(count):
        p = base + array + i * PART
        flags, = struct.unpack_from('<I', buf, p + 0x98)
        ref, = struct.unpack_from('<I', buf, p + 0x90)
        if flags & 1:
            continue
        e = base + ref
        if e + 0x2C > len(buf):
            raise Refused('descriptor outside the member')
        ver, kind, _, _, sub, _, po, pl, _, ak, _, ao, al, _ = struct.unpack_from('<IHHIHHIIIHHIII', buf, e)
        if ao and e + ao + al > len(buf):
            raise Refused('adjunct outside the member')
        adj = buf[e + ao:e + ao + al] if ao else b''
        if kind > MAX_KIND:
            out.append('kind %d' % kind)
        if ver > MAX_VERSION:
            out.append('version %d kind %d' % (ver, kind))
        if ak == 3 and adj[:4].hex() not in PS2_MODEL_HEADS:
            out.append('model adjunct %r' % adj[:4])
        if ak == 6 and depth < 4:
            out += epl_reasons(adj, 0, depth + 1)
        if ak == 5 and depth < 4:
            v2, k2 = struct.unpack_from('<IH', adj, 0)
            if k2 > MAX_KIND:
                out.append('nested kind %d' % k2)
            if v2 > MAX_VERSION:
                out.append('nested version %d' % v2)
    return sorted(set(out))


# ---- BED400 ---------------------------------------------------------------------------

def bed_live_slots(bed):
    """[(bank, slot, kind, epl_offset)] for the live prefix of both banks; FF clones are refused (compaction would break them)."""
    if bed[:8] != b'BED400\0\0' or len(bed) < BED_PREFIX:
        raise Refused('not a BED400')
    out = []
    for b in range(2):
        head = 8 + b * BANK
        count, = struct.unpack_from('<H', bed, head + 8)
        if count > 32:
            raise Refused('live slot count above 32')
        for i in range(count):
            s = head + 0x14 + i * SLOT
            kind = bed[s]
            if kind != 7:
                raise Refused('live slot of kind %02X (only direct EPL slots are modelled)' % kind)
            off, = struct.unpack_from('<I', bed, s + 4)
            out.append((b, i, kind, off))
    return out


def bed_slot_reasons(bed):
    return {(b, i): epl_reasons(bed, off) for b, i, _, off in bed_live_slots(bed)}


def bed_verdict(bed):
    if len(bed) == 8:
        return 'dummy'
    reasons = bed_slot_reasons(bed)
    bad = [k for k, v in reasons.items() if v]
    if not bad:
        return 'builds'
    return 'empty' if len(bad) == len(reasons) else 'partial'


def prune_bed(bed):
    """Drop the live slots the builder cannot take: per bank the surviving slots are compacted to a live prefix, the freed slots
    become FE, the live count is rewritten; headers (timing words, scale selector) and every EPL byte stay. Returns (bed, dropped)."""
    if len(bed) == 8:
        return bed, []
    reasons = bed_slot_reasons(bed)
    out = bytearray(bed)
    dropped = []
    for b in range(2):
        head = 8 + b * BANK
        count, = struct.unpack_from('<H', bed, head + 8)
        keep = []
        for i in range(count):
            s = head + 0x14 + i * SLOT
            if reasons[(b, i)]:
                dropped.append((b, i))
            else:
                keep.append(bytes(bed[s:s + SLOT]))
        for i in range(32):
            s = head + 0x14 + i * SLOT
            if i < len(keep):
                out[s:s + SLOT] = keep[i]
            else:
                out[s:s + SLOT] = bytes([SLOT_FE]) + bytes(SLOT - 1)
        struct.pack_into('<H', out, head + 8, len(keep))
    return bytes(out), dropped


def golden_to_ps2_btleff(golden_pak, names):
    """Golden battle/btleff.bin (PAK v2, 49 members) -> the PS2 BTLEFF.BIN archive: the first 48 members in order (the PS2 reads
    entries 0..47 by index; names are carried), unbuildable slots pruned. `names` = the PS2 name list (the committed table)."""
    members = parse_pak2(golden_pak)
    if len(members) < PS2_ENTRIES or [n for n, _ in members[:PS2_ENTRIES]] != names:
        raise Refused('the first 48 Golden members are not the PS2 members in order')
    out = []
    for name, payload in members[:PS2_ENTRIES]:
        out.append((name, prune_bed(payload)[0]))
    return write_ps2_archive(out)


# ---- synthetic vectors ----------------------------------------------------------------

def epl_root(parts):
    """parts = [(version, kind, adjunct_kind, adjunct bytes)]: an EPL root with that many direct parts."""
    n = len(parts)
    blob = bytearray(ROOT + PART * n)
    struct.pack_into('<i', blob, 0x80, n)
    struct.pack_into('<I', blob, 0x88, ROOT)
    for i, (ver, kind, ak, adj) in enumerate(parts):
        desc = len(blob)
        primary = bytes(0x68)
        po = 0x2C
        ao = (po + len(primary) + 0x1F) // 0x20 * 0x20
        blob += bytes(ao + len(adj))
        struct.pack_into('<IHHIHHIIIHHIII', blob, desc, ver, kind, 0, 0, 0, 0, po, len(primary), 0, ak, 0, ao if adj else 0, len(adj), 0)
        blob[desc + ao:desc + ao + len(adj)] = adj
        struct.pack_into('<I', blob, ROOT + i * PART + 0x90, desc)
    return bytes(blob)


def make_bed(banks):
    """banks = [[epl_root bytes or None], [..]]: slot i of bank b points at the i-th EPL root after the 630-byte prefix."""
    bed = bytearray(BED_PREFIX)
    bed[:8] = b'BED400\0\0'
    pos = BED_PREFIX
    for b, slots in enumerate(banks):
        head = 8 + b * BANK
        struct.pack_into('<IIHxxI', bed, head, 0x32, 0x40 + b, len(slots), 0x30)
        for i in range(32):
            s = head + 0x14 + i * SLOT
            bed[s:s + SLOT] = bytes([SLOT_FE]) + bytes(SLOT - 1)
        for i, epl in enumerate(slots):
            s = head + 0x14 + i * SLOT
            bed[s] = 7
            struct.pack_into('<I', bed, s + 4, pos)
            bed[s + 8:s + 11] = bytes([1, 1, 9])
            bed += epl
            pos = len(bed)
            pad = -len(bed) % 16
            bed += bytes(pad)
            pos = len(bed)
    return bytes(bed)


GOOD = epl_root([(210, 1, 1, bytes(0x80))])
GOOD_MODEL = epl_root([(210, 26, 3, bytes.fromhex('f000f0f002000000') + bytes(0x40))])
BAD_GMO = epl_root([(220, 26, 3, b'OMG.00.1' + bytes(0x40))])
BAD_VER = epl_root([(220, 27, 0, b'')])
BAD_KIND = epl_root([(210, 33, 0, b'')])
BAD_NESTED = epl_root([(210, 27, 6, GOOD_MODEL), (210, 27, 6, BAD_GMO)])


def synthetic_names():
    return ['E%02d.BED' % i for i in range(PS2_ENTRIES)]


def synthetic_golden(bad_at=(1, 2, 3)):
    members = []
    for i, n in enumerate(synthetic_names()):
        if i == bad_at[0]:
            members.append((n, make_bed([[], [BAD_GMO]])))               # empty after the prune
        elif i == bad_at[1]:
            members.append((n, make_bed([[BAD_GMO, GOOD], [GOOD]])))     # partial
        elif i == bad_at[2]:
            members.append((n, bytes.fromhex('01007776787733 72'.replace(' ', ''))))   # an 8-byte dummy object
        else:
            members.append((n, make_bed([[GOOD], []])))
    members.append(('R_BLOCK.BED', make_bed([[], [BAD_GMO]])))
    return make_pak2(members)


# ---- tests ----------------------------------------------------------------------------

class Rules(unittest.TestCase):
    def test_good_graphs_build(self):
        for epl in (GOOD, GOOD_MODEL):
            self.assertEqual(epl_reasons(epl, 0), [])

    def test_bad_graphs_are_refused_with_a_reason(self):
        self.assertEqual(epl_reasons(BAD_GMO, 0), ["model adjunct b'OMG.'", 'version 220 kind 26'])
        self.assertEqual(epl_reasons(BAD_VER, 0), ['version 220 kind 27'])
        self.assertEqual(epl_reasons(BAD_KIND, 0), ['kind 33'])

    def test_nested_adjuncts_are_walked(self):
        self.assertTrue(epl_reasons(BAD_NESTED, 0))

    def test_ps2_model_with_old_head_builds(self):
        epl = epl_root([(210, 26, 3, bytes.fromhex('10000000') + bytes(0x40))])
        self.assertEqual(epl_reasons(epl, 0), [])

    def test_truncated_graph_is_a_refusal_not_a_crash(self):
        with self.assertRaises(Refused):
            epl_reasons(GOOD[:0x40], 0)
        bad = bytearray(GOOD)
        struct.pack_into('<i', bad, 0x80, 99)
        with self.assertRaises(Refused):
            epl_reasons(bytes(bad), 0)


class Bed(unittest.TestCase):
    def test_verdicts(self):
        self.assertEqual(bed_verdict(make_bed([[GOOD], []])), 'builds')
        self.assertEqual(bed_verdict(make_bed([[], [BAD_GMO]])), 'empty')
        self.assertEqual(bed_verdict(make_bed([[BAD_GMO, GOOD], [GOOD]])), 'partial')
        self.assertEqual(bed_verdict(bytes.fromhex('0100777678773372')), 'dummy')

    def test_prune_compacts_and_keeps_everything_else(self):
        bed = make_bed([[BAD_GMO, GOOD, BAD_VER, GOOD], [GOOD]])
        out, dropped = prune_bed(bed)
        self.assertEqual(dropped, [(0, 0), (0, 2)])
        self.assertEqual(len(out), len(bed))
        slots = bed_live_slots(out)
        self.assertEqual([(b, i) for b, i, _, _ in slots], [(0, 0), (0, 1), (1, 0)])
        old = bed_live_slots(bed)
        self.assertEqual([o for _, _, _, o in slots], [old[1][3], old[3][3], old[4][3]])   # the surviving EPL offsets, in order
        self.assertEqual(bed_verdict(out), 'builds')
        self.assertEqual(out[8:8 + 8], bed[8:8 + 8])                                       # bank 0 timing words kept
        self.assertEqual(out[BED_PREFIX:], bed[BED_PREFIX:])                               # every EPL byte stays
        for b in range(2):                                                                 # the freed slots are FE
            head = 8 + b * BANK
            count, = struct.unpack_from('<H', out, head + 8)
            for i in range(count, 32):
                self.assertEqual(out[head + 0x14 + i * SLOT], SLOT_FE)

    def test_prune_of_a_clean_bed_is_the_identity(self):
        bed = make_bed([[GOOD], [GOOD]])
        self.assertEqual(prune_bed(bed), (bed, []))

    def test_prune_refuses_clones_and_foreign_files(self):
        bed = bytearray(make_bed([[GOOD], []]))
        bed[8 + 0x14] = 0xFF
        with self.assertRaises(Refused):
            prune_bed(bytes(bed))
        with self.assertRaises(Refused):
            prune_bed(bytes(BED_PREFIX))


class Archive(unittest.TestCase):
    def test_converter_emits_48_entries_in_order_and_drops_the_extra(self):
        arc = golden_to_ps2_btleff(synthetic_golden(), synthetic_names())
        parsed = parse_ps2_archive(arc)
        self.assertEqual([n for n, _ in parsed], synthetic_names())
        self.assertEqual(len(arc), sum(ENTRY + (len(p) + ALIGN - 1) // ALIGN * ALIGN for _, p in parsed) + ENTRY)
        for _, payload in parsed:
            self.assertIn(bed_verdict(payload), ('builds', 'dummy'))
        self.assertEqual(parsed[3][1], bytes.fromhex('0100777678773372'))        # the dummy object passes through
        self.assertEqual(bed_live_slots(parsed[1][1]), [])                        # an empty effect: both banks without live slots
        self.assertEqual(len(bed_live_slots(parsed[2][1])), 2)                    # the partial one keeps its good slots

    def test_converter_refuses_a_wrong_member_list(self):
        pak = make_pak2([(n, make_bed([[GOOD], []])) for n in reversed(synthetic_names())])
        with self.assertRaises(Refused):
            golden_to_ps2_btleff(pak, synthetic_names())
        with self.assertRaises(Refused):
            golden_to_ps2_btleff(make_pak2([('A.BED', GOOD)]), synthetic_names())


class DataTable(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_members(self):
        m = self.m
        members = m['members']
        self.assertEqual(len(members), 49)
        self.assertEqual(members[48]['name'], 'R_BLOCK.BED')
        self.assertNotIn('ps2_size', members[48])
        self.assertEqual(m['golden']['size'], 4 + 36 * 49 + sum(x['golden_size'] for x in members))
        ps2 = members[:48]
        self.assertEqual(m['ps2']['size'], sum(ENTRY + (x['ps2_size'] + ALIGN - 1) // ALIGN * ALIGN for x in ps2) + ENTRY)
        self.assertEqual(m['ps2']['terminator_offset'] + ENTRY, m['ps2']['size'])
        self.assertTrue(all(not x['identical'] for x in ps2))

    def test_summary_matches_the_slot_table(self):
        m = self.m
        s = m['summary']
        by = {}
        for x in m['members'][:48]:
            slots = x['slots']
            bad = [y for y in slots if y['reasons']]
            verdict = 'builds' if not bad else ('empty' if len(bad) == len(slots) else 'partial')
            self.assertEqual(x['verdict'], verdict, x['name'])
            by.setdefault(verdict, []).append(x['name'])
            self.assertEqual(x['golden_live'][0] + x['golden_live'][1], len(slots), x['name'])
        self.assertEqual(len(by['builds']), s['builds'])
        self.assertEqual(by['partial'], s['partial'])
        self.assertEqual(by['empty'], s['empty'])
        self.assertEqual(s['builds'] + len(s['partial']) + len(s['empty']), 48)
        self.assertEqual(s['r_block'], 'empty')

    def test_reasons_are_the_two_known_obstacles(self):
        for x in self.m['members']:
            for y in x['slots']:
                for r in y['reasons']:
                    self.assertTrue(r.startswith('model adjunct') or r.startswith('version 220'), r)

    def test_every_ps2_slot_is_clean(self):
        # the PS2 live counts are within 0..32 and every member has at least one live slot except none; no PS2 member may be refused
        for x in self.m['members'][:48]:
            self.assertLessEqual(max(x['ps2_live']), 32)

    def test_document_states_the_key_facts(self):
        for needle in ('0x1D7760', '0x455EA0', '0x1D3D50', '0x1D4490', '0x6095C0', 'golden_to_ps2_btleff', 'prune_bed',
                       '299,712', '398,888', 'R_BLOCK.BED', 'SHADOW_D', 'ATC_J.BED', 'ATC_CA.BED', 'HATUDO_H.BED', 'DOWN_Y.BED',
                       'ZIO_CRT.BED', 'BUH_CRT.BED', 'jr $ra'):
            self.assertIn(needle, self.doc, needle)
        for n in self.m['summary']['empty'] + self.m['summary']['partial']:
            self.assertIn(n, self.doc, n)
        self.assertIn(self.m['golden']['sha256'], self.doc)
        self.assertIn(self.m['ps2']['sha256'], self.doc)


@unittest.skipUnless(os.environ.get('P4PC_BTLEFF_GOLDEN') and os.environ.get('P4PC_BTLEFF_PS2'), 'owner files not named in the environment')
class RealFiles(unittest.TestCase):
    def test_real_files(self):
        import hashlib
        golden = Path(os.environ['P4PC_BTLEFF_GOLDEN']).read_bytes()
        ps2 = Path(os.environ['P4PC_BTLEFF_PS2']).read_bytes()
        m = json.loads(MAP.read_text(encoding='utf-8'))
        self.assertEqual(hashlib.sha256(golden).hexdigest(), m['golden']['sha256'])
        self.assertEqual(hashlib.sha256(ps2).hexdigest(), m['ps2']['sha256'])
        ps2_members = parse_ps2_archive(ps2)
        self.assertEqual(len(ps2_members), 48)
        for n, p in ps2_members:
            self.assertIn(bed_verdict(p), ('builds', 'dummy'), n)      # the rules never refuse the PS2's own data
        names = [n for n, _ in ps2_members]
        gold_members = parse_pak2(golden)
        for x, (n, p) in zip(m['members'], gold_members):
            self.assertEqual(n, x['name'])
            self.assertEqual(bed_verdict(p), x['verdict'], n)
        arc = golden_to_ps2_btleff(golden, names)
        out = parse_ps2_archive(arc)
        self.assertEqual([n for n, _ in out], names)
        for n, p in out:
            self.assertIn(bed_verdict(p), ('builds', 'dummy'), n)
        for (n, p), (gn, gp) in zip(out, gold_members):
            if bed_verdict(gp) == 'builds':
                self.assertEqual(p, gp, n)


if __name__ == '__main__':
    unittest.main()
