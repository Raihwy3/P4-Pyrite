# Which field is which place, where an event takes its field from, and what the "second f008_002 load" is

Status: **measured in both executables and on both data sets; reference module, map and tests**: `tests/golden_field_labels.py` (image reader, the area-name lookup of both games, the PM2 field header, the field request / same-field reload rule), `tests/golden_field_labels_test.py` (`golden_field_labels`), `golden-field-labels-map.json` (the area tables, the first-days event headers of both games, the scheduler jump differences, the Golden-only event fields, the FBN coverage; ids and place labels only). Sources: the PS2 executable `SLUS_217.82`, the 2020 i386 `P4G.exe` (headless), the PS2 disc (864 `EVENT/E***/E***_***.PM2`, 302 `FIELD/PACK/*.P00/.P01`), Golden's `data.cpk` / `data_e.cpk` (1,163 event PM2 files, 161 `fdNNN_MMM.arc`). Answers the stage-A questions (the label `f008_002 = Dojima house`; why the second `f008_002` load asks only `f008_002.p00`; free-roam scenery).

## 1. The answers

* **`f007` is the Dojima house, `f008` is the Shopping District, in both games.** The two executables carry the same area-name lookup (`name[major][minor]`, section 2): `(7,1)` Dojima Residence, `(7,2)` Living Room, `(7,3)` Your Room; `(8,1)` Shopping District, North, `(8,2)` **Shopping District, South** (the banner of the stage-A witness frame), `(8,3)` no entry. `f008_003` is **the Velvet Room** (textures `f008_003_tana / seat / table / monitor / star`, the Velvet-Room event textures `v_room_black/f008_003_black`; `f008.bf` carries `velvet_room`, the SHOP_SEL menu names it). The stage-A label "f008_002 = Dojima house" is wrong: **no witness has reached the Dojima house yet.**
* **The witness is therefore** (section 3): E101 + E102 (D10 PM_D) in the **Velvet Room** `f008_003`; E104 (D11 PM_B) in the event-only road field `f017_003`; E105 in **`f008_002`** (Shopping District, South), then the scheduler's own field jump `COMM 48 (8, 2, 8)` into the **same** field; the Dojima house (`f007_002`, entrance 0/2) comes with E106 (D11 PM_D) and every later evening.
* **The second `f008_002` load is a field load task for the field that is already loaded, not a new scenery request** (section 5): the guest's own debug line says so: `Scene data cashe hit!! major=8 minor=2` (stage-A witness log; the four earlier loads of that run printed `Scene data load...`). Every field load task opens the field's **`.p00` first** (`FldLoadTaskCreate` `0x156640`: the field script with its `f008_002_init`, the camera, the ENV and FBN members); then `fieldSceneLoad` finds the same `(major, minor)` and **keeps the scene** (resource lists, scenery, clumps); `.p01` and the model arc are asked only after a cache miss. The event E105 asked `(8,2)` with **map state 7**, the scheduler's jump asks it with map state 0: the part table (`f008_002_000.FBN` instead of `_007.FBN`) is then applied from the already open P00. So the scenery installed by the first load stays and **no variant, winter or "merged" minor is involved**.
* **Correction of an earlier document**: `first-days-calendar-golden.md` called `f006` "the Junes field" and `(6,6,2)` "the TV-world entrance". `f006` is **Yasogami High School** (area table: Classroom Building 1F..3F, Practice Building, Class 2-2 at minor 6, Roof, Front Gate; `f006_006` carries the `class_room*` textures); the scheduler's `(6, 6, 2)` of every PM_C from D18 puts the player in **Class 2-2** at the start of the after-school slot. **Junes is `f009`** (`(9,1)` Food Court, `(9,4)` West Entrance / elevator; `f009.bf`: `go_foodcourt`, ...), the flood plain is `f010`. The TV entrance is therefore not reached by a scheduler jump: the player walks to Junes. (`bf-first-days-golden-only-commands.md` listed `f007.bf` as "Junes": `f007.bf` is the house; both texts are corrected.)

## 2. The area-name lookup (both executables, the same data)

| | PS2 (`SLUS_217.82`) | Golden (`P4G.exe`, 2020 i386) |
|---|---|---|
| major table | pointer table at `0x5F51E0`, one pointer per major | pointer table at `0x95DE38` |
| minor table | `u16` array per major, indexed by minor | the same (`(7)` at `0x9F7688`, `(8)` at `0x9F7384`) |
| name | 26-byte slots from `0x5F2210`, index 1 = Classroom Building, 1F | pointer array at `0x9F7690` (one per language), same index |
| reader | the area banner / place cursor family around `0x18A040` | - |

The arrays are packed one after the other, so an array ends where the next starts. The shared rows (map `areas`): majors 6 (school: `1..5` Classroom/Practice buildings, `6` Class 2-2, `14` Roof, `15` Front Gate), 7 (`1..3` house), 8 (`1, 2` shopping), 9 (`1` Food Court, `4` Junes West Entrance), 10 (Samegawa Flood Plain), 20. **Golden adds** `(8,9)` Tatsuhime Shrine, `(11,1)` Okina Station Front, `(17,1)` School Zone, `(17,4)` Shichiri Beach, `(18,1)` Mountain Road, `(18,3)` Cottage (fields that do not exist in the PS2). A field with **no row has no banner**: `f008_003` (Velvet Room), `f017_001..003` (the PS2's event-only copies).

## 3. The witness, field by field

The stage-A witness log with the PM2 headers of section 4 (map `events`):

| scheduler slot | event | field (major, minor) | map state | what it is |
|---|---|---|---|---|
| D10 PM_D | E101_001 | **(8, 3)** | 1 | Velvet Room (Igor), `f008_003` |
| D10 PM_D | E102_001 | (8, 3) | 1 | Velvet Room (Igor, Margaret: portraits `B33` / `B34`); Golden script `E102_001A.BF` |
| D11 PM_B | E104_001 | **(17, 3)** | 1 (env 403) | event-only road field; no banner entry |
| D11 PM_B | E105_001 | **(8, 2)** | 7 | Shopping District, South (the gas-station scene) |
| D11 PM_B | `COMM 48 (8, 2, 8)` | (8, 2) | 0 | the Golden scheduler's own jump (entrance 8); **the PS2 `scheduler_04.bf` has no jump here** |
| D11 PM_D | E106_001 | **(7, 2)** | 11 | Dojima house, living room (then `(7, 2, 0)` every evening) |

So the first free roam is the Shopping District, South at entrance 8; the house follows in the evening. The scenery of `f008_002` (3,778,176 bytes in the log, 50 secondary layers) was installed by the **first** `f008_002` load (E105); the second load re-reads only the part table.

## 4. Where an event takes its field from: the PM2 code-0 record

`evtRequestFieldRoom` (`0x285CC0`, called from the event state machine `evtStepEventTask` `0x285DD0` state 4 right after `evtPolygonMovieBind` has bound the PM files) reads the PM2 **code-0 record** (36 bytes, one element, bound at event work `+0x90`):

| record offset | word | meaning |
|---|---|---|
| `+0x04`, `+0x08` | 1, 2 | frame numbers copied to the event work (`E101`: 215 / 330) |
| **`+0x10`, `+0x14`** | 4, 5 | **field major, minor** (both 0 = the event asks no field) |
| **`+0x1A`** (byte) | 6 | **map state** = the `fNNN_MMM_<state>.FBN` part table (`FldFbnOpenData(major, minor, +0x10)`) |
| **`+0x1C`** (s16) | 7 | **env state** = the `fNNN_<state>.ENV` of the environment (`FldEnvOpenFile(+0x12)`); 0 = resolved from the calendar (`FldEnvStateFromCalendar`) |
| `+0x0C`, `+0x20` | 3, 8 | zero in every file / 9 (or 8, 1, 0): copied, not used by the request |

The request is `fieldSceneLoad(major, minor)` (`0x144C90`), `fieldSceneRequestRoom(mapState)` (`0x144E10`), `fieldSceneRequestSecondaryRoom(envState)` (`0x144ED0`) and returns 1 only when the room file `FIELD/PACK/F<MMM>_<mmm>.P00` exists. The **plain field jump** (`COMM 48`, a scheduler jump or a door) goes through `FldRootCreate` / `FldLoadTaskCreate` (`0x156640`, `FldLoadTaskUpdate` `0x1561A0`): `(field, room, entrance)`; the entrance only places the player (`FldUnit_SpawnAtEntry`), the load task's map state and env state are 0 and the env state is resolved from the calendar. The PS2 and Golden files have **identical header layout** (variant word 12, the same record sizes); of the 864 PS2 headers, **831 name an existing FBN** (the 33 others are `f100_001`, the black-stage field, and three `(7,3)` / `(8,2)` states 90 / 100 / 102 that have no member), of Golden's 1,163 headers 1,105 do.

Map states seen: PS2 0..32, 90..93, 100..102; Golden 0..39. Env states seen: PS2 21 distinct values (e.g. 101, 104, 201..210, 401..403, 801, 802, 853), Golden 29 (adds `301..314`, `665`, `811`).

## 5. The same-field reload (the second `f008_002` load)

`fieldSceneLoad(major, minor)` (`0x144C90`): **the same `(major, minor)` as the loaded scene and not a band-A floor** (majors `0x28..0x3B`, minor 0: the generated dungeon floors) prints `Scene data cashe hit!! major=%d minor=%d`, sets flag 1 ("scene kept") and returns; the resource lists, the scenery, the clumps and the NPC set **stay**. Anything else unloads and rebuilds (`fieldSceneUnload`, new resource manager).

* `fieldSceneRequestRoom(mapState)` (`0x144E10`): flag 1 set and `mapState != +0x10` -> flag 2, `+0x10 = mapState`, load state `0x1E` (reload parts; `FldResource_OpenPrimaryFile` is a no-op while the load task's handle is open); the load steps `0x1F` (read the FBN of the new state), `0x20` (apply the table, `FldFbnApplyTable`), then, when flag 4 is set, `0x28` / `0x29` (env). Same map state: the resource lists are only marked dirty (flag 2 on every node), **no file is read**.
* `fieldSceneRequestSecondaryRoom(envState)` (`0x144ED0`): flag 1 set and `envState != +0x12` -> flag 4, state `0x28` (load the `.ENV`, `FldEnvironmentLoad`) when no map-state reload is pending.

This is exactly the witness: `k_fldResource.c 158 ... REQ CDVD = field/pack/f008_002.p00` (the load task's open), the init script, then `Scene data cashe hit!! major=8 minor=2` and no `Scene data load...`, no `.p01`, no arc. In the port: **do not expect (and do not need) a scenery-install line for a same-field jump**; the install hook condition (`primaryObject == 0 && !(flags & 1)`, `config/mirror_fixes.txt`) is correctly false on the second load, so a scene that is empty after the first load stays empty (the draw problem is in the first install, not in the second load). What the second load needs is the **FBN of map state 0** (`f008_002_000.FBN`, 8,704 bytes in the PS2 pack) next to the state-7 one the first load applied, and an ENV for the new env state.

`tests/golden_field_labels.py: field_request(current, major, minor, map_state, env_state)` encodes the rule (new scene -> `P00, P01, arc`; same field -> `P00` only, plus the FBN when the map state differs and the ENV when the env state differs) and the test pins the witness case `(8,2,7) -> (8,2,0)`.

## 6. Scheduler jumps: where Golden differs

Across the twelve `SCHEDULER_MM.BF` (map `scheduler_jump_diffs`, 81 slots): Golden has jumps where the PS2 decoder sees none (January / February slots: `(7,2,0)` evening, `(6,6,2)` from the 10th: **the PS2 decoder finds no literal `COMM 48` in those two files**; whether the PS2 reaches the same places by another command was not checked), moves a few `(7,3,x)` / `(7,2,x)` entrances, and adds **`(8,2,8)` on D11 PM_B** (the first-field jump above) and **`(11,1,0)` on D15 of June** (Golden-only field `f011_001`, Okina Station Front). The first-days table (`first-days-calendar-golden.md`) stays valid except for the `(6,6,2)` reading.

## 7. Golden-only fields used by events, and packs that do not exist

Event headers that name a field the PS2 has no event for (map `golden_only_event_fields`): `(7,4)` x2 (the winter house exterior), `(8,11)`, `(8,14)` x7, `(8,15)` x12 (winter / Golden shopping-district minors), `(9,4)` x3 and `(9,5)` x2, `(16,6)`, `(17,4)` x20, `(17,7..9)`, `(18,1..4)` x25, `(31,1..2)` x7, `(69,1)`, `(6,19)`. For **four of them Golden has no `fdNNN_MMM.arc`, so no P00 can be built from it: `(6,19)`, `(7,4)`, `(8,14)`, `(9,5)`** (12 events, all winter variants). `evtRequestFieldRoom` returns 0 when `fieldRoomFileExists` (`0x144B80`, `FIELD/PACK/F<MMM>_<mmm>.P00` on the volume) says no: the event then runs in the field that is already loaded. Whether the stage-A VFS answers "no file" for these (the event shows no field of its own) or maps them to a base field (as it does for `fd067_003`) decides what a winter event shows; the winter variants use the base field's models (`golden_field_objects.WINTER_BASE`).

## 8. Not verified

* The PS2 caller of the area-name lookup was identified by the table walk (`0x18A040` family) and by the exact index agreement with the Golden arrays, not by a witness; the banner text of the Golden frame is the Golden table's (`(8,2)` -> index 49).
* `E104` / `f017_003`: the field is event-only (no banner row); the stage-A log calls its scene the gas-station road. Which place the PS2 `f017_003` stands for was not read from its model.
* The meaning of the map states (0..39) beyond "the FBN part table `fNNN_MMM_<state>.FBN`": the FBN content (object placement states) was not decoded here.
* Whether the `(6,6,2)` slot start is "Class 2-2 at entrance 2" in the PS2 as well: the PS2 January / February slots decode to no jump (section 6).
