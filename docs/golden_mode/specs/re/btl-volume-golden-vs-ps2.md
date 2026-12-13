# The PS2 battle volume (`BTL.CVM`) against Golden's files, the enemy PAC containers, and the enemies of the first dungeon

Status: **census measured; route design with open items** (no conversion written, nothing witnessed): reference and test `tests/golden_btl_census.py`, `tests/golden_btl_census_test.py` (`golden_btl_census`), data `golden-btl-census-map.json` (counts, derived id sets, the ENCOUNT.TBL hash; no file bytes). Read from the owner's PS2 image (the **second volume** `BTL.CVM`, read with the walker of the DATA volume at lba 621) and the Steam install (`data.cpk`). It answers the second priority of the dungeon request: what the first symbol encounter in the castle will ask for, and how Golden's files stand against it.

## 1. The volume and what the port serves of it

The disc image holds four volumes: `DATA.CVM` (served by the Golden VFS), **`BTL.CVM`** (lba 621, 321,630,208 bytes, **1,750 files**), `BGM.CVM` and `ENV.CVM`. The VFS keys name the directory only (`BATTLE/EFFECT/BTLEFF.BIN`, not the volume), and of the battle volume it routes a handful: `BATTLE/EFFECT/BTLEFF.BIN`, `BATTLE/EFFECT/SHADOW_S.BED`, `BATTLE/PANEL/BTLPANEL.BIN`, `BTLPNLOP.BIN` and the `CORSOL_08.TMX` raster. **Nothing else of the 1,750 files has a route**, so the first battle asks for files the VFS cannot answer (the first one the guest opens is probably a `BATTLE/*.TBL`; the order was not traced).

| class (map key `ps2_btl_classes`) | PS2 files | Golden counterpart | verdict |
|---|---|---|---|
| `BATTLE/*.TBL` (AICALC, ENCOUNT, EFFECT, MODEL, MSG, PERSONA, SKILL, UNIT) + `BSV105/108.BVP` | 10 | `init_free.bin::battle/{SKILL,UNIT,MSG,PERSONA,ENCOUNT,EFFECT,MODEL,AICALC}.TBL` (data.cpk); the BVP files are inside `battle/battle_pack.bin` / `battle_pack2.bin` (PAK v1: `btleff.bin`, `BSV105/108.BVP`, `SK_FLASH.vag`, `panel/btlpanel.bin`) | layouts and deltas: `battle_tables.md` (formations renumbered 912 -> 944, party model rows 332 -> 382, enemy rows 336 -> 368, effect rows 440 x 4 -> 472 x 12); no converter to the PS2 shape is wired into the VFS |
| `MODEL_BTL/PACK/EM%03X.PAC` (enemy models) | 336 | `model/pack/em%03x.pac`, 332 files | same file id for **311**; 25 PS2-only ids, 21 Golden-only ids (section 2) |
| `MODEL_BTL/ENEMY/EM1xx.ACX` | 14 (ids 0x100..0x10B, 0x10E, 0x112) | none (no `.acx` in `data.cpk`) | each id also has a PAC; Golden's pac of that id (0.75..1.5 MB) holds the model; the ACX role is not verified |
| `MODEL_BTL/PERSONA/PS%03X.RMD` | 256 | `model/persona/ps%03x.amd`, 243 files | same ids; PS2-only: 0, 226..231, 250..255 (13) |
| `SKILL/NNN.BED` + `NNN.SE` | 976 files (512 ids) | `skill/NNN.pac` = PAK v2 `{NNN.BED, NNN.acb}` (the sound is a CRI ADX2 cue bank, not an `.SE`), 511 files | BED = the BED400 skill effect of `btleff-bin-golden-vs-ps2.md` (same builder rules); `.SE` vs `.acb`: no conversion |
| `BATTLE/BOSS/E2xx.BIN` | 16 | `battle/boss/*`, 18 files | **all 16 names exist in Golden** |
| `BATTLE/CUTIN/*.EPL` | 131 | `battle/cutin/*` | 126 names exist; PS2-only: `SYOUDAKU.EPL`, `SYOUKAN.EPL`, `SYOUKAN/SYKN_E112.EPL`, `TASUKE_HE.EPL`, `TOKUSYU.EPL` |
| `BATTLE/RESULT`, `BATTLE/PANEL`, `BATTLE/EFFECT` | 6, 3, 2 | `battle/result`, `battle/panel`, `battle/effect` | panel / effect routes exist; result: no route |

## 2. Enemy models

* **Container.** PS2 `EMxxx.PAC` is a **kind-1** archive (0x100-byte headers `{name[0xFC], u32 size}`, payloads aligned to 0x40) with exactly two members **`{emxxx.RMD, emxxx.se}`** (all 336). Golden `emxxx.pac` is **PAK v2** (`u32 count`, then `{name[32], u32 size, payload}`) with exactly two members **`{emxxx.se, emxxx.AMD}`** (all 332): the order is swapped, the model is an AMD (textures external, `tex2/model/enemy/emNNN/*.dds`), and the `.se` banks differ in size (`em001`: PS2 69,696 bytes against Golden 49,728). So the shape of a conversion is a re-wrap, exactly the shape the title models use (`tc01..08.RMD` carry `fc00N_title01.AMD` through the model-memory seam): `emxxx.RMD` := Golden's AMD payload, `emxxx.se` := a PS2-shaped sound bank (silent stand-in, as `COMSE`/`BSE`). **Whether the battle model loader accepts an AMD in that slot is not verified** (the title route proves the seam for the title task only), and the enemy motions (Golden: inside the AMD; PS2: the RMD plus, for 14 ids, the ACX) are the model-motion owner's work.
* **Ids.** Both volumes name the file by the enemy id in hex; `MODEL.TBL` block 1 (336 x 232 on the PS2, 368 x 232 in Golden) is the enemy parameter table, **the rule that turns an enemy row into a pac name is not verified** (identity is assumed by both file sets and by the formation tables below). PS2-only ids: 0, `0x116..0x11F` (10), `0x140..0x147` (8), `0x14A..0x14F` (6): 25; Golden-only ids: `0x150..0x164` (21). Golden's own table has 368 enemies (ids `0x165..0x16F`, 11 of them, have no pac in `data.cpk`).
* **Shadow symbols on the floor** (the visible enemy that starts the battle): PS2 `MODEL/SYMBOL/ES001.RMD` and `ES002.RMD`, each with the odd-extension variants `RMD_`, `RMD__`, `RMD___`; Golden `model/symbol/es001.amd`, `es002.amd`, `es003.amd` (textures `tex2/model/symbol/esNNN/s_*.dds`). The mapping of the variants is not decoded.
* **Party field models**: PS2 `MODEL/FIELD/FC_01_00..13`, `FC_02..08_10/20`, `FC_18_*`, `KASA_TOUMEI` (27 files) against Golden `model/field/fc_*.amd` (more files); same naming. **Object models by script** (`FIELD/GRMD`): PS2 `DOBJ000/044/046/047/048`, `FOBJ101/102/103`; Golden `dobj044/046/047/048/049`, `fobj102`, `fobj103`: the first dungeon (major 40) uses none of the dobj files; `fobj102` (PS2 13 KB, Golden 2,912 bytes) is the only model a script creates (`FLD_NPC_MODEL_LOAD(-1, 102)`).

## 3. The enemies of the first dungeon (indicative)

The PS2 `BATTLE/ENCOUNT.TBL` is 63,744 bytes = blocks `912 x 24` (formations: five u16 enemy ids at +8), `160 x 10` (**selectors by `DUNGEON.BIN` step**: u16 weighted group at +0, u16 record group at +6), 200, `56 x 248` (weighted groups: 8-byte header, then 60 pairs `(u16 formation, u16 weight)`; the last pair of every group is padding), `75 x 348`, and 68 trailing zero bytes (layout as `battle_tables.md`, decoder `golden_btl_census.step_enemies`). For the steps of the first dungeon (`dungeon-floors-golden-vs-ps2.md` section 2) the selectors give:

| step | weighted group | note |
|---|---|---|
| 6, 7, 9, 15, 16, 17 | 0 | no weighted group (the guest's meaning of group 0 is **not verified**: no random encounters?) |
| 8, 18, 19 | 1 | formations 16..19, 882: enemies 5, 17, 38 |
| 10 | 48 | enemies 5, 79, 87, 174 |
| 11 | 45 | enemies 5, 79, 87, 174, 195, 230, 239 |
| 12 | 46 | enemies 5, 13, 79, 87, 174, 195 |
| 13 | 47 | enemies 9, 13, 70, 71, 174, 178, 219 |
| 14 | 49 | enemies 9, 13, 70, 71, 174, 178, 195, 219 |

**15 enemy ids in all: 5, 9, 13, 17, 38, 70, 71, 79, 87, 174, 178, 195, 219, 230, 239** (`em005`, `em009`, `em00d`, `em011`, `em026`, `em046`, `em047`, `em04f`, `em057`, `em0ae`, `em0b2`, `em0c3`, `em0db`, `em0e6`, `em0ef`); **all 15 have a PS2 `EM` pac and a Golden `em` pac of the same id** (the test checks the Golden members `{se, AMD}` of each). Boss: the castle boss file is `BATTLE/BOSS/E2xx.BIN` (16 files, all with a Golden name); which one is the first dungeon's boss was not traced.

## 4. What this means for the boot

1. The battle volume needs its own VFS routes: tables (from `init_free.bin::battle/*.TBL` through the PS2-shaped converters of `battle_tables.md`), the enemy pacs of section 3 (the party models (`MODEL/PACK/BC001..BC008*.PAC` of the DATA volume) and the persona models `MODEL_BTL/PERSONA` that the formation draws), `BATTLE/BOSS`, `BATTLE/CUTIN`, skills `SKILL/NNN.BED` (BED400 with the builder rules of `btleff-bin-golden-vs-ps2.md`; `.SE` silent).
2. For the first dungeon only **15 enemy models** and the skills of those enemies are needed, not 336: route by id on demand.
3. **Open, in the order a witness will hit them**: the first file the guest asks from the battle volume; whether the battle model loader takes an AMD in the RMD slot; the `MODEL.TBL` enemy row -> pac rule; the 14 ACX roles; the `.SE` banks against Golden's `.se` / `.acb`.
