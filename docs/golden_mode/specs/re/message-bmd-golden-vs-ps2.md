# Golden's message banks (BMD) against the PS2 message engine: the stage-A admission route for Golden dialogs

Status: **measured and modelled; reference converter, data table and tests**: `tests/golden_message_ps2.py` (pure-bytes reference: container, relocation, tokens, the PS2 command table, the policy, `adapt_bank`, `adapter_space_fix`), `tests/golden_message_ps2_test.py`, `tests/golden_message_corpus.py` (owner-data walker) and `golden-message-ps2-map.json` (per-control and per-bank counts and verdicts; no text). Sources: the PS2 executable (`SLUS_217.82`, SHA-256 `f90675b8a38138ddb5dc5cdf641550f41800fcb86bb499c586073e964fb41836`; `frFontBuildText` `0x2740B0`, the command table `0x63BA00`, `itfMesWindowBindRecord` `0x2778C0`, `itfMesRecordFixup` `0x278D50`) with its decompilation, the PS2 disc (751 message banks), and the Golden install (Steam build 10836033: 1,353 banks of `data.cpk` with `data_e.cpk` overriding it). Nothing here executes game code on the PS2 side or reads Golden's executable; [bmd-control-codes.md](bmd-control-codes.md) and [native-message-presentation.md](native-message-presentation.md) remain the evidence for Golden's own (native) engine and are not changed. Notation: addresses and offsets are hexadecimal; `U(lo,hi)` is the biased operand decode of both engines.

## 1. Verdict

**Golden's English dialogs do not need a new window or font engine to be shown in stage A: they are the PS2's message format.** The PS2 window engine (`itfMes*` and `frFont*`, the code that already runs the boot) consumes a Golden bank as it is, once a **size-preserving adaptation pass** has switched off the few controls the PS2 engine cannot or must not run. Measured over the English view of the install: of 51,781 dialog occurrences, **48,509 need no change, 2,458 need only neutralised controls, 814 are refused by exact name** (792 contain kanji the 504-glyph adapter font does not have, 15 name a speaker with such a glyph, 7 hold an item or community tuple outside the PS2 domain). The first event's bank (`field/pack/fd008_003.arc::f008.bf`, the stall of the last boot witness) is **526 of 526 dialogs unchanged**.

Why `pending:BMD-2-F141` stopped the boot: it is not a statement that F1 41 is unsupported. `p4_golden_message_runtime_preflight` (`golden_message_runtime.c`) is a whitelist that admits only F2 02, F2 05 and F2 2E; every other control, including the `F1 41` and `F1 21` every dialog holds, is refused by design (the native window was the only planned consumer). The route below replaces that whitelist by the policy of §5 and lets the record reach the PS2 engine.

Three things must change in the port for this to draw legible text:

1. **the adapter font's space glyph (§3, a defect that exists today)**: every ASCII space draws a kanji;
2. the preflight/consumer guards of M9 (§6) admit by the policy instead of refusing everything;
3. the deviation rows of §7.

## 2. The container is the same

A Golden bank and a PS2 bank have **the same MSG1 container**; nothing about it needs converting.

| Part | PS2 (`itfMes*`) | Golden English view | Evidence |
|---|---|---|---|
| header | u32 7, size, `MSG1`, relocation offset/size at +16/+20, entry count +24, relocated byte +28, version u16 +30 | identical; 1,353 of 1,353 banks version 2, relocated byte 0, size field = file size (15 banks carry trailing bytes after the declared size) | map `container` |
| directory | entries of 8 bytes from +0x20: kind (0 message, 1 selection), pointer | identical | `itfMesRecordEntry` `0x278DE0`; 57,816 message and 4,404 selection records of the 1,353 banks parsed |
| message record | 24-byte label, s16 page count +0x18, u16 speaker +0x1A, page pointers from +0x1C, u32 buffer length, text | identical | `ItfMesTextRecord` |
| selection record | label, count +0x1A, pointers from +0x20 | identical (the u32 at +0x1C is the pattern word, unread by the PS2 builder) | `ItfMesChoiceRecord` |
| speaker table | after the directory: pointer to a table of name pointers, count, two zero words; a speaker u16 is an index, `0xFFFF` none, `0x8000 | n` a window slot | identical; the two extra words are zero in all 2,104 banks | `itfMesWindowSetSelectionText` `0x279E90` |
| relocation | compact stream of word deltas and runs (`itfMesApplyRelocs` `0x278C60`), applied once by `itfMesRecordFixup` | identical decoding; the targets always include every structural pointer (27 Golden and 50 PS2 banks relocate a few more words, the same ones in same-name banks) | `reloc_targets`, `pointer_fields` |
| same-name banks | | 606 same-name pairs between the PS2 disc and the Golden install: **445 byte-identical** (for example `E090_001A.BF`'s message section), 161 differ | map `container` |

`parse_bank(data, address=None)` reads both forms (disc form with pointers relative to byte 32; guest form after the PS2's own relocation with absolute addresses: `relocate()` is the PS2 loop), and `test_guest_form_has_the_same_spans` shows the spans agree. A zero-page record is exactly its fixed header and `itfMesWindowBindRecord` returns 0 for it, as the native path does (no draw).

Speakers, selections, labels and the choice-window machinery are therefore **all PS2 engine code**: the Q0 refusals (selection records, window kinds, page acknowledgement, resume) are not needed for admission. The window style the PS2 uses (kind, artwork, positions) is the PS2's, a labelled deviation from Golden's six native window styles.

## 3. Text: encoding, glyph index, and the adapter font

**The text grammar is the same on both engines**: ASCII `0x20..0x7E` single bytes, newline `0x0A`, two-byte pairs for `0x80..0xBF` leads, controls `F0|words, selector, operands`. The glyph index of a pair is `J(c) = ((c-0x8080)>>1 & 0x7F80) | ((c-0x8080) & 0x7F)` on both (the PS2's `frFontCreateGlyphNode` `0x272170` computes `(((c-0x8080) & 0xFF00)>>1) + ((c-0x8080) & 0x7F)`, the same value for every pair; tested over the whole range). Pairs `>= 0xC080` make the PS2 subtract `0x4000` and select font slot 8, which stays empty on the PS2: they are refused (none occurs in the English view). A pair trail below `0x40` or `0x7F`, and bytes below `0x20`, are refused (Golden's own rule; the PS2 would turn them into glyph indices below 0 or beyond the font).

The font the PS2 engine draws with is the adapter's (`golden_to_ps2_fnt`, [font0-fnt-golden-vs-ps2.md](font0-fnt-golden-vs-ps2.md)): Golden's glyphs `0..503` downscaled to 32 x 32. Pair usage of the English view (`glyphs` in the map): 33,991 pair occurrences (791 distinct) next to 5,233,582 ASCII characters; by glyph index: 4,304 in `0..94` (pair-coded ASCII punctuation), 6,952 in `96..127`, 15,750 in `128..339` (art shared with the PS2 font), **42 in `340..503` (Golden-only art, blank on the PS2)**, **6,943 `>= 504` (591 distinct) which the adapter does not have**. The `>= 504` pairs are kanji of **Japanese text inside English banks** (untranslated Japanese pages of NPC and event files such as `n008_009`, `e860_50x`, `e451_501a`): a dialog with one is refused by its glyph (`pending:BMD-glyph-<index>`), the rest of the bank is unaffected.

### The space defect (exists in the stage-A font today)

The PS2 builder turns the ASCII space into the **pair `83 F6`** (`frFontBuildText`: `if (code == 0x20) glyph = {0x83, 0xF6}`), whose index is `J(0x83F6) = 0x1F6 = 502`, **not index 0**. The PS2's own `FONT0.FNT` has the blank space at 502 (two stray pixels, metrics left/right `0x0B, 0x15`). In Golden's `font0.fnt` glyph 502 is **a large kanji** (1,615 inked pixels of 4,096; rendered and viewed), and `golden_to_ps2_fnt` copies Golden's glyphs `0..503` unchanged, so with the served adapter **every ASCII space of every dialog and of every PS2-authored UI string draws that kanji**: 838,099 spaces in 102,158 of the 109,870 English pages.

Fix (reference `adapter_space_fix`, tested on a synthetic font and, with `P4PC_FNT_GOLDEN`/`P4PC_FNT_PS2`, on the owner files): glyph 502 becomes a **fully blank 32 x 32 cell** (all pixels 0, the PS2's transparent index) with the **PS2's own space metrics left 0x0B, right 0x15** (Golden's glyph 0 is blank too, but its halved metrics (3, 28) would make a 25-pixel space; the PS2 file's two bytes give the PS2's space width). Every other glyph and metric is unchanged. This is one glyph of the file the VFS already builds.

## 4. The PS2 control table against Golden's controls

The PS2 dispatcher (`frFontBuildText` `0x2740B0`, `frFontRunScript` `0x2746E0`) reads `command = (code << 8) | next byte`, `group = (command & 0xE0) >> 5`, `index = command & 0x1F`, asserts `group->count >= index` (note: not `>`), calls `group->handlers[index](command, script)` and then **skips the control by its declared size** (`words`), whatever the handler read. The group table at `0x63BA00` has **six groups** (counts 8, 8, 8, 2, 10, 14; slot 0 of every group is null), its seventh entry is `{NULL, 1024}`:

| Group | Slots (handler VA) |
|---:|---|
| 0 | 1 `26E4C0` colour (palette), 2 `26E560` no-op, 3 `26E590` style, 4 `26E630` speed, 5 `26E6D0` no-op, 6 `26E700` speed and height, 7 `26E7F0` position |
| 1 | 1 `26E910` end, 2 `26E940` wait, 3 `26EA50` deferred wait, 4 `26EBA0` end and signal, 5 `26EBE0` copy line, 6 `26ED00` conditional wait, 7 `26EE00` duration |
| 2 | 1 `26EF00` reset, 2 `26EF60` set flag, 3 `26F0A0` clear flag, 4 `26F1E0` bound text slot, 5 `26F2C0` bound item, 6 `26F5A0` mode check, 7 `26F5E0` community/flag command (mode 3) |
| 3 | 1 `26F860` audio |
| 4 | 1..3 `26FBA0/26FC20/26FCA0` names, 4 `26FD90` item name, 5 `26FFF0` item count, 6 `270100` bank request, 7 `270390` bank settle, 8 `2703D0` emotion icon, 9 `2704F0` resource motion |
| 5 | 1 `2706F0`, 2 `270750`, 3 `270780`, 4 `270870` month, 5 `270910` day, 6 `2709B0` weekday, 7 `270A80` community name, 8 `270B80` community points, 9..12 `270E30/270E90/270EF0/270F50` community reverse/broken, 13 `270CA0` checked points |

Golden's table has the same six groups with the same counts and slot numbering plus a seventh group of two entries (F5 C1 and a null). So a Golden control with `group <= 5` and a non-null slot **has a PS2 handler at the same selector with the same operand layout** (both decode `U(lo,hi) = ((lo-1)&255) | (hi==255 ? 0 : ((hi-1)&255)) << 8`; for the codes of §4 the PS2 handlers read the same operand pairs as the Golden ones, checked against the PS2 source). What differs is handled in the policy:

* **Controls the PS2 dispatcher cannot execute** (crash or assert, never silent): group 6 (`F5 C1`: the table entry is `{NULL, 1024}`, a null handler call), any index above the group's count (the **spillover selectors** `F1 0A`, `F1 0B`, `F1 2F`, `F1 31`, `F1 3F`, `F2 14`, ... assert), index 0 and index 8 of a group (null slots: `F2 08`, `F4 20`). All of these occur **only in the 688 banks of the common archive** (`data.cpk` without a `data_e.cpk` override: the "alternate vocabulary" of bmd-control-codes.md, `F2 08 FF FF F1 3F` prefix, Japanese text) and in `F5 C1` (274 uses, two banks of the English view, `commu/msg_poem.bmd`).
* **Controls whose PS2 handler is the same slot but whose operands name Golden-only data** (flag ids, community ids, item ids above the PS2 tables, scene resources): admitted by operand domain (§5) or refused by exact tuple.
* **`F1 41` (reset)**: the PS2 writes reveal speed (`intensity`) 20 and height 32; Golden writes 40 and 32. **Kept** (the PS2 value): text is revealed at the PS2's pace. The speed formula differs too (PS2 `speed * 32 / (advance + spacing)`, Golden `speed * 64 / ...`), so no constant can be carried over without a witness; labelled deviation.

### What the English text uses (`controls` in the map)

English-view usage and PS2 usage (the 751 PS2 banks use 26 distinct codes; Golden's English text uses 29, 25 of which the PS2 data uses too; the other four are `F2 87`, `F3 06` and `F5 47`, whose slots exist on the PS2, and `F5 C1`, which has none):

| Code | PS2 handler | English uses | PS2 uses | Action |
|---|---|---:|---:|---|
| F1 21, F1 24, F1 25 | `26E910`, `26EBA0`, `26EBE0` | 96,596 / 2,166 / 2,448 | 47,215 / 1,298 / 2,296 | keep (F1 25: the line to the next LF must be shorter than 0x80 bytes: the PS2 copies it into a 128-byte buffer unbounded; all 2,448 are) |
| F1 41, F2 05 | `26EF00`, `26E6D0` | 109,870 each | 56,541 each | keep (the envelope of every page) |
| F2 01 | `26E4C0` | 12,779 | 5,809 | keep, operand 0..3 (the values both games use) |
| F2 04 255, F2 22, F2 23 (FFFF), F2 26 (FFFF), F3 06 | `26E630`, `26E940`, `26EA50`, `26ED00`, `26E700` | 16, 45, 738, 161, 3 | 13, 1, 111, 114, 0 | keep (timing and pacing; F2 22's operand 30 is Golden's, the handler stores the wait) |
| F1 81/82/83 | `26FBA0..26FCA0` | 325 / 1,474 / 1 | 15 / 653 / 3 | keep (protagonist name parts; F1 83's order differs by language on Golden, the PS2 joins second, space, first) |
| F2 44 | `26F1E0` | 3,998 | 2,937 | keep, slot below 32 (the PS2 has 32 slots) |
| F2 87, F4 87 | `270390` | 328 / 2,671 | 0 / 1,281 | keep (the PS2 settle handler takes no operand) |
| F5 86 | `270100` | 16,630 | 5,987 | keep (the same request key as Golden's `0x2C58B0`: `(a << 16) | (b << 8) | variant`; the V*.AFS partitions are served by the VFS) |
| F5 61 | `26F860` | 4,650 | 847 | keep kinds 1 and 3 (voice cue, stop); kind 5 (a Golden ambience channel, 11 uses) is a no-op on the PS2: neutral |
| F4 45, F4 84 | `26F2C0`, `26FD90` | 1,552 / 1,342 | 218 / 1,029 | keep for item ids below 1,536 and the pseudo entry 4151 (the PS2 item tables); id 2346 (2 uses) is refused |
| F3 42, F3 85 | `26EF60`, `26FFF0` | 4 / 8 | 4 / 10 | keep only the operand tuples the PS2 data uses too (`(1,1770..1775)`, `(1233,1)`, `(4151,1)`) |
| F3 A8, F4 AD | `270B80`, `270CA0` | 170 / 110 | 131 / 78 | keep `(0,10)` and community 50..60; `F4 AD (2,5,901)`, `(8,5,902)`, `(24,5,901)` (communities 901/902, Golden-only: 6 uses) refused |
| F3 88, F6 89 | `2703D0`, `2704F0` | 2,075 / 2,180 | 565 / 559 | **neutral**: the resource, icon and motion index spaces are Golden's (`900` is a Golden-only resource) and unproved on the PS2 scene tables; the PS2 spawns these tasks at text build time (`mode 0`) |
| F5 47 | `26F5E0` | 5 | 0 | **refuse**: flag ids 5685..5689 exceed the PS2 flag area (the handler runs in mode 3 and writes `datSetFlag(table + offset)`) |
| F5 C1 | none (group 6) | 274 | 0 | **neutral** (callback and sub-operation meaning is OPEN X0; the PS2 would call a null handler) |

"Neutral" means rewritten **in place to the same-size no-op**: the control's first two bytes become `F0|words, 05` (group 0 slot 5: the PS2's `frFontCommandPostIntensityNoop`, Golden's own no-op slot), operands untouched, so no length, pointer or alignment changes. The PS2 builder then still starts a new run at that point, as it does after any control. The effect of a neutralised control (an emotion icon, a motion, an ambience cue, a speed override) is **absent** in stage A; that is the honest cost, and it is counted (4,509 neutralised controls in 2,458 dialogs).

## 5. The stage-A admission list

Per **dialog** (all pages and the speaker name are checked before the PS2 engine binds, as the native preflight does): the dialog is shown through the PS2 engine unless one page (or its speaker text) holds a refusal.

**Admit as is** (the PS2 handler runs on the page): `F1 21`, `F1 24`, `F1 25` (line below 0x80 bytes), `F1 41`, `F2 05`, `F2 01` (0..3), `F2 04` (255), `F2 22`, `F2 23` (FFFF), `F2 26` (FFFF), `F3 06`, `F1 81/82/83`, `F2 44` (slot < 32), `F2 87`, `F4 87`, `F5 86` (flags operand 1), `F5 61` (kinds 1, 3), `F4 45` and `F4 84` (item id below 1,536 or 4151), and the guarded tuples above of `F3 42`, `F3 85`, `F3 A8`, `F4 AD`; text pairs with glyph index below 504 (`0x20..0x7E` ASCII; the adapter's blank space of §3); the record kinds 0 and 1 and zero-page records (no draw).

**Neutralise** (same-size no-op, effect absent): `F5 C1`, `F3 88`, `F6 89`, `F5 61` kind 5.

**Refuse by exact name** (the dialog is not shown; the consumer reports `pending:BMD-<reason>` with the bank, dialog, page and byte offset): a control not in the lists above or outside its operand domain (`<code>:operand-domain`, `<code>:arity`, `<code>:unlisted-control`, `<code>:ps2-dispatch-assert` for selectors above a group's count), `F5 47`, a glyph pair with index `>= 504` (`glyph-<index>`) or `>= 0xC080` (`font-slot-8`), a malformed token or a page that runs out before its NUL or `F1 21` (`unterminated`, `control-span`, `pair-trail`, `byte`), a speaker outside the name table or a window slot `>= 32` (`speaker-index`, `speaker-slot`), a speaker name with a refused glyph (`speaker-text`), and an `F1 25` line of 0x80 bytes or more or without LF (`F125:copy-line`).

Coverage of the English view (`english` and `banks` in the map; counts are occurrences, the same bank can appear in several containers):

| | Dialogs | Share |
|---|---:|---:|
| unchanged | 48,509 | 93.7 % |
| neutralised (4,509 controls) | 2,458 | 4.7 % |
| refused: glyph `>= 504` (Japanese kanji pages) | 792 | 1.5 % |
| refused: speaker name text | 15 | |
| refused: `F4 AD` Golden-only communities / `F4 84` item 2346 | 5 / 2 | |
| **total** | **51,781** | 98.4 % shown |

573 of the 665 English banks are admitted entirely. The common archive (688 banks, Japanese vocabulary) is **not** admitted: 10,024 of its 10,439 dialogs are refused (the `F2 08`/`F1 3F` prefix is a null-slot call on the PS2, kanji everywhere); the 415 clean ones are pure kana/ASCII pages. An English install never reaches those files for text it shows in English; whether any is reachable at all is the same OPEN as in bmd-control-codes.md.

## 6. Where the port hooks this (for the M9 consumers)

1. **Record guards** (`p4_golden_message_native_require`, `_row_require`, `config/mirror_fixes.txt` M9 sites): replace "refuse every control" by: open the record as now (`p4_golden_message_open_guest`: the guest form is relocated, spans from absolute addresses, `parse_bank(data, address)`), **adapt the whole bank once** (idempotent, size-preserving, so it may simply run at every bind), then run the dialog's scan: a refusal logs `pending:BMD-<reason> consumer=... message=... page=... offset=...` and refuses exactly as today; otherwise return 1 and let the PS2 engine continue. Nothing is copied and no pointer changes.
2. **Raw streams** ([text-gate-t0-raw-streams.md](text-gate-t0-raw-streams.md), the eight `p4_golden_font_native_require` sites): a stream in a Golden asset buffer is admitted when the scan of its span passes (it is a page, a speaker name or a label of an adapted bank), with the adapter font bound. PS2-authored streams are admitted as that document says.
3. **The preflight rule table** (`golden_message_runtime.c`): after adaptation a page contains only the admitted codes plus the neutral family `F1..F5 05`; add `F1 05 .. FF 05` (group 0 slot 5, any size) to the admitted set of the native preflight if that preflight is kept in front of the PS2 engine.
4. **The VFS**: BF files are served as they are (nothing to convert); the font gets the §3 fix.
5. **`p4_golden_message_help_dialog` and the skill/item help wrappers** keep their D6 no-draw semantics; they are different consumers.

**Relation to the b7 route of GoldenStageA-10** (witness `b7a1`: the first event's message 0 admitted, the controls without a PS2 handler dispatch-skipped with their operands consumed, adapter cell 502 blank): dispatch-skipping a control that has no PS2 handler (group 6, spillover selectors, null slots) is the same effect as the in-place no-op of §4 (`p4_golden_text_control_skipped` instead of a rewrite of the page); the two differ only in that the rewrite leaves the guest page text, the preflight and the raw-stream guards looking at the same bytes the engine will execute. What this specification adds to that route, each row with its measured cost in §5: the operand-domain guards of the state-writing and item/community controls, the neutral class for `F3 88`, `F6 89`, `F5 61` kind 5 (controls that have a PS2 handler but whose operand spaces are Golden's), the refusal of `F5 47`, the glyph and font-slot bound (`>= 504`, `>= 0xC080`), the `F1 25` length bound (128-byte buffer), and the speaker domain. A page the skip route admits and this policy refuses is a page whose PS2 handler would run on Golden-only ids.

## 7. Deviation rows for `golden-stage-a-deviations.md`

* Golden dialogs are shown by the **PS2 message window engine** (window styles, artwork, positions, reveal speed 20, colour table and kerning of the PS2), not Golden's native presentation; the English dialogs of the install are admitted as in §5 (98.4 % of 51,781 dialog occurrences). **Replaced by**: the native Golden text window and font path (Q0/T0).
* Text is drawn in the 32 x 32 adapter font: glyphs `0..503` only (ASCII, kana, JIS symbols, Golden's Greek and the few Golden-only punctuation glyphs `340..503`); dialogs with kanji or other glyphs `>= 504` (792 of the English view: untranslated Japanese pages) are refused by name. The ASCII space is a blank glyph 502 with the PS2's metrics.
* Controls neutralised (effect absent): `F3 88` emotion icons, `F6 89` motion requests, `F5 C1` group-6 sequences (reveal-speed and effect callbacks), ambience cue `F5 61` kind 5.
* Item names (`F4 45`, `F4 84`) are the **PS2 item name table's** for ids below 1,536 and 4151; Golden-only item ids are refused.
* Voice banks and cues (`F5 86`, `F5 61`) go through the PS2 handlers and the V*.AFS partitions the VFS serves; data-flag and community writes (`F3 42`, `F3 85`, `F3 A8`, `F4 AD`) run only for the tuples the PS2 data also uses.

## 8. Not verified here

* **No runtime witness.** Everything is static: the PS2 handlers were read from the decompilation, the data from the install. That the adapted records draw (window artwork, reveal, page advance, choice cursor, voice start) in the hidden boot is the first check for GoldenStageA-10; the experiment of the last witness (`EXPERIMENT: Golden message 0 passed ... move direct length=0 ... idles`) shows the engine accepts the record without a crash, and that the page text was not drawn is consistent with the space defect and the missing window artwork, not proven to be either.
* Reveal pace: PS2 20 against Golden 40 with different step formulas; no unit conversion is claimed.
* `F5 86` bank numbers and `F5 61` cue numbers name Golden's partitions; the V*.AFS route serves partitions by Golden's member numbering (`v101001.awb` served and opened in the witness), not checked per line.
* `F2 01` palette 0..3: the PS2 colour table draws the colours, not Golden's.
* The item name table behind `datGetItemNameId` is the PS2's; ids between 1,536 and 4150 other than the listed ones are refused conservatively.
* The common archive's alternate vocabulary is refused, not interpreted (bmd-control-codes.md D0..D3 stay OPEN).
* The scan is per dialog; a page the PS2 engine reaches through another consumer (labels, help texts) uses the raw-stream route of §6.2 and the same `scan_span`.
