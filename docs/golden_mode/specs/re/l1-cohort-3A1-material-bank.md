# L1 cohort 3A1: material windows and fixed category references

## Decisions and full logical banks

**4 PROVEN /72 PS2 B**, all **pending-seam**: date bank006450b0/48B and category-reference aliases0064a078/4B,0064a07c/4B,0064a080/16B. The [complete card](l1-cohort-3A1-material-bank-proof.json) records full payloads, source/member/code hashes, bounds and every old reader. No c5 row is edited.

### Full material-window bank

`data.cpk::init_free.bin::init/fclTable.bin::fclWeaponTalkMat.ftd` is64B: header `[44,11,0,0]`, **11*4B declared payload at16..60**, then4B member alignment. Each record is four u8s: startMonth,startDay,endMonth,endDay. The entire44B payload equals the old logical date bank; the old48B partition's last4B are alignment, not a twelfth interval. The eleventh declared tuple is00000000: the old do/while visits the sentinel then exits, while Golden's counted loop explicitly skips all-zero tuples. The English overlay's complete64B member was independently extracted and equals the common member.

This is not byte-identity retention. Old sole reader332520 consumes full inclusive date intervals before material candidate selection. Actual native174430 requests/waits/copies `init/fclTable.bin`, resolves the member, pairs data+16 with header count and publishes through19c250. Common198910 case9 consumes the counted bank, inclusive April-origin calendar helperca2a0, three-class candidate producer19ddb0, actual positive-count RNG and real material message/slot paths. Steam2488ef registration and281bf0's four-byte/count/all-zero-skip/inclusive checks independently establish the same bank role.

**required_seams=[golden-native-driver:weapon-material-windows]** covers332520 and all translated/inlined/native aliases. Preserve actual Golden ordinal/date conversion, candidate availability/quantities, empty-candidate behavior, at most one positive-count RNG selection and real message/item/category/status/backing lifetimes. Coordinate [c5's whole weapon BMD proof](l1-c5-weapon-message-bank-proof.json), including material15/16/17; do not globally replace numeric message IDs. This source proof does not certify old100*monthrank+day arithmetic, the old1536-item scan or PS2 work layouts. No guessed48B native span, zero-input/empty-loader substitute or PS2-table fallback.

### Full category-reference bank

The old objects are **pointers, not scalar state**. The complete old24B bank is three4B pointers to `Weapon`, `Armor`, `Accessory`, then12B zero alignment. Sole reader332370 selects Armor for oldflagE, Accessory forF, otherwiseWeapon, and formats the actual category substitution.

Main approves a **PROVEN-code fixed category-reference schema**:

| Old row | Semantic reference | Golden English FTD row |
|---|---|---:|
|0064a078|Weapon|0|
|0064a07c|Armor|1|
|0064a080|Accessory|2|

The complete English `data_e.cpk::init_free.bin::init/fclTable.bin::fclWeaponCategoryName.ftd` has header **[102,3,0,0]**, three **34B** records at16..118, and10B member alignment in128B. Every record is resolved and hashed. The neutral member instead has96B/three32B Japanese records; it is **not** the admitted English source. FIGS44B records are also outside this admission.

The actual paired chains are **NSO198910→111da0→172510** and **Steam281a40→246060**: native item category comes from record+0/stride68, the named FTD resolver uses English stride34, and the real material formatter supplies category slot1/message16or17 while preserving item slot0 and empty/material quantities. Identical English text alone is not the proof.

**required_seams=[golden-native-driver:weapon-material-category]** covers332370 and every alias. In Golden English mode retire the old physical pointer cells and resolve the typed FTD references through the actual native provider. **No physical pointer overwrite, invented guest/native addresses, other-locale or work-layout compatibility claim.** The original alignment zeros are not additional Golden references.

## Exercised static evidence

`"<git-install>/bin/bash.exe" -c 'export PATH=/usr/bin:/bin:$PATH; <python>/python.exe <scratch>/GoldenRE-notes/l1/l1c3A1_material_bank_proof.py'`

Observed after the exact887dcc sanitation base: `QUALIFIED4/72B; COMPLETE_MATERIAL11X4_PAYLOAD44B; ALL_OLD_USERS; ENGLISH3X34_CATEGORY_REFERENCES; STEAM_NSO_REGISTRATION_AND_REAL_FORMATTERS; NO_POINTER_OVERWRITE_OR_OTHER_LOCALE_CLAIM`.

Five new Romwright analyse-function/worker pairs succeeded0/0:172510,19ddb0,ca2a0,c9d40,174430. The actual common-shop function index is undersized: the card explicitly hashes a bounded ordinary material window19b7c0..19b9c0, not a falsely asserted full-function envelope. Full existing c5 decompilation and its whole-bank proof are independent context, not a substitute for the actual typed/calendar reader proof.

All foreign raw canonical/archive/triage lines were preserved. Source proofs are not runtime/native-provider qualification. No build, verify, objdiff, unittest, BBV, CI, game/emulator execution or `.arch` decoding was run. Main owns repository checks; M6c owns native binding.
