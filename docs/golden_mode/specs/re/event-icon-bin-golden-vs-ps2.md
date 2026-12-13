# `event/icon.bin` (`DATA/EVENT/ICON.BIN`): what the PS2 does with it and how Golden's pack maps onto it

Status: **specified and measured; executable model and data table**: `tests/golden_event_icon_test.py` and `golden-event-icon-ps2-map.json` (sizes, hashes, counts and structural fields only; no retail bytes). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: `iconInit` `0x26D840`, the icon task `0x26D890`/`0x26D9F0`, `iconSet` `0x26DA30`, `H_Cdvd_AcquireDirectory` `0x454A60`, the cdvd name lookup `0x455F70`, `mdlEffectBuildFromResource` `0x484BB0`, the primitive constructor table `0x713480`), the owner's PS2 image (DATA volume, directory `EVENT`) and the Golden install (`init.bin`, member `event/icon.bin`, byte-identical in `data.cpk` and `data_e.cpk`). Companion documents: [M8f EPL/EP](m8f-epl-ep.md) (the effect file form), effect pack (`effect-pack-golden-vs-ps2.md`) (the same container conversion), SHADOW_S.BED (`shadow-s-bed-golden-vs-ps2.md`) (the same builder, section 7 forward note).

## 1. What the PS2 does with `ICON.BIN`

| Step | Where | What |
|---|---|---|
| Boot | init chain at `0x1011A8` (the call right after `cmmLoadTables` `0x246700`) -> `iconInit` `0x26D840` (assert file `Icon.c`, line `0x38`) | `H_Cdvd_AcquireDirectory("event/icon.bin", 1)` (kind **1** = archive) and `0x456150` (`ReadSync` loop). **No destroy:** the archive stays registered in the cdvd cache for the rest of the run. The engine's volume open is `VOL:ICON.BIN` with the current directory `\EVENT\` (the Golden boot log message `ADXF open: VOL:ICON.BIN not found (dir \EVENT\)`; the VFS key `DATA/EVENT/ICON.BIN`) |
| Names | table at `0x63B4F0` | 26 pointers to the 32-byte strings `event/_ICON1.EPL` .. `event/_ICON26.EPL` (strings from `0x63B1B0`). The word after the table (index 26) is the text `mt_scene`, not a pointer |
| API | `iconSet(object, kind)` `0x26DA30` (only caller: `0x26BC10`, which `0x108794`, `0x25C708`, `0x25C768`, `0x25C800`, `0x25C818`, `0x2704C0` and `0x288724` call with a byte) | `kind == 10` destroys the object's current icon (`0x4B1170` -> `0x485FE0`) and loads nothing; any other kind creates a task (`Icon.c` line `0xC1`, 0x10-byte state: handle at +4, kind at +8; run `0x26D890`, destroy `0x26D9F0`) |
| Task state 0 | `0x26D890` | `kind < 0x1B` -> name = table[kind]; `0x455F70(name, &size)` **looks the member up by NAME** in the cdvd cache: 256 entries at `0x8D8780`, stride `0x94`, the normalized upper-cased path compared with `0x4426E8`, so the match is **case-insensitive**; the result is the payload pointer (or 0). So `kind` k loads `_ICON(k+1).EPL`; kind 10 is the clear code, so `_ICON11.EPL` is not reachable through this API, and kind 26 would read the string as a pointer (neither is used) |
| Task state 1 | `0x26D890` | `0x4B1130(pointer)` = `mdlEffectBuildFromResource` `0x484BB0`, builds the effect tree from the member; the tree is stored in the target object at `+0x140` (target object type 1 or 3, the previous tree is freed with `0x268B20`) |

So the **boot only registers the archive**: nothing is parsed, no EPL is built, no member is read until an event or field script asks for an icon (the effects are the small marks and balloons shown over a character). The member data must stay alive and unmodified for the whole run (the builder reads the descriptors in place).

## 2. The PS2 container

Archive kind 1 (`H_Cdvd_ParseArchive` `0x455B70`; identical to the effect pack and `CMM.BIN`): entries `{char name[0xFC]; u32 size; payload}`, each payload padded to `0x40`, read until an entry whose name starts with NUL. The PS2 file is 265,536 bytes (SHA-256 `c88ee788ce9bb7567b1fe07488804ab4b558ffd5c71f8a43e438f1c9ee0741b4`): 26 entries, the last one followed by an explicit zero header (terminator at offset 265,280). Registered names are `<directory of the archive path><NAME>`, here `VOL:\EVENT\_ICON1.EPL` .. `_ICON26.EPL`. The PS2 file's alignment padding is not zero-filled (226 stale bytes); only the headers and payloads matter.

## 3. Golden's container

`init.bin::event/icon.bin` is **PAK v2** (`u32 count`, then `count` x `{char name[32]; u32 size; payload}`, no padding, no terminator): 427,116 bytes = 4 + 26 x 36 + 426,176, SHA-256 `7799e841994b2688152ccb5a8622b104ded5903fd53cc48509d7841ce36a9b16` (the English and Japanese CPKs hold the same member). The 26 names are `_ICON1.EPL` .. `_ICON26.EPL`, **the same names in the same order** as the PS2 pack, so the by-name lookup needs no name mapping: only the container must change (PAK v2 -> archive kind 1), as for the effect pack.

## 4. The EPL payloads, member by member (`golden-event-icon-ps2-map.json`)

Both sides use the same EPL file form (root `0x90`, parts `0xC0` at root offset `0x90`, descriptors `0x2C`; [m8f-epl-ep.md](m8f-epl-ep.md)): every member has the same part count, labels, part order and clone structure on both sides. Five classes:

| Class | Members | What differs |
|---|---|---|
| `identical` | `_ICON20`, `_ICON21` | byte-identical to the PS2 member (same size, same SHA-256) |
| `identical-plus-16-byte-trailer` | `_ICON5`..`_ICON9`, `_ICON12`..`_ICON15`, `_ICON17`..`_ICON19`, `_ICON23`, `_ICON24`, `_ICON26` (15) | the PS2 member is a byte prefix of Golden's; Golden appends 16 bytes after the last descriptor (for most members a copy of the root's first quad). Every offset in the file is relative to the root and the last descriptor ends where the PS2 member ends, so the trailer is never addressed: harmless |
| `retuned-128px-texture` | `_ICON1`, `_ICON2`, `_ICON11`, `_ICON16`, `_ICON25` (5) | particle effects (kind 1) re-authored: the embedded kind-1 adjunct is a **128 x 128** 4-bit TMX0 (8,320 bytes, psm `0x14`) instead of the PS2's 64 x 64 (2,176 bytes; `_ICON2` also has a psm `0x2C` texture), particle parameters retuned (same primary length: 232/236/240), the part scale halved to 0.5 in most parts. Sizes: `_ICON1` 10,768 -> 35,360, `_ICON2` 21,392 -> 70,560, `_ICON11` 10,768 -> 35,360, `_ICON16` 2,800 -> 8,960, `_ICON25` 16,080 -> 52,960 |
| `retuned-parameters` | `_ICON10` | the blur filter (kind 5, subtype 2) has retuned parameters; same layout and length (228) |
| `model-gmo-v220` | `_ICON3`, `_ICON4`, `_ICON22` | **model effects (kind 26) in Golden's format**: EP version **220** and a kind-3 adjunct that is a Golden `OMG.00.1` model (12,412 / 32,432 / 3,948 bytes) where the PS2 has its own model resource (head words `F0 00 F0 F0  02 00 00 00`; 6,916 / 6,508 / 8,744 bytes) |

Counts: 2 + 15 + 5 + 1 + 3 = 26.

## 5. What the PS2 builder does with them (`0x484BB0`)

The builder walks `count` parts at `root + array`; a clone part (`sourceFlags & 1`) copies an earlier part; any other part resolves its descriptor at `root + part+0x90` and, for each, checks and dispatches as follows:

* **Version:** `sltiu v0, 0xD3` (`0x484D38`, `0x4851B8`, `0x4852F8`): a version above 210 reaches `0x46D730`. **That function is `jr $ra` in the retail executable (the assertions are compiled to a plain return)**, so version 220 does *not* stop the build. The built descriptor's version word is rewritten to 210 (`0xD2`). (This corrects the earlier note in the SHADOW_S spec and the BTLEFF forward list that said the builder "asserts" on 220: the real obstacle is what 220 comes with, below.)
* **Kind:** `sltiu v0, 0x21` (`0x484DD8`): kinds above 32 hit the same no-op and then index the constructor table `0x713480` (stride `0x40`) one row past its end: row 33 is data, so an indirect call would jump to garbage. Golden's kind 33 (FovyScale) is therefore **not buildable**. All kinds used by this pack (1, 5, 7, 16, 26) have constructors (`0x486B00`, `0x4AB5A0`, `0x4A5BB0`, `0x4A5750`, `0x4ABE80`); unused kinds point at the generic null constructors.
* **Adjunct kind 1 (embedded TMX):** the particle constructor (`0x486B00`, adjunct handler `0x4877B0`) creates the texture through `0x481390` and takes the texture's real width and height (`/2/16`) for its UV scale: **any TMX size works**; the 128 px textures are accepted, and Golden halved the part scale to compensate.
* **Adjunct kind 3 (model), kind 26:** `0x4ABE80` registers a PS2 model object (`0x477F10`, `0x47A2A0`, `0x479CA0`) over the adjunct bytes. Golden's `OMG.00.1` is a different format; there is no GMO reader in this path, so a Golden model member **cannot be built** by the PS2 builder.

Verdict per class: `identical`, `identical-plus-16-byte-trailer`, `retuned-128px-texture` and `retuned-parameters` members (23) **build** (same structure the PS2 builds from its own members; only the visuals are Golden's re-authored values). The three `model-gmo-v220` members do **not**. These members are only built when a script asks for icon kind 2, 3 or 21 (`_ICON3`, `_ICON4`, `_ICON22`), **never at boot**.

## 6. What a route has to deliver

**Verdict: route with a container rewrap (no EPL edits) plus a stand-in for the three model members.** For the key `DATA/EVENT/ICON.BIN` (`VOL:\EVENT\ICON.BIN`) deliver a file in the PS2 archive format of section 2 whose entries are `_ICON1.EPL` .. `_ICON26.EPL`:

1. Parse Golden's `event/icon.bin` as PAK v2 (section 3); require exactly the 26 names in order.
2. For each member run the builder rules of section 5. A member with no refusal is carried **byte for byte** (including the 16-byte trailer).
3. A refused member (the three GMO models) is replaced by the **empty effect**: the member's own 0x90-byte root with the part count set to 0, the array offset set to `0x90`, nothing after it. The builder's part loop then runs zero times and the effect tree has no parts. (Static evidence only: the builder zero-fills the 0x90-byte runtime root (`0x43F9C8`) and links each built part at `+0x8C`/`+0xAC`; every walker of the built tree (`0x4861F0`, `0x486330`, `0x486400`, `0x4865C0`, the destroy walker `0x485FE0`) is a `bnez s0` loop over that list, so an empty list is skipped. A boot witness cannot cover this; the first scripted icon 3, 4 or 22 does.) Do not carry the GMO model into the PS2 loader and do not drop the member: a missing name makes `0x455F70` return 0 and `0x484BB0` would read through a null pointer.
4. Write entries `0x100` header (`name` NUL padded to `0xFC`, size at `0xFC`), payload, zero padding to a multiple of `0x40`, then an explicit all-zero `0x100` header.
5. The buffer must live for the whole run (the archive is never destroyed and the builder reads in place); it should be 0x40-aligned.

`tests/golden_event_icon_test.py::golden_to_ps2_icon` is the reference model (and `epl_verdict`, `empty_epl`, `parse_ps2_archive`, `lookup_by_name`); with the owner's files named in `P4PC_ICON_GOLDEN`/`P4PC_ICON_PS2` it also runs on them: the PS2 file is exactly the archive format, all 26 PS2 members satisfy the builder rules, and the conversion replaces exactly `_ICON3.EPL`, `_ICON4.EPL`, `_ICON22.EPL`.

Alternative, **stage-A stand-in for the whole pack** (not needed): a 26-member archive of empty effects removes every icon and is the minimal thing that passes the boot. It is only worth using if the rewrap itself fails in a witness; it is strictly worse for gameplay than the rewrap.

Cache note: the 26 registered members share the 256-entry cdvd cache with every other archive that is not destroyed (CMM's, etc.); `0x455F70` returns 0 once a name is not found within those 256 slots. The boot witness should show the first `_ICON` lookup succeeding.

## 7. Not verified here

* The empty-effect member has not been built by the engine (static evidence only, section 6, step 3).
* The visual result of the re-authored particles on the PS2 particle path (128 px textures with halved scales) is expected to be close but not compared.
* Which script commands call `iconSet` with which kind (the callers listed in section 1) and what the three model icons look like in Golden.
* First checks in the boot witness: `VOL:ICON.BIN` opens and ends (no `not found` loop), the next boot hit appears, and the first script that shows an icon builds without a fault.
