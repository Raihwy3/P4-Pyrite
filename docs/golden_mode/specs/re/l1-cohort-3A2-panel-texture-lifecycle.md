# L1 cohort 3A2: panel and texture task-name family

**3 PROVEN / 96 PS2 bytes:** `0064b360`, `0064b3b0`, `0064b3d0`.

These are coupled registration/dependency views, not three independent string substitutions:

| Old role | Golden value |
|---|---|
| `sdkWrapTextureFree` load-wait barrier (`354830`) | actual **`cmpMiscTextureFree`** cleanup-job dependency |
| `cmpMiscTextureFree` panel cleanup-module/name (`354a50`) | actual **`cmpMiscTextureFree`** cleanup-job name |
| `cmpMiscPlayerPanelDraw` registration (`354a50`) | actual **`cmpMiscPlayerPanelDraw`** native panel task |

The first row is PROVEN from positive corresponding consumer replacement, not D10c from absence of the SDK spelling. Steam name spans are `b075a8` in **`.xpdata`** and `91bc30` in `.sdata`.

## Positive native lifecycle

Steam `17b7f0` decrements its delay, calls native `17b940`, then waits for **`cmpMiscTextureFree`** through named task lookup. It supports the actual cached-resource/request/decode/collect/release flow and optional native texture creation. Steam terminal state is **4**, reached after collection; that transition still returns zero and the following terminal-state call returns one. Unknown states return zero. This is not PS2's terminal state 3 with a renamed ASCII string.

Steam `17e550` positively registers the cleanup job at priority **15**, scheduler arguments **2/2**, with 16-byte owned request/file work and actual update/destroy callbacks. NSO `f7560` independently establishes the coupled cancellation/release-to-named-job path; `f76b0` waits on that same name.

**Opaque edge qualification:** Steam `17b940` immediately jumps to protected `1ff1a090`. Only the `.shared` entry jump was read; its target was not followed or decoded. No decoded Steam `17b940 -> 17e550` edge is claimed. The actual ordinary Steam wait and cleanup registration plus the full independent NSO lifecycle establish the source-name roles, while real native cleanup/provider qualification remains required.

Steam `17b9f0` and NSO `f7a00` positively register the corresponding priority-199 panel with matching callback/texture-selector lineage. Golden work is Steam `0x288` / NSO `0x290`, not PS2 `0x258`; Golden position pairs are 480, scale `(1,1)`, and color raw u32 `ff9e06ff`, not the old 640/gray presentation values. Steam explicitly attaches a nonnull parent after creation. Do not overlay native offsets, work or callbacks on the guest object.

**Platform divergence:** the NSO loader has extra GPU-transfer states and terminal state **5**. Those are not the Steam-target state machine and must not replace its recorded terminal-4 behavior.

Complete code/name hashes and the opaque-entry qualification are in `l1-cohort-3A2-panel-texture-lifecycle-proof.json`. Required seam: **`golden-native-driver:camp-panel-texture-lifecycle`**, **pending-seam**. Migrate load/wait, cleanup-module views, native job/panel registration and actual texture/render providers atomically, including all translated/native/inlined copies. No SDK-name fallback, active PS2 cosmetic values, fake decoder success, runtime NSO/private-cache reads or runtime acceptance claim.
