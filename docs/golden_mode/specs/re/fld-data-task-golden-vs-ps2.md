# The field data task (`k_fldData.c`): `FLD_SMAP.BIN`, `COMUTBL.BIN`, `ENEMY.BIN`, `DUNGEON.BIN` against Golden's `init_free.bin` members

Status: **specified and measured; executable converter, layout checks and data table**: `tests/golden_fld_data_test.py` and `golden-fld-data-ps2-map.json` (sizes, hashes, counts and structure only; no retail bytes). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`, RomWright decompiles of the task function `0x15D730` and its helpers; assert files `k_fldData.c`, `k_fldNpcTable.c`, `k_enemy.c`), the owner's PS2 image (volume `DATA`, `FIELD\`, `FIELD\TABLE\`) and the Golden install (`data_e.cpk` -> `init_free.bin` members `field/fld_smap.bin`, `field/table/comutbl.bin`, `field/table/enemy.bin`, `field/table/dungeon.bin`).

## 1. What the field data task reads (task function `0x15D730`, state 0, in code order)

| Name | Kind | Use |
|---|---|---|
| `field/base.RMD` | 0 | model from memory, `mdlCreateModelObjectFromMemory(4, 2000, ptr, size)` (the qualified model memory pair of the stage-b2 seam) |
| **`field/fld_smap.bin`** | **1** (archive) | 30 named TMX0 textures, uploaded **by name**: `0x4667D0(0, "field/smapNN[_NN].tmx", ...)` x 30 in state 1 (the name table at **`0x5F0C10`**) |
| `field/script/field.bf` | 0 | copied into a heap block of its own size (DAT_00764374/70) |
| `field/table/dungeon.bin` | 0 | copied to the fixed buffer **`0x7E3720`**; the code asserts `size <= 0xBFF` (line `0xB3`; the assert is a no-op in retail) |
| `sound/v490001.afs` | - | sound bank by name (`0x45B1C0(task, 6, buffer, name)`) |
| `field/fldEff_rainA.tmx`, `rainB`, `tvA`, `tvB` (and the same four names without extension for the texture uploads) | 0 | effect textures |
| `field/script/support.bf` | 0 | copied into a heap block (DAT_0076436c/68) |
| `field/F_ICON01.EPL` .. `03` | 0 | effect packs |
| `field/table/comutbl.bin` (helper `0x15CF70`, assert file `k_fldNpcTable.c`), `field/table/enemy.bin` (helper `0x161510`, `k_enemy.c`) | 0 | **optional**: each helper first tests the file's existence (`0x454570`); an absent file returns handle 0 and the task treats it as loaded (empty table) |

The task waits (state 1) until every handle is ready (`0x4553C0`) and every texture upload is complete, then destroys the archive handles. Upload objects (`0x4667D0`, state machine `0x466E80`, case 0 = `0x3EF740(name)`) tolerate a name that is not found: the texture manager logs a message and the upload completes with a null result; this is how the retail archive works with 6 of its 30 table names absent (section 2).

## 2. `FLD_SMAP.BIN`: container conversion, names unchanged

* **PS2** (49,408 bytes, SHA-256 `e00619d0e44dabd84684dcc8fd4c7ce5a28750de56922aaaf2a9080531d22828`): archive kind 1 (0x100 entry headers, 0x40 payload alignment, terminator at 49,152) of **24** TMX0 members `smap01.tmx` ... `smap14_02.tmx`, all 4-bit (psm 0x14), 32 x 32 (640 bytes) or 64 x 64 (2,176 bytes).
* **Golden** (146,236 bytes, SHA-256 `e4615b5d7d85340f5a20796c8afb8c225d7256cbc457c096c668dd8bf19fbb23`): **PAK v2**, **30** members with the **same names, in the same order as the PS2 name table `0x5F0C10`**; the 24 PS2 names plus `smap10_01.tmx`, `smap12_01.tmx`, `smap13_01.tmx`, `smap13_03.tmx`, `smap14_01.tmx`, `smap14_03.tmx` (the six names the PS2 code requests and its archive lacks). Every member is a plain 4-bit TMX0 (halfword +2 = 0, i.e. **not** a doubled texture): **14 of the 24 common names are twice the PS2 size in both directions** (32 -> 64, 64 -> 128), 10 are the same size.
* **Why a different resolution is harmless**: the draw (`0x17D240` -> `0x14DEF0`) takes the screen size from its arguments and the texture window from a table of **normalized** UVs (`0x5F1970`, e.g. `0.03125 .. 0.59375`, `0.015625 .. 0.859375`); measured: the bounding box of the visible pixels, in normalized coordinates, agrees between the PS2 and the Golden texture for every common name within 0.047 (at most 3 texels of a 64-pixel texture; the worst is `smap02.tmx`, same size, Golden's box 3 texels wider; usually Golden adds one border row/column). `visible_bbox` in the test measures it.

Verdict: **convert the container only**. `tests/golden_fld_data_test.py::golden_to_ps2_fld_smap(golden_pak)` validates the 30 names and order and that every member is a plain 4-bit TMX0 (flag 0, size consistent), then writes the kind-1 archive with the same names and **unchanged payloads**: **153,088 bytes** (SHA-256 `05e9f5da2aad2ed3a0ff427f8f74233ea9faf0400d47cb3836dd0152c571d7b8`). Port: ~25 lines (PAK v2 reader and archive writer exist for BTLPANEL/ICON). Serving the Golden file as is cannot work: the PS2 acquire expects the kind-1 container and the by-name lookup finds nothing in a PAK v2 file; this is why the field task spins in its retry loop.

## 3. `COMUTBL.BIN`: same row layout, more rows - route as is

`k_fldNpcTable.c` (`0x15D000`): the whole file is copied into a heap block of its own size; **row count = file size / 0x84 (integer division)**; rows are 0x84 bytes, row +0 is an s16 id (**-1 = group sentinel**; the loader counts them into DAT_00764388), flag ids are s32 (-1 = unused) at +0x0C/+0x10 (five pairs, stride 8) and +0x34 (twelve), the model reference of the NPC is the halfword pair at +0x68/+0x6A (`mdlFindOrCreateModelObject(type, id)` at `0x15E960`). The only consumer of a row is `0x15E960` through the finder `0x15D310` (it walks a group backwards: day/time/weather masks at +2..+0x0A, the 12 flag slots, then the pair slots).

| | PS2 | Golden |
|---|---|---|
| size | 41,856 (SHA-256 `408be80f08e16ce6835e4e7f1acdae685cc48f5ea7778e6b05d8e73b84eb770d`) | 59,808 (SHA-256 `3873cd5db495e56de86ff5713dd267bee23abe6a96b2b9b20a98b38ec2c87bd4`) |
| rows (size / 0x84) | **317** | **453** |
| tail | 12 zero bytes | 12 zero bytes |
| sentinel rows (-1) | 112 | 131 |
| highest flag id used | 2,731 | 5,690 |

Same record size, same sentinel/tail structure; the first rows differ only in a few retuned fields (row 0: only the u32 at +0x74 differs, 0 -> 0x24; row 1: a new flag id in slot 8 at +0x54 and the same +0x74 change). 20 of the 144 distinct PS2 rows occur unchanged in Golden's file; 244 Golden rows are not in the PS2 file. Because the PS2 loader sizes its block from the file and divides by 0x84, **route `field/table/comutbl.bin` as is**. What this does **not** settle: (a) the meaning of the new/retuned fields (+0x54 gate flags, +0x74); (b) the Golden flag ids up to 5,690 against the flag bit array at `0x79B1CC` (the PS2 code itself tests ids up to at least `0x1470` = 5,232; the extent of the array was not measured) and the Golden flag domain of the BF owner; (c) the NPC model references (+0x68/+0x6A) against the Golden model-name resolver. Those are data/semantics for the gameplay owners, not load blockers.

## 4. `ENEMY.BIN`: same size and layout - route as is

`k_enemy.c` (`0x1615A0`): the whole file is copied to the fixed address **`0x7E7B20`** (no size check; the buffer is 800 bytes in the retail layout); consumers (`0x172E00`, `0x17EA10`, `0x17F490`) address **12 rows of 0x40 bytes as `class * 0x180 + type * 0x40`** (2 classes x 6 types) from `DAT_007643B8`, and one 0x20-byte row at `+0x300` (`DAT_007643BC`, `row * 0x20`). Both files are **800 bytes** (PS2 SHA-256 `9dae675a38998dac45345053f12358023b5216ab4d5de139ba03aaff4f947072`, Golden `e741ac615ea110e4f628595aa67a94926a28618e406106dcb5ef49d25b9b8809`). Rows 0, 4, 5, 6, 10 and 11 are identical; rows 1-3, 7-9 and the tail row carry retuned values (125 bytes, 73 words differ); **every word has the same class (integer, float, zero) at the same position in both files**, so the layout is unchanged. Verdict: route as is (`enemy_same_layout` in the test).

## 5. `DUNGEON.BIN`: same 16-byte rows, 20 appended - route as is

`0x15D730` copies the file to `0x7E3720` (bound `0xBFF` = 3,071 bytes; **Golden's 2,880 fits**); the readers (`0x159A60`, `0x18E810`) address **`row = base + id * 0x10`** (u16 +0, u16 +2, u8 +8, u8 +9, u16 +10; `id` 0x9F is the special last PS2 row and is only compared, not used as a count). PS2 2,560 bytes = **160 rows**, Golden 2,880 bytes = **180 rows**: **158 of the 160 rows are identical at the same index** (rows 6 and 85 are retuned), rows 160..179 are appended (all area byte 9). Layout unchanged, so the table is a superset indexed by the same ids. Verdict: route as is (PS2 SHA-256 `c7791477de2083228776d58e23a101cc0ab3146b0cfbd9eea49779e7965f0843`, Golden `d6bacdc69e0ccc350c7190194cf370108519cc1c824458a2f201f26f2fad59df`).

## 6. First checks in the boot witness

1. `Golden VFS: DATA/FIELD/FLD_SMAP.BIN -> generated ... 153088 bytes`, then `READ END = ##VOL:\FIELD\FLD_SMAP.BIN##` and the 30 uploads; no retry loop.
2. `COMUTBL.BIN`, `ENEMY.BIN`, `DUNGEON.BIN` read once each (already seen: READ END).
3. Not yet reached: the field task's next hits are `field.bf` execution (the BF interpreter commands that the Golden script uses and the table lacks) and `sound/v490001.afs`.

## 7. Not verified here

* No witness of the converted archive; the by-name texture lookup of the port was not exercised.
* The semantics of the changed COMUTBL fields and of the flag ids beyond the PS2 range; whether the guest flag array covers them.
* The role of the enemy rows (only layout and class pattern are compared).
