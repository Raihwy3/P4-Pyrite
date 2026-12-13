# `title/title.bin` (`TITLE/TITLE.BIN`): what the PS2 title task reads, why Golden's file crashes it, and the stage-A archive that replaces it

Status: **specified and measured; executable model, converter and data table**: `tests/golden_title_bin_test.py` and `golden-title-bin-ps2-map.json` (sizes, hashes, counts and header fields only; no retail bytes). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`, RomWright decompiles of the title task; assert file `titleDraw.c`), the owner's PS2 image (`DATA/TITLE/TITLE.BIN`) and the Golden install (`data.cpk`, `data_e.cpk`: `title/title.bin`). The whole title **subsystem** is replaced in Golden ([l1-c6-2-title-subsystem-replacement-proof.json](l1-c6-2-title-subsystem-replacement-proof.json): native `268660/268700/26b660`, `title/title.bin` + `title/fc%03d_title01.AMD`, ten draw callbacks, class D10c, seam `golden-native-driver:title-complete`). This document is the **stage-A** answer: let the *PS2* title task run on a PS2-shaped archive built from Golden's file, until that native driver exists.

## 1. What the PS2 title task reads

Task update `0x12AA70` (state word at +0, the file name table `titleDraw.c`), draw callback `0x1265A0` (registered at the end of every update), task state +0x38 = archive handle, +0x3C = sprite list, +0x44.. = 15 model handles (4 bytes each).

| State | What |
|---|---|
| 0 | `0x122640(1,1)` (fade controller), then state 1 |
| 1 | `H_Cdvd_AcquireDirectory("title/title.bin", 1)` at **`0x12AB48`** (assert line `0x5D0`); kind **1** = archive; handle -> +0x38 |
| 2 | waits `0x4553C0` (acquire state == 4, the file is in memory), then builds the sprite list `0x25EF20` over the table `0x5E5220` = `{names 0x762D58, count 2}`: **`title/tittle_bg01.spr`** (list 0), **`title/p4_tittle01.spr`** (list 1) -> +0x3C |
| 3 | polls the list `0x25F110` (per entry: payload by NAME `0x455F70(name)`, object from memory `0x46AF60`; a missing name falls back to a *disc file* load `0x46AEA0(name)`), then the model loader **`0x1246D0`** (below); when both are done: state 4 (`0x4599A0(0x13,0x1E)`) |
| 4..9 | camera/light set-up, "press any button" wait (timer `0xEB`), the model timeline (draw callback), attract timeout `0x1C2`, then the menu (state 10: `0x2AA300` menu child; state 14: `0x35C690` child) |
| draw, frame `0x55` | **`0x1284BC`**: `0x455F70("title/TITLE_S.ADX")` and `0x45AD50(2, ptr, size)` (`sdkSndStartStereoBuffer`: the title jingle is played from the archive's memory) |
| destructor `0x12B660` | `0x4787E0` (model destroy) per live handle, `0x25F230` (sprite list free), `0x454BD0(+0x38)` (archive release): **the archive lives for the whole title** |

**Model loader `0x1246D0`** (called every frame of state 3 until it returns 1): for i in 0..14 the name is `title/tc0%d.RMD` (i+1) for i < 8 and `title/tc0%ds.RMD` (i-7) for i >= 8, i.e. **`tc01..tc08.RMD`** (eight character models, slots 0..7) and **`tc01s..tc07s.RMD`** (seven small shadow models, slots 8..14; 1,377..1,471 bytes each; there is no `tc08s`). Per slot: `0x455F70(name, &size)` (the assert `0x46D730` at line `0xFE` is a no-op in retail, so a missing name goes on with a null pointer), then `0x477F10(9, 0xFF01, ptr, size, 0)` = `mdlCreateModelObjectFromMemory(type 9, id 0xFF01, ptr, size, flags)` = `mdlAllocModelObject` + `mdlAllocAuxBlock` + **`mdlSetAuxPair`** (`0x47AFD0`: aux +0x2C = ptr, +0x30 = size) + the readiness test `0x4782B0`. The loader returns 1 only when **all 15 handles exist and are ready**; until then state 3 retries every frame.

All reads are **by member name through the archive** (`0x455F70`: upper-cased normalized path, 256-entry cache, case-insensitive; the directory part `title/` comes from the acquire). There is no other file read in these states.

## 2. The PS2 file

`TITLE.BIN`: **2,552,320 bytes** (SHA-256 `f164aa01ed793d025d421def6a76fb3ac35b79c6be650763295b4db2308f0c66`), archive kind 1 (0x100-byte entry headers {name[0xFC], u32 size}, payload padded to 0x40, explicit terminator at 2,552,064), **17 members in this order**:

| Member | Size | Shape |
|---|---|---|
| `p4_tittle01.spr` | 1,010,528 | SPR0, **8 textures** (256x128, 256x256, 256x128, 256x256, 512x512 x3, 128x128; 8-bit psm 0x13), **16 sprites** |
| `tittle_bg01.spr` | 263,424 | SPR0, 1 texture (512x512, 8-bit), 1 sprite |
| `tc01.RMD` .. `tc08.RMD` | 133,928; 138,665; 116,899; 132,808; 127,085; 126,755; 129,749; 96,192 | PS2 RMD (header `F000 F0F0 0200 ...`) |
| `tc01s.RMD` .. `tc07s.RMD` | 1,377; 1,383; 1,471; 1,383; 1,471; 1,383; 1,471 | PS2 RMD |
| `TITLE_S.ADX` | 261,094 | ADX: encoding 3, 18-byte frames, 4 bits, **2 channels, 24,000 Hz, 232,024 samples** (7,251 frames x 36 bytes after a 0x28-byte header, then the 18-byte `0x8001` end frame) |

The draw code addresses sprites as `(list << 16) | index`: list 0 = the background (index 0), list 1 = `p4_tittle01.spr` with indices **0..0xF** (`0x1000F` is the highest in `0x1265A0`); the shells therefore need 16 sprites in the second file.

## 3. Golden's file and why it crashes the task as is

`title/title.bin` of `data_e.cpk` is **21,758,528 bytes** (SHA-256 `d45c29cb1202b3e358c0cdde3be1bcb8338a802a3eb2bf978da43b8026b2ce21`; `data.cpk` 6,160,640 bytes, SHA-256 in the JSON; the other locale packs follow their own texture sizes), the **same kind-1 container** (same 0x100/0x40 framing, terminator at 21,758,272 / 6,160,384), but a different, larger content: `fc001_title01.AMD` .. `fc008_title01.AMD` (eight AMD models, 55,200..89,440 bytes, **identical in every locale pack**), `PERSONA4theGOLDENmoji.tmx`, `PRESS_ANY_BUTTONmoji.tmx`, `P4Glogo.tmx`, `Index_Corporationlogo.tmx` (doubled TMX0 textures, per-locale sizes), `title.plg` (116,706 bytes, `PLG0`), `p4g_menu01spr.spr` (17,304,736 bytes in `data_e.cpk`; the Golden title menu atlas).

Serving it as is fails **twice**, independently:

1. **Size.** The acquire state machine `0x454640` allocates the read buffer from the volume entry's sector count (`0x4C95F8(file) * 0x800 + 0x40` through the guest allocator `DAT_008873E8(size, 0x40000)`); a 21.7 MB request is far outside the guest heap, the allocation returns 0 and the read runs into a null buffer. This is the witness: `DATA/TITLE/TITLE.BIN -> data_e.cpk::TITLE/TITLE.BIN size=21758528` three times, **no `READ END` for it**, then `exception c0000005 ... write of address 0x00000000` (the log of the hidden boot `q6.log`: the crash is in the read, not in the title state machine).
2. **Names.** None of the 17 PS2 names exists in it. `0x455F70` returns 0 for every one: the sprite list falls back to disc-file loads that do not exist, and the model loader passes a null pointer to `0x477F10`.

The Golden members are not usable by the PS2 code in any case: the models are AMD (the port builds native models from AMD only; PS2 RMD parsing is refused in Golden mode, see section 5), the sprite atlas is a re-authored layout (the same finding as the battle panel, [btlpanel-bin-golden-vs-ps2.md](btlpanel-bin-golden-vs-ps2.md)) and Golden has **no ADX** (its music is CRI ADX2 in the sound banks).

## 4. Verdict: serve a generated PS2-shaped archive

`DATA/TITLE/TITLE.BIN` (`VOL:TITLE.BIN`, dir `\TITLE\`) is served from `tests/golden_title_bin_test.py::golden_to_ps2_title(golden_title_bin, base_amd, models)`, which validates the Golden member list (the six known groups in order, the eight AMDs start with the AMD `CHNK`/`MODEL_DATA` header) and writes the **17 PS2 names in PS2 order**:

| Members | Content | Class |
|---|---|---|
| `p4_tittle01.spr`, `tittle_bg01.spr` | **blank shell** `blank_spr(8,16)` / `blank_spr(1,1)`: a valid SPR0 with the PS2 table shape, 16 x 16 transparent 4-bit textures, 1 x 1 sprites (the battle-panel shell builder) | stand-in (labelled deviation: no title artwork; the Golden atlas `p4g_menu01spr.spr` is the SPR owner's, M8g) |
| `TITLE_S.ADX` | `silent_adx()`: the PS2 header values, 7,251 all-zero stereo frames (scale 0 = silence), the `0x8001` end frame: **261,094 bytes, the PS2 size** | stand-in (labelled deviation: silent jingle; Golden's music is ADX2) |
| `tc01.RMD`..`tc08.RMD` | `models='golden'`: **Golden's own `fc00N_title01.AMD`** (N = the ordinal, the same eight characters; byte-identical to the Golden members). `models='inert'`: the 1,248-byte `base_amd` | AMD payload under a PS2 name |
| `tc01s.RMD`..`tc07s.RMD` | the 1,248-byte `base_amd` (Golden's `init_free.bin` member `field/base.AMD`; the PS2 shadow models have no Golden counterpart) | stand-in |

Output sizes (`golden-title-bin-ps2-map.json`): `inert` **289,984 bytes**, `golden` **909,824 bytes**, both **far below the PS2 size** (the buffer is sized from the volume entry, so smaller is safe; a PS2-exact size is not needed).

### 4.1 Why the model members are AMD and not PS2 RMD

In Golden mode the model manager's loader seams (`config/mirror_fixes.txt`, M8c3) do not parse RMD: `mdlSetAuxPair` (`0x47AFD0`) calls `p4_golden_game_model_memory(model, pair)`, which accepts a memory pair only if the guest bytes equal a **qualified Golden source** (`field/base.AMD` today, `FIELD/BASE.RMD` = the 1,248-byte AMD) and otherwise refuses `pending:U12-model-memory-source`. So a synthetic PS2 RMD could never be loaded: the members must carry AMD bytes that the seam recognizes. `tc0Ns.RMD` and, in `inert` mode, all fifteen carry **exactly the bytes the existing seam already qualifies** (`base_amd`), so the load works with no new qualified source. In `golden` mode the eight character members equal the Golden title members `fc00N_title01.AMD`, which the port must register as additional qualified sources (member of the generated archive == member of Golden's `title/title.bin`; the VFS route for the Golden file already exists by name).

### 4.2 What the title does with the models after the load (the next refusals, in order)

The title is **not** a static picture: the two seams below stay refused for a native model. Measured call sites (all in the title task, function names from the mirror):

1. **`mdlCopyIndexedMatrix(model, 100, buf)`** (`0x47A510`, one call site `0x124A4C` in `0x124970`): every frame the draw path (`0x124BB0`, called from the transform function `0x126090`) looks up the node with id 100 in the character model's node table (the 0x50-byte records of the aux table at model +0x2C8, id at +0x40; it returns 0 when the id is absent) and, **only if it returns nonzero**, applies that matrix (`mdlApplyModelMatrix` `0x47A1C0`) to the paired shadow model (slot + 8): the shadow follows the character's ground node. -> `p4_golden_game_model_attachment_refuse` (**U09**, `pending:U09-ingame-helper-namespace`). This is the **first refusal** after the load, at the first title draw with a ready character model.
2. **`mdlDispatchAnimIfPresent(model, layer 0, animation, frame, flags 1)`** (`0x479940`): `(anim 1, frame 0)` at `0x126F08`, `(0, 0x1E)` at `0x126F88`, `(2, 0)` at `0x1278BC` and `0x12A0C0`, `(0, 0xF)` at `0x127974`, and `(0, 0)` for slot 0 / slots 1..7 at `0x12B160` / `0x12B1F0` (the reset when the title returns to the idle state 6). -> `p4_golden_game_model_animation_refuse` (**U08**, `pending:U08-ingame-motion-record-route`).
3. `mdlSetLayerWeight` (`0x47A0E0`, state 6), `mdlAdvanceModelFromFlags` (`0x478E70`), the model flag bits (+0xD8 bits 3, 4, 0x100000, 0x40000) and `mdlApplyModelMatrix` are plain registry operations on the guest model object (not hooked).

### 4.3 Recommended stage-A policy (for the port owner)

* **Minimum, no new native model work: `models='inert'` plus an `inert` flag on the host model record.** A model whose memory pair is `base_amd` and whose owner is the title task (the archive handle `TITLE/TITLE.BIN`) is built as today (existing seam), but its animation and attachment hooks **do not refuse** (`mdlCopyIndexedMatrix` returns 0 = node 100 not found, which `0x124970` handles by skipping the shadow placement; `mdlDispatchAnimIfPresent` is a no-op). The title then runs its whole state machine (logo -> press-any-button -> menu) with the background/logo/character art missing (blank shells, no models): a **labelled stage-A deviation**, not a fake of Golden's title.
* **With real characters: `models='golden'`**: needs U09 (bone index 100 = the model's root/ground helper in the AMD hierarchy) and U08 (the motions 0, 1, 2 of `fc00N_title01.AMD`: what the AMD's three motion records are is not yet measured) implemented for these eight models. Do this together with the generic U08/U09 work, not for the title alone.
* The proper end state is the native driver (`golden-native-driver:title-complete`), which makes this archive and the PS2 task unnecessary.

## 5. Checks for the first boot witness (expected log, in order)

1. `Golden VFS: DATA/TITLE/TITLE.BIN -> generated stage-A stand-in, 909824 bytes` (or `289984` for `inert`), then `titleDraw.c ... REQ CDVD = ##title/title.bin##` and `READ END = ##VOL:\TITLE\TITLE.BIN##` (this pair never appeared with the Golden file).
2. No `pending:U12-model-memory-source`: 15 native models built (7 or 15 from `base.AMD`, plus the eight Golden title AMDs in `golden` mode), the state machine passes state 3 -> 4.
3. The first refusal in `golden` mode (and in `inert` mode without the policy) is **U09 at `0x124A4C`** in the first draw after state 4; with the policy: the title reaches state 5 (press any button), 6, 7 (attract timeout `0x1C2` frames) and the menu children `0x2AA300` / `0x35C690` (their own reads are the next hits; the menu atlas `init/c_tittle_01.spr` is loaded by the init chain, not from this archive).
4. At frame `0x55` of the draw timeline the ADX lookup succeeds (`0x455F70` non-null) and `0x45AD50` receives the 261,094-byte buffer.

## 6. Not verified here

* No witness yet: nothing of the generated archive has been loaded by the engine (the model of the loader in the test follows the decompile statically).
* The size diagnosis (section 3, point 1) comes from the allocator path and the boot log; the guest heap limit itself was not measured.
* Whether `fc00N_title01.AMD` is the same character as `tc0N.RMD` for every N. Supporting evidence (not proof): each Golden AMD names its root model and the eight are the protagonist (`player`), `yousuke`, `tae` (Chie), `yukiko`, `rise`, `kanji`, `naoto`, `kuma` (Teddie) in member order, and the size ranking of the two sets agrees (the Teddie model is the smallest on both sides, the third model the second smallest); the PS2 RMDs are compressed and carry no readable names.
* What the three animation ids (0, 1, 2) and node id 100 mean in Golden's AMD: **each of the eight AMDs holds exactly one motion block** (`<name>_root_Model_Motion`, no suffixed motions), so the PS2's three ids per model cannot be three Golden motions; the U08 mapping is unresolved.
* The title menu children (`0x2AA300` -> task `0x2A4B10`, `0x35C690` -> `0x35E720`, assert file `cmpConfig.c`) read only `camp/icon.bin` (kind 1, specified in `camp-icon-bin` / `INIT/CAMP.BIN` documents of the same series): no further title file is needed after this archive.
* The menu children's own reads (`0x2AA300`, `0x35C690`).
