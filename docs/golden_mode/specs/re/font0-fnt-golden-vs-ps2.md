# `font/font0.fnt` (`DATA/FONT/FONT0.FNT`): the PS2 font reader, both files, and the adaptation of Golden's font

Status: **specified and measured; executable model and data table**: `tests/golden_font0_test.py` and `golden-font0-ps2-map.json` (sizes, hashes, header fields, glyph statistics; no glyph bitmaps). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: the font init `0x271860`, `frFontSlotLoad` `0x2716B0`, the glyph path `0x271FC0`, the decoder setup `0x26E1A0` and run `0x26E1E0`), the owner's PS2 image (DATA volume, directory `FONT`) and the Golden install (`init.bin::system/font/font0.fnt` of `data_e.cpk` and `data.cpk`). The Golden side of the format is [text.md](../../text.md) ("Font container") and `src/platform/golden/golden_font.c`.

## 1. What the PS2 does with it

| Step | Where | What |
|---|---|---|
| Boot | init chain, font init `0x271860` (assert line `0x265`; string `font/font0.fnt` at `0x63BC10`, address `0x2718B4`) | `H_Cdvd_AcquireDirectory("font/font0.fnt", 0)` (kind **0** = one plain file), `0x456150` (`ReadSync`), no destroy; `0x455F70(name)` returns the payload (**by name**); `0x2716B0(slot 0, 0, data)` |
| Slot load | `frFontSlotLoad` `0x2716B0` | slot table `0x881630` (9 slots of 0x20 bytes; only slot 0 is loaded). Reads **only**: u32 at +0 (0x20) plus **byte +0xA** (palette blocks) x 0x40 = block start; if **byte +0x16** (metrics flag): u32 length + data (slot +8/+0x10), then the aux block the same way (+0xC/+0x14); then the **map** (slot +0x18) of **u16 +0xE (glyph count) x 4** bytes, and the compression section (slot +0x1C) right after it. It never reads the cell size, the packed size or the compression header's sizes |
| Glyph | `0x271FC0` (assert line `0x526`) | allocates a **0x200-byte** glyph buffer (`0x271FE0`), `0x26E1A0(compression, &ptrs)` takes the tree/positions/bitstream pointers from the compression header (+0, +4, +0x18), `0x26E1E0(buffer, glyph, compression, ptrs)` decodes the bit run `[positions[g], positions[g+1])` (LSB first, tree of 6-byte records, leaf = word at +2 is 0, byte at +4) and **returns however many bytes the run produces, with no bound against the buffer**; `0x2761F0` then builds the glyph node from the 512 bytes |

Both game files use the **same FNT container**: header 0x20, a 16-entry 64-byte palette block, metrics (`left, right` signed byte pairs per glyph), an empty aux block, a 4-byte zero map per glyph, the compression section (32-byte header `{0x20, tree bytes, bitstream bytes, total bits, packed bytes per glyph, glyph count + 1, positions bytes, glyph count x packed bytes}`, tree, positions, bitstream).

## 2. The files (`golden-font0-ps2-map.json`)

| | PS2 `FONT0.FNT` | Golden English | Golden Japanese |
|---|---|---|---|
| size | 62,642 B (SHA-256 `2a3121f555518968ff68a3ade967fca6a47462bfcc242eb892aab9d77813be35`) | 2,418,552 B (`9e97ed18943c7972cd0bad84803e942e0551c91c9998489bc319a5980bd0bcab`) | 2,376,930 B |
| glyphs x cell | 504 x 32 x 32 (512 packed bytes) | 3,709 x 64 x 64 (2,048 packed bytes) | 3,619 x 64 x 64 |
| tree / bitstream | 482 records / 54,570 B | 454 records / 2,378,596 B | |

`FONT1.FNT` (23,040 B, 220 glyphs of 32 x 32) is in the PS2 image but **no code refers to `font/font1.fnt`** (slots 1..8 stay empty at boot); Golden has no counterpart. The 64-byte palette is **identical** in all of them (index 0 transparent, 1..15 a grey ramp `0x10*i` with alpha `0x80`).

* **The Golden file cannot be fed to the PS2 reader as is.** The slot load would accept it (it reads only the fields above), but the first glyph decode produces **2,048 bytes into the 0x200-byte buffer**: a heap overrun, and the PS2 renderer assumes 32 x 32 cells.
* **Index layout agrees.** Contact sheets of PS2 glyphs 0..447 against Golden's (downscaled) show the **same character at the same index** for the whole range both fonts fill: `code - 0x20` for printable ASCII, then hiragana, katakana, punctuation and the JIS symbol block (to index ~339). Golden has ink at 340..387 (Greek) and a few more at 462..501 where the PS2 file is blank. The PS2's 504 indices are therefore a prefix of Golden's 3,709 (3,619 Japanese).
* **Background index differs:** PS2 glyphs use 0 (transparent) for the background; Golden glyphs use **1** (the palette's first opaque entry) and have no 0 pixels in letters.
* **Metrics** are in cell pixels: Golden's are about twice the PS2's (ASCII widths 1.8 to 3.1 times: the typeface is wider as well).
* Golden's glyphs **above index 503** (3,205 English, 3,115 Japanese: accented Latin, the extended character pages) have no PS2 index: the PS2 text engine cannot address them.

## 3. Verdict

**Stage A: serve the PS2 key `DATA/FONT/FONT0.FNT` with a synthesized, PS2-shaped font converted from Golden's glyphs 0..503; Golden's added text needs the native font path.**

`tests/golden_font0_test.py::golden_to_ps2_fnt(golden)` is the reference model:

1. Parse Golden's `system/font/font0.fnt` (the language the install uses); require 64 x 64 cells, at least 504 glyphs and the shared palette.
2. For glyph `g` in `0..503`: decode (`decode_glyph`), downscale 2 x 2 -> 1 (`downscale_glyph`: average the ink `value - 1`, rescale 0..14 to 0..15, background 1 -> 0), pack 4-bit pixels low nibble first (512 bytes).
3. Metrics: `left // 2`, `(right + 1) // 2` per glyph.
4. Write the PS2 layout: the same header fields (cell 32, packed 512, glyph count 504, palette block byte 1, metrics flag byte 1; the u32 at +4 as measured in both files: file size - metrics bytes - 7; unread by the PS2), the shared palette, the metrics block (1,008 bytes), an empty aux block, a zero map (2,016 bytes), and the compression section with a **flat 8-level code tree** (255 internal + 256 leaves, an 8-bit symbol coded MSB first: no entropy coding, 4,096 bits per glyph, ~258 KB of bitstream, ~264 KB file). The compression section lands at exactly the offset of the real PS2 file (3,128), `ps2_slot_layout` models the loader's arithmetic.
5. The buffer must live for the whole run (the font stays registered).

What this means for Golden's text: through the PS2 engine, **only characters whose glyph index is below 504 can be drawn**, in a 32 x 32 downscale of Golden's art (ASCII, kana, JIS symbols; Golden's Greek at 340..387 included): enough for the boot, menus and the PS2-code text paths fed with PS2-compatible codes. Golden's added characters (accented Latin, the extended pages, 3,205 English glyphs) and its native-resolution 64 x 64 rendering belong to the **native font path** that already exists as `p4_golden_font_open`/`p4_golden_font_glyph` (M9 T0, the `pending:BMD-T0-native-font-binding` boundary): that path reads Golden's own file and glyph codes and must not go through the PS2 glyph cache. A faithful Golden text engine uses the native path for everything; the conversion exists so that the PS2 guest keeps running while that path is not bound.

## 4. Not verified here

* No witness: the converted font has not been loaded by the engine; the decoder model follows `0x26E1E0` statically.
* The visual quality of the 2 x 2 average and of the background remap (1 -> 0, `(v - 1) * 15 / 14`) on the PS2 renderer, and whether the PS2 text code looks glyph indices up beyond the file's count (the model supplies exactly 504).
* The PS2 meaning of the u32 at header +4 and of compression header +0xC (it equals the bit count of the stream, measured in both files).
* First checks in the boot witness: `FONT/FONT0.FNT` opens and ends (no `not found` loop), the next boot hit appears, and a text draw of ASCII renders without a heap fault.
