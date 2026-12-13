# `facility/ps_model.bin` (`DATA/FACILITY/PS_MODEL.BIN`): the PS2 persona model parameter table and where Golden keeps it

Status: **specified and measured; executable model, reference converter and data table**: `tests/golden_ps_model_test.py` (`golden_to_ps2_ps_model`) and `golden-ps-model-ps2-map.json` (sizes, hashes, header words, per-field difference counts, value histograms, the Golden tail; no row bytes beyond the 21 persona ids and 3 special values). Notation: addresses are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: `g_data.c` loader `0x104A60`, bank copy `0x104900`, free `0x104A00`, the facility init `0x2BDF20`, the combine model task `y_fclModel.c` `0x3493B0..0x34A8B0`), the owner's PS2 image (DATA volume, `FACILITY`) and the Golden install (`facility/cmbroot.arc` member `ps_model.bin`; the Windows image analysed headless with RomWright for the consumer cross-check).

## 1. What the PS2 does with it

| Step | Where | What |
|---|---|---|
| Boot | init chain `0x1011D0` -> `0x2BDF20` (the facility init, `y_fclShop.c` line `0x179`: it first loads `help/datMsg.pak`, then calls `0x104A60`) | `0x104A60` (source `g_data.c`, assert line `0xCD`): `H_Cdvd_AcquireDirectory("facility/ps_model.bin", 0)` (string `0x5E42B0`; kind **0** = one plain file), `0x456150` (`ReadSync`), then builds an in-memory table (below) in a `0x40000`-class allocation kept in `gp-0x4E54`, and destroys the cdvd handle (`0x454BD0`). The engine's open is `VOL:PS_MODEL.BIN`, dir `\FACILITY\` |
| Use | `0x104900(selector)` (`g_data.c` line `0xB8`), callers `0x34A5BC` (task create) and `0x34A744` (set the persona, `0x34A640`) | returns a private copy `{nA, nB, ptrA, ptrB}` + A + B of **bank 0 or bank 1** (selector = the byte at task `+0x28`), freed by `0x104A00` (callers `0x34A3F8`, `0x34A4B8`, `0x34A720`). The task is the Velvet Room combine (fusion) result/preview model: created in `Y_FclCombineProc` (`0x2E84C8`), persona set at `0x309980` (bank 0) and `0x32C60C` (bank 1) |

Nothing of the content is used at boot: the loader only copies. The table is read when a fusion model is shown.

### File layout (both files)

| Offset | Size | Content |
|---|---|---|
| `0x00` | 16 | bank 0 header `{nA = 256, nB = 5, ptrA, ptrB}` (the two pointers are leftovers `0x40A178`, `0x40A128`; the loader overwrites them in its copy) |
| `0x10` | 16 | bank 1 header `{256, 5, 0x40C1C8, 0x40C178}` |
| `0x20` | 256 x 32 | bank 0 persona rows (indexed by persona id 0..255), then 5 x 16 light rows (4 floats each) |
| next | 256 x 32 + 5 x 16 | bank 1 rows and light rows |

Size = `0x20 + 2 * (256 * 32 + 5 * 16)` = **16,576**. The loader takes the counts from the headers and copies exactly these arrays (`0x104B44..0x104C1C`: `A0`, `B0`, `A1`, `B1` contiguous, bank 1's header at table `+0x10`); the file size is not read.

### Row (32 bytes) as the PS2 task reads it (`0x34950..0x349A00`, `0x349638..`, `0x349E5C`)

| Offset | Type | Use |
|---|---|---|
| `+0x00 +0x02 +0x04` | s16 x 3 | position offset added to the base position (`dx, dy, dz`) |
| `+0x06` | s16 | motion index, third argument of the model motion call `0x479940` (`0x349E70`, `0x349EA0`) |
| `+0x08` | f32 | uniform scale (x, y, z) |
| `+0x0C` | f32 | rotation passed to `0x3E0870` |
| `+0x10` | u16 | **not read** (`0xE6` in 250 rows of the PS2 file, `0xFF` otherwise and everywhere in Golden's) |
| `+0x12` | s16 | light row index: `-1` = the task's own 16-byte default; below `nB` = that row; otherwise row 0 (`0x349960..0x3499E4`) |
| `+0x14`, `+0x18` | u32 x 2 | two light colours, four bytes each, `(c>>24, c>>16, c>>8, c) & 0xFF` divided by 255 (`0x3497D8..0x3498C0`) |
| `+0x1C`, `+0x1E` | s16 x 2 | screen offset: divided by 640 and by 448 |

Persona-dependent code outside the table: the id chain at `0x34A078..0x34A16C` (a state 2 instead of 3 for 21 persona ids), and `0x349638..0x349690` (`0x1B` -> 10.0, `0xA1` -> 7.0, `0x8D` -> -1.6, the float at `gp-0x7AE8`), plus three colour cases (`0x59`, `0x0A`, `0x5F`, `0x349FAC..`).

## 2. Where Golden keeps it: it is a member of `facility/cmbroot.arc`

The earlier searches looked at cpk entry names and at `init.bin`; the file is **inside `facility/cmbroot.arc`** (PAK-v2, 21 members, entry index 17; the arc also holds `velvet_01x2.spr`, `bonus_expx2.spr`, `msg_combine.bmd`, `psc_basic.bin`, `cmbeff.tbl`, `combine.plg`, ...). It is **byte-identical in all nine data cpks** (`data`, `data_c`, `data_ck`, `data_de`, `data_e`, `data_es`, `data_fr`, `data_it`, `data_k`; the arcs differ only in the language members). The Golden program has the same facility task (`fcl_ps_model`, the file name `facility/ps_model.bin` in two read-only tables; the state function reads `row * 0x20 + 0x14` and `+0x18` as byte colours from the same bank table), so the row layout is the same.

| | PS2 | Golden |
|---|---|---|
| size | 16,576 B | **16,672 B** (= 16,576 + a 96-byte tail) |
| SHA-256 | `5b9e21d7a9eb49ef835a117d6e506029378c6d412fa6f5b338e724a196ac1426` | `1de0840c267f4064ef1ceac8e594d548bef1131dc25a7f04f918f53bd53baeeb` |
| header (8 words) | `256, 5, 0x40A178, 0x40A128, 256, 5, 0x40C1C8, 0x40C178` | **identical** |
| light rows (2 x 5) | | **identical** (both banks) |

Row differences (`field_diff_rows`; 256 rows per bank): the layout, the counts and every field type are the same; the **values** are retuned.

* Bank 0: `dx` 35, `dy` 36, `dz` 9, motion 200 (PS2 values 1/2; Golden 0/1/2/3), scale 17, rotation 2, light index 13 (PS2: all 4; Golden 1/2/3/4), both colours in all 256 rows; screen offsets equal (all 0).
* Bank 1: `dx` 75, `dy` 163, `dz` 148, motion in all 256 rows (PS2 1/2; Golden **4** for every persona), scale 18, rotation 22, light index equal (4), colour B equal, colour A in all rows, screen y `-30` -> `-10` (x `200` equal).
* `+0x10` differs in 250 rows per bank but is never read.

**The 96-byte Golden tail** (after the second bank; the PS2 loader never reads it): `u32 21`, 21 x `u16` persona ids `4, 11, 22, 45, 83, 107, 154, 87, 166, 186, 189, 21, 67, 104, 141, 147, 113, 125, 138, 163, 57`; `u32 3`, three `{u32 id, f32 value}` = `(27, 10.0), (161, 7.0), (141, -1.6)`; then 22 bytes (`u32 1`, `u32 113`, and 14 bytes that read as words 0..3 of the file header cut after two bytes). The id list is **exactly the PS2's hard-coded chain at `0x34A078..0x34A16C` in the same order**, and the three values are exactly the PS2's hard-coded constants (`0x34963C..0x349680`): Golden evidently moved the persona special cases out of the code into the file (inference). The PS2 code already contains them, so the tail adds nothing the PS2 needs. The last 22 bytes have no PS2 counterpart (the PS2 has no `113`-only case) and are not interpreted here; Golden's own tail parser was not read.

## 3. Verdict

**Route with a conversion that is a validated truncation: `DATA/FACILITY/PS_MODEL.BIN` -> `facility/cmbroot.arc::ps_model.bin` (any language cpk; the container is PAK-v2, the key lookup is by name), delivered as `golden_to_ps2_ps_model()`** (`tests/golden_ps_model_test.py`):

1. check the counts `2 x (256, 5)` and the header words, every light index in `-1..4` and every motion index in `0..15` (the PS2 table shape),
2. if a tail is present, require the 21-id list and the three special values to equal the PS2 code constants (they do) and drop it,
3. return the first **16,576 bytes** (a PS2-sized input passes unchanged).

Serving the file as is would also work (the loader copies exactly the arrays the header names and ignores the rest; `ps2_load_table(golden) == ps2_load_table(converted)` is asserted), but the converter keeps the size equal to the PS2's and fails loudly if a future Golden build changes the shape. It is **not** synthesised from other data and **not** a stage-a stand-in: Golden carries the real, retuned table.

What the converted table means on screen is the model domain, not this file: the motion index (bank 1 is `4` for every persona in Golden, `1`/`2` in the PS2) selects a motion of the persona model, so with PS2 persona models the Golden values address Golden's motion set (M8c). Nothing is read before a fusion preview is shown, so the boot is unaffected by the content.

## 4. Neighbouring PS2 requests (facility directory)

The PS2 `FACILITY` directory also holds `46SHOP_SPR01.SPR`, `BONUS_EXP01.SPR`, `DOT.TMX`, `GATTAI_BU01.SPR`, `HAIHUN_01.TMX`, `I_JMES*.SPR`, `METAL_001.SPR`, `NUM01.TMX`, `VELVET01.SPR`, `EFFECT/` and `MES/`. In Golden the combine-side ones are members of `cmbroot.arc` (`velvet_01x2.spr`, `bonus_expx2.spr`, `GAT07_01.EPL`, `E_PER.EPL`, `PER3.EPL`, `card_l.tmx`, `msg_combine.bmd`, `msg_combine_lvup.bmd`, `msg_usercmm.bmd`, `msg_sklcard.bmd`) and the shop-side ones live in the other `facility/*.arc` files (`market`, `item`, `weapon`, `costume`, `book`, `trade`, `movie`). They are requested when the facility is entered, not at boot, and the SPR ones are the M8g family.

## 5. Not verified here

* Golden's own parser of the tail (the last 22 bytes) and how Golden selects its motion for bank 1.
* The PS2 meaning of the three colour cases `0x59`, `0x0A`, `0x5F` in Golden (not in the tail).
* Persona model availability: this is the model domain.
