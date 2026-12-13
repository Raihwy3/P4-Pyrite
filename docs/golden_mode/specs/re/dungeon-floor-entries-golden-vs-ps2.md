# Dungeon floor events by engine entry (DUNGEON.BF indices 0..6), the data-driven script entries, and TRAEST.EPL

Status: **call sites located in the PS2 executable, procedure bodies compared in both games, census of the field event tables; reference module, map, tests**: `tests/golden_dungeon_entries.py` (entry table, procedure closure over `CALL` / `RUN` with the commands reached, the 44-byte field event table, the TRAEST task constants), `tests/golden_dungeon_entries_test.py` (`golden_dungeon_entries`), `golden-dungeon-entries-map.json` (entries, closures, word counts, the event-table census; ids and counts only). Sources: the PS2 executable (`SLUS_217.82`; the step / field-event code around `0x16E000..0x173000`, the load code `0x144C90..0x15C7xx`), both `DUNGEON.BF` files, 45 field packs present in both games. Answers the open item of `bf-proc-index-golden-vs-ps2.md` ("the first procedure index the engine asks of `dungeon.bf`") and the TRAEST item of `boot-chain-survey-b10.md` / `unreached-files-golden-vs-ps2.md`.

## 1. Result

* **The engine enters `DUNGEON.BF` by seven constant indices, `0..6`, and `0..6` are exactly the entries both games share** (0 and 1 renamed, `bf-proc-index-golden-vs-ps2.md`): **no `reorder` adapter is needed for them** (section 2). Everything at index 7 and above is reached by `CALL` / `RUN` from inside the script (the per-floor `castle_05F_door` ... of the PS2 and `encount_trap` ... of Golden are called by `dng_door`), so the divergence from index 7 on cannot mis-direct the engine.
* **The procedures behind the seven entries use no command the PS2 interpreter lacks, except the ones already answered**: the Golden-only ids reached from `dng_door` (`4150, 4152, 4153, 4154, 4162, 4163`) and `dng_escape` (`4150, 4151`) are all in the stage-A tables (`bf-scheduler-golden-only-commands-table.md`, `bf-field-golden-only-commands-table.md`); the stairs, the chest and the after-battle procedures use only PS2 ids (section 3).
* **Golden restructured the stairs** (the two entries are three-word stubs that `CALL` `goto_stair` / `backto_stair`, which share `common_floor_change`), and **its `dng_decease_2` (index 4) is an empty three-word stub** where the PS2's is the game over (`CALL_EVENT`, `CALL_TITLE`, `DATE_DISP`). The engine's call site for index 4 was **not found** (no constant call, no `CALL` in the PS2 file): if the PS2 engine enters it on a party wipe, Golden's stub returns at once. A witness check (section 6) settles it.
* **Field scripts are entered by data, not by constants**: the per-field **event table** (`h<MMM>_<mmm>.bin` member of the field pack, 44-byte entries, procedure index at `+0x10`) names the procedure of the field script of the **same pack**; Golden's tables carry Golden's indices (`call_lmap` is index 10 in the PS2 `f008.bf`, 39 in Golden's). **121 of the 192 matched entries have a different index** (section 4): a PS2 table with a Golden script (or the reverse) calls the wrong procedure, so the table and the script must come from the same game (Golden's `fdNNN_MMM.arc` serves both).
* **`TRAEST.EPL` is the field-transition effect** (the escape transition of `FLD_EFFECT_TRAESTO_START`, BF 4136): **no part ids are read from the file**; the effect is created whole and cloned (section 5).

## 2. The seven constant entries (map `entries`)

`FldStepOpenDataFile` (`0x15C440`) opens **`field/script/dungeon.bf`** into the step task's block (`FldStepCopyLoadedFile` `0x15C4B0`; `FldStepGetScriptData` `0x15A100` / `FldStepGetScriptSize` `0x15A130` hand out buffer and size); `FldStepLoadNumberedFile` (`0x15C590`) loads `field/script/dungeon%02d.bf` for the numbered dungeon. Each trigger task starts its procedure with `scrStartProcedureChecked(0xF, buffer, size, index)` (`0x29DB50`):

| index | PS2 name / Golden name | engine call site | meaning |
|---|---|---|---|
| 0 | `dng_upstair` / `dng_go_stair` | `FldStepAreaTriggerRun` `0x171280` | up-stair area trigger |
| 1 | `dng_downstair` / `dng_back_stair` | `FldStepAreaAltTriggerRun` `0x1714B0` | down-stair area trigger |
| 2 | `dng_tbox` | `FldEvent_RunTriggerHold` `0x171C60` | treasure chest (the trigger is held while the script runs) |
| 3 | `dng_door` | `FldEvent_RunTriggerAndReset` `0x171A80` | door |
| 4 | `dng_decease_2` | **none found** | PS2 body: game over (`CALL_EVENT`, `CALL_TITLE`, `DATE_DISP`) |
| 5 | `dng_escape` | `FldCampTriggerRun` `0x170BC0` | escape (plays the TRAEST transition, `RESET_FLOOR`) |
| 6 | `dng_afterBattle` | `FldEvent_FieldToBattle` `0x172E00` (state 17, then it waits for the task) | after the encounter returns to the floor |

(The function names are the placeholders of the decompiled sources; the meanings come from the commands each procedure runs and from the triggers' conditions.) The same `scrStartProcedureChecked` with the **field script** buffer (frame `+0x18E0` / `+0x1854`) serves the field objects (section 4), the load task's `fNNN_MMM_init` (index `minor - 1`, `FldLoadTaskUpdate` `0x1561A0`, identical in both games) and `FldEvent_RunKindSequence` (`0x171FE0`: index from the object record: kind 1 `+0x0C`, kind 2 `+0x74`, kind 3 the constant 1).

## 3. What the seven entries run (map `closure`, `entry_words_*`)

Words per entry procedure PS2 / Golden: stairs 107 / 3 and 107 / 3, chest 242 / 306, door 244 / 285, decease 11 / 3, escape 262 / 315, after-battle 951 / 216. Closure over `CALL` / `RUN`: procedures reached PS2 `2, 1, 25, 21, 1, 4, 5`, Golden `4, 3, 27, 38, 1, 1, 2`.

* **Stairs (0, 1)**: PS2: `FADEOUT`, `CALL_DNG_FLOOR` (63), **`GOTO_REL_FLOOR` (4097)**, `GET_FLOOR_ID` (4098) and the floor-reach helper (`get_reach_level`). Golden: the stub `CALL`s `goto_stair` / `backto_stair`, which `CALL` `common_floor_change` and `get_reach_level`, adding `BIT_CHK` / `BIT_OFF`, `EVT_SE_PLAY` (113) and `RESET_FLOOR` (4099); **every command is a PS2 command**.
* **Chest (2)**: the same command family (`MSG`, `SEL`, `BIT_*`, `ADD_PC_MONEY`, `SET_ITEM_NUM`, `CALL_BATTLE` 4118, `4121..4127`, `4134`, `4137`); Golden's closure has 27 procedures against 25 (the box procedures are renumbered, `bf-proc-index-golden-vs-ps2.md`); no non-PS2 id.
* **Door (3)**: 48 / 61 distinct commands; the Golden closure adds `MSG_SYSTEM` (9), `DNG_MSG` (4138), `4144`, and the **Golden-only `4150, 4152, 4153, 4154, 4162, 4163`** (the floor-object queries answered by the stage-A tables).
* **Escape (5)**: PS2 `RESET_FLOOR`, `CALL_DNG_FLOOR`, **`FLD_EFFECT_TRAESTO_START` (4136)**; Golden the same plus the Golden-only `4150, 4151`.
* **After-battle (6)**: PS2 951 words (5 procedures: the large reward / level-up handling), Golden 216 words (2 procedures); only PS2 ids.
* **Decease (4)**: PS2 `CALL_EVENT` (50), `CALL_TITLE` (79), `DATE_DISP` (102). Golden: nothing (seven Golden procedures `CALL` this stub as a no-op target: `tomb_*_door_enc`, `death_box`, `trap_encount`, `tomb_enc_box_rank_8/9`).

**So the first dungeon needs no new BF command for its floor events**; what differs is the content (Golden's floor logic, `4150..4163` queries over the 24 x 16 object table, `dungeon01.bf`).

## 4. Field scripts: the event table decides, and the table must match its script

`FldHbnLoadEntryTable` (`0x160000`) reads the pack member `h<MMM>_<mmm>.bin` (`FldHbnOpenTable` `0x15FF20` when the load source is the disc) into `FldFrame.eventTable`, **`eventCount = size / 44`**; `FldEvent_SelectEntryAtPosition` (`0x172360`) picks the entry under the player and `FldEvent_HighlightEntry` (`0x1727F0`) starts the entry's procedure with the field script.

| entry offset | field |
|---|---|
| `+0x00 .. +0x08` | three s32 flag ids that must all be set (-1 unused) |
| `+0x0C` | u8 kind (1 = positional, with a 120-degree view check) |
| `+0x0D` | u8 type (0, 1, 2, 3: the second pick rule) |
| `+0x0E` | u16 panel / banner id |
| **`+0x10`** | **s32 procedure index into the field script `fNNN.bf` of the pack** |
| `+0x12 .. +0x16` | three s16 of the value step started with the entry |

Example (`f008_002`, 13 PS2 / 15 Golden entries): PS2 `call_lmap` 10, `call_street_02` 16, `equip_shop` 13, `item_shop` 14, `velvet_room` 12, `basutei` 17, `honya` 18, `save_point` 20 ...; Golden `call_lmap` 39, `call_street_02` 119, `equip_shop` 42, `item_shop` 43, `velvet_room` 41, `basutei` 44, `bookstore` 48, `save_point` 51, plus `bookstore_poster` (panel 102) and a third `call_lmap`.

**Census over the 45 fields whose pack exists in both games and carries a table and a script** (map `field_event_table.census`): 220 PS2 entries, 230 Golden entries; 192 matched by (kind, type, panel); 185 name the same procedure, 7 another one; **only 71 have the same index** and never the same index with another name, i.e. 114 same-name entries (and the 7 others) sit at a different index in Golden. Consequence: **never combine one game's table with the other's script**; a pack taken whole from Golden (as the `fdNNN_MMM.arc` route does: table, script, camera, ENV, FBN members of the same arc) is consistent. The two `FBN` states that are byte-identical in `f008_002` (`_001`, `_007`) carry no procedure index; the `.HBN` / `.CMR` members differ (Golden 800 / 608 bytes against 1,024).

## 5. TRAEST.EPL

* **What it is**: `FldRc_CreateTransitionTask` (`0x14EC50`, task name `traest proc`) creates the transition for the BF command **`FLD_EFFECT_TRAESTO_START` (4136)** (`K_Cmd_FLD_EFFECT_TRAESTO_START` `0x1786F0`, the only call site, always variant **1**). Variant 0 (`0x53` = **83** frames) has no call site; variant 1 runs **50** frames (`0x32`). The step (`FldRc_TransitionStep` `0x14E950`): wait for the child, place the effect 700 units along the camera direction (`FldRc_RequestPositionSlot` `0x14E740`), start the stream cue (`sdkSndStartStream(1, 11, 3, 4)`), from frame 40 hide the party units and set the fade colour, end at frame 84. `DUNGEON.BF` `dng_escape` (both games) and the PS2 `dng_afterBattle` run command 4136; the same position-slot call serves the field-to-battle start (`0x172E00`, twice), `0x172CB0`, `0x17F490` and `0x18A200`.
* **No part ids are read**. The child task (`FldRc_FileLoadStep` `0x14E2A0`, task `epl`) loads the file (`FldRc_CreateFileLoadTask` `0x14E5E0`: the `field/TRAEST.EPL` path and the duration) and calls `mdlEffectCreateFromResource` on the **whole resource**; each request clones the effect (`mdlEffectClone`, up to eight clones at `+0x24..`, each with its frame counter at `+0x44..` and a **row id** u16 at `+0x64..`, the primary at `+0x1C` = 1). Per frame it steps the effect (`0x4B1190` -> `0x485630`) and runs `0x4B11D0` (`TnSetTableBase(row)`, then `0x485870`) on it. The "part ids" the earlier survey looked for are **row indices of the table at `0x5DC7D0`**: 0x54-byte rows of 21 texture-entry pointers (three groups of seven; the pointed entries are runtime-filled in `.bss`); row 1 is the transition's. They are not indices into the EPL file.
* **Consequence for stage A**: both files are EP version 210 packs (`boot-chain-survey-b10.md`; the parts differ: the PS2's first part is kind 10, Golden's kind 5, 25 against 20 parts), so **serving Golden's `TRAEST.EPL` as is** depends only on the effect builder accepting its parts, which the survey found; nothing needs to be converted for an id. The stage-A deviation row refuses the file by name: the effect child then waits for a file that never loads, so **an escape (BF 4136) would block** (not witnessed). The transition is reached only on escape / the listed field-to-battle sites, so it is not on the path to the first floor.

## 6. First checks for a witness

1. In the BF gate log, the **first procedure index the engine asks of `dungeon.bf`** at the stairs, a chest, a door, the escape and after a battle: expect `0, 2, 3, 5, 6`. A party wipe in the dungeon: which index (expect 4, or none).
2. The first `h<MMM>_<mmm>.bin` entry run in a field (expect an index below the Golden script's procedure count, e.g. `f008_002` entry 5 -> `velvet_room` 41).
3. `FLD_EFFECT_TRAESTO_START` at the first escape: the effect child must find `field/TRAEST.EPL`.

## 7. The first dungeon's own events and messages (map `castle`)

The castle's story scenes are started from `DUNGEON.BF` itself by `CALL_EVENT` (50) in the `eve_*` procedures, **identical in both games**: `eve_dressroom_chie` -> **E172, E173, E174**, `eve_dressroom_yukiko` -> **E177**, `eve_danceroom_yukiko` -> **E178, E179, E180** (the later dungeons follow: `eve_sauna_*` E211..E215, `eve_strip_*` E247..E253, ...). The PS2 `dng_decease_2` also calls **E450_002** (the game-over event; Golden's stub has no call). Per event (all `_001`; PS2 = Golden in field, map state and env state):

| event | field (major, minor) / map state | PM2 records PS2 -> Golden | PM3 | dialogs | script |
|---|---|---|---|---|---|
| E172 | (23, 3) / 1 | 216 -> 226 | 7 -> 8 | 37 | PM only |
| E173 | (23, 3) / 3 | 270 -> 267 | 6 | 48 | PM only |
| E174 | (20, 1) / 9 | 165 -> 164 | 0 | 38 | `E174_001A.BF` in both |
| E177 | (23, 3) / 2 | 282 -> 256 | 6 | 20 | PM only |
| E178 | (23, 2) / 1 | 282 -> 280 | 9 | 30 | PM only |
| E179 | (23, 2) / 2 | 379 -> 381 | 6 | 41 | PM only |
| E180 | (9, 1) / 1 (Junes food court) | 93 -> 97 | 2 | 17 | `E180_001A.BF` in both |

(`f023` has no area-name row: the castle scenes run in event-only copies of the castle rooms; `f020_001` for E174.) **Message admission** (the stage-A rule of `message-bmd-golden-vs-ps2.md`, run on each event's PM1 `MSG1` blob): all dialogs are admitted except **two in E173** (dialogs 43 and 45: a glyph pair outside the adapter font's 504 cells, Golden indices 1344 / 1351); the neutralised controls are few (E173 1, E177 2, E178 4, E179 1, E180 1). The floor scripts' own banks are clean: **`dungeon.bf` 251 dialogs, `dungeon01.bf` 28, `dungeon00.bf` 1: 280 of 280 admitted, none neutralised**. The PM2 / PM3 files are PS2-shaped (`event-pm2-pm3-records-golden-vs-ps2.md`): no converter. The bust-up portraits of these scenes are requested through `fclBankQueueRequest` (`0x2E1230`) / `fclBankAcquire` (`0x2E1030`) with the descriptor `(N << 16) | (M << 8) | K` -> `bustup/b<N>_<M>_<K>.bin` (`fclBankSlotConfigure` `0x104510`); the source of the descriptors (the font-script key control `0x270100` is the only caller found) was **not** traced, so the castle's portrait list is not given here.

## 8. Not verified

* The engine entry of index 4 and the exact trigger conditions of the entries (area, flag and input rules); the meaning of every command inside the procedures (only the library names of 4097, 4098, 4099, 4136, 63, 50, 79, 102, 4118, 4119 are used).
  **Follow-up (`dream-door-and-game-over-golden-vs-ps2.md`)**: index 4 is never entered, the party wipe is `field.bf` procedure 0 `dng_decease` (started at 0x1934CC and 0x173E34); the door trigger is `FldEvent_ScanNearbyEntries` (0x171610: visible object, `per4DungeonDoor` user data, closed door cell, 120 degree cone, distance below 250, Cross) and the fog dream's door runs `first_door` (floor id 159).
* Whether Golden's `dng_decease_2` stub is reached by the Golden engine at all (Golden's own executable was not read for this).
* The part kinds of the two EPL files beyond the survey of `boot-chain-survey-b10.md`; the runtime content of the `0x5DC7D0` rows.
