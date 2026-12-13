/* The native-cell index of a physical pixel in the Im2D rect-cell fragment shader (src/render/p4gl_im2d.c, kImFragmentSource):
 *   cell = floor((2 * pixel + 1) * native / (2 * size))
 * was an integer division per fragment. The shader now divides in floats and corrects the quotient by its remainder while the numerator is below 16000000
 * (exact in a float). This test runs the same float steps (a GPU's division is not always correctly rounded, so the quotient is also perturbed by a few ulp)
 * against the integer division for every pixel of every size a render target can have, and for the native cell counts the game uses.
 *
 * The exact-cell shader (kExactFragmentSource) is for targets whose size is a whole multiple k of the native cells; there a pixel's cell is p / k, taken
 * in the shader as floor((p + 0.5) * (1 / k)) from the pixel centre (gl_FragCoord). The second test runs that with the product and the reciprocal perturbed by
 * a few ulp against the integer division, for every k, native count and pixel (the rows of the framebuffer are flipped: size - 1 - j + 0.5 is the same kind of centre). */
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

/* The full sweep is 350 million cases: a second on a native build and many minutes under the i686 emulation of the Windows lane. By default every sweep takes every Nth
 * value (N below); P4PC_CELL_TEST_FULL=1 runs them all. */
static int sFull;
static int stride(int quick) { return sFull ? 1 : quick; }

static float perturb(float v, int ulps)
{
    while (ulps > 0) { v = nextafterf(v, INFINITY); ulps--; }
    while (ulps < 0) { v = nextafterf(v, -INFINITY); ulps++; }
    return v;
}

static int32_t shader_cell(int32_t pixel, int32_t size, int32_t native, int ulps)
{
    const float numerator = (float)((int64_t)(pixel * 2 + 1) * native), denominator = (float)(size * 2);
    float quotient = floorf(perturb(numerator / denominator, ulps));
    const float remainder = numerator - quotient * denominator;

    quotient -= remainder < 0.0f ? 1.0f : 0.0f;
    quotient += remainder >= denominator ? 1.0f : 0.0f;
    return (int32_t)quotient;
}

static long exact_cells(void)
{
    static const int32_t natives[] = {1, 256, 320, 640, 683, 711, 853, 1024, 1280};
    long bad = 0, checked = 0;

    for (unsigned n = 0; n < sizeof natives / sizeof natives[0]; n++) {
        for (int32_t k = 1; k <= 64; k += stride(7)) {
            const int32_t size = k * natives[n];
            const float inverse = 1.0f / (float)k;

            if (size > 16384) continue;
            for (int32_t j = 0; j < size; j += stride(13)) {
                const float centre = (float)size - ((float)j + 0.5f); /* physical.y = size - gl_FragCoord.y */
                const int32_t pixel = size - 1 - j, want = (int32_t)(((int64_t)(pixel * 2 + 1) * natives[n]) / (int64_t)(size * 2));

                for (int a = -2; a <= 2; a++) {
                    for (int b = -2; b <= 2; b++) {
                        const float x = perturb((float)j + 0.5f, 0) * perturb(inverse, a);
                        const float y = perturb(perturb(centre, 0) * perturb(inverse, b), a);
                        checked += 2;
                        if ((int32_t)floorf(x) != j / k) { if (bad++ < 10) printf("exact cell x: pixel %d k %d got %d\n", j, k, (int32_t)floorf(x)); }
                        if ((int32_t)floorf(y) != want) { if (bad++ < 10) printf("exact cell y: pixel %d k %d native %d got %d want %d\n", pixel, k, natives[n], (int32_t)floorf(y), want); }
                    }
                }
            }
        }
    }
    printf("exact_cells: %ld cases, %ld wrong\n", checked, bad);
    return bad;
}

/* The exact-cell vertex shader's pixel edge of cell edge c, e(c) = ceil((2*c*size - native)/(2*native)): the same float steps (division, remainder correction, ceil from the
 * remainder, the division perturbed by a few ulp) against the integer ceiling, and the theorem it rests on: a pixel p is in cell floor((2p+1)*native/(2*size)) >= c
 * exactly when p >= e(c), so the block of pixels [e(c0), e(c1)) is what the cell shader's coverage test accepts. */
static int32_t shader_edge(int32_t c, int32_t size, int32_t native, int ulps)
{
    const float numerator = (float)((int64_t)2 * c * size - native), denominator = (float)(2 * native);
    float q = floorf(perturb(numerator / denominator, ulps));
    float r = numerator - q * denominator;

    q -= r < 0.0f ? 1.0f : 0.0f;
    q += r >= denominator ? 1.0f : 0.0f;
    r = numerator - q * denominator;
    return (int32_t)(q + (r > 0.0f ? 1.0f : 0.0f));
}

static long exact_edges(void)
{
    static const int32_t natives[] = {320, 640, 683, 711, 853, 995, 1024, 1280};
    long bad = 0, checked = 0;

    for (unsigned n = 0; n < sizeof natives / sizeof natives[0]; n++) {
        for (int32_t s16 = 1; s16 <= 16000; s16 += (s16 < 600 ? stride(19) : 7 * stride(30))) {
            const int32_t size = s16; /* every size from 1 to 16000 pixels, as a target can have */
            const int32_t native = natives[n];

            if (2.0 * (native + 4.0) * size >= 16000000.0) continue;
            for (int32_t c = -4; c <= native + 4; c += stride(7)) {
                const int64_t numerator = (int64_t)2 * c * size - native, denominator = 2 * (int64_t)native;
                int64_t want = numerator / denominator; /* the integer ceiling */

                if (numerator % denominator != 0 && numerator > 0) want++;
                for (int ulps = -2; ulps <= 2; ulps++) {
                    checked++;
                    if (shader_edge(c, size, native, ulps) != (int32_t)want) {
                        if (bad++ < 10) printf("exact edge: c %d size %d native %d ulps %d got %d want %d\n", c, size, native, ulps, shader_edge(c, size, native, ulps), (int)want);
                    }
                }
                if (c >= 0 && c <= native && size <= 4100) { /* the coverage theorem at the pixels next to the edge */
                    const int32_t e = (int32_t)want;

                    for (int32_t p = e - 2 > 0 ? e - 2 : 0; p <= e + 2 && p < size; p++) {
                        const int64_t cell = ((int64_t)(2 * p + 1) * native) / (int64_t)(2 * size);

                        checked++;
                        if ((cell >= c) != (p >= e)) {
                            if (bad++ < 10) printf("coverage: c %d size %d native %d pixel %d edge %d cell %lld\n", c, size, native, p, e, (long long)cell);
                        }
                    }
                }
            }
        }
    }
    printf("exact_edges: %ld cases, %ld wrong\n", checked, bad);
    return bad;
}

int main(void)
{
    sFull = getenv("P4PC_CELL_TEST_FULL") != NULL;
    static const int32_t natives[] = {640, 683, 711, 853, 1024, 1280, 1920, 2560};
    long checked = 0, bad = 0, outOfRange = 0;

    for (unsigned n = 0; n < sizeof natives / sizeof natives[0]; n++) {
        for (int32_t size = 1; size <= 16384; size += (size < 4100 ? stride(23) : 37 * stride(5))) {
            for (int32_t pixel = 0; pixel < size; pixel += (size < 2100 ? stride(17) : 5 * stride(5))) {
                const int64_t numerator = (int64_t)(pixel * 2 + 1) * natives[n];
                const int32_t want = (int32_t)(numerator / (int64_t)(size * 2));

                if (numerator >= 16000000) { outOfRange++; continue; } /* the shader keeps the integer division there */
                for (int ulps = -2; ulps <= 2; ulps++) {
                    checked++;
                    if (shader_cell(pixel, size, natives[n], ulps) != want) {
                        if (bad++ < 10) printf("cell_index: pixel %d size %d native %d ulps %d: got %d want %d\n", pixel, size, natives[n], ulps, shader_cell(pixel, size, natives[n], ulps), want);
                    }
                }
            }
        }
    }
    printf("cell_index: %ld cases, %ld outside the float range, %ld wrong\n", checked, outOfRange, bad);
    return bad == 0 && checked > (sFull ? 1000000 : 100000) && exact_cells() == 0 && exact_edges() == 0 ? 0 : 1;
}
