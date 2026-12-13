# `field/pack/fdNNN_NNN.arc`: the Golden per-floor data against the PS2 `FIELD/PACK/Fnnn_mmm.P00` packs (route design)

Status: **measured survey and route design**: `tests/golden_field_pack_test.py` and `golden-field-pack-ps2-map.json` (names, member counts and the by-member comparison tallies; no data). Not a converter: the ENV and CMR layouts differ and are open (section 3).

## 1. The two layouts

**PS2** (`DATA/FIELD/PACK`, 302 files): per field id `Fnnn_mmm` a `.P00` and (142 ids) a `.P01`: both are kind-1 archives (`0x100` entry header `{name[0xFC], u32 size}`, payload padded to `0x40`). `.P00` = the field script `fnnn.bf` (or none) plus `fnnn_mmm.CMR` (camera, 1,024 B), `.ENV` files (environment, 1,024 B each, one per time-of-day variant `_001/_101/_401/_601/_801/_901`) and `.FBN` files (`_001_001.FBN` ..., floor blocks); `.P01` = the RenderWare scenery stream `fnnn_mmm.rws` (1.2..2.4 MB). Map pieces are `DATA/FIELD/RMD/Mnnn_mmm.RMD` (375 files). 160 `.P00` files.

**Golden** (`data.cpk`, `field/pack/`, 454 files): `fdNNN_MMM.arc` (161 files + `dng_init.pac`) = PAK v2 with the same member names as the PS2 `.P00` (`f006.bf`, `f006_001.CMR`, `f006_001.ENV`, `f006_101.ENV`, `f006_001_000.FBN` ...) plus Golden extras (`.HBN` hit blocks, `n004_001.bin` / `h004_001.bin` placement tables, `n#_#.bf` and `n#_#_yoru.bf` NPC scripts, more CMR/ENV variants such as `_151`/`_651`); `fNNN_MMM.arc` (170 files) = the field model `fNNN_MMM.AMD` + `hNNN_MMM.AMD` (hit) + `hNNN_MMM_cam.AMD`; `fNNN_MMM_rmd.arc` (121 files) = the map pieces `mNNN_MMM.AMD` (570 distinct member names over all `_rmd` arcs, map pieces plus objects and icons; 324 of the 375 PS2 `Mnnn_mmm.RMD` names are among them).

137 field ids exist in both; the PS2 has 20 `.P00` ids with no `fd` arc, and Golden has 33 more field-model arcs than the shared 137 (170 against 137).

## 2. Same member, same bytes? (140 `.P00` packs compared member by member)

| Member | Identical | Same size, bytes differ | Size differs | Only in the PS2 pack |
|---|---:|---:|---:|---:|
| `.FBN` | **607** | 0 | 35 | 0 |
| `.HBN` | **218** | 1 | 38 | 0 |
| `.bin` (`n/h` placement) | 45 | 24 | 17 | 2 |
| `.CMR` | 82 | 1 | 28 (1,024 -> 608) | 3 |
| `.ENV` | 1 | 0 | **364 (1,024 -> 1,504)** | 58 |
| `.bf` (floor script) | 0 | 0 | 121 | 0 |

So the floor blocks, the hit blocks and most placement tables carry over unchanged, **the environment (ENV: 83 of the first 1,024 bytes differ and 480 bytes are added) and half of the camera files (CMR 1,024 -> 608) changed layout**, and every floor script is Golden's own (its commands are the BF owners' business: the Golden-only `f#.bf` family needs 125..191 and 4156..4165, section 5 of `bf-scheduler-golden-only-commands-table.md`).

## 3. Route design (what the VFS has to do per field id)

1. `FIELD/PACK/Fnnn_mmm.P00` <- Golden `fdNNN_MMM.arc`: convert PAK v2 -> kind-1 archive keeping the members by name and order of the PS2 pack; FBN/HBN/bin/CMR(1,024)/script pass through; the Golden-only members (HBN, `n#_#.*`) are dropped from the PS2 view or served as separate files; **ENV (1,504 -> 1,024) and CMR (608 -> 1,024) need layout conversions that are not RE'd** (both are fixed-size record files; the offsets of the 83 differing bytes of `f001_001.ENV` are in the test fixture list of the owner PC run). Until they are, a field that needs ENV/CMR stays refused by name (G-D1).
2. `FIELD/PACK/Fnnn_mmm.P01` (the `.rws` scenery) <- Golden `fNNN_MMM.arc` `fNNN_MMM.AMD`: **a model route, not a container conversion** (RenderWare stream against Golden AMD): the native Golden model path of the port (as the title and base models) is the intended consumer; no PS2 `.rws` can be synthesised from an AMD.
3. `FIELD/RMD/Mnnn_mmm.RMD` <- Golden `fNNN_MMM_rmd.arc` members `mNNN_MMM.AMD` (324 of 375 names exist in Golden): the same model route.
4. The 20 PS2 ids with no `fd` arc stay refused by name; the Golden-only ids are not requested by the PS2 field table; the route follows the PS2 scheduler's field requests.

## 4. Not verified here

* The ENV and CMR layouts (which fields of 1,504/608 bytes correspond to the PS2's 1,024), the meaning of `.HBN` and the `n/h` tables, and which consumer (PS2 `fldEnv`, `fldCmr`) reads them; no witness of any of the routes.
* The `.P01`/RMD model route needs the Golden model owner (M8c3); nothing here proves a field loads.
