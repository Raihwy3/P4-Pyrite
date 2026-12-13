# Golden shuffle scalar operand source proof

Four selected scalar views (16 PS2 bytes): `007611c8`, `007614d4`, `00761300` are PROVEN; `00761490` is PROVEN-code. See the adjacent machine proof for exact source images, code bytes, operands, raw original words and every observed PS2 reader.

## Structural correspondence

Original single-axis `379e90` and alternating-axis `37ab50` correspond to ordinary Steam `12abd0` and `130910`: real rest-position acquisition, eye construction, trig axis, signed remainder parity in the alternating form, and optional-output rotate versus indexed-card draw. The selected angles are exact f32 `c2b8b23e` and `f3665f3e`. The second alternating input is a separate angle, not an alias of the selected scalar. Steam eye offsets are 50/400, not original 25/200; native card layout is not the guest layout.

Original ring `38a940` corresponds to ordinary Steam `10b4c0` through the independently proved background registration `10eeb0` -> draw callback `10c140` -> ring call `10c369`. Both flag-selected horizontal-scale equations use exact base `b072883f`. Steam stores positive delta magnitude `002b873d`, multiplies it by the wave, then SUBSS at `10b6a7` yields the effective **negative** coefficient `002b87bd`. Copying the positive bytes into the old negative slot is wrong.

The prior function-map envelope ends at `10b5e5`, which is only a fragment. The proof follows reachable ordinary blocks through `10b7b4`; both tails transfer to renderer `10b1a0`. No protected target is followed. Other Golden center/radius constants and live-step float timing differ; coefficient-source proof does not establish whole-body equivalence.

## Required native qualification

`golden-native-driver:shuffle-scalar-operands` is pending. Every observed direct/native/inlined consumer and real pose/transform/timing/render producer must qualify before runtime closure. No global same-number patch, unchanged-PS2 consumer assumption, synthetic context, PS2 source fallback or NSO runtime dependency is authorized. Three data-source admissions and one signed code-source admission are source decisions only.
