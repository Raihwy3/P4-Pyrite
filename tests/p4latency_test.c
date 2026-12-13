/* The latency trace (src/platform/diag/p4latency.c): histograms, the blank grid, the stage bookkeeping with exact synthetic times, the two threads' ring over
 * a wrap, the render-thread-less path, the inferred and the reported blank, the CSV, and that an off trace records nothing. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/platform/diag/p4latency.h"

static int failures;

#define CHECK(c)                                                         \
    do {                                                                 \
        if (!(c)) {                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
            failures++;                                                  \
        }                                                                \
    } while (0)

#define MS 1000000ull
#define PERIOD (16666667ull) /* 60 Hz */

static int near_ms(uint64_t ns, double ms)
{
    const double got = (double)ns / 1e6;

    return got > ms - 0.3 && got < ms + 0.3; /* histogram bins are 0.25 ms */
}

static double mean_ms(const P4LatHist *h)
{
    return h->n != 0 ? (double)h->sum_ns / (double)h->n / 1e6 : -1.0;
}

/* a display whose blanks are at multiples of PERIOD, the way the platform sources report the one after the swap's return */
static uint64_t grid_blank(uint64_t ret, uint64_t frame_id, void *user)
{
    (void)frame_id;
    (void)user;
    return p4lat_grid_after(0, PERIOD, ret + 250000ull);
}

static uint64_t unknown_blank(uint64_t ret, uint64_t frame_id, void *user)
{
    (void)ret;
    (void)frame_id;
    (void)user;
    return 0;
}

static void test_hist(void)
{
    P4LatHist h;
    unsigned i;

    memset(&h, 0, sizeof h);
    CHECK(p4lat_hist_percentile_ns(&h, 50) == 0);
    for (i = 1; i <= 100; i++) {
        p4lat_hist_add(&h, (uint64_t)i * MS);
    }
    CHECK(h.n == 100 && h.max_ns == 100 * MS);
    CHECK(near_ms(p4lat_hist_percentile_ns(&h, 50), 50.0));
    CHECK(near_ms(p4lat_hist_percentile_ns(&h, 95), 95.0));
    CHECK(mean_ms(&h) > 50.4 && mean_ms(&h) < 50.6);
    p4lat_hist_add(&h, 5000 * MS); /* beyond the last bin: counted in it, max kept */
    CHECK(h.max_ns == 5000 * MS && h.bin[P4LAT_BINS - 1] >= 1);
}

static void test_grid(void)
{
    CHECK(p4lat_grid_after(1000, 0, 5) == 5);
    CHECK(p4lat_grid_after(1000, 100, 1000) == 1000);
    CHECK(p4lat_grid_after(1000, 100, 1001) == 1100);
    CHECK(p4lat_grid_after(1000, 100, 1100) == 1100);
    CHECK(p4lat_grid_after(1000, 100, 1199) == 1200);
    CHECK(p4lat_grid_after(1000, 100, 999) == 1000);
    CHECK(p4lat_grid_after(1000, 100, 901) == 1000);
    CHECK(p4lat_grid_after(1000, 100, 900) == 900);
    CHECK(p4lat_grid_after(1000, 100, 10) == 100);
}

/* One update every two ticks: pad read 3 ms after an events pump, handoff 5 ms later, the render thread starts at once and calls the swap 2 ms after the handoff */
static void run_frames(unsigned n, unsigned first, int pad)
{
    unsigned i;

    for (i = 0; i < n; i++) {
        const uint64_t t = 1000 * MS + (uint64_t)(first + i) * 2 * PERIOD;

        if (pad) {
            p4lat_pad_read(t, t - 3 * MS, 1);
            p4lat_pad_read(t + 1 * MS, t, 0); /* a second read in the update: first and last differ */
        }
        p4lat_handoff(t + 6 * MS);
        p4lat_rt_begin(t + 6 * MS + 100000);
        p4lat_pre_swap();
        {
            const uint64_t call = t + 8 * MS;
            const uint64_t blank = p4lat_grid_after(0, PERIOD, call);
            p4lat_rt_swap(call, blank + 100000); /* a blocking swap returns just after the blank */
        }
        p4lat_rt_end(t + 8 * MS + 300000);
    }
}

static void test_two_threads(const char *csv)
{
    const P4LatStats *s;
    unsigned i;

    p4lat_test_start(csv);
    p4lat_use_blank_source(grid_blank, NULL);
    CHECK(p4lat_enabled());
    p4lat_rt_start();
    run_frames(300, 0, 1); /* wraps the 256-slot ring */
    s = p4lat_total();
    CHECK(s->frames == 297); /* the last three wait for the platform's late timestamps */
    CHECK(s->vblank_real == s->frames);
    CHECK(s->reads == 600);
    CHECK(near_ms(p4lat_hist_percentile_ns(&s->first_to_handoff, 50), 6.0));
    CHECK(near_ms(p4lat_hist_percentile_ns(&s->pad_to_handoff, 50), 5.0));
    CHECK(near_ms(p4lat_hist_percentile_ns(&s->handoff_to_swap, 50), 2.0));
    CHECK(s->swap_block.n == s->frames);
    /* the frames' blank is the one after the return: the return is 0.1 ms after a blank, so the next one is a period later */
    CHECK(mean_ms(&s->swap_to_blank) > 16.4 && mean_ms(&s->swap_to_blank) < 16.6);
    CHECK(s->swap_instant == 0);
    CHECK(s->state_age.n == 600);
    CHECK(s->throttled == 300); /* the second read of each update did not pump */
    {
        char line[1200];
        CHECK(p4lat_format(line, sizeof line, 1, 0) > 0);
        CHECK(strstr(line, "from the platform") != NULL && strstr(line, "pad->blank") != NULL);
        CHECK(p4lat_format(line, sizeof line, 0, 1) > 0);
        CHECK(p4lat_format(line, sizeof line, 0, 0) == 0); /* the window was cleared by the reset */
    }
    /* frames after a restart of the render thread count from the handoffs again */
    p4lat_rt_start();
    run_frames(12, 400, 0);
    CHECK(p4lat_total()->frames == 297 + 9);
    (void)i;
    p4lat_test_stop();
}

static void test_inferred(void)
{
    const P4LatStats *s;

    p4lat_test_start(NULL);
    p4lat_use_blank_source(unknown_blank, NULL);
    p4lat_rt_start();
    run_frames(10, 0, 1);
    s = p4lat_total();
    CHECK(s->frames == 7 && s->vblank_real == 0);
    CHECK(s->swap_to_blank.max_ns == 0); /* the swap's return stands in for the blank */
    {
        char line[1200];
        CHECK(p4lat_format(line, sizeof line, 1, 0) > 0 && strstr(line, "inferred") != NULL);
    }
    p4lat_test_stop();
}

static void test_inline(void)
{
    const P4LatStats *s;
    unsigned i;

    p4lat_test_start(NULL);
    p4lat_use_blank_source(grid_blank, NULL);
    for (i = 0; i < 20; i++) {
        const uint64_t t = 500 * MS + (uint64_t)i * 2 * PERIOD;

        p4lat_pad_read(t, t - 1 * MS, 1);
        p4lat_inline_swap(t + 4 * MS, t + 4 * MS, t + 4 * MS + 200000); /* a swap that returned at once: a deeper queue */
    }
    s = p4lat_total();
    CHECK(s->frames == 17);
    CHECK(s->swap_instant == 17);
    CHECK(near_ms(p4lat_hist_percentile_ns(&s->pad_to_handoff, 50), 4.0));
    p4lat_test_stop();
}

static void test_throttle_and_off(void)
{
    const P4LatStats *s;

    p4lat_test_start(NULL);
    p4lat_pad_read(10 * MS, 9 * MS, 0);  /* the events were pumped 1 ms ago: the throttle served this read */
    p4lat_pad_read(20 * MS, 20 * MS, 1); /* this read pumped */
    p4lat_pad_read(30 * MS, 0, 1);       /* no pump time known */
    s = p4lat_total();
    CHECK(s->reads == 3 && s->throttled == 1 && s->state_age.n == 2);
    p4lat_test_stop();
    CHECK(!p4lat_enabled()); /* the test left the trace off and the environment names none */
    p4lat_pad_read(1, 0, 0);
    p4lat_handoff(2);
    p4lat_rt_begin(3);
    p4lat_rt_swap(4, 5);
    p4lat_rt_end(6);
    CHECK(p4lat_total()->reads == 0 && p4lat_total()->frames == 0);
}

int main(int argc, char **argv)
{
    test_hist();
    test_grid();
    test_two_threads(argc > 1 ? argv[1] : NULL);
    test_inferred();
    test_inline();
    test_throttle_and_off();
    if (argc > 1) {
        FILE *f = fopen(argv[1], "r");
        char line[400];
        unsigned rows = 0;

        CHECK(f != NULL);
        if (f != NULL) {
            CHECK(fgets(line, sizeof line, f) != NULL && strncmp(line, "seq,pad_first_ns", 16) == 0);
            while (fgets(line, sizeof line, f) != NULL) {
                rows++;
            }
            fclose(f);
        }
        CHECK(rows == 306);
    }
    if (failures == 0) {
        printf("p4latency_test: ok\n");
    }
    return failures != 0;
}
