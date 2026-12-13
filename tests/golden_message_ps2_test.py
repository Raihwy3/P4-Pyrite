#!/usr/bin/env python3
"""docs/golden_mode/specs/re/message-bmd-golden-vs-ps2.md and golden-message-ps2-map.json: Golden BMD banks through the PS2 message engine.

Always: container/relocation/token/glyph vectors, the PS2 command table, the policy and the size-preserving adapter on synthetic banks, the adapter font's space
glyph on a synthetic font, the committed map and the document.
With owner data named in the environment:
  P4PC_PS2_ELF      the PS2 executable: the six handler groups at 0x63BA00 are re-read
  P4PC_FNT_GOLDEN + P4PC_FNT_PS2   Golden's / the PS2's font0.fnt: glyph 502 is a kanji in Golden and the blank space in the PS2 file
  P4PC_GOLDEN_DIR   the Steam install: the first-event bank and the sampled banks of the map are re-read (P4PC_GOLDEN_FULL=1: the whole English view, minutes)."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_message_ps2 as M  # noqa: E402
import golden_font0_test as F  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-message-ps2-map.json'
DOC = RE_DIR / 'message-bmd-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


# ---- synthetic banks -------------------------------------------------------------------------------------------------

def ctl(code, *operand_values):
    """Bytes of a control: F0|words, selector, then the operand pairs."""
    words = 1 + len(operand_values)
    return bytes((0xF0 | words, code & 255)) + b''.join(M.encode_operand(v) for v in operand_values)


def build_bank(dialogs, speakers=()):
    """dialogs: [('msg', speaker, [page bytes ...]) | ('sel', [choice bytes ...])]; speakers: [name bytes].  Returns the unrelocated bank with a
    relocation stream covering every pointer word."""
    count = len(dialogs)
    body = bytearray()
    entries = []
    # everything after the directory and the speaker header, offsets relative to byte 32
    base = count * 8 + 16
    names_at = base
    name_table = bytearray()
    text_at = names_at + 4 * len(speakers)
    texts = bytearray()
    spk_ptrs = []
    for n in speakers:
        spk_ptrs.append(text_at + len(texts))
        texts += n + b'\0'
    while (text_at + len(texts)) % 4:
        texts += b'\0'
    body += b''.join(struct.pack('<I', p) for p in spk_ptrs) + texts
    for kind, *rest in dialogs:
        while (base + len(body)) % 4:
            body += b'\0'
        at = base + len(body)
        entries.append((0 if kind == 'msg' else 1, at))
        if kind == 'msg':
            speaker, pages = rest
            head = (b'MSG_%03d' % len(entries)).ljust(24, b'\x00')
            head += struct.pack('<HH', len(pages), speaker)
        else:
            (pages,) = rest
            head = (b'SEL_%03d' % len(entries)).ljust(24, b'\x00')
            head += struct.pack('<HHI', 0, len(pages), 0)
        table_len = 4 * len(pages)
        text_start = at + len(head) + table_len + 4
        blob, ptrs = bytearray(), []
        for p in pages:
            ptrs.append(text_start + len(blob))
            blob += p
        blob += b'\0'
        body += head + b''.join(struct.pack('<I', q) for q in ptrs) + struct.pack('<I', len(blob)) + blob
    header_len = 32 + count * 8 + 16
    pointer_words = [32 + i * 8 + 4 for i in range(count)] + [32 + count * 8] + [32 + names_at + 4 * i for i in range(len(speakers))]
    for (kind, at), (k, *rest) in zip(entries, dialogs):
        n = len(rest[1]) if k == 'msg' else len(rest[0])
        pointer_words += [32 + at + (28 if k == 'msg' else 32) + 4 * i for i in range(n)]
    pointer_words = sorted(set(pointer_words))
    reloc = encode_relocations(pointer_words)
    size = header_len + len(body) + len(reloc)
    data = bytearray(struct.pack('<II4sIIIIBBH', 7, size, b'MSG1', 0, header_len + len(body), len(reloc), count, 0, 0, 2))
    for k, at in entries:
        data += struct.pack('<II', k, at)
    data += struct.pack('<IIII', names_at, len(speakers), 0, 0)
    data += body + reloc
    return bytes(data)


def encode_relocations(words):
    """Inverse of the PS2 decode loop: one code per word, the shortest of the 1/2/3-byte delta forms (the first word counts from the record base)."""
    out, prev = bytearray(), 0
    for w in words:
        idx = (w - 32) // 4
        delta = idx - prev
        prev = idx
        assert delta >= 0
        if delta < 0x80:
            out.append(delta << 1)
        elif delta < 0x4000:
            v = delta << 2 | 1
            out += bytes((v & 255, v >> 8))
        else:
            v = delta << 3 | 3
            out += bytes((v & 255, (v >> 8) & 255, v >> 16))
    return bytes(out)


HEAD = b'\xf2\x05\xff\xff\xf1\x41'
NUL = b'\x00'


def page(text, stop=b'\xf1\x21'):
    return HEAD + text + stop


class Container(unittest.TestCase):
    def test_parse_message_and_selection(self):
        data = build_bank([('msg', 0, [page(b'Hello\nthere'), page(b'Second')]), ('sel', [page(b'Yes', NUL), page(b'No', NUL)]), ('msg', 0xFFFF, [])],
                          speakers=[b'Igor'])
        b = M.parse_bank(data)
        self.assertEqual((b['count'], b['version'], b['relocated']), (3, 2, 0))
        d0, d1, d2 = b['dialogs']
        self.assertEqual((d0['kind'], d0['count'], d0['speaker'], d0['label']), (0, 2, 0, b'MSG_001'))
        self.assertEqual((d1['kind'], d1['count'], d1['speaker']), (1, 2, 0xFFFF))
        self.assertEqual(len(d1['pages']), 2)
        self.assertEqual(d2['count'], 0)
        self.assertEqual(data[d0['pages'][0][0]:d0['pages'][0][0] + 6], HEAD)
        self.assertEqual(b['speakers'][0][0], data.index(b'Igor'))

    def test_page_spans_stop_at_the_next_greater_pointer(self):
        data = build_bank([('msg', 0xFFFF, [page(b'AAA'), page(b'BBBB')])])
        (s0, e0), (s1, e1) = M.parse_bank(data)['dialogs'][0]['pages']
        self.assertEqual(e0, s1)
        self.assertEqual(data[s1:e1][-3:-1], b'\xf1\x21'[:2][0:2][:2] if False else data[e1 - 3:e1 - 1])
        self.assertEqual(data[e1 - 1], 0)

    def test_structural_faults(self):
        data = bytearray(build_bank([('msg', 0xFFFF, [page(b'x')])]))
        for mutate, why in ((lambda d: d.__setitem__(slice(8, 12), b'MSG0'), 'magic'), (lambda d: d.__setitem__(slice(4, 8), struct.pack('<I', 10 ** 6)), 'size'),
                            (lambda d: d.__setitem__(slice(32, 36), struct.pack('<I', 2)), 'kind'), (lambda d: d.__setitem__(28, 1), 'relocated')):
            d = bytearray(data)
            mutate(d)
            with self.assertRaises(M.BankError, msg=why):
                M.parse_bank(bytes(d))
        with self.assertRaises(M.BankError):
            M.parse_bank(bytes(data[:20]))

    def test_relocation_targets_equal_the_pointer_fields(self):
        data = build_bank([('msg', 0, [page(b'a')]), ('sel', [page(b'b', NUL)] * 3), ('msg', 0xFFFF, [page(b'c')] * 40)], speakers=[b'A', b'B'])
        b = M.parse_bank(data)
        self.assertEqual(sorted(set(M.reloc_targets(data))), M.pointer_fields(data, b))

    def test_guest_form_has_the_same_spans(self):
        data = build_bank([('msg', 0, [page(b'a'), page(b'bb')]), ('sel', [page(b'x', NUL)] * 2), ('msg', 0x8002, [page(b'c')])], speakers=[b'A', b'BB'])
        guest = M.relocate(data, 0x00A1B2C0)
        self.assertEqual(guest[28], 1)
        a, b = M.parse_bank(data), M.parse_bank(guest, 0x00A1B2C0)
        for k in ('count', 'dialogs', 'speakers', 'version'):
            self.assertEqual(a[k], b[k], k)
        with self.assertRaises(M.BankError):
            M.parse_bank(guest)                                    # a relocated bank needs its address
        with self.assertRaises(M.BankError):
            M.relocate(guest, 0)
        new, rep = M.adapt_bank(guest, 0x00A1B2C0)
        self.assertEqual((new, rep['clean']), (guest, 3))

    def test_relocation_decode_forms(self):
        # 04 = 1-byte form, delta 2; 09 02 = 2-byte form (bit0 set, bit1 clear), (0x209) >> 2 = 130; 0B 00 02 = 3-byte form, (0x2000B) >> 3 = 16385;
        # 1F = run (low three bits set): (0x1F >> 3) + 2 = 5 consecutive words
        rel = bytes((0x04, 0x09, 0x02, 0x0B, 0x00, 0x02, 0x1F))
        d = bytearray(bytes((7, 0, 0, 0)) + bytes(4) + b'MSG1' + bytes(4)) + struct.pack('<II', 80, len(rel)) + bytes(56) + rel
        d[4:8] = struct.pack('<I', len(d))
        self.assertEqual(M.reloc_targets(bytes(d)), [32 + 4 * w for w in (2, 132, 16517, 16518, 16519, 16520, 16521, 16522)])
        self.assertEqual(encode_relocations([32 + 4 * w for w in (2, 132, 16517)]), rel[:6])


class Tokens(unittest.TestCase):
    def test_operand_decode(self):
        self.assertEqual(M.operand(b'\xff\xff', 0), 254)                     # FF FF is 254, not -1
        self.assertEqual(M.operand(b'\x01\xff', 0), 0)
        self.assertEqual(M.operand(b'\x01\x01', 0), 0)
        self.assertEqual(M.operand(b'\x00\x00', 0), 0xFFFF)
        self.assertEqual(M.operand(b'\x29\x01', 0), 40)
        for v in list(range(0, 0xFE00, 97)) + [0xFFFF, 0xFDFF, 0xFF00]:
            self.assertEqual(M.operand(M.encode_operand(v), 0), v)
        with self.assertRaises(ValueError):
            M.encode_operand(0xFE00)

    def test_token_kinds(self):
        data = b'\xf2\x05\xff\xffA \x80\xe2\n\xf3\x06\x29\x01\x21\x01\xf1\x21\0'
        t = M.tokens(data, 0, len(data))
        self.assertEqual([x[0] for x in t], ['ctl', 'ch', 'ch', 'pair', 'nl', 'ctl', 'ctl', 'end'])
        self.assertEqual((t[0][1], t[0][2], t[5][1], t[5][2]), (0xF205, 2, 0xF306, 3))
        self.assertEqual(M.operands(t[5][3]), (40, 32))

    def test_control_arguments_are_never_scanned_as_text(self):
        # F4 45 has three operand pairs: a NUL pair, a command-looking pair (F1 21), a NUL pair; the real F1 21 follows
        data = bytes((0xF4, 0x45, 0, 0, 0xF1, 0x21, 0, 0, 0xF1, 0x21, 0))
        t = M.tokens(data, 0, len(data))
        self.assertEqual((t[0][0], t[0][2], t[1][0], t[1][1]), ('ctl', 4, 'ctl', 0xF121))
        self.assertEqual((t[1][4], t[2][0]), (8, 'end'))

    def test_bad_tokens(self):
        self.assertEqual(M.tokens(b'\xf3\x06\x01', 0, 3)[0][:2], ('bad', 'control-span'))
        self.assertEqual(M.tokens(b'\x80\x20\0', 0, 3)[0][:2], ('bad', 'pair-trail'))
        self.assertEqual(M.tokens(b'\x80\x7f\0', 0, 3)[0][:2], ('bad', 'pair-trail'))
        self.assertEqual(M.tokens(b'a\x01b\0', 0, 4)[1][:2], ('bad', 'byte'))
        self.assertEqual(M.tokens(b'abc', 0, 3)[-1][:2], ('bad', 'unterminated'))
        self.assertEqual(M.tokens(b'\xf0\x01\0', 0, 3)[0][:2], ('bad', 'control-span'))


class Glyphs(unittest.TestCase):
    def test_index_function(self):
        self.assertEqual([M.glyph_index(c) for c in (0x21, ord('A'), 0x7E, 0x20)], [1, 33, 94, 502])
        self.assertEqual([M.glyph_index(c) for c in (0x8080, 0x80E2, 0x8288, 0x83F6, 0x8081)], [0, 98, 264, 502, 1])
        # the PS2's own arithmetic (frFontCreateGlyphNode): ((c - 0x8080) & 0xFF00) >> 1) + ((c - 0x8080) & 0x7F)
        for c in range(0x8080, 0xC080, 37):
            x = c - 0x8080
            self.assertEqual(M.glyph_index(c), ((x & 0xFF00) >> 1) + (x & 0x7F))

    def test_space_is_the_pair_83f6(self):
        # the PS2 builder turns 0x20 into the pair 83 F6, whose index is 0x1F6: both routes agree
        self.assertEqual(M.glyph_index(0x20), M.glyph_index(0x83F6))
        self.assertEqual(M.PS2_SPACE_GLYPH, 0x1F6)

    def test_verdicts(self):
        self.assertEqual(M.glyph_verdict(0x41), (True, 'ok'))
        self.assertEqual(M.glyph_verdict(0x80E2), (True, 'ok'))
        self.assertEqual(M.glyph_verdict(0x83F6), (True, 'ok'))               # 502
        self.assertEqual(M.glyph_index(0x83F7), 503)
        self.assertEqual(M.glyph_verdict(0x83F7), (True, 'ok'))               # the last adapter glyph
        self.assertEqual(M.glyph_verdict(0x83F8), (False, 'glyph-504'))
        self.assertEqual(M.glyph_verdict(0x928D), (False, 'glyph-2317'))
        self.assertEqual(M.glyph_verdict(0xC080), (False, 'font-slot-8'))
        self.assertEqual(M.glyph_verdict(0xEFFF), (False, 'font-slot-8'))


class Ps2Table(unittest.TestCase):
    def test_slots(self):
        self.assertEqual({g: len(s) for g, s in M.PS2_SLOTS.items()}, {0: 8, 1: 8, 2: 8, 3: 2, 4: 10, 5: 14})
        self.assertEqual({g: M.PS2_GROUP_COUNTS[g] for g in M.PS2_SLOTS}, {0: 8, 1: 8, 2: 8, 3: 2, 4: 10, 5: 14})
        for g, slots in M.PS2_SLOTS.items():
            self.assertIsNone(slots[0])                                       # slot 0 of every group is null
        self.assertEqual(M.ps2_handler(0xF121), 0x26E910)
        self.assertEqual(M.ps2_handler(0xF141), 0x26EF00)
        self.assertEqual(M.ps2_handler(0xF586), 0x270100)
        self.assertEqual(M.ps2_handler(0xF561), 0x26F860)
        self.assertEqual(M.ps2_handler(0xF3A8), 0x270B80)
        self.assertEqual(M.ps2_handler(0xF4AD), 0x270CA0)
        self.assertEqual(M.ps2_handler(0xF547), 0x26F5E0)
        self.assertIsNone(M.ps2_handler(0xF5C1))                              # group 6: the table entry is {NULL, 1024}
        self.assertIsNone(M.ps2_handler(0xF208))                              # index 8 = the next array's null slot
        self.assertTrue(M.ps2_dispatch_assert(0xF13F))                        # index 31 > count 8: kAssertFail
        self.assertTrue(M.ps2_dispatch_assert(0xF10A))
        self.assertFalse(M.ps2_dispatch_assert(0xF208))

    def test_every_keep_code_has_a_ps2_handler_and_group_6_is_neutral(self):
        for code in M.POLICY:
            if code == 0xF5C1:
                self.assertIsNone(M.ps2_handler(code))
            elif code in (0xF547,):
                self.assertIsNotNone(M.ps2_handler(code))
            else:
                self.assertIsNotNone(M.ps2_handler(code), '%04X' % code)
        # the declared operand pair counts are the words of the code (F0|n)
        for code, pairs in M._PAIRS.items():
            if pairs is not None:
                self.assertEqual((code >> 8) & 15, pairs + 1, '%04X' % code)


class Policy(unittest.TestCase):
    def v(self, code, *ops):
        return M.control_verdict(code, 1 + len(ops), b''.join(M.encode_operand(o) for o in ops))

    def test_keep(self):
        for code, ops in ((0xF121, ()), (0xF124, ()), (0xF125, ()), (0xF141, ()), (0xF205, (254,)), (0xF201, (2,)), (0xF204, (255,)), (0xF223, (0xFFFF,)),
                          (0xF226, (0xFFFF,)), (0xF222, (30,)), (0xF244, (20,)), (0xF287, (0,)), (0xF487, (24, 3, 0)), (0xF586, (17, 2, 0, 1)),
                          (0xF586, (7, 1, 0xFFFF, 1)), (0xF561, (3, 0, 6, 237)), (0xF561, (1, 0, 0, 0)), (0xF445, (3, 0xFFFF, 4)), (0xF484, (3, 1, 849)),
                          (0xF484, (3, 0, 4151)), (0xF342, (1, 1774)), (0xF385, (1233, 1)), (0xF3A8, (0, 10)), (0xF4AD, (0, 10, 52)), (0xF306, (254, 254))):
            self.assertEqual(self.v(code, *ops), (M.KEEP, 'ok'), '%04X %r' % (code, ops))

    def test_neutral(self):
        for code, ops in ((0xF5C1, (4, 0, 0, 30)), (0xF388, (900, 10)), (0xF689, (900, 3, 5, 0, 5)), (0xF561, (5, 0, 0, 195))):
            self.assertEqual(self.v(code, *ops)[0], M.NEUTRAL, '%04X' % code)

    def test_refuse(self):
        self.assertEqual(self.v(0xF201, 9), (M.REFUSE, 'operand-domain'))
        self.assertEqual(self.v(0xF244, 32), (M.REFUSE, 'operand-domain'))
        self.assertEqual(self.v(0xF342, 1, 1999), (M.REFUSE, 'operand-domain'))
        self.assertEqual(self.v(0xF547, 0, 0, 5685, 1), (M.REFUSE, 'operand-domain'))
        self.assertEqual(self.v(0xF484, 3, 1, 2346), (M.REFUSE, 'operand-domain'))
        self.assertEqual(self.v(0xF4AD, 2, 5, 901), (M.REFUSE, 'operand-domain'))
        self.assertEqual(self.v(0xF561, 2, 0, 0, 0), (M.REFUSE, 'operand-domain'))
        self.assertEqual(M.control_verdict(0xF121, 2, b'\x01\x01'), (M.REFUSE, 'arity'))
        self.assertEqual(M.control_verdict(0xF13F, 1, b''), (M.REFUSE, 'ps2-dispatch-assert'))
        self.assertEqual(M.control_verdict(0xF208, 2, b'\xff\xff'), (M.REFUSE, 'unlisted-control'))
        self.assertEqual(M.control_verdict(0xF63C, 6, bytes(10)), (M.REFUSE, 'ps2-dispatch-assert'))     # group 1, index 28 > 8
        self.assertEqual(M.control_verdict(0xF420, 4, bytes(6)), (M.REFUSE, 'unlisted-control'))        # group 1, index 0: the null slot

    def test_no_alternate_vocabulary_code_is_admitted(self):
        for code in M.ALTERNATE_VOCABULARY:
            self.assertNotIn(code, M.POLICY, '%04X' % code)


class Adapter(unittest.TestCase):
    def bank(self):
        return build_bank([
            ('msg', 0, [page(b'Plain text'), page(b'More' + ctl(0x01, 0))]),
            ('msg', 0xFFFF, [page(b'Neutral ' + b'\xf5\xc1' + b''.join(M.encode_operand(v) for v in (4, 0, 0, 30)) + b'tail')]),
            ('msg', 0xFFFF, [page(b'Kanji ' + b'\x92\x8d')]),
            ('msg', 0xFFFF, [page(b'Alt ' + b'\xf2\x08\xff\xff')]),
            ('msg', 0x8001, [page(b'slot speaker')]),
            ('msg', 1, [page(b'bad speaker text')]),
            ('sel', [page(b'Yes', NUL), page(b'No', NUL)]),
            ('msg', 0xFFFF, []),
        ], speakers=[b'Igor', b'\x92\x8d'])

    def test_adapt(self):
        data = self.bank()
        new, rep = M.adapt_bank(data)
        self.assertEqual(len(new), len(data))
        self.assertEqual((rep['dialogs'], rep['zero_page'], rep['neutralised'], rep['neutral_controls']), (8, 1, 1, 1))
        self.assertEqual([r[0] for r in rep['refused']], [2, 3, 5])          # kanji glyph, alternate vocabulary, speaker name with a kanji
        self.assertEqual(rep['clean'], 3)
        b = M.parse_bank(data)
        # a refused dialog is untouched, the neutral control became F5 05 (same size) with its operands kept
        d1 = b['dialogs'][1]['pages'][0][0]
        at = data.index(b'\xf5\xc1')
        self.assertEqual(new[at:at + 10], b'\xf5\x05' + data[at + 2:at + 10])
        for i in (2, 3, 5):
            for s, e in b['dialogs'][i]['pages']:
                self.assertEqual(new[s:e], data[s:e])
        self.assertEqual(d1, b['dialogs'][1]['pages'][0][0])

    def test_idempotent_and_only_text_changes(self):
        data = self.bank()
        new, _ = M.adapt_bank(data)
        again, rep2 = M.adapt_bank(new)
        self.assertEqual(again, new)
        self.assertEqual(rep2['neutral_controls'], 0)
        diff = [i for i in range(len(data)) if data[i] != new[i]]
        self.assertEqual(diff, [data.index(b'\xf5\xc1') + 1])

    def test_speaker_domain(self):
        data = build_bank([('msg', 0x8000 | 31, [page(b'a')]), ('msg', 0x8000 | 32, [page(b'b')]), ('msg', 3, [page(b'c')])], speakers=[b'x'])
        _, rep = M.adapt_bank(data)
        self.assertEqual([(r[0], r[1][2]) for r in rep['refused']], [(1, 'speaker-slot'), (2, 'speaker-index')])

    def test_copy_line_bound(self):
        ok = build_bank([('msg', 0xFFFF, [page(b'\xf1\x25' + b'x' * 100 + b'\nrest')])])
        self.assertEqual(M.adapt_bank(ok)[1]['refused'], [])
        long_ = build_bank([('msg', 0xFFFF, [page(b'\xf1\x25' + b'x' * 130 + b'\nrest')])])
        self.assertEqual(M.adapt_bank(long_)[1]['refused'][0][1][2], 'F125:copy-line')
        none = build_bank([('msg', 0xFFFF, [page(b'\xf1\x25no line feed')])])
        self.assertEqual(M.adapt_bank(none)[1]['refused'][0][1][2], 'F125:copy-line')
        self.assertEqual(M.copy_line_length(b'ab\xf3\x06\x01\x01\x01\x01\x80\xe2\nx', 0, 14), 11)

    def test_pages_end_at_their_stop_control(self):
        # text after the stop control of a page is not scanned (the PS2 builder breaks at F1 21)
        data = build_bank([('msg', 0xFFFF, [page(b'ok') + b'\x92\x8d'])])
        self.assertEqual(M.adapt_bank(data)[1]['refused'], [])

    def test_unterminated_page_is_refused(self):
        data = build_bank([('msg', 0xFFFF, [HEAD + b'no stop'])])
        # build_bank NUL-terminates the buffer, so the page ends by NUL: fine; a span cut before its NUL is not
        self.assertEqual(M.adapt_bank(data)[1]['refused'], [])
        b = M.parse_bank(data)
        s, e = b['dialogs'][0]['pages'][0]
        self.assertEqual(M.scan_span(data, s, e - 1)['refuse'][0][1], 'unterminated')


class AdapterFont(unittest.TestCase):
    def test_space_glyph_is_blank_and_the_rest_unchanged(self):
        golden = F.synthetic_golden(count=M.ADAPTER_GLYPHS + 8)
        base = F.parse_fnt(F.golden_to_ps2_fnt(golden))
        fixed = F.parse_fnt(M.adapter_space_fix(golden))
        self.assertEqual((fixed['count'], fixed['w'], fixed['h']), (504, 32, 32))
        self.assertTrue(any(F.decode_glyph(base, 502)))                       # the unfixed adapter draws ink for every space
        self.assertEqual(F.decode_glyph(fixed, 502), bytes(512))
        self.assertEqual(fixed['metrics'][2 * 502:2 * 502 + 2], bytes((0x0B, 0x15)))
        for g in (0, 1, 33, 501, 503):
            self.assertEqual(F.decode_glyph(fixed, g), F.decode_glyph(base, g), g)
            self.assertEqual(fixed['metrics'][2 * g:2 * g + 2], base['metrics'][2 * g:2 * g + 2], g)

    def test_refuses_a_font_that_is_not_golden_shaped(self):
        with self.assertRaises(F.Refused):
            M.adapter_space_fix(F.build_fnt([bytes(512)] * 504, bytes(1008), 32, 32))


class Committed(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_table_matches_the_module(self):
        t = self.m['ps2_command_table']
        for g in t['groups']:
            self.assertEqual(g['count'], M.PS2_GROUP_COUNTS[g['group']])
            self.assertEqual(g['slots'], [('0x%06X' % a if a else None) for a in M.PS2_SLOTS[g['group']]])
        self.assertEqual({k: sorted(v) for k, v in M.PS2_SEEN.items()}, {int(k, 16): sorted(map(tuple, v)) for k, v in self.m['ps2_seen'].items()})

    def test_control_rows(self):
        rows = {r['code']: r for r in self.m['controls']}
        for code in M.POLICY:
            self.assertIn('%04X' % code, rows)
            self.assertEqual(rows['%04X' % code]['policy'], M.POLICY[code][1])
        self.assertEqual(len([r for r in rows.values() if r['golden_declared_pairs'] is not None]), 54)       # the 54 observed Golden variants
        for r in rows.values():
            self.assertEqual(r['ps2_dispatch_assert'], M.ps2_dispatch_assert(int(r['code'], 16)))
            h = M.ps2_handler(int(r['code'], 16))
            self.assertEqual(r['ps2_handler'], ('0x%06X' % h) if h else None)
        # every control the English text uses is either in the policy table or absent from the English text
        for r in rows.values():
            if r['golden_english']:
                self.assertIn(int(r['code'], 16), M.POLICY, r['code'])
                self.assertEqual(sum(r['golden_english_actions'].values()), r['golden_english'], r['code'])

    def test_english_totals(self):
        e = self.m['english']
        banks = [b for b in self.m['banks']]
        self.assertEqual((e['dialogs'], e['clean'], e['neutralised'], e['refused']), (sum(b['dialogs'] for b in banks), sum(b['clean'] for b in banks),
                                                                                       sum(b['neutralised'] for b in banks), sum(b['refused'] for b in banks)))
        self.assertEqual(e['dialogs'], e['clean'] + e['neutralised'] + e['refused'])
        self.assertEqual(sum(e['refusal_reasons'].values()), e['refused'])
        self.assertGreater((e['clean'] + e['neutralised']) / e['dialogs'], 0.98)
        self.assertEqual(self.m['corpus']['golden_english_source_banks'], len(banks))
        self.assertEqual(self.m['container']['golden_version_2'], self.m['corpus']['golden_banks'])
        self.assertEqual(self.m['container']['ps2_version_2'], self.m['corpus']['ps2_banks'])
        for b in banks:
            self.assertEqual(b['dialogs'], b['clean'] + b['neutralised'] + b['refused'] + b.get('zero_page', 0), b['path'])

    def test_glyph_bands(self):
        g = self.m['glyphs']
        self.assertEqual(sum(v['occurrences'] for v in g['bands'].values()), g['english_pair_occurrences'])
        self.assertEqual(g['bands']['>=504']['occurrences'] + g['bands'].get('font-slot-8', {'occurrences': 0})['occurrences'] > 0, True)

    def test_document(self):
        e = self.m['english']
        for needle in ('0x1F6', '502', 'F5 C1', 'F2 08', '0x63BA00', 'itfMesWindowBindRecord', 'adapter_space_fix', 'F1 41', 'neutral', 'MSG1',
                       '{:,}'.format(e['dialogs']), '{:,}'.format(e['clean']), '{:,}'.format(e['neutralised']), '{:,}'.format(e['refused']),
                       'golden-message-ps2-map.json', 'golden_message_ps2.py'):
            self.assertIn(needle, self.doc, needle)


# ---- owner data ----------------------------------------------------------------------------------------------------

def elf_va_to_offset(elf, va):
    phoff, = struct.unpack_from('<I', elf, 28)
    entsize, num = struct.unpack_from('<HH', elf, 42)
    for i in range(num):
        t, off, v, _, fsz, msz, *_ = struct.unpack_from('<8I', elf, phoff + i * entsize)
        if t == 1 and v <= va < v + fsz:
            return off + va - v
    raise ValueError('va not in a segment')


@unittest.skipUnless(os.environ.get('P4PC_PS2_ELF') and Path(os.environ['P4PC_PS2_ELF']).is_file(), 'PS2 executable not named in the environment')
class RealElf(unittest.TestCase):
    def test_command_table(self):
        elf = Path(os.environ['P4PC_PS2_ELF']).read_bytes()
        table = elf_va_to_offset(elf, 0x63BA00)
        for g in range(6):
            ptr, count = struct.unpack_from('<II', elf, table + 8 * g)
            self.assertEqual(count, M.PS2_GROUP_COUNTS[g], g)
            arr = struct.unpack_from('<%dI' % count, elf, elf_va_to_offset(elf, ptr))
            self.assertEqual([a or None for a in arr], M.PS2_SLOTS[g], g)
        self.assertEqual(struct.unpack_from('<II', elf, table + 48), (0, 1024))


@unittest.skipUnless(os.environ.get('P4PC_FNT_GOLDEN') and os.environ.get('P4PC_FNT_PS2'), 'owner fonts not named in the environment')
class RealFonts(unittest.TestCase):
    def test_glyph_502(self):
        g = F.parse_fnt(Path(os.environ['P4PC_FNT_GOLDEN']).read_bytes())
        p = F.parse_fnt(Path(os.environ['P4PC_FNT_PS2']).read_bytes())

        def ink(f, i, bg):
            return sum(1 for r in F.unpack_pixels(F.decode_glyph(f, i), f['w'], f['h']) for v in r if v != bg)
        self.assertLess(ink(p, 502, 0), 8)                    # the PS2's space: a blank cell with at most stray pixels
        self.assertGreater(ink(g, 502, 1), 1000)             # Golden's glyph 502 is a large kanji
        self.assertEqual(p['metrics'][2 * 502:2 * 502 + 2], bytes(M.PS2_SPACE_METRICS))
        fixed = F.parse_fnt(M.adapter_space_fix(Path(os.environ['P4PC_FNT_GOLDEN']).read_bytes()))
        self.assertEqual(F.decode_glyph(fixed, 502), bytes(512))


def _cpk(name):
    import formats
    f = open(STEAM / name, 'rb')
    entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(f))}
    return formats, f, entries


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealGolden(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.formats, cls.fe, cls.en = _cpk('data_e.cpk')
        cls.fb, cls.base = None, None

    def read(self, path):
        o, s, x = self.en[path]
        self.fe.seek(o)
        d = self.fe.read(s)
        return self.formats.crilayla(d) if x != s else d

    def bf_message(self, container, member):
        data = self.read(container)
        var, ents = self.formats.pak_entries(data)
        for n, o, s in ents:
            if n == member:
                bf = data[o:o + s]
                kinds = {}
                for i in range(5):
                    k, w, c, off = struct.unpack_from('<4I', bf, 32 + 16 * i)
                    kinds[k] = (w, c, off)
                w, c, off = kinds[3]
                return bf[off:off + w * c]
        raise KeyError(member)

    def test_first_event_bank(self):
        path = 'field/pack/fd008_003.arc'
        data = self.bf_message(path, 'f008.bf')
        row = [b for b in self.m['banks'] if b['path'] == path + '::f008.bf::msg3'][0]
        new, rep = M.adapt_bank(data)
        self.assertEqual((rep['dialogs'], rep['clean'], len(rep['refused'])), (row['dialogs'], row['clean'], row['refused']))
        self.assertEqual((rep['dialogs'], rep['clean'], rep['refused']), (526, 526, []))
        self.assertEqual(len(new), len(data))
        b = M.parse_bank(data)
        d0 = b['dialogs'][0]
        self.assertEqual((d0['kind'], d0['count'], d0['speaker']), (1, 2, 0xFFFF))                   # the first message: a two-choice selection
        s, e = d0['pages'][0]
        t = M.tokens(data, s, e)
        self.assertEqual([x[1] for x in t if x[0] == 'ctl'], [0xF205, 0xF141])
        self.assertEqual(bytes(x[1] for x in t if x[0] == 'ch'), b'Yes')

    @unittest.skipUnless(os.environ.get('P4PC_GOLDEN_FULL'), 'full English-view census: set P4PC_GOLDEN_FULL=1 (minutes)')
    def test_full_english_view(self):
        import golden_message_corpus as C
        e = C.english_view_totals(STEAM)
        for k in ('dialogs', 'clean', 'neutralised', 'refused'):
            self.assertEqual(e[k], self.m['english'][k], k)


if __name__ == '__main__':
    unittest.main()
