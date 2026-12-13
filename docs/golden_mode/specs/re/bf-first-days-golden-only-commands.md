# Golden-only BF commands still missing for the first days (fields 6..12, the dungeon scripts, the first events): stage-A table entries

Status: **census measured, stage-A answers proposed**; reference and test: `tests/golden_bf_first_days.py`, `tests/golden_bf_first_days_test.py` (`golden_bf_first_days`), data `golden-bf-first-days-map.json` (ids, call-site counts, the answer table; no script bytes). This answers the open request (d) of the stage-A owner: the Golden-only BF commands that the PS2-named scripts of the first days use, with handler semantics, so the stage-A table can be filled before the witness reaches them. Notation: command ids decimal; the shapes (*spawn-or-wait*, *wait-by-name*, *direct*) and the wrapper protocol are those of `bf-handler-catalogue-i386.md` section 2; the argument counts are the 2020 handler registry's (equal to the pinned registries for the 122 shared ids).

## 1. What was scanned

70 scripts of `data.cpk` / `data_e.cpk`: every `.bf` member of the packs `fd001_*.arc .. fd012_*.arc` (66 members: the field scripts `f006..f012.bf` of every minor and the NPC scripts `nNNN_MMM.bf`; **the packs of the fields 1..5 carry no BF member**), `field/script/field.bf`, `support.bf`, `dungeon.bf`, `dungeon00.bf`, `dungeon01.bf` and `event_data/script/e102_001a.bf` (the stall named by the stage-A owner after the name entry). A call counts as **missing** when its id is in neither the PS2 table (`PS2_GROUPS` = common 0..120, field 4096 + 0..50, battle AI 8192 + 0..275, event 12288 + 0..60), nor the `field.bf` table, nor the 13 entries of `bf-scheduler-golden-only-commands-table.md` (the table as it stood on main when this was written; the stage-A owner's later additions, e.g. 12356 / 12357, are still counted here).

**Result: 22 ids, 555 call sites. `field.bf`, `support.bf`, `dungeon.bf`, `dungeon00.bf`, `dungeon01.bf`, the field scripts of the fields 9, 10 and 12 (11 scripts) and 33 of the 66 pack members miss nothing.** The scripts that do miss something, and which ids:

| script (packs) | missing ids (call sites) |
|---|---|
| `f006.bf` (11 packs, `fd006_001..`) | 4160 (22), 4161 (22), 4164 (22), 4165 (11) |
| `f007.bf` (3 packs) | 125 (3), 130 (3), 140 (21), 176 (3), 189 (3), 190 (3), 191 (3), 4156 (3), 4158 (3), 4159 (3), 12364 (6) |
| **`f008.bf` (11 packs: the first free field after the prologue is `fd008_003`)** | **126 (11), 128 (11), 140 (11), 4160 (22), 4161 (22)** |
| `f011.bf` (2 packs) | 127 (2), 138 (4), 4160 (4), 4161 (4) |
| NPC scripts `n006_005`, `n008_001`, `n008_009`, `n010_002`, `n011_001` | 4160 / 4161 only (72, 16, 2, 13, 61 sites each) |
| `n010_002_yoru.bf` | 4175 (1) |
| `e102_001a.bf` | 12356 (2), 12357 (2) |

The BF compatibility gate refuses a whole script at load when one call is unimplemented, so each row above is a script that **cannot start** until every id of its row has an entry: `f008.bf` (126, 128, 140, 4160, 4161) is the next stall after the prologue; `f006.bf` (school), `f007.bf` (house) and `f011.bf` follow; every NPC conversation that turns an NPC calls 4160 / 4161 (212 of the 555 call sites each).

## 2. The commands

| id | bank | args | shape; feature | call sites | proposed stage-A answer |
|---|---|---|---|---|---|
| 125 | common | 0 | spawn-or-wait; cmp_calendar | `f007.bf` x3 (3 packs) | consume 0, return 1 (the calendar view is not shown) |
| 126 | common | 0 | wait-by-name; fcl_trade | `f008.bf` x11 (11 packs) | return 1 (no task named fcl_trade exists: the wrapper returns 1 when the task is gone) |
| 127 | common | 0 | wait-by-name; fcl_costume | `f011.bf` x2 (2 packs) | return 1 (no task named fcl_costume) |
| 128 | common | 1 | spawn-or-wait; fcl_book_store | `f008.bf` x11 (11 packs) | consume 1, return 1 (the book store is not shown) |
| 130 | common | 0 | spawn-or-wait; cmp_book | `f007.bf` x3 (3 packs) | consume 0, return 1 (the book view is not shown) |
| 138 | common | 0 | direct; costume state of the current actor (table at 0xD854E4 + 0x44 * costume, 8-entry list) | `f011.bf` x4 (2 packs) [result read at 4 of 4] | result 2 (the handler gives 2 when the actor is not in its list; the scripts test 0, then 1, else the default branch) |
| 140 | common | 2 | direct, multi-frame; unit action (bf-quiz-channel-and-unentered-commands.md) | `f007.bf` x21 (3 packs), `f008.bf` x11 (11 packs) | consume 2, return 1 (that document; already specified) |
| 176 | common | 0 | direct; bit 2 of the dword at +0x3C of the block referenced by 0x4DDC32C | `f007.bf` x3 (3 packs) [result read at 3 of 3] | result 0 (the block is absent) |
| 189 | common | 0 | no handler in the 2020 build (id newer than it); album (procedure album_read_event of f007.bf) | `f007.bf` x3 (3 packs) | OPEN: consume 0, return 1 if the script must run; the pinned 2023 body is not in the repository |
| 190 | common | 0 | no handler in the 2020 build; album (same procedure) | `f007.bf` x3 (3 packs) | OPEN: as 189 |
| 191 | common | 2 | no handler in the 2020 build; album (procedure album_read_bgm_play) | `f007.bf` x3 (3 packs) | OPEN: consume 2, return 1 (args pushed 9, 31 before the call) |
| 4156 | field | 0 | direct; resets the party animation records of 27 entities | `f007.bf` x3 (3 packs) | consume 0, return 1 |
| 4158 | field | 0 | task start; room/party selection task ("RoomRack Setting") | `f007.bf` x3 (3 packs) | consume 0, return 1 (the selection is not started) |
| 4159 | field | 0 | wait-by-name; "RoomRack Setting" | `f007.bf` x3 (3 packs) | return 1 (no such task) |
| 4160 | field | 2 | direct; turn an entity towards (mode 0) or away from (mode 1) the player; the pair 4160/4161 is the most used field command | `f006.bf` x22 (11 packs), `f008.bf` x22 (11 packs), `f011.bf` x4 (2 packs), `n006_005.bf` x72, `n008_001.bf` x16, `n008_009.bf` x2, `n010_002.bf` x13, `n011_001.bf` x61 | consume 2, return 1 (no turn is started) |
| 4161 | field | 1 | wait; waits until the turn started by 4160 has finished (yields while the controller state is 5 or 6) | same scripts and counts as 4160 | consume 1, return 1 |
| 4164 | field | 2 | direct; sets a flag dword in the private block of the entity controller owner task | `f006.bf` x22 (11 packs) | consume 2, return 1 |
| 4165 | field | 1 | direct; picks an animation/action for an entity (36-byte rows at 0x21EB4A40) | `f006.bf` x11 (11 packs) | consume 1, return 1 |
| 4175 | field | 0 | direct; a dword of the structure referenced by the task object at 0xDCABB0 | `n010_002_yoru.bf` x1 [result read at 1 of 1] | result 0 (the object is absent: documented 0) |
| 12356 | event | 1 | spawn-or-wait; evtEvent / evtEdit | `event_data/script/e102_001a.bf` x2 | consume 1, return 1 (the stage-A owner answers it with the no-task branch already) |
| 12357 | event | 4 | spawn-or-wait; cmmShowSequence | `event_data/script/e102_001a.bf` x2 | consume 4, return 1 (the stage-A owner answers it with the no-task branch already) |
| 12364 | event | 3 | no handler in the 2020 build; unknown (f007.bf: called as 12364(0, 2, 0), the result is ANDed / compared with 0) | `f007.bf` x6 (3 packs) [result read at 6 of 6] | OPEN: consume 3, result 0 (both script uses assume a flag result; the value that keeps the early branch is not known) |

Evidence, per row (addresses are of the 2020 i386 image; `bf-handler-catalogue-i386.md` and `bf-field-commands-i386.md` are the sources; nothing here ran in the port):

* **126, 127, 4159 (wait-by-name)**: the handler only looks the feature task up by name and returns 1 when it is gone: with the feature never started, 1 is the exact answer. **125, 128, 130, 4158 (spawn-or-wait / task start)**: at stage 0 the wrapper reads its arguments and creates the feature task; the stage-A world has none of these features (calendar, book store, book view, room / party selection), so the entry consumes the arguments and returns 1 (the script goes on as if the screen had been closed); the four results are unread.
* **4160 / 4161** (the two most used field commands, 7,160 uses in all installed scripts; section 5.1 of `bf-field-commands-i386.md`): 4160 `(entity key i0, mode i1)` starts a turn of the entity towards (mode 0) or away from (mode 1) the player; 4161 `(entity key)` yields while the entity's controller state is 5 or 6 and returns 1 otherwise. With no turn started 4161 returns 1 at once, so 4160 = consume 2, return 1 and 4161 = consume 1, return 1 is a consistent pair (the NPC does not turn: a labelled stage-A deviation). Both results are unread at every call site. Argument order: `i0` is the value pushed last (`PUSHIS 0; PUSHIS 12; COMM 4160` = entity 12, mode 0).
* **4164 `(entity key, selector)`, 4165 `(entity key)`**: set a flag in the controller's owner task / pick an animation of the entity; both need the Golden entity controller that the guest does not have: consume the arguments, return 1. Results unread.
* **4156** resets the party animation records of 27 entities (no effect without them); **4175** returns a dword of a structure of the task object at `0xDCABB0` and **0 when that object is absent** (documented; read at its one call site); **176** returns bit 2 of the dword at `+0x3C` of the block referenced by `0x4DDC32C` (absent block: 0; the three call sites compare the result with 1: `PUSHIS 1; COMM 176; PUSHREG; EQ`, the leading push is the comparison literal, not an argument).
* **138** is a direct handler (533 words, helper `0x5FFB00`, decompiled for this document): for the current actor it looks the actor's costume id up in an 8-entry list of the costume record and returns **3** when the id is `0x600`, **0 / 1** (bit 8 of the record) when the id is in the list, **2** otherwise; `f011.bf` tests the result against 0, then 1, else a default branch (4 sites, 2 packs). The stage-A answer 2 takes the default branch; a proposal, not verified.
* **140** was specified before (`bf-quiz-channel-and-unentered-commands.md`: consume 2, return 1); it is listed because `f008.bf` and `f007.bf` need it to start.
* **189, 190, 191, 12364 have no handler in the 2020 build** (ids newer than it; the pinned 2023 bodies are not in the repository). 189 and 190 are called without arguments at the start of the album procedures of `f007.bf` (`album_read_event`) and 191 with `(9, 31)` before a jump in `album_read_bgm_play`; 12364 is always called `(0, 2, 0)` and its result is ANDed with a previous value (first site) or compared with 0 (second site). The table gives the answer that keeps the script loadable (consume the arguments, return 1 for 189..191; **result 0 for 12364, value not verified**); whether those procedures are reachable before the dungeon is not known.
* **12356 `(1 arg)`** is spawn-or-wait `evtEvent` / `evtEdit`, **12357 `(4 args)`** spawn-or-wait `cmmShowSequence` (`bf-handler-catalogue-i386.md`): the stage-A owner already answers both with the no-task branch (consume the arguments, return 1).

## 3. How to use this

Add the 22 ids to the stage-A table in the order of the first stalls: **140, 126, 128, 4160, 4161** (`f008.bf`), then **4164, 4165** (`f006.bf`), then **125, 130, 176, 4156, 4158, 4159, 189, 190, 191, 12364** (`f007.bf`), then **127, 138** (`f011.bf`) and **4175** (`n010_002_yoru.bf`); 12356 / 12357 are already in the stage-A owner's tree. With them the scan of these 70 scripts is empty: `golden_bf_first_days.census` over the installed scripts returns exactly the committed 22 ids today, and the test asserts that the 22 answers cover them with the catalogue's argument counts.

## 4. Not covered

The scripts of fields 13 and above, the NPC scripts of the other fields, the event scripts of the calendar between the prologue and the first dungeon beyond `e102_001a` (the social-link and `eNNN` scripts that only miss 150 / 132 were covered by the scheduler document; the Golden-only dungeon events `e070/e075/e080_5xx` use the quiz / channel family of `bf-quiz-channel-and-unentered-commands.md`). A different stage-A table (the stage-A owner's current one) changes which ids count as missing, not the call-site data in the map.
