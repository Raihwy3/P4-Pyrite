# L1 cohort 3A1: fixed geometric axis constructors

## Decision and complete logical values

Main admits **005efa10 (X),005efa30 (Z): 2 PROVEN /32 PS2 B**, with **PROVEN-code** components. Both remain **pending-seam**, not runtime closure. Full evidence, image/code/data hashes and exclusive bounds are in [the proof card](l1-cohort-3A1-fixed-axes-proof.json).

The semantic values are exact `f32[3]`: X=`[1,0,0]`, Z=`[0,0,1]`, raw words X=`3f800000/00000000/00000000`, Z=`00000000/00000000/3f800000`. The complete corroborating NSO bank `7100792b90..7100792bb4` is **36 B: X,Y,Z at12B stride**, not old48B/16B stride. Y is full-bank context only: `005efa20` is not owned or edited here. The last4B of each old16B partition are alignment, not a fourth Golden component or permission to consume the next native vector.

## Structural proof and all old users

- Old `146f50` builds identity, rotates angle[1]/Y, angle[0]/X, angle[2]/Z with combine1, then translates with combine2 and returns/copies64B. NSO `2a20e0..2a2170` preserves the complete operation/angle/combine protocol, with hidden aggregate-result pointer x8, identity338a90, rotation339660 and translation339540. GOT `880a18/880a20/880fc8` resolves Y=`792b9c`, X=`792b90`, Z=`792ba8`.
- Old `28c580` additionally consumes X and Y in the complete three-slot light updater: selection modes3/2/1, resource kinds1/3/12, paired RGB colors, Y/X rotations, real resource and default paths. Native `146cc0..147240` structurally corresponds and uses those same GOT-resolved X/Y constants. X's full old literal-reader set is146f50+28c580; Z's is146f50. Old matrix helper's direct callers146a10/26c190/288170 remain explicit translated/inlined context.
- Independently, Steam ordinary `.shared` constructor `415300..415607` writes complete stack Y/X/Z float3 values at `41532e..415359` (exclusive end415361). Its actual effect-model path `4154f2..41553d` calls identity504200, then consumes Y/X/Z at rsp+30/+40/+50 with angles+14/+10/+18, combine1, through5051f0 at41550d/415525/41553d. Full actual return is415606; unwind metadata fragments are not separate functions.

This is a structural fixed-axis constructor proof; unrelated equal-looking SIMD identity pools and the different Steam compact triad are **not** used as evidence. Main explicitly ruled that the as-yet-unpaired **separate Steam light updater and standalone matrix helper are informational open consumers, not admission prerequisites**. If an implementer needs those paths, they receive the same exact constants. No other value is implied.

## Binding contract

**required_seams=[golden-native-driver:scene-fixed-axes]**. In Golden mode use the authored fixed float3 constructor/value path for every listed old reader and translated/inlined/native alias; do not retain a PS2 payload read as its source. Preserve actual native matrix/light behavior and combine/order semantics. Never read the NSO at runtime, mis-stride its compact bank, invent a fourth component or treat partition alignment as another Golden value. The original aligned partition remains available to PS2 mode; this is not a layout-compatible whole-bank overwrite or proof of rendering/color/default semantics.

## Exercised static evidence

`"<git-install>/bin/bash.exe" -c 'export PATH=/usr/bin:/bin:$PATH; <python>/python.exe <scratch>/GoldenRE-notes/l1/l1c3A1_fixed_axes_proof.py'`

Observed: `QUALIFIED2/32B; FIXED_X_Z_FLOAT3_CODE_CONSTRUCTORS; FULL_XYZ36B_BANK_GOT; ALL_OLD_LITERAL_USERS; STEAM_STACK_CONSTRUCTORS_AND_ROTATE_USERS; NO_RUNTIME_NSO`.

The first gate attempt stopped on RELA addresses treated as absolute; the actual records store relative offsets. After normalizing slot and addend with the NSO base, the source gate passed. Earlier Romwright extracts for2a1ed0/2a20e0 failed with1/1 and empty output: they are **not** claimed as successful decompilations. The complete ordinary ARM64 instructions supply the matrix-helper witness instead.

Only these2 canonical rows, their2 archive duplicates,2 triage rows, this card/doc and the own A1 summary changed. Every foreign raw JSONL line was asserted byte-identical before installation. No build, verify, objdiff, unittest, BBV, CI, game/emulator execution or `.arch` decoding was run. Main owns repository checks; native/provider binding remains unqualified.
