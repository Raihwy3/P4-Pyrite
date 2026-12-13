# Model kinds: the generic model-path callback of both games, the kinds the port does not name yet (field 9, weapon 7/10, symbol 8, facilityp 11) and the shadow-symbol models

Status: **measured in both executables; reference table, tests and a data map**: `tests/golden_model_kinds.py` (the kind table, the PS2 and Golden name builders, the jump-table readers), `tests/golden_model_kinds_test.py` (`golden_model_kinds`) and `golden-model-kinds-map.json` (the two jump tables with their handler groups, the format strings, the constant-kind call sites of the PS2 model creator, the 205 facility ids and the 243 Golden persona ids; no model bytes). Sources: the PS2 executable (`SLUS_217.82`, SHA-256 `f90675b8a38138ddb5dc5cdf641550f41800fcb86bb499c586073e964fb41836`), the 2020 i386 `P4G.exe` (SHA-256 `045df0f213fd65fd2477a7a394bbfb2e2e717b451adb5433995abf728019dfda`), the PS2 disc (`MODEL/FACILITYP`, `MODEL/SYMBOL`) and Golden's `data.cpk`. Notation: addresses and offsets are hexadecimal unless a value is a plain count; **kind** = the u16 type the guest passes with the model id (`Model+0xD4`, id at `+0xD6`).

## 1. Why this document

The stage-A selector (`p4_golden_game_model_name`, `src/platform/golden/golden_model_game.c`) names kinds 1, 2, 3, 4 and 5 and refuses every other kind with `pending:U12-model-kind-selector`. The witness that reached the Dojima house (field `f008_002`) stopped there with a kind it could not name. This is the full table of both callbacks, so every kind is answered at once, and one place (section 4) where the port's table and the executables' disagree.

## 2. The two callbacks

* PS2: the registration function `0x2312E0` installs the path callback **`0x2308A0(kind, id, out)`**; it switches on `kind & 0xFFFF` through a **12-entry jump table at `0x747B40`** (kinds 0..11) and `sprintf`s `<base><format>` into `out`.
* Golden (2020 i386 image): `0x73D240(kind, id, out)` switches on `kind - 1` through an **11-entry jump table at `0x73D37C`** (kinds 1..11; kind 0 wraps above the range check and gets no name) and `sprintf`s `model/` + format, then appends the code-authored suffix **`.AMD`** (the dword at `0x97EFC0`, the byte at `0x97EFC4`).

**The two tables are the same table.** Handler groups (kinds that share a jump target), from the committed map and re-read by the test with `P4PC_PS2_ELF` / `P4PC_GOLDEN_I386`:

| | groups |
|---|---|
| PS2 | `{0, 4, 6}` (no name), `{1}`, `{2}`, `{3}`, `{5}`, `{7, 10}` (weapon), `{8}`, `{9}`, `{11}` |
| Golden | `{1}`, `{2}`, `{3}`, `{4, 6}` (no name), `{5}`, `{7, 10}`, `{8}`, `{9}`, `{11}` |

| kind | meaning | PS2 name (after the base) | Golden name (after `model/`, + `.AMD`) | id |
|---:|---|---|---|---|
| 0 | none | no name | no name | - |
| 1 | player | `player/bc%03X.RMD`, `_c1`, `_c9` variants; id 3 takes a weapon branch (equipment lookup `0x106CD0`, then `weapon/wp%03X(_c1).RMD`) | `player/bc%03X` or `player/bc%03X_c%x` (costume) | character |
| 2 | enemy | `model_btl/enemy/em%03X.RMD` | `enemy/em%03X` (packed route: `model/pack/em%03x.pac`) | enemy id |
| 3 | persona | `model_btl/persona/ps%03X.RMD` | `persona/ps%03X` | persona id |
| 4 | **memory** | **no name** | **no name** | see section 3 |
| 5 | npc | `npc/n%d_%d.RMD` or `npc2/n%d_%d.RMD` through the helper `0x231550` | `npc/n%d_%d` / `npc2/n%d_%d` through `0x73D8F0` (see `l1-directory-resource-routes.md`, model-npc) | (npc id, variant) |
| 6 | none | no name | no name | - |
| 7 | weapon | `weapon/wp%03X.RMD` | `weapon/wp%03X` | weapon id |
| 8 | symbol | `symbol/es%03X.RMD` | `symbol/es%03X` | 1, 2 (section 5) |
| **9** | **field** | `field/fc_%02d_%02d.RMD` | `field/fc_%02d_%02d` | `(major << 8) | minor` |
| 10 | weapon | the same format as 7 | the same format as 7 | weapon id |
| 11 | facilityp | `facilityp/fp%03X.RMD` | `facilityp/fp%03X` (**the file does not exist in Golden**, section 6) | persona id |

(The Golden `fc_%02d_%02d` arguments are the high and low byte of the u16 id, as in `l1-directory-resource-routes.md`.)

## 3. Kind 4 is not a path kind

In both games kind 4 reaches the no-name exit of the callback. The PS2 model creator `0x4779B0(kind, id, ...)` is called with the constant kind 4 only through the two **memory wrappers `0x477E80` and `0x477F10`** (8 call sites; they hand the new model a buffer through `0x47AFF0` / `0x47AFD0`): the earlier documents name the editor model (kind 4 / id `0xFFFF`) and the startup model (kind 4 / id 2000) among them, the title characters use the same seam: a kind-4 model is created from memory, not from a name (inferred from the call sites; no witness). Constant-kind sites of the path wrapper `0x478140` (all in the committed map, `ps2.kind_call_sites`): kind 1 (`0x162680`), 5 (`0x298550`), 8 (`0x163990`, `0x165270`), 9 (`0x1658B0`), 11 (`0x349C50`); the other sites pass a computed kind.

## 4. Disagreement with the port's selector (to be checked against the guest's own request)

`golden_model_game.c:62` names **kind 4** as the field model (`model/field/fc_%02u_%02u.AMD`) and `tests/golden_model_game_test.c:135` pins it (`expect_name(4, 0xFF01, ...)`). In both executables the field name builder is **kind 9** and kind 4 has no name. `l1-directory-resource-routes.md` says the same ("both callbacks distinguish field kind 9 and NPC kind 5"). The port's `case 4` can only be right if the guest passes kind 4 for a model whose name it expects from the callback; nothing in the PS2 code does (section 3). The selector therefore lacks the kinds the executables define: **7, 10 (weapon), 8 (symbol), 9 (field), 11 (facilityp)**. Proposed answers: add `case 9` (field, the formula of `case 4`), `case 7:`/`case 10:` -> `model/weapon/wp%03x.AMD`, `case 8:` -> `model/symbol/es%03x.AMD`, `case 11:` -> `model/persona/ps%03x.AMD` (section 6); keep kind 4 refused unless a witness shows the guest asking for a name with it.

## 5. Shadow symbols (kind 8)

`k_fldUnit.c` (`0x163990`, the field-unit constructor; assertion string `encount(0x%X)`) creates the symbol with **kind 8, id 1 or 2**: by the branch structure at `0x163ADC..0x163B28` the unit's class value (read as the encounter class from the assertion text) 0 gives id 1, 1 gives id 2, 2 gives a coin flip (`0x3B7060() & 1`, plus 1); the variant is kept in the byte at unit `+0x1CA` and `0x165270` reloads all 15 unit slots with `variant + 1`. So the PS2 asks `MODEL/SYMBOL/ES001.RMD` and `ES002.RMD` only (the odd-extension `RMD_`, `RMD__`, `RMD___` files are never requested by name). Golden serves them from `model/symbol/es001.amd` and `es002.amd` by identity; **`es003.amd` (textures `s_0c5_*`) is Golden-only and cannot be requested by the PS2 code** (its use is the Golden-side rule for a symbol class the PS2 does not have: not reachable in stage A).

## 6. Kind 11 = `FACILITYP/FPnnn` = the combine effect's persona model

* The only constant kind-11 creation is `0x349C50`, the state machine of the task **`CmbEffModelDraw`** (created by `0x34A4F0`, source `y_fclModel.c`): the model of the persona shown by the combine (fusion) effect, id = a u16 of the task block. It is a Velvet Room feature, not a field one.
* Golden has **no `model/facilityp`** in `data.cpk` (0 members), but its callback still carries the format. The PS2 `MODEL/FACILITYP` holds 256 files, `FP000..FP0FF`: **205 are distinct models, 51 are one identical 60,369-byte placeholder** (ids 0, 0x49, 0xCF..0xFF). The 205 real ids are **a subset of Golden's `model/persona/psNNN.amd` ids** (all 205 present; Golden has 243 persona models, the 38 extra ids are ids the PS2 holds a placeholder for). So the id is a persona id and **kind 11 / id N is served by `model/persona/ps<N>.amd`**; the placeholder ids need the same member when Golden has one (`golden_persona_not_real_fp` in the map: 38 ids) and otherwise a refusal by name.
* Not verified: that the PS2 `CmbEffModelDraw` model slot accepts the persona AMD the way kind 3 does in battle (no witness); the pose/animation the effect plays is the combine owner's work.

## 7. Not verified

* Nothing here ran in the port. The kind-1 weapon branch for id 3 (PS2 only: Golden's kind-1 case has none) is documented, not explained.
* Which kind the Dojima-house stall asked for is not in the repository (the log line names type and id: compare it with section 2).
