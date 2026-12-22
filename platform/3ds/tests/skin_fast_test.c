/* The SIMD skinning kernels (src/render/p4gl_skin.h) against the scalar ones they replace in the atomic renderer's skin_upload: bit for bit, on random bone
 * matrices, vertices, weights and bone indices, in the EE float mode (round toward zero, flush to zero, denormals are zero: the game thread's) and in the host's
 * round-to-nearest mode. The inputs include negative zeros, denormals, zero and negative weights, bone indices past the usable count, vertices with no weight at
 * all, odd vertex counts, a missing normal array, and a magnitude range that overflows to infinity and NaN in some vertices (the NaNs of one operation are all
 * the default NaN, so the bits still agree). A vertex's bytes outside pos and nrm must stay untouched. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "p4pc/hostmath.h"
#include "p4gl_skin.h"

#if P4GL_SKIN_SIMD
#if defined(__SSE2__)
static void mode_nearest(void) { _mm_setcsr(_mm_getcsr() & ~P4PC_MXCSR_EE); }
static void mode_ee(void) { _mm_setcsr(_mm_getcsr() | P4PC_MXCSR_EE); }
#else
static void mode_nearest(void) { p4pc_fpcr_set(p4pc_fpcr_get() & ~P4PC_FPCR_EE); }
static void mode_ee(void) { p4pc_fpcr_set(p4pc_fpcr_get() | P4PC_FPCR_EE); }
#endif

static uint64_t sRng = 0x9E3779B97F4A7C15ull;

static uint32_t rnd(void)
{
    sRng ^= sRng << 13;
    sRng ^= sRng >> 7;
    sRng ^= sRng << 17;
    return (uint32_t)(sRng >> 16);
}

static float bitsf(uint32_t u)
{
    float f;

    memcpy(&f, &u, sizeof f);
    return f;
}

/* A finite float: a random sign, exponent in [-140, hi] (below -126 a denormal) and mantissa; sometimes exactly 0, -0, 1, -1. */
static float rfloat(int hi)
{
    const uint32_t kind = rnd() % 16u;
    uint32_t e;

    if (kind == 0) return 0.0f;
    if (kind == 1) return -0.0f;
    if (kind == 2) return 1.0f;
    if (kind == 3) return -1.0f;
    if (kind < 8) return (float)((int)(rnd() % 2001u) - 1000) / 64.0f; /* ordinary game-sized values */
    e = (uint32_t)(rnd() % (uint32_t)(hi + 141)); /* 0 .. hi + 140 */
    if ((int)e - 140 <= -127) {
        return bitsf((rnd() & 0x80000000u) | (rnd() & 0x007FFFFFu)); /* denormal */
    }
    return bitsf((rnd() & 0x80000000u) | (((uint32_t)((int)e - 140 + 127) & 0xFFu) << 23) | (rnd() & 0x007FFFFFu));
}

static float rweight(void)
{
    const uint32_t kind = rnd() % 10u;

    if (kind < 3) return 0.0f;
    if (kind == 3) return -0.0f;
    if (kind == 4) return -(float)(rnd() % 100u) / 100.0f;
    if (kind == 5) return bitsf(rnd() & 0x007FFFFFu); /* denormal */
    return (float)(rnd() % 1001u) / 1000.0f;
}

enum { MAXV = 70, STRIDE = 44, MAXB = 12 };

static float sBones[MAXB][16] __attribute__((aligned(16)));
static float sBonesS[MAXB][16] __attribute__((aligned(16)));

static int run_case(int hi, int mode)
{
    static float skinToBone[MAXB * 16], nodes[MAXB * 16], weights[MAXV * 4], verts[MAXV * 3], normals[MAXV * 3];
    static uint32_t indices[MAXV];
    static uint8_t outS[MAXV * STRIDE + 16], outV[MAXV * STRIDE + 16];
    const int32_t numVertices = 1 + (int32_t)(rnd() % MAXV);
    const int32_t numBones = 1 + (int32_t)(rnd() % MAXB);
    const int32_t usable = 1 + (int32_t)(rnd() % (uint32_t)numBones);
    const int haveNormals = (int)(rnd() % 4u != 0);
    const int hasNormalArray = (int)(rnd() % 5u != 0);
    int32_t i;
    int32_t k;

    for (i = 0; i < numBones * 16; i++) {
        skinToBone[i] = rfloat(hi > 20 ? 20 : hi);
        nodes[i] = rfloat(hi > 20 ? 20 : hi);
        if (i % 4 == 3) { /* the fourth column: anything, flags words included */
            nodes[i] = bitsf(rnd());
            skinToBone[i] = bitsf(rnd());
        }
    }
    for (i = 0; i < numVertices; i++) {
        for (k = 0; k < 3; k++) {
            verts[i * 3 + k] = rfloat(hi);
            normals[i * 3 + k] = rfloat(hi);
        }
        for (k = 0; k < 4; k++) {
            weights[i * 4 + k] = rweight();
        }
        if (rnd() % 8u == 0) {
            weights[i * 4 + 0] = weights[i * 4 + 1] = weights[i * 4 + 2] = weights[i * 4 + 3] = 0.0f; /* no weight at all */
        }
        indices[i] = rnd(); /* bytes past `usable` happen */
        if (rnd() % 2u) {
            indices[i] = (rnd() % (uint32_t)usable) | ((rnd() % (uint32_t)usable) << 8) | ((rnd() % (uint32_t)usable) << 16) | ((rnd() % (uint32_t)usable) << 24);
        }
    }
    if (mode == 1) {
        mode_nearest(); /* the host's nearest mode */
    }
    p4gl_skin_bones_scalar(skinToBone, nodes, usable, sBonesS);
    p4gl_skin_bones_simd(skinToBone, nodes, usable, sBones);
    for (i = 0; i < usable; i++) {
        if (memcmp(sBones[i], sBonesS[i], sizeof sBones[i]) != 0) {
            printf("skin_fast_test: bone %d differs (hi %d mode %d)\n", (int)i, hi, mode);
            return 1;
        }
    }
    memset(outS, 0xA5, sizeof outS);
    memset(outV, 0xA5, sizeof outV);
    p4gl_skin_verts_scalar(outS, STRIDE, (const uint8_t *)verts, hasNormalArray ? (const uint8_t *)normals : NULL, weights, indices, (const float (*)[16])sBonesS, usable,
                           numVertices, haveNormals);
    p4gl_skin_verts_fast(outV, STRIDE, (const uint8_t *)verts, hasNormalArray ? (const uint8_t *)normals : NULL, weights, indices, (const float (*)[16])sBones, usable,
                         numVertices, haveNormals);
    if (mode == 1) {
        mode_ee();
    }
    for (i = 0; i < numVertices; i++) {
        if (memcmp(outS + i * STRIDE, outV + i * STRIDE, STRIDE) != 0) {
            float a[6], b[6];

            memcpy(a, outS + i * STRIDE, 24);
            memcpy(b, outV + i * STRIDE, 24);
            printf("skin_fast_test: vertex %d of %d differs (hi %d mode %d haveNormals %d): scalar %g %g %g / %g %g %g, simd %g %g %g / %g %g %g\n", (int)i, (int)numVertices,
                   hi, mode, haveNormals, (double)a[0], (double)a[1], (double)a[2], (double)a[3], (double)a[4], (double)a[5], (double)b[0], (double)b[1], (double)b[2],
                   (double)b[3], (double)b[4], (double)b[5]);
            return 1;
        }
        if (outV[i * STRIDE + 24] != 0xA5 || outV[i * STRIDE + STRIDE - 1] != 0xA5) {
            printf("skin_fast_test: vertex %d: bytes past pos and nrm were written\n", (int)i);
            return 1;
        }
    }
    if (memcmp(outS, outV, sizeof outS) != 0) {
        printf("skin_fast_test: bytes past the last vertex differ\n");
        return 1;
    }
    return 0;
}

static int edge_cases(void)
{
    float bones[1][16], pos[3] = {1,1,1}, normal[3] = {1,1,1}, weights[4] = {1,0,0,0};
    uint32_t index = 0;
    float scalar[11] = {0}, fast[11] = {0};
    for (int i = 0; i < 16; i++) bones[0][i] = -0.0f;
    for (int mode = 0; mode < 2; mode++) {
        if (mode) mode_ee(); else mode_nearest();
        for (int missing = 0; missing < 2; missing++) {
            const uint8_t *n = missing ? NULL : (const uint8_t *)normal;
            p4gl_skin_verts_scalar((void *)scalar,44,(void *)pos,n,weights,&index,bones,1,1,1);
            p4gl_skin_verts_fast((void *)fast,44,(void *)pos,n,weights,&index,bones,1,1,1);
            if (memcmp(scalar,fast,sizeof scalar)) return 1;
        }
        /* Unaligned input/output must retain the safe reference path. */
        uint8_t input[13], output[45];
        memcpy(input+1,pos,12);
        p4gl_skin_verts_scalar((void *)scalar,44,input+1,NULL,weights,&index,bones,1,1,1);
        memset(output,0,sizeof output);
        p4gl_skin_verts_fast(output+1,44,input+1,NULL,weights,&index,bones,1,1,1);
        if (memcmp(scalar,output+1,sizeof scalar)) return 1;
        /* Prepared single-bone unit weights (PS2 offset in bits 2..9) match untagged scalar. */
        float tagged[8] = {bitsf(0x3F800000u | 12u), 0.0f, 0.0f, 0.0f,
                           bitsf(0x3F000000u | 8u), bitsf(0x3F000000u | 4u), 0.0f, 0.0f};
        float raw2[8] = {1.0f, 0.0f, 0.0f, 0.0f, tagged[4], tagged[5], 0.0f, 0.0f};
        float pos2[6] = {1.5f, -2.25f, 3.75f, -0.5f, 4.0f, 1.25f};
        float nrm2[6] = {0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f};
        uint32_t idx2[2] = {0u, 0u};
        float b2[1][16] = {{1,0,0,0, 0,1,0,0, 0,0,1,0, 5,-3,2,1}};
        float outRef[22] = {0}, outPrep[22] = {0};
        unsigned rigid = 0;
        p4gl_skin_verts_scalar((void *)outRef, 44, (void *)pos2, (void *)nrm2, raw2, idx2, b2, 1, 2, 1);
        p4gl_skin_verts_fast_prepared((void *)outPrep, 44, (void *)pos2, (void *)nrm2, tagged, idx2, b2, 1, 2, 1, 1, &rigid);
        if (rigid != 1u || memcmp(outRef, outPrep, sizeof outRef) != 0) return 1;
        /* Non-multiple-of-4 low bits must NOT match prepared unit weights. */
        float nonMult4[4] = {bitsf(0x3F800000u | 1u), 0.0f, 0.0f, 0.0f};
        rigid = 99;
        p4gl_skin_verts_fast_prepared((void *)outPrep, 44, (void *)pos2, (void *)nrm2, nonMult4, idx2, b2, 1, 1, 1, 1, &rigid);
        if (rigid != 0u) return 1;
    }
    mode_nearest();
    return 0;
}
int main(void)
{
    if (edge_cases()) { puts("skin_fast_test: edge case failed"); return 1; }
    static const int kHi[] = {4, 10, 30, 60, 110};
    int bad = 0;
    unsigned cases = 0;
    int mode;
    unsigned n;

    if (!p4pc_fpu_ee_mode()) {
        puts("skin_fast_test: no EE float mode on this target (skipped)");
        return 0;
    }
    for (mode = 0; mode < 2; mode++) {
        for (n = 0; n < 6000u && !bad; n++) {
            bad |= run_case(kHi[n % (sizeof kHi / sizeof kHi[0])], mode);
            cases++;
        }
    }
    if (!bad) {
        printf("skin_fast_test: ok (%u cases, EE float mode and nearest)\n", cases);
    }
    return bad;
}
#else
int main(void)
{
    puts("skin_fast_test: no SIMD kernel on this target (skipped)");
    return 0;
}
#endif
