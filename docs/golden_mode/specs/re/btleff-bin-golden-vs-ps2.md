# `battle/effect/btleff.bin` (`BTL/BATTLE/EFFECT/BTLEFF.BIN`): the PS2 effect table, Golden's pack against it, and which members the PS2 builder can take

Status: **specified and measured; executable model and data table**: `tests/golden_btleff_test.py` and `golden-btleff-ps2-map.json` (sizes, hashes, counts and structural fields only; no retail bytes). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size. This document **corrects the forward note of shadow-s-bed-golden-vs-ps2.md (`shadow-s-bed-golden-vs-ps2.md`) section 7**: the unbuildable set is 13 members, not 8, and `SHADOW_D` is not one of them (section 4).

Read from the PS2 executable (`SLUS_217.82`: `btlEffectLoadTable` `0x1D7760`, its task constructor `0x1D7880`, `H_Cdvd_GetArchiveEntry` `0x455EA0`, `btlFormationAllocWork` `0x1D3D50`, `btlFormationSetSlot` `0x1D4490`, `mdlEffectBuildFromResource` `0x484BB0`, the behaviour bank `0x492B20`), the owner's PS2 image (BTL volume, directory `BATTLE\EFFECT`) and the Golden install (`data.cpk`, `battle/btleff.bin`). The BED400 grammar is [m8f-bed400.md](m8f-bed400.md); the EPL/EP builder rules are those of event-icon-bin-golden-vs-ps2.md (`event-icon-bin-golden-vs-ps2.md`) section 5.

## 1. What the PS2 does with `BTLEFF.BIN`

| Step | Where | What |
|---|---|---|
| Request | task created by `0x1D7880` (a 0x306-byte task with the callbacks `0x1D7700` at +0x68 and `0x1D7760` at +0x6C) | `H_Cdvd_AcquireDirectory("battle/effect/btleff.bin", 1)` (path string `0x6095C0`, assert file line `0x4AB`; kind **1** = archive), handle stored at battle state `+0xDC4`. Issued at battle start, **not at boot** |
| Fill | `0x1D7760`, when `0x4553C0` says ready | `for i in 0 .. 0x2F` (`sltiu v0, 0x30` at `0x1D7830`): `0x455EA0(handle, i, &size)` returns entry **i BY INDEX**; `0x1D3D50(2)` allocates a formation work (stored at battle state `+0xD04 + 4*i`); `0x1D4490(work, entry)` stores the entry pointer in it. Then flag `0x40000` at battle state `+0xC` is set |
| Lifetime | none | the archive handle is **not destroyed**: the formations point into the archive buffer |
| First use | `btlFormationCopyDefault` `0x1D40D0` -> `btlFormationCopyRecord` `0x1D3EA0` | parses the BED400 prefix and builds every live slot's EPL with `0x484BB0` (see the SHADOW_S spec section 2) |

Entry **names are never used** (position only); entries beyond index 47 are ignored; the archive needs at least 48 entries.

## 2. The containers

PS2 `BTLEFF.BIN`: 299,712 bytes (SHA-256 `a98f14fbf79c1668722a853ac43ccf80b9bea3f8c7884d68ebc7bc245d78dc87`), archive kind 1 (0x100 entry headers, 0x40 payload alignment), **48 entries** `ATC_D.BED` .. `SPOT.BED`, explicit terminator at 299,456. Golden `battle/btleff.bin`: 398,888 bytes (SHA-256 `96f82ee716f7f947c82a980b480bec1dbf08c4dd4958e3fd9105d56c97ca53d7`), **PAK v2** (`u32 count`, then `{char name[32]; u32 size; payload}`), **49 entries**: the PS2's 48 names in the same order, then `R_BLOCK.BED` (128,448 bytes, index 48, never read by the PS2 consumer). All 48 shared members have different bytes (none is identical), all have the BED400 signature and the same bank grammar, and **every one has the same live-slot counts per bank on both sides** (JSON `ps2_live`/`golden_live`): the effect set is the same, its EPL content is re-authored.

## 3. What the PS2 builder rejects

The rules of the icon spec apply to every EPL graph a live slot points at (slots are direct EPL, kind 7, in every measured BED; nested EP/EPL adjuncts are walked):

* the assertions in `0x484BB0` are no-ops in retail (`0x46D730` is `jr $ra`), so **EP version 220 alone does not stop the build**; but the PS2 parameter layouts are 200/210: a 220 part is not taken (every 220 part in this pack is a model-bearing kind 26 or 27 part);
* **a kind-3 (model) adjunct in Golden's own model format** (`OMG.` GMO or `CHNK` AMD) cannot be parsed by the PS2 model loader (`0x4ABE80` and the kind 28/31 constructors register a PS2 model object over the bytes). PS2 data uses the heads `F0 00 F0 F0` and `10 00 00 00`;
* kinds above 32 (none in this pack).

Not obstacles (verified against the PS2 code): `(version 200, kind 31, subtype 6, length 40)` in `ATC_D_J`/`ATC_J_J` (the PS2 accepts any version up to 210 and has the same length at 210); `SHADOW_D`'s `(kind 1, sub 9, 232)`, `(kind 2, sub 5, 260)`, `(kind 2, sub 8, 276)`: the subtype is a behaviour id, the PS2 bank has 12 ids (`0x492B20` checks `slti 0xC`) with the parameter bytes of the M8f table (id 9 = 232, 5 = 232, 8 = 248) plus 28 for the polygon-track primary, i.e. exactly Golden's lengths. They were absent from PS2 *data*, not from the PS2 *code*.

## 4. Result per member (`golden-btleff-ps2-map.json`)

Of the 48 members: **35 build** as they are, **2 partly** and **11 not at all**.

* **Partial** (one of two live slots has a Golden model): `ATC_J.BED` (bank 0 slot 0, GMO particle model), `ATC_CA.BED` (bank 1 slot 0, GMO).
* **Nothing buildable** (every live slot has an obstacle): `ATC_Z.BED` (kind 27 helper, EP version 220, primary 1,728 bytes where the PS2 has 1,392), `ATC_D_J.BED`, `ATC_Z_J.BED` (`CHNK` model), `ATC_J_J.BED`, `HANSYA.BED`, `KYUSYU.BED`, `HATUDO_H.BED`, `DOWN_Y.BED`, `ZIO_CRT.BED`, `BUH_CRT.BED`, `SPOT.BED`.
* `R_BLOCK.BED` (index 48, not read) would also be refused (GMO, version 220).
* All other 35 members, including `SHADOW_S.BED` and `SHADOW_D.BED`, build; the PS2's own 48 members are never refused by these rules (checked on the real files).

Compared with the earlier list (`ATC_Z`, `ATC_D_J`, `ATC_Z_J`, `ATC_J_J`, `HANSYA`, `KYUSYU`, `SPOT`, `SHADOW_D`): the earlier analysis keyed on version 220 and on tuples absent from PS2 data. It missed the model-format members at version 210 (`ATC_J`, `ATC_CA`, `HATUDO_H`, `DOWN_Y`, `ZIO_CRT`, `BUH_CRT`) and wrongly included `SHADOW_D`.

## 5. Verdict

**Route with a container rewrap by position; prune the unbuildable slots; stage-A stand-in for what is pruned.** `tests/golden_btleff_test.py::golden_to_ps2_btleff(golden_pak, names)` is the reference model:

1. Parse Golden's pack as PAK v2; require the first 48 member names to be the PS2 list in order; **drop `R_BLOCK.BED`**.
2. For each BED: check the live slots (`bed_live_slots`, only direct-EPL slots; a live `FF` clone slot is refused because compaction would break the packed references), classify every slot's EPL graph with `epl_reasons`.
3. `prune_bed`: per bank keep the buildable slots in order as a live prefix, turn the freed slots into `FE` (`0xFE` + zeros), rewrite the live count (u16 at bank `+8`); **headers (timing words, scale selector) and every EPL byte stay** (offsets are untouched, the pruned graphs become unreachable dead bytes). An empty bank is legal in PS2 data (most PS2 members have one). A member with no live slot left plays no effect but keeps Golden's timing words, so the battle's effect-duration waits stay as authored.
4. An 8-byte dummy object (`01 00 77 76 78 77 33 72`, none in this pack) is passed through.
5. Write the archive in the PS2 container (section 2), 48 entries in order, explicit terminator; keep the buffer for the whole battle (the formations point into it).

The rendered result is **Golden's re-authored effects through the PS2 particle/polygon builders**, minus the 13 model-bearing ones; the faithful rendering of those (and of everything) belongs to Golden's own effect owner (M8f), not to the PS2 builder.

## 6. Not verified here

* No witness yet: the pruned members have not been built by the engine; the claim that a bank without live slots is accepted rests on the PS2's own members having them (`ATC_D`, ...: `[0, 1]`) and on `SHADOW_S`, which is already routed.
* Whether Golden's re-authored but structurally clean members look right on the PS2 builders (retuned parameters; the `identical` count is 0).
* First checks in the boot witness (the first battle): `BTLEFF.BIN` opens (no `ADXF open ... not found` loop), 48 entries are fetched without a fault, and the first effect of each kind builds.
