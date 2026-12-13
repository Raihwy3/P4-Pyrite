# Movies: the PS2 `SFD/P4CT*.SFD` table against Golden's `movie/P4CT*.usm` table, and what replaces `P4CTOP2`

Status: **measured; id tables, durations, the TOP2 verdict and the stage-A route**: `tests/golden_movies_test.py` and `golden-movies-ps2-map.json` (the two name tables with their ids and the frame counts of every movie; no movie content). Sources: the PS2 executable (`SLUS_217.82`, movie table at `0x5BC186`), the 2020 Steam build (`P4G.exe`, SHA-256 `045df0f213fd65fd2477a7a394bbfb2e2e717b451adb5433995abf728019dfda`, movie name table at `0x961788`), the PS2 disc (`DATA/SFD/*.SFD`, MPEG-1 640 x 448) and Golden's `data_movie.cpk` (`data/movie/*.usm`, CRI USM 1920 x 1080, 29.97 fps).

## 1. The two tables

**PS2** (`0x5BC186`, 23 entries of 0x30 bytes: name, then size/LBA words; the second copy `0x712AE4` holds the lower-case names used for the stream open): id 0 `P3CTOP` (an unreferenced Persona 3 leftover, 95.5 s), ids 1..12 = `P4CT001..012`, ids 13..19 = **`P4CT014..020`** (there is no `P4CT013`), id 20 `P4CTOP1`, id 21 **`P4CTOP2`**, id 22 `P4SR`.

**Golden** (`0x961788`, 36 pointers to the names in `.rdata`): ids 0..20 = `P4CT000..020`, ids 21..33 = `P4CT031..043`, id 34 `P4CTOP1`, id 35 **`P4CTOP3`**; language variants (`_e`, and `_c`/`_k` for 001) exist as separate strings for `P4CT001`, `P4CT017`, `P4CT042` and `P4CTOP3`; the installed `data_movie.cpk` carries `P4CT017_E`, `P4CT042_E` and `P4CTOP3_E` (38 files in all; `P4CT000` is absent and **`P4CT013` is a 1-frame, 160 KB placeholder**).

So the numbering **shifts by one for ids 13..19** (PS2 id 13 is `P4CT014`, Golden id 14 is), TOP1 is id 20 against 34, and ids 21..33 (`P4CT031..043`) have no PS2 id except that `P4CT042` is the staff roll (below). The correspondence between the two games' movies is therefore **by name, never by id**.

## 2. Same name = same movie (frame counts)

Frames counted for each PS2 SFD (MPEG picture start codes) and read from each Golden USM header (`total_frames`, 30000/1001 fps); ratio = Golden / PS2:

| Name | PS2 frames | Golden frames | Ratio |
|---|---:|---:|---:|
| P4CT002 .. P4CT011, P4CT014, P4CT015, P4CT016, P4CT017, P4CT019, P4CT020, P4CTOP1 | 484 .. 14,733 | 480 .. 14,490 | 0.976 .. 0.998 |
| P4CT001 | 1,811 | 1,614 | 0.891 |
| P4CT012 | 2,508 | 2,350 | 0.937 |
| P4CT018 | 1,835 | 1,730 | 0.943 |

(The PS2 counts run 0.2..2 % above because some pictures are counted twice; the three outliers are different cuts of the same scene.) P4CTOP1 is the same opening in both games (2,537 against 2,520 frames, 84.1 s).

Two PS2 movies have no equal-name Golden file: **`P4SR`** (10,925 frames, 364.5 s) corresponds by duration to Golden's **`P4CT042`** (11,176 frames, 372.5 s; also `_E`): the staff roll / long closing movie. **`P4CTOP2`** (3,276 frames, 109.3 s) corresponds to nothing by name or duration.

## 3. `P4CTOP2`: what plays it, what Golden plays instead

The boot witness shows the title task, after its idle timer, asking for the attract movie `P4CTOP2(_E)` (the PS2 asks `P4CTOP1_E` first at the boot movie and falls back to `P4CTOP1`); the PS2 title is the only movie consumer reached before NEW GAME. `P4CTOP2` is the **second opening movie** of the PS2 game (id 21, right after `P4CTOP1`). Golden has exactly one opening movie besides TOP1: **`P4CTOP3`** (+ `_E`, 2,817 frames, 94.0 s, id 35 of its table, the Golden opening with an English cut), and the engine's own movie-name table has no TOP2. By elimination and by the id order (PS2 20/21 = TOP1/TOP2, Golden 34/35 = TOP1/TOP3) **Golden's replacement for `P4CTOP2` is `P4CTOP3`** (`P4CTOP3_E` where the PS2 asks `_E`).

**Stage-A route:** `DATA/SFD/P4CTOP2.SFD` (`MOVIE/P4CTOP2*`) -> Golden `movie/P4CTOP3.usm`, and the `_E` request -> `P4CTOP3_E.usm`; the two durations differ (109 against 94 s) but the PS2 player runs the movie to its end event, so no timing is assumed. Likewise `P4SR` -> `P4CT042` (`_E`). Not verified: which of TOP1/TOP3 Golden's own title task plays where (the Golden title task was not read for its movie id), and whether the title attract on Golden plays TOP1 again; the route only has to keep the attract loop from refusing.

## 4. Hazard: movie ids carried in script and event data

Any producer of a PS2 movie id that comes from Golden data (an event record or a BF argument written for Golden's table) selects the wrong movie in the PS2 table for ids 14..20 (it plays `id + 1` of the Golden numbering: `P4CT015` for Golden's `014`) and has no entry above 22. The BF scripts were compared with their PS2 counterparts (315 scripts with the same command sequence differ in two pushes of unrelated commands): **no BF argument carries a movie id shift**, so the movie ids live in the event PM data or a table; the consumer that maps an id to the PS2 table row (`0x5BC186 + 0x30 * id`) was not located. Until it is, route by NAME (the file open) and treat any movie by id above 12 as unverified. Golden-only movies `P4CT031..043` have no PS2 slot.

## 5. Not verified here

* The PS2 function that turns a movie id into the table row and who calls it with 21 (TOP2); the Golden title task's movie ids. No witness of the route.
* The identity of the Golden-only movies `P4CT031..043` (frames and sizes are in the map).
