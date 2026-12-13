# Golden-only BF commands of the day scheduler, `dungeon.bf` and the PS2-named event scripts: stage-A table entries

Status: **specified; exact handler models, stage-A table entries, census and call-site scanner**: `tests/golden_bf_scheduler_test.py` and `golden-bf-scheduler-commands-map.json` (ids, call sites, counts, registry arities and handler addresses, and the difficulty-preset flag numbers only). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size. Handler bodies are the original 32-bit Steam build's (`P4G.exe`, PE timestamp 2020-06-29, SHA-256 `045df0f213fd65fd2477a7a394bbfb2e2e717b451adb5433995abf728019dfda`, RomWright decompiles; same image and conventions as `bf-field-commands-i386.md` and `bf-handler-catalogue-i386.md`, which hold the shared dispatcher contract and the catalogue rows this document refines). The sibling document `bf-field-golden-only-commands-table.md` (field.bf: ten commands) uses the same method and the same "object absent" reading; where the pinned 2023 Steam or Switch body is known and differs, that body wins.

## 1. The boot witness and the census

After NEW GAME the boot asks for `DATA/SCHEDULER/SCHEDULER_04.BF` and the Golden BF gate refuses it: `2 of 4613 command calls are not implemented; first command 151 at word 30473`. The file is **April** (`scheduler_MM.bf` = month MM; the game starts on 4/11), so the whole first-dungeon calendar passes through it. Golden's `data.cpk` holds the same twelve files as the PS2 disc.

Scan of the twelve Golden `scheduler_MM.bf` against the PS2 interpreter table (121 / 51 / 276 / 61 records) plus the stage-A table of the field.bf document (141, 144..147, 154..156, 4147, 4149..4151, 4155, 4167, 4168, 16385..16387):

| File | Command calls | Not implemented (command @ word) |
|---|---:|---|
| `scheduler_01` | 4,444 | none |
| `scheduler_02` | 4,619 | **188** @ 32343 (141 @ 31727 is in the field.bf stage-A table) |
| `scheduler_03` | 132 | **164** @ 1015 |
| `scheduler_04` | 4,613 | **151** @ 30473, **150** @ 30972 |
| `scheduler_05` .. `scheduler_12` | 4,505 / 4,517 / 4,527 / 4,531 / 4,511 / 4,524 / 4,587 / 4,657 | none |

Besides these, every month calls commands of the field.bf stage-A table (146/147 stamps in all twelve, 4147 in eleven, 16385..16387 in six months, 144/145 in December, 141 in February: the entries of `golden_bf_field.c`, map `scheduler.stage_a_table_hits`).

So **four commands** open all twelve schedulers: 150, 151 (April, reached right after NEW GAME), 164 (March, true-end) and 188 (February, last-day fade).

Census of every installed BF (1,079 distinct scripts over `data.cpk`, `data_e.cpk` and both init packs; 621 have a PS2 counterpart of the same name, 458 are Golden-only): 242 scripts call at least one command that is neither in the PS2 table nor in the stage-A table. For the **621 PS2-named scripts** (the events and field scripts the PS2 engine itself would request by name) the union of the missing commands is exactly **17**: `132 140 150 151 164 188 4152 4153 4154 4162 4163 4166 12355 12359 12360 12363 12365` (map `census.ps2_named_missing_commands`). The 458 Golden-only scripts add 181 distinct commands, almost all in Golden's own field machinery (`field/script/ns#_#.bf`, `dungeonat*.bf`, `n#_#.bf`, `f#.bf`, the party "aegis" family, `npccomu.bf`) and in the quiz/channel family of section 5; none of them is on the scheduler path.

Which scripts the first dungeon actually loads: `field.bf` (done), `support.bf`, `scheduler_04/05.bf` (this document), `field/script/dungeon.bf` (the dungeon floor script; PS2-named, six missing commands, section 3) and the PS2-named event scripts of the calendar (the social-link `comuNN`/`e*_*a.bf` set: 150 and 132 only).

## 2. The scheduler commands

### 2.1 Command 151 = `mode_init`: the new-game difficulty / custom-mode screen

Handler `0x71DEB0` (spawn-or-wait, 0 arguments). Stage 0 (VM stage float `+0x144` equal to 0): looks up (and, per the build, ignores) an older `mode_init` task, creates the task `mode_init` (private block, entry `0x719920`, destructor `0x71A240`) and **yields**. Afterwards: looks the task up by name; while its state number (first dword of the block) is `<= 0x11` it yields; once it is above `0x11` it stores the task block's dword at `+4` into the BF result register (`ctx+0x110`, type byte `ctx+0x53 = 0`) and returns 1.

The task (`0x719920`, 18 states) is Golden's **difficulty selection**. It loads the arc `title/mode_custom.arc` (a PAK v2 `init_free.bin` member: `mode_custom.bmd`, `mode_custom_help.bmd`, `modeTable.bin`, `difficulty01.spr`), shows the five difficulties named by `0x719780` (`VERY EASY`, `EASY`, `NORMAL`, `HARD`, `VERY HARD`; selection index 0..4, **initial cursor = 2 = NORMAL**, block `+4` is a halfword), optionally the per-option "custom" page, asks for confirmation through message windows (`0x25` confirm, `0x26` second confirm, `0x21 + n` explanation pages when the confirmed-once flag bit (flag-block byte `+0x100` bit 0) is clear), then runs the applier `0x719780`:

* for each of the option columns (six, the `modeListTable.dat` rows: damage taken, damage given, EXP won, money won, retries in dungeons, retries in battles) it clears the global flags named by the column's flag list and then sets the flag of the chosen preset value (flag bit `i` is `dword[i >> 5] bit (i & 31)` of the global flag block `[0x4E1CE40]`);
* it stores `selection + 1` (1..5) in the dword at **`+0x1FC` of the second bit area** (`[0x4E1CE4C]`, play data `+0x14EC`), the difficulty word.

`modeTable.bin` is itself a small archive of eight named tables: `modeInitTitleName.dat`, `modeCustomTitleName.dat`, `modeListTable.dat` and `modePresetTable_{SAFETY,EASY,NORMAL,HARD,RISKY}.dat` (SAFETY = VERY EASY, RISKY = VERY HARD). The flags are **4100..4109** (0x1004..0x100D, inside the 6,656-flag Golden flag space), one pair per two-sided option: 4100/4101 damage taken, 4102/4103 damage given, 4104/4105 EXP, 4106/4107 money, 4108 dungeon retries, 4109 battle retries (direction names INFERRED from which preset sets which flag). Preset flag sets (map `mode_presets`): SAFETY {4101, 4102, 4104, 4106, 4109}, EASY {4101, 4102}, **NORMAL {}**, HARD {4100, 4103}, RISKY {4100, 4103, 4105, 4107, 4108}.

**Stage-A entry: return 1 at once, no result needed** (the script never reads it: the next instruction is `PUSHIS 0; COMM 112`). The default NORMAL applies **no flag** and the new-game play data starts with all of 4100..4109 clear, so skipping the screen yields exactly the NORMAL state except for the difficulty word `+0x1FC = 3` (the PS2 guest has no play-data domain to hold it; the later native play-data domain sets it). Labelled deviation: **the player is not asked for a difficulty** (the screen, its messages and the confirmation are skipped; NORMAL is chosen). The exact applier is modelled in the test (`apply_mode`) and checked against the real `modeTable.bin` on the owner PC.

### 2.2 Command 150 = trophy / achievement counter update

Handler `0x76B0E0`, **2 arguments** (read as `i1` then `i0`; `i0` = the counter id, `i1` = a value), no BF result: it calls `0x76AA30(i0, i1)` and returns 1. `0x76AA30` is a switch over 45 ids (1..0x2E): 33 ids (the 32 plain ones and `0x2E`) call the notification `0x748E20` (a trophy unlock) unconditionally; 9 ids increment a saturating byte of the block and notify by threshold (id `0x0A` byte 0, threshold 50; `0x14` byte 4, 50; `0x15` byte 5, 100; `0x18` byte `0xF8`, 50; `0x20` byte `0xF9`, 5; `0x22` byte `0xFA`, 5; `0x25` byte `0xFB`, 3; `0x2C` byte `0xFD`, 3; `0x2A` byte `0xFC`, which notifies in every range); id `0x12` sets bit `i1` in a 60-dword bitmap (`+8`) and counts newly set bits in byte `+6` (threshold 250); ids `0x0E` and `0x10` choose by the value `i1` (`0x0E`: 100 or more picks trophy 15, else 14; `0x10`: 50 or more notifies, else nothing). Status: READ-PARTIAL (the thresholds and byte offsets are read from the switch; the notification and the trophy identities are the platform layer's). The scheduler call at word 30972 is `PUSHIS 0; PUSHIS 43; COMM 150`: **`i0 = 43 = 0x2B`, an unconditional unlock**.

150 is also the most used of the missing commands elsewhere (44 PS2-named scripts, the social-link and event scripts).

**Stage-A entry: consume 2 arguments, return 1, no result** (the guest has no trophy block and no platform notification; labelled deviation: no trophy counter advances, no unlock is shown). Never yields.

### 2.3 Commands 164 and 188 = ending fades (`CLD_TRUE_END_FADE`, `CLD_BALENTAIN_TO_BYEBYE`)

Handlers `0x4F4630` (164, March, true-end) and `0x4F90D0` (188, February, final day). Both are wait-by-name wrappers on a timing gate: while the VM stage float `+0x144` is below a limit (10.0 for 164, 5.0 for 188) and the "second entry" float `+0x13C` is below the same limit they yield; at the limit they create the named task (`0x4F45B0` / `0x4F9030`, a fade object that, for 188, also rewrites the current-day structure `[0xD85418]`: phase byte `+2 = 5`, day word `+8` from `0x4F02A0`, `+10 = 0`, `+4 = 1`) and yield; later entries yield until the task is gone. They occur once each, in the last two calendar months, never on the first-dungeon path.

**Stage-A entry: return 1 at once, no result** (labelled deviation: no ending fade, and the end-of-calendar day structure is not rewritten; these two months need their own native calendar owner). Never yields (a task wait for an object that does not exist would hang the script).

## 3. `field/script/dungeon.bf` (PS2-named): the five floor queries, 12363, 12365

`dungeon.bf` calls 4152 (7 sites), 4153 (7), 4154 (8), 4162 (7), 4163 (4) and 12363 (1), all in the 2020 build's dungeon-floor machinery (the same floor task `[0xDCABC0]` and 16 x 16 cell grid as 4150/4151 in the field.bf document). Every query reads the BF result as integer 0/1 (result register `ctx+0x110`, type byte `ctx+0x53 = 0`), returns 1 and never yields.

| Command | Handler | Args | Exact (2020 build, floor task alive) | Floor task absent (the guest's world) | Stage-A entry |
|---|---|---:|---|---|---|
| 4152 | `0x68C400` | 0 | result 1 when a resident actor in the player's neighbour-cell class sits on a floor cell of type 9..14 with flag-nibble 2 and `0x76C300` is zero | result 0 | **result 0, return 1** |
| 4153 | `0x68C5B0` | 0 | among 8 records (stride `0x16C`) one live record in the player's cell class: result 1 if its second dword is 0, else 0 | result 0 | **result 0, return 1** |
| 4154 | `0x68C720` | 0 | result 1 when the player's cell class equals the class of the stored target cell (two bytes before the grid) | result 0 | **result 0, return 1** |
| 4162 | `0x68C810` | 0 | as 4152 over the map's entity list `+0x0C` | result 0 | **result 0, return 1** |
| 4163 | `0x68B940` | 1 | walks the map list `+0x28` for the key `i0`, resets the animation slot of the scene's floor-side record to 5 | no field map: nothing | **consume 1 argument, return 1** |
| 12363 | `0x54C830` | 0 | in the 23-record (16 bytes each) "new entry" table `[0xDC6618]` (play data `+0x18F8`) makes sure an entry with id `0x20` exists and is marked | table absent: nothing | **return 1** (labelled: the camp-menu entry 0x20 is not unlocked) |
| 12365 | none | ? | the 2020 build has **no handler** (id newer than the build; with 189, 190, 191, 12364) | | **stays refused by name** (3 calls, `e700_100a.bf`, late game; the pinned 2023 body is needed) |

Consequence: with these entries `dungeon.bf` loads and every floor query answers "no" (no encounter in range, no treasure in range, target not reached); the dungeon logic that depends on the answers is Golden's own and needs the Golden floor domain; stage A only lets the script load and run.

## 4. The remaining PS2-named commands

| Command | Handler | Args | Reading | Stage-A entry |
|---|---|---:|---|---|
| 132 | `0x5240D0` | 2 | spawn-or-wait: when stage 0 reads `i1, i0`, (if `i1 != 1`) clears the backlog (`0x54BB00`), takes the next pending record (`0x54EDF0`; none: returns 1), sets the `skip noise` / `itfBacklogDraw` flags and starts the `cmp_skill_add_proc` task (`0x523FE0` with three record halfwords), then yields until the task is gone, finally releasing the flags. Used by 37 PS2-named scripts (the social-link rank-up events) and 33 Golden-only ones. | **consume 2, return 1** (no skill-add popup; labelled deviation) |
| 140 | `0x78E870` | 2 | direct (callees `0x78EEC0`, `0x78F360`, `0x78FB50`, `0x78FFF0`): not read; one PS2-named call (`e860_034a.bf`, post-game) | stays refused by name |
| 4166 | `0x689730` | 0 | result = signed byte of the per-day table `0x9D2630` (6-byte rows, cell `+2` for phase 0/1, `+4` for phase 2..5; see `bf-field-commands-i386.md`); 4 PS2-named scripts (late-game events) | needs the table and the day index: **not entered** (stays refused by name) |
| 12355 | `0x59D780` | 2 | setter of ten dwords at `0xDC6DE0`: index `i0` (unsigned compare, 10 or more does nothing), value `i1` | **exact**: ten-dword array, no yield, no result (the test model is the entry) |
| 12360 | `0x59D7C0` | 1 | getter of the same array: result = dword, or `0xFFFFFFFF` when the (signed) index is 10 or more; a negative index reads the dword before the array in the 2020 build | **exact**, negative index reads 0 (the dword before the array is another variable of the build) |
| 12359 | `0x56A6F0` | 1 | spawn-or-wait: the fishing minigame (`cmmFishingDATA`, `cmmFishingBaitSelect`); 1 PS2-named call (`e860_082a.bf`, post-game) | stays refused by name |

## 5. Golden-only quiz / channel family (not on the scheduler path)

The Golden-only dungeon events `e070_5xx`, `e075_5xx`, `e080_5xx` (41 scripts) call a closed family of 16 commands: 161, 162, 163, 165 (the "channel" work block `0x4DDC2F4` and its request/wait/release), 168 (an `evtEvent`-child spawn), 169, 170, 178, 182 (the `ch_quiz_*` tasks), 171, 172, 174 (the three-mode work block `0xDDC2C4`: 174 starts mode `i0`, 171 advances, 172 finishes), 181 (result = `0x711660`), 186 (`fnt_telop_res`), 187 (four calls of `0x70C750`), and 12355. They are structurally read in the catalogue (`bf-handler-catalogue-i386.md` rows 161..187) but **not specified here**: every script that calls one stays refused by name (G-D1), which is the intended gate for a minigame family that needs its own task owner.

## 6. The stage-A table (summary)

| Id | Args | Result | Yields |
|---:|---:|---|---|
| 150 | 2 | none | never |
| 151 | 0 | none (exact result would be the selection halfword) | never |
| 164, 188 | 0 | none | never |
| 132 | 2 | none | never |
| 4152, 4153, 4154, 4162 | 0 | 0 | never |
| 4163 | 1 | none | never |
| 12355 | 2 | none (writes the array) | never |
| 12360 | 1 | the array dword (or `0xFFFFFFFF`) | never |
| 12363 | 0 | none | never |

With these thirteen entries the twelve `scheduler_MM.bf` files, `dungeon.bf` and all 37 social-link scripts that only miss 150/132 pass the BF compatibility scan. The test asserts (a) the scan result on synthetic scripts and, on the owner PC, on the real files (`4613` calls, `2` missing in April, ...), (b) each entry equals the exact model run in the empty world (except the labelled ones), (c) the difficulty applier against the real `modeTable.bin`.

## 7. Not verified here

* No witness: nothing of the table has run in the engine. First checks: the April scheduler loads (`Golden gate: refused ... SCHEDULER_04.BF` gone) and the boot runs past word 30473 / 30972 without a retry loop on `ADXF open: VOL:SCHEDULER_04.BF not found`; `scheduler_05` (the next month) and `dungeon.bf` load.
* Whether the PS2 interpreter's argument-slot dispatch pops 150's two arguments the same way as the Golden one (the arities equal the 2020 registry; the stage-A table declares them).
* The scheduler-driven path past 4/11 (which proc runs on which day) was not walked: the commands were found by scanning every call site of the twelve files, not by executing them.
* The trophy thresholds and the identities behind 150's ids (platform layer); the pinned 2023 bodies of 12365 and the 189..191 range.

## 8. Addendum: who takes the play-data snapshot that 4149 restores

The companion document `bf-field-golden-only-commands-table.md` left open which event takes the snapshot (`0x72D9E0` has no caller and no pointer anywhere in the 2020 image: it and `0x72DA10` are only the opposite-direction copy pair of the save state helper). The live block `0x4DDC3B0` (0xA344 bytes) is copied to the snapshot `0x4DE66F8` at **`0x643C24`..`0x643C33`**, inside the state-machine function that starts at `0x643626` (a big `switch` on a mode number in ECX): in the cases **mode `0x1E` and `0x1F`**, and only when the dword at `+4` of the state block is **1 or 2**. Right after the copy the code reads the task at `[0x21EB4A28]` and tests its state word (`+8` of its block) against `0x3FF`: the same task whose state `0x3FF` ("ended") command 4155 reports. So the snapshot is a **checkpoint taken when that scene task enters its mode 30/31**, and 4149 ("revert to the last snapshot", handler `0x68C1D0`, the same 0xA344-byte copy in the other direction) is the matching **restore**; INFERRED from the difficulty options of section 2.1 (flags 4108 "retries in dungeons" and 4109 "retries in battles") that this pair is Golden's **retry** feature (game over -> retry from the checkpoint). The BF command that takes the same snapshot, **4148** (handler `0x68C1A0`, the copy live -> snapshot; the registry has it), is called by **no installed script** (0 of 1,079), so the only snapshot taker a script path can reach is the engine checkpoint above. Consequence for stage A: the unmodelled no-op of 4149 is the right entry while no retry exists (nothing was checkpointed), and the checkpoint/restore pair belongs to the future play-data owner together with the retry option. Status: the copy site and its guard are READ (disassembly); the function's name, the meaning of modes `0x1E`/`0x1F` and the task at `[0x21EB4A28]` are not.
