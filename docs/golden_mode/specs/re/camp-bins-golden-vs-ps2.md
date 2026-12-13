# `camp/icon.bin` and `init/camp.bin` (`DATA/CAMP/ICON.BIN`, `DATA/INIT/CAMP.BIN`): the two PS2 camp resources Golden has no same-named member for

Status: **specified and measured; executable models, two synthesizers and a data table**: `tests/golden_camp_bins_test.py` (`synthesize_camp_icon_bin`, `synthesize_init_camp_bin`) and `golden-camp-bins-ps2-map.json` (sizes, hashes, member names, SPR table counts, the icon's structural fields; no media bytes). Notation: addresses are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: the camp menu task `0x2A4B10`, its close `0x2A4CB0`, the save writer `0x4647C0`, the cmpMain task `0x12D190` created by `0x12D320`, the SPR object constructor `0x46B000`, the cdvd name lookup `0x455F70`), the owner's PS2 image (DATA volume) and the Golden install (`init_free.bin::init/camp.arc`).

## 1. `CAMP/ICON.BIN`: the PS2 memory-card save icon

| Step | Where | What |
|---|---|---|
| Load | camp menu task `0x2A4B10`, state 4 (the call `0x2A4BA0`) | `H_Cdvd_AcquireDirectory("camp/icon.bin", 1)` (string `0x63ED38`, assert line `0x47E`; kind **1** = archive), handle kept at task `+0x3A4`; state 4 waits `0x4553C0` (ready) before going on. **Not at boot**: it is read when the camp menu opens |
| Use | the save writer `0x4647C0` (called from the camp save screen `0x2A34E0` at `0x2A3528`), code `0x465124..0x465168` | formats the memory-card path `"BASLUS-21782Save%d/icon.ico"` (`0x712840`), then `0x455F70("camp/icon.ico")` returns the member payload **by name** (string `0x712880`, case-insensitive, base name `icon.ico`) and size, and `0x432288` writes them to the card folder next to `icon.sys` (`0x712860`). The bytes are never interpreted by the game |
| Close | `0x2A4CB0` | `0x454BD0` destroys the handle |

PS2 file: **54,080 B**, archive kind 1 (0x100 entry headers, 0x40 payload alignment, terminator at 53,824) with **one member `icon.ico`, 53,542 B**: a PS2 save icon (not a Windows icon): `{0x10000, 1 shape, texture type 0xF, f32 1.0, 984 vertices}`, 984 x 24-byte vertices (8 position, 8 normal, 4 uv, 4 colour), the animation block at 23,636 (`{1, frame length 101, 1.0, 1, 1 frame}` + one frame with one key), then `u32 29,866` and an RLE texture that decodes to exactly 16,384 halfwords (128 x 128, 16 bit) and ends at the end of the file. `tests/golden_camp_bins_test.py::parse_ps2_icon` decodes all of it and, on the real file, reproduces these numbers.

**Golden has no counterpart.** There is no `camp/icon.bin`, no `icon.ico` and no `icon.sys` member in any data cpk or in `init.bin`/`init_free.bin` (Golden's saves are Steam files, not memory-card folders). The port's own memcard layer is the consumer: `src/platform/memcard/save_import.c` accepts a save only with a non-empty `icon.ico` and a `PS2D` `icon.sys`.

**Verdict: synthesize** (there is nothing to convert, and the real PS2 icon is a PS2 asset that is not reproduced): `synthesize_camp_icon_bin()` returns the PS2 archive with one member `icon.ico` = a **minimal structurally valid PS2 icon** (one shape, one triangle, one animation frame, a solid opaque black 128 x 128 texture as one RLE run: **136 bytes**, archive 704 bytes). The PS2 code only copies the bytes into the save folder, so any non-empty member works for the engine; the minimal icon keeps an exported save importable by the PS2 tooling. Labelled deviation: the memory-card icon of a Golden-mode save is a blank black triangle. Not verified: that a PS2 browser renders the synthetic icon (the format was decoded from the real file; no hardware was used).

## 2. `INIT/CAMP.BIN`: six SPR0 sprite sets, loaded once and found by name

| Step | Where | What |
|---|---|---|
| Create | `0x12D320` (task table pointer `0x5E46D4`, priority 0xF, run function `0x12D190`, source `cmpMain.c`) | a 0x38-byte task state; the six names are stored at `+4..+0x18`: `c_equip_01.spr`, `c_equip_help_02.spr`, `c_tittle_01.spr`, `c_top_01.spr`, `fld_01.spr`, `noiz.spr` (strings `0x5E5830, 0x5E5850, 0x5E57F0, 0x5E5810, 0x5E5870, 0x5E5880`, each `init/<name>`) |
| State 0 | `0x12D1F8` | `H_Cdvd_AcquireDirectory("init/camp.bin", 1)` (string `0x5E58A0`, assert lines `0x2F8/0x2F9`; kind **1**) |
| State 1 | after the ready test | for i in 0..5: `0x46B000(names[i])` (an SPR object whose payload pointer is `0x455F70(name)`, **by name**; assert `0x30C` is a no-op in retail) |
| State 2 | | all six objects must report ready (`0x46A750`); then `0x454BD0` destroys the archive handle (the objects point into the cached members) |

Other tasks then find the objects by name (`0x46A770("init/c_top_01.spr")` at `0x635CE0`, `init/noiz.spr` at `0x63BFB0`, `init/c_equip_01.spr` / `init/c_equip_help_02.spr` at `0x63FB50`, `0x63FB90`, `0x641B30`; the battle panel task finds `c_equip_01`, `c_equip_help_02`, `c_top_01`, `noiz` the same way, see `btlpanel-bin-golden-vs-ps2.md`).

PS2 file: **535,168 B**, archive kind 1 (terminator at 534,912), 6 members in the table order, all SPR0:

| Member | Size | Textures | Sprites |
|---|---|---|---|
| `c_equip_01.spr` | 53,184 | 6 | 98 |
| `c_equip_help_02.spr` | 253,200 | 21 | 208 |
| `c_tittle_01.spr` | 56,176 | 3 | 33 |
| `c_top_01.spr` | 101,600 | 4 | 76 |
| `fld_01.spr` | 60,112 | 11 | 38 |
| `noiz.spr` | 8,912 | 1 | 4 |

(46 textures, 457 sprites.) **Golden has none of these names.** Its camp pack is `init_free.bin::init/camp.arc` (PAK v2, 46,494,356 B in `data_e.cpk`, 12 members): `c_main01x2.spr` (41,443,072 B, **32 textures, 844 sprites**), `mswx2.spr` (1 / 13), `p4p_com02x2.spr` (2 / 27), `calender.spr` (1 / 26), `event_skip.spr` (5 / 15), `keyboard.spr` (3 / 113), five `.ctb` tables and `campx2.plg`. The camp art was re-authored at doubled resolution and merged into one atlas: the 457 PS2 sprite slots have no named Golden source, and which Golden sprite answers which PS2 slot is the SPR family's question (M8g: sprite-by-sprite mapping of `c_main01x2.spr`), not a container question.

**Verdict: stage-a stand-in now, real mapping with the SPR family.** `synthesize_init_camp_bin()` writes the PS2 archive with the six names in PS2 order, each a **valid blank SPR0 with the PS2 table shape** (the same shell as `golden_to_ps2_btlpanel`'s `blank_spr`: transparent 16 x 16 4-bit textures, 1 x 1 sprites): the cmpMain load completes (all six names resolve, the object state machines reach ready), every sprite slot the UI addresses exists, and nothing visible is drawn from them. `ps2_camp_load` models state 1 and refuses an archive missing any of the six names (a missing member would give a null payload to the object). Labelled deviation: camp menu, title menu icons (`c_tittle_01`), the equipment screens and the battle panel's common sprites are blank until the SPR mapping lands. This interacts with the asset-family gate (SPR requests by name are refused): the six sprites are **members of an archive**, so the gate does not see them.

## 3. SHA-256 of the measured files

| File | SHA-256 |
|---|---|
| PS2 `CAMP/ICON.BIN` (54,080 B) | `6078241c260dcb0ca89808a33fba07818e3374da8ea9b0d63ab342d9f64b305f` |
| PS2 `INIT/CAMP.BIN` (535,168 B) | `7107aeee10eb54cf8ce03b487a9bedcc95ef20a9e92d9122b25e90a1dcd93f0f` |
| Golden `init_free.bin::init/camp.arc` (`data_e.cpk`, 46,494,356 B) | `c8560eba9cff9f62ce7f18a097de53d6802512b773d1019137938bc6881e11e9` |

## 4. Not verified here

* The PS2 browser rendering of the synthetic icon.
* Whether Golden-mode saves go through the PS2 memory-card path at all (the writer is reached only from the PS2 camp save screen).
* The sprite-to-sprite map from `c_main01x2.spr` (844 sprites) to the PS2's 457.
