# Golden BF common, battle, event and facility banks: handler catalogue from the original 32-bit build

Status: **OBSERVED structural catalogue** of the 95 handlers outside the field bank that have a function in the 2020 i386 executable (SHA-256 `045df0f213fd65fd2477a7a394bbfb2e2e717b451adb5433995abf728019dfda`). Companion of `bf-field-commands-i386.md`, which defines the evidence method, the dispatcher contract and the address conventions (all addresses are virtual addresses of that image; callee addresses are listed by address only). This is a map for the M11 slices, **not** a behavior specification: a row marked *spawn-or-wait* or *wait-by-name* names the task it drives, and the task's own bodies are not read here.

## 1. What the catalogue is built from

For every ID of the M11 census that has a nonnull function in the 2020 registry (122 IDs; 27 of them are the field bank), the handler body was decompiled with RomWright (headless) and then disassembled linearly: the number of argument-accessor calls, the string constants used for task-name lookups (`0x82BC20`), the task entry points passed to the task constructor (`0x82BA10`), the dispatcher-visible shape and the first callee addresses were collected mechanically. Short bodies and the commands that matter for M11l were read by hand (the *Notes* column). Cells in the *Task names* column are the string constants the body loads for the lookup; a body that waits on several tasks (for example a skip-noise guard plus the feature task) lists them all.

The five IDs that exist in the census but not in the 2020 registry (189, 190, 191, 12364, 12365) are not covered. Note that the 2020 argument counts equal the pinned registries for all 122 shared IDs.

## 2. The wrapper protocol (shape *spawn-or-wait* and *wait-by-name*)

OBSERVED in the bodies of 125, 128, 129, 130, 131, 132, 169, 170, 178, 179 and 182. The interpreter keeps a float *stage* in the context (offset `+0x144` here; the NSO `+0x224` of the M11 handler notes) that is zero when the command is first entered and counts the time spent yielding. A wrapper:

1. **stage == 0:** reads its arguments, creates the feature task with the task constructor and stores the arguments in the task's private block; returns 0 (yield) so the VM re-enters it next frame;
2. **stage != 0:** looks the task up by name; returns 1 (continue; the dispatcher then pops the arguments) when the task is gone, else 0.

So a wrapper's BF-visible behavior is "start the feature and block the script until it ends". Commands that only look a task up by name (*name query*) return 1 or 0 on presence, or read and write fields of the task's private block (the costume accessors in the field document). Results are written only by commands that say so; a native zero here is a yield, **not** a BF value, as in the pinned notes.

## 3. Feature names found in the bodies (leads for M11d..M11l)

These are the build's own task names; they locate the feature behind a command and are not specifications.

| Task name | Commands (all-installed uses) |
| --- | --- |
| `fcl_costume` | 127 (320) |
| `fcl_trade`, `fcl_market`, `fcl_book_store`, `fcl_shop_base` | 126 (133); 129 (461); 128 (496); 137 (97), 184 (15), 185 (18) |
| `cmp_calendar`, `cmp_book` | 125 (36); 130 (60) |
| `cmp_skill_add_proc`, `cmp_skill_add_ex` (skill-card style add transaction, per the names) | 131 (137), 132 (512); 153 (54), 159 (9) |
| `fcl_movie_pslvup` | 166 (25), 185 (18) |
| `sdlScheduler` | 141 (127) |
| `ADN_SERVER_CASH` | 156 (360) |
| `mode_init` | 151 (1) |
| `ch_quiz_qst`, `ch_quiz_answer`, `ch_quiz_result`, `ch_quiz_mc_turn` | 169 (8), 170 (8), 178 (8), 182 (149) |
| `insectCapture` | 179 (9) |
| `fnt_telop_res` | 186 (144) |
| `CLD_TRUE_END_FADE`, `CLD_BALENTAIN_TO_BYEBYE` | 164 (1), 188 (1) |
| `evtPoemRead` | 12352..12354 (8..24) |
| `cmmShowSequence`, `cmmFishingDATA`, `cmmFishingBaitSelect` | 12357 (18); 12359 (27) |
| `cldAnotherWorld`, `cldAnotherWorldEnd`, `cldAnotherWorld2` | 16386 (669), 16387 (588), 16389 (326) |

## 4. The catalogue

Columns: ID, bank (by the packed ID: group 0 common, 2 battle AI, 3 event, 4 facility), registry argument count, all-installed uses, handler address, shape (*empty* = returns 1 with no effect, *direct* = no task, *name query*, *wait-by-name*, *spawn-or-wait*), task names (and, after a slash, the entry address passed to the task constructor), first callee addresses (excluding the common helpers), notes where the body was read by hand.

| ID | Bank | Args | Uses | Handler | Shape | Task names | Callees | Notes |
| --- | --- | ---: | ---: | --- | --- | --- | --- | --- |
| 121 (0x79) | common | 1 | 70 | `0x797e70` | direct |  |  | Timed wait: when i0 > 0 yields (returns 0) while the VM stage float (context +0x144) is below i0; i0 <= 0 never waits. |
| 122 (0x7A) | common | 2 | 234 | `0x7984b0` | empty |  |  | Empty body (returns 1; the two arguments are consumed by the dispatcher only). |
| 123 (0x7B) | common | 0 | 17 | `0x7984c0` | empty |  |  | Empty body (returns 1). |
| 124 (0x7C) | common | 1 | 60 | `0x798500` | empty |  |  | Empty body (returns 1). |
| 125 (0x7D) | common | 0 | 36 | `0x500a20` | spawn-or-wait | `cmp_calendar` / `0x4fffd0` | `0x8e8da4` |  |
| 126 (0x7E) | common | 0 | 133 | `0x5ff7e0` | wait-by-name | `fcl_trade` | `0x795d50` |  |
| 127 (0x7F) | common | 0 | 320 | `0x5ff840` | wait-by-name | `fcl_costume` | `0x795d50` |  |
| 128 (0x80) | common | 1 | 496 | `0x5ff9b0` | spawn-or-wait | `fcl_book_store` / `0x5a2290` | `0x607390` |  |
| 129 (0x81) | common | 0 | 461 | `0x5ff910` | spawn-or-wait | `fcl_market` / `0x5fb950` | `0x607390` |  |
| 130 (0x82) | common | 0 | 60 | `0x4fe1c0` | spawn-or-wait | `cmp_book` / `0x4fdb60` |  |  |
| 131 (0x83) | common | 2 | 137 | `0x524060` | wait-by-name | `cmp_skill_add_proc` | `0x523fe0` `0x541cf0` |  |
| 132 (0x84) | common | 2 | 512 | `0x5240d0` | wait-by-name | `skip noise`, `itfBacklogDraw`, `cmp_skill_add_proc` | `0x523fe0` `0x541cf0` `0x54bb00` `0x54edf0` |  |
| 133 (0x85) | common | 0 | 168 | `0x5ffbe0` | direct |  | `0x540cc0` `0x5ffb00` `0x839900` |  |
| 134 (0x86) | common | 0 | 84 | `0x7bd440` | direct |  |  | Clears bit 1 of the first halfword of the state block of the object held in the global at 0xAFA6B8, when set. |
| 136 (0x88) | common | 0 | 81 | `0x5ffc90` | direct |  | `0x4f0180` `0x4f06c0` | Result = a signed-byte class for the current game date (weather-like; the name is an inference): a forecast override byte (index global `0xD85408`, array at `0xD8540C+3`) wins unless it is -1; otherwise bits of the dword at flags+0x240 choose a fixed class (0x08 -> 0, 0x10 -> 1, 0x20 -> 2, 0x40 -> 3, bit 7 -> 4, 0x100 -> 7); otherwise the byte at `+4` of the date's 6-byte row of the table at `0x9D2630` (the row's byte `+0` is also loaded, but both of its branches test the override the same way, so it does not change the result). The calendar helper `0x4F0180` converts a day index (modulo 366) to month and day from a 12-entry month-length table starting in April; this command computes it and discards it. |
| 137 (0x89) | common | 0 | 97 | `0x5ffce0` | name query | `fcl_shop_base` | `0x791820` `0x839900` |  |
| 138 (0x8A) | common | 0 | 533 | `0x5ffc60` | direct |  | `0x5ffb00` |  |
| 140 (0x8C) | common | 2 | 468 | `0x78e870` | direct |  | `0x78eec0` `0x78f360` `0x78fb50` `0x78fff0` |  |
| 141 (0x8D) | common | 0 | 127 | `0x689a30` | name query | `sdlScheduler` | `0x6623f0` `0x795d50` |  |
| 142 (0x8E) | common | 1 | 56 | `0x765990` | direct |  | `0x4996e0` `0x541cf0` `0x9353c1` | One argument; when i0 != 1 fetches a 0x30-byte record through `0x541CF0`/`0x4996E0` and copies a 0x30-byte stack block into it (a record initialisation). |
| 143 (0x8F) | common | 1 | 9 | `0x7282e0` | direct |  | `0x4f02a0` `0x848910` |  |
| 144 (0x90) | common | 0 | 1 | `0x73a8d0` | direct |  | `0x73a880` |  |
| 145 (0x91) | common | 0 | 1 | `0x73a8f0` | direct |  | `0x82bce0` |  |
| 146 (0x92) | common | 1 | 16 | `0x73ab70` | direct |  / `0x73a930` |  |  |
| 147 (0x93) | common | 0 | 97 | `0x73abe0` | direct |  | `0x82bce0` |  |
| 148 (0x94) | common | 1 | 1546 | `0x797d30` | direct |  | `0x848910` | Random number: takes the next entry of a pre-generated 624-entry random table (refilled by 0x848910 when the index passes 0x26F), scales it to [0,1) and stores floor((i0 + 1) * u) as the result. Same command as the M7b AI reuse. |
| 149 (0x95) | common | 1 | 27 | `0x764630` | direct |  | `0x4f05a0` | One argument; result = the signed byte returned by `0x4F05A0` for it. |
| 150 (0x96) | common | 2 | 4076 | `0x76b0e0` | direct |  | `0x76aa30` | Updater with two arguments through 0x76AA30 (counter/bitmap update and notification enqueue per the M11 command-150 contract). No BF result. |
| 151 (0x97) | common | 0 | 1 | `0x71deb0` | spawn-or-wait | `mode_init` / `0x719920` |  |  |
| 153 (0x99) | common | 2 | 54 | `0x525e70` | wait-by-name | `skip noise`, `itfBacklogDraw`, `cmp_skill_add_ex` | `0x525830` `0x525ae0` `0x526c40` `0x526c80` |  |
| 154 (0x9A) | common | 0 | 360 | `0x764330` | direct |  | `0x763fa0` `0x764090` `0x7641d0` `0x8e6e46` | Saves the 0x29F-dword block at 0x4E0A834 on the stack, runs a reset helper (0x763FA0), then one of two builders (0x764090 when bit 0x10 of the byte at flags+0x28C is set, else 0x7641D0). Pairs with 155. |
| 155 (0x9B) | common | 0 | 387 | `0x7643c0` | direct |  | `0x763fa0` `0x764090` `0x8e6e46` | Reset helper, then 0x764090, copies the saved block back over 0x4E0A834 and sets bit 0x10 of flags+0x28C. With 154 a state snapshot/restore around a scene. |
| 156 (0x9C) | common | 0 | 360 | `0x7b5aa0` | name query | `ADN_SERVER_CASH` |  | When the global at 0x4E5DC6C is nonzero and a task named `ADN_SERVER_CASH` exists, stores 0x16 into halfword +0x02 of its state block (a state change request). Never yields. |
| 157 (0x9D) | common | 8 | 117 | `0x7648a0` | direct |  | `0x753430` `0x757dd0` `0x827250` |  |
| 158 (0x9E) | common | 2 | 54 | `0x5260b0` | direct |  | `0x525ae0` `0x526c40` `0x8e6e46` |  |
| 159 (0x9F) | common | 1 | 9 | `0x5261f0` | wait-by-name | `cmp_skill_add_ex` | `0x4976a0` `0x525830` `0x8486d0` `0x8e6e46` |  |
| 160 (0xA0) | common | 0 | 9 | `0x526410` | direct |  | `0x4976a0` `0x8e6e46` |  |
| 161 (0xA1) | common | 0 | 96 | `0x707e30` | direct |  | `0x708190` | Channel-work wait: on the first entry (stage 0) starts the request through `0x708190` and yields; afterwards yields while the channel work block at 0x4DDC2F4 exists and bit 0x4000 of its halfword +0x06 is clear, else continues. |
| 162 (0xA2) | common | 0 | 176 | `0x707f00` | direct |  |  | Releases the channel work block held at 0x4DDC2F4: clears the global and sets bit 0x8000 in halfword +0x06 of its state block. |
| 163 (0xA3) | common | 3 | 1936 | `0x708030` | direct |  | `0x82c9b0` | Three arguments (flag, mode, value) on the channel work block at 0x4DDC2F4, only while its state is 2. Mode 1: flag set arms a looping request (bit 0x08, copies +0x0C to +0x0E, stores value at +0x0C) or re-arms it; flag clear drops the bit and zeroes +0x0C. Mode 2: flag clear drops bit 0x20 and zeroes +0x10; flag set stores value at +0x10 (refused unless value < the dword at +0x216 of the referenced block). Other modes do nothing. |
| 164 (0xA4) | common | 0 | 1 | `0x4f4630` | wait-by-name | `CLD_TRUE_END_FADE` | `0x4f45b0` |  |
| 165 (0xA5) | common | 2 | 80 | `0x707e90` | direct |  | `0x708190` | As 161 with two arguments read on the first entry and passed to the same starter (the arguments themselves are consumed by the helper). |
| 166 (0xA6) | common | 2 | 25 | `0x5ffe20` | spawn-or-wait | `skip noise`, `itfBacklogDraw`, `fcl_movie_pslvup` / `0x5fbd60` | `0x5fc4d0` `0x75b4c0` `0x75f4c0` |  |
| 167 (0xA7) | common | 2 | 18 | `0x5fffe0` | direct |  | `0x5fc4d0` | Two arguments; result = what `0x5FC4D0` returns for them (written to the BF result register as an integer). |
| 168 (0xA8) | common | 1 | 8 | `0x7151e0` | spawn-or-wait | `evtEvent`, `evtEdit` / `0x710b30` | `0x710cf0` `0x82bdb0` |  |
| 169 (0xA9) | common | 0 | 8 | `0x715340` | spawn-or-wait | `ch_quiz_qst` / `0x713340` | `0x711450` `0x82bdb0` |  |
| 170 (0xAA) | common | 0 | 8 | `0x715420` | spawn-or-wait | `ch_quiz_answer` / `0x714520` | `0x70c2a0` `0x70c320` `0x82bdb0` |  |
| 171 (0xAB) | common | 0 | 200 | `0x6d8950` | direct |  | `0x6cf650` `0x6d3020` `0x6d6ae0` `0x8486d0` |  |
| 172 (0xAC) | common | 0 | 200 | `0x6d8a20` | direct |  |  | Finishing step for the work block at 0xDDC2C4: stores state 0xB in its state block (a halfword when the mode global 0xA566C0 is 1 or 2, a dword when it is 0), clears both globals (mode becomes -1). |
| 174 (0xAE) | common | 2 | 200 | `0x6d8890` | direct |  | `0x6d0c00` `0x6d5060` `0x6d86b0` |  |
| 176 (0xB0) | common | 0 | 36 | `0x716950` | direct |  |  | Result = bit 2 of the dword at offset 0x3C of the block referenced by 0x4DDC32C. |
| 178 (0xB2) | common | 0 | 8 | `0x715560` | spawn-or-wait | `ch_quiz_result` / `0x714b70` | `0x711290` `0x82bdb0` `0x9353c1` |  |
| 179 (0xB3) | common | 0 | 9 | `0x728530` | spawn-or-wait | `evtEvent`, `evtEdit`, `insectCapture` / `0x728660` | `0x82bdb0` `0x832320` `0x8e8da4` |  |
| 181 (0xB5) | common | 0 | 8 | `0x715700` | direct |  | `0x711660` |  |
| 182 (0xB6) | common | 0 | 149 | `0x715730` | spawn-or-wait | `ch_quiz_mc_turn` / `0x715050` | `0x82bdb0` |  |
| 183 (0xB7) | common | 1 | 124 | `0x715f20` | direct |  | `0x715e70` |  |
| 184 (0xB8) | common | 0 | 15 | `0x5ffd80` | name query | `fcl_shop_base` |  |  |
| 185 (0xB9) | common | 1 | 18 | `0x5ffdc0` | name query | `fcl_shop_base` | `0x8e6e46` |  |
| 186 (0xBA) | common | 1 | 144 | `0x699ab0` | wait-by-name | `evtEvent`, `evtEdit`, `fnt_telop_res` | `0x698bb0` |  |
| 187 (0xBB) | common | 0 | 120 | `0x7157f0` | direct |  | `0x70c750` |  |
| 188 (0xBC) | common | 0 | 1 | `0x4f90d0` | wait-by-name | `CLD_BALENTAIN_TO_BYEBYE` | `0x4f9030` |  |
| 8468 (0x2114) | battle | 2 | 72 | `0x438300` | direct |  |  |  |
| 8469 (0x2115) | battle | 1 | 9 | `0x433430` | direct |  | `0x432750` |  |
| 8470 (0x2116) | battle | 1 | 27 | `0x438470` | direct |  | `0x8486d0` |  |
| 8471 (0x2117) | battle | 2 | 54 | `0x439ba0` | direct |  | `0x4321b0` |  |
| 8472 (0x2118) | battle | 0 | 9 | `0x43bcb0` | direct |  |  | Result = actor state class: -1 when the actor record has a pending link (+0x28 nonzero); otherwise the halfword at +0x1E when it is 1 or 2; otherwise 3 when flag 0x20000000 of +0x0C is set, else 0. |
| 8473 (0x2119) | battle | 1 | 27 | `0x435f90` | direct |  |  |  |
| 8474 (0x211A) | battle | 0 | 63 | `0x43bd10` | direct |  |  | Result = bit 29 (0x20000000) of the actor flags dword at +0x0C. |
| 8475 (0x211B) | battle | 0 | 9 | `0x43bd40` | direct |  |  | If the actor record dword at +0xCC0 is nonzero: clears it, stores 0x25 into halfword +0x45C of the calling context block, installs two callbacks (`0x40C520`, `0x40C6A0`) in the actor at +0xBB0/+0xBB4, records the context block at +0xBB8, sets byte +0x30 of that block to 1 and sets bit 0x20 of the actor dword +0x10; result 1. Otherwise result 0. |
| 8477 (0x211D) | battle | 0 | 9 | `0x43bdb0` | direct |  |  | Returns 1 (continue) when the dword at +0x08 of the head record of the list at 0xDDC024 is zero, else 0 (yield). |
| 8478 (0x211E) | battle | 6 | 27 | `0x43bdd0` | direct |  | `0x42eca0` | Six arguments. i0 (nonzero selects class 2, zero class 1) and i1 (unit mask) go to the unit lookup `0x42ECA0(mask, class, 0x80000)` over the battle unit list at +0x184 (a unit whose state bits +0x20 & 9 are both set, whose index bit +0xA2 is in the mask, and, because of the 0x80000 argument, with a live record). If found: stores i2, i3, i4, i5 as bytes +0xE10, +0xE11, +0xE12, +0xE13 of the unit presentation block (+0x38 -> +0xA08). |
| 8479 (0x211F) | battle | 1 | 18 | `0x43be80` | direct |  |  |  |
| 8480 (0x2120) | battle | 5 | 9 | `0x43b930` | direct |  | `0x42eca0` `0x489590` `0x48d500` `0x48d6a0` | Five arguments. Same unit lookup with (i0, i1). If found: three presentation calls on the unit block: `0x48D6A0(unit, 4)`, `0x489590(unit, i2, i3, i4, <float constant>)`, `0x48D500(unit, 4)`. |
| 8481 (0x2121) | battle | 1 | 270 | `0x433300` | direct |  | `0x432750` |  |
| 8482 (0x2122) | battle | 0 | 18 | `0x43beb0` | direct |  | `0x40f710` `0x489590` | Over the battle unit list at +0x18C (linked through +0xA88): sets bit 0x40 of each unit's halfword +0x9D8 and bit 1 of the battle block dword +0xF74, calls `0x489590(0, 1)` for each unit that is neither flagged 0x80000 nor without its record link, then sets bit 2 of +0xF74. Only when helper `0x40F710` says so. Pair of 8483. |
| 8483 (0x2123) | battle | 0 | 18 | `0x43bf40` | direct |  | `0x40f710` `0x489590` `0x489830` | Reverse of 8482: clears bit 1 of +0xF74, clears bit 0x40 of each unit's +0x9D8, calls `0x489830` and `0x489590(8, byte +0x9FC)` for each eligible unit, clears bit 2 of +0xF74. Only when helper `0x40F710` says so. |
| 8484 (0x2124) | battle | 1 | 9 | `0x439110` | direct |  | `0x42ee20` |  |
| 8485 (0x2125) | battle | 1 | 9 | `0x439160` | direct |  | `0x430b30` `0x8486d0` |  |
| 12349 (0x303D) | event | 0 | 8 | `0x567cf0` | direct |  | `0x54b8b0` `0x54bc50` |  |
| 12352 (0x3040) | event | 0 | 8 | `0x59d570` | name query | `evtPoemRead`, `evtEvent`, `evtEdit`, `skip noise`, `itfBacklogDraw` / `0x59d0d0` | `0x82bdb0` |  |
| 12353 (0x3041) | event | 0 | 8 | `0x59d6f0` | wait-by-name | `evtPoemRead`, `skip noise`, `itfBacklogDraw` |  |  |
| 12354 (0x3042) | event | 1 | 24 | `0x59d680` | wait-by-name | `evtPoemRead` |  |  |
| 12355 (0x3043) | event | 2 | 617 | `0x59d780` | direct |  |  | Setter into a global array of ten dwords at 0xDC6DE0: `i0` is the index (unsigned compare, so a negative index is out of range), `i1` the value; an index of 10 or more does nothing. |
| 12356 (0x3044) | event | 1 | 18 | `0x56aa30` | spawn-or-wait | `evtEvent`, `evtEdit` / `0x56a8c0` | `0x4052c0` `0x505720` `0x82bdb0` `0x8e6e46` |  |
| 12357 (0x3045) | event | 4 | 18 | `0x56ab90` | spawn-or-wait | `cmmShowSequence` / `0x55d2c0` | `0x4052c0` `0x82bdb0` `0x8e6e46` |  |
| 12359 (0x3047) | event | 1 | 27 | `0x56a6f0` | spawn-or-wait | `evtEvent`, `evtEdit`, `cmmFishingDATA`, `cmmFishingBaitSelect` / `0x56a200` | `0x560320` `0x568620` `0x82bdb0` |  |
| 12360 (0x3048) | event | 1 | 144 | `0x59d7c0` | direct |  |  | Getter of the same array: `i0` index; result = the stored dword, or all ones when the index (signed compare) is 10 or more. **There is no lower bound**: a negative index reads the dword in front of the array. |
| 12361 (0x3049) | event | 2 | 108 | `0x59b9b0` | direct |  | `0x599db0` `0x59a020` `0x59a080` | Two arguments consumed by the helper chain `0x599DB0`, `0x59A020`, `0x59A080` (the same chain as 12362; bodies not read here). |
| 12362 (0x304A) | event | 2 | 108 | `0x59ba80` | direct |  | `0x599db0` `0x59a020` `0x59a080` | Identical body to 12361 (same two-argument helper chain). |
| 12363 (0x304B) | event | 0 | 333 | `0x54c830` | direct |  | `0x54b8b0` |  |
| 16384 (0x4000) | facility | 0 | 351 | `0x797c00` | empty |  |  |  |
| 16385 (0x4001) | facility | 0 | 742 | `0x765be0` | direct |  / `0x4f7530` | `0x82dbe0` |  |
| 16386 (0x4002) | facility | 0 | 669 | `0x765c50` | name query | `cldAnotherWorld` |  |  |
| 16387 (0x4003) | facility | 0 | 588 | `0x765c70` | spawn-or-wait | `cldAnotherWorldEnd` / `0x4f7700` |  |  |
| 16389 (0x4005) | facility | 0 | 326 | `0x765d50` | name query | `cldAnotherWorld2` |  |  |

## 5. Status and next reading order

* **READ** in this catalogue: the shape of all 95; the full bodies of the *Notes* rows (including the five assist/follow-up AI handlers 8475, 8477, 8478, 8480, 8482 and 8483 that the M7b reuse does not cover, at structure level: the unit-lookup, flag and presentation-call sequences, not their gameplay meaning).
* **Not read:** the task bodies behind every spawn-or-wait row, the direct rows without a note, and all persistent writes (M11m).
* Highest-value next reads, by uses: 163 (1,936), 148 is done, 138 (533), 128 and 129 (shops), 132 (512), 140 (468), 127 (320), 154/155 (snapshot) and the facility bank 16385..16389 (326..742 uses each).
