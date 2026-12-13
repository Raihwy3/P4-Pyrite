# M8f paired Steam/NSO primitive dispatch and filter subtype banks

Offsets and addresses hexadecimal unless a count is explicitly decimal. This is a source-grounded O03/O06 continuation. It establishes the live Steam table,not just the NSO analogue. It does **not** by itself close every primitive geometry or shader/backend operation.

## Sources and live Steam consumer

Pinned Steam10836033 and Switch1.2 image identities are in [the grammar receipt](m8f-effect-grammar.md). All PE reads here exclude the entire .arch section. The ordinary-file reader also stops at an unconditional jump into .arch rather than decoding the destination or treating following stub filler as a body.

Steam table B2B370..B2C470 is in **.xpdata**,not .shared. It has decimal34 records of80 bytes,each16 full-width callback slots. Its SHA-256 is892f1e6c9f689d6e7a2e3ed6c453a5df28b1a225ef80045d82eff3d12bc7e6c8. The NSO86FAD0..870BD0 raw table SHA is6fc74890c52aef57c0b98ace4a7dec52972c8498fbe56e84e68d40b7c8087e4e; NSO RELATIVE relocations supply its function addresses. Do not mistake raw zero relocation words for null callbacks.

Steam507090..50711E independently proves use of the table: load kind from native descriptor+04,allocate/clear50 bytes,store version=inputVersion+2710,copy subtype+10 and adjunct kind+30,shift kind left7,and call [B2B370+kind*80]. The returned primitive is stored at wrapper+08. This ordinary span SHA iscd679bb0660c9dd55cb97c5a9341c9fd8d53ad400eb4a8413815d47f2081243f. These are widened native descriptor offsets,not the2C-byte wire offsets.

This gives an independent consumer anchor as well as exact table-row/alias shape. Every one of the decimal34 records has matching Steam/NSO pointer-presence shape across all16 slots. Null-constructor kind sets match exactly; kinds2/15 share update/draw but have different constructors. No .arch body was inspected to obtain these facts.

## Callback ABI

| Slot | Role |
|---|---|
|00|construct from widened descriptor|
|08|combined update/draw|
|10|update|
|18|draw/queue|
|20|destroy|
|28|clone|
|30|copy|
|38|reset|
|40|position|
|48|orientation|
|50|scalar scale|
|58|vector scale|
|60|packed color|
|68/70/78|retained extra callbacks; nonzero for the null-family stubs and kind32,whose operations must not be silently discarded; roles are not assigned by this dispatch mapping|

The callback contract is typed; a null callback is not a license to fabricate output. All family primary/adjunct offsets still follow [EPL/EP wire framing](m8f-epl-ep.md).

| Kind(decimal) | NSO construct | Steam construct | NSO update | Steam update | NSO draw | Steam draw |
|---|---|---|---|---|---|---|
|0|365E40|507030|365E50|507010|365E50|507010|
|1|36BB70|562D10|36ECF0|565BE0|36ED30|565C30|
|2|37E6F0|569100|37F3E0|569960|3802C0|569D40|
|3|365E40|507030|365E50|507010|365E50|507010|
|4|352DA0|53FB40|353060|53FCC0|3530D0|53FD40|
|5|3537F0|540000|3539E0|540180|353A50|540200|
|6|365E40|507030|365E50|507010|365E50|507010|
|7|3794C0|5825C0|379AA0|582B90|379AE0|582BD0|
|8|365E40|507030|365E50|507010|365E50|507010|
|9|35D060|55A730|35D0D0|55A800|35D110|55A840|
|10|377570|57F0D0|377800|57F260|377850|57F2B0|
|11|365E40|507030|365E50|507010|365E50|507010|
|12|379190|568010|3792A0|568120|3792F0|568170|
|13|37E400|561F80|37E510|562090|37E560|5620D0|
|14|365E40|507030|365E50|507010|365E50|507010|
|15|37EF60|5692C0|37F3E0|569960|3802C0|569D40|
|16|382E80|570E20|3831D0|570FE0|383250|571050|
|17|365E40|507030|365E50|507010|365E50|507010|
|18|365E40|507030|365E50|507010|365E50|507010|
|19|365E40|507030|365E50|507010|365E50|507010|
|20|365E40|507030|365E50|507010|365E50|507010|
|21|35DC40|55B770|35DE00|55B9A0|35DEE0|55B9E0|
|22|365E40|507030|365E50|507010|365E50|507010|
|23|366090|571980|3664C0|572090|366500|5720D0|
|24|365E40|507030|365E50|507010|365E50|507010|
|25|365E40|507030|365E50|507010|365E50|507010|
|26|361D70|522B30|362010|522E20|362070|523120|
|27|367FE0|56BB60|368480|56C080|3687C0|56C4C0|
|28|36A420|580580|36AC50|580D80|36B980|581C40|
|29|366AE0|558470|367080|559460|367570|559B20|
|30|3691C0|574E50|3692D0|574F60|369320|574FB0|
|31|34F890|522120|34FB50|5222D0|34FBC0|522330|
|32|362440|523390|362760|523640|362880|523CB0|
|33|367DE0|55BA60|367EB0|55BBC0|367F40|55BC40|

Null constructors: decimal0,3,6,8,11,14,17,18,19,20,22,24,25. Kinds8/11/14/17/19/20 are present in old editor files but have the same actual null-constructor rows in **both** native images. This is stronger than asserting a Switch-only absence; it is still not proof of every possible legal caller route.

## Paired filter subtype banks

Kind4 uses copied primary state,kind5 the direct family. The Steam copied bank is AD9A50,followed by the direct bank at AD9B90; together AD9A50..AD9C08 in .xpdata hash toa38728eb369b03dea696c1b41c2af400c65bf9a017e8a50d1708d5094fe65c40. Corresponding NSO banks are86F460 and86F5A0. Each row is28 bytes: create/destroy/update/draw pointers00/08/10/18,u8 usesAdjunct20,three preserved zero bytes21..23,u32 primary-copy bytes24. Both images carry the same sizes/adjunct flags/null patterns.

| Family | Subtype(decimal) | Primary bytes(decimal) | Uses adjunct | NSO create/destroy/update/draw | Steam create/destroy/update/draw |
|---|---:|---:|---:|---|---|
|copied|0|0|0|null/null/null/null|null/null/null/null|
|copied|1|232|0|null/null/3519B0/351BC0|null/null/53E410/53E590|
|copied|2|236|1|null/null/351BE0/351E60|null/null/53E5D0/53E7E0|
|copied|3|236|1|351ED0/351EE0/351EF0/352180|53E820/53E8C0/53E8F0/53EC20|
|copied|4|236|1|352250/352310/352320/3525B0|53ECB0/53ECE0/53ED10/53F040|
|copied|5|232|1|null/null/352650/352840|null/null/53F0D0/53F240|
|copied|6|0|0|null/null/null/null|null/null/null/null|
|copied|7|308|1|352860/352910/352920/352BB0|53F280/53F320/53F350/53F680|
|direct|0|0|0|null/null/null/null|null/null/null/null|
|direct|1|216|0|null/null/3531F0/3533C0|null/null/53F710/53F810|
|direct|2|228|1|null/null/353480/3536B0|null/null/53F850/53FA10|

The kind4 wrapper update is NSO353060/Steam53FCC0. It invokes subtype.update then increments instance.clock1C by0.5*liveFrameStep. The draw wrapper NSO3530D0/Steam53FD40 queues only after clock>0,appending its linked record at instance+38 to the selected ordering bucket. Primary+28 supplies a **u16** bucket selector0..6; NSO384CF0 masks this through its unsigned-short ABI and maps it to the renderer's bucket list. Do not read this as an arbitrary host pointer or use one unsorted global filter list. Direct-family update is NSO3539E0/Steam540180 and follows the same half-step order.

## Concrete legacy null subtype: no invented implementation

Copied filter subtype6 is an allzero row in both images,with primary-copy size0 and no update/draw callbacks. Generic update wrappers still perform an indirect subtype-update call; they do not supply a harmless fallback. Generic EP construction does not remap version200 subtype6 into another subtype. A portable renderer must report unsupported semantics before calling a missing function; it must not silently map6 to1/5/7.

The complete core recursive census finds exactly one such descriptor: data.cpk::system/tool/effect/sample/B_CAMRA0.EP,outer SHA05d4b59e5cf8dfce56008546d64a99ed1660634bd98628ca3c43beb37d734302. It is version200,kind4,subtype6,declared232-byte primary SHA c87ab49ac19038838776e8aecf62aacd3468586d2c4f5d7930790e44be4261c0. No measured named battle-root graph contains that subtype. This is a measured source/data boundary,not a proof that an arbitrary script could never request the tool path.

Across decimal617 core filter descriptor references,every **nonzero** native primary-copy size equals the declared wire primary size. The subtype6 zero-size/null case is classified separately,not passed off as a successful zero-byte renderer. The source/source pairing therefore rejects the earlier blanket historical-size suspicion for the real supported filter rows.

## Protected constructor boundary and inference card

Steam53FA50 immediately jumps to .arch VA16DABB9E0; Steam540000 immediately jumps to .arch VA16DDBB110. Their destinations were not read. **INFERRED Steam owner equivalence:** use the NSO352C80/3536D0 ownership contract because the paired banks,ordinary caller/wrapper fields,and source parameter sizes agree. Native construction copies the row-sized primary into a private parameter block,initializes clock0,colorFFFFFFFF,scale1,position(0,0,0,1),and independently allocates subtype state; clones re-run construction and share only a refcounted adjunct owner. Reset clears clock only,not a synthetic global RNG reseed.

**BBV-FILTER-OWNER (not run):** owner-operated unmodified Steam captures for W01 R_BLOCK and W07 ANALYZE at start,first visible filter frame,middle,fade-end,repeat,and simultaneous legal effects; decimal30 deterministic repetitions per transition. Freeze camera/resolution/poses and actual asset identities. Compare visible activation/timing/crop/tint and repeat behavior against Golden viewer numeric traces of clock,parameters,RNG position,private state and owner generations. Do not inspect retail memory,inject code,or use screenshots as proof of hidden refcounts. Supplement with portable clone/cancel/reload ownership tests. Keep this equivalence explicitly INFERRED until those source-independent observations qualify it; a protected body is not called proved.

## Reproduction and status

README-root-aware primitive_pairs.py produced PAIRING_SPAN_ASSERTIONS_PASS34 and read the ordinary PE exception directory in .rdata (decimal37524 function ranges). Reader SHA aca8c5ad2c7e0e5ca1c65bcaf63ef16ae693ea565cf9b2ab79ea18775f9ddf65; primitive-pairs.json SHA aebf64e0918b3248e5b1a81fbc1438ad212b6c79116adbe0966814d32d17b4de. The section-denying pe_ordinary.py SHA isea3682fd306fea405c13671579aefb8140640308c2477d86efb1f7ea79056ee2. Filter bank reader SHA2301825207345bf30aa9207ad81c453385ffee3c348c8d59ee7f7eebc12e5132; filter-tables.json SHA7d80d9749dd8e6707b9c7e6932a0d533e27ceb1dcd01be576a26c20634a4c301.

The exact paired handlers are now available for the remaining O03 geometry/filter and O04 backend work. This page does not falsely close those remaining equations,legacy model loaders,or O05's generic protected image lookup. No original game,GPU,or implementation acceptance run occurred.
