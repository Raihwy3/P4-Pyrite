# M8f additional model-attached viewer witnesses W13..W18

These supplement, not replace, W01..W12 in [battle-effects acceptance](m8f-battle-effects.md). They are exact installed asset targets for the five AMD effect tag variants and observed lifecycle/texture edges. Selection is structural coverage, not proof that every chosen NPC/weapon is legally reachable in a retail battle. Viewer invocation must use the real M8c model/motion owner and [AMD effect decoder](m8f-amd-effects.md), not hand-authored proxy particles. No witness was rendered in this static specification lane.

For every card record: source path/root SHA, exact member SHA, decoded group/helper IDs, fixed camera/source transforms, time-step trace/global effect RNG state, active/pending effect/track identities, backend submissions and retained generation references. Capture0,1,2,15,30,60,120 plus actual sample-start/end, fade-end, model-motion end/loop and cancellation. Motion-group indices below are model SDK groups, not arbitrary battle animation enum values.

| Witness | Exact root | Bytes | Root SHA-256 | Covered feature set |
|---|---|---:|---|---|
| W13 | `data.cpk::model/persona/ps0CF.AMD` | 390944 | `972d67ebeeb8eaebb13954236841b99036aa5b9801508c8575174a5a52d2d87e` | E0, E2, TRACK, plain-track, textured-track |
| W14 | `data.cpk::model/pack/em10A.pac::em10A.AMD` | 444160 | `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | ADDMOT, E0, descending-helper |
| W15 | `data.cpk::model/weapon/wp954.AMD` | 16680 | `db7d53217342d8d89cb8647ab2d3f56e3b8f452f4dbce6aaf8595e96b45e1066` | TRACK, root-helper-override, textured-track |
| W16 | `data.cpk::model/pack/em115.pac::em115.AMD` | 1190752 | `919069313478669187b811ac32c1e72f87254865617ac1aef54c18445264792d` | E0, E2, reset-flag |
| W17 | `data.cpk::model/npc2/n19551_0.AMD` | 166104 | `8151766b96bf5a594af50d97e3f16d028cd76275d73ca0c0611872788d983d63` | EDGE |
| W18 | `data.cpk::model/npc2/n5711_0.AMD` | 258704 | `1b6c704a772e9ab1570afa34558123283049bc7b471a845bdeb6d67b65172389` | ADDMOT bone quaternion,groups0/5 |

## W13: Persistent versus motion-linked EPL; both plain/textured animated TRACK

Run every declared motion group listed below, then switch groups and clone the model. Persistent2E2 retains its own live owner;2E0 follows the selected group. Record helper transforms, EPL clocks, trail topology/colors/UV, selected texture hashes and actual draw calls. Both texture selectors0/1 occur in this model.

| Tag | AMD-relative offset | Member SHA-256 | Header values |
|---|---:|---|---|
| `2E2` | `0x5E878` | `43cb8b6d9289ca2bca4468d55d40c1fdd789d4b5fba45deee718d67a74586eb3` | motion=0; first=50; last=50; flags=0 |
| `2E0` | `0x5ECB0` | `eab8aabdffae847c096617d81042102dc13e6303f4527f2e710d96984cafb539` | motion=0; first=154; last=154; flags=0 |
| `2E3` | `0x5EEE8` | `8cecd667f95330b6001e605a18b0f51ae3738c5806ead0106b4a2bab898ff5ad` | motion=0; count=2; default_helpers=[65281,0]; textureSelectors=[0] |

## W14: Descending helper range and named additional-motion channel

Run ADDMOT group0 and the descending-range EPL group14/15/17 individually. The first helper1008 still creates exactly one instance when last0. Resolve the exact named layer-transform FCurve,record C and curve(T-1),and prove the component delta is accumulated into option0's layer vector according to the [source composition contract](m8f-additional-motion.md). A flag-only log or whole-member skip is insufficient. W18 separately covers quaternion composition.

| Tag | AMD-relative offset | Member SHA-256 | Header values |
|---|---:|---|---|
| `2E4` | `0x61FD8` | `ccf5ece0a86451eee24a2ade2a00771fd37aadcb98c241409084cbc130c45b5a` | count=1; selector=0; names=["08 - Default:08 - Default_Material_Tex1_Motion_FCurve"] |
| `2E0` | `0x627C0` | `e41af92d09cda3c6b11311524cd3082bbd1296185013058816fbe3885cb30ca7` | motion=14; first=1008; last=0; flags=0 |
| `2E0` | `0x685C8` | `28ce4d8acda4e6d0d7d9c2c14e3f367ca658cb967ea8566ee3c9f4df35aa57fc` | motion=15; first=901; last=907; flags=0 |

## W15: Default helper override and fixed shared trail image

Run source group3, then4 and9. Every track uses root defaults100/101 instead of silently retaining a different record pair. Show the real z0 image and sampled moving endpoints. The source uses mode1; do not invent an installed mode0 witness.

| Tag | AMD-relative offset | Member SHA-256 | Header values |
|---|---:|---|---|
| `2E3` | `0x3F78` | `0b94c6977d6aead35998404554129b2c4b9cfd7e38c108cbffd9c914c61d197a` | motion=3; count=1; default_helpers=[100,101]; textureSelectors=[1] |

## W16: Flagged per-motion reset versus persistent effects

Run flagged group12/13 through its actual first-frame/loop reset branch, with persistent2E2 active. Capture independent clocks/reset counters/global RNG position; reset does not reseed the global effect RNG. Repeat with two cloned models and cancel one.

| Tag | AMD-relative offset | Member SHA-256 | Header values |
|---|---:|---|---|
| `2E2` | `0xE33D8` | `981e176b682c9e3a30b54fbb5252f9e007c02f9439aaa9884566d4d14a73399c` | motion=0; first=900; last=900; flags=0 |
| `2E0` | `0xEA670` | `7d38fe90c941c8c0736056574ac35db4383a46f53e8c37a1abb45f161014e25e` | motion=5; first=1000; last=1000; flags=1 |
| `2E0` | `0x10A370` | `170431deb3b3d8ee6f7003650416b4a8d8e1ee89c541d6c61e5b49f9289b1c28` | motion=13; first=1000; last=1000; flags=0 |

## W17: EDGE parameter application

Render the real model with raw EDGE values600/800/30/700/700/1000: converted model200 vector(.7,.7,1),210 vector(.6,.8,3). Capture edge/material state and actual edge geometry/pixels; a mesh-only draw with no edge state fails. This is a format-integration card, not a claim of retail battle reachability for this NPC.

| Tag | AMD-relative offset | Member SHA-256 | Header values |
|---|---:|---|---|
| `2E5` | `0x288B8` | `fa1fe3cc870b4d8173ad4a8cb68af04423cdde7eb559b9160338a12c0a898176` | parameters=[600,800,30,700,700,1000] |

## W18: Named quaternion additional motion

Run n5711_0 motion groups0 and5 separately. Both name `moji_omote_Bone_rot_FCurve`,but bind different group-local0C curves. Group0's B3 index62/curve reference000C003E has41 keys; group5's B3 index63/reference000C003F has25 keys. Both target word0004104D,property4B,option0,format84,dimension4. Preserve the referenced bone's scope; 004D is not a global helper ID.

| Tag | AMD-relative payload offset | Member SHA-256 | Header values |
|---|---:|---|---|
| 2E4 | 3F138 | `f91d3e99a6a2d802cd7b62fce16655536582c0c6e13dcb1ab19eb851d88421ba` | count1,group0,name above |
| 2E4 | 3F1F0 | `e1b2070795c3b55b7065a0052c85d8647ca10d01c7e4ff02008f06bc22499d81` | count1,group5,name above |

Record current sample C,previous evaluation P at common T-1,normalized delta D,current destination B,and the target H(D,B) before ordinary accumulated-weight blending. Include fractional sampling and two independently transformed clones,then loop,cancel one,restart the other. Compare actual final bone/model pixels as well as numeric traces; plain replacement by C,component addition,reversed quaternion product and use of a saved previous frame must fail. This is a viewer model target,not a newly proven legal NPC battle route.

## Cross-card qualification

- All five tags must decode to the typed owners in the AMD contract. Additional preserved suffix bytes are retained, never reinterpreted as new entries.
- Exercise template/byte-owner sharing with distinct live transforms, clocks and ribbon geometry. Cancel one clone without invalidating the survivor.
- Select different model motion groups while effects are active; observe real pending-to-active replacement and delay gating. Do not reset persistent effects unconditionally.
- A named-curve resolution failure, unresolved helper, missing texture or unsupported shader is a diagnostic failure/OPEN, not accepted blank output.
- These cards do not waive O01..O08 or the common49 installation/teardown matrix. Main/implementation owners still owe actual GPU/runtime receipts.

Original W13..W17 selection receipt amd-witnesses.json SHA-256`3768ae92f208a66708c9d050d551003bfce090552f5e31dcb27aa468ea709577`. W18's exact group/curve/member identity comes from the complete `addmot-bindings.json` receipt sealed in the [additional-motion contract](m8f-additional-motion.md); it is a mandatory quaternion case,not a falsely claimed rerun of the original five-card selection.
