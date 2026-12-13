# L1 cohort 3A2: shuffle presentation

**3 PROVEN / 256 PS2 bytes:** `0064eca0` panel task name, `0064eed0` background task name, and `0064eef0` complete 192-byte wave-default bank.

## Actual native factories

Old `388bd0` pairs with Steam `120c00` / NSO `af1f0`: actual `battle_shuffle_panel` priority-19 registration, draw-context ownership, two render-pass callbacks and reset. Native work is `0x240`, not old `0xb0`; render nodes are `0x60`, not old `0x30`.

Old `38cec0` pairs with Steam `10eeb0` / NSO `a5310`: actual `battle_shuffle_bg` priority-19 registration, draw context, ring/wave initialization, two render-pass callbacks and reset. Native work is `0x310`, not old `0x1b8`. Steam `113990` independently inlines these named factory roles. All native/translated/inlined copies must migrate, not just a standalone factory.

**String-census pitfall:** the real background name begins at Steam `b05e90`. A printable-run scanner starts one byte earlier because the preceding float ends in printable byte `3f`, misleadingly reporting `?battle_shuffle_bg` and no owner. Actual name pointers `10eee2` and `1139ed` target **`b05e90`**. Never author a leading question mark.

## Complete source-backed four-record bank

Actual ordinary Steam `10a910` consumes **all 4 × 48 = 192 bytes** at `.xpdata` RVA **`b05d70`**, SHA256 `c5af2209860b20ebe76c1b77ae02f43a41351246a0ae05d9f0ffb68022fd0d00`.

Each input record contains `start0/end0/start1/end1` as four f32 pairs, two f32 duration coefficients, one f32 amplitude coefficient and four color bytes. Original `389cb0` consumes the same typed input roles. Steam's complete unrolled reader establishes the Golden data span; this is not byte/visual similarity or a partial matching row.

**The consumer changed:**

* Every positional component is read as f32 and **added to itself**.
* Each duration coefficient is multiplied by the actual f32 **300**, then **added to itself**, then `cvttss2si` with the low sixteen bits stored. Preserve that operation order/cast, not an arbitrary-input reassociation to coefficient × 600.
* Amplitude is multiplied by actual f32 **40**, not old 20.
* Colors are separate byte loads/stores, not a guessed packed-color swizzle.

Thus copying the new bank through old PS2 one-scale/300/amplitude-20 code is wrong. Use the complete Golden reader and provider-owned native output state. NSO `a5310` independently inlines the four corresponding precomputed native outputs; it is not a runtime data dependency or proof of work-layout compatibility.

Exact source records, scaling spans, ordinary Steam code and original reader words are in `l1-cohort-3A2-shuffle-presentation-proof.json`.

Required seam: **`golden-native-driver:battle-shuffle-presentation`**, **pending-seam**. Bind the actual native task/context/ring/wave/two-pass renderer lifecycle atomically, preserving all Golden values and callbacks. No guest/native pointer or work overlays, inactive-row nearest matches, active PS2 cosmetic fallback, runtime NSO/private-cache reads or runtime acceptance claim.
