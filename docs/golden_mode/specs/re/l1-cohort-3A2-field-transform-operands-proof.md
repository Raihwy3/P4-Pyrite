# Field transform operands

Two source admissions: `005efe38` (8B) PROVEN-code for the animation axis XY `(0,1)`; `005f1530` (32 allocated bytes, 24 live) PROVEN for two complete unit-model scale triplets.

Original `153300` loads XY through `153324` and rotates typed model/effect entries. Ordinary Steam `314560` explicitly constructs `(0,1,0)`, applies model-kind mask `0x85` (0/2/7), and handles effect kind1 through actual degree conversion/quaternion setters. The complete Steam clone `314670` and independent NSO `1eeae0` confirm the same axis. Clone construction already rotates main/hit/optional-camera objects: retaining the old independent primary-clump rotation loop would duplicate work, not preserve Golden behaviour.

Original `165fb0` corresponds to actual Steam `31a9d0` and NSO `1f44a0`: clone/register resource, select encounter+7 bit0, apply variant scale, rotate/translate, animate/color and create the marker. Steam `31aa95/31aaa7` read all three components at `b0d348+12*variant`, exactly two records `(0.7,0.7,0.7)` and `(1.2,1.2,1.2)` with source f32 rounding preserved. Original allocation tail8 is not live scale data.

**Physical adjacency is not portable:** NSO packs the marker scales after these24 bytes, whereas Steam uses separate `b0cda8` at `31ac62/31ac7a`. Steam `b0d348+24` is pointer data, not marker floats. This proof makes no additional marker-row admission. The cached NSO decompile starts at `1f44a4`; raw true entry `1f44a0` supplies the null guard.

Both seams remain pending. Real resource/model/effect, transform, animation/color/visibility, timing and rendering providers must qualify all translated/native/inlined aliases before runtime acceptance. No PS2 layout fallback, tail copy, global equal-number patch, whole-function match or game execution is claimed.
