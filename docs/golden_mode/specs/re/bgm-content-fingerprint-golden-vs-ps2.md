# BGM by audio content: the PS2 `BGM:NN.ADX` tracks against Golden's audio

Status: **measured by decoding both sides and by reading the retail executable**: `golden-bgm-content-map.json` (per PS2 track: reachability, Golden source with container/cue/wave/offset/loop, status, scores, the search evidence of the tracks without a counterpart, the route table for the port, the census of every Golden audio container) and `tests/golden_bgm_content_test.py` (reference fingerprint on synthetic audio incl. a tempo-shifted render, the committed numbers, and real-data re-checks only with the owner data and the environment variables named in the test). Replaces the length-only candidate lists of `bgm-golden-vs-ps2.md` and extends the first content map (47 tracks) to the whole question "is Golden missing any music".

## 0. Answer

* **Every BGM file the PS2 can start has a Golden cue: all 48 (cues 1..48, files `01..48.ADX`) are content-confirmed against Golden's `BGM_001..BGM_048`**, the cue number is the track number. Beyond the 43 same-tempo tracks of the first map this adds `38`, `43`, `44` (re-measured over the whole overlap) and two **tempo-shifted** tracks the first map had called partial/probable: **`06` is the same 441 s medley as Golden cue 6, 6.5 % longer on the PS2** (mean cosine 0.657 over the full 441 s at a time-scale of 1.062, next best target 0.26), and **`41` is cue 41 at a 3.4 % slower tempo**. Section 6 is the route table for the port.
* **The other 59 files of `BGM.CVM` (`50..56`, `60..63`, `70..115`, `THEME`, `DUMMY`) cannot be started by the retail executable** (section 2): the BGM cue table has 49 rows and `sdkSndPlayCue` asserts `cue < 49`. They are unreferenced assets. Of them 4 are anyway aliases or excerpts of Golden cues (`54`, `55`, `86`, `93`), 2 are silent (`63`, `DUMMY`), and **the other 53 have no Golden counterpart in any audio container of the install** (section 3 lists every container, section 4 the passes, the per-track best candidates are `search_best` in the map). Golden's cues 49..59 and 61 are new tracks that no PS2 file contains.
* So the owner's "Golden shouldn't be missing any music" holds for everything the PS2 game plays: nothing the PS2 can request is missing. The 53 unmatched PS2 files are leftovers that the PS2 itself never plays; if the owner wants them anyway they do not exist in Golden in any form this search could find (a different arrangement of the same melody would not be found by a spectral method either; the chroma/transposition/tempo passes found nothing).

## 1. Findings carried from the first measurement

* **No key is needed.** All 871 waves of `sound/adx2/bgm/snd00_bgm.awb` are plain HCA (header cipher type 0); `ffmpeg` 8 decodes them (`hca`) and the PS2 ADX v4 (`adpcm_adx`). Golden's music is the **59 BGM waves 28..86** (cues `BGM_001..059`, `BGM_061`, `BGM060_ENV380`); the other 812 waves are 0.1..87 s clips (EVE, ENV, SYS, ch_* cues).
* **Golden is a different render of the same arrangement, not the PS2 audio re-encoded.** Waveforms do not correlate (time-domain cross-correlation about 0.03..0.3 on pairs whose spectral match is 0.6); spectral/rhythmic content does. Same-master pairs sit at a constant offset: **Golden content = PS2 content + 0.256 s (+-0.13 s)**. The PS2 loop points cannot be transferred sample-exactly; they agree with Golden's own HCA loop chunk (37 of the 47 first-map tracks at the loop start, 36 at the end, within 0.6 s). Use the Golden cue's own loop.

## 2. What the PS2 can start

* The BGM channel starts a track only through `sdkSndPlayCue` (`0x45A3E0`; callers include BF command `0x6F` BGM = `K_Cmd_BGM`, the event data cue field, the battle and field code). It begins `sltiu v0,s0,49` (word `0x2E020031` at `0x45A3FC`) and falls through to the assert handler (`0x46D730`, line 661) when the cue is 49 or more.
* The cue becomes a file name through one table: **49 rows of 12 bytes at `0x7118B4`**, each row's first word the address of a name string (`01.ADX` at `0x763E80`, stride 8); rows 0 and 1 both name `01.ADX`, rows 2..48 name `02..48.ADX`. `sdkSndStartRequest` (`0x459AD0`) builds the open path from the same table row for channel 0. The ELF holds no `%02d.ADX` format and no literal `BGM:` file name; the only other mention of the 107 names is the volume file list at `0x5C4EC0` that registers the CVM contents (`01..115`, `DUMMY`, `THEME`), which starts nothing.
* So the reachable set is **cues 0..48 = files `01..48`**. The script side agrees: BF command `0x6F` carries ids 12, 18, 22, 23, 24, 37 in the PS2 scripts (`ids_used_by_ps2_scripts` in the map) and 11, 12, 16, 18, 22, 23, 24, 37, 44, 53 in Golden's (53 is one of the new Golden-only cues).
* Caveat (map `ps2_reachability.caveat`): this is static evidence over the executable; a dynamic capture of every BGM start in a full PS2 playthrough would close it. The test `golden_bgm_content` re-reads the table and the bound check from the executable when `P4PC_PS2_ELF` names it.

## 3. Every audio container of the Golden install

`inventory.py` over the whole install (16 archives, 161,154 objects, 0 errors, the same count as the 2026-11-12 census) leaves exactly these audio objects (map `golden_audio_census`):

| Container | Audio | Compared |
|---|---|---|
| `data.cpk: sound/adx2/bgm/snd00_bgm.acb/.awb` | 871 HCA waves (59 music, 812 clips) | all |
| `data.cpk: sound/adx2/bgm_en/snd00_bgm.acb/.awb` | 193 HCA waves (localised voice/effects, longest 21.3 s) | all |
| `data.cpk: sound/adx2/*.awb`, `sound/adx2/en/*.awb` (btlhlp_k, btlhlp_r, btlmem, commu, v*) | 1,098 banks, 49,986 ADX entries, all mono 48 kHz voice, longest 33.7 s | every entry of 8 s or more (555) |
| `data.cpk: sound/adx2/comse/snd04_comse.acb` | embedded waves, longest 6.19 s | duration census |
| 630 ACB payloads (594 `data.cpk`, 12 each `data_c`, `data_e`, `data_k`; most nested in `model/pack/*.pac` and `skill/*.pac` `.se` members) | 3,425 waveform rows (3,386 HCA, 39 RIFF memory waves); outside the two `snd00_bgm` ACBs the longest is 6.19 s | every row by duration: none reaches 8 s |
| `data_movie.cpk: data/movie/*.usm` | 38 USM, each two 48 kHz stereo HCA audio streams (1,265 MB) | all 38 streams 0; streams 1 in the windowed tempo run |
| `battle/SK_FLASH.vag` | one PS2 VAG effect | not music |
| `common.acf`, `sysdat.cpk`, the locale CPKs, `P4G.exe`, `steam_api64.dll`, `crashdat`, `dummy.txt` | no audio object | inventory signatures |

The engine's `snd00_bgm_streamfiles.awb` is not in this install. The PS2 side compared: all 107 `BGM.CVM` tracks decoded, plus (side findings, section 7) `SOUND/BATTLE` (19), `SOUND/EVENT` (307) and `ENV.CVM` (66) by name and duration.

## 4. Method

Decode mono 16 kHz; STFT 4096/2048 (0.128 s frames); 40 geometric bands 120..7000 Hz, `log10` with a floor 60 dB under the maximum, per-file z-score over the live frames (silence zeroed), unit-norm frames; and 12-bin chroma (55..3000 Hz) centred per file. Passes (map `search.passes`; each is reproducible from the reference functions in the test):

1. **Whole-track mean cosine** of the frame vectors over the full overlap for every lag (one FFT per pair), overlap at least min(24 s, 0.5 or 0.7 of the shorter item); the first map's 8 s blocks and 0.35 coverage are the same statistic windowed.
2. **Tempo-scaled**: the same with the query timeline resampled by x0.84..1.19 in steps of 0.003 (117 rates). A tempo offset breaks the fixed-lag score for long tracks (a 6.5 % offset smears 30 s over a 441 s track), which is why `06` was "partial" before.
3. **Tempo-tolerant windows**: 12 s windows at any lag (tolerate +-2 % drift), query tempo x0.84..1.19 in 4 % steps; the longest run of 6 s windows at one lag (+-3 frames) against the 59 music waves and the movie streams for excerpts.
4. **Chroma with 12 transpositions** and tempo x0.8..1.25 (keys can change); it is less selective than the band spectrum on this material (own rank 1 less often), so it only adds candidates and none appeared.
5. **Short tracks** (the 16 PS2 tracks under 45 s) against every Golden item of 2.5 s or more.

Calibration (map `calibration_v2`): the 47 own-cue pairs of the first map score 0.415..(median 0.552) at a tempo of 1.000 +- 0.002; the wrong pairs (59 music waves x 106 queries, relatives included) have p99 0.428, p99.9 0.597, max 0.674. A single score is therefore **not decisive**; a verdict uses the rank of the target, its margin to the runner-up, and a plausible lag (the 0.256 s offset modulo the loop, or a tempo that matches the length ratio). The own cue is the top target for 43 of the 50 routed tracks measured; the other seven are relatives of the same music (10, 20, 39, 42, 54, 93) ranking above, or the tempo case (06).

## 5. Per-track results

**Reachable (48)**: all `confirmed` (46 at tempo 1.000, `06` at x1.062, `41` at x1.032):

* 38 (37.6 s against Golden 43.9 s, mean cosine 0.47 at lag 2, runner-up 0.28), 43 (0.51, runner-up 0.26), 44 (0.54, runner-up 0.27): the first map's "probable" ones, now with the full-overlap statistic.
* **06**: PS2 469.8 s, Golden cue 6 441.3 s (wave 29): time-scale 1.062 (length ratio 1.0646), mean cosine 0.657 over 3,447 frames (441 s) at lag -1 frame; no other item over 230 s exceeds 0.26.
* **41**: PS2 22.15 s (two loops), Golden cue 41 11.09 s (wave 69): best at x1.032 (0.42, runner-up 0.34), beat periods 0.464/0.928/1.392 s against 0.448/0.896/1.328 s (ratio 1.036). Moderate confidence; the identity route (cue number = track number) is what the engine uses either way.
* Aliases of reachable files inside Golden: `45` is cue 45 (= wave 32, the same wave as cue 3), `42` is cue 42 (the same music as cue 10).

**Unreachable files with a Golden source (4)**: `54` = the first 169 s of cue 20 (wave 48), `55` = exact duplicate of `16` (cue 16), `86` = variant of `14` (cue 14), `93` = 74 s excerpt of cue 20 at +95.6 s.

**Unreachable, no Golden counterpart (55 incl. 2 silent)**: `50..53`, `56`, `60..63`, `70..85`, `87..92`, `94..115`, `THEME`, `DUMMY` (63 and `DUMMY` are 10 s of zeros). PS2-internal aliases (`ps2_families`, content equal or contained, mean cosine 0.55 or more): 1~47, 3~45, 10~42, 14~86, 16=55, 20~54~93, 60=78, 72~73~74~75~81, 83~84, 95~96~97. For these 55 the best whole-track score against any of the 59 music waves is 0.61 (`79` against cue 6) and 0.60 (`80` against wave 56), 46 of the 55 are below 0.40; against everything the maximum is a clip of 12..33 s of generic noise (EVE_315, a btlmem voice line) or a movie stream at the edge of the tempo range, none with a run of consistent windows. The PS2 hubs `76`, `79`, `80`, `103`, `114` score 0.5..0.6 against the long cues 6 and 20 (shared material) but no run of consistent windows reaches 24 s (`excerpt_search`: the own-cue controls run 36.7 s median, 24.4 s at the lower quartile; the longest run of any of the 55 is 15.2 s, `103`), so they match no cue as a whole or in part.

Golden's cues **49..59 and 61** (waves 28 and 76..86) are new tracks: no PS2 file contains them, so the PS2 numbers 50..56 are different music from Golden's cues with the same numbers (the first map's warning stands).

## 6. Route table for the port

Map `route_table`:

* `by_cue` (0..48): the PS2 cue id the code passes -> Golden cue `BGM_%03d` of the same number (`golden_cue`, `golden_wave`, `tempo_ratio` 1.0 except cue 6: 1.0646 and cue 41: 1.034, which only says the Golden music runs faster/slower than the PS2's; the port plays the Golden cue at its own speed). Cue 0 plays `01.ADX` on the PS2 (table row 0) while Golden cue 0 is a one-second dummy: follow the PS2, cue 0 -> `BGM_001`, `BGM_STOP(0)` stays the stop path.
* `by_ps2_file` (107): for a VFS request of `BGM:NN.ADX` by file name: files 1..48 -> cue NN; `54` -> 20, `55` -> 16, `86` -> 14, `93` -> 20 at +95.6 s; everything else `none` (the retail code never requests it).
* The Golden cue's own loop is authoritative (ACB extension / HCA loop chunk, `golden_source.acb_loop_samples`, `hca_loop_blocks`). Cues 49..59 and 61 are Golden-only (`golden_only_cues`).
* The stage-A BGM claim can now cover all 48 reachable tracks (it covered 46 of the first map's 47).

## 7. Side findings (not BGM)

* `SOUND/BATTLE` (19 files: `EM*_END`, `EM10E_ST`, `SK_10x`, `BOKO`): 17 have a Golden cue of the same name with the same length to 0.01 s (cues 1900..1919); `EM109_END.ADX` (5.44 s) has none (Golden cue 1912 is a dummy and `p4_golden_boss_end_cue` has no entry for boss 0x209); `BOKO.ADX` (3.86 s) has none.
* `ENV.CVM` (66, `ENV_301..366`): all have the Golden ENV cue of the same number, 56 with identical length (10 re-cut). Golden has 105 ENV cues (301..405).
* `SOUND/EVENT` (307 `EVE_*`): 305 have the Golden cue of the same name (267 with the same length); `EVE_525` is 0.3 s of silence, `EVE_125` (7.46 s) has no cue (Golden cue 1125 is a dummy) and no matching wave.

## 8. Not verified here

* A dynamic PS2 capture that no BGM file above 48 is ever started (section 2 is static).
* Perceptual loudness/EQ differences between the two renders, and whether a PS2 loop count matters to the scripts.
* Whether Golden's engine maps ids above 61 to some cue (not found; this is content evidence only).
* The 0.256 s offset is measured on `ffmpeg` decodes: the port's HCA decoder trimming the encoder delay changes it by at most 0.06 s.
* A same-melody different-arrangement counterpart (re-orchestrated) would not be found by spectral/chroma matching; none of the 53 unmatched tracks showed even a chroma-level candidate, and the PS2 never plays them.
