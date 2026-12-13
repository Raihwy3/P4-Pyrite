# MOVIE_PLAY numbers: the PS2 and Golden movie tables, the Golden-only numbers 31..44, and how stage A handles them

Status: **measured; both executables' movie tables, every BF call site of the install, the Golden direct callers, a route function and tests**: `tests/golden_movie_numbers.py` (reference tables and `stage_a_route`), `tests/golden_movie_numbers_test.py` and `golden-movie-numbers-map.json` (the 23 PS2 rows, 64 Golden rows, the 345 BF call sites, the five direct callers; no movie content). Sources: the PS2 executable (`SLUS_217.82`, SHA-256 `f90675b8a38138ddb5dc5cdf641550f41800fcb86bb499c586073e964fb41836`) with its decompilation, the 2020 Steam i386 `P4G.exe` (SHA-256 `045df0f213fd65fd2477a7a394bbfb2e2e717b451adb5433995abf728019dfda`, read with capstone; RomWright's batch decompiler was not needed), and the Golden install's scheduler scripts. Companion of [movies-golden-vs-ps2.md](movies-golden-vs-ps2.md), whose names/frames/duration measurements stand; **its section 1 table of "PS2 ids" and section 4 hazard (the "shift by one for 14..20") are corrected here**.

## 1. How the number reaches a movie, in both games

BF command `0x64` (100, `MOVIE_PLAY`, one argument `n`) is the same in both:

* **PS2**: handler `scrSendParamPair` (`FUN_00299170`) calls `sequenceRequest(0x1D, {n}, 2, 0xA)`; the sequence entry `SeqMovie_Start` (`FUN_00103440`) calls `mwPlayerCreate(0, n, ...)`, which stores `n` as `movieIndex` and the player (`mwPlayerUpdate`) reads the **movie definition table** `D_00712C50` (23 rows of `0x28` bytes: name pointer at `+4`, e.g. `sfd/P4CT014.sfd`; width and height at `+0xC/+0x10`; loop, raster, fade fields). **The row is the script number: there is no mapping function and no shift.**
* **Golden i386** (the build whose code is readable): the handler of command 100 is `0x764430` (one argument, it posts a `u16` message to the `MOVIE` task); the task's message handler `0x731EF0` reads the `u16 n` and calls the movie task creator `0x7A0C10`, which takes the row `0xA62370 + 0x50 * n` (rows of `0x50` bytes, the path `movie/<stem>.mp4` at `+0`, then four fade/loop words). **Again the row is the script number.** (A second creator, `0x6F1610`, takes rows of a second, similar table at `0xA57DA0` (no row 44) and has 13 callers; it is not on the command-100 path traced here. The 36-name table at `0x961788` of the earlier document is read by one function only, `0x7C2A60`, a loop over the 36 names that rewrites the opened path to the language variant: it is not an index table.)

### The correction

movies-golden-vs-ps2.md read the PS2 file-list table at `0x5BC186` (23 names of `0x30` bytes: `P3CTOP`, `P4CT001..012`, `P4CT014..020`, `P4CTOP1`, `P4CTOP2`, `P4SR`) as the movie table and concluded that PS2 rows 13..19 hold `P4CT014..020`, "the numbering shifts by one". That list is the CDVD file directory, not the table the player indexes. The player's table `D_00712C50` has **`sfd/P3CT030_01.sfd` at row 13 (a Persona 3 filler no script plays) and `P4CT014..P4CT020` at rows 14..20**; `P4SR` is in no player row. Therefore **script number `n` selects the same movie `P4CT0nn` in both games for 1..12 and 14..20** (the observed script arguments of both games agree), 21 is `P4CTOP1` in both, and no remap of ids 14..20 is needed anywhere.

| n | PS2 row (`0x712C50`) | Golden row (`0xA62370`) |
|---:|---|---|
| 0 | `P3CTOP` (filler) | `P4CT000` (placeholder, no file) |
| 1..12 | `P4CT001..012` | `P4CT001..012` |
| 13 | `P3CT030_01` (filler) | `P3CT000` (placeholder; the install carries a 1-frame `P4CT013.usm`) |
| 14..20 | `P4CT014..020` | `P4CT014..020` |
| 21 | `P4CTOP1` | `P4CTOP1` |
| 22 | `P4CTOP2` (the title's second attract movie) | `P4CT000` placeholder (the row keeps TOP1's fade words: the dropped TOP2 slot) |
| 23..30 | **past the table** (row 23 begins other data) | `P4CT000` placeholders |
| 31..42 | none | `P4CT031..P4CT042` |
| 43 | none | `P4CTOP3` |
| 44 | none | `P4CT043` |
| 45..49 | none | `P4CT000` placeholders |
| 50..63 | none | `CHLIVE001..006`, `CHPV001..008`, ... (the channel movies, other creator) |

## 2. The Golden-only numbers 31..44

Every call site of command 100 in the install was found by scanning each BF (`scan_calls`: COMM with id 100 and the pushed argument), including the BFs inside the field/event/battle/facility/camp arcs: **345 calls in the loose BF files and 166 more inside the field/facility arcs** (the arcs only call 3, 7, 11, 14, 15, 16 and 17). PS2-numbered movies (1..20) are unchanged; the **13 calls with `n >= 23` are all in six scheduler files** (`scheduler/scheduler_01,02,03,08,10,12.bf`), in the date procedures `sdlMM_DD_<AM|PM>_<A..D>` (month, day, time-of-day slot) and a Marie check:

| n | File (movie) | Frames / seconds | Scheduler procedure (date) |
|---:|---|---:|---|
| 32 | `P4CT032` | 2,909 / 97.1 | `sdl08_23_PM_B` (Aug 23) |
| 31 | `P4CT031` | 1,085 / 36.2 | `sdl08_30_PM_D` (Aug 30) |
| 40 | `P4CT040` | 2,047 / 68.3 | `sdl10_10_PM_B` (Oct 10) |
| 33 | `P4CT033` | 1,970 / 65.7 | `sdl10_30_PM_D` (Oct 30) |
| 34 | `P4CT034` | 2,319 / 77.4 | `sdl12_31_PM_D` (Dec 31) |
| 35 | `P4CT035` | 3,063 / 102.2 | `sdl02_11_PM_B` (Feb 11) |
| 36 | `P4CT036` | 2,336 / 77.9 | `sdl02_12_PM_B` (Feb 12) |
| 37 | `P4CT037` | 2,576 / 86.0 | `sdl02_13_PM_D` (Feb 13) and `scheduler_chk_marie_d` in scheduler_01 and scheduler_02 (the Marie route check) |
| 44, 39, 38 | `P4CT043`, `P4CT039`, `P4CT038` | 2,680 / 89.4, 1,201 / 40.1, 1,655 / 55.2 | all in `sdl03_21_PM_B` (March 21, the last day): 44 and 39 on the flag-47 branch (`COMM 10 [47,0]`), then 38 at the end under another test; the other branches play `P4CT012` and `P4CT018` as the PS2 does |

(Frames at 30000/1001 fps, from movies-golden-vs-ps2.md.) **No Golden-only number is called before August 23**: the April and May scheduler files (`scheduler_04.bf`, `scheduler_05.bf`) and the dungeon, field and event scripts of the first weeks call only PS2-numbered movies. A stage-A walk through the first dungeon never reaches a Golden-only number.

**What they are**: Golden's added animated sequences, all on dated scheduler days of the second half of the game (late August, October, New Year's Eve, mid-February, March 21) plus the Marie route check. `P4CT041` and `P4CT042` have no BF call: they are the ending tasks' movies (below); `P4CT043` is the March 21 end card (number 44); `P4CTOP3` is the Golden opening (number 43, played by the title attract, `0x716B71`).

### Direct (non-BF) players in the Golden executable

The creator wrapper `0x7A0C80` has five callers with literal numbers (`mov edx, N`): `0x716B71` plays **43** (the title attract, `P4CTOP3`); `0x7007A8` plays **39**; and the ending task (the function at `0x7753D0`, the Golden counterpart of `ed_sr`) plays **42** when data flag bit 5186 is set, else **41** when flag bit 5665 (and a state bit) is set, else **17** when data flag `0x1472` (5234, bit `0x40000` of the word at `+0x28C`) is set, else none. The last rule is the PS2's own (`edSrStartPlayback`: flag `0x1472` plays row `0x11` = `P4CT017`, 14,733 PS2 frames against Golden's 14,490, the same credits cut). **Golden adds `P4CT042` (11,176 frames = 6.2 minutes, with an `_E` variant: a staff roll) and `P4CT041` (1,730 frames = 57.7 s) for Golden-only flag states**; the PS2 ending task still plays `P4CT017` (served as the same-named Golden file) and never `P4SR` (a file in the disc directory that no player row names): the deviation row "`P4SR` plays `P4CT042`" of golden-stage-a-deviations.md describes a path the PS2 code does not take and can be dropped; `P4CT042` becomes the staff roll only when the Golden ending flags exist.

## 3. Stage-A handling

* **Stage A needs no Golden-only movie.** Numbers 31..44 are first called on Aug 23; the target (first dungeon) is April-May. Keep the BF handler as is.
* **A call with `n >= 23` must not reach the PS2 table**: `SeqMovie_Start` would read the 40-byte row after the table (row 23 begins with unrelated bytes `0x536B6473 ...`), which is a wild name pointer. Hook `scrSendParamPair` (`FUN_00299170`, `config/mirror_fixes.txt`) in Golden mode: for `n >= 23` log `pending:movie-<n>` (the Golden stem `stage_a_route(n)` names, for example `P4CT036`) and complete the command without starting a player (or stop the session by that name). `n` in 0..22 is passed through unchanged; rows 0 and 13 are never called.
* **Later stages**: route by number through the Golden table (`stage_a_route`: `31..42` -> `P4CT0nn`, `43` -> `P4CTOP3`, `44` -> `P4CT043`; `_E` variants for `017`, `042`, `TOP3` as the existing VFS does). The PS2 table has no spare rows (rows 0 and 13 are unreferenced and could carry one pending Golden movie at a time: set a "pending Golden stem" in the hook, serve it for the first `SFD` open of `sfd/P3CTOP.sfd`; the BF waits for the movie, so there is never more than one).
* **The existing aliases stand**: `P4CTOP2` -> `P4CTOP3` (title attract row 22); same-name movies for 1..20 and `P4CTOP1`; the unreferenced `P4SR` alias is harmless.

## 4. Not verified here

* No runtime witness of any movie route. The Golden i386 build was read statically; the Steam executable's own code is `.arch`-protected and was not read (the 2020 build's `MOVIE` task handlers are ordinary code, and the movie id numbering of the two Steam builds is not claimed identical beyond the 31..44 install data: all 38 files are present).
* The meaning of the four fade/loop words of a Golden row and of the PS2 row words (`+0x14..+0x24`) was not decoded; stage A does not use them (the existing movie player plays the Golden file at its own length).
* Which Golden flags 5186 and 5665 are (the ending branches) and how the `scheduler_chk_marie_d` procedure is entered was not traced; both are after August 23 and outside stage A.
* The contents of `P4CT031..040` are named by their dates and scenes only; no frame was viewed.
