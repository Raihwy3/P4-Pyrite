/* Cross-target check of the retail libm cores (src/platform/ee_libm.c, compiled through tools/ee_float_cc.py like in the game) in the EE float mode:
 * sinf, cosf, tanf, atanf, atan2f, floorf and sqrtf over a fixed input sweep, folded into one FNV-1a hash per function. The hashes are the same on
 * Linux i386 and 32-bit Windows (and the same as the retail interpreter's, tools/mipsdiff): a build or a float state that differs on one target (the
 * x87 control word a driver changed, a fused multiply-add, a host libm call in the middle) changes a hash. The expected values are recorded from the Linux
 * build; P4PC_LIBM_PRINT=1 prints the hashes to record them again. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "p4pc/eefloat.h"
#include "p4pc/hostmath.h"
#include "ee_add_inline_fn.h"
#include "ee_libm_expect.h"

float func_0044b7b0(float x);           /* sinf */
float func_0044b610(float x);           /* cosf */
float func_0044b868(float x);           /* tanf */
float func_0044b340(float x);           /* atanf (retail 0x0044b340, named by its place in newlib's libm; the address is what is fixed) */
float func_004494b8(float y, float x);  /* atan2f (retail 0x004494b8, likewise) */
float func_0044b6d8(float x);           /* floorf */
float func_0044a4d0(float x);           /* __ieee754_sqrtf */
float func_00449680(float x);           /* __ieee754_logf */
float func_00449938(float x, float y);  /* __ieee754_powf */

static uint32_t bits(float f)
{
    uint32_t u;

    memcpy(&u, &f, sizeof u);
    return u;
}

static float from_bits(uint32_t u)
{
    float f;

    memcpy(&f, &u, sizeof f);
    return f;
}

static uint32_t fold(uint32_t h, uint32_t v)
{
    int i;

    for (i = 0; i < 4; i++) {
        h = (h ^ ((v >> (8 * i)) & 255u)) * 16777619u;
    }
    return h;
}

/* Inputs: a linear sweep over [-20, 20], the angles the game feeds (multiples of pi/20), and a fixed pseudo-random spread of float patterns. */
#define SWEEP 4001
#define SPREAD 4000

static float input(int k)
{
    static uint32_t s = 12345u;

    if (k < SWEEP) {
        return (float)(k - SWEEP / 2) * 0.01f;
    }
    if (k < 2 * SWEEP) {
        return (float)(k - SWEEP) * 0.15707964f;
    }
    s = s * 1664525u + 1013904223u;
    {
        const float f = from_bits(0x30000000u + (s >> 3) % 0x1C000000u);

        return (s & 1u) ? -f : f;
    }
}

struct row {
    const char *name;
    uint32_t expect;
};

/* These early exits used to dereference 0x755ca4/0x755d64 instead of the
 * identical words already in the native coefficient bank. Run without a
 * guest image: both NaN payloads, including their signs, must survive intact.
 * The other cases exercise the unchanged normal arithmetic paths. */
static int check_native_coefficients(void)
{
    static const struct {
        uint32_t input, expect;
    } logs[] = {
        {0x00000000u, 0xffffffffu},
        {0x80000000u, 0xffffffffu},
        {0x00000001u, 0xffffffffu},
        {0x3f800000u, 0x00000000u},
        {0x40000000u, 0x3f317217u},
    };
    static const struct {
        float x, y;
        uint32_t expect;
    } powers[] = {
        {0.5f, -1.0e20f, 0x7fffffffu},
        {2.0f, 1.0e20f, 0x7fffffffu},
        {2.0f, 3.0f, 0x41000000u},
        {2.0f, -3.0f, 0x3e000000u},
        {1.0f, 3.0f, 0x3f800000u},
    };
    unsigned i;
    int bad = 0;
    for (i = 0; i < sizeof logs / sizeof logs[0]; ++i) {
        const uint32_t actual = bits(func_00449680(from_bits(logs[i].input)));
        if (actual != logs[i].expect) {
            printf("ee_libm_test: logf(%08x)=%08x expected %08x\n",
                   logs[i].input, actual, logs[i].expect);
            bad = 1;
        }
    }
    for (i = 0; i < sizeof powers / sizeof powers[0]; ++i) {
        const uint32_t actual = bits(func_00449938(powers[i].x, powers[i].y));
        if (actual != powers[i].expect) {
            printf("ee_libm_test: powf(%g,%g)=%08x expected %08x\n",
                   powers[i].x, powers[i].y, actual, powers[i].expect);
            bad = 1;
        }
    }
    return bad;
}

/* The add and subtract the game runs (tests/ee_add_inline_fn.c through the launcher: the inline host adder, tools/ee_float_cc.py mode addhw) against the integer
 * guard-bit adder p4pc_ee_add_bits, bit for bit: every exponent pair with mantissa patterns that exercise the dropped bits and all four sign combinations, then
 * random patterns of six kinds (any bits, the range games use, around denormals, around overflow, the edge values, sparse mantissas) and near-cancelling pairs. */
float p4t_ee_add(float a, float b);
float p4t_ee_sub(float a, float b);
float p4t_ee_chain(float a, float b, float c);

static uint64_t add_rng = 0x9E3779B97F4A7C15ull;
static unsigned long add_checked, add_failed;

static uint32_t add_next(void)
{
    add_rng ^= add_rng << 13;
    add_rng ^= add_rng >> 7;
    add_rng ^= add_rng << 17;
    return (uint32_t)(add_rng >> 16);
}

static uint32_t add_operand(int kind)
{
    static const uint32_t edge[] = {0x00000000u, 0x80000000u, 0x00000001u, 0x007FFFFFu, 0x00800000u, 0x80800000u, 0x3F800000u, 0xBF800000u, 0x40000000u,
                                    0x7F7FFFFFu, 0xFF7FFFFFu, 0x7F800000u, 0x7FFFFFFFu, 0xFFFFFFFFu, 0x7E800000u, 0x01000000u, 0x7F000000u, 0x3F7FFFFFu};
    const uint32_t r = add_next();

    switch (kind) {
    case 0:
        return r;
    case 1:
        return (r & 0x807FFFFFu) | ((100u + add_next() % 56u) << 23);
    case 2:
        return (r & 0x807FFFFFu) | ((add_next() % 5u) << 23);
    case 3:
        return (r & 0x807FFFFFu) | ((250u + add_next() % 6u) << 23);
    case 4:
        return edge[r % (sizeof edge / sizeof edge[0])];
    default: {
        const uint32_t m = (r & 1u) ? 0u : (add_next() & add_next() & 0x7FFFFFu);

        return (r & 0x80000000u) | ((add_next() % 256u) << 23) | m;
    }
    }
}

static void add_check(uint32_t a, uint32_t b)
{
    const uint32_t wa = p4pc_ee_add_bits(a, b);
    const uint32_t ws = p4pc_ee_sub_bits(a, b);
    const uint32_t ga = bits(p4t_ee_add(from_bits(a), from_bits(b)));
    const uint32_t gs = bits(p4t_ee_sub(from_bits(a), from_bits(b)));

    add_checked += 2;
    if (ga != wa || gs != ws) {
        if (add_failed < 12) {
            printf("ee_libm_test: add(%08x, %08x) = %08x expected %08x; sub = %08x expected %08x\n", (unsigned)a, (unsigned)b, (unsigned)ga, (unsigned)wa,
                   (unsigned)gs, (unsigned)ws);
        }
        add_failed++;
    }
}

/* The table of the inlined adder (src/platform/ee_float.c) against its definition: for d = the first operand's exponent field minus the second's, the first
 * operand's mask is at d + 255 and the second's at 511 + d + 255; an operand whose exponent is s + 1 or more below the other's (s >= 1) keeps the bits from s up, from
 * s = 24 nothing, and any other operand all its bits. */
extern const uint32_t p4pc_ee_addmask[1022];

static uint32_t addmask_of(int own_minus_other)
{
    const int s = -own_minus_other - 1;

    return own_minus_other >= -1 ? 0xFFFFFFFFu : (s >= 24 ? 0u : 0xFFFFFFFFu << s);
}

static int test_addmask(void)
{
    int d, bad = 0;

    for (d = -255; d <= 255; d++) {
        if (p4pc_ee_addmask[d + 255] != addmask_of(d) || p4pc_ee_addmask[511 + d + 255] != addmask_of(-d)) {
            printf("ee_libm_test: p4pc_ee_addmask for d = %d is %08x/%08x, expected %08x/%08x\n", d, (unsigned)p4pc_ee_addmask[d + 255],
                   (unsigned)p4pc_ee_addmask[511 + d + 255], (unsigned)addmask_of(d), (unsigned)addmask_of(-d));
            bad = 1;
        }
    }
    return bad;
}

static int test_inline_add(void)
{
    static const uint32_t mant[] = {0u, 1u, 2u, 0x7FFFFFu, 0x7FFFFEu, 0x400000u, 0x3FFFFFu, 0x155555u, 0x2AAAAAu, 0x000100u, 0x7FF000u};
    unsigned ea, eb, ma, mb, i;
    int kind, kb;

    for (ea = 0; ea < 256; ea++) {
        for (eb = 0; eb < 256; eb++) {
            for (ma = 0; ma < sizeof mant / sizeof mant[0]; ma++) {
                for (mb = 0; mb < sizeof mant / sizeof mant[0]; mb++) {
                    const uint32_t a = (ea << 23) | mant[ma];
                    const uint32_t b = (eb << 23) | mant[mb];

                    add_check(a, b);
                    add_check(a | 0x80000000u, b);
                    add_check(a, b | 0x80000000u);
                    add_check(a | 0x80000000u, b | 0x80000000u);
                }
            }
        }
    }
    for (kind = 0; kind < 6; kind++) {
        for (kb = 0; kb < 6; kb++) {
            for (i = 0; i < 1500000u; i++) {
                const uint32_t a = add_operand(kind);
                const uint32_t b = add_operand(kb);

                add_check(a, b);
                add_check(a, a ^ (add_next() & 0x807FFFFFu & (0u - (add_next() & 1u))));   /* nearly equal magnitudes: cancellation */
            }
        }
    }
    for (i = 0; i < 3000000u; i++) {
        const uint32_t a = add_operand((int)(add_next() % 6u));
        const uint32_t b = add_operand((int)(add_next() % 6u));
        const uint32_t c = add_operand((int)(add_next() % 6u));
        const uint32_t want = p4pc_ee_sub_bits(p4pc_ee_add_bits(a, b), c);

        add_checked++;
        if (bits(p4t_ee_chain(from_bits(a), from_bits(b), from_bits(c))) != want) {
            if (add_failed < 12) {
                printf("ee_libm_test: (a+b)-c of %08x %08x %08x differs from %08x\n", (unsigned)a, (unsigned)b, (unsigned)c, (unsigned)want);
            }
            add_failed++;
        }
    }
    /* one constant operand: the launcher's c1 / c2 adders */
    for (kind = 0; kind < 6; kind++) {
        unsigned c;

        for (c = 0; c < p4t_ee_const_count; c++) {
            const uint32_t kb = bits(p4t_ee_consts[c].k);

            for (i = 0; i < 400000u; i++) {
                const uint32_t a = add_operand(kind);
                const uint32_t got[4] = {bits(p4t_ee_consts[c].ak(from_bits(a))), bits(p4t_ee_consts[c].ka(from_bits(a))), bits(p4t_ee_consts[c].sak(from_bits(a))),
                                         bits(p4t_ee_consts[c].ska(from_bits(a)))};
                const uint32_t want[4] = {p4pc_ee_add_bits(a, kb), p4pc_ee_add_bits(kb, a), p4pc_ee_sub_bits(a, kb), p4pc_ee_sub_bits(kb, a)};
                int w;

                for (w = 0; w < 4; w++) {
                    add_checked++;
                    if (got[w] != want[w]) {
                        if (add_failed < 12) {
                            printf("ee_libm_test: constant %08x form %d with %08x = %08x, expected %08x\n", (unsigned)kb, w, (unsigned)a, (unsigned)got[w], (unsigned)want[w]);
                        }
                        add_failed++;
                    }
                }
            }
        }
    }
    printf("ee_libm_test: inline add/sub %lu results, %lu differ\n", add_checked, add_failed);
    return add_failed != 0;
}

int main(void)
{
    static struct row rows[] = {
        {"sinf", 0}, {"cosf", 0}, {"tanf", 0}, {"atanf", 0}, {"atan2f", 0}, {"floorf", 0}, {"sqrtf", 0},
    };
    uint32_t h[7];
    int i, k, bad = 0;
    const int print = getenv("P4PC_LIBM_PRINT") != NULL;
    const float halfpi = 1.57079637f;

    if (!p4pc_fpu_ee_mode()) {
        fprintf(stderr, "ee_libm_test: no EE float mode on this target\n");
        return 77;
    }
    bad |= check_native_coefficients();
    bad |= test_addmask();
    bad |= test_inline_add();
    for (i = 0; i < 7; i++) {
        h[i] = 2166136261u;
    }
    for (k = 0; k < 2 * SWEEP + SPREAD; k++) {
        const float x = input(k);
        const float y = input((k * 7 + 3) % (2 * SWEEP + SPREAD));

        h[0] = fold(h[0], bits(func_0044b7b0(x)));
        h[1] = fold(h[1], bits(func_0044b610(x)));
        h[2] = fold(h[2], bits(func_0044b868(x)));
        h[3] = fold(h[3], bits(func_0044b340(x)));
        h[4] = fold(h[4], bits(func_004494b8(y, x)));
        h[5] = fold(h[5], bits(func_0044b6d8(x)));
        h[6] = fold(h[6], bits(func_0044a4d0(x < 0 ? -x : x)));
    }
    /* the case that diverged first: the field panel's sinf(pi/2 * n / 10) at n = 10 */
    printf("ee_libm_test: sinf(pi/2)=%08x cosf(pi/2)=%08x\n", bits(func_0044b7b0((halfpi * 10.0f) / 10.0f)), bits(func_0044b610(halfpi)));
    for (i = 0; i < 7; i++) {
        printf("ee_libm_test: %s %08x\n", rows[i].name, h[i]);
    }
    if (print) {
        return bad;
    }
    {
        static const uint32_t expect[7] = {EXPECT_HASHES};

        for (i = 0; i < 7; i++) {
            if (h[i] != expect[i]) {
                printf("ee_libm_test: %s differs from the recorded %08x\n", rows[i].name, expect[i]);
                bad = 1;
            }
        }
    }
    return bad;
}
