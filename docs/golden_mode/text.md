# Golden native messages and fonts (M8b/M9)

## Sources and licence

This module is original project code under the project licence. No third-party
message/font implementation, encoding table, font software or game payload is
included. No new dependency, configure flag or packaging obligation is added.
M8a's separately reviewed texture dependency is unchanged.

Format facts: [Amicitia BMD](https://amicitia.miraheze.org/wiki/BMD),
[Amicitia FNT](https://amicitia.miraheze.org/wiki/FNT), committed M3b framing at
`ba7d6de20:docs/golden_mode/specs/message_tables.md`, and the PS2 decomp's
`frFontSlotLoad`, `frFontCreateGlyphNode`, `fmGslContSetupSubBlocks` and
`fmGslContDecodeRun`. Implementation reads only these facts and measurements of
the owner's Steam build 10836033, not Golden executable code or RE notes.

## Message container and typed text

MSG1 has a 32-byte little-endian header: type 7 at byte 0, declared file size
at +4, magic at +8, relocation offset/size at +16/+20, dialog count at +24,
relocated byte at +28, version at +30. On disk pointers are relative to +32.
The directory contains `(kind, pointer)` pairs. A message (kind 0) has a
24-byte label, u16 page count, u16 speaker, page pointers, u32 buffer length,
then text. A selection (kind 1) has a 24-byte label, u16 reserved, u16 choice
count, u32 pattern, choice pointers, u32 buffer length and text. Labels and
pages may alias; directory order does not imply monotonically increasing data.

The speaker header after the dialog directory has a relative pointer, count
and two reserved words. Its table contains relative pointers to encoded names.
Page views stop at the next greater page pointer (or buffer end), including
out-of-order aliases. Measured multi-page dialogs end non-final pages with the
two-byte control `F1 21`, **not NUL**; only the whole buffer is NUL-terminated.
The iterator reports the bounded page end separately from its retained control
token, so rendering one page never spills into the following page.
Zero-page dialogs are exactly their fixed header: they have no page table,
buffer-length word or text. This is measured in all 90 title lesson banks;
reading the following dialog's label as a length is incorrect.

Tokens distinguish end, newline, glyph and control. A control begins with
0xF1..0xFF: its low nibble is its total size in 16-bit words, the following
byte is the group/index selector, and remaining words are preserved arguments.
An argument containing zero or a command-looking byte is never scanned as text.
English printable ASCII retains its scalar. Extended pairs retain their
encoded value and glyph index; they are not guessed as Shift-JIS or UTF-8.
Low trails `0x40`–`0x7E` are retained as part of the encoded pair; `0x7F`
and bytes below `0x40` are invalid trails. Higher trails remain accepted.
The native glyph index uses the committed `J(c)` constructor formula. The
name-entry producer's separate PS2 fallback translation is not inferred
from that index.
Runtime substitutions, timers, choices and other control execution belong to
M9, not this format module. Unsupported presentation must refuse explicitly,
never silently drop dynamic text or invent a replacement.

## Font container

The measured English font is FNT, not DDS. Its header describes glyph count
(+14), cell width/height (+16/+18), packed bytes per glyph (+20), palette block
count (+10), metrics flag (+22), and data offset (+0). Each palette is 64 bytes.
Optional length-prefixed metrics and auxiliary chunks precede a four-byte per
glyph reserved map. Metrics are signed left/right edge pairs, not advances.

The compressed section has a 32-byte header, a six-byte-record binary tree,
a u32 bit-offset table with a final sentinel, and an LSB-first u16 bitstream.
Tree record 0 is the root; each branch selects another record; a zero first
branch marks a leaf whose second branch's low byte is emitted. Every glyph
must end at the root and emit exactly width*height/2 bytes. Packed pixels use
low nibble first. Palette bytes supply RGBA with the retained PS2 alpha
convention (0x80 is opaque), not a replacement system font.
The native glyph code is an index encoding, not Unicode: printable ASCII
selects `code-0x20`; multibyte codes select successive 128-cell pages.
English space selects index zero's metrics and advances without ink. The PS2
RAW renderer's special index 0x1F6 is **not** a Golden space: the viewed
witness exposed a CJK glyph there. The Golden path never uses that mapping.

## Isolation and qualification

The parsers are CPU-only borrowed views, with no mode, filesystem, guest writes,
registration or global cache. Rendering is a separate Golden-mode-only RGBA
seam: PS2 mode returns before touching input or output. It consumes the parsed
font's own glyphs and metrics. Existing PS2 RAW/message validation and renderer
paths are unchanged in PS2 mode. No host pointer enters a guest word. M9 adds
native manager preflight and explicit execution/font/window refusals below.

The static witness selects pages containing only the default-style envelope
`F2 05 FF FF`, `F1 41`, and the completed-page fence `F1 21`. Its callback
explicitly accepts these; every other presentation control refuses. This is a
static font/page witness, not a timer, colour, substitution or M9 UI-runtime
implementation. The native CLI also exposes M7c's unchanged bounded CRILAYLA
codec on a private pipe, keeping the full census practical without temporary
decoder libraries or weakening a single inventory hash.

Synthetic tests cover framing, aliases, selections, malformed spans, control
arguments, glyph indices, tree traversal and rendering isolation. Local Steam
qualification checks inventory hashes and writes only aggregate metadata and
owner-local images. Counts, viewed witness hashes and exact-SHA proof receipts
are recorded in the milestone report outside the repository.

## M9 help boundary and decode equality

`p4_golden_message_help_dialog` implements owner decision D6(a): an index
at or beyond the actual bank's dialog count is a successful no-draw.
The caller's dialog view is untouched in that case. In particular, a
608-dialog skill-help bank never reads record 608 or borrows another
description for IDs 608–623. The default help consumer maps port skill IDs
back to native IDs before this count boundary; expanded authored PS2 help
does not intercept Golden mode.

`tests/golden_message_equality_test.py` independently decodes the on-disk
directory, speakers, page fences, glyphs and complete control arguments.
Its canonical decoded SHA-256 is compared with the native CLI for every
hash-verified inventory-visible BMD/MSG occurrence. Synthetic messages cover
both record kinds, directory/page aliases, speaker names, zero-page records,
all 256 control selectors and all 15 encoded lengths. This is decode
equality, not a claim that every control has a specified runtime meaning.

`tools/golden_mode/text_consumers.py` inventories direct text entrypoint
callers in the active generated production mirror and native platform
sources, excluding declarations, comments and string literals. Its JSON
and complete Markdown coverage table
record each consumer's native route or named refusal. Unknown controls
and unbound consumers remain refused; a static page rendering is never
counted as native runtime consumer coverage.

## M9 execution admission

The authoritative execution evidence is committed
`specs/re/bmd-control-codes.md` and its JSON companion through
`0bc083eef93add71d2c72298ff66289466daa100`. Its 54 measured variants
include the controls additionally found in embedded BF messages.
F2 02 and F2 05 are proved no-op bodies; the Switch-derived F2 2E spillover
returns zero and ignores its declared pair. All retain the encoded advance.
Six null-slot selectors use the owner-authorized bounded disposition: report
`pending:BMD-<group>-<code>-native-null-slot`, increment a per-preflight
diagnostic count and skip their complete encoded length. This is not a
claim that a native null call returns normally. Truncated controls still fail.
The other eleven Switch-derived spillover targets retain their separate
lookahead and service dependencies; no lookahead is consumed or guessed.
Other unresolved rows retain `pending:BMD-<group>-<four-uppercase-hex-code>`.
An unlisted selector has the same exact-code refusal plus
`unspecified-control`; absence is not admission. Biased operand decoding is
separately bounded and tested for all 65,536 input byte pairs.

Manager bind/layout, immediate/queued/paired drawing, measurement, direct
builders, current-row rebuilds, name/selection binding and run-command
entrypoints preflight the selected native message before legacy
interpretation or list allocation. All pages and the selected speaker are
checked before execution. The refusal logs the consumer, message ID,
page, exact control and OPEN dependencies. Current-row consumers resolve
their borrowed dialog pointer through the native directory; aliased rows
use the first directory ID when no original index is carried.
Guest-fixed MSG1 pointers are decoded as bounded u32 guest addresses,
never host pointers or copied PS2 text.

Control-free selections still refuse `pending:BMD-Q0-native-window`.
Control-free nonempty messages and raw names/strings refuse
`pending:BMD-T0-native-font-binding`: Golden's 64×64 cells cannot use
the PS2 32×32/0x200-byte glyph cache. Direct glyph creation/acquisition,
script dispatch and raw font builders also enforce that boundary.
Valid zero-page records and D6 out-of-bank help are genuine no-draws;
they do not erase a nonempty message or fabricate rendering success.
These explicit OPEN boundaries are not a claim of playable Golden text.

The native presentation specification imported from
`4b0880c196fea670df7b27438c5a2200d8359be4` explicitly leaves both aggregate
gates OPEN. Its Q0 style/input/choice and T0 assets/codepoints/locale
metrics/wrap/name/draw/clock completion checklist is authoritative.
High-bit speaker IDs identify window-owned substitution slots, not
auxiliary speaker-table indices; their unresolved producer/lifetime uses
the named T0 refusal instead of dereferencing a guessed string.

Direct item/count and category-help wrappers have no admitted native bank/
selector binding yet. They refuse Q0 before authored PS2 descriptions or
legacy flag-indexed/six-category selection, rather than guessing a bank
from Golden flags. `UINT32_MAX` in that diagnostic denotes an unbound
message, not an item ID relabelled as a BMD record.

The required core capability `expanded entity names and descriptions`
remains unregistered while these runtime bindings are OPEN. This is the
named startup refusal for unadmitted Golden text families, including
Golden-only consumers not supplied by the PS2 UI. Manager preflight does
not claim that a new quiz/save/menu UI or renderer has been implemented.

`tools/golden_mode/message_usage.py` performs the owner-local usage
census, checking the inventory SHA for every input and native/reference
decode equality for every standalone or embedded message bank. It
follows bounded BF section 3, CHNK descendants and packed AICALC BF
blocks, retaining locale, file, message/selection/speaker ID and counts.
Zero-use OPEN rows remain refusals. The receipt contains metadata only,
not game text or control arguments.

Executable witnesses extract the actual spliced default-help wrapper and
native skill/item detours, rather than pinning their source bodies. They
exercise all 624 mapped skill IDs and the actual count/no-draw boundary,
and prove Golden shared/expanded item help bypasses authored PS2 streams
while the PS2 path retains its original stream and queue behaviour.
