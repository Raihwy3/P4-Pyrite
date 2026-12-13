# BGM: the PS2 `BGM:NN.ADX` tracks against Golden's `snd00_bgm` cue sheet

Status: **measured by duration; the 35 same-id same-length tracks are firm, the rest are candidates**: `tests/golden_bgm_test.py` and `golden-bgm-ps2-map.json` (per PS2 track: length, the identity cue's length, class, candidate cues; the cue -> AWB wave id table of the 61 BGM cues; no audio). Method limit: this is a **length fingerprint** (ADX `total_samples / rate` against the ACB waveform `NumSamples / SamplingRate`); an audio-content fingerprint needs the Golden HCA decode (owner key) and is the next step (section 5).

## 1. The two sides

**PS2** (`BGM.CVM`, 107 files): `BGM/01.ADX` .. `BGM/115.ADX` with the holes 49, 57, 58, 59 and 64..69 (105 numbered tracks; the 50 numbers above 59 are alternates and later additions), plus `DUMMY.ADX` (10 s, 48 kHz) and `THEME.ADX` (90.6 s). All ADX version 4 stereo, 24 kHz for most and 48 kHz for some, one loop pair in the header; 0.5..12.7 MB each. The title asks `BGM/19.ADX`; the boot asks 107 names through the volume.

**Golden**: the only cue sheet with music is `sound/adx2/bgm/snd00_bgm.acb` + `snd00_bgm.awb` (298 MB, 871 waves, 900 cues; the stream bank `snd00_bgm_streamfiles.awb` is named by the engine). The English bank `bgm_en/snd00_bgm.acb` has **no music** (193 localised voice/effect cues only). The 61 BGM cues are named **`BGM_001` .. `BGM_059`, `BGM_061` (cue id = the number) and `BGM060_ENV380`** (a 12 s ambience, cue 60); every one is a single-wave sequence cue (reference type 3: cue -> sequence -> track -> note-on -> wave), 48 kHz stereo, loop in the wave's extension table. Cue -> wave (map `cue_to_wave`, 60 entries) in runs of consecutive waves: cues 1..5 = waves 30..34; 6 = 29; 7..44 = 35..72; **45 = 32 (the same wave as cue 3: a second cue on one wave, i.e. another start window or loop of it)**; 46..48 = 73..75; 49..52 = 83..86; 53 = 76; 54 = 28; 55..59 = 77..81; 61 = 82. The other cues are `ENV_xxx` (105), `EVE_xxx` (493), `ch_*` (Midnight Channel, 170), `SYS_`, `EM*_END`, `BIKE_`, `UNT_`.

## 2. Result

| Class | Meaning | Tracks |
|---|---|---:|
| **same** | the cue with the same number exists and its length equals the PS2 track within 0.6 s (the Golden cue is 0.1..0.3 s longer: HCA guard) | **35**: 01-05, 07-13, 16, 17, 19, 21-23, 25-35, 40, 42, 44, 46-48 |
| **recut** | the cue with the same number exists but its length differs (6 `469.8` against `441.3` s, 36 `79.2`/`99.1`, 45 `60.0`/`120.3` ...): another arrangement or another numbering | 21: 06 14 15 18 20 24 36 37 38 39 41 43 45 50-56 61 |
| **variant** | no cue with that number (PS2 ids above 61) but one BGM cue within 0.6 s | 19: 70 72-76 81 84 85 88 92 98-100 103 106 112 113 115 |
| **none** | no BGM cue within 0.6 s (`DUMMY`, `THEME` included) | 32 |

(Counts in the map `counts`.) The title music `BGM/19.ADX` is **class same** (cue 19, 70.12 s against 70.1 s), so the first real music of the boot is Golden cue 19 = wave 47.

Several PS2 tracks have **identical sample counts** (map `ps2_equal_length_groups`): 16 and 55, 52 and 88, 60 and 78, 72 and 73, 74 and 75, 82 and 83 (and `63` with `DUMMY`): PS2 alternates that are the same audio under two numbers (the PS2 engine addresses a track by number; Golden has one cue). Where a 'recut' track equals such an alias of a 'same' track (15 = 16 = 42's length, 18 -> 23, 43 -> 17, 50 -> 9, 55 -> 16) the candidate cue is the alias's cue; this is a hypothesis from lengths only.

## 3. What this means for the silent stand-in

* Route class **same** by number: PS2 `BGM/NN.ADX` -> Golden cue `BGM_NNN` (cue id NN, wave `cue_to_wave[NN]`). 35 tracks, including the first three the boot plays (title 19, and the early story themes 1..13 except 6).
* Classes **recut / variant**: use the candidate list of the map (length within 0.6 s of another cue); wrong candidates are audible but harmless, so the stand-in may use them with the deviation labelled; `none` stays silent (labelled) until the content fingerprint.
* The PS2 engine opens each track as a file through the ADXF layer; the Golden cue is played by the port's CRI cue route (the HCA/AWB reader of `audio.md`), not by a converted ADX: the VFS can answer `BGM/NN.ADX` with a tiny **stub that carries the cue number** (the existing silent ADX with a marker the sound hook reads), and the sound hook starts the cue. The loop pair of the PS2 header is ignored in favour of the cue's `[LoopStart, LoopEnd)` (see `audio.md`).

## 4. Hazards

* A track's length is not its identity: 52 and 88 are the same audio, a different arrangement can have the same length. The same-class 35 are firm because both the number and the length agree (probability of 35 coincidences is negligible); everything else is a candidate.
* The PS2 numbers above 59 are alternates addressed by script/event data (the 315 same-sequence BF script pairs of the two games differ in only 8 pushes of two unrelated commands, so whatever BGM ids the scripts carry are the same numbers in both games), so the number-level map above is what the scripts need.

## 5. Not verified here / next

**Superseded in part by `bgm-content-fingerprint-golden-vs-ps2.md`** (audio-content fingerprint, 47 PS2 tracks confirmed, the `recut` class is the same music, the `variant` class was length coincidence).

* The audio-content fingerprint (decode PS2 ADX and Golden HCA, compare a spectral signature) for classes recut, variant and none: needs the owner HCA key and the port's decoder; the length table is its candidate filter.
* Which Golden function turns a BGM number into a cue id (the engine calls the CRI player with the cue id; whether it adds an offset table for numbers above 61 was not found: the identity sequences in `.rdata` (`0x5AF118`, `0x6A6178`, `0x6CE628`) are index lists, not music maps).
* The Golden music of the cues that no PS2 track claims (25 cues: 6, 14, 15, 18, 20, 24, 36-39, 41, 43, 45, 49-59, 61): new or re-edited Golden arrangements.
