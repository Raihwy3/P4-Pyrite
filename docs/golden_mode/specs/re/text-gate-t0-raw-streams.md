# The first stop of an unmodified Golden boot: `pending:BMD-T0-native-font-binding` at `frFontBuildText` (raw streams) and the binding it needs

Status: **specified from the boot witnesses and the committed gate sources; executable admission model and data table**: `tests/golden_text_gate_t0_test.py` and `golden-text-gate-t0-map.json` (counts, sizes, call-site names and log evidence only). Notation: addresses and offsets are hexadecimal unless a value is a plain decimal count or size. This page answers *which* binding the first stop needs; the complete native message presentation (Q0/T0 checklist) stays in [native-message-presentation.md](native-message-presentation.md) and is **not** changed here.

## 1. What stops

Three hidden real boots with the text gates left on (`GoldenStageA/runs/n3.log`, `o1.log`, `q1.log`) end, right after the shader programs are built, with

```
pending:BMD-T0-native-font-binding consumer=frFontBuildText message=4294967295 page=0 code=0000 open=binding
```

`message=4294967295` (`UINT32_MAX`) means **no BMD record is involved**: the guest called the PS2 text builder `frFontBuildText` on a *raw stream* (a pointer to text bytes). The refusal comes from the unconditional guard `p4_golden_font_native_require("frFontBuildText")` that the generated production mirror inserts at the entry of every raw-text builder (`config/mirror_fixes.txt`, M9: eight sites): `frFontCreateTextList`, `frFontBuildText`, `frFontRunScript`, `frFontRunCommand`, `frFontCreateGlyphNode`, `frFontAcquireGlyph` (all in `src/frFont.c`), `itfMesWindowSetLabel` and `itfMesBuildGlyphRun` (`src/itfMesManager.c`). The stated reason of the guard is that "Golden's 64x64 cells cannot use the PS2 32x32 / 0x200-byte glyph cache": the PS2 glyph path allocates a 512-byte bitmap per glyph and decodes the font's packed glyph into it **without a bound**, so a 64 x 64 font (2,048 packed bytes per glyph) would overrun the heap.

## 2. Why the binding is already half there

The overrun is a property of **serving Golden's font as is**. The boot now serves the PS2 key `DATA/FONT/FONT0.FNT` from the **adapter** of [font0-fnt-golden-vs-ps2.md](font0-fnt-golden-vs-ps2.md) (`golden_to_ps2_fnt`: Golden's glyphs 0..503 downscaled 2 x 2 -> 1 into a PS2-shaped, 32 x 32, 512-byte-per-glyph font with a flat code tree, in the same container; witnessed accepted at boot as a 266,294-byte converted font, `runs/m1.log`). With that file in slot 0:

* the glyph decode produces exactly 512 bytes into the 0x200-byte buffer: **no overrun**, for any glyph index the file holds (**504** glyphs, the same count as the PS2's own file);
* every **PS2-authored** raw stream (the strings and label tables of the PS2 executable and of PS2-side data) addresses glyphs the PS2 file already has, i.e. indices below 504, **by construction**; the adapter keeps the same character at the same index (`code - 0x20` for printable ASCII, then kana, punctuation, the JIS symbol block).

So for a raw stream that comes from the PS2 side, the guard protects nothing once the adapter is the active font, and it is what stops the boot at the first UI string.

## 3. The binding needed (admission rule)

The guard must distinguish **who authored the stream** and **which font is bound**; it currently knows neither. The rule, as modelled in `tests/golden_text_gate_t0_test.py::raw_stream_admission(adapter_bound, stream_is_golden_asset, max_glyph_index)`:

| Condition | Verdict |
|---|---|
| the font in slot 0 is **not** the adapter output (Golden's own 64 x 64 file, or none) | **refuse** `pending:BMD-T0-native-font-binding` (unchanged) |
| the adapter is bound **and** the stream lies in a Golden asset buffer (`p4_guest_asset_buffer_contains(stream)`: text taken from a Golden BMD record or another Golden-authored buffer) | **refuse** (the Golden control set, speakers, Q0 windows and glyph indices above 503 belong to the native presentation) |
| the adapter is bound **and** the stream is not in a Golden asset buffer (PS2-authored: executable strings, PS2-side tables) | **admit**: run the legacy PS2 builder |
| any admitted stream reaches a glyph index >= 504 | cannot happen for a PS2-authored stream; if it does (a corrupted or foreign stream) the model **refuses** instead of reading past the 504-glyph font |

The two inputs exist today: whether `FONT/FONT0.FNT` was served by the adapter is known where the VFS route is built (a boolean set when `golden_to_ps2_fnt` output is served), and `p4_guest_asset_buffer_contains` is the span test the native message layer already uses on records (`golden_message_native.c: open_record`). The eight guard sites take the stream pointer (they all have one except `frFontAcquireGlyph` and `frFontCreateGlyphNode`, which take a glyph index: for those the admission is the index check `< 504` plus the adapter flag).

## 4. What this does and does not unblock

* It lets the **PS2-authored UI text** of the boot (and of every PS2 screen that is otherwise served by routed assets) draw through the PS2 engine in a 32 x 32 downscale of Golden's glyphs: a labelled stage-A deviation (visual quality of the 2 x 2 average on the PS2 renderer is unverified).
* It does **not** make Golden's own texts work: BMD records still stop at `pending:BMD-Q0-native-window` (selections) or `pending:BMD-T0-native-font-binding` (control-free messages) in `p4_golden_message_native_require`, because their controls, speakers, 64 x 64 metrics and the characters above index 503 (3,205 English glyphs) need the native window and font path.
* The next hit after this gate is whatever the stage-A boot reaches next (already reached in the experiment boots with the text gates off: the field data task and the title).

## 5. Not verified here

* No witness of the rule: the experiment boots ran with the gates **off**, not with the admission rule; that the adapter path draws the first UI string without a heap fault is the check for the next boot.
* **Which string** is the first (the caller of `frFontBuildText` in the three witnesses was not identified from the logs).
* Whether any PS2-authored stream lives in a buffer that `p4_guest_asset_buffer_contains` reports as a Golden asset (e.g. a PS2-format file served as-is from Golden data); such a stream would be refused conservatively.
* The PS2 UI strings that the PS2 draws with kana/JIS indices beyond what the Golden font holds at those indices: the adapter keeps the first 504 indices of Golden's font, whose agreement with the PS2 characters was checked by contact sheets only.
