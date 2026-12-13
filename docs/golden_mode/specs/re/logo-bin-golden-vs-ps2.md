# `title/logo.bin` (`DATA/TITLE/LOGO.BIN`): the PS2 boot logo archive and Golden's larger, renamed logo set in the same container

Status: **specified and measured; executable model, stand-in synthesizer and data table**: `tests/golden_logo_bin_test.py` (`ps2_logo_load`, `synthesize_logo_bin`) and `golden-logo-bin-ps2-map.json` (sizes, hashes, member names and TMX header fields; no pixels). Notation: addresses are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: `logoDraw.c`, task state machine around `0x12BBC0..0x12BF90`, the TMX upload `0x4667D0`, the cdvd name lookup `0x455F70`), the owner's PS2 image (DATA volume, `TITLE`) and the Golden install (`data.cpk`, `title/logo.bin`; `data_e.cpk` has no such member).

## 1. What the PS2 does with it

The first scene after the sound start-up: the **logo screen** (`logoDraw.c`).

| Step | Where | What |
|---|---|---|
| Load | `0x12BC38` | `H_Cdvd_AcquireDirectory("title/logo.bin", 1)` (string `0x5E5760`; kind **1** = archive); the ready test `0x4553C0` at `0x12BC48` |
| Textures | `0x12BCC8`, `0x12BD64` | `0x4667D0("title/atlus_logo01.tmx")` (string `0x5E5770`) and `0x4667D0("title/cri_logo01.tmx")` (string `0x5E5790`): the texture upload takes the member **by name** from the cache (a missing name is a null payload for the TMX parser) |
| Draw | `0x122640`, `0x122520`, `0x122720` | the two logos are drawn as textured sprites in turn; the archive handle is kept for the screen's lifetime |

## 2. The two files (`golden-logo-bin-ps2-map.json`)

| | PS2 | Golden `data.cpk` |
|---|---|---|
| container | archive kind 1 (0x100 headers, 0x40 alignment, terminator at 295,680) | **the same form** (parsed by the same reader) |
| size | **295,936 B**, 2 members | **4,194,432 B**, 5 members |
| SHA-256 | `b7be7d21ed0f256c3fef247d47db1044339a087ce1a8a61f0e026181615e1324` | `02a14963252482c2c68f503d7f86b1a3089efb1d722f155d872340bbb233fba5` |
| members | `atlus_logo01.tmx` (32,896; **512 x 128**, 4-bit psm `0x14`), `cri_logo01.tmx` (262,272; **1024 x 512**, 4-bit) | `atluslogo.tmx`, `crilogo.tmx`, `p_logo_vita.tmx` (each 1,048,704; **2048 x 1024**, 4-bit, TMX flag 1 = doubled), `caution_vita.tmx` (2,176; 64 x 64), `P_studio_logo.tmx` (1,044,608; 1920 x 1088) |

**No PS2 name exists in Golden.** The logos are different artwork on a 2:1 canvas: the Golden ATLUS logo occupies 747 x 223 pixels of the 2048 x 1024 canvas (aspect 3.35, black opaque background), the PS2's 383 x 96 of its 512 x 128 (aspect 4.0); the Golden CRI logo is a 484 x 485 square, the PS2's fills its 1024 x 512 canvas. A crop-and-scale adapter would distort one axis of the ATLUS logo and re-compose the CRI one; Golden's own boot (logos, studio logo, platform notices) is a different sequence, and the title subsystem is replaced in Golden.

## 3. Verdict

**Stage-a stand-in: `DATA/TITLE/LOGO.BIN` -> `synthesize_logo_bin()`**: the PS2 archive with the two PS2 names in PS2 order, each a **transparent TMX0 of the PS2 shape** (`atlus_logo01.tmx` 512 x 128 psm `0x14`, `cri_logo01.tmx` 1024 x 512 psm `0x14`; header `{2, 0, total}`, `TMX0`, `{1, w, h, 0x14}` at `+0x10`, a 0x40-byte zero palette, zero pixels). The output is **295,936 B, the PS2 file's size to the byte** (the sizes follow from the shapes), the logoDraw load completes and both textures upload; the logo screen shows nothing for its duration. Labelled deviation: no ATLUS/CRI logos on the PS2 logo screen until the Golden boot sequence or an artwork adapter replaces it. `ps2_logo_load` models the by-name lookups and refuses an archive missing either name.

## 4. Not verified here

* The logo screen's duration and skip rules (a blank screen of the PS2's length is shown).
* Whether the title subsystem replacement (`l1-c6-2-title-subsystem-replacement-proof.json`) makes the PS2 logo screen unreachable in the shipped Golden mode.
