# `event_data/community.bin` (`DATA/EVENT_DATA/COMMUNITY.BIN`): the PS2 rank-up archive and Golden's 15-member version of the same container

Status: **specified and measured; executable model, reference converter and data table**: `tests/golden_event_data_bins_test.py` (`golden_to_ps2_community`, `ps2_rankup_load`) and `golden-community-bin-ps2-map.json` (sizes, hashes, member names, SPR table counts, EPL part statistics and builder verdicts; no media bytes). Notation: addresses are hexadecimal unless a value is a plain decimal count or size.

Read from the PS2 executable (`SLUS_217.82`: the rank-up task `cmmRankUp.c` `0x25B240`, the effect callers `0x257900..0x25A8xx`, the cdvd name lookup `0x455F70`, the effect creation `0x25FE50`, the EPL builder rules of `event-icon-bin-golden-vs-ps2.md`), the owner's PS2 image (DATA volume, `EVENT_DATA`) and the Golden install (`data.cpk` / `data_e.cpk`, `event_data/community.bin`).

## 1. What the PS2 does with it

Not at boot: the community **rank-up screen** (`cmmRankUp.c`, task `0x25B240`, assert line `0xADB`) loads it when a social link ranks up.

| Step | Where | What |
|---|---|---|
| Load | `0x25B300` | `H_Cdvd_AcquireDirectory("event_data/community.bin", 1)` (string `0x636760`; kind **1** = archive), handle at task `+0x34`; the ready test `0x4553C0` at `0x25B3F8` |
| Bank and texture | `0x25B41C`, `0x25B454` | `0x455F70("event_data/msg_RANKUP.bmd")` (message bank, task `+0x38`, by name) and `0x4667D0("event_data/c_card_gra.tmx")` (texture upload, task `+0x50`, by name) |
| Sprites | name pointer at `0x763750` (string `0x635BD0`) | the SPR object for `event_data/rank_up01.spr` (SPR0, found by name like every SPR object, see `btlpanel-bin-golden-vs-ps2.md`) |
| Effects | rank-up effect code `0x2579E8`, `0x257A88`, `0x257B2C`, `0x257BD0`, `0x257C8C`, `0x257D28`, `0x258BA4`, `0x258C80`, `0x258E98`, `0x258F34`, `0x25A858` | `0x455F70("event_data/<name>.EPL")` returns the payload (**by name**, a missing member is a null pointer), `0x25FE50` creates the effect from it: `CMY01_02`, `CMY02_01`, `CMY04_06`, `CMY05_05`, `P_GET3`, `E_KIRA`, `E_KIRA2` |

## 2. The two files (`golden-community-bin-ps2-map.json`)

| | PS2 | Golden |
|---|---|---|
| container | archive kind 1 (0x100 headers, 0x40 alignment, terminator) | **the same form** (parsed by the same reader) |
| size | **284,096 B**, 10 members | **3,095,040 B** (`data_e.cpk`), 3,093,888 B (`data.cpk`), 15 members |
| SHA-256 | `d666b465d0e356cd8e3cabccbf7900fbc42cb71844635d2a584ff7b296a9ddf3` | `21ed73e670ab083f1cd78913aede412195a253896173d1894c0c9fcf637eac92` (`data.cpk`: `062e62b0aac3f819809404468a7637ef6e7630e6e3f9905dfdfaa63cfc5241ab`) |

The two Golden files differ **only in `msg_RANKUP.bmd`** (language). Members:

| PS2 member (size) | Golden counterpart (size) | Verdict |
|---|---|---|
| `CMY01_02.EPL` (19,952; 5 parts, embedded texture 17,568) | same name (7,184; 4 parts, texture 5,280) | **as is**: re-authored effect, same descriptor form; the PS2 builder accepts it (EP version 210, kinds below 33) |
| `CMY02_01.EPL` (19,520; 4 parts) | same name (7,232; 4 parts, texture 5,280) | as is |
| `CMY04_06.EPL` (3,296; 7 parts) | same name (2,816; 6 parts) | as is |
| `CMY05_05.EPL` (38,016; 6 parts) | same name (13,440; 6 parts, textures 10,560) | as is |
| `c_card_gra.tmx` (17,472) | same name, **byte-identical** | as is (TMX0, size field = member size) |
| `rank_up01.spr` (91,072; **4 textures, 48 sprites**) | **no such name**: `com_rank01x2.spr` (2,363,264; 3 textures, 27 sprites, doubled textures) | **blank shell** with the PS2 shape (M8g family: a sprite-by-sprite map from 27 to 48 is not derivable) |
| `msg_RANKUP.bmd` (4,871; MSG1) | same name (11,110 English / 9,966 Japanese; MSG1, header counts 162 / 72 against the PS2's 55 / 20) | as is (text domain; Golden has added ranks and events, the message ids are not guaranteed to line up with the PS2 ids) |
| `P_GET3.EPL` (37,040; two particles with a 17,472-byte embedded texture) | same name (2,128; the two particles have **no** texture adjunct) | as is; **the particles draw untextured** (the PS2 particle constructor `0x486B00` accepts a particle without kind-1/2 adjunct, texture handle -1; Golden binds the texture externally by content hash, [m8f-texture-bindings.md](m8f-texture-bindings.md)) |
| `E_KIRA.EPL`, `E_KIRA2.EPL` (24,944 each) | same names (12,560 each) | as is |
| none | `CARD_30.EPL` (267,120, adjunct kind 7), `CARD_EF04.EPL`, `CARD_EF06.EPL`, `CARD_EF07.EPL` (EP version 220, model effects), `TAROT_01.tmx` (66,624) | **dropped**: Golden-only rank-up card effects; the PS2 code has no name for them (the EP 220 ones could not be built by the PS2 builder anyway) |

## 3. Verdict

**Route + convert: `DATA/EVENT_DATA/COMMUNITY.BIN` -> `<data cpk>::event_data/community.bin` through `golden_to_ps2_community()`**: parse Golden's file with the PS2 archive reader (same container), require the 15 known members in order, and write the PS2 archive with the **10 PS2 names in PS2 order**: the seven effects as they are (each checked against the builder rules; one the builder would refuse becomes the empty effect of `event-icon-bin-golden-vs-ps2.md`), `c_card_gra.tmx` and `msg_RANKUP.bmd` as they are (checked: TMX0 magic and size field, MSG1 magic and size field), `rank_up01.spr` a valid blank SPR0 with 4 textures and 48 sprites, the five Golden-only members dropped. On the real data the output is **97,152 B** (`converted.sha256` in the JSON). Labelled deviations: the rank-up sprites are blank until the SPR family maps `com_rank01x2.spr`; the P_GET3 sparkle is untextured; the rank-up text is Golden's bank.

A converted archive that lacked any of the nine by-name members would hand a null pointer to the effect creation or the texture upload; `ps2_rankup_load` models the lookups and refuses such an archive.

## 4. Not verified here

* The exact code site that creates the `rank_up01.spr` object (the name pointer is at `0x763750`; the by-name rule is the SPR constructor's).
* What the PS2 does visually with the untextured P_GET3 particles and with Golden's retuned effects: no run was made.
* Whether Golden's message ids line up with the PS2 callers of `msg_RANKUP.bmd` (M9 text domain).
