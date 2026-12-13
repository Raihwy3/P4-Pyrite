# Event PM2 / PM3 records (60-byte code-4 records): layout, binder, consumers, node classes

Status: **layout and consumers located in the PS2 executable; census of both games; reference reader and tests**: `tests/golden_event_pm.py` (record walker, the 60-byte record decoder, the class table), `tests/golden_event_pm_test.py` (`golden_event_pm`), `golden-event-pm-records-map.json` (binder offsets, class table with addresses, record / file counts per type; ids and counts only, no payload values). Sources: the PS2 executable (`evtPolygonMovieBind` `0x28FC40`, the scene builder `mtMiscBuildScene` `0x296850` with its loaders, the event node dispatch `0x28A970`), the PS2 disc (866 PM2, 865 PM3 files) and Golden (`data.cpk` / `data_e.cpk`: 1,163 PM2, PM3 of the same events). Answers the open item of `field-env-cmr-p01-pm-golden-vs-ps2.md` section 5 ("the consumer was not located; the field at `+0x14` is not a command type").

## 1. Result

* **A code-4 record is an event timeline node** (type + resource id + position + a payload). The binder keeps a pointer and a count; `mtMiscBuildScene` (`0x296850`, called from the event task state 11 `evtStepEventTask` `0x285DD0`) turns every record into a node of a class chosen by the record's **type** (u16 at `+0`), and the per-frame event update dispatches each class through the **handler table at `0x63C420`** (58 entries, `evtDispatchNode` `0x28A970`). So the 60-byte records of PM2 are the event's tracks (resource commands, messages, camera, models, sound, effects), **not** commands of the scripting VM.
* **The `+0x14` word the earlier survey could not classify is the start of the payload**: its first byte is the node's sub-kind (`node+0x10`), the s32s behind it (`+0x18 .. +0x2C`) become `node+0x14 .. +0x2C`. Its meaning depends on the type (section 3); it is not one command type.
* **Golden uses no record type, no code and no layout the PS2 builder lacks.** Both games use exactly the 22 PM2 types and 2 PM3 types of section 4, every one of which `mtMiscBuildScene` builds; the header variant word is 12 in every file of both games. So the PS2 event player runs Golden's PM2/PM3 files without a converter (the container verdict of `field-env-cmr-p01-pm-golden-vs-ps2.md` stands); what is Golden's is the **content of the ids** (resource ids, model ids, cue ids, message numbers).

## 2. The binder (`evtPolygonMovieBind` `0x28FC40`) and the event work block

`PM1` is bound at event work `+0x10` (`data+0x14` = the record table), `PM2` at `+0x80` (`+0x84` table), `PM3` (the overlay) at `+0x9C` (`+0xA0`). Each record `{code, size, count, offset}` stores `file + offset` (and the count) at:

| file | code: work offset | |
|---|---|---|
| PM1 | 1: `+0x18/+0x1C` (the file names: the `.msg` and the `EV_EF_nnn.EPL` effect), 2: `+0x20/+0x24`, 3: `+0x34/+0x38`, 6: `+0x4C/+0x50` (the `MSG1` text), 7: `+0x40/+0x44`, 8: `+0x48`, 9: `+0x3C`, 10/11/12: `+0x28/+0x2C/+0x30`, 22: `+0x54/+0x58`, 23: `+0x5C` (27 skipped) | all codes a file can carry are bound; others reach the assert |
| PM2 | **0: `+0x90`**, **4: `+0x98`** (`+0x94` when the header variant word is 4), count `+0xAC`; 1: `+0x88/+0x8C`; 5: `+0xB0`; 13..20: `+0xB8..+0xF0`; 24: `+0xF8`; **21: `+0x100/+0x104`**; 25: `+0x108`; **26: `+0x60/+0x64`** | codes **0, 4, 21, 26** are the only ones that occur in either game |
| PM3 | **4: `+0xA4`**, count `+0xA8` | |

Consumers of the codes that occur:

* **PM2 code 0** (the 36-byte header record) -> `evtRequestFieldRoom` (`0x285CC0`: the event's field, map state, env state; see `field-labels-and-room-reload-golden-vs-ps2.md` section 4) and `mtMiscBuildScene` (`+0x08 / +0x0C / +0x10 / +0xD0` of the event work and the nine words copied to `+0x24..+0x44`; the frame counter is clamped to `[0, word 2 - 1]`).
* **PM2 code 4** -> the node builders of section 3; the count is `+0xAC` (`+0xA8` when the list kind is 6 or more).
* **PM2 code 21** (20-byte records, 41..48 per file) -> `evtNodeLoadRecords30` (`0x295910`): the **model descriptors** of the eight model slots (a record `{u8 class, u8 slot, s16 -1, ...}` whose class / slot match the slot node is copied as five words into the node; `evtNodeCreateModel` `0x295740` creates the model from it) and `0x29FBB0`.
* **PM2 code 26** (304-byte records, 0..5 per file) -> the **path records**: a type-1 record of sub-kind 1 copies record `s16 at +0x0A` (0x130 bytes) into its node (`0x294610`); `MT_Scene_BeginResPathAnimById` takes the 304-byte count / flags / vector record.
* **PM3 code 4** -> `mtMiscCollectType5Records` (`0x296600`) and `mtMiscCollectType19Records` (`0x296720`): the overlay list holds the **sound nodes** (types 5 and 0x13).

## 3. The 60-byte record and the node classes

Record (`EvtSceneRecord`; loaders `evtNodeLoadRecordEntry` `0x294610`, `mtMiscBuildScene`):

| offset | field |
|---|---|
| `+0x00` | u16 **type** = the node class |
| `+0x02` | u16 **id**: the scene resource id the node addresses (model / actor / camera slot, the `0xC00` custom-event range) or an ordinal |
| `+0x04` | u16 copied to `node+2` (types 4, 5, 6, 7, 0x13) |
| `+0x08` | u16 group (type 1 records are loaded by the group count of the PM1-built resource nodes) |
| `+0x0A` | s16 index into PM2 code 26 (type 1, sub-kind 1) |
| `+0x0C..+0x13` | four s16 position (x, y, z, w) copied to `node+8` |
| `+0x14` | payload: **byte = sub-kind** (`node+0x10`); s32 at `+0x18 / +0x1C / +0x20 / +0x24 / +0x28 / +0x2C` -> `node+0x14 .. +0x2C`; type 0x30 reads `+0x34` as the slot byte; header variant 12 stores `+0x38` at `node+0x34` (variants below 12 read `+0x34`) |

Sub-kind rules in `0x294610` (records loaded through it: the by-group type 1 and the model slots 0x30): sub-kind 1 with a second payload byte (`+0x18`) of 1 attaches a path record (PM2 code 26, index `s16 at +0x0A`, 0x130 bytes, into `node+0x40`); **sub-kind 2 clamps the two s16 at `node+0x28 / +0x2A` to `[0, 500]` (default 100)**: the `0x00640064` word seen in `+0x2C` of those records is exactly that default.

The node classes (map `classes`; handlers from the table at `0x63C420`, meanings from the handler functions' own descriptions, so **inferred names**):

| type | handler | meaning | loader |
|---|---|---|---|
| `0x01`, `0x30` | `0x288170` | resource command: motion, scale, colour, shadow, model slot of the node's resource (0x30 = the eight model slots) | `evtNodeLoadRecordsByCount` `0x294A90`; `evtNodeLoadRecords30` `0x295910` |
| `0x04` | `0x2894B0` | message step (selection for the node id) | `mtMiscCollectType4Records` `0x2962F0` (only while a message window with records is open) |
| `0x05` | `0x289FB0` | cue playback (**PM3**) | `mtMiscCollectType5Records` `0x296600` |
| `0x13` | `0x28A3B0` | sound cue: play a cue / queue a sound / stop a channel (**PM3**) | `mtMiscCollectType19Records` `0x296720` |
| `0x06`, `0x07`, `0x1C`, `0x24` | `0x28A7C0`, `0x28A560` (range flag), `0x28A6A0` (draw the gated entry / stop rumble), `0x28A8E0` | small per-node commands | inline / `evtNodeLoadRecords24` |
| `0x0A` | `0x28A850` | interpolated pose / camera path (owns a 0x30-byte `evtInterpolateNodeMatrices` record) | `evtNodeLoadRecords0A` `0x295DB0` |
| `0x21` | `0x288AF0` | camera move (placed camera resources `0x1E58`, `0x1E59`; sub-kind byte 30 in every record of both games) | `evtNodeLoadCameraRecords` `0x294BE0` |
| `0x22`, `0x26` | none | wait node (sets wait bit `0x20` / `0x2000`) and choice range (`0x287BF0`) | inline |
| `0x25`, `0x2F`, `0x31` | `0x2891D0`, `0x288F20`, `0x2890B0` | resource placement; resource display (show / hide / fade); resource enable | inline, `0x2954F0` (clamps `+0x1A` to 100), inline |
| `0x32`, `0x36` | `0x28A2A0`, `0x28A100` | stream playback; soundtrack request or channel fade | inline |
| `0x33`, `0x34`, `0x35`, `0x37`, `0x38`, `0x39` | `0x289780`, `0x2898B0`, `0x289B10`, `0x289C90`, `0x289D70`, `0x289EC0` | label text; task slot (a task of kind 0..6 at event work `+0x6D0`); env slot (save / restore light state); screen colour and fade; task handle; camera x / y | inline, `0x295B80` |

## 4. What the two games use (map `histogram`)

PM2 types, records / files PS2 -> Golden: `0x01` 68,312 / 823 -> 104,435 / 1,106; `0x04` 15,307 / 849 -> 21,629 / 1,094; `0x06`; `0x07`; `0x0A` 352 -> 863; `0x1C`; `0x21` 2,560 -> 4,564 (841 -> 1,124 files: **every event has a camera track**); `0x22`; `0x25`; `0x26` 269 -> 756; `0x2F`; `0x30` 896 -> 2,408 (model slots; Golden has 163 files with slots against 113); `0x31` **13 -> 266** (7 -> 164 files; sub-kinds 0 -> {0, 1, 8}: a Golden-heavy class); `0x32..0x39`. PM3: `0x05` 1,001 -> 1,940 records, `0x13` 693 -> 1,075. **The two type sets are identical**; only the counts differ (Golden has about 1.4x the events and more tracks per event). The type-1 sub-kind byte takes 11 values in both games, the type-4 byte is spread over 128 values (0..138, falling with frequency: consistent with a message number, not verified), type `0x36` over 58 (PS2) / 86 (Golden) values (soundtrack ids: Golden's BGM numbers are Golden's own, `bgm-golden-vs-ps2.md`), PM3 type 5 over 217 / 244 values (cue ids).

## 5. What this means for stage A

* **No converter and no admission refusal is needed for the PM2/PM3 files**: every type is built by the PS2 code; unknown types would only be skipped by the builder, and there are none.
* The risk is in the **ids**: `0x30` model slots and PM2 code 21 name Golden model ids; `0x36` / PM3 `0x05` / `0x13` name soundtrack and cue ids of Golden's tables (the PS2 builds the cue by `mtMiscPlayCue` from the event cue table: a PS2 id is asked, Golden's data answers); `0x04` message numbers index Golden's MSG. The types **`0x31` (resource enable)** and **`0x30`** grow most in Golden: a resource id that the port does not have is the place to look when an event shows nothing.
* A witness log of the first event that logs, per node class, the record id and the result of the handler would settle the id questions class by class (the handler addresses are in section 3).

## 6. Not verified

* The per-class payload semantics beyond the loaders for the classes **other than** `0x06`, `0x07`, `0x1C`, `0x24`, `0x37`, `0x38`, `0x39` (those are settled in `event-pm2-node-payloads-golden-vs-ps2.md`: screen fade, screen shake, pad rumble, the three cut-in slots no file uses, colour filter row, noise overlay, camera clip planes; the table row of section 3 that calls 0x39 "camera x / y" means the near / far clip planes) and the handler bodies; the table names come from the handler descriptions of the decompiled sources.
* The consumers of PM2 codes 1, 5, 13..20, 24, 25 (no installed file has them).
* `+0x34` (header variants below 12): no installed file has a variant other than 12.
