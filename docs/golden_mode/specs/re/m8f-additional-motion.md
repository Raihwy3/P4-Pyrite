# M8f ADDMOT playback: named quaternion and layer-transform deltas

Offsets/tags hexadecimal; counts explicitly decimal. This closes the installed2E4 animation-composition question in [AMD effects](m8f-amd-effects.md),not EDGE shaders or every generic GMO target. It supplements the existing M8c motion/curve owner,not a second animation-file format. No game was executed.

## Independent evidence and complete installed binding census

Steam ordinary4F899C/4F89B0/4F8A33 independently establish the2E4 count/group/name framing and success-dependent name cursor. NSO38EC20/3909D0 establish named-channel lookup and bit8000 propagation. The concrete consumer is NSO300040,which reads that same prepared group's flag table+68 by the B3 curve-reference low12-bit index. Its calls2F7CB0 and2FE920 apply the result to bone/material targets. This is an actual table-to-consumer link,not a guess based on an unrelated bit15 test.

Source image identities are pinned on the master page. Additional ordinary NSO spans:

| Span | SHA-256 |
|---|---|
| `[300040,300AA0)` | `0567f7f39401ba958169db42c7b1500532cb37369778631a7df1e43633909451` |
| `[2FE920,2FED00)` | `38b19b693ebec054abae0e447378459b53244d82b3e364de116a9f45e2403710` |

All decimal109 installed ADDMOT members/71 member identities occur in10 AMD roots/10 identities,all in data.cpk. Re-extracting these roots,checking their hashes,and resolving every named member against the selected GMO motion's B3 commands found decimal243 name occurrences,each with exactly one named curve/target match:

| Target type/property | Curve format | Option | Dimensions | Name occurrences |
|---|---|---|---|---:|
| 4/4B bone quaternion |84(binary16 spherical)|0|4|146|
| 8/98 material layer transform |81(binary16 linear)|0|4|90|
| 8/98 material layer transform |81(binary16 linear)|1|4|7|

No missing/ambiguous wire binding or bounds/hash exception. This is complete installed name-to-wire-binding coverage,not a claim that runtime instances or retail battle routes were exercised. Preserve runtime eligibility checks,including3909F0's channel flag bit1 skip; do not infer eligibility from a name alone.

Reader `<python> <scratch>/GoldenRE-M8f-evidence/addmot_bindings.py` SHA-256 `0995a23466e93583e888eb7ce5cea66dc9095f494860eb1f9728deb3bbfadd51`; receipt `addmot-bindings.json` SHA-256 `bd371244a143a71fd0cc4421851772f0813e64be47f06e488aef609d6c1381a9`. Final pass exit0,0.86 seconds analysis,with all243 names and zero missing/ambiguous/errors. An initial probe incorrectly looked for MODEL_DATA in the effect-only member manifest and failed before producing coverage; the corrected reader bounds-walks the raw CHNK to its single101 GMO member.

## Channel identity and flag ownership

Use the actual source0B motion group selected by the2E4 group word. A B3 command's four u32 arguments are target reference,target property,option/component,curve reference. The low12 bits of the latter select the0C curve/name; target bits16..30 identify bone4/material8 and low12 bits identify its target index. Do not confuse a curve index with a bone index,a group with a battle animation enum,or a layer option with a texture filename.

390940 addresses a runtime channel at collection+8 plus index*30,under the collection's u16 bound+18.390930 obtains the prepared source count through collection+40,field44.3909D0 writes `channel.flags16=(old&7FFF)|8000`; when channel+28 points to a prepared source owner,it ORs the flags into owner.flags32[channel.index1C] at owner+68. File GMO bytes are not rewritten into runtime pointers. Retain the model/clip/source generation while these bindings exist.

A portable decoder may store the resulting additional-binding set as immutable metadata shared by matching templates. Live destination quaternions,layer vectors,accumulated blend weights and clocks remain model-instance state. Do not share mutable transforms between clones or restart an unrelated effect owner to emulate a delta.

## Two sample times,not a saved previous-frame value

Let `T` be the native common sampling clock in300040 after its optional clock quantization. Frame58 advances by source.rate50*inputStep only under update-mask bit0; update-mask bit1 controls evaluation. The existing motion owner still owns endpoint/loop rules and blend weight60.

The optional common quantization is exactly this binary32/int32 operation sequence when the original model byte2D8 bit2 isclear:

```
a = f32(frame58 + f32(0.5))
if a >= 0: T = f32(trunc_s32(a))
else:      T = f32(trunc_s32(f32(a + f32(8388608))) - 8388608)
```

When that bit isset,T is frame58 unchanged. Do not silently replace the negative bias path with mathematical floor. The ordinary owner may additionally choose a property/context-specific current-sample time; retain its selected current value `C`. For installed layer property98,the current time is explicitly trunc_s32(T) converted tofloat. The previous sample used by the additional pass is always a fresh evaluation `P=curve(T-1)`,using the common clock,not the property-specific current time. It is **not** the last sampled time,not T-inputStep,and not a second independently advanced clock. This distinction matters for fractional clocks and repeated/skipped model frames.

For bone4B,the additional stage consumes the ordinary owner's current quaternion sample and its normal context-specific sampling policy. It does not override those source bone/skill rounding decisions. The portable adapter must therefore receive both the ordinary current sample and common T,not just a lossy integer frame. Existing GMO extrapolation and curve semantics apply independently to C and P; do not wrap T-1 manually before the curve evaluator.

## Installed bone4B: left-multiplied quaternion delta

All quaternions below use four f32 components XYZW. Define Hamilton product explicitly:

```
H(a,b).x = a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y
H(a,b).y = a.w*b.y + a.y*b.w + a.z*b.x - a.x*b.z
H(a,b).z = a.w*b.z + a.z*b.w + a.x*b.y - a.y*b.x
H(a,b).w = a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z
```

The native intermediate sequence is `n=length(P)`, `c=clamp(dot(P/n,P/n),-1,1)`, `I=(-P.x,-P.y,-P.z,P.w)/c`, `D=normalize(H(C,I))`. It then forms `Q=H(D,B)` where B is the **current destination bone quaternion**,not the bind quaternion or current sample C. For finite nonzero P this is the orientation of normalized current times conjugate previous; retain the stated binary32 intermediates when qualifying numeric agreement rather than replacing them with a differently ordered generic inverse. There is no source zero-length identity fallback in this branch.

Q enters the ordinary4B target path at bone+B0. Its blend accumulator at bone+80 becomes `s=min(old+weight,1)`,and interpolation fraction is weight/s. Bone updates are gated on positive source blend weight. Source ordering is significant: another channel may already have changed B and the accumulator. Do not compute all deltas from one frozen bind pose or add quaternion components.

### Exact ordinary quaternion blending kernel

2F8AF0 takes old B,new Q and fraction r. If r<=0 it copies B; if r>=1 it copies Q. Otherwise let d=dot(B,Q),a=1-r,b=r. When d is below the f32 whose **bits are3F7F8002** (do not round this to1-1/512),set b=-r for negative d and r otherwise; set theta=acosf(abs(d)),z=sinf(theta). Only when z exceeds the f32 with bits3851B717,set a=sinf((1-r)*theta)/z and b=sinf(b*theta)/z. Return a*B+b*Q componentwise. The near-aligned branch is linear and has **no final normalization**. Preserve sign handling and the sine cutoff; a generic always-normalizing SLERP changes this source path.

NSO MOD0 dynamic-symbol/relocation decoding independently resolves PLT530CC0/GOT87F870 to acosf,530AA0/GOT87F760 to sinf,and530A90/GOT87F758 to sqrtf. Reader `math_imports.py` SHA-256 `a13dbfbe4c0249e16389dc68ac45ee0ff2c8cd950177ef07da17dd72ce329f5e`; `math-imports.json` SHA-256 `ea305b848c23762228b75cc5dc3f770e63920160bf6fe793cfc814d54bc8f1be`. No protected code is involved.

## Installed material8/property98: accumulated four-component layer delta

Compute `delta[i]=C[i]-P[i]` for the four components. Material8 dispatch passes additionalMode=true to2FE920. Its property98 branch uses the B3 option as the layer index,not as a component mask. On the first animated use of a valid layer (layer.flagsC bit0 clear),initialize its vector50 to(0,0,1,1),and set bit0. Then add delta to the layer's current vector50 componentwise and store it; set material animation-state mask `01000100 << (option&31)` at material+A0. Native layer count is material+70 and layer pointers start+30.

This branch does **not** multiply the delta by the source blend weight or interpolate it from a bind vector. Without additionalMode,the same property98 path simply replaces the vector with C and marks the same state. Do not treat every material property as this accumulated vector: other target codes have distinct scalar/color/weighted paths. Source flags only choose delta preparation and this property-specific application; they are not a universal additive-animation opcode.

For non-bone target types,the source's general delta preparation subtracts the N returned components of P from C. For bone4 only property4B takes the special quaternion path; other bone properties are not converted to component deltas. Such noninstalled ADDMOT target variants require explicit source-qualified adapters rather than extrapolating the two supported installed cases.

## Decoder/owner and witness requirements

The binary-independent additional adapter needs: resolved motion/curve/target identity,current sample C,common sampling clock T,curve evaluator for T-1,source blend weight and accumulated target state. Apply the equations above in native channel order through the existing M8c model owner. Name lookup must retain the source success-dependent cursor behavior from the AMD wire page. A missing target/curve or unsupported target variant is a contextual failure,not accepted no-op output.

W14 tests UV option0 on em10A; [W18](m8f-amd-witnesses.md#w18-named-quaternion-additional-motion) tests the previously uncovered bone case on n5711_0 groups0/5. Qualify normal advance,fractional clocks,loop/start/end,duplicate evaluation and clone/cancel/reload. Capture C,P,D/delta,destination before/after and actual rendered output. This source/data closure does not claim those runtime witnesses passed or waive O08.
