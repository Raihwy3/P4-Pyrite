/* CPU skinning kernels of the atomic renderer (p4gl_atomic.c skin_upload), scalar and SIMD, as pure functions so a test can run both on the same data.
 *
 * The SIMD kernels do the same IEEE operations in the same order as the scalar ones, one result per lane: every product and sum is an individual rounded
 * multiply or add (the build is -ffp-contract=off, no FMA), so under any rounding mode the thread is in (the EE float mode: round toward zero, flush to zero,
 * denormals are zero, or the host's) a lane holds exactly the bits the scalar expression gives. A vertex's x, y, z are the lanes of one vector:
 *     acc.xyz += w * (((p.x * m.row0 + p.y * m.row1) + p.z * m.row2) + m.row3)     (scalar: w * (p0*m[0+c] + p1*m[4+c] + p2*m[8+c] + m[12+c]))
 * The fourth lane is a zero from the bone matrices' padding and is never stored. tests/skin_simd_test.c compares the two paths bit for bit.
 *
 * A bone matrix here is 16 floats (an RwMatrix: right, up, at, pos rows of four), the fourth column zero. */
#ifndef P4GL_SKIN_H
#define P4GL_SKIN_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if defined(__SSE2__) || defined(__aarch64__)
#define P4GL_SKIN_SIMD 1
typedef float P4SkinV4 __attribute__((vector_size(16), aligned(4), may_alias)); /* unaligned loads and stores allowed */
#else
#define P4GL_SKIN_SIMD 0
#endif

/* out = a * b for RwMatrix (row vectors: right, up, at, pos rows of 16 bytes). */
static inline void p4gl_skin_mat_mul_scalar(const float *a, const float *b, float *out)
{
    const float b00 = b[0],  b01 = b[1],  b02 = b[2];
    const float b10 = b[4],  b11 = b[5],  b12 = b[6];
    const float b20 = b[8],  b21 = b[9],  b22 = b[10];
    const float b30 = b[12], b31 = b[13], b32 = b[14];
    int r;

    for (r = 0; r < 4; r++) {
        const float a0 = a[r * 4 + 0];
        const float a1 = a[r * 4 + 1];
        const float a2 = a[r * 4 + 2];

        out[r * 4 + 0] = a0 * b00 + a1 * b10 + a2 * b20 + (r == 3 ? b30 : 0.0f);
        out[r * 4 + 1] = a0 * b01 + a1 * b11 + a2 * b21 + (r == 3 ? b31 : 0.0f);
        out[r * 4 + 2] = a0 * b02 + a1 * b12 + a2 * b22 + (r == 3 ? b32 : 0.0f);
        out[r * 4 + 3] = 0.0f;
    }
}

/* bones[i] = skinToBone[i] * nodes[i] for i < usable. */
static inline void p4gl_skin_bones_scalar(const float *skinToBone, const float *nodes, int32_t usable, float (*bones)[16])
{
    int32_t i;

    for (i = 0; i < usable; i++) {
        p4gl_skin_mat_mul_scalar(skinToBone + 16 * i, nodes + 16 * i, bones[i]);
    }
}

/* One skinned vertex pair per vertex: out + i * stride holds pos[3] at +0 and nrm[3] at +12 (P4AtomicVertex). verts and normals are 12 bytes per vertex
 * (normals may be NULL: zero), weights four floats and indices four bone bytes per vertex. A weight of 0 or a bone index >= usable is skipped; with no
 * weight at all the vertex keeps its position and normal. haveNormals 0 leaves a blended normal at zero. */
static inline void p4gl_skin_verts_scalar(uint8_t *out, size_t stride, const uint8_t *verts, const uint8_t *normals, const float *weights, const uint32_t *indices,
                                          const float (*bones)[16], int32_t usable, int32_t numVertices, int haveNormals)
{
    int32_t i;
    int32_t k;

    for (i = 0; i < numVertices; i++) {
        float p[3];
        float n[3] = {0.0f, 0.0f, 0.0f};
        float acc[3] = {0.0f, 0.0f, 0.0f};
        float nb[3] = {0.0f, 0.0f, 0.0f};
        float wsum = 0.0f;
        float w[4];

        memcpy(p, verts + (size_t)i * 12u, 12);
        if (normals != NULL) {
            memcpy(n, normals + (size_t)i * 12u, 12);
        }
        memcpy(w, weights + 4 * i, sizeof w);
        for (k = 0; k < 4; k++) {
            const uint32_t bi = (indices[i] >> (8 * k)) & 0xFFu;
            const float *m;

            if (w[k] == 0.0f || (int32_t)bi >= usable) {
                continue;
            }
            m = bones[bi];
            acc[0] += w[k] * (p[0] * m[0] + p[1] * m[4] + p[2] * m[8] + m[12]);
            acc[1] += w[k] * (p[0] * m[1] + p[1] * m[5] + p[2] * m[9] + m[13]);
            acc[2] += w[k] * (p[0] * m[2] + p[1] * m[6] + p[2] * m[10] + m[14]);
            if (haveNormals) {
                nb[0] += w[k] * (n[0] * m[0] + n[1] * m[4] + n[2] * m[8]);
                nb[1] += w[k] * (n[0] * m[1] + n[1] * m[5] + n[2] * m[9]);
                nb[2] += w[k] * (n[0] * m[2] + n[1] * m[6] + n[2] * m[10]);
            }
            wsum += w[k];
        }
        if (wsum > 0.0f) {
            acc[0] /= wsum;
            acc[1] /= wsum;
            acc[2] /= wsum;
            if (haveNormals) {
                nb[0] /= wsum;
                nb[1] /= wsum;
                nb[2] /= wsum;
            }
            memcpy(out + (size_t)i * stride, acc, 12);
            memcpy(out + (size_t)i * stride + 12, nb, 12);
        } else {
            memcpy(out + (size_t)i * stride, p, 12);
            memcpy(out + (size_t)i * stride + 12, n, 12);
        }
    }
}

/* ARM-friendly scalar path, also exercised against the reference on the host.
 * When `prepared` is non-zero, the caller has validated that the skin's weight
 * array was prepared by func_003b85e0 (low bits 2..9 hold PS2 matrix offsets),
 * so single-bone unit weights match `(bits(w0) & ~0x3FCu) == 0x3F800000u`. */
static inline __attribute__((always_inline)) void p4gl_skin_verts_aligned_impl(uint8_t *out, size_t stride, const uint8_t *verts, const uint8_t *normals, const float *weights, const uint32_t *indices,
                                          const float (*bones)[16], int32_t usable, int32_t numVertices, int haveNormals, int prepared, unsigned *rigidOut)
{
    /* The wrapper verifies these alignments. ARMv6 otherwise assembles each
     * float from four byte loads when copying through uint8_t pointers. */
    const float *vp = (const float *)__builtin_assume_aligned(verts, 4);
    const float *np = normals ? (const float *)__builtin_assume_aligned(normals, 4) : NULL;
    const float *wp = weights;
    uint8_t *op = (uint8_t *)__builtin_assume_aligned(out, 4);
    unsigned rigid = 0;
    int32_t i;

    for (i = 0; i < numVertices; i++, vp += 3, wp += 4, op += stride) {
        float * __restrict dst = (float *)__builtin_assume_aligned(op, 4);
        const float px = vp[0], py = vp[1], pz = vp[2];
        const float w0 = wp[0], w1 = wp[1], w2 = wp[2], w3 = wp[3];
        const uint32_t idx = indices[i];
        int isUnit;

        if (prepared) {
            uint32_t w0_bits;
            memcpy(&w0_bits, &w0, sizeof w0_bits);
            isUnit = (w0_bits & ~0x3FCu) == 0x3F800000u;
        } else {
            isUnit = w0 == 1.0f;
        }

        /* 1-bone unit-weight fast path (majority of vertices): exact same IEEE ops as scalar. */
        if (isUnit && w1 == 0.0f && w2 == 0.0f && w3 == 0.0f && (!haveNormals || np)) {
            const uint32_t bi = idx & 0xFFu;
            if ((int32_t)bi < usable) {
                const float *m = bones[bi];
                const float m0 = m[0], m1 = m[1], m2 = m[2];
                const float m4 = m[4], m5 = m[5], m6 = m[6];
                const float m8 = m[8], m9 = m[9], m10 = m[10];
                dst[0] = 0.0f + (px * m0 + py * m4 + pz * m8  + m[12]);
                dst[1] = 0.0f + (px * m1 + py * m5 + pz * m9  + m[13]);
                dst[2] = 0.0f + (px * m2 + py * m6 + pz * m10 + m[14]);
                if (haveNormals) {
                    if (np) {
                        const float nx = np[0], ny = np[1], nz = np[2];
                        dst[3] = 0.0f + (nx * m0 + ny * m4 + nz * m8);
                        dst[4] = 0.0f + (nx * m1 + ny * m5 + nz * m9);
                        dst[5] = 0.0f + (nx * m2 + ny * m6 + nz * m10);
                    } else {
                        dst[3] = dst[4] = dst[5] = 0.0f;
                    }
                } else {
                    dst[3] = dst[4] = dst[5] = 0.0f;
                }
                if (np) np += 3;
                if (rigidOut) rigid++;
                continue;
            }
        }

        float nx = 0.0f, ny = 0.0f, nz = 0.0f;
        if (np) {
            nx = np[0]; ny = np[1]; nz = np[2];
            np += 3;
        }
        float ax = 0.0f, ay = 0.0f, az = 0.0f;
        float bx = 0.0f, by = 0.0f, bz = 0.0f;
        float wsum = 0.0f;
        const float w[4] = {w0, w1, w2, w3};
        const int maxk = (w2 == 0.0f && w3 == 0.0f) ? 2 : 4;

        for (int k = 0; k < maxk; k++) {
            const float wk = w[k];
            const uint32_t bi = (idx >> (8 * k)) & 0xFFu;
            if (wk == 0.0f || (int32_t)bi >= usable) {
                continue;
            }
            const float *m = bones[bi];
            const float m0 = m[0], m1 = m[1], m2 = m[2];
            const float m4 = m[4], m5 = m[5], m6 = m[6];
            const float m8 = m[8], m9 = m[9], m10 = m[10];
            ax += wk * (px * m0 + py * m4 + pz * m8  + m[12]);
            ay += wk * (px * m1 + py * m5 + pz * m9  + m[13]);
            az += wk * (px * m2 + py * m6 + pz * m10 + m[14]);
            if (haveNormals) {
                bx += wk * (nx * m0 + ny * m4 + nz * m8);
                by += wk * (nx * m1 + ny * m5 + nz * m9);
                bz += wk * (nx * m2 + ny * m6 + nz * m10);
            }
            wsum += wk;
        }
        if (wsum > 0.0f) {
            if (wsum != 1.0f) {
                ax /= wsum; ay /= wsum; az /= wsum;
                if (haveNormals) {
                    bx /= wsum; by /= wsum; bz /= wsum;
                }
            }
            dst[0] = ax; dst[1] = ay; dst[2] = az;
            dst[3] = bx; dst[4] = by; dst[5] = bz;
        } else {
            dst[0] = px; dst[1] = py; dst[2] = pz;
            dst[3] = nx; dst[4] = ny; dst[5] = nz;
        }
    }
    if (rigidOut) *rigidOut = rigid;
}

/* Same arithmetic as the scalar reference; normalization by exactly one is
 * redundant. Keep the byte-copy reference for unusual, unaligned geometry. */
static inline void p4gl_skin_verts_fast(uint8_t *out, size_t stride, const uint8_t *verts, const uint8_t *normals,
    const float *weights, const uint32_t *indices, const float (*bones)[16], int32_t usable, int32_t count, int haveNormals)
{
    if (((uintptr_t)out | (uintptr_t)verts | (uintptr_t)normals | stride) & 3u) {
        p4gl_skin_verts_scalar(out, stride, verts, normals, weights, indices, bones, usable, count, haveNormals);
    } else if (haveNormals) {
        p4gl_skin_verts_aligned_impl(out, stride, verts, normals, weights, indices, bones, usable, count, 1, 0, NULL);
    } else {
        p4gl_skin_verts_aligned_impl(out, stride, verts, normals, weights, indices, bones, usable, count, 0, 0, NULL);
    }
}

static inline void p4gl_skin_verts_fast_prepared(uint8_t *out, size_t stride, const uint8_t *verts, const uint8_t *normals,
    const float *weights, const uint32_t *indices, const float (*bones)[16], int32_t usable, int32_t count, int haveNormals,
    int prepared, unsigned *rigidOut)
{
    if (rigidOut) *rigidOut = 0;
    if (((uintptr_t)out | (uintptr_t)verts | (uintptr_t)normals | stride) & 3u) {
        p4gl_skin_verts_scalar(out, stride, verts, normals, weights, indices, bones, usable, count, haveNormals);
    } else if (prepared) {
        if (haveNormals) {
            p4gl_skin_verts_aligned_impl(out, stride, verts, normals, weights, indices, bones, usable, count, 1, 1, rigidOut);
        } else {
            p4gl_skin_verts_aligned_impl(out, stride, verts, normals, weights, indices, bones, usable, count, 0, 1, rigidOut);
        }
    } else if (haveNormals) {
        p4gl_skin_verts_aligned_impl(out, stride, verts, normals, weights, indices, bones, usable, count, 1, 0, NULL);
    } else {
        p4gl_skin_verts_aligned_impl(out, stride, verts, normals, weights, indices, bones, usable, count, 0, 0, NULL);
    }
}

#if P4GL_SKIN_SIMD

static inline void p4gl_skin_bones_simd(const float *skinToBone, const float *nodes, int32_t usable, float (*bones)[16])
{
    const P4SkinV4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    int32_t i;

    for (i = 0; i < usable; i++) {
        const float *a = skinToBone + 16 * i;
        const P4SkinV4 *bp = (const P4SkinV4 *)(nodes + 16 * i);
        P4SkinV4 b0 = bp[0], b1 = bp[1], b2 = bp[2], b3 = bp[3];
        int r;

        b0[3] = 0.0f; /* the matrix's fourth column (flags words in a frame's matrix) takes no part */
        b1[3] = 0.0f;
        b2[3] = 0.0f;
        b3[3] = 0.0f;
        for (r = 0; r < 4; r++) {
            P4SkinV4 t = (P4SkinV4){a[r * 4 + 0], a[r * 4 + 0], a[r * 4 + 0], a[r * 4 + 0]} * b0;

            t = t + (P4SkinV4){a[r * 4 + 1], a[r * 4 + 1], a[r * 4 + 1], a[r * 4 + 1]} * b1;
            t = t + (P4SkinV4){a[r * 4 + 2], a[r * 4 + 2], a[r * 4 + 2], a[r * 4 + 2]} * b2;
            t = t + (r == 3 ? b3 : zero);
            t[3] = 0.0f;
            *(P4SkinV4 *)(bones[i] + r * 4) = t;
        }
    }
}

static inline void p4gl_skin_verts_simd(uint8_t *out, size_t stride, const uint8_t *verts, const uint8_t *normals, const float *weights, const uint32_t *indices,
                                        const float (*bones)[16], int32_t usable, int32_t numVertices, int haveNormals)
{
    int32_t i;
    int32_t k;

    for (i = 0; i < numVertices; i++) {
        float p[3];
        float n[3] = {0.0f, 0.0f, 0.0f};
        P4SkinV4 acc = {0.0f, 0.0f, 0.0f, 0.0f};
        P4SkinV4 nb = {0.0f, 0.0f, 0.0f, 0.0f};
        float wsum = 0.0f;
        float w[4];
        const uint32_t packed = indices[i];

        memcpy(p, verts + (size_t)i * 12u, 12);
        if (normals != NULL) {
            memcpy(n, normals + (size_t)i * 12u, 12);
        }
        memcpy(w, weights + 4 * i, sizeof w);
        for (k = 0; k < 4; k++) {
            const uint32_t bi = (packed >> (8 * k)) & 0xFFu;
            const P4SkinV4 *m;
            P4SkinV4 t;
            const float wk = w[k];

            if (wk == 0.0f || (int32_t)bi >= usable) {
                continue;
            }
            m = (const P4SkinV4 *)bones[bi];
            t = (P4SkinV4){p[0], p[0], p[0], p[0]} * m[0];
            t = t + (P4SkinV4){p[1], p[1], p[1], p[1]} * m[1];
            t = t + (P4SkinV4){p[2], p[2], p[2], p[2]} * m[2];
            t = t + m[3];
            acc = acc + (P4SkinV4){wk, wk, wk, wk} * t;
            if (haveNormals) {
                t = (P4SkinV4){n[0], n[0], n[0], n[0]} * m[0];
                t = t + (P4SkinV4){n[1], n[1], n[1], n[1]} * m[1];
                t = t + (P4SkinV4){n[2], n[2], n[2], n[2]} * m[2];
                nb = nb + (P4SkinV4){wk, wk, wk, wk} * t;
            }
            wsum += wk;
        }
        if (wsum > 0.0f) {
            const P4SkinV4 d = {wsum, wsum, wsum, wsum};

            acc = acc / d;
            memcpy(out + (size_t)i * stride, &acc, 12);
            if (haveNormals) {
                nb = nb / d;
            }
            memcpy(out + (size_t)i * stride + 12, &nb, 12);
        } else {
            memcpy(out + (size_t)i * stride, p, 12);
            memcpy(out + (size_t)i * stride + 12, n, 12);
        }
    }
}

#endif /* P4GL_SKIN_SIMD */

#endif /* P4GL_SKIN_H */
