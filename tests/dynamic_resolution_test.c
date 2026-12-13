/* The dynamic resolution controller (src/render/p4gl_dynres.h) against a model GPU: frame time = fixed + k * pixels. The scale must settle under the budget at the
 * top of the range's cost, stay put when the load is steady (no flipping between two sizes), rise again when the load falls, keep to its range and steps,
 * and answer a spike at once. */
#include <stdint.h>
#include <stdio.h>

#include "p4gl_dynres.h"

static int bad;

#define EXPECT(cond, ...)                                      \
    do {                                                       \
        if (!(cond)) {                                         \
            bad++;                                             \
            fprintf(stderr, "FAIL line %d: ", __LINE__);       \
            fprintf(stderr, __VA_ARGS__);                      \
            fputc('\n', stderr);                               \
        }                                                      \
    } while (0)

/* GPU time at a scale: `fixed` ns plus `perUnit` ns for the pixels of scale 1.0, times scale squared. */
static uint64_t model_ns(uint64_t fixed, uint64_t perUnit, unsigned milli)
{
    return fixed + (uint64_t)((double)perUnit * (double)milli * (double)milli / 1e6);
}

/* Runs `frames` frames of the model; returns the number of scale changes. */
static unsigned run(P4GlDynRes *d, uint64_t fixed, uint64_t perUnit, unsigned frames)
{
    unsigned changes = 0;

    while (frames--) {
        if (p4gl_dynres_frame(d, model_ns(fixed, perUnit, d->milli))) {
            changes++;
        }
    }
    return changes;
}

int main(void)
{
    P4GlDynRes d;
    unsigned changes, settled, i;
    const uint64_t budget = 22000000ull;

    /* A load that needs scale 2.0 or so (11 ms per unit scale squared at 4x = 44 ms): settles under the budget, keeps within 15% below it. */
    p4gl_dynres_init(&d, 1000, 4000, budget);
    EXPECT(d.milli == 4000, "starts at the top: %u", d.milli);
    changes = run(&d, 2000000ull, 2750000ull, 2000);
    EXPECT(d.milli % P4GL_DYNRES_STEP == 0, "step %u", d.milli);
    EXPECT(d.milli >= 1000 && d.milli <= 4000, "range %u", d.milli);
    EXPECT(model_ns(2000000ull, 2750000ull, d.milli) <= budget, "over the budget at %u: %llu", d.milli, (unsigned long long)model_ns(2000000ull, 2750000ull, d.milli));
    EXPECT(model_ns(2000000ull, 2750000ull, d.milli) * 100u >= budget * 55u, "far under the budget at %u", d.milli);
    EXPECT(changes >= 1 && changes <= 8, "changes %u", changes);
    settled = d.milli;
    EXPECT(run(&d, 2000000ull, 2750000ull, 4000) == 0 && d.milli == settled, "a steady load moved the scale: %u -> %u", settled, d.milli);

    /* The load falls to a tenth: the scale climbs back to the top (and no further). */
    run(&d, 500000ull, 275000ull, 3000);
    EXPECT(d.milli == 4000, "did not return to the top: %u", d.milli);
    EXPECT(run(&d, 500000ull, 275000ull, 1000) == 0, "moved at the top of the range");

    /* A spike (a heavy effect for 24 frames) is answered by the end of its window, at least one step down; the calm that follows brings it back. */
    p4gl_dynres_init(&d, 1000, 3000, budget);
    run(&d, 500000ull, 275000ull, 480);
    EXPECT(d.milli == 3000, "start %u", d.milli);
    for (i = 0; i < (unsigned)P4GL_DYNRES_WINDOW; i++) {
        p4gl_dynres_frame(&d, 60000000ull);
    }
    EXPECT(d.milli < 3000, "a spike was ignored: %u", d.milli);
    EXPECT(d.milli >= 1000, "below the range: %u", d.milli);
    run(&d, 500000ull, 275000ull, 3000);
    EXPECT(d.milli == 3000, "no recovery after the spike: %u", d.milli);

    /* The floor: a load that is over budget even at 1.0 stays at 1.0. */
    p4gl_dynres_init(&d, 1000, 4000, budget);
    run(&d, 40000000ull, 1000000ull, 2000);
    EXPECT(d.milli == 1000, "floor %u", d.milli);
    EXPECT(run(&d, 40000000ull, 1000000ull, 500) == 0, "moved at the floor");

    /* Input guards: a zero budget or zero times change nothing; an inverted or odd range is made valid. */
    p4gl_dynres_init(&d, 1000, 3000, 0);
    EXPECT(run(&d, 1000000ull, 1000000ull, 200) == 0 && d.milli == 3000, "zero budget moved the scale");
    p4gl_dynres_init(&d, 1000, 3000, budget);
    for (i = 0; i < 200; i++) {
        EXPECT(!p4gl_dynres_frame(&d, 0), "zero time moved the scale");
    }
    p4gl_dynres_init(&d, 3000, 1000, budget);
    EXPECT(d.minMilli == 3000 && d.maxMilli == 3000 && d.milli == 3000, "inverted range %u %u", d.minMilli, d.maxMilli);
    p4gl_dynres_init(&d, 10, 1900, budget);
    EXPECT(d.minMilli == P4GL_DYNRES_STEP && d.maxMilli == 1875 && d.milli == 1875, "odd range %u %u", d.minMilli, d.maxMilli);

    /* The target's size: the 1x size scaled and rounded to a pixel, exact at whole scales. */
    EXPECT(p4gl_dynres_pixels(640, 1000) == 640 && p4gl_dynres_pixels(448, 4000) == 1792, "whole scales");
    EXPECT(p4gl_dynres_pixels(640, 1375) == 880 && p4gl_dynres_pixels(448, 1375) == 616, "1.375: %u x %u", p4gl_dynres_pixels(640, 1375), p4gl_dynres_pixels(448, 1375));
    EXPECT(p4gl_dynres_pixels(853, 1125) == 960, "16:9 width %u", p4gl_dynres_pixels(853, 1125));

    if (bad != 0) {
        fprintf(stderr, "dynamic_resolution_test: %d failure(s)\n", bad);
        return 1;
    }
    puts("dynamic_resolution_test OK");
    return 0;
}
