# L1 cohort 3A2: model pack-path formatter

**1 PROVEN / 24 PS2 bytes:** `006357c8`, `%spack%s`.

Old `230c00` positively pairs with ordinary Steam `3eaa90` and NSO `280f30`: model-type query, direct-name bypass, 256-byte temporary model filename, overwrite its final three characters with `pac`, walk backward to slash/backslash, and format the packed pathname with the type-2 prefix branch. This is complete reader/control-flow correspondence, not matching percent text or a module label.

Steam explicitly truncates **type and ID to unsigned low sixteen bits** before provider calls. The unpacked branch forwards the real model-name getter return; the packed branch returns one after formatting.

Exact source values: nine-byte format at Steam `.sdata` `9410b8`; both actual prefix source locations `b15394` and `b153bc` contain **`model/`**. Do not invent different battle/model prefixes from the branch labels. The basename argument **includes the original delimiter**; preserve slash or backslash. No length/no-separator guard, slash-normalization retry or default filename was present.

`l1-cohort-3A2-model-pack-path-proof.json` seals the full ordinary Steam consumer, independent NSO body, actual format/prefix bytes and the complete provider route.

Required seam: **`golden-native-driver:model-pack-path`**, **pending-seam**. Bind the actual Golden model-type/name registry and resource namespace at every literal, translated, native and inlined consumer. No raw guest pointer/partition replacement, active PS2 model-name fallback, runtime NSO/private-cache dependency or renderer/runtime acceptance claim.
