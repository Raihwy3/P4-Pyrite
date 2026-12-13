# `field/FILTER.FLD` (`DATA/FIELD/FILTER.FLD`): the PS2 field screen-filter table and Golden's near-identical member of `init_free.bin`

Status: **specified and measured; executable model and data table**: `tests/golden_filter_fld_test.py` and `golden-filter-fld-ps2-map.json` (sizes, hashes, record indices and difference counts; no colour data). Notation: addresses are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: the loader `0x1605A0` (source `fldSky.c`), the grid builder `0x1604A0`, the mode dispatch `0x160720`, the grid draw `0x160980..`, the record setter `0x16149C` and getters `0x161484`, `0x1614D0`), the owner's PS2 image (DATA volume, `FIELD`) and the Golden install (`init_free.bin`, member `field/FILTER.FLD`, byte-identical in `data.cpk` and `data_e.cpk`; also the Golden Windows image, which names `field/FILTER.FLD` in two code sites).

## 1. What the PS2 does with it

| Step | Where | What |
|---|---|---|
| Boot | init chain `0x101210` -> `0x1605A0` (`fldSky.c`, assert lines `0xEE`/`0xF4`) | allocates the `0x12400`-byte buffer (kept in `gp-0x4D50`), `H_Cdvd_AcquireDirectory("field/FILTER.FLD", 0)` (string `0x5F1200`; kind **0** = one plain file), `0x456150` (`ReadSync`), copies **exactly `0x12400` bytes** from the file data (`+0x110` of the handle) into the buffer, destroys the handle (`0x454BD0`), then runs `0x1604A0` to build the screen grid table at `0x7E4320` (floats, from the renderer's screen scale). The engine's open is `VOL:FILTER.FLD`, dir `\FIELD\` |
| Use | `0x160720`, `0x160980..`, setter `0x16149C(index, mode)` | the filter in use is a global record index (`gp-0x4D48`); records are addressed **by index with stride 292 (`0x124`)**: `u32 mode` at `+0`, then **72 RGBA words** (a 9 x 8 grid of vertex colours; the code reads words `1, 2, 10, 11` of a record for one cell, so the row stride is 9 words) at `+4`. The mode selects the draw variant (`0x160720`: 0, 1, 2, 3 call `0x3F6440` with `0x44`, `0x48`, `0x42` and `(2, 6)`); the setter can rewrite the mode word of a record at run time. Alpha `0x80` is the PS2's opaque |

File layout (both games): **256 records x 292 bytes = 74,752 B (`0x12400`)**, no header. The file size is the number of bytes copied: a differently sized file would be read short or long.

## 2. The two files (`golden-filter-fld-ps2-map.json`)

| | PS2 | Golden |
|---|---|---|
| size | **74,752 B** | **74,752 B** (`init_free.bin::field/FILTER.FLD`) |
| SHA-256 | `30cd34cf469997975c529f8a9cf06e53dc770b6e425269d46556e41b0d54c725` | `7dd8df0d5ab2b8c76f252d5c500838fd15179ab5d79b4c83917bb700e389c00e` |
| modes | all 0 except record 241 (mode 1) | **identical** |
| all-zero records | 0 | 0, **252, 253, 254, 255** |

**251 of the 256 records are byte-identical.** The five that differ (72 colour words each, modes equal): record **28** is retuned (PS2 reddish-violet `A9 22 22`-class tint, Golden orange `8C 4C 00`-class) and records **252-255** are **all zero in Golden** (PS2: coloured gradients, e.g. `FE F5 F8`, `F5 F6 FC`): Golden dropped those four presets (a zero record draws a transparent grid: no filter).

The earlier name searches looked at cpk entry names only; the member is inside `init_free.bin`, the same container as `field/fld_smap.bin`, `field/noiz.tmx` and the `fldEff_*` textures.

## 3. Verdict

**Route as is: `DATA/FIELD/FILTER.FLD` -> `init_free.bin::field/FILTER.FLD`** (plain kind-0 file; same name, size and layout; any data cpk). No conversion. `tests/golden_filter_fld_test.py::golden_to_ps2_filter` only validates (size 74,752, 256 records, modes 0..3, alpha of every colour word 0, 0x80 or 0xFF) and returns the bytes unchanged. Content fidelity: 251 presets equal the PS2's; filters 252-255 (if a field selects them) and the retuned 28 differ visibly; this is the field-render domain, not a loader question.

## 4. Not verified here

* Which field ids select records 28 and 252..255 (the setter's callers).
* The meaning of mode 2 and 3 (neither file uses them except through the setter).
