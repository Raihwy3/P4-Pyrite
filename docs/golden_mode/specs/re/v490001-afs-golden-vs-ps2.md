# `sound/v490001.afs`: the field voice bank, and Golden's `v490001.awb`

Status: **specified and measured; executable model, converter and data table**: `tests/golden_v490001_test.py` and `golden-v490001-ps2-map.json` (counts, sizes, hashes, header fields and duration statistics only; no retail bytes). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size. The ADXF partition model and the PS2 AFS layout are the ones of the battle-partition spec (`golden-battle-sound-partitions-vs-ps2.md`, same file family `BTLMEM`/`BTLHLP`); this page adds the field bank.

## 1. Answer

* **Wave id = member index**, for the first **374** waves: the PS2 task asks `sound/v490001.afs` from the field data task and later opens **member `i`**; Golden's English bank `sound/adx2/en/v490001.awb` has the same line at wave `i`. Evidence (section 4): 273 of the 374 indices have the same duration to within 48 samples (at 48 kHz, i.e. twice the 24 kHz PS2 sample count); the other 101 sit in **8 contiguous runs** that are whole event groups (`f003_07..09`, `f008_07..09`, `C_07`), have a median duration ratio of 1.03 and a correlation of 0.956 with the PS2 durations, and **no index shift** explains them (best shift: 1 match in 101): re-recorded or re-edited takes of the same lines at the same positions. Index 0 is a 2-second placeholder in both games.
* The Golden bank has **984 waves** (610 beyond the PS2 count: 171 identical 54,076-byte placeholders plus new lines); **a Golden-backed partition must be truncated to the PS2 member count 374**: the ADXF area the field task passes is **0x414 = 1,044 bytes**, i.e. a capacity of `(1044 - 282) / 2 = 381` members, and ADXF writes its 16-bit sector table into it without checking. The 984-wave table would need 2,252 bytes.
* Serve `DATA/SOUND/V490001.AFS` (key `VOL:V490001.AFS`, dir `\SOUND\`) as the generated PS2-layout AFS over waves `0..373` of the active language's AWB: `golden_to_ps2_afs(waves)` in the test: **17,141,760 bytes** for the English bank (SHA-256 in the JSON); the waves are plain ADX (mono, version-4 headers, **48 kHz**, the PS2's own are 24 kHz: same header fields otherwise).

## 2. How the PS2 loads it

The field data task (`k_fldData.c`, task function `0x15D730`, state 0) allocates a **0x414-byte** area with the guest allocator and calls **`0x45B1C0(task, 6, area, "sound/v490001.afs")`**: a stream-load task (`0x451DE0`; update `0x45B030`, destructor `0x45B120`) whose state 0 calls `H_Cdvd_StartStreamLoad` (`0x456250`: uppercase/split the path, `ADXF_LoadPartitionNw(ptid 6, name, directory list 0x5BC790, area)` `0x4C74F8`) with the caller's area (a null area would use the static `0x8D1F10`), state 1 polls `ADXF_GetPtStat(6)` (`0x4C7EF8`): **3 = loaded -> state 2**, 4 = error -> restart. The field task waits for the load (`0x45B170` returns 1 when the task state is 2) before it goes on. The partition is then addressed by member index (`sdkSndStartIndexedSource(6, channel, index)` from the message voice op).

ADXF properties that matter (from the battle spec, measured in the port's translation `src/platform/files/adxf_partition.c`): the first sector must start with `AFS`, the member count at +4 (above 0x1000 refused), the sizes become `ceil(size / 2048)` in a 16-bit table, member `k` starts at `first + sum(sizes[0..k-1])` sectors (**contiguous packing is assumed**, the offset words are never read), ptinfo size field `((count * 2 + 284) >> 2) << 2` (1,032 for 374 members, inside the 1,044-byte area).

## 3. The two files

* **PS2** `DATA/SOUND/V490001.AFS`: **8,652,800 bytes** (SHA-256 `b85be8fc063516071b00bba445f3ae6d45ed45ba0e3327fcd13987facde968b2`), AFS with **374 members**, first member at 4,096, name table at 8,634,368 (17,952 bytes = 374 x 0x30; names `000_000000_00_000.adx`, `001_f002_07_001.adx` ... `373_C_01_24.adx`: index, field/event id, sequence), every member mono ADX at **24,000 Hz**.
* **Golden** `sound/adx2/en/v490001.awb` (`data.cpk`, **41,043,006 bytes**, SHA-256 `6834b4d7f581e383c77787b7a70d0c1a1b76f36221fd65eb21981cf9b6dddc32`) and `sound/adx2/v490001.awb` (Japanese, **44,092,900 bytes**, SHA-256 `4f8b74828b10edeb20840dafc39724128596a126fc490720120428f10953729f`): AFS2, **984 waves** each, ids contiguous `0..983`, every wave mono ADX at **48,000 Hz**. The cue banks (`.acb`) are not in the install under that name, so the cue-name side of the mapping could not be read; the proof is by duration.

## 4. Evidence (`golden-v490001-ps2-map.json`, section `evidence`)

| | same duration at the same index | different | runs of difference |
|---|---:|---:|---|
| English bank | **273** | 101 | `10-18`, `109-168`, `170-185`, `271-282`, `358`, `360`, `367`, `370` |
| Japanese bank | 1 (index 0, the placeholder) | 373 | - (a different performance: not comparable by duration; the id space is shared between the languages) |

Correlation of the durations (English): 0.9895 over all 374, 0.9561 over the 101 that differ; ratio Golden/PS2 of the differing ones: min 0.753, median 1.033, max 1.885. Shifted by -4..+4 the differing members match at most once. So the index domain is the same; only the **takes** differ in places.

## 5. Not verified here

* No witness yet: the generated partition has not been loaded by the engine (ADXF model only).
* Whether the field voice op (`sdkSndStartIndexedSource(6, ...)`) in Golden mode is routed to the PS2 AFS at all or to native Golden cue playback; this page only makes the PS2 load succeed with real Golden audio.
* The cue names (no `.acb` found), hence line-for-line identity of the 101 re-recorded members (assumed from position and duration statistics).
* The sample rate 48 kHz against the 24 kHz the PS2 voice path assumes (the battle banks have the same difference; the battle spec records how the stage-A boot plays them).
