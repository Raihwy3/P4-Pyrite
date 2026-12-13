# The ten Golden-only BF commands of `field.bf` (12 call sites): interpreter-table entries for stage A

Status: **specified; executable exact model, stage-A table entries, play-data layout and call-site scanner**: `tests/golden_bf_field_only_test.py` and `golden-bf-field-only-commands-map.json` (command ids, call sites, immediate pushes, counts and the recovered layout offsets only). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size. Handler bodies are the original 32-bit Steam build's (`P4G.exe`, PE timestamp 2020-06-29, SHA-256 `045df0f213fd65fd2477a7a394bbfb2e2e717b451adb5433995abf728019dfda`, RomWright decompiles; the same image and conventions as [bf-field-commands-i386.md](bf-field-commands-i386.md) and `bf-first-dungeon-commands-i386.md` (the first-dungeon document of the same series), which hold the longer reading of each command); where the pinned 2023 Steam or Switch body is known and differs, that body wins.

## 1. Which commands, where

The load-time scan of Golden's `field/script/field.bf` (`init_free.bin` member, 215,762 bytes) finds **2,168 command calls**; **12 of them** call a command that is neither in the PS2 interpreter table (the PS2 groups hold 121 / 51 / 276 / 61 records: common ids above 120 and field ids above 50 are Golden-only) nor in the stage-A table of `golden_bf_field.c` (144..147, 4147, 16385..16387). Ten distinct commands, all arity 0 except 4167 (4):

| Call site (word pc) | Command | Group/index | Immediate pushes before it |
|---|---|---|---|
| 50 | **4149** (0x1035) | field 53 | 0 |
| 182 | **4155** (0x103B) | field 59 | 1 |
| 1198, 2291 | **4167** (0x1047) | field 71 | 4 (1198) |
| 1199, 2292 | **4168** (0x1048) | field 72 | - |
| 1522 | **4150** (0x1036) | field 54 | 64, 32, 0 |
| 1536 | **4151** (0x1037) | field 55 | 16, 96, 1 |
| 9301 | **154** (0x9A) | common 154 | - |
| 9434 | **155** (0x9B) | common 155 | - |
| 9482 | **156** (0x9C) | common 156 | - |
| 15267 | **141** (0x8D) | common 141 | - |

Over all other installed BF scripts (1,080 scanned in `data.cpk`/`data_e.cpk` and the two init packs; 41 contain at least one of these commands) the same commands occur in 10 (141), 14 (154), 15 (155), 14 (156), 1 (4149), 10 (4150), 2 (4151), 19 (4155), 36 (4167) and 70 (4168) calls; the all-installed use counts of the earlier documents are higher (141: 127, 154: 360, 155: 387, 156: 360, 4149: 9, 4150: 90, 4151: 18, 4155: 36, 4167: 77, 4168: 136) because they also count scripts inside event packs.

**The PS2 guest has none of the objects these handlers operate on.** The Golden-only commands are Golden features (a 24 x 16 dungeon floor object table, the `party costume talk` task, the `sdlScheduler` and `ADN_SERVER_CASH` tasks, the play-data snapshot, the scene-state swap); each handler first tests for its object and has an "absent" branch. The stage-A entries are the handlers specialised to the world the guest has.

## 2. The entries (exact contract, then stage A)

Every handler returns 1 (continue) except where a **yield** (return 0, interpreter re-enters the command next frame) is stated. "Result" = the BF result register (written as an integer). `tests/golden_bf_field_only_test.py` holds an exact model of each handler over a small world (`exact_*`) and the stage-A table (`STAGE_A`); `specialisation_holds` proves that each stage-A entry equals the exact model run in the empty world, except the three labelled ones.

| Command | Exact (2020 build) | Stage-A table entry |
|---|---|---|
| **4149** `0x68C1D0`, 0 args | `memcpy(0x4DDC3B0, 0x4DE66F8, 0xA344)`: **restore the live play data from its snapshot** (section 3: the block is the whole play-data / save block; the snapshot is made by `0x72D9E0`, `memcpy(0x4DE66F8, 0x4DDC3B0, 0xA344)`, which has no direct caller: it is reached through a function pointer). Returns 1, no result. | **no-op, return 1** (labelled deviation: the guest has no Golden play-data domain and no snapshot, so a restore could only zero or corrupt state). The script calls it once, at word 50, under a condition on the result of common command 2 (`COMM 2; PUSHIS 0; PUSHLIX 16; EQ; IF`). Which event takes the snapshot, and so when a restore is meaningful, is **not read**. |
| **4150** `0x68C200`, 0 args | If the dungeon floor task (`[0xDCABC0]`, looked up with `0x82BCE0`) is gone: result 0. Else scan rows 0..23 x slots 0..15 of the floor's object table (`+0x118`, row-major, each slot a pointer to a task whose block `+0x40` is the object): result 1 on the first live slot whose object byte `+0xA8` is 1 **and** whose bit is set in the row's 16-bit mask (`[0x4E0A8B8]`, one halfword per row), else 0. | **result 0, return 1** (floor task gone). |
| **4151** `0x68C300`, 0 args | As 4150 with the object byte `+0x04` equal to 6. | **result 0, return 1**. |
| **4155** `0x68C9D0`, 0 args | Result = `[0xDDBE48] == 1`. The dword is a cache refreshed by `0x6563F0` (reader `0x6563E0`): `(state word at +8 of the block of the task at [0x21EB4A28]) == 0x3FF`, only while that task pointer is nonzero. | **result 0, return 1** (no such task, the cache is never set). |
| **4167** `0x68CA10`, **4 args** | If a task named `party costume talk` exists: nothing. Else reads `i3 -> u16`, `i2 -> u16`, `i1 -> s32`, `i0 -> u16` (accessor index 0 = topmost), creates the task with a 24-byte private block and stores the mode (`i0` 0..6 -> 5..11; other values store nothing), `i1` at +0x10 (only when nonzero), `i2` at +0x14, `i3` at +0x16. Returns 1. | **consume 4 arguments, create nothing, return 1** (labelled deviation: no party costume dialog). |
| **4168** `0x68CB30`, 0 args | Return 1 when no task `party costume talk` exists, 0 (yield) while it does. | **return 1** (always absent; consistent with 4167 creating nothing). |
| **154** `0x764330` / **155** `0x7643C0`, 0 args | The exact swap pair of `bf-first-dungeon-commands-i386.md` (the first-dungeon document of the same series) section 2 over the 0x29F-dword staging block (pointer in `[0x4E0A834]`): 154 captures the live state into the block and applies the previous scene state (the default state while the scene-present bit `0x10` of flags `+0x28C` is clear); 155 captures into a temporary, applies the block, stores the temporary as the new block and sets the bit. State = item count bytes, the equipment halfwords of party slots 1..10 except 5, one dword (money-like) and the flags `0x200..0x2FF`. Round trip proven in `test_swap_pair`. | **no-op, return 1, both** (labelled deviation: no scene state; the player's inventory, equipment and flags stay as they are, which is what an unswapped scene would see). |
| **156** `0x7B5AA0`, 0 args | If `[0x4E5DC6C] != 0` and a task `ADN_SERVER_CASH` exists: store `0x16` into the halfword at `+2` of its block. Returns 1, never yields. | **no-op, return 1** (the task belongs to the platform's network-content layer). |
| **141** `0x689A30`, 0 args | Gate `0x6623F0`: with a field map, walk its entity list (`+0x0C`, linked through `+0x13C`): an entity with a nonzero `+0x168` whose check `0x822E90` returns 0 **yields**. Else, if a task `sdlScheduler` exists, set bit 0 of the dword at `+8` of its block; call the mode setter `0x795D50(0, 2)`; return 1. | **return 1** (no field map: the gate passes; no scheduler task; the mode switch is not modelled). The command is the start request of the Golden **day scheduler** (call site 15267, right after common 22/23 under a condition on common 2): with no scheduler task the stage-A day does not advance through this path (how the guest's own scheduler is started for a Golden script was not read). |

No stage-A entry yields: the objects a yield would wait for do not exist, and a wait without the object would hang the script forever (`test_stage_a_is_the_specialisation` asserts it).

## 3. The play-data block (answers "what is the 0xA344-byte block")

`0x72B6C0` (the play-data initialiser) `memset`s **`0x4DDC3B0` (0xA344 bytes)** and publishes the pointer of every sub-structure the engine uses into globals: this block is the **whole play data (save data) of the running game**, and `0x4DE66F8` is the copy right behind it (live + 0xA348). Offsets inside the block (global holding the pointer -> offset; `golden-bf-field-only-commands-map.json`, `play_data.offsets`):

| Global | Offset | What (from the other documents) |
|---|---:|---|
| `[0x4DF0A3C]` | 0x0000 | the block itself |
| `[0xD854B4]` | 0x0010 | INFERRED: the money-like structure (the same structure holds the table command 138 reads) |
| `[0xD854DC]` | 0x0040 | inventory count bytes, one per item id (0xA00 bytes) |
| `[0xDC54E8]` | 0x0C84 | party records (stride 0x84) |
| `[0x4E1CE40]` | 0x11AC | **global flag block**, `[0x4E1CE44]` = **0x1A00 = 6,656 flags** (832 bytes); flag bit `i` is `dword[i >> 5] bit (i & 31)`; the block's dword +0x28C holds the scene-present bit 0x10 and the another-world bit 0x10000 |
| `[0x4E1CE4C]` | 0x14EC | a second bit area, `[0x4E1CE48]` = 0x100 bits |
| `[0xD85418]` | 0x18EC | the current-day structure (command 4166's row index, phase byte at +2) |
| `[0xDC6618]`, `[0xDC661C]`, `[0xDC8DD4]` | 0x18F8, 0x1A70, 0x1B20 | `[0xDC661C]` is read by the `cmp_book` list (one halfword per book entry); the other two not read |
| `[0xDC71F8]`, `[0xDC728C]`, `[0xC522F0]`, `[0xC522F4]`, `[0xDC7284]` | 0x2520, 0x5520, 0x5540, 0x5608, 0x577C | further save-state tables (not read here) |
| `[0x4E5DC78]` | 0x9720 | not read |
| `[0x4E0A838]` | 0x97A0 | the trophy counter block (command 150) |
| `[0x4E0A834]` | 0x98A0 | the 154/155 staging block (0x29F dwords) |
| `0x4DE66CC` | 0xA31C | the language global (`[0xBFEF78]`) |

Consequences: (a) the Golden flag space is **6,656 flags**; the highest flag id used by Golden's `comutbl.bin` is 5,690 (see [fld-data-task-golden-vs-ps2.md](fld-data-task-golden-vs-ps2.md)), inside it. (b) 4149 is the only command of the ten that touches the block as a whole; the snapshot is a plain memcpy and the whole block is what a Golden **save** would contain, so a later native play-data domain implements 4149 as "copy snapshot over live" together with the snapshot trigger.

## 4. What stage A changes in the scripts (labelled deviations)

* 4149, 154/155: the player never gets the "restore" / "scene state" behaviour (the script flow continues).
* 4167/4168: no party costume dialog (the costume talk is skipped, the following 4168 continues at once).
* 141: no scheduler start request from this path (see the 141 row).
* 4150/4151/4155/156: the exact "object absent" behaviour (no deviation from the 2020 build, which runs the same branch when the object is absent).

## 5. First checks in the boot witness

1. The BF load-time scan no longer names 4149/4155/4167/4168/4150/4151/154/155/156/141 as unimplemented for `field/script/field.bf` (the first refused command was 4149 at word 50).
2. The field script proceeds past word 50 and the first 4155/4167/4168 sites; a hang at a command that is expected to continue is a bug in the entry, not in the script.
3. `field.bf` calls no other Golden-only command: 4152..4166 and 4169..4175 (specified in [bf-field-commands-i386.md](bf-field-commands-i386.md)) are not called by it; scripts that do call them (event scripts) need their own entries.

## 6. Not verified here

* No witness: nothing of the table has run in the engine.
* Which event takes the play-data snapshot (`0x72D9E0` is reached through a pointer), hence when 4149 matters; the identity of the task at `[0x21EB4A28]` (4155) and of the mode numbers of `0x795D50` (141).
* The exact semantics of the dungeon-floor object bytes `+0xA8` and `+0x04` (4150/4151).
* Whether skipping the scene-state swap (154/155) is safe for the scenes that use it (only the call sites 9301/9434 in `field.bf` were looked at; the scene's own script flow was not).
