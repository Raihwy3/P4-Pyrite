# `event/fishing.bin` (`DATA/EVENT/FISHING.BIN`): the PS2 fishing archive and Golden's replaced fishing implementation

Status: **specified and measured; executable model, reference converter and data table**: `tests/golden_event_data_bins_test.py` (`golden_to_ps2_fishing`, `ps2_fishing_load`) and `golden-fishing-bin-ps2-map.json` (sizes, hashes, member names, SPR table counts, EPL part statistics; no media bytes). Notation: addresses are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: the fishing task `0x24B870`, its teardown `0x24B990`, the effect callers `0x24BB00..0x24BE20`, the cdvd name lookup `0x455F70`, the effect creation `0x25FE50`), the owner's PS2 image (DATA volume, `EVENT`) and the Golden install (`data.cpk` / `data_e.cpk`, `event/fishing.bin`; the Golden fishing replacement proof `l1-c6-3-fishing-audio-replacement-proof.json`).

## 1. What the PS2 does with it

Not at boot: the **fishing task** (`0x24B870`, state at `+4`, assert line `0x35D`, source string `0x6359F0`) loads it when the player starts fishing.

| State | Where | What |
|---|---|---|
| 2 | `0x24B8E8` | `H_Cdvd_AcquireDirectory("event/fishing.bin", 1)` (string `0x635A40`; kind **1** = archive), handle at `+8` |
| 3 | `0x24B8F8` | ready test `0x4553C0`; bit 0 of the task flags is set |
| 4 | `0x24B938` | `0x455F70("fish_game01.spr")` (string `0x635A60`): the payload becomes an SPR object (`0x46AF60`, stored at `+0x24`); a null lookup skips the object |
| 5 | `0x46A750` | the SPR object is ready |
| events | `0x24BC40`, `0x24BC9C`, `0x24BCF8`, `0x24BD54`, `0x24BDC8` | `0x455F70("event/TURI_HIT.EPL")`, `TURI_HR`, `TURI_IN`, `TURI_UKI`, `TURI_H` (**by name**, a missing member is a null pointer) then `0x25FE50` creates the effect; up to five effect handles at `+0xC..` |
| teardown | `0x24B990` | destroys the five effects (`0x452080`), the SPR object (`0x46B0D0`) and the archive handle (`0x454BD0`) |

## 2. The two files (`golden-fishing-bin-ps2-map.json`)

| | PS2 | Golden |
|---|---|---|
| container | archive kind 1 | **PAK v2**, 15 members |
| size | **91,712 B**, 6 members | **1,132,608 B** (`data_e.cpk`), 1,132,544 B (`data.cpk`) |
| SHA-256 | `cc616e8fb0e906796914d949182a17e1a5e70a95ebeac69706e58fb7cb091e36` | `57d2b8d853e47cf58b3eb05cb6257b6cdded35946aff283fec0ee24dbefe15d1` (`data.cpk`: `9c9e4f020a3688aef60a2c18fee1e5c11d72772a4e9c3626ac6024e73302812b`) |

The two Golden files share the member list; `fish_game01.spr`, `msg_FishingTutorial.bmd` and `fishing.spr` differ by language. PS2 members: `TURI_HIT.EPL` (7,504), `TURI_HR.EPL` (4,352), `TURI_IN.EPL` (14,560), `TURI_UKI.EPL` (6,448), `TURI_H.EPL` (4,352), `fish_game01.spr` (52,560; **6 textures, 20 sprites**). Golden members: `SPRAY_01..04.EPL`, `FLOAT_01.EPL`, `FLOAT_WV.EPL`, `WAVE_01..06.EPL`, `fish_game01.spr` (401,920; 4 textures, 38 sprites), `fishing.spr` (537,632; 5 / 71), `msg_FishingTutorial.bmd` (1,888).

**None of the five `TURI_*.EPL` names exists in Golden.** Golden's fishing is a different implementation: its own `cmmFishing` producer positively replaces the old reader and a Golden loader (`0x12EE20` in the Switch-derived image) loads the model, effect and sprite members ([l1-c6-3-fishing-audio-replacement-proof.json](l1-c6-3-fishing-audio-replacement-proof.json)). The Golden effects are by role splash (`SPRAY`), float (`FLOAT`) and waves (`WAVE`); some are model effects (`FLOAT_WV`: a Golden `OMG.` model adjunct), `FLOAT_01` is EP version 220. Which Golden effect answers which PS2 role (`TURI_UKI` = the float is likely `FLOAT_01`, `TURI_IN` a splash) is not derivable from the data, and the Golden ones are not built by the PS2 builder in general (EP 220, GMO adjunct).

## 3. Verdict

**Stage-a stand-in: `DATA/EVENT/FISHING.BIN` -> `golden_to_ps2_fishing()`**: require Golden's 15 members in order, and write the PS2 archive with the **six PS2 names in PS2 order**: the five `TURI_*.EPL` as **empty effects** (a 0x90-byte root with zero parts: every walker of the built tree is a `bnez` loop, see `event-icon-bin-golden-vs-ps2.md`; a missing name would be a null pointer into the creation) and `fish_game01.spr` as a valid blank SPR0 with the PS2 shape (6 textures, 20 sprites). The output is **7,104 B** (`converted.sha256` in the JSON). The fishing task then loads, finds every name and creates (empty) effects; nothing visible is drawn from the PS2 path. Labelled deviation: the PS2 fishing visuals (splash, float, hit) are absent through this path; Golden's own fishing implementation uses its own members (`fishing.spr`, `SPRAY`/`FLOAT`/`WAVE`) through its native loader, which this archive does not feed.

`ps2_fishing_load` models the lookups and refuses an archive that lacks `fish_game01.spr` or any `TURI_*` name.

## 4. Not verified here

* Whether the PS2 fishing task is reached at all in Golden mode (the native replacement may take over before `0x24B870`; the archive is only needed if the PS2 task runs).
* Any role mapping SPRAY/FLOAT/WAVE -> TURI.
