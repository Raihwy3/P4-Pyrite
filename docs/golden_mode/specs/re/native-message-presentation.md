# Golden native message presentation: Q0 and T0

## Status

**Static, partially specified; not runtime-qualified.** This adds concrete paired
Steam/Switch consumers to [BMD controls](bmd-control-codes.md), with machine-readable
layouts, source spans, synthetic vectors and OPEN boundaries in
[native-message-presentation.json](native-message-presentation.json). Neither
`pending:BMD-Q0-native-window` nor `pending:BMD-T0-native-font-binding` is closed
as a whole. Individual proven facts below are usable; OPEN fields are not defaults.

In particular, the 64×64 **raster cell is not a 64-pixel text advance**. The normal
font-size bank begins with 32 for style 0, metrics have a 64-unit denominator, and
native space is locale-mapped. M8b's completed-page CPU witness does not establish
these runtime rules. Do not replace the native window with the unrelated
`shdWindow` fixed-dialog registry (46 entries), nor with a generic overlay.

## Sources

Only offline sources were used; no game/emulator was run, and Steam `.arch` was
not decoded. Steam addresses are RVAs; Switch addresses are VAs at base
`0x7100000000`. Image hashes and individual bounded source-span hashes are in JSON.

* Steam build 10836033 `<steam-install>/P4G.exe`, SHA-256
  `0f327c7669e6cac72aaf355181b1e51edd12fee4d71709fc1802dbf0da70546e`.
  All cited Steam instructions are in `.shared`; ordinary initialized tables/key
  strings are in separately identified non-`.arch` sections.
* Switch 1.2 `main.nso`, SHA-256
  `854c7a1e33de1619abf009fa7f32b8c012960d685c8bf1bf99a92a6a4d0bda1c`;
  mapped-image SHA-256
  `3ca371347fed826c5e8d110cbbe7388ca894bee185fa8db0abdb75dc36805637`.
  Romwright worker output was checked against pivotal ARM64 instructions.
  Some worker entries are interior blocks or have bad-data/PIC warnings: those
  are not independently trusted function prototypes or complete control flow.
* PS2 lineage: `<decomp>/src/frFont.c`, `src/itfMesManager.c`, its inferred
  companion units, `include/fr_font_objects.h`, and `include/itf_mes_objects.h`.
  ELF SHA-256 `f90675b8a38138ddb5dc5cdf641550f41800fcb86bb499c586073e964fb41836`.
  PS2 offsets, timing and style IDs are not silently reused for Golden.
* M8b `911240c4b90528ab04d79add8a7c609fd385d740:docs/golden_mode/text.md`
  supplies FNT/MSG1 framing and the restricted static-page witness, not window
  execution. [P9](item-icon-flags.md) supplies badge/SPR selection and texture
  coordinates; it is **not** a font glyph-index map.
* Existing code-source resource proof:
  [font fields](l0-c05-font-fields-proof.json),
  [native command registry](l0-c05-font-registry-proof.json), and
  [message resources](l0-c04-message-font-resources-proof.json).
* Private reproducibility evidence is under
  `<scratch>/GoldenRE-notes/msgwin_*`, `msgwin-*`, and the cited existing BMD
  captures. Implementers consume the committed specification only.

## Container

Consume M8b's bounded MSG1 dialog/page/selection views. On-disk pointers remain
32-bit relative offsets. Golden converts these into pointer-width runtime
records; runtime directory stride is 16, with kind at +0 and pointer at +8,
starting at runtime message +0x30, rather than disk +0x20/stride 8.
The conversion is NSO `0x71002D8440`, not a license to reinterpret disk data as
host pointers. Native kind-0 count/speaker remain +0x18/+0x1A; its page-pointer
array starts +0x20 with stride 8. Native kind-1 choice count is +0x1A and its
pointer array also starts +0x20 with stride 8.

A native text build stops at a nonzero-return control handler. The outer window
advances its **page index**, then builds from that page's pointer; it does not
retain a suspended C stack or concatenate all pages after `F1 21`. The generic
control interpreter's cursor advancement remains as specified in BMD controls.

## Records

### Paired identities and limits

The JSON distinguishes ordinary paired bodies from a paired entry/caller whose
body is protected. These are role labels, not exported symbol names.

| Role | Steam | Switch | Qualification |
|---|---|---|---|
| Request/load default font | 44F1A0, startup prefix 44FB10 | 2CCC90, 2CCE70 | paired resource lifecycle; key below |
| Parse/install font style | 44F9B0 | 2CCD40 | Steam entry jumps to `.arch`; NSO body only |
| Glyph index/metric binding | 450880 → 4501D0 | inlined in 2CE300 → 2CDFA0 | paired ordinary code |
| Text-to-run construction | 450C60..450ED9 | 2CE300 | paired ordinary code, split/inlined |
| Kerning | 450B10, inline 450DC0..450E96 | inline 2CE300 | paired ordinary code |
| Reveal step | 4515D0 | 2CF5D0 | paired ordinary code |
| Deferred timer consumption | 4514E0 | inline 2CF750..2CF84C and draw | paired ordinary code |
| Animated draw | 451AA0 (mode 0) | 2CECB0 → 2CECD0 | shared run/glyph offsets; NSO has additional backend paths |
| Completion without glyph draw | 451DB0 | 2D0340 | paired ordinary code |
| Bind page | 45BD60 | 2D6630 | paired via ordinary callers; Steam body protected |
| Rebuild selected page | 45F450 | 2D9680 | paired via ordinary page-advance caller; Steam body protected |
| Build choice list | 45C150 | 2D7370 | paired ordinary code |
| Build positioned choice runs | 45FD70 | 2D9960 | Steam body protected; NSO layout below |
| Page update/skip | 460BE0 | inline task 2DA320 | paired ordinary code, platform input storage differs |
| Choice polling/commit | 4611C0; 460F80..4611BB | inline task 2DA320 | paired ordinary code; not a new BMD opcode |
| Combined text+choice script command | 45AFD0 | 2D7130 | paired argument/state/result protocol |
| Basic script text-open command | 45ABC0 | 2D64D0 | Steam body protected; no full Steam body equivalence claim |

Switch entries in this table abbreviate `0x7100`; Steam entries are RVAs.
Do not follow the recorded protected-body jump targets. No bytes after a thunk's
unconditional entry jump are evidence of its body.

### Runtime layouts

Golden manager entries have stride 0x40: next link +8, signed handle +0x10,
active window pointer +0x18. The indexed active pointer is NSO
`0x7104A82F38 + handle*0x40`; ordinary Steam readers use the equivalent
`0x51FE688 + handle*0x40`. The checked handle domain is 0..63. The active list
and indexed lookup must refer to the same window, not separate UI state copies.

A Golden window allocation is 0x280 bytes. Only the fields listed in JSON are
specified. Notable offsets are flags +0, message +8, embedded font +0x10,
value/depth +0x18, **window procedure kind** +0x1C, name list +0x20,
name index +0x28, page record +0x30, page run +0x38, signed page state +0x40,
page attributes +0x42..45, page index/count +0x48/+0x4A, choice list +0x70,
hidden mask +0x78, signed choice state +0x7C, visible cursor +0x7E,
physical result +0x80, visible count +0x82, and procedure block +0x250.
A font style byte is not a window procedure kind.

Golden run size is 0x60; glyph size is 0x40. Runs link backward at +0x30,
forward at +0x38, and retain the oldest/root run at +0x40. Glyphs link backward
at +0x30 and forward at +0x38. Glyph +0x10 packs RGB in its high 24 bits and
reveal/opacity in the low byte. Run +0x54 is a **float** wait duration; +0x58
is a wait-bypass/enable word. Neither is the PS2 integer-duration layout.

### Q0: lifecycle, pages and resume

The flags word contains independent packed groups. Main transition bits
`0x300` are 0 (inactive), 0x100 (opening), 0x200 (active), 0x300 (closing).
Choice transitions use `0xC00`: 0x400/0x800/0xC00. Main text-list state is
`flags&7`; 3 is drawing, 4 is completed. Choice-list state is `flags&0x38`;
0x18 waits for initial list draw, 0x20 is interactive, and commitment writes
0x28. These groups must not be merged into a single boolean visible flag.

* Bind `2D6630` selects the runtime directory entry. Kind 1 delegates to choice
  setup; kind 0 stores the page record, page index/count, and speaker. Zero pages
  return 0 without building text. Otherwise it publishes substitutions, installs
  an embedded font if present, calls procedure op 0, builds the page, sets page
  state 1 and first-update bit 0x01000000. With flag 0x00200000 and an inactive
  or closing main transition it enters opening/list state 0x102; otherwise list
  state 3. This paragraph is NSO-body/caller-paired, not an ordinary Steam-body proof.
* The ordinary Steam transition consumer `460A0F..460BDF` and native task call
  procedure ops 4/5/6 for main opening/active/closing and 11/12/13 for choices.
  A nonzero opening result advances main to `0x203`, choice to `0x803`;
  a nonzero closing result clears that transition group. Null procedures return
  completion in the dispatch ABI; an adapter may not fabricate a null procedure
  to bypass unimplemented artwork/animation.
* Draw callback `2DC9B0` calls op 3, draws the name unless bit 0x10000 suppresses
  it, and draws body text when the main list state is at least 3 and 0x20000 is
  clear. A positive completed draw changes list state to 4 and resets elapsed
  at +0x50. Choices use nonanimated draw mode 1; the first completed draw changes
  0x18 to 0x20 and initializes an unset cursor/result to zero. Exact Steam draw
  callback identity/artwork is OPEN Q0-style, though its run consumer is paired.
* Page update `460BE0` / native task distinguishes an unfinished reveal from a
  finished page. Completed pages accumulate `delta*0.5` in elapsed and honor a
  separate float dwell timer at +0x58. Eligible advance increments +0x48.
  At the page count it writes signed page state -1; otherwise it republishes
  substitutions/embedded font, calls the page builder, and restores list state 3.
  Flag 0x00800000 can signal completion without incrementing to another page.
* Skip while revealing sets run +0x58=1 and run speed +2=255 across body and
  name chains; it does **not** itself increment the page index. Bit 0x01000000
  prevents skip on the newly built page's first update; 0x00400000 and
  0x04000000 also gate this path. Exact controller key labels and the optional
  fast/auto callback configuration remain OPEN Q0-input. Steam stores the input
  in different masks than Switch; do not copy Switch bit numbers into a PC API.
* Procedure ops 16/17/18 handle the independent row-transition halfword at +0x5C:
  state 1 polls enter then becomes 2; state 2 polls active; state 3 polls leave
  then becomes 0. Those visual transition bodies remain OPEN per procedure kind.

BF resume is not an ad-hoc callback. The paired COMM protocol in
[BF values](bf-vm-values.md#5-control-flow-result-lifetime-and-capacity) keeps PC
and arguments unchanged when the native command returns 0. A later invocation
polls the same stored window state. It returns 1 only at command completion;
then COMM consumes its descriptor's arguments and advances PC. This native
success flag is **not** the script's choice result register.

Concrete combined command `45AFD0` / `2D7130` reads three arguments: body record,
choice record, hidden mask. With choice state zero it selects procedure kind 3
(if transitions permit), sets 0x00200000, binds the body, installs the hidden
mask and builds choices, then returns 0. Positive choice state keeps returning
0. Negative choice state clears the page/choice objects and state, publishes
**sign-extended signed16 physical result** from window +0x80 to the BF integer
result (payload +0x1D0, tag byte +0x53=0), initiates release, and returns 1.
Standalone Steam choice command `45B260..45B304` has the same wait/result
convention. The exact Switch standalone entry and BF command-number/name binding
are OPEN; the three-argument combined command pairing is independently proved.

Per-window styles: observed native script paths request kind 0 for basic open,
kind 1 for both `2D68F0` and the two parameterized `2D6D20`/`2D6F10` paths,
and kind 3 for combined body+choice. In particular, PS2's kind-4 hold command
is **not evidence that Golden requests kind 4**; inspected Golden `2D6F10`
requests 1. Lookup `2DD1C0` reads external table pointer `0x7104A83F40`,
pointer stride 8; `2DD210` supplies that pointer. Installation is now paired:
NSO `20B250..20B258` publishes `0x710076F200`; ordinary Steam
`33E820..33E842` and `462D60..462D82` publish RVA B0E3D0 into pointer
slot 51FF680. Six concrete entries pair in order:

| Kind | Steam callback RVA | NSO callback VA | Choice op-9 parameters `(x,y,spacing)` |
|---:|---|---|---|
| 0 | 337770 | 7100206110 | `(0x3C0, 0xAE8-0x150*n, 0x150)` |
| 1 | 339A10 | 7100208370 | see variable-spacing rule below |
| 2 | 33AB20 | 7100209980 | op 9 returns 1 without replacing parameters |
| 3 | 33B3C0 | 710020A1B0 | `(0x2E0, 0xC48-0x150*n, 0x150)` |
| 4 | 33E300 | 710020AC50 | see compact variable-spacing rule below |
| 5 | 337770 | 7100206110 | exact callback alias of kind 0 |

Here n is the visible count supplied before op 9. Coordinates are integer
sixteenths in x and eighths in y. For kind 1, x=0x8C0. At n=5 use
y=0xAA0 and spacing=0x1E0; otherwise let `q100=trunc0(f32(100)/f32(n))`
and `q200=trunc0(f32(200)/f32(n))`: y=`0xAA0+4*(q200&~1)`,
spacing=`q100*8`. Kind 4 uses x=0x460; at n=5 use y=0x550,
spacing=0xF0; otherwise y=`0x550+4*(q100&~1)`, spacing=`q100*8`.
Do not substitute one fixed spacing for these kinds. Zero visible choices
require refusal before the unproved divide-by-zero path, not an invented n=1.

The listed op-9 arithmetic is paired ordinary code, not just pointer similarity:
Steam 338176..3381C7, 33A474..33A4FE, 33B726..33B76E and
33E618..33E68E; corresponding native bodies are the table's callbacks.
Kind 2's no-write op 9 does not authorize guessing inherited parameters.
No index bound is enforced by the native lookup. IDs beyond the six backed
entries are not admitted by adjacent padding/data. Complete animation/artwork
and name-box geometry over all operations remain OPEN Q0-style.

NSO op 8 independently proves initial **name/body** run positions, not final
screen bounds: kinds 0/5 `(51,374)/(62,418)`; kind 1
`(158,188)/(90,190)` or body `(90,100)` when its native variant flag is
nonzero; kind 2 `(20,198)/(locale-x,21)` with x bank at 635200; kind 3
`(88,612)/(960,0)`; kind 4 `(800,340)/(230,329)`. `2DB0B0` loads the
name at window +0x20, `2DB090` the body at +0x38, and `2CEA90` converts
float pixel positions to fixed coordinates. Later animation operations move
these lists; using these initial positions as a static finished screenshot
would be wrong. Complete paired final geometry remains OPEN.

### Q0: choices

Paired setup `45C150` / `2D7370` releases the old list, reads kind-1 count and
text pointers, runs eligible choice streams in command-only mode 2, combines
predicate flag 8 with the caller's hidden mask, and counts zero mask bits.
**Observed branch quirk:** during predicate scanning the working mask shifts
only on the branch whose low bit is 1. It does not shift on the predicate-call
branch; do not silently replace this with a conventional per-choice mask loop.
The final visible count is counted by a separate ordinary bit loop.

Setup puts visible count into procedure parameter 0 and invokes op 9. It then
reads parameters 0/1/2 as x/y/spacing; they are the actual layout provider, not
universal constants. After publishing substitutions and embedded font, it builds
only unhidden rows, invokes op 10, stores visible count/record index, clears the
selection guard timer +0x88, sets choice state 1 and flags to opening/list 0x410.

NSO row builder `2D9960` creates each visible choice at current x/y, font style
argument 0, speed 255. Nonzero spacing adds that signed fixed-coordinate amount
to y. Zero spacing instead adds `lastRun.glyphHeight*8`. Every resulting glyph
is explicitly made fully visible (low opacity byte 255). The Steam row-builder
body is protected, so these arithmetic details are NSO-only, not a recovered
Steam universal line-height rule.

Paired polling enforces an initial `delta*0.5` guard until +0x88 reaches 6,
then up/down moves the **visible cursor** with wraparound. Confirmation maps
that cursor to a physical source index by selecting the cursor-th zero bit of
the hidden mask; the 32-bit scan has a sentinel result 32 if none exists. The
physical result, not the visible cursor, is returned to BF. Custom input bindings
can also supply a physical result. Pointer hit tests contain procedure-kind and
locale-specific geometry; these are OPEN Q0-style/input, not generic list boxes.

Commit retains the selected y-row's runs, releases the others, executes a
choice-stream command-only pass in mode 3, requests choice closing if active,
writes list state 0x28 and choice state 3. When closing transition bits clear,
the remaining choice list is released and state becomes -1. **OPEN Q0-choice:**
the inspected native mode-3 loop indexes its command stream with the visible
cursor while the BF return value is physical; hidden-choice side-effect binding
must be settled before claiming those two indices are interchangeable. Synthetic
vectors below specify the confirmed result mapping only, not hidden side effects.

### T0: font asset and glyph mapping

Default font resource key is **`system/font/font0.fnt`** (Steam key RVA 9440A8;
NSO key 5D6F04). Request/load `44F1A0` / `2CCC90` resolves a resident object,
otherwise requests/waits/re-resolves it, then installs style 0 with null separate
header. Startup also loads this resource. This is not `font/game_helpx2.spr` or
the P9 badge atlas. Those are sprite resources with separate index namespaces.
An embedded message font is installed into font style 16 by the inspected
manager's `2D0870` / Steam `44F9B0` caller (Steam passes literal 0x10).
Exact embedded-font width-bank mutation and all alternate font-style asset
publishers remain OPEN T0-assets; never assume every slot refers to font0.

**Measured installed binding:** both `data.cpk::init.bin::system/font/font0.fnt`
and its English override `data_e.cpk::init.bin::system/font/font0.fnt` are FNT
objects with 64×64 cells, 2048 packed bytes per glyph and signed metrics enabled.
The English object has 3709 glyphs, size 2418552, SHA-256
`9e97ed18943c7972cd0bad84803e942e0551c91c9998489bc319a5980bd0bcab`.
The common object has 3619 glyphs, size 2376930, SHA-256
`707b56320624ba15add36febe2f21c9d30a2aaa3c369d0223c4fbbb8fd2b301a`.
Use the selected locale's actual override, not common-file glyph counts or
metrics with English pixels. These are archive measurements, not copied assets.
The full native request key occupies **22 bytes including NUL**; a 21-byte
source span contains the characters only, not the terminator.

The style record stride is 0x38. NSO `2CCD40` publishes font-data pointer +0,
selected header +8, metric byte counts +0x10/+0x14, metric pointers +0x18/+0x20,
per-glyph reserved-map pointer +0x28 and compressed-data pointer +0x30. Header
fields and chunks are those of M8b: palette stride 64, count +0x0A; glyph count
+0x0E; physical cell width/height +0x10/+0x12; metrics-present +0x16. Native
supports 17 style records, not nine PS2 records. Pointer-width expansion is not
an on-disk format change.

At glyph construction (`450880` / inline `2CE300`), for **post-interpreter**
encoded code c:

```
J(c) = (((c - 0x8080) >> 1) & 0x7F80) | ((c - 0x8080) & 0x7F)
ASCII non-space: index = c - 0x20
space:           index = J(space_code[locale])
multibyte:       index = J(c)
if signed index >= header.glyph_count: index = 0x147
```

The signed comparison/fallback is observed retail behavior, not a safe malformed
input policy. The default locale space-code table is independently paired
(Steam 914058 / NSO 7A091C), nine u32 entries in JSON. It includes 0x9B8A,
0x8383 and 0x8080; **native space is not universally glyph 0 or PS2 glyph 0x1F6**.
Its table index-to-language-name provider is OPEN. A bounded adapter must refuse
an unbound locale, not guess it from an English filename.

There is a second stage: NSO generic interpreter `2D4200` rewrites a two-byte
encoded code at or above 0xC080 by subtracting 0x4000 and selecting font slot 16.
The multi-locale builder `2D0A60` also has language-dependent substitutions before
calling `2CE300`. Therefore J alone is **not** a complete mapping of every raw
BMD pair to a font0 glyph. These routing/substitution paths remain OPEN
T0-codepoints wherever not explicitly bound. Retain raw token bytes and font
identity; never interpret the pair as Unicode/Shift-JIS or reuse P9 sprite IDs.

### T0: metrics, kerning, line height and wrapping

Paired metrics `4501D0` / `2CDFA0` starts with cell dimensions from the font
header and a separate mutable nominal-size table S[style]. The paired initial
16-byte bank is in JSON (style 0 is 32); **not** a proved 17-byte bank. Steam's
adjacent byte after these 16 differs from the Switch observation. Do not copy
one extra byte or declare it style 16's initialized size.

For metrics-enabled glyphs (glyph flag bit 0, header flag, backed pair, nonzero
right edge), take signed bytes L,R; leftFixed=L*16 and extent=R-L. For glyph
indices 1 and 17 (`!`, `1`), subtract 32 from leftFixed and add 4 to extent.
For locale 0/half-width ASCII mode, halve the initial width/advance and the
metric L/extent contribution as the native branch specifies.

For the ordinary non-locale-0 metric path, before optional scaling:

```
E = extent + 2
xOffset = trunc0(-leftFixed * S / 64) - 1
advance = trunc0(E * S / 64) + 1
```

Locale 0 and glyph index 13 omit the +2 before the division. Locale branches
subsequently choose width/height from S rather than the 64×64 source cell.
In the locale mask `0x1E2`, optional positive nominal-width override replaces S
in the final offset/advance calculation; optional positive horizontal/vertical
scales divide their products by 128 with truncation toward zero. The nonzero
locale paths outside that mask have different width/height/scaling branches;
JSON and source spans bound this as OPEN T0-metrics for unbound locale/config.
Do not apply a single English renderer formula to every locale.

Paired kerning is narrow, not a general Unicode kerning table: only selected
font styles (0,1,8,9,10), locale indices 1 and 5..8, and current vowels
`a,e,o,u` (or encoded 0x80C1/80C5/80CF/80D5) participate. A preceding T/Y
(0x54/59 or 0x80B4/80B9) removes 3 units by default; preceding V
(0x56/80B6) removes 2. A positive horizontal scale changes these to
trunc0(3*scale/128) and trunc0(2*scale/128). It subtracts from the previous
glyph's advance and total run width, not from the current glyph raster.

Run spacing is a signed byte added to **each** glyph advance in measuring and
drawing; x accumulates `(advance + spacing)*16`. Draw y is run y plus glyph y
in eighth-pixel coordinates. Explicit newline uses a separate current line-height
global (`2D4200`, `2D0A60`); choice spacing=0 instead uses last run height as
above. A `F3 06` height/threshold halfword is stored in the run leading word,
whose low byte is consumed as reveal threshold; it is not proved to be the
physical cell's height or a universal wrap width.

**OPEN T0-wrap:** no universal screen-width wrap or word-breaking policy is
proved. M8b already supplies page pointers/newline tokens; honor them. The
multi-locale builder has code substitutions and language branches, not evidence
for a guessed 64-column or pixel-width wrapper. Exact global line-height producer,
all procedure-specific line placement, clipping, name-box width and automatic
wrap (if a higher-level provider applies it) still require proof.

### T0: reveal, wait, colour and name box

Paired reveal step `4515D0` / `2CF5D0` works on low-byte glyph opacity/progress,
not a fixed characters-per-second timer. For an eligible glyph and positive
`advance + signed_spacing`, speed s is u8:

```
step = s == 255 ? 255 : min(255, trunc0(float32(s*64) / float32(advance+spacing)))
progress = min(255, progress + (step & 255))
```

Predecessor progress must reach the run's low-byte threshold. Across a run
boundary a differing nonzero predecessor effect requires predecessor progress
255. For the first glyph of a non-bypass run, a ready deferred command on the
previous run blocks this step. The threshold does **not** acquire PS2's extra
ASCII +20 adjustment in this Golden pair. Speed 255 still respects predecessor
eligibility; the manager's skip also bypasses waits, so it is not equivalent to
only setting a global speed.

The draw consumer traverses forward glyph/run links, updates nonzero-opacity
glyph frame counters, and reports a positive glyph count only when all required
glyphs and trailing deferred waits are complete. Mode 0 invokes reveal; mode 1
uses current progress without reveal. Effect 1 has an x jitter
`32 - 16*((2*frame)%5)` until opacity reaches 255. Extra shadow/backend paths
must not be mistaken for additional typewriter ticks; exact dispatch of every
backend path is OPEN T0-draw.

Deferred commands F222/F227 use a float timer; F223/F226 additionally recognize
-1 as audio-channel-1 completion wait. A positive timer decrements by
`delta*0.5` and clamps below -1 to -1; a -1 audio wait polls the audio predicate
instead of subtracting. The current invocation remains blocked when it consumed
a wait, even if this decrement crosses zero. `delta` is the native clock input,
not a proved host millisecond/second value. Steam uses a stored delta and
optional fast/auto callbacks; Switch calls `277BB0` and native predicates.
Wall-time calibration and optional callback installation remain OPEN T0-clock.

Colour control `44BC30` / `2C9560` writes explicit colour at context +0x28 and
clears palette byte +0x0D. Glyph construction keeps colour high 24 bits and
initializes low-byte progress to zero. Do not treat the palette byte, packed
colour and FNT palette alpha convention as one value. The complete colour-index
domain remains BMD K0. The existing BMD spec still owns mismatched arities,
out-of-table controls, substitutions and all unsupported control variants.

Name boxes are separate run ownership, not prepended body text. Page binding
compares speaker +0x1A with cached window +0x28. A change releases the old name
list. 0xFFFF means absent; high-bit speaker IDs select window substitution
storage at low15 index, ordinary IDs select the runtime auxiliary name table.
The inspected NSO builder makes the name with font slot 0 and speed 255, then
applies window value/depth. `F1 25` supplies a copied line that page rebuilding
can install as the name, marking its cached source index 0xFFFF. Visibility is
gated separately by flags 0x10000/0x20000 and main list state. Steam binding/body
entry is protected; complete name-box positioning/art/resource and dynamic-slot
producer lifetime remain OPEN Q0-style/T0-name. No invented default speaker,
badge-as-speaker icon, system font or concatenated name text is authorized.

## ID domains

Keep separate: BMD directory record ID, bounded page index, window handle,
window procedure kind, font style 0..16, raw encoded BMD code, post-interpreter
glyph code, font-local glyph index, locale selector, visible choice cursor,
physical choice result, and P9 sprite index. Integer equality is not a binding.

## Invariants and refusals

* Keep both aggregate pending refusals until their OPEN subitems are proved and
  the actual runtime path is qualified. Partial native facts never permit a
  silent generic UI, auto-advance, dropped control, fake callback success or
  unbound font substitution.
* Validate bounded disk spans and selected font/metric/glyph ranges. Native
  diagnostics can return and are not safe bounds checks. Unknown malformed
  behavior is not a fallback policy; refuse with the object and reason.
* No pointer or code address is copied into a guest word. Native image identities
  qualify authored portable handlers; the NSO is never a runtime dependency.
* A protected Steam body is always marked as such. NSO-only conclusions never
  silently become Steam-body proofs. Per-handler control qualification remains
  the BMD owner's authority; this document does not update its census/closures.

## PS2 differences

PS2 window size 0x130, manager stride 0x20, run size 0x44 and glyph size 0x2C
are not Golden's layouts. Golden uses 17 font slots, explicit packed colour,
float waits and a 64-unit reveal numerator/metric denominator; PS2's reveal
numerator is 32 and its ASCII threshold path differs. PS2 style IDs, font-space
special case and integer one-per-frame timer decrement are not native Golden
specification. Preserve M8b static-page and P9 atlas namespaces separately.

## Test vectors

The JSON vectors are synthetic and contain no retail text or glyph payloads.
They cover glyph indices, metric truncation/scale, narrow kerning, reveal and
wait saturation, visible-to-physical choices and script yield/result separation.
Private static assertions check pivotal actual instructions, image pins and
source mappings. No render/runtime witness or game execution is claimed.

## OPEN completion checklist

* **Q0-style:** complete resource/animation/final name-box/choice layout for the
  six paired procedures; exact Steam draw-callback binding.
* **Q0-input:** host key labels, mouse hit tests and optional fast/auto callback
  installation, including controller repeat/guard clock units.
* **Q0-choice:** hidden-choice command-side-effect stream versus physical BF
  result; complete standalone Switch BF command identity/descriptor binding.
* **T0-assets:** every font-style asset provider and embedded style-16 width
  initialization; exact locale-name selector binding.
* **T0-codepoints:** each locale builder's preprocessing/substitution and
  high-code style routing paired with Steam, beyond the paired glyph constructor.
* **T0-metrics/wrap/name/draw/clock:** remaining locale branches/configuration,
  line-height producer, procedure geometry/clipping/wrap, backend draw dispatch
  and host-time calibration. Explicitly OPEN is not permission to approximate.
