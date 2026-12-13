# The first days of the calendar (April): which events and field jumps `SCHEDULER_04.BF` starts, and what stage A needs for each

Status: **decoded from the installed Golden script; reference decoder, tests, data map**: `tests/golden_first_days_calendar.py` (slot decoder over the BF code), `tests/golden_first_days_calendar_test.py` (`golden_first_days_calendar`), `golden-first-days-calendar-map.json` (the 65 slot rows of April 10..30 with their events and jumps, and per event whether the PS2 / Golden have its PM files and its BF script; ids and presence only). Sources: Golden's `scheduler/scheduler_04.bf` (identical in structure to the PS2 file; the day procedures are reached **by name**, `sdl%02d_%02d_%s`, in both games), the PS2 disc (`EVENT/Exxx/*.PM1..3`, `EVENT_DATA/SCRIPT`) and Golden's `event/exxx/*.pm1..3`. It answers the "after the opening" reachability request: which commands and which files the days after the prologue ask for.

## 1. How a day is described

`scheduler_04.bf` holds one procedure per slot, `sdl04_DD_{AM,PM}_{A,B,C,D}` (six slots a day: `AM_A, AM_B, PM_A, PM_B, PM_C, PM_D`), run by the scheduler (`sdlScheduler`). Two common commands carry the content:

* **`COMM 50` (3 arguments; PS2 handler `0x1765C0`, which posts the event-start message `10`)**: `50(i0 = event number, i1 = part, i2 = 0)` starts the event file `E<n>_<part>` (PM files `EVENT/E<n/10*10>/E<n>_<part>.PM1/PM2/PM3`; a BF script `EVENT_DATA/SCRIPT/E<n>_<part>A.BF` when one exists). The last pushed value is `i0` (the convention of `bf-first-days-golden-only-commands.md`).
* **`COMM 48` (4 arguments; PS2 handler `0x176450`, message `9`)**: `48(i0 = field major, i1 = minor, i2 = entrance, i3 = 0)`: change to the field `f<major>_<minor>`.

The PS2 numbers of the two commands are `121 / 51 / 276 / 61` table entries 48 and 50, so both exist unchanged in Golden's script and in the PS2 interpreter.

## 2. The first days (map `days`; `Dn` = April n)

| day, slot | events started (`E<n>_<part>`) | field jump (major, minor, entrance) |
|---|---|---|
| D10 PM_D | 101_1, 102_1 | - |
| **D11 PM_B** (`sdl04_11_PM_B`) | **104_1, 105_1** | **8, 2, 8** (the `f008_002` the stage-A witness reaches) |
| D11 PM_D | 106_1 | 7, 2, 0 |
| D12 AM_A | 107_1, 108_1, 109_1, 109_2, 110_1 | - |
| D12 PM_C / PM_D | 111_1, 112_1, 113_1 / 114_1 | / 7, 2, 2 |
| D13 | AM_A 115_1; AM_B 472_1; PM_C 116_1, 117_1; PM_D 118_1 | PM_D 7, 2, 2 |
| D14 | AM_A **881_500** (Golden-only); AM_B 471_1; PM_C 122_1 .. 127_1 (7 events incl. 124_3); PM_D 132_1 | PM_D 7, 2, 2 |
| D15 | AM_A 133_1, 134_1; PM_B 135_1, 136_1; PM_C 137_1, 137_2, 139_1, 141_1, 144_1, 145_1, 148_1 .. 151_1; PM_D 152_1 | PM_D 7, 2, 2 |
| D16 | AM_A 155_1, 156_1; PM_C 157_1; PM_D 158_1 | PM_D 7, 2, 0 |
| D17 | AM_A 163_1; PM_B 164_1, 165_1, 165_2, 166_1, 167_1, 168_1; PM_D 175_1 | PM_B 8, 2, 4; PM_D 7, 2, 2 |
| D18 | AM_A 176_1; PM_B 471_1; PM_D 181_1 | PM_C **6, 6, 2**; PM_D 7, 2, 0 |
| D19..D28 | `885_500 .. 885_508` (Golden-only, D19 AM_A, D20 AM_A, D22 AM_A, D23 AM_A, D25 AM_A, D26 AM_A), 463_1, 466_1, 470_1/2, 473_1, 461_2; PM_D 181_1 every day (D29: 181_1, 182_1, 183_2, 450_1) | PM_C **6, 6, 2** every day; PM_D 7, 2, 0 / 7, 2, 2 |

Reading: **field 7 minor 2 is where every evening ends** (`f007.bf` is the house: `myhouse_entrance`, `check_bedclothes`, `check_desk`, `check_myroom_tv`, `check_livingroom_tv`, `okaerimes`, `select_nanako_okaeri`; the entrance 0 / 2 alternate), **field 8 is the shopping street** (`f008.bf`: `velvet_room`, `equip_shop`, `item_shop`, `basutei`, `honya`, `tyuuka`; D11 PM_B and D17 PM_B jump to `8, 2`), and **from D18 every PM_C offers `6, 6, 2`**, which is **Class 2-2 of Yasogami High School** (`f006` is the school, not Junes: area table `(6,6)` = Class 2-2, textures `f006_006 class_room*`; see `field-labels-and-room-reload-golden-vs-ps2.md`): the after-school slot starts in the classroom. Junes is `f009`; the TV entrance is reached by walking, not by a scheduler jump. D12..D17 are the "free-roam" days the stage-A owner asked about. (The stage-A task text calls `f008_002` the Dojima house; it is the Shopping District, South: settled in `field-labels-and-room-reload-golden-vs-ps2.md`.)

## 3. What each event asks for

Event classes of the 81 events started on D10..D30 (map `event_classes`, per-event presence in `events`):

| class | events | meaning |
|---|---:|---|
| **PM only, PM files in both games** | 57 | no BF script in either game (`E104`..`E187`, most of the story days): the PS2 event player runs the PM1/PM2/PM3 files; the container is safe as is (`field-env-cmr-p01-pm-golden-vs-ps2.md` section 5), the semantics (ids in the records) are Golden's |
| **BF script in both games + PM** | 13 | `E110_001A`, `E124_001A`, `E137_001A`, `E155_001A`, `E176_001A`, `E185_001A`, `E461_002A`, `E463_001A`, `E470_001A/2A`, `E471..473_001A`: **identical procedure tables in both games** (`bf-proc-index-golden-vs-ps2.md`: none of the 399 identical event scripts below E399 differ) and **no Golden-only BF command beyond the documented ones** (`bf-scheduler-golden-only-commands-table.md`, `bf-first-days-golden-only-commands.md`: for the PS2-named event scripts the union of missing commands is 17 ids, all answered; 4166, 12359, 12365 in `bf-quiz-channel-and-unentered-commands.md`) |
| **Golden script, PS2 has none** | 2 | `E102_001A` (12356 / 12357, answered with the no-task branch) and `E881_500A` (12 calls, no missing command) |
| **Golden-only event, PM only** | 9 | `E885_500 .. E885_508` (D19..D26): PS2 names `EVENT/E880/E885_50n.PM1..3` that exist only in Golden's `event/e880/`; the PM container check applies |

So **no BF command is missing for the scripts these days run** once the 22 ids of the first-days table and the scheduler table are in place; every first-days event has its PM files; the PS2 engine asks for the Golden-only `E885_5xx` and `E881_500` by their PS2-style names and the VFS finds them in Golden's data. What stays open is not command coverage but **semantics of the PM records** (models, effects, sounds, animations the events name: Golden's ids) and the model kinds the events create (`model-kinds-golden-vs-ps2.md`).

## 4. Not verified

* The names `COMM 48` = field jump and `COMM 50` = event start come from the argument patterns (event numbers 104, 105, 106 ... for 50; field majors and minors for 48) and from the handlers' message posts; the handler bodies were not decompiled further.
* The meaning of the `entrance` values (0, 2, 4, 8) and of `150`/`16385..16387`-style commands inside the slots (documented in the scheduler documents).
* Nothing ran in the port.
