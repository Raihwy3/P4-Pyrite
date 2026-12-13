# The map UI sprites: `smap/i_mini_map01.spr`, `smap/fld_map_01.spr`, `smap/symbol/smap_p.tmx`

Status: **specified and measured; executable model, shell builder and data table**: `tests/golden_minimap_spr_test.py` and `golden-minimap-spr-ps2-map.json` (sizes, hashes, table shapes, sprite rectangles and texture sizes only; no retail bytes). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`, RomWright decompiles of `0x2AC400`, `0x2B07A0`, the SPR object loader `0x46AEA0`/`0x46AB90` and the SPR draw `0x46B380`), the owner's PS2 image (`DATA/SMAP/`) and the Golden install (`data_e.cpk` -> `init_free.bin` members `smap/i_mini_map01x2.spr`, `smap/fld_map_01.spr`, `smap/symbol/smap_p.tmx`).

## 1. What the PS2 reads

The map UI task `0x2AC400` (assert file `y_smap.c`, state byte at +4):

| State | What |
|---|---|
| 0 | `0x46AEA0("smap/i_mini_map01.spr")` and `0x46AEA0("smap/fld_map_01.spr")`: SPR objects created **from disc files by path** (so the keys are `VOL:I_MINI_MAP01.SPR` and `VOL:FLD_MAP_01.SPR`, dir `\SMAP\`; a failed create asserts at lines `0x93`/`0x95`, a no-op in retail) |
| 1 | waits for both objects (`0x46A750`: SPR state 5) |
| 2, 3 | `H_Cdvd_AcquireDirectory("smap/symbol/smap_p.tmx", 0)`, then `0x4667D0(0, "smap/symbol/smap_p.tmx")` (texture upload by name) |
| 4 | polls the upload (`0x4669D0`), releases the file, returns -1 (done) |

The SPR object state machine (`0x46AB90`, see [btlpanel-bin-golden-vs-ps2.md](btlpanel-bin-golden-vs-ps2.md) section 1) takes the **texture and sprite counts from the header halfwords at +0x14/+0x16**, reads the 8-byte table entries sequentially from +0x20 (word 1 = member offset), uploads each texture with the TMX parser `0x464100` (which does **not** read the halfword at +2, the "doubled" flag) and copies each sprite entry (0x80 bytes). The draw `0x46B380` reads from a sprite entry only: the mode word **+0x18** (bit 0 and bit 1 swap/flip the texture coordinates, bit 3 selects the colour scaling), +0x2C (blend bits 1, 2), +0x44/+0x48 (offset), **+0x54..+0x60 (rectangle)**, +0x64..+0x73 (four corner colours), +0x74/+0x76 (size override). Bit 2 of the mode word (the value 4) is not read there. The mini-map objects are drawn by the map UI code with fixed sprite indices.

## 2. `smap/symbol/smap_p.tmx`: identical

2,112 bytes in both games, **byte-identical** (a 32 x 32 8-bit TMX0). Route as is.

## 3. `smap/fld_map_01.spr`: same shape, route as is

PS2 `FLD_MAP_01.SPR` and Golden `fld_map_01.spr` are **both 28,896 bytes** (SHA-256 `034869cee50d3aeb3b147a6203f472b23e050f82ac0465203e39321556dc1929` / `f37b1f63375930a85a6a30d8e22161e9d3974ad9e5e92b8af61cf32cd1e3c40b`), SPR0 with **4 textures** (128x128 4-bit, 64x64 8-bit, 128x64 4-bit, 128x128 4-bit, none doubled) and **20 sprites**; the **texture bytes are identical**, every sprite has the same texture index and rectangle. **33 bytes differ**, all in sprite entries and the header size word:

* the header size word at +0x10 (220 vs 212);
* the **mode word +0x18** of 10 sprites (0, 1, 3, 4, 5, 6, 8, 9, 10, 11): PS2 `4/5/6/7` against Golden `0/1/2/3` (bit 2 cleared; the flip bits 0 and 1 are the same); the other ten sprites carry 4 in both;
* bytes in the non-drawn range `+0x0C..+0x13` of 13 sprites (3-6, 10-13, 15-19; the PS2 values look like leftover tool data: `22/26/54`, pointer-like words such as `0x429A30`; Golden's are `134`/`0`, or other leftovers).

`compare_pass_through` in the test proves the draw cannot tell the files apart: same table shape, same texture index/rectangle, identical draw-read fields, mode words equal outside bit 2. Verdict: **route as is** (the SPR family pass-through check passes for this file; no conversion). Caveat: only `0x46B380` was searched for readers of the mode word; if another reader tests bit 2 the two files would differ there.

## 4. `smap/i_mini_map01.spr`: re-authored, serve a shell

| | PS2 `I_MINI_MAP01.SPR` | Golden `i_mini_map01x2.spr` |
|---|---|---|
| size | 17,680 (SHA-256 `b821aaf66fd360e29ce205b9e053364dd8c7df5c4a27d8103b8947bc58a2a698`) | 273,696 (SHA-256 `af495b3192b46a9bc16d6dc17fde56794fe89e82e725b74c472653da793ca17a`) |
| textures | **3**: 128x128 4-bit, 64x64 8-bit, 64x64 4-bit | **4**, all **doubled** (flag 1): 384x384 4-bit, 256x128 8-bit, 512x128 4-bit, 512x512 4-bit |
| sprites | **14** | **13** |
| frame | sprites 0..3 = the same 89 x 87 rectangle on texture 0 with the mode words 4, 5, 6, 7 (the four flipped corner variants of the map frame) | sprite 0 = one 192 x 192 rectangle on the 384 x 384 texture (modes 5, 6, 7 are empty rectangles) |
| other sprites | texture 1: ten small rectangles (up to 31 x 30), texture 2: one 41 x 39 | texture 1: five rectangles of 22..32 pixels, texture 2: two banners (152 x 26 and 212 x 37), texture 3: a 201 x 153 panel, one empty |

Different count, different texture set and sizes, different rectangles, and doubled textures that the PS2 sprite code would draw from the wrong quarter: **no sprite-level mapping** (the same finding as the battle panel: a re-authored UI that the native owners draw). Serving Golden's file as is would also overrun nothing (the SPR object reads sizes from the header) but would draw garbage. Verdict: **stage-A shell**: `blank_minimap_spr(shape)` writes a valid SPR0 with the **PS2 table shape**: the 3 PS2 textures (same size and psm, transparent) and the 14 PS2 sprite entries (texture index, rectangle and mode word from the data table), **17,648 bytes** (SHA-256 `cd56d7fce9a2f3f5c3591fc5b5953317af3f9a5abde55aaa2effbb0dbbbe6e45`). Because the shell keeps the PS2 rectangles and flip words, the map UI code lays out exactly as on the PS2; the art is transparent (a labelled stage-A deviation: no minimap graphics until the SPR owner, M8g, provides the Golden-art mapping).

## 5. First checks in the boot witness

1. `READ END = ##VOL:\SMAP\I_MINI_MAP01.SPR##`, `FLD_MAP_01.SPR`, `SMAP\SYMBOL\SMAP_P.TMX` (all already seen with the zero stub / as is), the task returns -1 and the field proceeds.
2. No `pending:` stop from the SPR objects; the map UI draws an empty frame.

## 6. Not verified here

* No witness of the shell or of the as-is `fld_map_01.spr` on screen.
* Which sprite indices the map UI draws (the shell has all 14 PS2 entries, so any index it can use exists).
* Any reader of the sprite mode word's bit 2 outside `0x46B380`.
