# `init/itemtbl.bin` (`DATA/INIT/ITEMTBL.BIN`): the PS2 boot-time item table copy and Golden's two-section, wider file

Status: **specified and measured; executable model, reference converter and data table**: `tests/golden_itemtbl_file_test.py` (`golden_to_ps2_itemtbl`, `ps2_boot_copy`) and `golden-itemtbl-ps2-map.json` (sizes, hashes, header words, row counts, per-offset difference counts; no item rows). Notation: addresses are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: the load task `0x1117C0`, its creator `0x1113B0` (from `initDataRead` `0x111AE0`), the base setter `0x104C50`), the owner's PS2 image (DATA volume, `INIT`) and the Golden install (`init_free.bin`, member `init/itemtbl.bin` of `data.cpk` and `data_e.cpk`). The ITEMTBL section layout and the table service are in [battle_tables.md](../battle_tables.md) and [containers.md](../containers.md).

## 1. What the PS2 does with it

| Step | Where | What |
|---|---|---|
| Create | `initDataRead` `0x111AE0` -> `0x1113B0` | creates the load task (run function `0x1117C0`, state word at `+0`, handle at `+4`) |
| State 0 | `0x111810` | `H_Cdvd_AcquireDirectory("init/itemtbl.bin", 0)` (string `0x5E46A0`, assert line `0x1FA`; kind **0** = one plain file) |
| State 1 | `0x111830..0x111874` (arguments set up at `0x111850..0x111858`) | when `0x4553C0` reports ready: **`memcpy(0x79BF00, file data (+0x110 of the handle), file size (+0x118))`**, destroy the handle (`0x454BD0`), then `0x104C50` (stores `0x79BF10`, the first row, in `gp-0x4E50`) |

The copy is **not clamped**: the whole file is written over the static item table at `0x79BF00` (header 16 bytes + 1,536 rows x 68 = **104,464 B**; the table service's bank `D_0079bf10`, 1,536 x 68, is the same span). A longer file runs over the data that follows the table.

PS2 file: **104,464 B**: header `{1536, 1, 256, 1}` and 1,536 `P4ItemRow` rows of 68 bytes (`game_items.h`): kind, flags, values, stat bonuses at `+0x14`, granted skill at `+0x24`, element at `+0x2C`, category mask at `+0x30`, price at `+0x34`, availability at `+0x38`, moon gates at `+0x3C/+0x40`. The item **names are not in the file** (the PS2 keeps them as strings in the executable).

## 2. The Golden files (`golden-itemtbl-ps2-map.json`)

| | PS2 | Golden `data_e.cpk` | Golden `data.cpk` |
|---|---|---|---|
| container | plain file | `init_free.bin` member `init/itemtbl.bin` | same |
| size | **104,464 B** | **235,552 B** | 230,432 B |
| SHA-256 | `2896f1c4ff31d2ad4c3f357e3ed6fc48ae6a84d904cd9df07c58652139206699` | `1bf1b589cb754d64099774ab158bb3d039806e8e9b41bc645d3ec97b23bcf533` | in the JSON |
| section 0 | header + 1,536 x 68 | header `{2560, 1, 256, 1}` + **2,560 x 68** | identical to `data_e` |
| section 1 | none | header `{2560, 1, 256, 1}` + 2,560 x 24 (item names, English) | 2,560 x 22 (Japanese names) |

Section 0 has the **same row layout** with a wider ID domain (items 0..2559; 1,536..2,559 are Golden-only, 1,024 non-zero rows). Of the PS2's 1,536 rows **1,182 are byte-identical** in Golden and **354 differ** (by word: `+0x24` granted skill 139 rows, `+0x04` 107, `+0x34` price 102, `+0x38` availability 75, `+0x3C` moon gate 68, `+0x20` 55, `+0x30` category mask 28; the per-offset counts are in the JSON). The `data_e.cpk` digest equals the supported digest of the table source (`golden_source.c`, ITEMTBL).

## 3. Verdict

**Convert (a cut of section 0): `DATA/INIT/ITEMTBL.BIN` -> `golden_to_ps2_itemtbl(init_free.bin::init/itemtbl.bin)`**: check both section headers (`rows, 1, 256, 1`, equal row counts, the names width in 16..32), require exactly the measured 2,560 rows, and write **`{1536, 1, 256, 1}` + the first 1,536 rows of section 0** = **104,464 B** (output SHA-256 `bc736170f90663b7ffa75210bd18e74f04f07b6232f773214d511f3ddb528572`, identical for both locales). Reason: the PS2 copy is unclamped, so serving Golden's 235,552 B as it is would write 131,088 bytes past the table region (`ps2_boot_copy` models it: 0 for the converted file, 131,088 for the original); the PS2 code only reads rows below 1,536 from this copy. The names section and the Golden-only rows 1,536..2,559 are **not** lost: the table service (`golden_source.c`, `golden_item_convert.c`, `game_table_overlay.c`) takes them from the same Golden file; the guest file is only the PS2-domain image of the table.

Content fidelity: 1,182 rows equal the PS2's, 354 carry Golden's retuned values (an intended difference; the PS2 code reads them through the same layout). Whether the table service then re-applies the full 2,560-row bank over `0x79BF10` after this load is the service's ordering question (the overlay carries the widened domain with its own relocation, Gate A in `battle_tables.md`).

## 4. Not verified here

* The order of this load against the table service's overlay application, and the contents of the data after `0x79BF00 + 104,464` in the composed image.
* Which of the 354 changed rows the PS2 code paths of the first scenes touch.
