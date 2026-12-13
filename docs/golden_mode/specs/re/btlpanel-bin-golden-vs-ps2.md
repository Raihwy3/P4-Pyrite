# `battle/panel/btlpanel.bin` (`BTL/BATTLE/PANEL/BTLPANEL.BIN`, `BTLPNLOP.BIN`): what the PS2 does with it and what Golden's pack can give it

Status: **specified and measured; executable model and data table**: `tests/golden_btlpanel_test.py` and `golden-btlpanel-ps2-map.json` (sizes, hashes, counts and structural fields only; no retail bytes). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: the panel task constructor `0x202B60`, its run function `0x202890` (assert file `btlPanel.c`), the SPR object constructor `0x46B000`, the SPR object state machine `0x46AB90`, the cdvd name lookup `0x455F70`, the flag test `0x106330`, the name table `0x626720`), the owner's PS2 image (BTL volume, directory `BATTLE\PANEL`) and the Golden install (`data.cpk`, `data_e.cpk`, `data_c.cpk`, `data_k.cpk`: `battle/panel/btlpanel.bin`, `btlpnlop.bin`). The Golden consumer (`084bd0`, ten slots) is in [l1-c6b-a2-resource-proof.json](l1-c6b-a2-resource-proof.json) (`battle-panel-member-layout`); the container conversion is the one of the effect pack (`effect-pack-golden-vs-ps2.md`) and CMM.BIN (`cmm-bin-golden-vs-ps2.md`); the texture side is [textures.md](../../textures.md).

## 1. When the PS2 reads it and how

Not at boot: the **battle-start task** (`0x1B35C0`, the call at `0x1B3600`) creates the panel task with `0x202B60` (a 0x508-byte task, run function `0x202890`, the argument stored at +0x34 of its 0x40-byte state). The first battle therefore produces this load, after the boot-time loads (`SHADOW_S.BED`, the three sound partitions, `CORSOL_08.TMX`, `CMM.BIN`, `ICON.BIN`).

State machine of `0x202890` (state halfword at +0x3C, slot index at +0x3E, handles from +0x2C):

| State | What |
|---|---|
| 0 | `0x106330(0x1438)` tests **flag 0x1438** (a bit of the flag array at `0x7AB1CC`): clear -> `H_Cdvd_AcquireDirectory("battle/panel/btlpanel.bin", 1)` (assert line `0x532`), set -> `"battle/panel/btlpnlop.bin"` (line `0x534`); kind **1** = archive. The handle is kept in the task state |
| 1 | waits `0x4553C0`, then walks slots 0..11: slots 0..7 are loaded only if `0x19EF90(0, slot+1)` finds actor id slot+1 on the player side (otherwise the handle is 0 and the slot is skipped); with flag 0x1438 set, slot 0 uses `battle/panel/b_p_k01_op.spr` (the pointer at gp-0x5A90) instead of its table name; slots 8..11 are always loaded. Each slot = `0x46B000(full path)`, and the task **waits for that object to be ready** (`0x46A750`, state 5) before it moves to the next slot |
| 2 | after slot 11: **the archive handle is destroyed** (`0x454BD0`); slots 12..15 are not files: `0x46A770(name)` finds the already loaded sprite objects `init/c_equip_01.spr`, `init/c_equip_help_02.spr`, `init/c_top_01.spr`, `init/noiz.spr` by name; bit 0 of the task state is set (ready) |

The 12-slot **name table at `0x626720`** (full paths `battle/panel/<name>`): `b_p_k01.spr`, `b_p_k02.spr`, `b_p_k03.spr`, `b_p_k04.spr`, **NULL**, `b_p_k06.spr`, `b_p_k07.spr`, `b_p_k08.spr`, `battle_01.spr`, `b_cammand01.spr`, `corsol_01.spr`, `b_badsta01.spr`. Slot 4 (`b_p_k05`) has no name: actor 5 has no panel and is never loaded; the archive's `dummy.dat` member is not referenced by any table entry.

`0x46B000(name)` allocates a 0x240-byte SPR object (state 1), copies the name and stores `0x455F70(name)` at +0x20C: the payload pointer **looked up by NAME** in the cdvd cache (256 entries, upper-cased normalized path, case-insensitive; null if absent). The SPR state machine `0x46AB90` then runs per frame:

| State | What |
|---|---|
| 1 | copies the 0x20-byte header; **the SPR0 magic is not compared**; texture count = u16 at +0x14 (-> object +0x22C), sprite count = u16 at +0x16 (+0x22E); 0 textures goes straight to state 4 |
| 2 | for each texture reads the 8-byte table entry (sequentially from +0x20; word 1 = member offset) and starts the texture upload (`0x4667D0`) of the TMX at that offset |
| 3 | polls the uploads |
| 4 | for each sprite reads the next 8-byte table entry and copies **0x80 bytes** into the sprite array; destroys the object's own archive handle only if it has one (`+0x208`; objects made by `0x46B000` have none: they only point into the archive's cache entry); state 5 (ready: `0x46A750` tests state == 5) |

(The header's table offsets at +0x18/+0x1C are not read: both tables follow the header sequentially, as they do in both games' files.) The TMX parser `0x464100` requires byte 0 == 2 and byte 1 == 0 (the asserts are no-ops in retail, see event-icon-bin-golden-vs-ps2.md (`event-icon-bin-golden-vs-ps2.md`) section 5), the `TMX` magic, and a psm of `0x14`/`0x2C`/`0x24` (4-bit), `0x13`/`0x1B` (8-bit), `0x02`/`0x0A` (16-bit), `0x01` (24-bit) or `0` (32-bit). It **does not read the halfword at +2**, which is the 'doubled texture' flag of Golden's files.

## 2. The PS2 containers

Both `BTLPANEL.BIN` and `BTLPNLOP.BIN` are 543,744 bytes (SHA-256 of `BTLPANEL.BIN` `7a6c7c78f193a7072b1641870df371793f9a8a109dd495aee7a86216d4f11b99`; `BTLPNLOP.BIN` in the JSON) of archive kind 1 (0x100 entry headers, 0x40 payload alignment, explicit terminator at 543,488): 12 members `b_p_k01.spr`, `b_p_k02.spr`, `b_p_k03.spr`, `b_p_k04.spr`, `dummy.dat` (8 bytes), `b_p_k06.spr`, `b_p_k07.spr`, `b_p_k08.spr`, `battle_01.spr`, `b_cammand01.spr`, `corsol_01.spr`, `b_badsta01.spr`. `BTLPNLOP.BIN` (the opening battle) differs in **one member**: `b_p_k01_op.spr` replaces `b_p_k01.spr`; the other eleven are byte-identical. SPR0 member sizes 26,144 (the seven actor panels), 31,344, 173,200, 84,528 and 67,936.

## 3. Golden's containers

`battle/panel/btlpanel.bin` and `btlpnlop.bin` are **PAK v2** of **10** members, 11,866,412 bytes each in `data.cpk`/`data_e.cpk`/`data_k.cpk` (SHA-256 of the English `btlpanel.bin` `ff5e591bd546bb41b21a9c9ebab12f7109f283af448405264a1efadefc28c8e0`; `data_c.cpk` 12,651,212): `b_p_k01x2.spr` (`b_p_k01_op.spr` in the opening pack), `b_p_k02x2.spr`, `b_p_k03x2.spr`, `b_p_k04x2.spr`, `dummy.dat` (32 bytes), `b_p_k06x2.spr`, `b_p_k07x2.spr`, `b_p_k08x2.spr`, `b_badsta01x2.spr` (331,840 bytes; 1,117,248 in `data_c.cpk`), `p4p_com01x2.spr` (10,598,080 bytes). The seven actor members and `dummy.dat` are identical in all locales; the two text-bearing members differ per CPK. The by-name lookup cannot use these names: the `x2` suffix, the missing `battle_01`/`b_cammand01`/`corsol_01` (merged into `p4p_com01x2`) and `b_badsta01x2`.

Same SPR0 framing (header 0x20, texture table, sprite table, 0x80-byte sprites, textures 16-byte aligned, TMX0 members), but every Golden texture except one 16 x 16 texture of `p4p_com01x2.spr` is a **doubled** one: halfword +2 of the TMX = 1, i.e. logical sprite rectangles are in half-resolution units and the physical pixel is twice that ([textures.md](../../textures.md)). The PS2 ignores that flag, so a Golden SPR fed to the PS2 sprite code is drawn from the wrong quarter of a doubled texture.

## 4. Member by member (`golden-btlpanel-ps2-map.json`)

| PS2 slot / member | PS2 shape | Golden counterpart | Verdict |
|---|---|---|---|
| 0..3, 5..7 `b_p_k0N.spr` (7) | 2 textures (128 x 128 8-bit, 128 x 128 4-bit), 2 sprites, both with rectangle (1,1)-(125,125) (labels: face, face underlay) | `b_p_k0Nx2.spr`: 2 textures 256 x 256 8-bit (flag 1), **3 sprites**: sprite 0 is an unused label (texture -1, empty rectangle), sprite 1 `face` and 2 `silhouette` with rectangle (2,2)-(126,126), the same 125 x 125 size | **convertible**: PS2 sprite i = Golden sprite i+1; textures downscaled 2x (flag cleared). `golden_actor_to_ps2` |
| 4 | none (null slot) | `dummy.dat` (32 B) | not read by either side's table |
| 8 `battle_01.spr`, 9 `b_cammand01.spr`, 10 `corsol_01.spr` | 4 tex / 15 sprites; 14 tex / 85 sprites; 11 tex / 90 sprites (190 sprites in total) | merged into `p4p_com01x2.spr`: 14 textures (six 32-bit, up to 1,024 x 1,024; the rest 4/8-bit), **193 sprites** | **no mapping**: only 8 of the sprite label names occur on both sides (PS2 177 distinct labels, Golden 138 with 38 empty), sizes and order differ from the first sprites on; the Golden atlas is a re-authored battle UI (the proof's `positive_common_replacement`: old common handles have no position in the Golden layout) |
| 11 `b_badsta01.spr` | 4 tex / 29 sprites | `b_badsta01x2.spr`: 2 tex (512 x 512 and 256 x 256 8-bit) / 14 sprites | **no mapping** (re-authored status panel) |
| 12..15 cached `init/*.spr` | found by name among loaded sprites | not part of this pack (loaded by their own consumers) | outside this file |

## 5. Verdict

**Route the archive, serve a STAGE-A STAND-IN for the content; adapt only the seven actor panels, and only as an optional second step.**

1. The key `BTL/BATTLE/PANEL/BTLPANEL.BIN` (`VOL:BTLPANEL.BIN`, dir `\BATTLE\PANEL\`) and `BTLPNLOP.BIN` (chosen by flag 0x1438) must be PS2 archives (section 2) with **the 12 PS2 names**, so that `0x455F70` finds each full path (`BATTLE\PANEL\B_P_K01.SPR`, ...). Build them from the Golden pack with `tests/golden_btlpanel_test.py::golden_to_ps2_btlpanel(golden_pak, opening)`, which validates the Golden member list, then writes, for each PS2 name in PS2 order: a **blank shell** (`blank_spr(tex_count, sprite_count)`: a valid SPR0 with exactly the PS2 table shape: the texture and sprite counts of section 4, 16 x 16 transparent 4-bit textures, 1 x 1 sprites on texture 0, sprite mode word 4) and an 8-byte `dummy.dat`. The shell's counts matter: the PS2 draw code indexes sprites and textures by constants, so every index it can use must exist. The `_op` variant replaces `b_p_k01.spr` by `b_p_k01_op.spr`.
2. This is the stage-A answer because the battle UI it feeds is the **PS2 UI code drawing PS2 atlases**; Golden's UI is a different layout (193 re-authored common sprites) that the native owners draw, not the PS2 panel code. There is no faithful sprite-level mapping for the five common members, so a PS2-shaped atlas cannot be synthesized from Golden's art without redrawing it (the SPR owner, M8g).
3. Optional (not needed to pass the load): for the seven actor panels, `golden_actor_to_ps2` gives real Golden face art in the PS2 shape (2 sprites, two 128 x 128 textures). Assumptions, not verified on screen: linear pixel order inside the TMX, index decimation (every other pixel of every other row) acceptable, rectangle origin (2,2) kept. Without a witness keep the shells.
4. The shell texture must still go through `0x464100` (byte 0 == 2, byte 1 == 0, `TMX` magic, valid psm and a total size equal to 0x40 + palette + pixels): `make_tmx` in the test is the builder.
5. Lifetime: the objects read the archive's cache entry while they parse (header, tables, texture upload data) and the panel task destroys the archive only after the 12th object is ready (state 2), so the synthesized archive must live until the load completes; afterwards the sprite objects own their copies and uploaded textures.

First checks in the boot witness (the first battle): the archive opens (no `ADXF open: ... not found` loop for `BTLPANEL.BIN`/`BTLPNLOP.BIN`), then **twelve name lookups succeed** (an absent name makes `0x455F70` return 0 and the SPR object would run on a null data pointer), the four `init/*.spr` lookups find existing objects, and the task reaches its ready bit. Draw-time hits (a sprite index beyond the shell's table, wrong texture) belong to the first frame of the battle UI.

## 6. Not verified here

* No witness yet: the shells have not been loaded by the engine (the loader model in the test follows `0x46AB90` statically).
* Whether the PS2 sprite draw functions accept a 1 x 1 rectangle on a 16 x 16 texture without a fault (expected: a transparent texel).
* The visual quality of the 2x-downscaled actor panels.
* The `data_c.cpk` (Chinese) pack differs only in the sizes of the two text-bearing members.
