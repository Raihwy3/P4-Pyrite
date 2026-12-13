# M8f affine, helper and drawable camera adapters

This closes the source-math adapter boundary shared by Model26,Helper27,Drawable32 and AMD-attached EPL/TRCK. It does not claim a qualified GPU backend or close unrelated BattleOnly camera-action facades. Facts come from ordinary Switch1.2 functions3388B0/338AC0/338D30/3393A0/339660/339730/33A3F0/33A540/33A5E0/33A680/33DA80/33DCC0/38AA40, with pivotal caller offsets/types checked against native instructions. Reuse these operations in the established M8c model/camera owner, not a second scene graph.

## Source affine convention

A matrix is16 f32 in row-major order. Basis rows are indices0..2,4..6,8..10; translation is12..14; homogeneous column is(0,0,0,1). For row-vector position v:

`Point(v,M)[j]=v.x*M[j]+v.y*M[4+j]+v.z*M[8+j]+M[12+j]`,j=0..2.

`Direction(v,M)` omits translation; this is33DCC0. For `C=Multiply(A,B)`(338AC0):

- `C[4*i+j]=A[4*i]*B[j]+A[4*i+1]*B[4+j]+A[4*i+2]*B[8+j]`,i,j=0..2.
- `C[12+j]=B[12+j]+A[12]*B[j]+A[13]*B[4+j]+A[14]*B[8+j]`.
- SetC3/C7/C11=0,C15=1.

Thus points apply A,thenB. An engine using column vectors must transpose/convert this contract once at its boundary, not reverse individual effect equations opportunistically.

Safe normalization used by33DA80 and the orthonormalizer is `N(v)=v*k`,where k=1 when dot(v,v)==0,otherwise1/sqrt(dot(v,v)). A zero vector stays zero; do not substitute an arbitrary unit axis.3388B0 computes reciprocal square root when its square root is positive; the caller's zero-length substitution is part of this operation. Keep f32 intermediates and source comparisons, not an epsilon-based replacement.

## Axis-angle degrees and combine modes

339660 normalizes the axis as above and computes sin/cos at `angle*0.017453292f`: **angles are degrees**. Let normalized axis(x,y,z),c=cos(theta),s=sin(theta),k=1-c.339730 builds row matrix:

```
[ c+x*x*k, x*y*k+z*s, x*z*k-y*s ]
[ x*y*k-z*s, c+y*y*k, y*z*k+x*s ]
[ x*z*k+y*s, y*z*k-x*s, c+z*z*k ]
```

Translation0,homogeneous column standard. Combine0 replaces;1 premultiplies(R*M);2 postmultiplies(M*R).3393A0 scale uses the same modes:0 diagonal replacement,1 scales basis rows and leaves translation,2 scales basis columns **and translation**. Drawable32 builds Rx(Xdegrees),postmultiplies nonzero Ry andRz,then postmultiplies uniform scale with mode2. Its local rotation/scale translation is zero, so this does not create a hidden camera offset.

## Model helper query38AA40

This is a helper-ID lookup, **not direct bone-array indexing**. Native model+590 is a u16 count. The helper table starts+5A0 with50-byte entries: local affine matrix00..3F,identifier u32+40,SDK node indexu32+44. Query compares the requested signed-int bit pattern against the identifier. On a match:

1. Resolve that entry's SDK node through390740 and its matrix through3908C0.
2. `out=Multiply(helperLocal,nodeMatrix)`.
3. Negate out indices4,5,6 and8,9,10: its second/third basis rows, **not its translation**.
4. Returntrue.

If model is null or no identifier matches, returnfalse **without writing out**. The consumer's fallback is therefore essential. AMD-attached EPL385680 explicitly copies model root matrix330 after a failed query. TRCK endpoint callback385CC0 ignores the boolean; no defined missing-helper fallback was established there. A viewer must resolve its actual helper IDs and report a missing link, not present uninitialized/zero positions as valid source behavior.

TRCK's stored endpoint fields are rawu16, but385CC0 uses SXTH before the query: effective IDs are signed16. Attached EPL header IDs are zero-extended u16 instead. Preserve this distinction, particularlyFFFF; do not globally normalize every helper ID through one unsigned API. Helper27 iterates IDs0..anchorCount-1 by source convention; the returned count is helper records, not necessarily skeletal bone count.

## Orthonormalization338D30

This operation removes scale/shear by selecting the most orthogonal row pair; it is **not matrix inversion**. Preserve translation unchanged. Normalize X,Y,Z independently with N above. For finite ordinary inputs let a=abs(dot(Y,Z)),b=abs(dot(Z,X)),c=abs(dot(X,Y)). Choose:

- if b>a: choose(X,Y)when c<=a,otherwise(Y,Z).
- otherwise: choose(X,Y)when c<=b,otherwise(Z,X).

For selected cyclic pair(A,B),keepA,compute the third cyclic rowC=N(A cross B),then recomputeB=N(C cross A). Write rows in original X/Y/Z positions. This gives the exact tie preference:XY first,thenZX,thenYZ. Do not independently normalize three sheared rows and call that equivalent.

The source also branches on the three reciprocal-length factors nx/ny/nz: if !(nx>0),selectYZ;else if !(ny>0),selectZX;else if !(nz>0),selectXY;otherwise use the dot comparisons above. This records the actual exceptional branch structure without promising meaningful rendering for nonfinite asset parameters. Zero finite rows use factor1,not0,so enter the ordinary pair selection. In particular an all-zero basis stays zero; there is no invented identity fallback.

## Positive-W matrix-to-quaternion33A3F0

Let trace=M0+M5+M10. If trace>0: r=sqrt(trace+1),h=0.5/r; q=(h*(M6-M9),h*(M8-M2),h*(M1-M4),0.5*r).

Otherwise choose the largest diagonal with these exact ties: if M0<=M5 chooseZ when M5<=M10,elseY;otherwise chooseZ when M0<=M10,elseX. Use:

- X: r=sqrt(1+M0-M5-M10),h=.5/r; q=(.5*r,h*(M1+M4),h*(M2+M8),h*(M6-M9)).
- Y: r=sqrt(1+M5-M10-M0),h=.5/r; q=(h*(M4+M1),.5*r,h*(M6+M9),h*(M8-M2)).
- Z: r=sqrt(1+M10-M0-M5),h=.5/r; q=(h*(M8+M2),h*(M9+M6),.5*r,h*(M1-M4)).

AMD-attached EPL385680 orthonormalizes, applies this conversion, divides all quaternion components by its length when length!=0, then rebuilds rotation. With q=(x,y,z,w),k=2/dot(q,q),its row matrix is:

```
[1-k*(y*y+z*z), k*(x*y+w*z), k*(x*z-w*y)]
[k*(x*y-w*z), 1-k*(x*x+z*z), k*(y*z+w*x)]
[k*(x*z+w*y), k*(y*z-w*x), 1-k*(x*x+y*y)]
```

Preserve the queried/fallback translation. IDs>=decimal1000 skip this orientation path and use identity basis instead. The separate Helper27 converter361950 uses negative-W and a different trace/tie boundary, fully specified in [model/helper contract](m8f-model-helper-drawable.md); do **not** replace either with the other merely because q and-q sometimes describe equivalent rotations.

## Drawable32 camera binding

39E580 provides the active owned camera.334800 returns its frame(camera+08).3369D0 refreshes dirty hierarchy state then returns that frame's cached world matrix(frame+60). By contrast336A50 returns local matrix(frame+20). Drawable32 uses **world**, not local and not the inverse view matrix itself.

Let C be that camera-frame world matrix, n/f its near/far values from334850/3348A0,px/py its projection factors at camera80/84. The source logical reference is960x540. For scalar curve value s:

```
z = n*(-65535)*f / (f*(-65535)+(f-n)*31) +100
hx=px*z; hy=py*z
u=(s/10)*(2*hx/960)
R=Rx(primary80)*Ry(primary84)*Rz(primary88)*Scale(u,u,u)
modelMatrix=Multiply(R,C)
p=(2*hx*(.5-(instanceX+offsetX)/960),
   2*hy*(.5-(instanceY+offsetY)/540),z+offsetZ)
modelMatrix.translation=Point(p,C)
```

Nonzero Y/Z rotations are conditionally applied; X is always initialized. These formulas, degree units, row product, parented camera world getter and refresh order replace the earlier unresolved composition adapter. Backend ownership must supply the real active camera and submit the real model; this is now an implementation/qualification boundary, not a missing source-math equation.

## Drawable timing correction from native instructions

362760 uses `ceil(frame+0.5*step)`(FRINTP),**not truncation**. Its finished test compares raw unsigned duration against `u32(floor(frame)+1)`(FRINTM thenFCVTZU). The362BF0 callback instead converts the same duration bits to signed32 before comparing the model frame; preserve that mixed interpretation rather than normalizing it to one signedness. Color/scalar curve evaluation uses truncation toward zero. For nonnegative normal durations the views coincide; negative/sentinel bits require their actual consumer semantics. These facts supersede float/int aliases in pseudocode and are reflected in the model contract.
