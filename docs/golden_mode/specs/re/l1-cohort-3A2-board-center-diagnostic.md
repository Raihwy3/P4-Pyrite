# L1 cohort 3A2: occupied-board diagnostic

**1 D10c / 32 PS2 bytes:** `005f0670`, the `min (%d %d)  max (%d %d)` diagnostic format.

This uses Main's approved **diagnostic-only** rule from cohort 3B: complete positive NSO consumer replacement plus exact/non-NUL absence in all sixteen individually hashed readable non-`.arch` Steam sections. It is not a gameplay/resource absence rule. An ordinary Steam consumer has not been paired; reopen if later positive evidence shows a live emission.

Original `15a350` and native `1cdb10` implement the same complete occupied-center algorithm: sixteen columns, twenty-four rows, sixteen-byte cells, occupied byte exactly one, extrema initialized to `(16,24)/(0,0)`, and X/Z midpoint from 1,200-unit endpoints with a half factor. The native body unrolls sixteen columns and loops over all twenty-four rows. It calls only the board-frame getter `1be1c0`, not a logging sink. Thus the old emission is positively removed while the actual center calculation remains.

**Decompiler ABI pitfall:** the native worker prints `float FUN_71001cdb10(void)` and omits Y/Z. Actual `1cded0..1cdf30` computes X in `s0`, Z in `s2`, and zeros `s1`: a three-float aggregate return. Do not turn this into a scalar-X replacement or copy old guest pointer ABI. Preserve source empty-board arithmetic; do not add a zero-center fallback.

Complete original words, native instructions/call targets and both zero-hit Steam searches with section hashes are in `l1-cohort-3A2-board-center-diagnostic-proof.json`.

Required seam: **`golden-native-driver:field-board-occupied-center`**, **pending-seam**. Migrate actual board state/result providers and every translated/native/inlined function/literal copy, retiring the obsolete diagnostic branch in Golden mode. No active PS2 debug-text fallback, runtime NSO/private-cache read, invented guard or runtime acceptance claim.
