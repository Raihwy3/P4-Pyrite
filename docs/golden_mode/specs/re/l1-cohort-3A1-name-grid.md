# L1 cohort 3A1: complete English name-entry glyph grid

## Decision and complete value

Main admits **007485d0:1 PROVEN /240 PS2 B** from **Steam `.sdata` RVA912f90..913080, raw911b90..911c80**, the complete **120 signed16 entries,6rows*20columns,40B row stride**. This admission is **English locale1 only**. It implies **no other-locale, sprite/font-record or native-work-layout compatibility**. The [full proof card](l1-cohort-3A1-name-grid-proof.json) records every entry, exact span/image hashes and independently matching NSO `7100638682..7100638772`.

The first5 old glyph IDs0..4 become97..101; subsequent columns and punctuation also change. Capacity equality is not byte equality or rendering equivalence. The row remains **pending-seam**, not runtime closure.

## All three old users and structural correspondence

- **Movement29ecb0:** preserves previous row/column/cell, applies held-versus-edge directional wrapping over6rows/20columns, skips negative signed16 holes, maps `col%5+row*5+(col/5)*30`, and signals selection change. NSO282940 contains the corresponding locale1 cursor branch with the complete same grid/hole/wrap protocol, together with keyboard/input behavior. **Steam3ef020..3ef7d4 now independently proves this movement:**3ef045 materializes the actual image base inr14; indexed signed16 comparisons at3ef174/3ef2a1/3ef3f9/3ef556 implement the four directional hole-skip loops using RVA912f90, with final-cell validation at3ef71f. Previouswork fields+2c/+30/+34 and edge/held wrap behavior correspond. Other native locale branches have7rows and are not substituted for this table.
- **Keyboard draw2a03b0:** iterates the grid, skips negative glyphs and draws with selection/cursor fades and two name buffers. Steam **3f44d0** materializes912f90; **3f44e2** reads a16-bit cell and **3f44ea** branches around negative entries before actual native sprite drawing. The NSO282940 consumer independently establishes the same table role.
- **Reveal draw2a12e0:** gates per-cell/row animation tracks before drawing the same signed grid. Steam **3f5bf8** independently materializes912f90, tests active track flag+8c, then **3f5c52/3f5c58** read/test/skip the signed cell before native drawing. NSO285bd0 is the paired reveal consumer of the same complete English table.

The ordinary Steam code windows are actual unwind fragments3f3b43..3f4662 and3f5844..3f5f6e, not asserted independent complete high-level functions. Native task/resource context is positive: NSO281ab0 stages `dict/nEntry.arc`, `p4p_nameent01x2.spr`, `mNameTable.bin` and the priority15 `M_Name_KeyProc` child with36e0B work/init2828b0; Steam3f7310 is an actual corresponding `M_Name_KeyProc` registration. This is not proof from a module label or byte scan alone.

The equal240B Steam copy at913df0 is in the separate CKfamily (draw3fd037/reveal3fe614), **not** the admitted source. The unrelated `init/keyboard.spr` consumer17f9c0 draws controller-button icons and is not this keyboard.

## Required native binding

**required_seams=[golden-native-driver:name-entry-grid]** covers **all three old users and every translated/inlined/native alias**. Use the complete qualified English source with its actual Golden glyph assets, native geometry, input/selection/reveal/task lifetimes and sound side effects. Do not mix new IDs with PS2 sprites, truncate a grid, overwrite unrelated work layouts or retain a PS2-table fallback in Golden mode.

At admission Main allowed the then-unpaired Steam cursor as an informational open consumer rather than a source prerequisite. **That informational source debt is now resolved by the positive3ef020 correspondence above:** all three roles have ordinary Steam and NSO source witnesses. The static xref inventory missed image-base-plus-indexed-RVA operands; no-reference was never absence proof. Native provider/runtime binding remains pending, with exactly the same English-only/layout limits and required seam. The sealed Steam span is the runtime source; never load the NSO/private extracts at runtime.

## Exercised static evidence

`"<git-install>/bin/bash.exe" -c 'export PATH=/usr/bin:/bin:$PATH; <python>/python.exe <scratch>/GoldenRE-notes/l1/l1c3A1_name_grid_proof.py'`

Observed after completing the register-based cursor witness: `QUALIFIED1/240B; COMPLETE_ENGLISH120S16_6X20_GRID; ALL_3_OLD_USERS; STEAM_AND_NSO_ALL3_MOVE_DRAW_REVEAL; REGISTER_BASED_CURSOR_REFERENCES_RESOLVED; NO_OTHER_LOCALE_COMPATIBILITY`. The earlier run qualified the same complete span with draw/reveal witnesses before this source-consumer debt was resolved; class/count/span are unchanged.

Four new Romwright analyse-function/worker pairs succeeded0/0:2819e0,281ab0,282940,285bd0. Complete source extracts are hashed in the card; ordinary code bounds/hashes and relevant reference windows are recorded. The installer asserted all foreign raw JSONL lines unchanged. Only this canonical/triage row (no archive duplicate), this card/doc and the own A1 summary changed. No builds, verify, objdiff, unittest, BBV, CI, game/emulator execution or `.arch` decoding was performed. Main owns repository checks; M6c owns native provider/runtime qualification.
