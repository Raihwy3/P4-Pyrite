# Steam field preset index domain

`005f05b8` (22 allocated PS2 bytes, 20 live index slots) is PROVEN against complete Steam `.sdata` `90fea8..90febc`:

`01 02 00 01 00 02 02 01 01 02 00 00 00 00 00 00 09 28 06 28`

The entire20-byte span is unique across all16 individually hashed non-`.arch` PE sections. Its independent Steam structural anchor is factory `2dd990` -> registered callback `2dd300` -> indexed read `2dd42a/2dd431/2dd440`. Both factory and ordinary helper `40c400` read current-field pointer `aa8098`, check low16 `(field-40)<=19` and room0. Callback reads that same field, subtracts40 and indexes the map. This does **not** establish a maximum index9. Full-width producer/state coherence still requires native qualification.

The former RIP-only reference search missed absolute indexed RVA operands. Source-index9 changes from PS20 to Golden2. Slots10..19 are actual Steam bytes, not the divergent NSO padding/float spill.

## Count-bank dependency is still OPEN

Both `005f0590` and `005f0591` remain OPEN. Callback `2dd5e2..2dd5f0` computes `12*preset` and reads count at `a7a378`; `2dd5f8/2dd5fb` then reads the signed last template at `a7a379+12*preset+count` (**not** a second-count load). Reader `2db6d0` repeats the schema.

Extended map outputs6/9/40 address neighbouring PE pointer data; raw counts are248/1/240. A unique36-byte logical bank is not a closed effective source. Main requires either a per-reader restriction to presets0..2 or an exact extended-read and PE-relocation model. This is possible original-game out-of-bounds behaviour, not evidence of unused fields. The native port must reproduce source-correct reads or obtain an explicit guard-policy decision; no invented clamp, default, NSO spill copy, or raw pointer-byte constant bank is authorized.

The old count-base biased-map role must remain a separate semantic decision, never an alias across the Golden `.xpdata` and `.sdata` sections. The map admission is source-only, with `golden-native-driver:field-preset-index-domain` pending; it is not count-bank or runtime closure.
