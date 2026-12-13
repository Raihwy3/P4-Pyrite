# Bust-ups (`bustup/bN_M_K.bin`): Golden's RGBA32 portraits as the PS2 portrait loader's 8-bit BINs

Status: **measured; formats of both games, the transform between the two canvases, a pure-Python reference converter, tests and a data table**: `tests/golden_bustup.py` (PAK v1 and TMX0 reader/writer, CLUT order, `transform_body`, `quantize`, `golden_body_to_ps2`, `ps2_bin`), `tests/golden_bustup_test.py` and `golden-bustup-ps2-map.json` (populations, name sets, per-character transforms with their fit quality; no pixels). Sources: the PS2 executable (`SLUS_217.82`, SHA-256 `f90675b8a38138ddb5dc5cdf641550f41800fcb86bb499c586073e964fb41836`: `fclBankSlotConfigure`, the bank display draw `FUN_00103510..`, the strip table `0x5DD610`), the PS2 disc (844 `BUSTUP/*.BIN`) and the Golden install (`data.cpk::bustup/*.bin`, 1,010 files; the TMX/PAK containers decoded by the reference). Notation: addresses and offsets are hexadecimal unless a value is a plain count or size.

## 1. What stopped the boot

The first event asks `DATA/BUSTUP/B33_1_0.BIN` (the Velvet Room portrait: Igor). The stage-A VFS served Golden's file as it is (5,243,084 bytes) and the PS2 loader crashed (write to null). Golden's file is **not shaped like the PS2's in three ways**: a different container (**PAK v2**, a counted directory with 32-byte names and no padding; the PS2 reads **PAK v1**), a different texture format (**RGBA32, 1024 x 1024**; the PS2 wants **8-bit with a CLUT, 512 x 256**) and a different canvas (the same portrait framed on 1024 x 1024). The route below converts a Golden bust-up into the PS2's shape at serve time; names map by identity.

## 2. The PS2 side

* **Name and request**: `fclBankSlotConfigure(bank, firstId, secondId, thirdId)` formats `bustup/b%d_%d_%d.bin` (format string `0x5DD6C0`) from three ids: N = the character, M = the expression/outfit, K = the variant (`b33_1_0`: character 33, set 1, variant 0). The file is read through the CDVD layer (`DATA/BUSTUP/B33_1_0.BIN` on the PS2 volume; the VFS maps `BUSTUP/BN_M_K.BIN` to Golden's lower-case `bustup/bn_m_k.bin`).
* **Container**: PAK v1: entries of `{name[252], u32 size}` then the payload padded to 64 bytes, ended by a zero header; members `b<N_M_K>.tmx` (body) and, optionally, `m<N_M_K>.tmx` (strip). A two-member file is 166,784 bytes = `256 + 132,160 + 256 + 33,856 + 256`; a body-only file is 132,672 bytes.
* **TMX0** (every member of the 844 files has the same header tail): `u16 2, u16 0, u32 file size, "TMX0", u32 0`, then `u8 palette count (1), u8 palette format (0), u16 width, u16 height, u8 pixel format 0x13 (8-bit, 256-entry CLUT), u8 0`, the bytes `00 00 00 FF` and zeros to 0x40; then **1,024 bytes of CLUT** (RGBA, **GS alpha: 0x80 = opaque**, entries in the **CSM1 order**: within every block of 32, entries 8..15 and 16..23 are swapped, `(i & 0xE7) | ((i & 8) << 1) | ((i & 0x10) >> 1)`), then `width x height` index bytes in row order. Body 512 x 256 = 132,160 bytes; strip 512 x 64 = 33,856 bytes.
* **Draw** (the bank display, `fclBank*`): a quad of `512 x 256` (times the slot scale) centred at `(256 + x, 128 + y)` shows the **body**. The **strip** (`m`) is the blink/talk overlay: when the file has two members (`entryIndex >= 2`) and the slot is fully opaque and active, the 512 x 64 strip texture is drawn over the body at **body row `stripOffset`**, `stripOffset` = **62 (`0x3E`) for every portrait** (the table at `0x5DD610` has a single exception row, `(2, 1, 1) -> 62`, the same value); a six-phase tick table (`0x5DD680`) toggles it. **A body-only file is valid** (four PS2 files are: `B4_26_1..4`): there is simply no overlay.
* **Population** (map `ps2`): 844 files; **838** are `b` 512 x 256 + `m` 512 x 64, 4 body-only, 2 with a 512 x 512 body (`B0_0_0`, `BUST_0_0_0`).

## 3. The Golden side

* **Container**: PAK v2: `u32 count, then {name[32], u32 size, payload}` per member without padding: `b33_1_0.tmx` and `m33_1_0.tmx`.
* **TMX0**: the same header with palette count 0, **pixel format 0 (RGBA32, no CLUT; the alpha byte uses the same GS convention, `0x80` = opaque: the maximum in the files is 128)**: `b` 1024 x 1024 = 4,194,368 bytes, `m` 1024 x 256 = 1,048,640 bytes. File size **5,243,084** for 1,008 of the 1,010 files (map `golden.by_size`); the two others are `b0_0_0` (1,181,900) and `b14_6_0` (2,097,356; 8-bit bodies).
* **Names** (map `names`): 782 names exist on both sides, 62 only on the PS2 disc (never requested by Golden's scripts), **228 only in Golden**: a Golden script that asks a Golden-only name needs the same conversion (served by name from Golden's file).
* **Same portrait, different canvas**: the art is the same drawing at higher resolution, redrawn on a square canvas. 281 of 473 event scripts have an identical code section in the PS2 disc and the Golden install, so the portrait commands and their position/scale arguments are PS2-unit values for these scripts: the converted portrait must have the PS2's framing.
* **Meaning of the two members**: `b` is the body portrait; `m` is the blink/talk strip (small opaque patches: eyes, mouth) placed on the body at a fixed band, as in the PS2 file.

## 4. The transform

For the 782 shared names the Golden body was fitted onto the PS2 body by maximising the overlap of the opaque silhouettes (alpha > 8) over a scale `s`, and a translation `(tx, ty)` of the PS2 canvas: **PS2(X, Y) = Golden((X - tx) / s, (Y - ty) / s)**. The fit is **very good and per character**: median overlap (IoU) 0.93; the scale is 0.38 to 0.42 (median 0.395), the translation varies from character to character (`tx` 38..83, `ty` -23..-59) but is **the same for all expressions of a character** (b2: 77, 80, 82 at 0.3825; b10: 38, 39, 38 at 0.39; b12: 58 at 0.3925; b5: 58, 55, 60 at 0.395). The Golden bottom edge is cut at row 748 and the PS2's at row 256, which is why the PS2 image shows the top of the Golden body.

`golden-bustup-ps2-map.json` (`transforms`) carries one `(s, tx, ty)` per character id with its fit quality and a default (the median) for a character without a PS2 counterpart; a fixed global transform gives a clearly lower overlap than the per-character one (`global_default_mean_iou` against `per_character_mean_iou` in the map), so the per-character table is used and the default only for ids not in it.

Per-character transform (`by_character` in the map; `default` = `s` 0.395, `tx` 57, `ty` -40, used for an id without a row; fits are in-sample, mean overlap of the per-character rows 0.925 against 0.856 for the single default over the 72 fitted portraits):

| Character id N | Samples | s | tx | ty | IoU (mean of the samples) |
|---:|---:|---:|---:|---:|---:|
| 2 | 3 | 0.3825 | 80 | -31 | 0.91 |
| 3 | 3 | 0.4125 | 56 | -55 | 0.89 |
| 4 | 3 | 0.4025 | 56 | -46 | 0.92 |
| 5 | 3 | 0.3950 | 58 | -38 | 0.94 |
| 6 | 3 | 0.3925 | 72 | -38 | 0.93 |
| 7 | 3 | 0.3975 | 58 | -42 | 0.92 |
| 8 | 3 | 0.3975 | 51 | -42 | 0.92 |
| 9 | 1 | 0.4175 | 52 | -51 | 0.80 |
| 10 | 3 | 0.3950 | 39 | -40 | 0.91 |
| 11 | 3 | 0.3950 | 62 | -40 | 0.93 |
| 12 | 3 | 0.3925 | 58 | -38 | 0.93 |
| 13 | 3 | 0.4000 | 44 | -30 | 0.96 |
| 14 | 3 | 0.3975 | 59 | -42 | 0.94 |
| 15 | 2 | 0.3950 | 59 | -35 | 0.92 |
| 16 | 1 | 0.3875 | 49 | -35 | 0.92 |
| 17 | 1 | 0.3925 | 44 | -35 | 0.93 |
| 18 | 1 | 0.3950 | 54 | -40 | 0.92 |
| 19 | 1 | 0.3725 | 75 | -23 | 0.89 |
| 20 | 1 | 0.3950 | 69 | -40 | 0.96 |
| 21 | 1 | 0.3950 | 57 | -40 | 0.92 |
| 22 | 1 | 0.3950 | 49 | -40 | 0.93 |
| 23 | 1 | 0.3825 | 66 | -23 | 0.92 |
| 24 | 1 | 0.4025 | 56 | -45 | 0.94 |
| 25 | 1 | 0.3925 | 54 | -33 | 0.94 |
| 26 | 1 | 0.4000 | 58 | -37 | 0.94 |
| 28 | 1 | 0.3925 | 51 | -31 | 0.94 |
| 29 | 1 | 0.4025 | 39 | -46 | 0.92 |
| 30 | 1 | 0.4025 | 51 | -46 | 0.93 |
| 31 | 1 | 0.3800 | 50 | -29 | 0.92 |
| 32 | 1 | 0.4000 | 40 | -33 | 0.95 |
| 33 | 1 | 0.4000 | 57 | -41 | 0.95 |
| 34 | 1 | 0.3950 | 43 | -40 | 0.92 |
| 35 | 1 | 0.3825 | 80 | -31 | 0.92 |
| 36 | 1 | 0.4200 | 53 | -59 | 0.89 |
| 37 | 1 | 0.4000 | 57 | -44 | 0.92 |
| 38 | 1 | 0.3950 | 59 | -38 | 0.94 |
| 39 | 1 | 0.3950 | 71 | -40 | 0.93 |
| 40 | 1 | 0.3975 | 58 | -42 | 0.92 |
| 41 | 1 | 0.3950 | 46 | -35 | 0.96 |
| 42 | 1 | 0.3950 | 59 | -35 | 0.92 |
| 43 | 1 | 0.4025 | 57 | -44 | 0.94 |
| 44 | 1 | 0.3925 | 58 | -38 | 0.93 |
| 45 | 1 | 0.3950 | 58 | -35 | 0.93 |
| 46 | 1 | 0.4125 | 33 | -53 | 0.93 |
| 47 | 1 | 0.4025 | 64 | -33 | 0.95 |
| 48 | 1 | 0.3975 | 61 | -58 | 0.99 |
| 50 | 1 | 0.4200 | 62 | -59 | 0.92 |

## 5. The converter (`golden_body_to_ps2`)

1. Read Golden's `b<name>.tmx` (RGBA32, 1024 x 1024).
2. For every destination pixel `(X, Y)` of the 512 x 256 canvas take the box-filtered average of the source around `((X - tx) / s, (Y - ty) / s)` in **premultiplied** space with alpha `a / 0x80` (2 x 2 taps per destination pixel suffice at scale 0.4), outside the source is transparent; un-premultiply and keep the alpha in the GS convention (0..0x80).
3. Quantise to **at most 255 colours plus index 0 = transparent** (median cut over RGBA; a nearest-colour search per distinct colour), store the palette entries with the pixel's **GS alpha unscaled** (a half-covered edge pixel keeps its fraction of `0x80`) and write the CLUT in the **CSM1 order**.
4. Write the TMX0 (header of §2) and wrap it in a **PAK v1 body-only BIN** named `b<suffix>.tmx` (`ps2_bin`): 132,672 bytes, the size and shape of the four PS2 body-only files.
5. **Do not emit the strip** (`m`) *(superseded: [bustup-strip-golden-vs-ps2.md](bustup-strip-golden-vs-ps2.md) finds Golden's own draw rule - the strip starts 200 body texels down for every installed portrait - and adds the strip converter; the paragraph below is the state of this milestone)*. The PS2 draws it at a fixed body row (62), but Golden's strip is placed on Golden's body at a portrait-dependent row (the alignment of the patches against the PS2's own strips gives a start row of 181..216 in Golden body pixels, median 205, i.e. no single rule), and a Golden-only portrait has no PS2 strip to check against. A body-only portrait does not blink or talk: a labelled deviation. (A later milestone can add the strip by aligning the patch footprint; the PS2 loader accepts it at 512 x 64.)

The reference converts the first-event portrait `b33_1_0` in about 5 seconds in pure Python (131,072 destination pixels, 4 taps each, median cut); in the port's C it is milliseconds and the result is cached per name. Measured on `b33_1_0` with the table's row for character 33: silhouette overlap with the PS2's own `B33_1_0` **0.953** (the converted image shows Igor in the PS2 framing; viewed); the colours are Golden's own grading: the mean absolute channel difference to the PS2 portrait on the jointly opaque pixels is 28 of 255.

## 6. Hook for the port

`BUSTUP/BN_M_K.BIN` (any case) -> Golden `bustup/bn_m_k.bin` -> `golden_body_to_ps2` with the transform of character `N` (default row when absent) -> the PS2 body-only BIN. A name Golden does not have (62 PS2-only names) keeps the current transparent PS2-shaped shell. The PS2 loader then sees exactly the shape of a PS2 body-only file (PAK v1, one `b` member, 512 x 256 PSMT8, 1,024-byte CLUT). Everything is derived from Golden's file; no PS2 pixel is used.

## 7. Deviation rows for `golden-stage-a-deviations.md`

* `BUSTUP/*.BIN` are Golden's portraits **scaled to the PS2's 512 x 256 canvas** (about 0.395 x, per-character framing fitted to the PS2 art) and **reduced to 255 colours plus transparent**, body only: no blink or mouth strip. **Replaced by**: the native Golden portrait draw (1024 x 1024 RGBA32 with its strip).

## 8. Not verified here

* **No runtime witness**: that the PS2 loader accepts the converted BIN and draws the portrait in the right place was not run. The positions and scales come from the scripts (identical for 281 of 473 events); where a Golden script supplies other values for a portrait, the framing differs from the PS2's by that amount.
* The quantiser is a plain median cut; no dithering. Edge pixels carry the average alpha of the covering source pixels in the GS convention; the PS2 draw blends with source alpha as for its own portraits.
* The strip start rows of Golden-only portraits and the per-id strip table of Golden's own draw were not decoded.
* The fits cover the characters of the PS2 disc (782 shared names); characters and expressions only in Golden use the default row (or the same character's row).
