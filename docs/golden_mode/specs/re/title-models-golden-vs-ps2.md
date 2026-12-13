# The eight title models: PS2 `tc0N.RMD` against Golden `fc00N_title01.AMD` (animation ids 0/1/2, helper node 100)

Status: **measured on both sides**: `golden-title-models-ps2-map.json` (per model: PS2 node/animation/helper facts and Golden bone/motion/helper facts; numbers and names only) and `tests/golden_title_models_test.py` (the committed numbers, a GMO motion walker, and a re-measure of the eight AMDs when the Golden install is present). Closes the two open items of `title-bin-golden-vs-ps2.md` section 4.2/6 (the U08 mapping of the title's three animation ids and the U09 node 100). Nothing was run on the port.

## 1. The eight models are the same characters

Golden's `fc00N_title01.AMD` (N = 1..8) **is** the PS2 `tc0N.RMD`: the Golden bone count equals the PS2 HAnim node count for models 1..7 (**92, 85, 72, 94, 86, 73, 72**) and differs only for model 8 (Teddie: 56 bones against 66 nodes: the PS2 skeleton carries extra helper frames); the Golden total key count tracks the PS2 animation-2 frame count with correlation 0.98 across the eight (anim 0: 0.80, anim 1: 0.57). Characters in order: protagonist, Yosuke, Chie, Yukiko, Rise, Kanji, Naoto, Teddie (the AMD root names). The bone *order* is not the PS2 node order (the PS2 framelist is ordered differently and carries HAnim ids 1000..1097 and 5001..5056); map by name/id, not by index.

## 2. Animation ids (U08): Golden has one clip and it is PS2 id 2

PS2 (`tc0N.RMD`): a RenderWare clump with an HAnim skeleton, then **three** RW animations (`0x1B`, compressed hanim keyframes, 22 bytes per key) in order = ids 0, 1, 2, each wrapped by the RMD chunks `0xF0F00005` (a 64-byte record `1.0,0,0,3,..`) and closed by `0xF0F00004`; ids 0 and 1 are preceded by a `0x2B` info chunk in most models (308 bytes with a name, `step_eye` / `step_me` / `step_kuti`: the face-set the clip drives). Durations (seconds, from the RW animation header):

| model | id 0 | id 1 | id 2 |
|---|---|---|---|
| 1..8 | 2.0, 1.667, 2.0, 2.0, 2.0, 2.333, 2.0, 1.667 | 2.0, 2.0, 2.0, 2.0, 1.667, 2.333, 2.0, 1.5 | **0.667 in all eight** |

Golden (`fc00N_title01.AMD`): exactly **one** motion block `<name>_root_Model_Motion` (no suffixed motions), commands `80B1` loop **0..20 frames**, `80B2` **30 fps**, 47..78 curves, every curve keyed on the 21 frames 0..20: a **0.667 s, 20-frame clip**. That is PS2 animation **id 2** exactly (0.667 s in all eight models, key density 389 against 377 for Teddie, 684 against 738 for the protagonist).

**Mapping (stage-A design, for the U08 seam):** PS2 id 2 -> Golden motion 0, played at 30 fps over frames 0..20 (the PS2 title calls `(2, 0)` at `0x1278BC` and `0x12A0C0`). PS2 ids 0 and 1 (the 1.5..2.33 s idle clips; calls `(1,0)` `0x126F08`, `(0,0x1E)` `0x126F88`, `(0,0xF)` `0x127974`, resets `(0,0)` `0x12B160/0x12B1F0`) have **no Golden clip**: serve them as *hold frame 0 of motion 0* (a static pose; unknown whether it equals the bind pose: the first keys were not compared with the skeleton rest pose) or as "not present" (`mdlDispatchAnimIfPresent` is a no-op for an absent id): either way the characters do not idle-animate in stage A, only the id-2 reaction plays. Frame arguments above 20 clamp to the loop (the PS2 passes PS2 frame numbers 0..0x1E for the idle clips, not for id 2).

## 3. Node 100 (U09): absent in Golden, and the PS2 task already handles absence

`mdlCopyIndexedMatrix(model, 100, buf)` (`0x47A510`, call site `0x124A4C`) asks for the **helper with id 100**. On the PS2 the id comes from the RMD chunk `0xF0F00006` (74 bytes: `u16 count, u32 helper id = 100, u32 HAnim node id = 5001, then the TR/Q floats`): present in `tc01..tc07`, **absent in `tc08` (Teddie)**, i.e. the PS2 title already runs with the lookup returning 0 for one of its eight models; the draw path then skips placing the shadow. Golden's title AMDs carry the `per3Helper` ids **2 (head), 500..503 (hands), 1100/1101 (feet, model 1 only)** and no id 100. **Answer node 100 as "not found" (return 0) for all eight Golden title models; no refusal and no synthesised matrix is needed** (the shadow models `tc0Ns` are base-model stand-ins anyway). A synthesised helper would have to come from the head node (id 5001 is the head/neck feature node on the PS2 side), which no Golden data defines for these models.

## 4. What this changes in `title-bin-golden-vs-ps2.md`

* Section 4.2 point 1 (`U09`): the **first refusal can be removed for the title** by answering "absent"; the PS2 code path is exercised on retail by Teddie.
* Section 4.2 point 2 (`U08`): the three ids map as in section 2 (id 2 plays Golden's clip; ids 0/1 hold or are absent).
* Section 6 "whether `fc00N_title01.AMD` is the same character as `tc0N.RMD`": **yes** (section 1), and "what the three animation ids mean": section 2 (two idles that Golden dropped and one 0.667 s clip that it kept).

## 5. Not verified here

* The visual result: the pose at frame 0 against the bind pose, whether id 2 was a one-shot or a loop on the PS2 (Golden marks loop 0..20), and that the face-set names (`step_*`) have no Golden counterpart.
* The compressed PS2 keyframe contents were not decoded (only counts, durations and ids), so "same motion" rests on duration, key density and the 8-model correlation, not on pose equality.
