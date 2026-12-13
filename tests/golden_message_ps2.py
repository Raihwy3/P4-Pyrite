#!/usr/bin/env python3
"""Reference model: Golden MSG1 banks (BMD) fed to the PS2 message engine (stage A, M9 admission route).

docs/golden_mode/specs/re/message-bmd-golden-vs-ps2.md and golden-message-ps2-map.json explain every rule below.
Pure bytes; no game data in this file.  Four parts:

* the MSG1 container (identical on both games), the PS2 relocation stream and bounded page/speaker spans;
* the text-token grammar and the glyph index function (identical on both games: `J(c)`), the PS2 adapter font's 504-glyph limit;
* the PS2 command table (`D_0063BA00`, six groups) and the per-control stage-A policy for the controls Golden's text uses;
* `adapt_bank`: a size-preserving, idempotent in-place rewrite that neutralises the controls the PS2 engine must not run and
  reports every dialog the PS2 engine cannot show honestly (`refused`), so the consumer can refuse it by exact name.
"""
import struct

BANK_HEADER = 32
ADAPTER_GLYPHS = 504            # glyphs of the PS2-shaped adapter font (golden_to_ps2_fnt): the PS2 file's own count
PS2_SPACE_GLYPH = 0x1F6         # frFontCreateGlyphNode: ASCII 0x20 draws glyph index 0x1F6 (502), not index 0
PS2_SLOT_LIMIT = 0x20           # itfMesObject string/number slots (D_008815B0 has 32 words)
GLYPH_FALLBACK = 0x147          # frFontCreateGlyphNode: an index >= the font's glyph count falls back to 0x147
PS2_SPACE_METRICS = (0x0B, 0x15)  # left, right of glyph 502 in the PS2's own FONT0.FNT (signed bytes, cell pixels)


class BankError(ValueError):
    pass


def u16(d, o):
    if o < 0 or o + 2 > len(d):
        raise BankError('u16 out of range at %#x' % o)
    return struct.unpack_from('<H', d, o)[0]


def u32(d, o):
    if o < 0 or o + 4 > len(d):
        raise BankError('u32 out of range at %#x' % o)
    return struct.unpack_from('<I', d, o)[0]


# ---- 1. container -----------------------------------------------------------------------------------------------

def parse_bank(data, address=None):
    """Parse an MSG1 bank.  Returns a dict; raises BankError on any structural fault.

    Disc/CPK form (relocated byte 0): pointers are offsets from byte 32.  Guest form (relocated byte 1, after the PS2's itfMesRecordFixup): pointers are
    absolute addresses, `address` is where byte 0 of the record sits; the spans returned are offsets into `data` either way.

    dialogs: [{'index','kind','label','speaker','pattern','count','pages':[(start,end)], 'buffer_end'}]
    speakers: [(start, end)] spans of the speaker-name table texts (end = bank size; a name stops at its NUL)."""
    if len(data) < BANK_HEADER or u32(data, 0) != 7 or data[8:12] != b'MSG1':
        raise BankError('not an MSG1 bank')
    size = u32(data, 4)
    if size < BANK_HEADER or size > len(data):
        raise BankError('declared size')
    count = u32(data, 24)
    if BANK_HEADER + count * 8 + 16 > size and (count or size > BANK_HEADER):
        raise BankError('directory span')
    relocated = data[28]
    if relocated and address is None:
        raise BankError('relocated bank without its address')

    def ptr(o):
        """Pointer word at o as an offset from byte 32."""
        v = u32(data, o)
        return v - (address + BANK_HEADER) if relocated else v

    bank = {'size': size, 'count': count, 'relocation_offset': u32(data, 16), 'relocation_size': u32(data, 20),
            'relocated': relocated, 'version': u16(data, 30), 'dialogs': [], 'speakers': [], 'speaker_header': None}
    if count == 0 and size == BANK_HEADER:
        return bank
    sh = BANK_HEADER + count * 8
    names_ptr, name_count, w2, w3 = ptr(sh), u32(data, sh + 4), u32(data, sh + 8), u32(data, sh + 12)
    bank['speaker_header'] = (names_ptr, name_count, w2, w3)
    if name_count:
        table = BANK_HEADER + names_ptr
        for i in range(name_count):
            start = BANK_HEADER + ptr(table + 4 * i)
            if not BANK_HEADER <= start < size:
                raise BankError('speaker name span')
            bank['speakers'].append((start, size))
    for i in range(count):
        kind = u32(data, BANK_HEADER + i * 8)
        off = BANK_HEADER + ptr(BANK_HEADER + i * 8 + 4)
        if kind not in (0, 1) or not BANK_HEADER <= off < size:
            raise BankError('dialog kind or span')
        label = data[off:off + 24].split(b'\0')[0]
        if kind == 0:
            pages = u16(data, off + 24)
            speaker, pattern, table = u16(data, off + 26), 0, off + 28
        else:
            pages, speaker, pattern, table = u16(data, off + 26), 0xFFFF, u32(data, off + 28), off + 32
        spans, buffer_end = [], None
        if pages:
            ptrs = [BANK_HEADER + ptr(table + 4 * p) for p in range(pages)]
            buffer_end = table + 4 * pages + 4 + u32(data, table + 4 * pages)
            if buffer_end > size or any(not BANK_HEADER <= p < size for p in ptrs):
                raise BankError('page span')
            for p in ptrs:
                spans.append((p, min([q for q in ptrs if q > p] + [buffer_end])))
        bank['dialogs'].append({'index': i, 'kind': kind, 'label': label, 'speaker': speaker, 'pattern': pattern,
                                'count': pages, 'pages': spans, 'buffer_end': buffer_end})
    return bank


def relocate(data, address):
    """What the PS2 does to a loaded bank (itfMesRecordFixup 0x278D50): add the base address (record + 0x20) to every word of the relocation stream, set byte 28."""
    if data[28]:
        raise BankError('already relocated')
    out = bytearray(data)
    base = address + BANK_HEADER
    for at in reloc_targets(data):
        struct.pack_into('<I', out, at, (u32(data, at) + base) & 0xFFFFFFFF)
    out[28] = 1
    return bytes(out)


def reloc_targets(data):
    """The words the PS2 relocation stream (itfMesApplyRelocs, 0x278C60) rewrites, as byte offsets in the bank.

    Port of the PS2 loop: base = record + 0x20; each code adds a word delta (1, 2 or 3 byte codes) or a run."""
    base = BANK_HEADER
    rel_at, rel_size = u32(data, 16), u32(data, 20)
    rel = data[rel_at:rel_at + rel_size]
    if len(rel) != rel_size:
        raise BankError('relocation span')
    out, word, i = [], 0, 0
    while i < rel_size:
        code = rel[i]
        i += 1
        if not code & 1:
            delta = code >> 1
        elif not code & 2:
            delta = (code | rel[i] << 8) >> 2
            i += 1
        elif not code & 4:
            delta = (code | rel[i] << 8 | rel[i + 1] << 16) >> 3
            i += 2
        else:
            for _ in range(((code >> 3) + 2)):
                word += 1
                out.append(base + 4 * word)
            continue
        word += delta
        out.append(base + 4 * word)
    return out


def pointer_fields(data, bank):
    """Every structural pointer word of a parsed bank (the set the relocation stream must equal)."""
    out = [BANK_HEADER + i * 8 + 4 for i in range(bank['count'])]
    if bank['speaker_header'] is not None:
        sh = BANK_HEADER + bank['count'] * 8
        out.append(sh)
        names_ptr, name_count = bank['speaker_header'][:2]
        out += [BANK_HEADER + names_ptr + 4 * i for i in range(name_count)]
    for d in bank['dialogs']:
        table = BANK_HEADER + u32(data, BANK_HEADER + d['index'] * 8 + 4) + (28 if d['kind'] == 0 else 32)
        out += [table + 4 * p for p in range(d['count'])]
    return sorted(set(out))


# ---- 2. text tokens ---------------------------------------------------------------------------------------------

def glyph_index(code):
    """Glyph index of a text code, as the PS2 (frFontCreateGlyphNode 0x272170) computes it; for pairs identical to Golden's J(c).

    ASCII 0x20 is the one place the games differ on the index: the PS2 uses 0x1F6; for every other ASCII code it is code - 0x20."""
    if code < 0x80:
        return PS2_SPACE_GLYPH if code == 0x20 else code - 0x20
    x = (code - 0x8080) & 0xFFFF
    return ((x >> 1) & 0x7F80) | (x & 0x7F)


def tokens(data, start, end):
    """Tokens of a text span: ('ctl', code, words, args) | ('pair', code) | ('ch', byte) | ('nl',) | ('bad', reason, offset) | ('end', offset).

    Stops after the first end token: NUL, or the control that ends a page (F1 21, F1 24) is returned as an ordinary ctl.
    A span that runs out before NUL is reported as ('bad', 'unterminated', offset)."""
    out, c = [], start
    while True:
        if c >= end:
            out.append(('bad', 'unterminated', c))
            return out
        b = data[c]
        if b == 0:
            out.append(('end', c))
            return out
        if b >= 0xF0:
            words = b & 15
            if words == 0 or c + 2 * words > end:
                out.append(('bad', 'control-span', c))
                return out
            out.append(('ctl', b << 8 | data[c + 1], words, tuple(data[c + 2:c + 2 * words]), c))
            c += 2 * words
        elif b >= 0x80:
            if c + 2 > end or data[c + 1] < 0x40 or data[c + 1] == 0x7F:
                out.append(('bad', 'pair-trail', c))
                return out
            out.append(('pair', b << 8 | data[c + 1], c))
            c += 2
        elif b == 10:
            out.append(('nl', c))
            c += 1
        elif b < 0x20 or b == 0x7F:
            out.append(('bad', 'byte', c))
            return out
        else:
            out.append(('ch', b, c))
            c += 1


def operand(args, i):
    """Operand i (a byte pair) decoded as both engines do: U(lo, hi) = ((lo-1) & 255) | (hi == 255 ? 0 : ((hi-1) & 255)) << 8."""
    lo, hi = args[2 * i], args[2 * i + 1]
    return ((lo - 1) & 255) | ((0 if hi == 255 else ((hi - 1) & 255)) << 8)


def operands(args):
    return tuple(operand(args, i) for i in range(len(args) // 2))


def encode_operand(v):
    """A pair (lo, hi) that decodes to v; v in 0xFE00..0xFEFF has none (hi would have to be 0xFF, which decodes as 0)."""
    hi = (((v >> 8) & 255) + 1) & 255
    if hi == 255:
        raise ValueError('no encoding')
    return bytes((((v & 255) + 1) & 255, hi))


# ---- 3. the PS2 command table and the stage-A policy ------------------------------------------------------------

# D_0063BA00 (VA 0x63BA00): six (handler array, count) groups; slot 0 of every group is null.  Group g, slot i = code (s << 8 | g << 5 | i).
PS2_SLOTS = {
    0: [None, 0x26E4C0, 0x26E560, 0x26E590, 0x26E630, 0x26E6D0, 0x26E700, 0x26E7F0],
    1: [None, 0x26E910, 0x26E940, 0x26EA50, 0x26EBA0, 0x26EBE0, 0x26ED00, 0x26EE00],
    2: [None, 0x26EF00, 0x26EF60, 0x26F0A0, 0x26F1E0, 0x26F2C0, 0x26F5A0, 0x26F5E0],
    3: [None, 0x26F860],
    4: [None, 0x26FBA0, 0x26FC20, 0x26FCA0, 0x26FD90, 0x26FFF0, 0x270100, 0x270390, 0x2703D0, 0x2704F0],
    5: [None, 0x2706F0, 0x270750, 0x270780, 0x270870, 0x270910, 0x2709B0, 0x270A80, 0x270B80, 0x270E30, 0x270E90, 0x270EF0, 0x270F50, 0x270CA0],
}
PS2_GROUP_COUNTS = {0: 8, 1: 8, 2: 8, 3: 2, 4: 10, 5: 14}
PS2_GROUP_TABLE_ENTRIES = 6     # entry 6 of the table is {NULL, 1024}: a group-6 control (F5 C1) would call a null handler


def ps2_handler(code):
    """The PS2 handler VA for a control code, or None when the slot is null / the group does not exist.

    Also reports whether the PS2 dispatcher (frFontBuildText 0x2740B0) would assert: index > group count."""
    group, index = (code >> 5) & 7, code & 31
    if group >= PS2_GROUP_TABLE_ENTRIES:
        return None
    slots = PS2_SLOTS[group]
    return slots[index] if index < len(slots) else None


def ps2_dispatch_assert(code):
    group, index = (code >> 5) & 7, code & 31
    if group >= PS2_GROUP_TABLE_ENTRIES:
        return False
    return PS2_GROUP_COUNTS[group] < index


# Policy actions.  'keep': the PS2 handler runs on the page as is.  'neutral': rewritten in place to the same-size no-op
# (F0|words, 05: group 0 slot 5, the PS2's frFontCommandPostIntensityNoop, Golden's own no-op slot).  'refuse': the dialog is not shown.
KEEP, NEUTRAL, REFUSE = 'keep', 'neutral', 'refuse'


def _always(ops):
    return True


# PS2-corpus tuples the guarded codes are admitted for (operand tuples seen in the 751 PS2 message banks; see the map JSON).
PS2_SEEN = {
    0xF342: {(1, 1774), (1, 1775), (1, 1771), (1, 1770)},
    0xF385: {(1233, 1), (1056, 1), (1057, 1), (4151, 1)},
}

def _k(pred):
    """Rule: keep when the operands satisfy pred, refuse otherwise."""
    return lambda o: KEEP if pred(o) else REFUSE


POLICY = {
    # page structure and pacing: the PS2 handlers are the same slots with the same arity
    0xF121: (_k(_always), 'end of page: E |= 1, stop'),
    0xF124: (_k(_always), 'end of page and signal: E |= 3, stop'),
    0xF125: (_k(_always), 'copy the line up to the next LF into the label buffer'),
    0xF141: (_k(_always), 'reset: the PS2 stores reveal speed 20 where Golden stores 40 (labelled deviation)'),
    0xF205: (_k(_always), 'no-op (both engines)'),
    0xF201: (_k(lambda o: o[0] < 4), 'colour: PS2 palette 0..3 (the values the PS2 text uses and Golden English text uses)'),
    0xF204: (_k(lambda o: o == (255,)), 'speed 255 = instant'),
    0xF222: (_k(lambda o: o[0] < 0x8000), 'wait'),
    0xF223: (_k(lambda o: o == (0xFFFF,)), 'deferred wait until the voice ends'),
    0xF226: (_k(lambda o: o == (0xFFFF,)), 'conditional wait'),
    0xF306: (_k(_always), 'intensity and height'),
    0xF287: (_k(lambda o: o == (0,)), 'bank settle (the PS2 handler takes no operand)'),
    0xF487: (_k(_always), 'bank settle (the PS2 handler takes no operand)'),
    # substitutions read from state the script engine fills through the same BF commands on both games
    0xF181: (_k(_always), 'first name part'),
    0xF182: (_k(_always), 'second name part'),
    0xF183: (_k(_always), 'both name parts (PS2 order: second, space, first)'),
    0xF244: (_k(lambda o: o[0] < PS2_SLOT_LIMIT), 'bound text slot'),
    # voice and bank requests: the PS2 handlers queue the same keys; the VFS serves the partitions
    0xF586: (_k(lambda o: o[3] == 1), 'bank request'),
    0xF561: (lambda o: KEEP if o[0] in (1, 3) and o[1] == 0 else (NEUTRAL if o[0] == 5 else REFUSE), 'voice cue / stop (kind 5, a Golden-only ambience channel, is a no-op on the PS2 = neutral)'),
    # cosmetic scene tasks: the resource, motion and icon index spaces are Golden's own and unproved on the PS2 tables -> no effect
    0xF388: (lambda o: NEUTRAL, 'emotion icon task'),
    0xF689: (lambda o: NEUTRAL, 'resource motion task'),
    # item names and icons: PS2 names for the ids the PS2 item tables define (1..1535, and the pseudo entry 4151 both games use)
    0xF445: (_k(lambda o: o[0] == 3 and o[1] in (13, 0xFFFF) and o[2] < PS2_SLOT_LIMIT), 'bound item'),
    0xF484: (_k(lambda o: o[0] == 3 and o[1] in (0, 1) and (0 < o[2] < 1536 or o[2] == 4151)), 'item name'),
    # state writes: only the operand tuples the PS2 data also uses
    0xF342: (_k(lambda o: o in PS2_SEEN[0xF342]), 'data flag set (table, offset)'),
    0xF385: (_k(lambda o: o in PS2_SEEN[0xF385]), 'item count delta'),
    0xF3A8: (_k(lambda o: o == (0, 10)), 'community points'),
    0xF4AD: (_k(lambda o: o[0] == 0 and o[1] == 10 and 50 <= o[2] <= 60), 'community points (checked)'),
    # Golden-only: no slot on the PS2 (group 6) -> a null handler call
    0xF5C1: (lambda o: NEUTRAL, 'group 6 does not exist on the PS2'),
    # state writes whose domain the PS2 does not have: flag ids 5685.. exceed the PS2 flag area
    0xF547: (lambda o: REFUSE, 'guarded flag write with Golden-only flag ids'),
}

# The Golden 'alternate vocabulary' of the common archive (data.cpk, no locale override): dispatch spillovers, null slots, F2 08 ... F1 3F.
ALTERNATE_VOCABULARY = (0xF104, 0xF10A, 0xF10B, 0xF110, 0xF12F, 0xF131, 0xF13F, 0xF202, 0xF207, 0xF208, 0xF31A, 0xF330, 0xF420, 0xF51F, 0xF63C)


def control_verdict(code, words, args):
    """(action, reason) for one control token."""
    if ps2_dispatch_assert(code):
        # index above the group's count: kAssertFail on the PS2 (spillover selectors)
        return REFUSE, 'ps2-dispatch-assert'
    rule = POLICY.get(code)
    if rule is None:
        return REFUSE, 'unlisted-control'
    ops = operands(args)
    declared = _PAIRS[code]
    if declared is not None and len(ops) != declared:
        return REFUSE, 'arity'
    try:
        action = rule[0](ops)
    except IndexError:
        action = REFUSE
    return (action, 'ok' if action != REFUSE else 'operand-domain')


# declared operand pairs (words - 1) per admitted code; the PS2 handler reads exactly these
_PAIRS = {0xF121: 0, 0xF124: 0, 0xF125: 0, 0xF141: 0, 0xF181: 0, 0xF182: 0, 0xF183: 0, 0xF201: 1, 0xF204: 1, 0xF205: 1, 0xF222: 1,
          0xF223: 1, 0xF226: 1, 0xF244: 1, 0xF287: 1, 0xF306: 2, 0xF342: 2, 0xF385: 2, 0xF388: 2, 0xF3A8: 2, 0xF445: 3,
          0xF484: 3, 0xF487: 3, 0xF4AD: 3, 0xF547: 4, 0xF561: 4, 0xF586: 4, 0xF689: 5, 0xF5C1: None}


def glyph_verdict(code):
    """Can the adapter font draw this text code?  (ok, reason)."""
    if code < 0x80:
        return True, 'ok'
    if code >= 0xC080:
        return False, 'font-slot-8'        # the PS2 subtracts 0x4000 and selects font slot 8, which stays empty
    i = glyph_index(code)
    return (True, 'ok') if i < ADAPTER_GLYPHS else (False, 'glyph-%d' % i)


def copy_line_length(data, start, end):
    """Bytes the PS2 copy-line control (0x26EBE0) copies: from start through the next LF, stepping ASCII by 1, a pair by 2 and a control by
    its size; None when no LF lies inside [start, end).  The PS2 copies into a 128-byte global buffer without a bound, so the length must be < 0x80."""
    c = start
    while c < end:
        b = data[c]
        if b == 10:
            return c + 1 - start
        if b == 0:
            return None
        c += 2 * (b & 15) if b >= 0xF0 else (2 if b >= 0x80 else 1)
    return None


def scan_span(data, start, end):
    """Verdicts of one text span: dict(refuse=[(offset, reason)], neutral=[offsets], ends=bool)."""
    res = {'refuse': [], 'neutral': [], 'ends': False}
    for t in tokens(data, start, end):
        if t[0] == 'bad':
            res['refuse'].append((t[2], t[1]))
        elif t[0] == 'end':
            res['ends'] = True
        elif t[0] == 'pair':
            ok, why = glyph_verdict(t[1])
            if not ok:
                res['refuse'].append((t[2], why))
        elif t[0] == 'ctl':
            if t[1] == 0xF125:
                n = copy_line_length(data, t[4] + 2, end)
                if n is None or n >= 0x80:
                    res['refuse'].append((t[4], 'F125:copy-line'))
                    continue
            action, why = control_verdict(t[1], t[2], t[3])
            if action == NEUTRAL:
                res['neutral'].append(t[4])
            elif action == REFUSE:
                res['refuse'].append((t[4], '%04X:%s' % (t[1], why)))
            if t[1] in (0xF121, 0xF124):
                res['ends'] = True
        # a page ends at its stop control: the PS2 builder breaks there
        if t[0] == 'ctl' and t[1] in (0xF121, 0xF124):
            break
    return res


def neutralise_at(buf, offset):
    """Rewrite the control at offset to the same-size no-op (F0|words, 05); operands stay as they are."""
    words = buf[offset] & 15
    buf[offset + 1] = 0x05
    return words


def adapt_bank(data, address=None):
    """Size-preserving adaptation of one bank.  Returns (new_bytes, report).

    A dialog whose pages (or speaker) hold a refusal is left byte-for-byte unchanged and listed in report['refused'];
    every other dialog has its neutral controls rewritten.  Running it on its own output changes nothing."""
    bank = parse_bank(data, address)
    buf = bytearray(data)
    report = {'dialogs': len(bank['dialogs']), 'clean': 0, 'neutralised': 0, 'refused': [], 'zero_page': 0, 'neutral_controls': 0,
              'speaker_refused': []}
    speaker_bad = set()
    for i, (s, e) in enumerate(bank['speakers']):
        r = scan_span(data, s, e)
        if r['refuse']:
            speaker_bad.add(i)
            report['speaker_refused'].append((i, r['refuse'][0]))
    for d in bank['dialogs']:
        if d['count'] == 0:
            report['zero_page'] += 1
            continue
        refused, neutral = [], []
        for p, (s, e) in enumerate(d['pages']):
            r = scan_span(data, s, e)
            refused += [(p,) + x for x in r['refuse']]
            neutral += r['neutral']
        if d['kind'] == 0 and d['speaker'] != 0xFFFF:
            if d['speaker'] & 0x8000:
                if (d['speaker'] & 0x7FFF) >= PS2_SLOT_LIMIT:
                    refused.append((None, 0, 'speaker-slot'))
            elif d['speaker'] >= len(bank['speakers']):
                refused.append((None, 0, 'speaker-index'))
            elif d['speaker'] in speaker_bad:
                refused.append((None, 0, 'speaker-text'))
        if refused:
            report['refused'].append((d['index'], refused[0]))
            continue
        for off in neutral:
            neutralise_at(buf, off)
        if neutral:
            report['neutralised'] += 1
            report['neutral_controls'] += len(neutral)
        else:
            report['clean'] += 1
    return bytes(buf), report


# ---- 4. the adapter font's space glyph --------------------------------------------------------------------------

def adapter_space_fix(golden_font, glyphs=ADAPTER_GLYPHS):
    """golden_to_ps2_fnt (tests/golden_font0_test.py) with glyph 502 replaced by a blank cell and the PS2's own space metrics.

    The PS2 text builder draws every ASCII space (0x20) as glyph index 0x1F6 = 502; in Golden's font that index is a kanji."""
    import golden_font0_test as F
    f = F.parse_fnt(golden_font)
    if f['w'] != 64 or f['h'] != 64 or f['count'] < glyphs or f['palette'] != F.PALETTE:
        raise F.Refused('not a Golden 64 x 64 font with the PS2 palette')
    packed = []
    for g in range(glyphs):
        if g == PS2_SPACE_GLYPH:
            packed.append(F.pack_pixels([[0] * F.PS2_CELL for _ in range(F.PS2_CELL)]))
        else:
            packed.append(F.pack_pixels(F.downscale_glyph(F.unpack_pixels(F.decode_glyph(f, g), 64, 64))))
    metrics = bytearray(F.halve_metrics(f['metrics'], glyphs))
    metrics[2 * PS2_SPACE_GLYPH:2 * PS2_SPACE_GLYPH + 2] = struct.pack('<bb', *PS2_SPACE_METRICS)
    return F.build_fnt(packed, bytes(metrics), F.PS2_CELL, F.PS2_CELL)
