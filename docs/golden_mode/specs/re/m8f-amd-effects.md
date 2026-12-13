# M8f AMD model-attached effects: EPL, TRACK, ADDMOT, EDGE

Offsets hexadecimal unless marked decimal. All wire integers little-endian. These are real effect families outside the named BED/EPL roots, not arbitrary model suffixes. The [complete census](m8f-amd-census.md) contains1121 logical member spans/585 distinct SHA-256 identities, including40 members inside core effects' model adjuncts. Standalone AMD roots contribute1081 members; all4679 inventory AMD roots/4118 distinct root hashes were re-extracted and size/hash checked. Do not add these member counts to4400 root assets.

## Container and dispatch

Reuse M8c's AMD/CHNK framing at48afcdf5204d388e021dd1f786ab7fef39afb126: magicCHNK at00,u32memberCount04, then sequential name[16]/u32type/u32length/payload at08. A member header is18 bytes; advance by exactly18+declaredLength, with **no inferred outer alignment**. Preserve any outer suffix. Names are NUL-terminated/padded ASCII in this corpus; type and name are separately retained. MODEL_DATA/101 remains the M8c model owner, not an EPL child.

| Name | Tag | Logical members | Distinct full member SHA-256 |
|---|---|---:|---:|
| EFFECT_EPL | 2E0 |237|92|
| EFFECT_EPL | 2E2 |197|118|
| EFFECT_TRACK | 2E3 |535|277|
| EFFECT_ADDMOT | 2E4 |109|71|
| EFFECT_EDGE | 2E5 |43|27|

Native dispatch also accepts2E1 through the same TRACK case, but this installed census has zero2E1 members. That source-supported historical tag is not an extra observed file family.

### Steam/NSO independent code cross-check

Steam10836033 ordinary `.shared` is RVA1000..886600, SHA-256`c4a56941449dab7acf2aff2cd37a7df4e3d18c523007e90008149faff9909175`. No protected destination was followed. The compressed switch at4F8523..4F8549 indexes byte map4F8C50, then DWORD target table4F8C38:

| Tags | Steam RVA case | NSO Switch1.2 consumer |
|---|---|---|
| 2D0 neck |4F854B|38E670 case2D0; M8c ownership|
| 2E0/2E2 EPL |4F87AB|38E670 lines96..146;385590/385430|
| 2E1/2E3 TRACK |4F8A4A|38E670 lines148..165;385AD0|
| 2E4 ADDMOT |4F899C|38E670 lines167..182;38EC20|
| 2E5 EDGE |4F8AE1|38E670 lines184..198|
| other map entries |4F877C|advance iterator, not an EPL reinterpretation|

Steam's EPL case4F87AB..4F899C takes the child at prefix+14, copies the complete14-byte prefix, distinguishes2E2, preserves helper range/flags and copies the declared EPL byte count. The TRACK case4F8A4A takes its8-byte prefix before+08 data.4F89B0 copies the ADDMOT prefix and4F8A33 advances names by80.4F8AF3..4F8B94 copies/zero-extends the six EDGE u16 values and writes the same converted model fields as NSO. Pivotal NSO widths/offsets and ADDMOT success-dependent cursor movement were independently checked against ordinary instructions, not just pseudocode. Source image hashes remain in the core grammar receipt.

## EFFECT_EPL2E0/2E2 wire schema

| Offset | Type | Meaning |
|---|---|---|
| 00 |u16|First helper/anchor ID, always instantiated|
| 02 |u16|Last helper ID; extra IDs are generated only when first<last|
| 04 |u32|Copied EPL byte length L|
| 08 |u32|Preserved reserved word; observed0|
| 0C |u32|Record flags; bit0 requests reset through3858F0; observed0/1 for2E0,0 for2E2|
| 10 |s32|Model motion-group index for2E0; ignored for2E2, observed0 there|
| 14 |byte[L]|Ordinary bounded EPL root, with its own relative pointers/parts/EP descriptors|
| 14+L..declared member end |bytes|Preserved suffix; exactly12 bytes for every210 observed distinct EPL member|

**A descending helper pair is legal source behavior.** Native38E670 unconditionally creates the first ID, then adds first+1..last only if first<last. W14 has first1008,last0. Do not reject, wrap, sort or expand this to a huge unsigned range. Helper IDs are model query identifiers, not dense bone-array offsets; observed IDs extend through1008.

2E0 selects a list in the model motion context indexed by the header's signed group field.2E2 selects a persistent list at native modelF58, independent of the selected motion group. These variants must not collapse merely because their EPL bodies have identical bytes. A group index is an SDK/model group index, not automatically a Persona motion code or a physical filename; reuse M8c-2's selector mapping.

Decode only the exact L-byte child through [ordinary EPL](m8f-epl-ep.md). Its relative offsets start at this child, not at CHNK or the outer CPK member. All210 distinct member templates bounded-decoded successfully; recursive dependency traversal retained1120 additional logical spans in the census. Five distinct AMD models reached from those EPLs each contain only MODEL_DATA/101, proving this reached closure has no further EFFECT_* nesting. Two helper-inline GMO spans in this added corpus are included separately; the core33-helper-primary size range is not a universal minimum.

## Attached EPL ownership and ordering

385590 allocates a shared byte owner of18+L native bytes: copied source bytes at+18, cached live-EPL pointer+08, refcount u32+10,flags u32+14. A native28-byte list node contains owner pointer00,helper IDu16+08,live instance10,previous18,next20. This is **not** the on-disk20-byte header layout.

Create the first helper node with a new copied owner/refcount1; additional helper IDs use385430 and increment the same owner's refcount. Each node is prepended. Thus a range first..last is traversed last..first after creation; keep this ordering, because shared global effect RNG and render ordering make sorting observable. Clone385330 recreates list nodes, shares/refcounts immutable copied bytes, and starts with no live instances. It does not share mutable clocks/transforms.

Activation385A50 releases an old node instance, clears the owner's cached instance if it was that same pointer, and creates35CAE0 from the copied EPL bytes when no cached instance exists. Otherwise it clones through35CB20. Deactivation3859F0 releases live instances without discarding the record list. Full destruction3854E0 releases instances, decrements shared byte-owner refs per node, frees a byte owner only at zero, and frees nodes/list storage. Do not release copied backing while any managed EPL/model/texture borrower or submitted GPU work still retains it.

Reset3858F0 invokes35CB00 only for live nodes whose shared record flags bit0 is set. This is used by the actual model motion-completion/reset branch in388F70; it is not an unconditional reset of every attached effect on every frame.

### Model update, attachment and delay

388F70 handles the two motion contexts at native model4A8/558 and persistent EPL listF58. Context+20/+28 are active/pending EPL lists; differing pointers cause old live release and pending activation before publishing active. Context+38/+40 are active/pending **TRACK** wrappers, not ADDMOT; nonzero+48 triggers their live replacement and clears the flag. Context+4C is a floating delay: update attached EPL/TRACK only when it is exactly0; when positive, subtract0.5*step and clamp below0 to0. Persistent2E2 effects update independently of this per-motion delay. Preserve these phase boundaries rather than restarting all effects from model draw.

385990 propagates the arithmetic mean of the supplied XYZ scale components to each live managed EPL. Do not replace this with length, maximum component, absolute scale or an extra particle RNG draw.

385680 queries38AA40(model,helperID,matrix). On failure it copies model root matrix330. IDs>=decimal1000 use identity orientation but preserve queried/fallback translation. Smaller IDs use orthonormalization338D30→positive-W quaternion33A3F0, normalize nonzero quaternion length, rebuild rotation and preserve translation, then submit35CC30/update35CB10. The [affine adapter](m8f-affine-math.md) now specifies every matrix/normalization/quaternion equation, helper-ID table and camera convention. This differs from Helper27's negative-W361950; source math is closed, while real backend/runtime qualification remains required.

## EFFECT_TRACK2E1/2E3 and TRCK

Member prefix: u32copiedByteLength at00,s32motionGroup at04,exact byte[L] TRCK stream at08,then preserved member suffix. All277 distinct installed TRACK members have24 suffix bytes. The wrapper is associated with the selected per-motion track list, unlike persistent2E2 EPL.

### TRCK stream layout

| Offset | Type | Meaning |
|---|---|---|
| 00 |char[4]|TRCK|
| 04 |u32|Declared record-region end; every observed stream equals10+44*N|
| 08 |u32|Record count N|
| 0C,0E |u16 each|Default endpoint helper pair, with marker behavior below|
| 10 |record[N],stride44|Track definitions|
| 10+44*N..L |bytes|Preserved stream tail; observed0/4/8/12/16/24 bytes, sometimes copied TRCK prefix bytes rather than zeros|

All arithmetic is checked for overflow/bounds. Source34DD00 reads count+08, begins records+10 and uses44-byte stride. It does not treat+04 as a version. The nine external `weapon.track` copies have exactly this grammar:96-byte asset, N=1,declared region end54,12-byte repeated-header tail, SHA`ee9843246fcfb03b6838114662756bbf7ef512cad1a1f7696fe017da4d6ba8e2`. A TRCK string at54 is tail data, **not a second complete record stream**.

If byte0D!=FF, source34DD00 overwrites every record's34/36 helper pair with the root0C/0E pair. Otherwise each record retains its own endpoints. Observed root pairs are(100,101) and(FF01,0000). Compute effective fields in private decoded state; never mutate shared immutable CPK source bytes.

### Track44-byte record

| Offset | Type | Meaning / source use |
|---|---|---|
| 00 |u32|Geometry mode:0 uses3 vertices per longitudinal point(endpoint0,endpoint1,midpoint);1 uses2(endpoint0,endpoint1)|
| 04 |u32|Longitudinal subdivisions per sampled interval|
| 08 |u32|Textured selection; nonzero enables the source shared track texture/material path|
| 0C |s32|First sampled model frame|
| 10 |s32|Sampled interval length; history capacity is this+1|
| 14,18 |u32 each|Preserve; no reads in inspected Golden callbacks; historical authoring meaning OPEN|
| 1C |s32|Hold interval after sample interval, before fade|
| 20 |s32|Fade interval after hold|
| 24,28 |u32 each|Packed endpoint colors at one longitudinal end|
| 2C,30 |u32 each|Packed endpoint colors at the other longitudinal end|
| 34,36 |u16 each|Endpoint model helper IDs, before optional root override|
| 38,3C,40 |u32 each|Preserve0/FFFFFFFF controls; no reads in inspected callbacks; historical meaning OPEN|

Native work has28-byte header and90 bytes per track, plus endpoint/tangent history and real indexed geometry. Geometry mode1 allocates2*subdivisions*length vertices and two triangles per longitudinal cell; mode0 allocates3*subdivisions*length and four triangles. Preserve triangle winding: for a mode1 point pair i,i+1 indices are(2i,2i+2,2i+1),(2i+1,2i+2,2i+3). Mode0 uses(3i,3i+3,3i+2),(3i+2,3i+4,3i+1),(3i+2,3i+3,3i+5),(3i+5,3i+4,3i+2).

385CC0 obtains endpoint translations from38AA40 using **signed16** effective34/36 IDs(SXTH). Its callback does not test query success; an unresolved helper must not be presented as a valid zero endpoint.385C30 samples only when model frame increases, at most once per integer frame while start<=trunc(frame)<=start+length. It does not synthesize missing model poses after a frame jump. All277 observed distinct TRACK members use geometry mode1 and subdivisions10/12/16/19/20/21; mode0 is a source-supported branch, not an observed installed acceptance target.

For adjacent recorded pairs(Ai,Bi),(Aj,Bj),let U=N(Bi-Ai),V=N(Bj-Aj),C=U cross V,with the exact zero-preserving N in the affine adapter. The first segment's starting tangent is Ti=C cross U; later segments reuse the previously stored tangent. Tj=C cross V is stored for the next segment. These cross products are not normalized again. Endpoint0's Bezier controls are(Ai,Ai+0.3*length(Aj-Ai)*Ti,Aj-0.1*length(Aj-Ai)*Tj,Aj); endpoint1 uses(Bi,Bi+0.6*length(Bj-Bi)*Ti,Bj-0.3*length(Bj-Bi)*Tj,Bj). Thus parallel/zero endpoint directions produce zero controls/tangents without an invented identity axis or linear-ribbon replacement.

With subdivisionsK,source writes the segment endpoints at indices0 andK-1,and interior j=1..K-2 uses t=j/K,**not j/(K-1)**. Evaluate cubic Bezier `(1-t)^3*P0+3*t*(1-t)^2*P1+3*t^2*(1-t)*P2+t^3*P3`. Adjacent segments duplicate their shared endpoint at the next segment's first index. Mode0 additionally writes the pair midpoint. Only actually recorded intervals are processed; jumping the model clock does not fabricate endpoint history.

Let age=trunc(frame-start),L=record10,H=record1C,F=record20,d=age-L-H. Color alpha multiplier is1 when d<=0;when d>0 it is1-d/F only if d<F,otherwise0 and active bit0 is cleared. UV fade separately is1 when F<=0,otherwise min(1,1-d/F),with no source lower clamp. Along the generated strip,increment q by0.98/(processedIntervals*K). Endpoint colors interpolate bytewise from2C/30 toward24/28 by q; multiply only alpha by the color multiplier and truncate bytes. UV U=0.98-uvFade*q; mode1 V values are(1-uvFade)*0.3 and1-(1-uvFade)*0.3. The wrapper sets track20 to the selected model motion group's end-minus-start duration(38A720→34F730); reaching that duration also clears active bit0.

Draw34F600 visits active bit0 records,optionally binds supplied render-work through384C70,clears the embedded draw-node links and enqueues through393550 into **384C90 selector2**,not a guessed per-record layer. Constructor34DD00 sets draw-entry flags0F and supplies real indexed geometry/material. Controls14/18/38/3C/40 have no semantic reads in the inspected create/update/endpoint/draw callbacks; retain them as legacy/uninterpreted words rather than invent blend/depth meaning. Their historical authoring meaning remains OPEN; they are not a missing equation in this observed Golden playback path.

385AD0 copies raw stream bytes into a refcounted owner and creates a separate10-byte native wrapper.385B70 clones that wrapper/refcounts the bytes but does not share live geometry.385D90 constructs live track work34DD00;385DC0 destroys it through34E260 and clears the live pointer. The track constructor mutates its copied helper fields, explaining why immutable source and mutable prepared runtime state must be distinct.385D70's motion-reset hook is actually empty in this source; do not invent a trail-reset behavior there.

### Shared track image and source boundary

Init34DC40 requests exactly `battle/effect/z0.tmx`,uses the existing resource/image cache when ready,otherwise requests/waits for real bytes,obtains the image through33B3A0 and releases the temporary request. Model-attached TRACK is not using a guessed P2A image or GENERAL texture. Startup caller2DEB2C owns this initialization; retain the image owner's normal generation/retirement semantics rather than making each battle-common handle own an unrelated duplicate.

Steam ordinary `.shared` initializers465290..465368 and555CB0..555D4B reference the same fixed virtual name and shared image global. Their SHA-256 spans are`0c752b1b5ec3bbacd156bfe64d942339c0f7af89582c1556544b1c237f9c8d6d` and`cb70a261f671628eb47f1994c7453b4ab5b8f2c89c537f09fbd8720cd9e65480`. The generic Steam image getter521340 immediately jumps to protected target16CA67400; **that destination was not followed or decoded**. Consequently exact generic tex2/cache override preference is not newly proved by this lane. Reuse the established image/VFS owner and record the actual selected payload; do not assert HD precedence merely because a candidate exists.

All10 installed z0 copies were re-extracted and hash-checked,zero exceptions,107.47 seconds. Base copies are128x128 indexed4 TMX; the tex2 candidate is256x256 direct32 TMX. UVs remain normalized source coordinates; a higher-resolution image does not double trail geometry.

| Installed path | Bytes | SHA-256 |
|---|---:|---|
| `data.cpk::init_free.bin::battle/effect/z0.tmx` |8320|`436c8f7ca1d4fa5205446a4d29cd6b317cff4be257851958eec1f5a23d65de35`|
| `data_c.cpk::init_free.bin::battle/effect/z0.tmx` |8320|`436c8f7ca1d4fa5205446a4d29cd6b317cff4be257851958eec1f5a23d65de35`|
| `data_ck.cpk::init_free.bin::battle/effect/z0.tmx` |8320|`436c8f7ca1d4fa5205446a4d29cd6b317cff4be257851958eec1f5a23d65de35`|
| `data_de.cpk::init_free.bin::battle/effect/z0.tmx` |8320|`436c8f7ca1d4fa5205446a4d29cd6b317cff4be257851958eec1f5a23d65de35`|
| `data_e.cpk::init_free.bin::battle/effect/z0.tmx` |8320|`436c8f7ca1d4fa5205446a4d29cd6b317cff4be257851958eec1f5a23d65de35`|
| `data_es.cpk::init_free.bin::battle/effect/z0.tmx` |8320|`436c8f7ca1d4fa5205446a4d29cd6b317cff4be257851958eec1f5a23d65de35`|
| `data_fr.cpk::init_free.bin::battle/effect/z0.tmx` |8320|`436c8f7ca1d4fa5205446a4d29cd6b317cff4be257851958eec1f5a23d65de35`|
| `data_it.cpk::init_free.bin::battle/effect/z0.tmx` |8320|`436c8f7ca1d4fa5205446a4d29cd6b317cff4be257851958eec1f5a23d65de35`|
| `data_k.cpk::init_free.bin::battle/effect/z0.tmx` |8320|`436c8f7ca1d4fa5205446a4d29cd6b317cff4be257851958eec1f5a23d65de35`|
| `data.cpk::tex2/battle/effect/z0.tmx` |262208|`1724e37124c3074e7d12478281c32daaf48398481ff9d5b13ac6f0b50939d4d6`|


## EFFECT_ADDMOT2E4

u32nameCount00,u32motionGroup04,then nameCount fixed80-byte ASCII name records at08. Each observed name is NUL-terminated within80; preserve bytes after its terminator. All71 distinct members have24 trailing bytes after the declared names. Observed counts1/2/3/6; group selectors0..decimal18.

38E670 sends each name to38EC20 against that model's GMO source/current motion group.38EC20 resolves the source0B motion group and runtime group, walks channels, skips channels whose flags+02 bit1 is set(getter3909F0), resolves each eligible B3 channel's associated type0C name chunk via its low12-bit index, and compares the actual case-sensitive name. Matching names return the runtime channel;3909D0(channel,1) sets channel flags+02 bit8000, preserving lower15 bits and propagating the changed flags into the attached runtime model's flag array when present. This is not an external motion-file request, a new animation resource, a boolean skip of the whole member, or a replacement for M8c-2 animation evaluation.

Source advances the name pointer by80 **only after a successful lookup**. A failure leaves it at that same name for the remaining count iterations. Validating unresolved names must report the real failure and owner context; silently advancing or calling a no-op setter is not source-equivalent. [Additional-motion playback](m8f-additional-motion.md) now ties bit8000 to300040 and specifies both installed target cases:146 named bone-quaternion bindings and97 layer-transform bindings across all109 members. It includes two sample times,left-multiplied quaternion deltas,exact ordinary blending and accumulated UV vectors; a generic additive-animation guess is not equivalent.

## EFFECT_EDGE2E5

Exactly six semantic u16 values p0..p5 at00..0B. Every27 distinct installed payloads is32 bytes long and preserves20 trailing bytes, frequently repeating semantic-prefix data. Do not decode those repeats as a second EDGE record.

38E670 and Steam4F8AE1 both write:

- Model float fields200/204/208=(p3,p4,p5)/1000.
- Model float fields210/214/218=(p0/1000,p1/1000,p2/10).

The200 triple is the edge color/control vector; the210 triple contains edge thresholds/width controls. These named classifications are interface roles, not proof of a particular shader equation. No pointer relocation or endian-dependent float overlay is involved. Preserve the exact six raw integers and both converted triples; binding them to the established M8c edge renderer and proving its threshold/width/material ordering remains O03/O06. Ignoring the entire member because the model mesh otherwise draws is not support.

## Decoder and installation contract

Return typed `AttachedEpl{variant,first,last,flags,motionGroup,payloadGraph}`, `AttachedTrack{variant,motionGroup,raw/effectiveTRCK}`, `AdditionalMotion{motionGroup,names}` and `EdgeParameters{rawSix,convertedTriples}`, with full path/AMD-relative span diagnostics and preserved reserved/suffix bytes. Bounds-check headers/count products/copied sizes before allocating. Decode success, model-group resolution, backend support and legal battle-route qualification are distinct statuses.

Retain the existing model owner and M8c-2 selector,not a new global effect cache keyed only by filename. Share immutable bounded source under a retained byte owner and allocate only mutable prepared/runtime state; native copies explain lifetime,not a requirement for avoidable copies in a typed implementation. Independent live clocks/transforms/geometry and source ordering remain mandatory. Active/pending replacement,loop/reset,clone,cancellation and destruction release managed instances before byte/dependent-model owners. This supplements the49-entry common-resource seam5ca8dc8774 and never lifts M7aR2's refusal without a qualified real decoder/renderer/owner.

## Explicit remaining OPENs

- Historical authoring meaning of legacy TRCK words14/18/38/3C/40; inspected Golden callbacks do not read them. Actual fixed-bucket backend draw submission still requires qualification.
- Real low-level render/layer implementation and qualification; affine/helper/camera math is now source-specified,not an identity-transform placeholder. Generic Steam z0 image getter's tex2/cache preference remains unproved behind the protected jump noted above.
- EDGE shader/material ordering,coordinated with the M8c renderer. Installed ADDMOT4/4B and8/98 composition is now source/data-closed in the additional-motion addendum; noninstalled target variants and actual runtime qualification are not implicitly supported.
- Retail battle-route reachability for every model-attached member; the manifest is an installation census, not a proof that every NPC/field model is a battle unit.
- Runtime witnesses, cancellation/clone/generation retention and cross-platform qualification. No original game was run and no renderer qualification is claimed here.
