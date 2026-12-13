# Golden BMD control-code execution

## Status

**54/54 observed variants are accounted for**, preserving the original M8b
33-row census separately from M9's 21 embedded-BF additions. This is not a
claim of 54 complete runtime implementations. **Steam dispatch identity is
paired for 36 in-array variants**, including both original arity anomalies.
Eighteen selectors still lack a compatible intended dispatch path. Do not
infer full Steam/Switch body equivalence from paired identity. The
machine-readable companion is
[bmd-control-codes.json](bmd-control-codes.json). OPEN is a required refusal
boundary, not permission to skip a token or substitute guessed text.

The census contains controls that do **not** fit the inspected native dispatch
table, and controls whose encoded arity disagrees with its handler. They are
retained individually, not silently discarded as unused or assigned familiar
Atlus command names. Their runtime reachability/translation is OPEN.

## Sources

This is a static clean-room research specification, not implementation code.
No game, emulator, or Golden executable was executed. No `.arch` bytes were
decoded. No game text, extracted asset, or executable payload is included.

* **CENSUS:** committed M8b `911240c4b90528ab04d79add8a7c609fd385d740`,
  `docs/golden_mode/text.md`, plus its owner-local
  `<scratch>/GoldenM8b-evidence/corrected/parse-receipt.json`, SHA-256
  `d9bdc8cc721815332f5ce741ade528cfa38ea40b30ced4a8888546903b5d1525`.
  The receipt measures 709 BMD/MSG objects and 217,372 control occurrences,
  including nested and locale duplicates. Counts are not execution frequency.
* **M9-CENSUS:** `<scratch>/GoldenM9-evidence/control-usage-summary.json`,
  SHA-256 `306b0a335a27fba2567194d6afe997e15579e0a4ebd2f209bc91735f26decd5c`,
  and detailed per-message `control-usage.json`: 709 BMD objects plus 9,473
  embedded BF banks, 3,803,033 occurrences, 54 variants. The summary's counts
  are evidence; its copied OPEN lists predate this spec's Steam-pair closure.
* **PS2:** `SLUS_217.82`, SHA-256
  `f90675b8a38138ddb5dc5cdf641550f41800fcb86bb499c586073e964fb41836`,
  and the Persona4-Decompilation source (read through the existing
  `GoldenCharts-wt/decomp` checkout). Function addresses below identify the
  source independently of later symbol renames. Principal files are
  `src/frFont.c`, `src/fmGslCont_inferred_0026e350.c`,
  `src/frFont_inferred_0026fba0.c`, `src/frFont_inferred_0026fd90.c`,
  `src/frFont_inferred_00270100.c`, `src/itfMesManager.c`, and
  `include/fr_font_objects.h`.
* **NSO:** owner's Switch 1.2 `main.nso`, SHA-256
  `854c7a1e33de1619abf009fa7f32b8c012960d685c8bf1bf99a92a6a4d0bda1c`.
  Native addresses use base `0x7100000000`. Existing mapped image SHA-256
  `3ca371347fed826c5e8d110cbbe7388ca894bee185fa8db0abdb75dc36805637`.
  Romwright analyses/worker decompilations were supplemented by direct ARM64
  disassembly of the dispatcher and argument decoder. Local evidence lives in
  `<scratch>/GoldenRE-notes/7100*-l0c04.txt`,
  `bmd-arm-2d42c0.txt`, `bmd-arm-2c9560.txt`, and
  `bmd-evidence-receipt.json`.
* **STEAM:** build 10836033 `P4G.exe`, SHA-256
  `f327c7669e6cac72aaf355181b1e51ed12fdee4d71709fc1802dbf0da70546e`.
  Addresses below are RVAs. The `.shared` scanner `0x453C00` supplies the
  actual RIP-relative dispatch root at `0xAB6FD0`, paired below. Its descriptors
  and pointed-to arrays were read as data; only `.shared` instructions were
  disassembled. Protected handler transfers were recorded without following
  `.arch`. The generic text-entry transfer `0x453880 -> 0x27673530` is separate
  and was not used to assign per-command identities.

## Container

This spec consumes bounded M8b control tokens, not arbitrary byte searches.
A variant key is the two leading bytes, independent of its argument values.
For bytes `s t`, `s` in `F1..FF`:

```
word_count = s & 15
argument_words = word_count - 1
encoded_bytes = 2 * word_count
group = t >> 5
index = t & 31
command = (s << 8) | t
```

Arguments occupy consecutive byte pairs immediately after `s t`. The parser
must skip the whole declared argument span even when it contains zero or
command-looking bytes. The native interpreter also recognizes `F0`; it is
not in this census and its negative argument count is not a valid M8b token.

**Operand decoding is not a raw little-endian u16.** For pair `(lo, hi)`, the
observed native decoder computes:

```
U(lo,hi) = ((lo - 1) & 255)
         | ((hi == 255 ? 0 : ((hi - 1) & 255)) << 8)
S(lo,hi) = sign_extend_16(U(lo,hi))
L(lo,hi) = (lo - 1) & 255
```

`a0`, `a1`, etc. below denote successive decoded pairs. `U`, `S`, and `L`
are specified separately because several handlers intentionally ignore a
pair's high byte. For example `01 FF` and `01 01` both decode to U=0;
`FF FF` decodes to U=254, **not** -1. `F2 05 FF FF` is a no-op because its
handler ignores its argument, not because FF FF is a universal reset value.
Evidence: PS2 `frFontCommandSetPalette` `0x0026E4C0`; NSO
`0x71002C9560` (including instructions `0x71002C9580..0x71002C95B8`).

## Records

### Dispatch and execution context

**Switch-only:** interpreter `0x71002D4200`, dispatch
`0x71002D42C0..0x71002D434C`, obtains the table root through GOT
`0x7100881050`, whose relative relocation targets `0x71007A0840`.
Seven 16-byte descriptors contain a handler-array pointer and a 32-bit count.

| Group | Handler table | Count (array length) |
|---:|---|---:|
| 0 | `0x71007A06A0` | 8 |
| 1 | `0x71007A06E0` | 8 |
| 2 | `0x71007A0720` | 8 |
| 3 | `0x71007A0760` | 2 |
| 4 | `0x71007A0770` | 10 |
| 5 | `0x71007A07C0` | 14 |
| 6 | `0x71007A0830` | 2 |

Slot zero is null in each array. Handler addresses in the variant table are
relative-relocation addends, not guessed symbol matches. The native diagnostic
compares `index > count`, not `index >= count`; it does not make an index equal
to the array length safe. Its callee `0x7100349960` is just `RET` in this NSO,
so the diagnostic does **not** stop dispatch. Group 7 is diagnosed separately.
The zero-selector check tests the **whole second byte**, not every group's
zero index. PS2 dispatch is
`frFontBuildText` `0x002740B0`, with six 8-byte descriptors at `0x0063BA00`;
PS2 groups 0..5 have the same array lengths. PS2 handler tables start at
`0x0063B930`, `0x0063B950`, `0x0063B970`, `0x00763818`, `0x0063B990`,
`0x0063B9C0`. Group 6 is Golden-specific relative to that PS2 table.

The following names are **offset labels**, not a promised public ABI:

| Switch context offset | Observed use / PS2 analogue |
|---|---|
| +00 / +04 | x / y; PS2 same offsets |
| +08 | duration/depth input; PS2 +08 |
| +0C / +0D / +0E | font style / palette byte / effect; PS2 same offsets |
| +0F | reveal/intensity byte; PS2 same offset |
| +10 | stream pointer; PS2 32-bit pointer +10 |
| +18 | current run pointer; PS2 +14 |
| +20 | stream position, advanced before dispatch; PS2 +18 |
| +24 / +25 | pending-run / pending-position bytes; PS2 +1C / +1D |
| +26 | run threshold/height halfword; PS2 +1E |
| +28 | explicit colour word (Golden extension) |
| +30 / +38 | group-6 callback / user data |
| +40 / +48 | pre-dispatch observer / user data |

Global mode M is the word at `0x7104A82878`; execution state E is the word at
`0x71007AE6CC`; audio/deferred value A is `0x71007AE6C4`; pending flag P is
`0x7104A82868`; language index comes through GOT `0x7100880540`. Do not
collapse these distinct globals. Some handlers accept M=0 or 4; others only
M=0 or M=1. PS2 has related but not identical mode guards.

The dispatcher first invokes the optional observer with `(context, command,
user_data)`, then invokes the table handler with `(command, context)`. After
the handler returns it advances the current position by `2*argument_words`;
this is in addition to any position change made by the handler. Nonzero
return ends this build pass, **after** that argument advance. Zero return
sets +24 to 1 if it was zero. A later glyph/pending-work operation flushes
those pending settings. NUL also ends a pass. Neither fact proves a complete
UI page-resume or selection protocol. Evidence: NSO dispatcher above; PS2
`frFontBuildText` `0x002740B0` and `frFontUpdateTextWork` `0x00273F70`.

### Steam per-command dispatch pairing

**Paired code evidence:** scanner `0x453C00`, especially
`0x453C58` (`lea rbp,[rip+0x663371]`), establishes descriptor root
`0xAB6FD0`. At `0x453C98..0x453CB9` it computes group/index from the
command and calls `descriptor[group].handlers[index]`. Its argument skip
at `0x453CC3..0x453CD1` is exactly twice the declared argument-word count.
PS2 lineage is `frFontRunScript` `0x002746E0`; corresponding NSO dispatch
is `0x71002D42C0..0x71002D434C`. Unlike NSO, this Steam scanner performs no
group-count assertion before the indirect call.

| Group | Steam array RVA | Count |
|---:|---|---:|
| 0 | AB7080 | 8 |
| 1 | AB70C0 | 8 |
| 2 | AB7040 | 8 |
| 3 | AB5D68 | 2 |
| 4 | AB6F80 | 10 |
| 5 | AB7100 | 14 |
| 6 | AB5CA8 | 2 |

| Variant | Steam handler RVA | Paired NSO handler | Protected transfer, if direct |
|---|---|---|---|
| F1 04 | 44BD00 | 71002C9610 | shared body |
| F1 21 | 44BE70 | 71002C9730 | jump 271BDD30 |
| F1 24 | 44C050 | 71002C9970 | shared body |
| F1 25 | 44C080 | 71002C9990 | shared body |
| F1 41 | 44C2B0 | 71002C9C20 | jump 271EDF00 |
| F1 81 | 44CCC0 | 71002CA830 | shared body |
| F1 82 | 44CE20 | 71002CA9C0 | shared body |
| F1 83 | 44CF80 | 71002CAB50 | shared body |
| F2 01 | 44BC30 | 71002C9560 | shared body |
| F2 02 | 44BCA0 | 71002C95D0 | shared body |
| F2 05 | 44BD40 | 71002C9640 | jump 270F54A0 |
| F2 07 | 44BDD0 | 71002C96B0 | shared body |
| F2 23 | 44BF70 | 71002C9830 | jump 271CDF20 |
| F2 44 | 44C430 | 71002C9DE0 | shared body |
| F2 A7 | 44E360 | 71002CB880 | shared body |
| F3 06 | 44BD60 | 71002C9650 | shared body |
| F3 88 | 44D890 | 71002CB360 | shared body |
| F4 45 | 44C4F0 | 71002C9F90 | shared body |
| F4 84 | 44D0B0 | 71002CAD80 | shared body |
| F4 87 | 44D5B0 | 71002CB2D0 | jump 272F9F50 |
| F5 61 | 44CA70 | 71002CA600 | jump 27224CE0 |
| F5 86 | 44D350 | 71002CB0F0 | jump 2725C940 |
| F5 C1 | 44E9A0 | 71002CBBC0 | shared body |
| F6 89 | 44DBF0 | 71002CB440 | jump 274054F0 |

For the eight direct protected transfers, the paired NSO body is the
permitted standing-rule semantic source; no protected instructions were
decoded. For ordinary shared bodies, the table proves identity, not automatic
body equivalence. Local metadata: `bmd-steam-pairs.json`; direct transfer
windows: `bmd-steam-44bd40.txt`, `bmd-steam-44be70.txt`,
`bmd-steam-44bf70.txt`, `bmd-steam-44c2b0.txt`, `bmd-steam-44ca70.txt`,
`bmd-steam-44d350.txt`, `bmd-steam-44d5b0.txt`, `bmd-steam-44dbf0.txt`.

**Concrete Steam/Switch difference:** position handler `0x44BDD0`
checks unsigned M<1 (`0x44BE4D..0x44BE54`), so only M=0 writes x/y.
NSO `0x71002C96B0` accepts unsigned M<2 (M=0 or 1). Both bodies read
four argument bytes despite F2 07 declaring only two.

**Exact read extents are closed, not guessed:** F1 04 declares zero operand
bytes. Steam `0x44BD1E..0x44BD2C` reads exactly cursor byte +0 and stores
that byte minus one at context +0F; NSO `0x71002C9624..0x71002C9634`
does the same. Neither body reads a second byte for this operation. F2 07
declares two operand bytes, but Steam `0x44BDE5..0x44BE48` and NSO
`0x71002C96B0` read cursor bytes +0,+1,+2,+3 and decode two signed pairs.
The separate unresolved question is why the twelve-code corpus vocabulary
would reach these ordinary-table entries at all; changing the token length
to hide that format mismatch is not authorized.


### Common-archive alternate-vocabulary boundary

All eleven anomalous variants (nine dispatch gaps plus F1 04/F2 07) occur
only in **151 `data.cpk` objects** in CENSUS, and in no locale CPK object.
Those 151 objects collectively use exactly these twelve variants:
F1 04, F1 0A, F1 0B, F1 2F, F1 31, F1 3F, F2 02, F2 07,
F2 08, F4 20, F5 1F, F6 3C. None of the normal F2 05/F1 41 envelope
occurs in that object subset. This is measured vocabulary separation,
**not proof that these objects are unreachable or that a legacy interpreter
exists**.

Four representative members were independently read from the install and
SHA-256 checked against CENSUS: `comumsg00.bin::comumsg00.bmd`,
`nm004_001.bmd`, `nm004_010.bmd`, and `nm006_011.bmd` under
`data.cpk::field/script/`. They all have MSG1/version-2 headers and one or
more pages, so the inspected header version does not distinguish their
control vocabulary. Their page prefixes begin F2 08 FF FF and, except the
first example, F1 3F. No text is reproduced. Metadata receipt:
`bmd-anomalous-bank-metadata.json`.

The exact physical slot reads of the ordinary scanner are below. They include
out-of-array spillovers and null slots; F4 20's reserved slot is in-array:

| Variant | Steam slot RVA | Stored Steam pointer RVA | NSO slot / stored value |
|---|---|---|---|
| F1 0A | AB70D0 | 44BEA0 | 71007A06F0 / 71002C9750 |
| F1 0B | AB70D8 | 44BF70 | 71007A06F8 / 71002C9830 |
| F1 2F | AB7138 | 44E360 | 71007A0758 / 71002CA4D0 |
| F1 31 | AB7148 | 44E6A0 | 71007A0768 / 71002CA600 |
| F1 3F | AB71B8 | 1E417A20 (non-shared data) | 71007A07D8 / 71002CB640 |
| F2 08 | AB70C0 | null | 71007A06E0 / null |
| F4 20 | AB70C0 | null | 71007A06E0 / null |
| F5 1F | AB7178 | 1E416E20 (non-shared data) | 71007A0798 / 71002CB060 |
| F6 3C | AB71A0 | 1E417000 (non-shared data) | 71007A07C0 / null |

Evidence: the two actual dispatch roots and serialized pointer relocations,
recorded in `bmd-outside-array-slots.json`. Steam would attempt the listed
Steam values **if the unfiltered ordinary scanner reaches the tag**. The
Steam and NSO physical values differ for some slots; the NSO-derived
spillover contracts below are not a claim that those Steam pointers have
the same target. No `.arch` target was followed.

### Additional scanner and producer closure

**Scanner path, not a window/resume implementation.** NSO
`0x71002D1C70..0x71002D1F90` uses the same descriptor root as the text
interpreter. It clears E, temporarily selects its supplied M, and restores
the previous M on return. A nonzero command filter invokes only an exact
matching command; other tags are skipped by their encoded length. With zero
filter it invokes every encountered tag. In both cases F1 21 or F1 24 ends
the scan even when filtered out; a nonzero dispatched-handler result also
ends it. The function returns zero, **not a selected choice/result**.
Steam `0x453C90..0x453CE4` directly proves the same exact filter and both stop
codes; no protected body is needed for that comparison. PS2 lineage is
`frFontRunScript` `0x002746E0` and its mode wrapper `0x002748E0`:
PS2 explicitly stops on filtered-out F1 24, but not on filtered-out F1 21.
Do not substitute that PS2 detail for Golden behaviour. This scanner can
bypass a malformed tag when filtering for a different command; that is not
proof that rendering the same bank is valid.

Captured NSO static references to the descriptor root occur in
`0x71002D0A60` (references `0x71002D0B8C`, `0x71002D0BC8`),
`0x71002D1C70` (references `0x71002D1D38`, `0x71002D1E6C`), and
`0x71002D4200` (reference `0x71002D4288`). These identify additional
ordinary-table consumers, **not an exhaustive proof against an indirect or
upstream alternate path**. Evidence: `bmd-native-producer-lineage.json`,
`71002d1c70-l0c04.txt`, `bmd-arm-349960.txt`,
and `bmd-steam-453ba0.txt`. The diagnostic stub's first instruction is RET;
no stop/abort is inferred from its debug-string call sites.

**Bounded corpus-to-producer exclusion.** Joining M9's detailed usage
receipt to its bank metadata gives exactly **275 distinct banks** containing
any of the 18 incompatible selectors or either arity anomaly: **151 standalone/
nested BMD banks and 124 embedded BF banks**, all in `data.cpk`: 274 under
`field/script/`, plus `field/table/dungeonat_aegis.bf`. Every one contains
F2 08 and F1 04. None has an
identical virtual-path bank in a locale CPK among the 10,182 measured banks.
This is exact path equality after removing the leading archive component,
not a claim about differently named translations. The detailed input's
SHA-256 is
`457678db8bc74d3166375512b7d372cf07dfdf18a93990b4f422bd5236d53df2`.

The affected names split into 37 `comumsg*.bin` nested banks, 105 `nm*.bmd`,
111 `ns*.bf`, one `npccomu.bf`, 12 `dungeonat*_aegis.bf`, and nine
`ns033_001_.bmd`/`ns034_*.bmd` banks. Names alone do not establish their
origin, compatibility, or non-reachability.

Four concrete Switch request producers format the following names, then call
`0x7100397D20`; none can emit an affected bank's resource name:

| Switch producer | Format(s) | PS2 code/format lineage |
|---|---|---|
| `0x71001E6940` | `field/script/n%03d_%03d.bf`, or `_yoru.bf` when `0x71000C9D50()==5` | `NpcTable_RequestSecondaryTable` `0x0015CCC0`, format `0x005F07F0` |
| `0x71001DB430` | `field/script/f%03d.bf` from a u16 input | `FldHbnOpenScript` `0x001601E0`, format `0x005F11B0` |
| `0x71001E6C60` | `field/script/comu%02d.bf`; requests only for unsigned id `<0x83` | `NpcTable_RequestBlockTable` `0x0015D100`, format `0x005F0850` |
| `0x71001CF920` | `field/script/dungeon%02d.bf` | PS2 `0x0015C590`, format `0x005F0740` loaded at `0x0015C5A4`, `sprintf` call `0x0015C5A8`, request call `0x0015C5D0` |

The first two Switch producers return 1 without requesting when
`0x71001EB1F0()!=0`. The bounded exclusion allows arbitrary decimal widths
and signed values, so it does not depend on assuming field/id ranges.
PS2 lineage is from `src/Kosaka/Field/k_fldNpcTable.c`,
`k_fldHBN.c` and the original ELF; PS2 differs in request/existence guards,
which are **not** transferred to Golden. Switch producer bodies are the
four address-named `7100*-l0c04.txt` receipts; literal addresses and PS2
references are in `bmd-native-producer-lineage.json` and
`bmd-ps2-producer-instructions.txt`.

The highest-use F2 08 banks are `ns007_002.bf` (2,524 occurrences),
`npccomu.bf` (2,378), `nm007_002.bmd` (1,945), `ns004_010.bf` (689),
and `nm007_003.bmd` (442). Per-code affected bank counts and BMD/BF
occurrence splits are in the companion JSON. The reproducible local joins
are `bmd-closure-usage-proof.json` and `bmd-producer-exclusion-proof.json`.

**Page-entry and BF-string bounds.** A separate hash-checked reparse of all
275 affected banks finds 16,374 pages, every one beginning with F2 08.
Every measured occurrence of the 18 selectors and both arity anomalies is
at or after that page's first F2 08 in the bounded token walk. This is
lexical ordering, not execution dominance: a caller may start inside a page,
filter the prefix, translate it, or use another interpreter. F2 08 itself
still has no established safe ordinary dispatch. The script and receipt are
`<scratch>/GoldenRE-notes/bmd_page_dominance.py` and
`bmd-page-dominance-proof.json` (SHA-256
`49d1375e68c81cb4a65f28d630672ec42899957deaefcfe70127a0e5743e5259`);
the receipt records no parse or census-count errors.

An independent scan of the type-4 string sections of 9,469 hash-checked
`.bf` source objects from M9's source inventory found no case-insensitive
literal occurrence of an affected resource basename. It also found no
percent-format string containing `.bf`, `.bmd`, `.bin`, `field/`, or
`script/`. There were 9,469 string sections and no scan errors. This is
limited to those source objects and literal section bytes: it does not rule
out computed strings, names in other assets, archive indexing, or native
requests. The 9,469 source objects are not the 9,473 embedded message banks
counted above. Evidence: `<scratch>/GoldenRE-notes/bmd_bf_filename_graph.py`
and `bmd-bf-filename-graph.json` (SHA-256
`6c14e037dfc4c8f9ad2817af6ba2c0971fc34a0ba190587c6bff43b691d55be8`).

**Decoded-resource name census (not reachability).** Of the 275 affected
bank paths, 274 are under `data.cpk::field/script/` and one under
`data.cpk::field/table/`; their bank hashes have 94 distinct values. None
of their parent or bank basenames matches the 16 distinct affected PS2
bank basenames in the bounded PS2 census. A decoded search of 161,134
unique inventoried CPK-member paths across all installed CPKs checked each
object hash and found 74 affected-name/stem matches, all inside the 37
`comumsg*.bin` containers themselves. The four case-insensitive duplicate
path collisions were independently rescanned as eight objects, with no
matches. The initial walk also encountered 504 recognized children absent
from the sealed inventory; a second recursive scan covered all 504 with
verified root hashes, no hits, no unmatched children, and no errors.
The original 504 exceptions and four collisions must not be ignored when
reproducing the first scan. Raw CPK, NSO, non-`.arch` PE sections and
loose resources were searched separately. CPK TOC names and the
`comumsg` internal names are structural occurrences, not proof of a
runtime request. No numeric or generated-name reference census is claimed,
and this is **not** a DEBUG-UNREACHABLE admission for any of the 275.

Scratch evidence and SHA-256: `bmd-decoded-resource-refs.json`
`060d774b18c80636a9efe8364211e7deb0003b82cab9b62b1197f85ee8d15fb6`;
`bmd-missing-child-refs.json`
`2e53bc11bbcf91e2b916798586dd44bc6cc2cfcff8fc5497c7405c716a47a5be`;
`bmd-duplicate-resource-refs.json`
`cabb8e94d7fbaeb1966523bac952d0940e9ff5beb076511074b4228b0e13e19c`;
`bmd-raw-resource-refs.json`
`3599cae0eb93de52c0d8e3cdd3f74a6df763e8325faefcbe7fa6c44867989c3e`;
`bmd-reachability-classes.json`
`155c19cf90f29767bebaeeaa1bc0c64848e1a74df8896ce85a2190b1296cba08`.
The relevant producers are `bmd_decoded_resource_refs.py`,
`bmd_missing_child_refs.py`, `bmd_duplicate_resource_refs.py`, and
`bmd_raw_resource_refs.py` under `<scratch>/GoldenRE-notes/`.

**Per-selector ordinary-dispatch refusal.** The committed specification
`cc99d812f11e4098f18f243439f4806e1fea2ad3` reports a selector operand census
of 275 affected banks with zero join errors. Its per-occurrence argument
bytes are not reproduced here; no retail argument payload is shipped.
Bank counts include embedded BF message sections and nested BMDs.

NSO `0x71002D42D0..0x71002D4334` advances the cursor by two for the
selector, checks `index > count` (not `>=`), and calls the diagnostic RET
stub on the checked invalid cases before continuing. It loads the indexed
pointer and executes `BLR` without a null test. Only **after the callee
returns**, `0x71002D4338..0x71002D4348` adds
`2*((first_byte & 15)-1)` operand bytes to the cursor. Thus encoded
length is derivable, but a null call does not perform a no-op or reach this
post-call advance. An unfiltered call through a null slot attempts execution
at address zero; this is a fault path, not an admitted handler. A filtered
scan may instead skip a nonmatching selector; that does not establish its
unfiltered semantics.

**Page-entry and bound cross-check.** PS2 `itfMesWindowBuildRow`
`0x00279780` selects `texts[index]` and passes that pointer unchanged through
`frFontBuildTextSimple` `0x00274570` and `frFontBuildTextFull`
`0x002745C0` to `frFontBuildText` `0x002740B0`. The last function skips
four bytes only when the first byte is below F0 **and** byte 1 is 05; an
F2 08 page prefix does not meet that condition. Its inline command path
calls `group->handlers[index]` without a null guard. This is the PS2
reference path, not proof every Steam bank uses this window.

The corresponding NSO page builder `0x71002D9680` loads the selected
page pointer into x6 at `0x71002D96BC..0x71002D96C0` and passes it
unchanged to `0x71002D1BF0` at `0x71002D96F8`; that wrapper forwards it
to `0x71002D0A60`. At the latter's two inline command sites, the
indexed-pointer load is followed by an unconditional indirect call
(`0x71002D0C8C..0x71002D0C98` and `0x71002D0F80..0x71002D0F8C`).
The filtered scanner's calls at `0x71002D1DC0..0x71002D1DCC` and
`0x71002D1F14..0x71002D1F20` also have no intervening null check.
The `CBZ` at `0x71002D0C40` checks a separate observer callback, not the
handler pointer. These observations do not exclude another consumer or
earlier transformation.

**Converted-bank reader investigation (bounded).** NSO `0x71002DFF50`
validates `FLW0`, iterates 16-byte section entries, and forms the nonempty
kind-3 message section as BF base plus the stored offset. It passes that
pointer in x5 to `0x71002E0370`; `0x71002E03D4` saves x5 and
`0x71002E0640..0x71002E0658` reloads it unchanged into x0 for
`0x71002D8240`, which calls `0x71002D8440` to convert the bank and install
it. PS2 `scrCreateProcedureWork` `0x0029D660` and `scrCreateWork`
`0x0029D2F0` corroborate the section role. This establishes a script-to-bank
route, not every Steam bank's field file-request or reachability.

NSO `0x71002D6630` selects converted kind-0 records for `0x71002D9680`
and kind-1 records for `0x71002D7370`. The latter uses `0x71002D1C70`
for choice filtering and `0x71002D9960` for row layout. The kind-0 page
reader calls `0x71002D1BF0` with the selected pointer unchanged; its
optional later control scan tail-calls `0x71002D1C70`. Other observed
selected-page consumers are `0x71002DA150` (through `0x71002D0A20` to
`0x71002D0A60`), `0x71002DB1C0` (through `0x71002D1BF0`),
`0x71002DB410`/`0x71002DB4C0` (filtered `0x71002D1C70`), and
`0x71002DB610`/`0x71002DB8F0`/`0x71002DC220` (`0x71002D0A60`).
`0x71002DBA60` uses `0x71002D0A60` for choice-row layout, and
`0x71002DA320` passes the selected page or choice row to `0x71002D1C70`.
Two callers of `0x71002DC220`, `0x710014CD54` and `0x710014CE7C`, lie
in a function with NSO `event/evtScript.c` provenance; another caller,
`0x7100204AD4`, lies in a function with `font/fntTelop.c` provenance.
These caller contexts do not prove that a particular field NPC bank is
requested.

`0x71002DB560` supplies a page to a callback-filtered inline
`0x71002D1F90`-style scan, which can advance over nonmatching commands
without dispatching them. `0x71002DBE60` uses `0x71002D1F90` to locate
F125/F124, then renders extracted/name text via `0x71002D1BF0`; it is not
evidence of a general alternate page renderer. A candidate search over
captured instructions at `0x7100200000..0x7100400000` looked for a
halfword load at +0x18/+0x1A followed within 40 instructions by a
+0x20/+0x28 or scaled-eight pointer load: 19 candidate functions, 13 in
the message manager. A separate local ADRP+ADD search found 64
bank-pool-base references in 62 functions. These syntactic searches do not
exclude different layouts, indirect aliases or other consumers.
The scratch census `bmd-page-reader-census.json` SHA-256 is
`709871cf887d2b04688c419ad1fbb9847e7728d2439845e88fdce3978e659eec`;
instruction and decompiler captures are under `<scratch>/GoldenRE-notes/`
at the named addresses. Direct scanner callers are catalogued in that
census; indirect call targets are not exhausted.

**Register trace for a literal F2 08 page prefix.** This is a conditional
instruction trace, not proof that every affected page reaches this scanner
unchanged. On NSO `0x71002D4220..0x71002D424C`, x9 is the page pointer
from context +0x10. F2 is greater than EF, so the special four-byte entry
skip is not taken. `0x71002D4268..0x71002D4274` reads F2 at the current
cursor, increments the cursor, and puts F2 in w27. At
`0x71002D42C0..0x71002D42CC`, `~F2 & F0` is zero, so execution takes
the generic control path rather than the non-control branch. With cursor
initially at the prefix, `0x71002D42D0..0x71002D42E4` sets it to two,
loads byte 1 into w22=08 and constructs w27=F208.
`0x71002D42FC` sets x26=08>>5=0, and `0x71002D4300` sets
x23=08&1F=8. The group-7 branch is not taken; the group-0 count is 8,
and the signed `B.GT` on 8 versus 8 is not taken. `CBZ w22` is not
taken either. `0x71002D4320..0x71002D4328` loads the group-0 descriptor
pointer, then its index-8 slot; it does not load an inline descriptor word.
Only if that indirect call returns does `0x71002D433C..0x71002D4348`
add `2*(2-1)=2` operand bytes, for a total encoded length of four bytes.

The optional observer in this trace is loaded from context +0x40 at
`0x71002D42DC`; when non-null, `0x71002D42EC..0x71002D42F8` calls it
with x0=context, w1=F208, and x2=[context+0x48]. The following instructions
do not inspect its return value or reload w22 or the saved descriptor root
before dispatch. The observer could nevertheless have side effects on
memory. The `0x71002D1BF0` wrapper used by the page builder zeros its
observer and data stack arguments before calling `0x71002D0A60`, so this
particular page-builder path installs no observer. One concrete observer,
`0x71002DB7C0`, is passed to `0x71002D0A60` by call sites
`0x71002DB73C` and `0x71002DB9C8`; it returns zero immediately for both
F208 and F13F, and handles only F2A7 and F125. This identifies those
installations, not every possible observer.

PS2 independently gives the same decode. `0x002740CC..0x002740FC` reads
the page pointer and does not take the four-byte entry skip for F2.
`0x0027450C..0x00274524` reads F2 into s0 and advances the cursor;
`0x0027412C..0x00274134` takes the control path.
`0x00274148..0x00274158` reads 08 and forms s2=F208;
`0x0027415C..0x00274174` computes group `(F208 & E0)>>5 = 0`,
descriptor `0x0063BA00`, and index `F208 & 1F = 8`. The comparison at
`0x00274178..0x00274180` accepts equality with count 8. The nonzero low
byte takes `0x002741A0` to the call; `0x002741C4..0x002741D4` loads the
descriptor's table pointer, adds index times four, loads the slot and
calls it. After a returning call, `0x002741DC..0x002741F4` derives
two operand bytes. Instruction captures:
`<scratch>/GoldenRE-notes/bmd-arm-2d4200.txt`,
`bmd-arm-2d4270.txt`, `l0-c04-ps2-2740b0-274250.txt`,
`l0-c04-ps2-274500-274540.txt`, and `71002db7c0-l0c04.txt`.

The NSO header puts `0x71007A06A0..0x71007A0700` and
`0x71007A0840` in its data segment (memory offset `0x6FC000`,
size `0x188440`), not rodata (offset `0x533000`, size `0x1C8BE8`).
This does not rule out runtime table writes. An aligned rodata search
matching the complete relocated eight-word group-0 table, including the
null first word, found no exact copy with a ninth word; it does not rule
out differently laid out or constructed templates.

At `0x71002D4310..0x71002D4318` the dispatcher loads the descriptor's
32-bit count and branches to a diagnostic when index is **greater than**
that value. For groups 0 and 1, the relocated descriptors both contain 8;
the instruction does not embed 8 and does not enforce a safe upper bound.
The F2 08 index equals 8 and therefore does not trigger that comparison.
The later indexed load still proceeds after the returning diagnostic for
larger indexes. Thus descriptor count is not a null terminator inference
and is not evidence that spillover pointers are intended handlers.
Instruction captures: `<scratch>/GoldenRE-notes/bmd-arm-2d42c0.txt`,
`bmd-arm-2d0c30.txt`, `bmd-arm-2d0f28.txt`, `bmd-arm-2d1d80.txt`,
`bmd-arm-2d1eb0.txt`, `bmd-arm-2d9680.txt`, `bmd-arm-2d4390.txt`;
descriptor relocation census: `bmd-switch-tables.json`.

**MOD0 relocation audit.** The [machine-readable audit](bmd-relocation-audit.json)
independently follows MOD0 at mapped offset
`0x8` to `.dynamic` at `0x87F570`, enumerates both `DT_RELA/DT_RELASZ`
and `DT_JMPREL/DT_PLTRELSZ` as 24-byte RELA records, and checks the
descriptor words and every physical index 0..31 of groups 0 and 1 for
relocations, including overlapping non-start offsets. Its producer is
`<scratch>/GoldenRE-notes/bmd_relocation_audit.py`. Of 26,024 relocation
records in those two sections, 25,109 are `R_AARCH64_RELATIVE`, 478
`ABS64`, 19 `GLOB_DAT`, and 418 `JUMP_SLOT`.

The GOT root and all seven descriptor pointers have `RELATIVE` relocations;
their addends resolve to the descriptor/table addresses above. Each descriptor
count is an unrelocated data word; in groups 0 and 1 it is 8. The F2 08
physical slot `0x71007A06E0` is initially zero and has **no relocation
of any type** in either section, including overlapping offsets. It is also
group 1 index 0. F4 20, F6 3C, F3 1A, F1 10 and F3 30 likewise select
zero slots with no such relocation. The other twelve selector slots each
have an `R_AARCH64_RELATIVE` relocation; their resolved physical pointers
are individually recorded in the audit, with no `ABS64`, `GLOB_DAT` or
`JUMP_SLOT` replacement at those slots. These are load-time image values,
not proof that later runtime writes cannot modify a table.

The PS2 ELF descriptor at `0x0063BA00` names the group-0 table
`0x0063B930` with count 8. Its actual slots 0..7 are null,
`frFontCommandSetPalette`, `frFontCommandPostPaletteNoop`,
`frFontCommandSetStyle`, `frFontCommandSetIntensity`,
`frFontCommandPostIntensityNoop`, `frFontCommandSetIntensityAndHeight`,
and `frFontCommandSetPosition`; physical index 8 is `0x0063B950`, the
null first slot of group 1, not a named group-0 handler. PS2 descriptor
and table bytes are independently extracted from the pinned ELF by
`<scratch>/GoldenRE-notes/bmd_receipt.py`.

**PS2 disc comparison.** A read-only scan of the owner's PS2 ISO walks
14,564 CVM filesystem files, the loose MSG/FLW signatures and
BF/BMD/BIN/PAC/P00/P01/PAK candidates, and recursively recognized pack
members. It measures 792 MSG banks and 57,401 page pointers without
parse errors; this is a bounded format census, not a proof against unknown
container formats. Among those pages, 57,076 begin F2 05 and 325 begin
F2 08. Occurrences of the 18 incompatible Steam selectors are F2 08
325, F1 3F 325, F5 1F 8, F1 0B 2, and zero for the other 14.
All 17 PS2 banks containing those selectors were in `ZZZZZ.BIN` in this
scan. [bmd-ps2-disc-census.json](bmd-ps2-disc-census.json) supplies per-bank
paths, hashes, page counts and token histograms; the reproducible reader is
`<scratch>/GoldenRE-notes/bmd_ps2_disc_census.py`.

As a concrete independent offset check, the bank
`<ps2-iso>/ZZZZZ/BATTLE/PANEL/BP_TUTORIAL.BIN::bp_tutorial0.bmd`
has SHA-256 `38fedac96de9464fd249e8d1a5906fc8ab53bbbbb659e96595a32a41779c77d3`;
its first record is at +D8 and first page at +100 begins the control bytes
`F2 08 FF FF F1 3F`. Both the census and the PS2 `frFontBuildText`
instruction path derive group 0, index 8, and declared F2 08 length 4.
This does not establish that the port renders that bank: the port VFS
searches `ZZZZZ` last, so archive location alone proves neither execution
nor non-reachability. The observed branch/slot behaviour above is
conditional on reaching the ordinary dispatcher without an earlier
transformation or table replacement.

A separate [NSO immediate-pattern search](bmd-nso-prefix-search.json)
checked captured ARM64 instructions for F2, F208, 08F2, F13F and 3FF1
and nearby 8/31 immediates. It did not identify a compatible header
consumer. This bounded search misses constructed constants, alternative
arithmetic encodings, table-driven checks, and unrecognized paths; it
does not establish the absence of a translator.

**Runtime-registration investigation.** The PS2 descriptor is a pointer
word followed by a count word, not inline handlers: `0x00274178` loads
count from descriptor +4, and `0x002741C8` loads the table pointer from
descriptor +0 before indexing it. In a bounded executable-ELF search for
LUI `0x63`/`0x64` followed within 32 instructions by a same-register
immediate address/load/store in `0x0063B900..0x0063BA7F`, no direct store
was found. The six address/load hits include the two dispatchers' descriptor
address constructions. This does not cover GP-relative access, indirect
registration, pointer aliases, overlays, or register computations beyond
that bounded pattern. Method and hits are in
[bmd-ps2-table-writer-census.json](bmd-ps2-table-writer-census.json).

For NSO, a separate bounded census first found all `RELATIVE` relocation
addends into `0x71007A06A0..0x71007A08AF`: seven descriptor pointer
slots and the single root GOT slot `0x7100881050`. Searching captured
instructions for local ADRP-based uses of those slots or direct table-page
addresses found five root loads in the three documented scanner functions;
no direct table-address store was found. This is **not** an exhaustive
proof against indirect aliases, computed addresses, writes through arguments,
other relocation types, or later dynamic registration. Method and hits:
[bmd-table-writer-census.json](bmd-table-writer-census.json) and
`<scratch>/GoldenRE-notes/bmd_table_writer_census.py`.

An independent source-string/relocation search found 14 message/font
source-path strings, including `frTagTable.c`, `itfMesManager.c`,
`frFont.c`, `frFontEx.c`, `itfMsgProcedure.c`, and
`itfMsgProcedure_Window.c`. Local ADRP+ADD xrefs to the four
`frTagTable.c`-asserting functions identify `0x71002CA600`,
`0x71002CB360`, `0x71002CB440`, and `0x71002CBBC0`; all their relative
function-pointer relocations are in the known group arrays. Across the
broader provisional tag-code interval `0x71002C8500..0x71002CC270`, all
45 relative function-pointer relocations land in slots
`0x71007A06A8..0x71007A0838`. This interval is a search bound, not proof
of a complete module boundary or absence of other code.

The separate six-pointer table at `0x710076F200` is installed by
`0x710020B250` into global `0x7104A83F40`; `0x71002DD1C0` indexes that
table by a procedure index. `0x71002D8440` obtains index 0 after bank
rebasing and stores the returned pointer in window +0x250; it does not
invoke it at that point. Its targets include `0x7100209980`, which
switches on window-procedure states and calls message-manager APIs. Another
table rooted at `0x7100792C18` is referenced through descriptor
`0x71007954D8`, has a count of 0xC0 at `0x71007954E0`, and contains
16-byte function/value records including message-manager functions. Neither
table has been established as a replacement F208 opcode dispatcher.
The bounded module inventory and direct xrefs are
`<scratch>/GoldenRE-notes/bmd-message-module-census.json`, SHA-256
`6e8d8ce567d8c8deae16bda0ccc4b640c1c880429409f99d9fda33aa726637e9`.
It does not attribute functions without these source-path references and
does not rule out another handler or runtime mutation.

The exact NSO compare instruction word at `0x71002D4314` is `0x6B0802FF`
(`CMP w23,w8`); the branch word at `0x71002D4318` is `0x540004CC`
(`B.GT`, signed greater-than), not `B.GE` or `B.HS`. Equality therefore
continues. On a greater index, `0x71002D43B8` calls the diagnostic stub,
whose word `0xD65F03C0` is `RET`; `0x71002D43BC` then returns to
the indirect handler load for a nonzero selector byte. PS2
`0x0027417C` uses `SLT count,index`, then `0x00274180` branches on
zero; `0x002741D0..0x002741D4` load and call the indexed pointer.
These are observed control paths, not evidence that runtime registration
cannot happen elsewhere.

**Owner ruling: NSO ordinary-dispatch spillovers.** For the twelve
non-null physical slots below, the enumerated NSO ordinary dispatcher calls
the adjacent relocated function after the returning diagnostic. This is
Switch-derived behaviour admitted for the Steam byte-format census under
the NSO-only rule, not an assertion that the Steam physical pointer or
protected target is identical. The diagnostic `0x7100349960` consists of
`RET` and has no memory side effects. This contract supersedes the
S0/D0/D3 *dispatch-target* refusal for these twelve selectors only;
target-specific service, binding, timer and safety refusals remain.

Here `p` is the cursor immediately after the two-byte selector. `read`
is the maximum number of bytes read starting at p by the target, not a
change to encoded length. The call receives the **actual** selector word;
after it returns the scanner advances from p by
`2*((first_byte & 15)-1)`. Thus a read beyond the declared operands is
lookahead, and the looked-ahead bytes are subsequently parsed again. Never
invent missing bytes, truncate a read, or treat lookahead as consumed.
An adapter must have the necessary native-readable extent and separately
refuse unresolved bindings/services rather than manufacture a result.

| Selector | NSO target | Encoded length | Maximum read at p | Target contract |
|---|---|---:|---:|---|
| F1 0A | 71002C9750 | 2 | 2 | F2 22 wait body below; it stores actual word F10A, not F222 |
| F1 0B | 71002C9830 | 2 | 2 | F2 23 deferred-wait body below; it stores actual word F10B |
| F1 2F | 71002CA4D0 | 2 | 8 | F5 47 guarded data-flag body below |
| F1 31 | 71002CA600 | 2 | 8 | F5 61 audio body below |
| F1 3F | 71002CB640 | 2 | 2 | community-name body specified below |
| F5 1F | 71002CB060 | 10 | 4 | F3 85 item-count mutation below; two remaining encoded pairs ignored |
| F1 38 | 71002CB0F0 | 2 | 8 | F5 86 bank-request body below |
| F2 14 | 71002C9DE0 | 4 | 2 | F2 44 bound-text body below |
| F2 19 | 71002CA600 | 4 | 8 | F5 61 audio body below |
| F2 1D | 71002CAB50 | 4 | 0 | F1 83 two-name layout body below; encoded pair ignored |
| F2 2E | 71002CA4C0 | 4 | 0 | returns 0; encoded pair ignored |
| F3 29 | 71002C9C20 | 6 | 0 | F1 41 pending-state reset body below; both pairs ignored |

F1 3F target `0x71002CB640`: in M=0 or M=4, read the signed
PS2-style pair at p, flush pending text with `0x71002CC270`, pass that
value to `0x710011BA70`, pass its result to `0x710011D190`, copy/convert
the returned community name with `0x71002CCA80` into a 0x20-byte local
buffer, and lay it out with `0x71002CC3A0`; return 0. Other modes return
0 without this work. Community table domains, names, locale and helper
effects remain C0/N0. F1 0A and F1 0B read the high byte at p+1 even
before their mode guard; F1 31 and F2 19's audio target reads through p+7
before its mode-specific effects. For F1 2F the full eight-byte read is
conditional on M=3 and operation=0.

The hash-checked maximal-read census
[bmd-spillover-extents.json](bmd-spillover-extents.json) (SHA-256
`185cdba5f50d757cdb1de55299183c3e580abdf9d07f47e70b5613fafea9f48a`)
finds lookahead past declared operands at all occurrences of F1 0A,
F1 0B, F1 2F, F1 31, F1 3F, F1 38 and F2 19. Its conservative maximum
crosses the measured page extent for all 174 F1 31 and both F1 38
occurrences, but not the bank-file extent. A page extent is not proof of
the runtime allocation boundary, and the scan does not evaluate modes or
branches. The other five targets' maximal reads fit their declared extent.
Open domain/service/safety requirements remain independently applicable.

| Null selector | Occurrences | Banks | NSO ordinary path |
|---|---:|---:|---|
| F2 08 | 16405 | 275 | index equals count, null physical slot; unguarded call faults |
| F4 20 | 537 | 23 | in-array reserved index 0 is null; unguarded call faults |
| F6 3C | 321 | 8 | greater than count; returning diagnostic, then null call |
| F3 1A | 39 | 13 | greater than count; returning diagnostic, then null call |
| F1 10 | 31 | 11 | greater than count; returning diagnostic, then null call |
| F3 30 | 25 | 2 | greater than count; returning diagnostic, then null call |

**Owner ruling: fail-closed null-slot disposition.** Supersede the six
aggregate dispatch refusals with the named refusals below. For each
well-bounded occurrence, the Izanagi adapter increments its diagnostic
counter once, does not load or call a native handler, advances by the
selector's encoded length, and continues the rest of the page without
other changes from that selector. This is a deliberate safe-adapter
disposition, **not** a claim that the Switch or protected Steam runtime
performs a no-op or that its runtime slot is known to be null. A truncated
selector or operand still fails the normal bounds check; do not invent
bytes. The current relocated NSO slot is initially null with no dynamic
relocation at the slot, but its value after runtime initialization remains
unproved. Earlier transforms and other consumers are also unexcluded.

| Selector | Encoded bytes skipped | Named remaining refusal |
|---|---:|---|
| F2 08 | 4 | `pending:BMD-0-F208-native-null-slot` |
| F4 20 | 8 | `pending:BMD-1-F420-native-null-slot` |
| F6 3C | 12 | `pending:BMD-1-F63C-native-null-slot` |
| F1 10 | 2 | `pending:BMD-0-F110-native-null-slot` |
| F3 1A | 6 | `pending:BMD-0-F31A-native-null-slot` |
| F3 30 | 6 | `pending:BMD-1-F330-native-null-slot` |

The committed [page-count census](bmd-null-page-census.json) classifies
pages by whether an immediately preceding literal stack push in the same
embedded BF matches their message-record index. It is a syntactic candidate
census, **not** a control-flow or runtime-reachability proof. Among the
124 affected embedded BF banks, 5,569 calls to six identified message
commands include 1,404 with a non-immediate immediately preceding producer.
Counts below are pages, not selector occurrences:

| Selector | Literal-index candidate | No immediate match | No same embedded BF |
|---|---:|---:|---:|
| F2 08 | 7719 | 3070 | 5585 |
| F4 20 | 299 | 69 | 27 |
| F6 3C | 282 | 0 | 2 |
| F1 10 | 0 | 31 | 0 |
| F3 1A | 0 | 26 | 0 |
| F3 30 | 7 | 0 | 0 |

An immediate match can be bypassed by control flow; no immediate match
does not exclude computed stack values, external requests, other command
paths or later pages. Neither column proves rendered or dead content.
`0x71002A6C90 -> 0x71002DF450` installs the script command descriptors at
`0x71007954D8`; `0x71002E1980` indexes them by command group and ID.
Group-0 commands 0, 9, 37, 41, 42 and 140 reach
`0x71002D6630` using `0x71002E11C0(0)` as their message index.
The page census producer is
`<scratch>/GoldenRE-notes/bmd_bf_message_candidates.py`; its detailed
receipt SHA-256 is
`85bf239833f1e17a513b31fc6cf8b989cb9de8ee7c94874d8c76167818088074`.

The [three-page boundary trace](bmd-three-page-trace.json) independently
checks hash-identified `comumsg00.bmd`, `nm007_002.bmd`, and the embedded
bank of `ns007_002.bf`: F2 08 begins the actual page-offset entry and has
native encoded length four in each, not a mid-operand position. The PS2
disc census above independently finds 325 F2 08 starts in 17 ZZZZZ banks
and zero starts of the other five; it does not establish that any of those
PS2 pages are rendered. All 18 Steam selectors occur in the retail census;
none is admitted as census-unreachable.

**Still OPEN:** this excludes these four named numeric formatters, not every
native producer, BF string-driven request, archive-selected object, or
pre-dispatch translator. No compatible alternate interpreter was recovered.
No global non-reachability or protected Steam main-body equivalence is
claimed. Keep the six null-slot refusals and both prior arity-path refusals.



### Original M8b 33-variant census

`N` is occurrence count in CENSUS. `args` is the encoded argument-word count,
not the amount a mismatched handler happens to read. Steam identities for the
24 in-array rows are paired above; the six null-slot rows retain S0.
`§` identifies the semantic description below.

| Code | N | Group/index | args | Switch handler | PS2 function | Semantics / open boundary |
|---|---:|---|---:|---|---|---|
| F1 04 | 5488 | 0/4 | 0 | 2C9610 | 26E630 | §style; **OPEN A0**, handler reads undeclared operand |
| F1 0A | 23 | 0/10 | 0 | spill 2C9750 | not paired | §spillover; lookahead, T0 |
| F1 0B | 9 | 0/11 | 0 | spill 2C9830 | not paired | §spillover; lookahead, T0/V0 |
| F1 21 | 14391 | 1/1 | 0 | 2C9730 | 26E910 | §stop |
| F1 24 | 63 | 1/4 | 0 | 2C9970 | 26EBA0 | §stop |
| F1 25 | 92 | 1/5 | 0 | 2C9990 | 26EBE0 | §copy-line |
| F1 2F | 171 | 1/15 | 0 | spill 2CA4D0 | not paired | §spillover; lookahead, G0 |
| F1 31 | 97 | 1/17 | 0 | spill 2CA600 | not paired | §spillover; lookahead, V0 |
| F1 3F | 5548 | 1/31 | 0 | spill 2CB640 | not paired | §spillover; lookahead, C0/N0 |
| F1 41 | 70200 | 2/1 | 0 | 2C9C20 | 26EF00 | §reset |
| F1 81 | 5 | 4/1 | 0 | 2CA830 | 26FBA0 | §names |
| F1 82 | 4 | 4/2 | 0 | 2CA9C0 | 26FC20 | §names |
| F1 83 | 9 | 4/3 | 0 | 2CAB50 | 26FCA0 | §names |
| F2 01 | 8453 | 0/1 | 1 | 2C9560 | 26E4C0 | §colour |
| F2 02 | 4 | 0/2 | 1 | 2C95D0 | 26E560 | §no-op |
| F2 05 | 70200 | 0/5 | 1 | 2C9640 | 26E6D0 | §no-op |
| F2 07 | 37 | 0/7 | 1 | 2C96B0 | 26E7F0 | §position; **OPEN A1**, handler reads two operands |
| F2 08 | 5585 | 0/8 | 1 | outside array | outside array | **OPEN D1** |
| F2 23 | 90 | 1/3 | 1 | 2C9830 | 26EA50 | §deferred-wait |
| F2 44 | 3210 | 2/4 | 1 | 2C9DE0 | 26F1E0 | §bound-text; **OPEN B0** |
| F2 A7 | 18 | 5/7 | 1 | 2CB880 | 270A80 | §community; **OPEN C0** |
| F3 06 | 162 | 0/6 | 2 | 2C9650 | 26E700 | §style |
| F3 88 | 2007 | 4/8 | 2 | 2CB360 | 2703D0 | §scene-tasks |
| F4 20 | 27 | 1/0 | 3 | null | null | **OPEN D2** |
| F4 45 | 225 | 2/5 | 3 | 2C9F90 | 26F2C0 | §bound-item; **OPEN B0** |
| F4 84 | 36 | 4/4 | 3 | 2CAD80 | 26FD90 | §item-name |
| F4 87 | 81 | 4/7 | 3 | 2CB2D0 | 270390 | §bank-settle; two trailing pairs ignored by this body |
| F5 1F | 1303 | 0/31 | 4 | spill 2CB060 | not paired | §spillover; I0 |
| F5 61 | 657 | 3/1 | 4 | 2CA600 | 26F860 | §audio; **OPEN V0** |
| F5 86 | 1710 | 4/6 | 4 | 2CB0F0 | 270100 | §bank-request; **OPEN R0** |
| F5 C1 | 23874 | 6/1 | 4 | 2CBBC0 | no group 6 | §extended; **OPEN X0** |
| F6 3C | 2 | 1/28 | 5 | none in array | none in array | **OPEN D0** |
| F6 89 | 3591 | 4/9 | 5 | 2CB440 | 2704F0 | §scene-tasks |

Switch entries above abbreviate prefix `0x7100`; PS2 entries abbreviate
`0x00`. They are entry addresses, not file offsets. In all semantic sections,
statements are **Switch-only** unless explicitly labelled PS2. No additional
colour/wait/sound/choice side effect is implied by a tag's informal name.

### No-op

`F2 02` and `F2 05`: return 0, do not read their encoded argument, and
perform no handler-body writes. The dispatcher still advances the token and
marks pending work. Sources: NSO `0x71002C95D0`, `0x71002C9640`; PS2
`frFontCommandPostPaletteNoop` `0x0026E560`,
`frFontCommandPostIntensityNoop` `0x0026E6D0` (PS2 samples mode, then returns
zero). This establishes neither Steam's dispatch entry nor Steam equivalence.

### Stop

`F1 21`: `E |= 1`, return 1. `F1 24`: `E |= 3`, return 1.
Sources: NSO `0x71002C9730`, `0x71002C9970`; PS2
`frFontCommandEnd` `0x0026E910`, `frFontCommandEndAndSignal` `0x0026EBA0`.
The native interpreter position is after the tag when it returns. CENSUS
separately observes `F1 21` at non-final bounded page fences. **OPEN Q0:** the
window controller that consumes E, acknowledges input, chooses the next
page/selection, and restores the interpreter is not established here. Do not
interpret `F1 21` as an unconditional newline, or automatically concatenate
subsequent pages. These two tags alone do not establish choice commitment.

### Copy-line

`F1 25`, M=0 only: scan subsequent encoded text until byte `0A`, stepping
ASCII by one byte, multibyte glyphs by two, and function controls by their
whole encoded size; clear a global 128-byte label buffer reached through
GOT `0x7100881000`; copy through the newline; replace that newline in the
buffer with NUL; `E |= 4`; add the copied byte count to context +20; return 0.
Other modes do nothing. Sources: NSO `0x71002C9990`; PS2
`frFontCommandCopyLine` `0x0026EBE0`, buffer `D_00881530`. A missing newline
or an oversized line has no proved safe retail outcome; bounded adapters
must refuse, not reproduce unbounded scanning/copying. Label presentation and
window lifetime remain OPEN Q0.

### Reset

`F1 41`, M=0 only: context byte +0F = 40, halfword +26 = 32, P=0;
return 0. NSO `0x71002C9C20`; PS2 `frFontResetPendingState`
`0x0026EF00` instead writes byte +0F = **20**, halfword +1E = 32 and clears
its pending flag. This is a proved PS2/Switch constant difference, **not** a
proved Steam/Switch difference. The tag does not directly reset x, y, style,
colour, slots, or the page counter.

### Colour

`F2 01`, M=0 or 4: context +0D = 0, context u32 +28 =
`colour_table[S(a0)]`, table at `0x710063B1F4`; return 0. No range clamp is
visible in that handler. NSO `0x71002C9560`; PS2
`frFontCommandSetPalette` `0x0026E4C0` instead stores the decoded low byte
in its palette byte and accepts only M=0. The Golden colour word is passed
into glyph creation by `0x71002D4200` and substitution layout helpers. The
full colour-index domain and out-of-range outcome are OPEN K0; don't import
the PS2 palette index as though it were Golden RGBA.

### Style

`F3 06`, M=0 only: context +0F = L(a0), context +26 = U(a1); return 0.
NSO `0x71002C9650`; PS2 `frFontCommandSetIntensityAndHeight` `0x0026E700`.
`F1 04` resolves to NSO `0x71002C9610` / PS2
`frFontCommandSetIntensity` `0x0026E630`, but the native body reads the byte
at the current argument cursor despite this census variant declaring no
argument. It writes that byte minus one into +0F in M=0. **OPEN A0:** prove
whether this corpus tag is translated, unreachable, or deliberately peeks
at following text before assigning it an independent parameter value.

The pending-work helper `0x71002CC270` copies +0F to run byte +2 and +26 to
the run's leading halfword when it creates a new run. PS2 equivalent
`frFontUpdateTextWork` `0x00273F70` has the same roles. PS2 draw
`frFontDrawList` `0x00273170` passes the byte as the speed to
`frFontStepNodeIntensity` `0x00272E10`, which increments per-glyph intensity,
subject to predecessor threshold/waits, by a width-dependent amount. **OPEN
T0:** a paired Golden draw/clock consumer is needed for exact reveal speed,
frame units, skip/fast-forward behaviour, and Golden +26 interpretation. Do
not invent characters-per-second or claim that this is a fixed delay.

### Position

`F2 07` resolves to NSO `0x71002C96B0` / PS2
`frFontCommandSetPosition` `0x0026E7F0`. For M=0 or 1, the body writes
x = S(a0)*16 and y = S(a1)*8; return 0. **OPEN A1:** this exact variant has
only a0 encoded, so a1 reads beyond its declared token. The generic
interpreter advances by the declared one pair, not the two pairs this
handler reads. This is not a valid self-contained two-argument position tag
until the corpus-to-runtime path explains it. Other modes do not write.

### Deferred-wait

`F2 23`, M=0 and flag getter `0x71002E2FD0(0x3B)` nonzero:
if current run +4C is nonzero, set run +50=1; store command at run +48.
If A is nonzero, use S(a0), except U(a0)=FFFF yields duration -1 directly.
If A=0, use 60 times the count of y-coordinate changes in the run chain
starting at current run +40 (zero for no chain). For a non-sentinel duration,
if `0x71002E6FA0()` is nonzero, arithmetic-shift the integer duration right by
2; store it as float at run +54. Then P=1, `E |= 0x10`, A=-1; return 0.
Failed guards do nothing. NSO `0x71002C9830`; PS2
`frFontBeginDeferredLayout` `0x0026EA50` has related integer-duration logic,
not Golden's float representation/sentinel handling. **OPEN T0/V0:** exact
Golden timer decrements, -1 audio-completion binding, and fast-mode getter
meaning must be paired with the consuming code. The handler does not itself
sleep or pause its dispatch pass (it returns zero).

### Names

`F1 81`, `F1 82`, `F1 83` accept M=0 or 4 and return 0. They copy name
bytes to a temporary buffer, flush pending work, and lay out those bytes,
not parse them as nested function controls. Accessors
`0x7100111990(1)` and `0x71001119D0(1)` return the two protagonist name
buffers at `0x71009B8A38` and `0x71009B8A4A`, respectively. These are not a
persona-name lookup by arbitrary persona ID. PS2 uses
`datPersonaNamePart0(1)` / `datPersonaNamePart1(1)` in
`frFontAppendFirstPersonaNamePart` `0x0026FBA0`,
`frFontAppendSecondPersonaNamePart` `0x0026FC20`,
`frFontAppendJoinedPersonaNameParts` `0x0026FCA0`.

* `F1 81`: first accessor, NSO `0x71002CA830`.
* `F1 82`: second accessor, NSO `0x71002CA9C0`.
* `F1 83`: if language=1 or language>4, second then first; otherwise first
  then second. Between them, insert the language-selected two-byte space
  code from the table reached through GOT `0x7100881028`. NSO
  `0x71002CAB50`. PS2's joined version always uses second, `83 F6`, first.

For language>=2, these handlers also update global `0x7104A82874` using the
last substituted encoded character: non-2 languages set zero; language 2
classifies the final code against `8384`, paired-code tables
`0x710063A920` (0x2B8 bytes) and `0x710063ABD8` (0x20C bytes), and the digit
class table at `0x710063ADE4`, yielding class 2, 3, a digit-table value, or
1. Empty-name edge cases have decompiler live-register ambiguity and are
OPEN N0; grammatical meaning and consumers of this class are also OPEN N0.
The language-number-to-locale mapping and first/last UI labels are not assumed.

### Bound-text

`F2 44`, M=0 or 4: if the pointer in slot U(a0) at global
`0x7104A828A0 + 8*U(a0)` is null, do nothing. Otherwise flush pending work and
call `0x71002CC640(L(a0), context)` to lay out the bound bytes. The callee's
index is explicitly u8: the null test uses a full u16 index but the renderer
uses only its low byte. It handles language-specific space/newline and
multibyte glyphs; it is not a recursive control interpreter. Language class
updates follow the names' final-code classification. NSO `0x71002C9DE0`,
`0x71002CC640`; PS2 `frFontLayoutSlotIfBound` `0x0026F1E0` and
`frFontLayoutSlotText` `0x002739E0`.

**OPEN B0:** Golden's publishers, pointer lifetime, valid slot domain, type of
each binding, and name/number/skill/persona/item producers must be traced.
PS2 provides lineage, not proof: `itfMesObjectSetString` `0x00279A80` copies
text into one of 32 window slots; `itfMesObjectSetNumber` `0x00279C00` stores
an allocated integer; `itfMesApplySlotTable` `0x00279CE0` publishes all slots
through `datSetIndexedWord`. A typed number pointer must not be treated as
text just because the slot is non-null. No universal numeric-format token or
arbitrary persona/skill-name tag is established by this census row.

### Bound-item

`F4 45`, M=0 or 4: arguments `[U(colour), U(icon_selector), U(slot)]`.
If the full slot pointer is null, return 0. Save context colour; if colour
is not FFFF, select a colour-table word. If icon_selector=FFFF, interpret
`*(u32*)slot_pointer` as an item ID, derive its class with `0x71002CC910`,
append the class icon and the item-name bytes from `0x7100111E60(item_id)`.
Otherwise append the explicit selector icon and the bound text via the low
8-bit slot index. Restore colour and clear +0D; return 0. For item classes
selected by bit mask `0x40000A7F` (class <31), the implicit-icon path uses
colour `0xA5FF7DFF` and clears +0D before the icon. Language class is updated
after the name/text. NSO `0x71002C9F90`; PS2
`frFontLayoutSlotCommand` `0x0026F2C0`.

Icon conversion is language-dependent, not a fixed PS2 glyph prefix. For
class/selector c, language l: use base table GOT `0x7100881010` plus c when
c<=36; otherwise base table GOT `0x7100881018` plus c-37. For l=2,3,4 only,
c>=44 instead uses GOT `0x7100881020` plus c-44. Emit that code as a big-endian
two-byte glyph. Evidence: the named NSO handler and `0x71002CAD80`.
**OPEN B0/K0/N0:** binding ownership/type/domain, exact item-ID validation,
colour-index domain, language mapping/class consumption.

### Item-name

`F4 84`, M=0 or 4: arguments `[U(colour), ignored_pair, U(item_id)]`.
Save colour; apply colour-table entry unless colour=FFFF; derive item class;
**always** emit its language-dependent icon and item-name bytes; restore
colour and clear +0D. The middle encoded pair is not consulted by this
Switch body. NSO `0x71002CAD80`, item-name accessor `0x7100111E60`; PS2
`frFontAppendItemNameCommand` `0x0026FD90` does test the middle operand and
has different icon/palette handling. This PS2 difference must not be copied
into Golden. Language class updates follow §names. **OPEN K0/N0:** domain,
locale mapping and class consumers; full shared-body parity is not inferred.

### Community

`F2 A7`, M=0: NSO `0x71002CB880` tests whether U(a0)=0, conditionally calls
`0x710011C070`, then calls `0x710011CE10`, copies text using
`0x71002CCA80`, flushes and appends it. PS2
`itfMesSetCommunityNameText` `0x00270A80` resolves zero to the current
community. **OPEN C0:** direct instruction-level argument tracing through
the Golden community accessor/copy helper is missing; the worker output
omits live call arguments. It does not prove that nonzero a0 is a literal
community ID or that this is a persona or skill name. Do not supply one by
analogy. Return 0; other modes do nothing.

### Audio

`F5 61` arguments `[U(kind), U(source_a), S(source_b), S(value)]`, NSO
`0x71002CA600`; PS2 `frFontRunAudioCommand` `0x0026F860`.

* kind=5: only M=1 and getter `0x71002E6FA0()`=0 trigger stop channel 2 via
  `0x71003A3460(2)` then `0x71003A27D0(2, value+1000)`; A is preserved.
* Other kinds: if value!=0, `E |= 0x40`; set A=-1, except kind=1 in M=0
  stores A=value. In M=1, only if flag `0x3A` is set and kind<5, continue
  into the sound branch.
* kind=0: assert `VPLAY USE!!!`; format one of the native voice filenames,
  choosing the first shape for source_a<401 and the second for 401..500;
  out-of-range returns. The observed Switch body then returns without a
  playback call. This is not evidence of a played ADX. PS2 does call
  `sdkSndStartChannel` on its path.
* kind=1: value=0 returns; otherwise stop channel 1 and invoke
  `0x71003A2FB0(1, 0, value)`.
* kind=2,3,4: stop channel 1 and invoke
  `0x71003A2FB0(1, source_b-2, value)`.
* All normal returns are 0, so this tag alone does not block the parser.

**OPEN V0:** native sound-service argument meaning,
completion/error behaviour and voice localization/asset selection; plus T0
for timing. No unsupported audio path may silently be treated as complete.
The exact effect of continuing after an assertion is not specified.

### Bank-request

`F5 86`, M=0: arguments `[L(bank_a), L(bank_b), U(variant), U(flags_index)]`.
Select request flags from `0x710062A700[flags_index]` for index<4, otherwise
0x100000. Build key `(L(bank_a)<<16)|(L(bank_b)<<8)|S(variant)`, invoke
`0x71002C58B0(key, flags)`, then `0x71002C62D0()`, return 0.
If variant=FFFF, derive a variant first using `0x71002C3DF0` and calendar/day
flags (`0x71000C9D40`, `0x71000CABA0`) plus `0x71001F0520`; this path is
not simply variant zero. NSO `0x71002CB0F0`; PS2
`frFontQueueBankRequestCommand` `0x00270100`. **OPEN R0:** exact derived
variant predicate tree, key/flag domains, asynchronous request/completion and
caller ownership. The direct path and the sentinel path must remain distinct.

### Bank-settle

`F4 87`, M=0: decode only U(a0); ignore a1/a2 in this handler; invoke
`0x71002C58B0(0, flags)`, flags=0x2000000 for a0=0, 0x1040000 for a0=2,
0x1020000 for a0=3, otherwise 0x1000000; return 0. NSO `0x71002CB2D0`;
PS2 `frFontSettleBankRequestCommand` `0x00270390` is a parameterless related
operation, not proof of Golden's flag meanings. **OPEN R0:** service completion
and effect of these request flags on window resume.

### Scene-tasks

`F3 88`, M=0: decode `[U(resource), L(icon)]`; allocate task payload, write
the resource and icon, create named task `frEmotionIcon%04x` with update
`0x71002D4010` and cleanup `0x71002D4070`; return 0. The update decrements
signed payload halfword +4; when the resulting value is <=0, invokes
`0x71002A5420((resource & 0x3FF)|0xC00, (char)icon)` and returns -1.
NSO `0x71002CB360`; PS2 `frFontSpawnResourceIconCommand` `0x002703D0`.

`F6 89`, M=0: decode five U operands into payload halfwords +0..+8; create
named task `frModelMotionSet%04x` using a0, update `0x71002D4090`, cleanup
`0x71002D40F0`; return 0. Update decrements signed payload halfword +A; when
<=0 it calls `0x71002A3110(a0,a1,a2,a3,a4)` and returns -1. NSO
`0x71002CB440`; PS2 `frFontSetResourceMotionCommand` `0x002704F0`.
**OPEN R1:** initial delay values depend on the allocator/task initialization
not yet established, and the spawned service's resource/motion domain and
completion are not proved. Do not claim that the tag waits for its task.

### Extended

`F5 C1`, M=0 only: NSO `0x71002CBBC0`, arguments
`[S(operation), S(suboperation), S(parameter), S(value)]`; operations outside
1..11 return 0. PS2's six-group table has **no** group-6 counterpart; its
`frFontBuildText` `0x002740B0` only establishes lineage of dispatch mechanics.

Observed branches (all return 0; these are not a complete admission):

| operation | Native effect |
|---:|---|
| 1 | if getter 2E6FA0=0, call 2C5950(parameter,value) |
| 2 | copy text through 2CCA80(0,buffer,128), flush, append |
| 3,7 | no switch arm, return |
| 4 | invoke context callback `(run,value,parameter,suboperation,user_data)`; null callback is asserted |
| 5 | append language-dependent glyph selected from value |
| 6 | suboperation>7 returns; suboperation=1 writes command/run float duration (negative clamped to 0) and E|=0x20; =2 stores A=value and when nonzero calls 3A2FB0(1,0,value); =3 writes command/float duration without E bit or clamp; =4 writes style byte +0C from L(value); other suboperations invoke the context callback |
| 8 | append language-dependent class/selector glyph from value |
| 9 | find `frModelMotionSet%04x` by parameter; if found write task payload halfword +A=value |
| 10 | find `frEmotionIcon%04x` by parameter; if found write task payload halfword +4=value |
| 11 | allocate three U halfwords `[suboperation,parameter,value]`, create `frModelNeckSet` with update 2D4110 and cleanup 2D41E0 |

For operation 6 suboperations 1/3, duration=-1 is preserved through the fast
mode check, while other values are shifted right by 2 when 2E6FA0!=0; only
suboperation 1 subsequently clamps a negative float to zero. Existing run
+4C nonzero causes +50=1 before storing command +48.

**OPEN X0:** prove callback installation and meaning, operation-2 producer,
full operation-5/8 glyph-domain validation, task payload initialization,
operation-11 update, and the per-suboperation caller bindings. It is unsafe
to model all 23,874 occurrences as a no-op, a single wait, or a generic
substitution. Its Steam identity is paired at `0x44E9A0`; callback/branch
equivalence beyond observed shared code is not assumed.

## M9 embedded-BF expansion: 21 additional variants

Counts here are **combined BMD+embedded-BF M9-CENSUS occurrences**, not
M8b-only counts. JSON retains original `occurrences` for the original 33,
and adds `occurrences_m9`/`by_locale_m9` for all 54. Added rows are ordered
by usage. Non-null out-of-array targets use the Switch-derived spillover
contracts above; null slots remain D3.

| Added code | M9 count | Group/index | args | Steam RVA / NSO entry | PS2 lineage | Meaning or OPEN |
|---|---:|---|---:|---|---|---|
| F2 26 | 3023 | 1/6 | 1 | 44C140 / 71002C9A80 | 26ED00 | conditional-duration; T0 |
| F3 A8 | 1548 | 5/8 | 2 | 44E490 / 71002CB920 | 270B80 | community point call; C1 |
| F4 AD | 1105 | 5/13 | 3 | 44E570 / 71002CBAD0 | 270CA0 | checked point call; C1 |
| F2 87 | 811 | 4/7 | 1 | 44D5B0 / 71002CB2D0 | 270390 | same bank-settle body as F4 87, only one encoded pair; R0 |
| F2 22 | 562 | 1/2 | 1 | 44BEA0 / 71002C9750 | 26E940 | clamped wait; T0 |
| F2 04 | 201 | 0/4 | 1 | 44BD00 / 71002C9610 | 26E630 | M=0: +0F=L(a0); high byte ignored; T0 |
| F2 03 | 169 | 0/3 | 1 | 44BCC0 / 71002C95E0 | 26E590 | M=0: +0C=L(a0); high byte ignored |
| F2 14 | 89 | 0/20 | 1 | physical spill / 71002C9DE0 | not paired | §spillover; B0 |
| F3 85 | 72 | 4/5 | 2 | 44D2D0 / 71002CB060 | 26FFF0 | item count delta; I0 |
| F3 42 | 67 | 2/2 | 2 | 44C2F0 / 71002C9C60 | 26EF60 | guarded flag set; G0 |
| F3 24 | 51 | 1/4 | 2 | 44C050 / 71002C9970 | 26EBA0 | E OR 3, return 1; pairs ignored; Q0 |
| F3 29 | 43 | 1/9 | 2 | physical spill / 71002C9C20 | not paired | §spillover; T0 |
| F3 1A | 39 | 0/26 | 2 | outside array | outside array | D3 |
| F1 10 | 31 | 0/16 | 0 | outside array | outside array | D3 |
| F2 1D | 25 | 0/29 | 1 | physical spill / 71002CAB50 | not paired | §spillover; N0 |
| F3 30 | 25 | 1/16 | 2 | outside array | outside array | D3 |
| F5 47 | 25 | 2/7 | 4 | 44C8B0 / 71002CA4D0 | 26F5E0 | M=3 operation-zero flag write; G0 |
| F2 19 | 16 | 0/25 | 1 | physical spill / 71002CA600 | not paired | §spillover; lookahead, V0 |
| F3 43 | 15 | 2/3 | 2 | 44C390 / 71002C9D20 | 26F0A0 | guarded flag clear; G0 |
| F2 2E | 10 | 1/14 | 1 | physical spill / 71002CA4C0 | not paired | §spillover; returns 0 |
| F1 38 | 2 | 1/24 | 0 | physical spill / 71002CB0F0 | not paired | §spillover; lookahead, R0 |

Steam F2 87 shares protected transfer `44D5B0 -> 272F9F50` with F4 87;
the standing paired-NSO-body rule applies. Other added in-array entries are
ordinary shared Steam bodies; full callee equivalence is not inferred.
Descriptions below are Switch-only observations with PS2 lineage.

### Added conditional and clamped waits

**F2 26**, `[S(duration)]`, M=0: if run +4C!=0, set +50=1; store command
at run +48. If flag 0x3A is clear, choose integer 35. Otherwise decode a0;
U(a0)=FFFF stores float -1 and returns immediately. For the remaining path,
arithmetic-shift the selected integer right by two when `2E6FA0()!=0`, then
store float +54. No negative clamp, E update or P write appears. Return 0.
NSO `0x71002C9A80`; PS2 `frFontCommandSetConditionalWait` `0x0026ED00`;
Steam `0x44C140`. Clock/completion remains T0.

**F2 22**, `[S(duration)]`, M=0: mark run +50 when +4C!=0; store command
+48. Select -1.0 for U(a0)=FFFF; otherwise S(a0), quartering non-sentinel
integers when `2E6FA0()!=0`. Store float +54 and clamp negative results to
zero; `E |= 0x20`; return 0. Thus its -1 sentinel becomes zero, unlike
F2 26's preserved -1. NSO `0x71002C9750`; PS2 `frFontCommandSetWait`
`0x0026E940`; Steam `0x44BEA0`. Tick/fast-mode consumers remain T0.

F2 04 uses the same one-byte read as F1 04, but its declared pair includes
that byte. F2 03 also reads only the first argument byte, writing style +0C
in M=0. NSO `0x71002C9610`, `0x71002C95E0`; PS2
`frFontCommandSetIntensity` `0x0026E630`, `frFontCommandSetStyle`
`0x0026E590`; Steam `0x44BD00`, `0x44BCC0`. The high bytes are ignored.

### Added community point calls

**F3 A8**, `[U(community), U(points)]`, M=0: resolve community zero via
`0x710011C070()`, call `0x710011BF60(community,points,-1)`; return 0.
NSO `0x71002CB920`; PS2 `cmmCommunityScriptAddPoints` `0x00270B80`;
Steam `0x44E490`.

**F4 AD**, `[U(community), U(points), S(resource)]`, M=0: resolve zero
the same way; only if `0x710011AE00(community)!=0` call
`0x710011BF60(community,points,resource)`; return 0. NSO `0x71002CBAD0`;
PS2 `cmmCommunityScriptAddPointsChecked` `0x00270CA0`; Steam `0x44E570`.

Common callee `0x710011BF60` is guarded by `0x71000D8640()==0`. It
invokes `0x710011BE20` and classifies the result as <6, 6..10, 11..1000,
or >1000, then calls `0x71003A36D0(0,0,4,native_category_sound)`.
If resource!=-1 it also calls
`0x71002A5420((resource & 0x3FF)|0xC00,native_category_icon)`.
When a record exists its final return is the record's halfword +8.
**C1:** underlying point-state mutation/scaling in 11BE20, guard meaning,
community/resource domains and full Steam callee parity remain OPEN. These
tags can request sound/icons, not just text substitution or silent writes.

### Added item-count mutation

**F3 85**, `[U(item), raw_pair(delta)]`, M=0: current=`0x7100111C90(item)`;
call `0x7100111CB0(item,current+(u32)encoded_a1_low-1)`; return 0. The
second high byte is ignored. Encoded low zero gives -1 modulo 32-bit
arithmetic, **not** masked L=255. NSO `0x71002CB060`; Steam `0x44D2D0`;
PS2 `frFontSetItemCountCommand` `0x0026FFF0` instead sets a decoded count.
**I0:** Golden getter/setter bounds, clamp/wrap, capacity and category effects
remain OPEN; no blanket PS2 setter equivalence is claimed.

### Added guarded data-flag writes

Let `base_table` be the signed-word array through NSO GOT `0x7100881008`,
and `flag=base_table[S(a0)]+S(a1)`. **F3 42** writes flag=1;
**F3 43** writes flag=0, only in M=0 and when
`0x71000D8640()==0 || 0x71000D8650(flag)!=0`. Call
`0x71002E30D0(flag,value)`; return 0. NSO `0x71002C9C60`,
`0x71002C9D20`; PS2 `frFontSetDataFlagTable` `0x0026EF60`,
`frFontClearDataFlagTable` `0x0026F0A0`; Steam `0x44C2F0`, `0x44C390`.

**F5 47**, `[U(operation), S(table), S(relative_flag), S(value)]`:
only in M=3 and operation=0 compute `base_table[table]+relative_flag`,
apply the same guard, then call `2E30D0(flag,value)`. Other operation values
have no switch branch in this NSO body; return 0. NSO `0x71002CA4D0`;
PS2 `frFontRunCommunityCommand` `0x0026F5E0`; Steam `0x44C8B0`.
Do **not** import PS2's reverse/point-operation branches. **G0:** table/flag
domains, guard policy, downstream mutation/value normalization remain OPEN;
no table-index range check is visible in these handlers.

### Added incompatible selectors

F1 10, F3 1A and F3 30 remain null-slot D3/S0 refusals. The six
non-null additions F1 38, F2 14, F2 19, F2 1D, F2 2E and F3 29 use the
Switch-derived physical spillover contracts above; their distinct domain,
binding and lookahead safety dependencies are not thereby closed. BF
inclusion does not resolve the null slots or the two prior arity anomalies.

## ID domains

The original M8b key set has 33 variants; M9 expands it to 54 observed
variants, not all 256 group/index selectors.
The native table's supported selector/index range is not identical to that
census set. Name-part tags use protagonist index 1, not an encoded ID.
Item names consume native item IDs; bound slots can carry either text or
numeric values but their Golden producer/type contract is OPEN B0. No row
proves arbitrary skill-name or persona-display-name substitution. These
must be represented as unresolved bindings rather than guessed from PS2
function names. Colour IDs, resource IDs, locale numbers, and audio IDs are
not interchangeable domains.

## Invariants and refusals

* Validate page/token extents before decoding operands. A native assertion
  or absent bounds check is not an adapter safety contract.
* Preserve declared arity separately from handler read extent and argument
  meaning. F1 04 and F2 07 cannot be repaired by silently stealing bytes
  from the next token. Conversely F4 84 and F4 87 retain ignored pairs.
* Preserve mode guards, handler return, cursor changes, and pending writes
  separately. Return 0 does not mean no effects; return 1 ends a pass, not
  necessarily a dialog. Never represent all controls as drawing callbacks.
* Preserve slot type, ownership and language bindings. Do not dereference
  an integer binding as a C string or invent missing names/values.
* Preserve unresolved token and raw arguments for diagnostics. Refuse
  unresolved execution by identifier; the six named null-slot selectors
  use the specific counted, bounded-skip disposition above.
* A static M8b completed-page rendering allowance is not a runtime proof of
  timer, audio, choice, page acknowledgement, callback or script resume.

## PS2 differences

The cited PS2 handlers establish lineage only. Golden adds a colour word and
wider pointers/context fields, mode-4 guards, language-dependent name order,
space/icon codes and final-character classification, float timing, a seventh
callback/multiplexed command group, and different scene/audio behaviour.
F1 41 writes speed/intensity 40 on Switch versus 20 on PS2. Switch F4 84 does
not use PS2's conditional icon operand. These are code observations, not a
blanket cross-platform equivalence claim. The per-command Steam identities
and the proved M=1 position-guard difference are recorded above. Full
shared-body parity and the alternate-vocabulary path remain OPEN.

## Test vectors

Synthetic vectors describe encoding and the **Switch handler layer only**;
no vector is a claimed game execution or Steam parity result.

| Bytes | Expected bounded-token result / established observation |
|---|---|
| F2 05 FF FF | group 0/index 5, one pair; U=254 if decoded, but handler ignores it and returns 0 |
| F2 02 01 FF | group 0/index 2, one pair; no-op body |
| F2 01 01 FF | U colour index=0; in M=0/4 load native colour-table entry and clear palette byte |
| F3 06 29 FF 21 FF | a0=40, a1=32; in M=0 writes +0F=40,+26=32 |
| F1 41 | in M=0 writes +0F=40,+26=32,P=0; in M=1 no such writes |
| F1 21 | E OR 1, return 1; page/input resume OPEN Q0 |
| F1 24 | E OR 3, return 1 |
| F1 04 F1 21 | two arity-zero tokens, **not** a valid immediate speed parameter; OPEN A0 |
| F2 07 01 FF F1 21 | first token has one pair; do not decode F1 21 as a safe second position argument; OPEN A1 |
| F2 08 01 FF | in census but index=8 equals the 8-entry group's length; OPEN D1 |
| F4 20 01 FF 01 FF 01 FF | index=0 resolves to null in native group 1; OPEN D2 |
| F1 3F | group 1/index 31 spills to NSO 2CB640; two following bytes are read but not consumed; C0/N0 and readable extent remain required |
| F5 C1 07 FF 05 FF 01 FF 02 FF | operation=6,suboperation=4,parameter=0,value=1; in M=0 writes style byte 1; full execution still X0 |

## OPEN evidence ledger

**S0 is closed for 36 in-array variants** by the Steam slot evidence above.
The twelve additional non-null ordinary-dispatch targets are admitted under
the Switch-derived spillover ruling above, subject to their target-specific
and read-extent dependencies; this does not establish protected Steam
target identity. The six null physical slots retain S0 and D0/D1/D2/D3.

* **D0** (F6 3C): recover the corpus-to-runtime path/alternate table or
  prove unreachable data; the physical slot is null.
* **D1** (F2 08): same path needed; index equals array length and the next
  contiguous array begins with null. Do not relabel it the next group's tag.
* **D2** (F4 20): same path needed; index zero is null. Three retained pairs
  do not establish a choice or positioning command.
* **A0/A1:** the physical read counts are proved (one byte / four bytes,
  respectively). Still missing is the producer/translation/reachability
  explanation for declaring zero / two bytes; no new parameter is invented.
* **D3:** F1 10, F3 1A and F3 30 have null physical slots; the actual
  corpus-to-execution path remains unresolved.
* **C1/I0/G0:** underlying point mutation/scaling and guard policy; item
  setter bounds/category effects; flag-table domain/guard/value contract.
* **S1:** exact Steam identity known, but full shared-body/callee equivalence
  not proved; use only expressly observed effects.
* **Q0:** Golden window/page/choice controller, input acceptance/cancel,
  selection result binding, timing, re-entry and script resume. Selection
  records measured by M8b are not an extra proved control-code handler.
* **B0:** Golden slot publishers, type tags/contracts, lifetime and producers
  for names/items/skills/personas/numeric values, including format strings.
* **K0:** colour/item/icon valid domains and out-of-range policies.
* **N0:** language-number mapping, final-character class consumers and empty
  substitution edge cases; do not promote decompiler live-register output.
* **T0:** paired Golden reveal/timer draw consumer, tick units and skip rules.
* **V0:** paired audio service/completion/localization and assertion paths.
* **C0:** instruction-checked community call arguments and resolution.
* **R0/R1:** bank derivation/service completion and scene-task initialization,
  target domains, ownership and asynchronous completion.
* **X0:** group-6 callback producers, subtype domains and remaining callees.

This ledger deliberately distinguishes known native writes from unknown
end-to-end behaviour. It accounts for all measured variants without
claiming that choice/resume, numeric binding, full shared-body equivalence,
or alternate-vocabulary execution semantics have been solved.
