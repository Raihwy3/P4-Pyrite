#include "p4pc/vu0.h"

/* Affine 4x3 product: rows 0-2 use the xyz parts of B's rows, row 3 adds B's
 * row 3 with weight 1 (vf0.w). The w lanes of the stored rows are whatever the
 * VU0 registers held, as on hardware; the flags word at +0xC is the AND of both
 * inputs' flags words. */
u8 *RwMatrixMultiply(u8 *arg0, u8 *arg1, u8 *arg2)
{
#ifdef __3DS__
    const float *a = (const float *)arg1;
    const float *b = (const float *)arg2;
    float *d = (float *)arg0;
    u32 flags = *(const u32 *)(arg1 + 0xC) & *(const u32 *)(arg2 + 0xC);
    const float b00 = b[0],  b01 = b[1],  b02 = b[2];
    const float b10 = b[4],  b11 = b[5],  b12 = b[6];
    const float b20 = b[8],  b21 = b[9],  b22 = b[10];
    const float b30 = b[12], b31 = b[13], b32 = b[14];
    const float a00 = a[0],  a01 = a[1],  a02 = a[2];
    const float a10 = a[4],  a11 = a[5],  a12 = a[6];
    const float a20 = a[8],  a21 = a[9],  a22 = a[10];
    const float a30 = a[12], a31 = a[13], a32 = a[14];

    d[0]  = a00 * b00 + a01 * b10 + a02 * b20;
    d[1]  = a00 * b01 + a01 * b11 + a02 * b21;
    d[2]  = a00 * b02 + a01 * b12 + a02 * b22;
    d[4]  = a10 * b00 + a11 * b10 + a12 * b20;
    d[5]  = a10 * b01 + a11 * b11 + a12 * b21;
    d[6]  = a10 * b02 + a11 * b12 + a12 * b22;
    d[8]  = a20 * b00 + a21 * b10 + a22 * b20;
    d[9]  = a20 * b01 + a21 * b11 + a22 * b21;
    d[10] = a20 * b02 + a21 * b12 + a22 * b22;
    d[12] = a30 * b00 + a31 * b10 + a32 * b20 + b30;
    d[13] = a30 * b01 + a31 * b11 + a32 * b21 + b31;
    d[14] = a30 * b02 + a31 * b12 + a32 * b22 + b32;
    *(u32 *)(arg0 + 0xC) = flags;
    return arg0;
#else
    u32 flags;

    p4_vu0_lqc2(1, arg1 + 0x00);
    p4_vu0_lqc2(2, arg1 + 0x10);
    p4_vu0_lqc2(3, arg1 + 0x20);
    p4_vu0_lqc2(4, arg1 + 0x30);
    flags = *(u32 *)(arg1 + 0xC);
    p4_vu0_lqc2(5, arg2 + 0x00);
    p4_vu0_lqc2(6, arg2 + 0x10);
    p4_vu0_lqc2(7, arg2 + 0x20);
    p4_vu0_lqc2(8, arg2 + 0x30);
    flags &= *(u32 *)(arg2 + 0xC);

    p4_vu0_mul(P4_VU_ACC, P4_VU_XYZ, 5, 1, P4_VU_BC_X);
    p4_vu0_madd(P4_VU_ACC, P4_VU_XYZ, 6, 1, P4_VU_BC_Y);
    p4_vu0_madd(9, P4_VU_XYZ, 7, 1, P4_VU_BC_Z);

    p4_vu0_mul(P4_VU_ACC, P4_VU_XYZ, 5, 2, P4_VU_BC_X);
    p4_vu0_madd(P4_VU_ACC, P4_VU_XYZ, 6, 2, P4_VU_BC_Y);
    p4_vu0_madd(10, P4_VU_XYZ, 7, 2, P4_VU_BC_Z);

    p4_vu0_mul(P4_VU_ACC, P4_VU_XYZ, 5, 3, P4_VU_BC_X);
    p4_vu0_madd(P4_VU_ACC, P4_VU_XYZ, 6, 3, P4_VU_BC_Y);
    p4_vu0_madd(11, P4_VU_XYZ, 7, 3, P4_VU_BC_Z);

    p4_vu0_mul(P4_VU_ACC, P4_VU_XYZ, 5, 4, P4_VU_BC_X);
    p4_vu0_madd(P4_VU_ACC, P4_VU_XYZ, 6, 4, P4_VU_BC_Y);
    p4_vu0_madd(P4_VU_ACC, P4_VU_XYZ, 7, 4, P4_VU_BC_Z);
    p4_vu0_madd(12, P4_VU_XYZ, 8, 0, P4_VU_BC_W);

    p4_vu0_sqc2(arg0 + 0x00, 9);
    p4_vu0_sqc2(arg0 + 0x10, 10);
    p4_vu0_sqc2(arg0 + 0x20, 11);
    p4_vu0_sqc2(arg0 + 0x30, 12);
    *(u32 *)(arg0 + 0xC) = flags;
    return arg0;
#endif
}
