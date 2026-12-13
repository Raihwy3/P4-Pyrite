# `event/npc_def.dat` (`DATA/EVENT/NPC_DEF.DAT`): what the PS2 reads and how Golden's larger table differs

Status: **specified and measured; executable model and data table**: `tests/golden_npc_def_test.py` and `golden-npc-def-ps2-map.json` (sizes, hashes, counts and per-id flag statistics; no media bytes). Notation: addresses are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: `npcDefInit` `0x231330`, the lookup/name builder `0x231380`, its wrapper `0x231550`, the season helper `0x110D60`), the owner's PS2 image (DATA volume, `EVENT`) and the Golden install (`init.bin`, member `event/npc_def.dat`, byte-identical in `data.cpk` and `data_e.cpk`).

## 1. What the PS2 does with it

| Step | Where | What |
|---|---|---|
| Boot | init chain, `0x231330` (the call right after `iconInit`) | `H_Cdvd_AcquireDirectory("event/npc_def.dat", 0)` (string `0x6358D0`, assert line `0x1A2`; kind **0** = one plain file) and `0x456150` (`ReadSync`). The handle is not destroyed: the file stays in the cdvd cache. The engine's open is `VOL:NPC_DEF.DAT`, dir `\EVENT\` |
| Use | `0x231380(buffer, npc_id)` (only wrapper `0x231550`, called from `0x230B70`) | `0x455F70("event/npc_def.dat")` returns the payload (**by name**); the count is the u32 at +4, rows start at +8 |

Row = **4 bytes `{u16 npc id, i16 flags}`**, searched linearly by id (the first match wins; both files are sorted by id). The header's first word is the payload size after the header (`rows*4`; file size = 8 + payload).

The flags only select a **model variant 1..4** of the NPC. With `f` = the row's flags (a no-match or `f <= 0` leaves the variant 0) and `v` = the low two bits of `0x110D60(month)` (the season helper):

```
a       = (1 if f & 0xC else 0)   if (v & 1)  else  (0 if f & 3 else 1)
variant = 2*a + (2 if f & 0xA else 1)   if (v & 2)  else  2*a + (1 if f & 5 else 2)
```

(exactly as coded at `0x231440`..`0x2314D8`). The result is printed with `sprintf` into the caller's buffer: `"%snpc/n%d_%d.RMD"` (format `0x6358F0`) for ids below `0xC50`, `"%snpc2/n%d_%d.RMD"` (`0x635910`) for ids from `0xC50`, with the model directory prefix, the id and the variant. Only flag bits **0..3** are read.

## 2. The two files (`golden-npc-def-ps2-map.json`)

| | PS2 | Golden |
|---|---|---|
| size / header | 1,284 B; `{1276, 319}` | 1,508 B; `{1500, 375}` (the 224 extra bytes are 56 extra rows) |
| SHA-256 | `7993a75352441a44f880b3bd8822d02bf4a448a34bacc725afe18ee4af71e456` | `9a139fed1aa3e584e812654023df937eaf5bcc562fef64a6a4042f5be38a7885` |
| flag values | 5 (194 rows), 15 (81), 10 (44) | 5 (195), 63 (67), 10 (36), 15 (34), 42 (21), 21 (11), 48 (5), 20 (5), 53 (1) |

* **Same row layout, same sort order.** All 319 PS2 ids are present in Golden.
* **The low four bits are identical for all 319 shared ids**, so the PS2 name builder selects exactly the same model variant for every PS2 NPC in every season. Golden only adds bits 4 and 5 (110 rows, e.g. 15 -> 63, 5 -> 21, 10 -> 42): bits the PS2 never reads.
* **56 Golden-only NPC ids** (e.g. 79, 163, 164, 170, 175, 261, ..., 1593, 1594, 2251, ..., 17851; 11 of them at or above `0xC50`): the PS2 would build `npc/n<id>_<variant>.RMD` paths for them like for any other id; whether that model exists and loads is the model domain (M8c), not this file.
* **5 Golden-only rows have flags 48** (ids 175, 464, 564, 661, 1031): low nibble 0, so `f > 0` passes and the variant follows the season: `[4, 2, 3, 1]` for `v` = 0..3 (all four variants are reachable): defined behaviour, a content difference.
* No row has `f <= 0` on either side.

## 3. Verdict

**Route as is: `DATA/EVENT/NPC_DEF.DAT` -> `init.bin::event/npc_def.dat`, no conversion** (plain kind-0 file; no container to rewrap; the key is looked up by name `event/npc_def.dat`). The PS2 reader takes the row count from the file's own header, so 375 rows work as 319 do. Content fidelity: for every NPC the PS2 data knows, the model variant chosen is exactly the PS2's; the 56 extra rows are unreachable unless a Golden script refers to those ids. `tests/golden_npc_def_test.py::ps2_variant` models the selection, `ps2_model_path` the name; run on the real files it asserts the equality for all shared ids, all seasons.

## 4. Not verified here

* What `0x110D60` returns per month (only its bits 0 and 1 are used; the model treats `v` as an input 0..3).
* The `0x230B70` caller's use of the built name (it is the NPC model loader).
