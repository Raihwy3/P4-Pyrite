# Golden Shuffle Time and follow-up attacks from the original 32-bit Steam build

Status: **OBSERVED static reading of the 2020 i386 executable** (original Steam build, PE32), with the follow-up compare **cross-checked in the Switch 1.2 executable**. Not a Steam-2023 behavior proof, not an implementation, no runtime capture. Written for the PS2-mode overlay (`p4pc.golden`, `follow_ups`) and for the Golden-mode milestones that own Shuffle Time and the dual follow-up. No game code or data is copied: addresses, layouts and rules only.

Addresses are virtual addresses of the 32-bit executable unless a line says `NSO` (offsets into the Switch executable's text segment). Names are the PS2 counterparts from the decompilation (`btlShuffle.c`, `btlTarget_inferred_001eec60.c`); the 32-bit executable keeps the same translation units by name (`btlshuffle*.c` asserts) but the layouts differ.

## 1. Shuffle Time

### 1.1 What did not change

The PS2 tables that drive the five classic sequence types are present in the 2020 executable's `.rdata`, with identical contents, in a different order and with one layout change:

| PS2 table (disc executable) | Golden `.rdata` | Note |
| --- | --- | --- |
| persona-card count by card count, 6 rows of 4 (`0x64E5D0`) | `0x95A440` | identical |
| card-count range `{lo, hi}` per level band, 10 rows (`0x64E5F0`) | `0x95A3B0` | identical |
| type weights per level band (`0x64E610`) | `0x95A584` | same values, **rows of 6** instead of 5 (a sixth column, 0 in every row) |
| flagged-roll weights (`0x64E650`, `0x64E670`, `0x64E6A0`) | `0x95A3C4`, `0x95A380`, `0x95A558` | identical |
| bonus thresholds and levels (`0x64E6E0`, `0x64E700`, `0x64E730`, `0x64E760`, `0x64E770`) and the small step tables (`0x64E6C0`, `0x64E6D0`) | `0x95A3F0`, `0x95A408`, `0x95A348`, `0x95A374`, `0x95A3E4`; `0x95A434`, `0x95A578` | identical (every table of `0x64E5D0..0x64E780` was searched byte for byte in the executable's `.rdata`) |

The persona picker (`btlShuffleSelectMember`, Golden `0x4C4570`) keeps the owned / higher-level / lower-level lists, the shuffle of each list with paired random draws, the zero rate for the higher-level list and the owned-list fallback. The one difference found is a floor of 5 on the upper level bound when the argument level is low (`hi = max(arg - 5, 5)`, PS2 `arg - 5`).

### 1.2 What changed: every Shuffle Time is type 5

The roll functions are the same four, called from the same places, but:

* `0x4C4290` (PS2 `btlShuffleRollBelow`) reads its weight row, draws `rand % 100`, walks the six weights, and **returns 5 on both exits**. The draw is still consumed. The sixth column is therefore never the selector; the function is hard-wired to type 5.
* `0x4C4300` (PS2 `btlShuffleRollCard`): case 5 returns card count **8** in the low half (the level-banded count roll is made and dropped).
* `0x4C43F0` (PS2 `btlShuffleRollFlagged`): case 5 returns **minus the player level** (`-arg`). The flag-gated weight tables of types 0..4 are tested against story flag bits `0x20000`, `0x40000`, `0x80000` of the global flag word at offset `0x284`.
* `0x4C4520` (PS2 `btlShuffleRollIndex`): unchanged (rows of 4, clamped to `0x43` instead of 5, reading zeros past the table, which yields 1); `btlShuffleSelectMember` uses the constant **4** persona cards for type 5.
* `btlShuffleSelectMember` stores type 5 at `+0x10`, minus the level at `+0x14`, 8 at `+0xC`, and fills the member list with at most four personas.

Type 5 selects the sequence at `0x4E38D0` (5.7 KB) in the task's sequence switch (`0x4C3530`, `case 5`); types 0..4 (`0x4E6060`, `0x4E6D20`, `0x4E7A70`, `0x4E91C0`, `0x4EAC30`) stay compiled and are unreachable from the roll. The title string `NEW SHUFFLE TIME` is the type's own banner.

### 1.3 The new tables (`btlSflTable.bin`, five `.tbl` entries)

`shuffle.arc` carries `btlSflTable.bin` (the same bytes in `data.cpk` and `data_e.cpk`), a container of five tables with an 8-byte header each (`u16` payload size, `u16` row count). The copy into the shuffle work area happens at task start (`0x4E0BD0`, also split into the single-table helpers at `0x4E0970`, `0x4E0A40`, `0x4E0AD0`, `0x4E0B50`):

| Table | Rows x row size | Work-area offset | Reader |
| --- | --- | --- | --- |
| `btlSflDifficultyTable` | 10 x 8 bytes | read in place | pattern roll `0x4E0890` (and inline in `0x4C3530`, case 1): a stored **negative** level `-L` is replaced by the pattern drawn from row `(L - 1) / 10` (`L` clamped 1..99), eight byte weights over 100, cumulative compare with `rand % 100` |
| `btlSflCardDistributeTable` | 9 x 292 bytes (73 `u32`) | `+0x1B5A0` | `0x4E0970`: row = pattern (`+0x1C890`) when the date test passes (see 1.4), **row 8** otherwise |
| `btlSflArcanaDataTable` | 22 x 20 bytes | `+0x1B6C4` | five `i32` per arcana card (kind and packed values; read by `0x4C89F0`, `0x4D3ED0`, `0x4E2A50`, `0x4E38D0`) |
| `btlSflSmallArcanaDataTable` | 40 x 12 bytes | `+0x1B880` | kind, value, extra |
| `btlSflSArcanaForItemTable` | 10 x 160 bytes | `+0x1BA5C` | 40 pairs of `u16` item ids per bucket |

A distribution row is 73 `u32`: a parameter (`+0x1B5A0`), **22 arcana-card weights** (`+0x1B5A4`), **40 small-arcana weights** (`+0x1B5FC`, four groups of ten) and **ten card-count values** (`+0x1B69C`, read only by `0x4E38D0`). The card roll `0x4E10D0` (argument 0: both lists, 1: arcana only, 2: small only, 3: a bare random plus `0x3E`) subtracts a `rand + 1` from the weights in order and returns the index (arcana 0..21, small arcana `0x16 + n`). The weights of one row sum to about 210, not 100; the roll's range is passed in a register that the decompiler lost, so the sum is the likely range but is **not proven**.

### 1.3a Card model (from the card-resolution functions `0x4E1490`, `0x4E1C10`, `0x4DD890`)

A type-5 board holds the member cards first and the rolled cards after them; every card is one **index**:

| Index | Meaning | Resolution |
| --- | --- | --- |
| `0 .. 0x15` | arcana card, arcana `i` | row `i` of `btlSflArcanaDataTable` (`0x4E1490`: the card record stores `i`) |
| `0x16 .. 0x3D` | small-arcana card `n = index - 0x16` | group `n / 10` (0..3) and step `n % 10 + 1`; the card record stores group and step; resolved in `0x4DD890` case 2 from row `group * 10 + step - 1` of `btlSflSmallArcanaDataTable` |
| `>= 0x3E` | persona card, slot `index - 0x3E` of the member list (`+0x1C09C`) | stores the persona id; a persona the party already holds is flagged (`0x9999`) |

In `0x4DD890` case 2 a small-arcana row whose kind (first word) is 0 draws an item from the bucket `value` of `btlSflSArcanaForItemTable` (40 `{item, weight}` pairs, a `rand % 100` walked down the weights); other kinds carry `value` (and `extra` for kind 3) into the result text/handler. `0x4E1C10` is the duplicate test used when the board is filled (a persona is accepted at most once, an arcana or small-arcana index at most once). The meaning of kinds 1..3 and of the `ArcanaData` words was not resolved.

### 1.4 Other observations

* The date test of `0x4E0970` compares a day counter (`*DAT_00D85418`) with two values built by `0x4F02A0(month, day)`, the day number in a year of the table at `0x95A674` (31, 29, 31, 30, ...). The two arguments were not recovered (they are pushed by the caller's inlined code); which date window selects the fallback row is open.
* Sequences 0..4 read the pattern field (`+0x1C890`) for their own timing; these are dead code for the roll above and were not read further.

### 1.5 Consequences

* **Not portable to the PS2 sequences.** Golden's Shuffle Time is the new sequence plus its resources (`sf_time0Nx2.spr`, `SHUFF_0N.EPL`, `SHUFFLE01.EPL`, the message banks). PS2's five sequences cannot draw 8 cards of the new arcana/small-arcana model, so no table overlay reproduces it.
* A Golden-mode implementation needs: the type-5 sequence (`0x4E38D0` and callees) and its card/arcana presentation, the five tables above (all in `data_e.cpk`, so no new archive reader), the effect renderer for `SHUFF_0N.EPL`, and the open items of 1.3/1.4 (the card roll's range, the date window, the meaning of the five `ArcanaData` words and of the small-arcana kinds 0..3).
* The overlay has no Shuffle setting.

## 2. Follow-up attack

### 2.1 Candidate pick (`btlActionPickCounterTarget`, Golden `0x45FC70`)

Same structure as PS2 `0x001EFF50`:

* refuse when battle flag `0x1000` is set or the action state is 9, or when the attacker has a status in `0x100117`;
* a cooldown counter (`DAT_04E1CE4C + 0x1E4`, PS2 `datGetScriptValue(0x79)`): when the action kind (byte `+0x30`) is below 2 and `counter - kind - 1 > 0` the counter is lowered and the pick refuses;
* each unit of the battle list (`+0x184`, link `+0x470`) with flags `& 9 == 9`, not the attacker, party side (`+0xA2 == 0`), arcana `!= 1`, no status in `0x1001FF`, alive and not guarding (`FUN_00496A40` and the calc unit's flag `0x200`), Social Link rank at least 3 (`FUN_0054BB00(FUN_0054DAF0(arcana)) > 2`) draws `rand % 100`; the unit is a candidate when `draw <= n * 10 + 0x46`, with `n = FUN_00491A90` (the count of the unit's two equipped items whose effect value is the follow-up value; zero for a unit with flag 4 in its first halfword);
* on a result, the cooldown counter is set to `rand % 3 + 3`.

The only numeric difference to PS2 is **`0x46` (70) for `0x3C` (60)**. The same compare is in the Switch 1.2 executable (NSO text `0x4741C`: `add w8, w28, #0x46` after `mul w28, w8, w9` with `w9 = 10`, `cmp w0, w8`, `b.hi`). It is a plain constant of the rule; the current Steam executable's battle code was not read (the file is partly protected), so the 2023 build is covered by the Switch executable only.

### 2.2 The caller (`0x46506A`, the large target-result function)

PS2 (`btlTarget_inferred_001f1030.c`, tail) counts alive targets and, if the count is nonzero or the leader (`+0x170`) has a status in `0x100117`, calls the pick; on no candidate it falls back to the help-up pick (`func_001ef9c0`, state `0xC`). Golden's tail does the same count; the leader status mask is **`0x100197`** (one more bit, `0x80`); the fallback pick is not in that tail (the equivalent `0x45F6F0` is reached elsewhere). A found candidate gets `+0x9C` = a random target of the action's targets, state `0xD` and the action starts (`0x4746B0`). Not implemented in the overlay (rare, bit meaning not established).

### 2.3 Dual follow-up (Golden only, `0x45FAC0`)

Called by the pick after the candidate loop with a mask of the party arcanas not seen in the battle (`0x1DC` with the arcana bit of every non-hero unit seen in the list cleared). If the **attacker's arcana is 1** (the protagonist) and `rand % 100 <= 0x32` (50; same compare in the NSO, text `0x47458`), the function walks the absent members of the mask: for arcana `a` in 2..8 (bit set), it requires two global flags to be set (story flag `0x30 + k` and a flag `0x1020 + k`, `k` per member; the pairs are `0x30/0x1020`, `0x31/0x1021`, `0x32/0x1022`, `0x34/..`, `0x33/..`, `0x36/..`, `0x35/..` for arcanas 2..8, the exact pairing of the last four was read from a mangled stack initializer) and the member's Social Link rank above 2. It picks one such member at random and returns it; the pick stores it at `+0xA4` of the hero's action, sets the cooldown, and **returns the hero's own action as the follow-up actor**. The follow-up is therefore a hero action with a benched member as dual partner. The flags `0x1020..0x1025` are not set by PS2 content.

Not reproducible in PS2 mode: it needs the partner's cut-in resources and an absent member's models, and only Golden's events set the second flag.

## 3. Assist (read from earlier 64-bit specs, not re-read here)

`docs/golden_mode/specs/re/battle-state-lifecycle.md` describes Golden's assist scheduler (`AI_PC_005_ASSISTSKILL`, helper actor state `0x17`, skills `0xB1..0xB8`, `battle/assist/ASSIST_ST.BED` and `ASSIST_EF.BED`). PS2's `btlActionAssistInit/Update` (`0x001AC500`, `0x001AC5B0`) is an unrelated AI-pick state; PS2's skill slots `0xB1..0xB8` hold no support skills. The 32-bit counterparts of the AI handlers 8475, 8477, 8478, 8480, 8482, 8483 are catalogued in `bf-handler-catalogue-i386.md`.

## 4. How this was read

RomWright (headless CLI, project built from the 32-bit executable) decompiled the functions above; the follow-up and dual addresses were found by scanning the executable's functions for the immediates `0x1001FF` and `0x100117` (PS2's `btlActionPickCounterTarget` tests both); the Switch cross-check disassembled the NSO text for the same constants (`0x117`/`0x1FF` with `movk #0x10, lsl #16`) and followed the hit at `0x472D8`. The Shuffle tables were located by their `.rdata` string pointers (`0x95A660`, five `btlSfl*.tbl` names) and the accessor functions that dereference them. Evidence is static; no run of the game, no capture.
