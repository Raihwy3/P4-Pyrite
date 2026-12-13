/* SPDX-License-Identifier: LicenseRef-reconstructed */
/* The delta-time clock (src/platform/dt_core.c, include/p4pc/dt.h): whole ticks come out of display-rate updates exactly, a rate never drifts against the
 * 30 Hz tick, a long gap is never a step larger than the pinned one, and the deadline grid is fixed. Pure integer arithmetic: no host clock is read. */
#include "p4pc/dt.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond, ...)                                    \
    do {                                                    \
        if (!(cond)) {                                      \
            fprintf(stderr, "dt_test: FAIL %s:%d: ", __FILE__, __LINE__); \
            fprintf(stderr, __VA_ARGS__);                   \
            fputc('\n', stderr);                            \
            failures++;                                     \
        }                                                   \
    } while (0)

static void test_rate_settings(void)
{
    CHECK(p4dt_parse_rate("60", 30) == 60, "60");
    CHECK(p4dt_parse_rate("144", 30) == 144, "144");
    CHECK(p4dt_parse_rate("240", 30) == 144, "clamped high: %u", p4dt_parse_rate("240", 30));
    CHECK(p4dt_parse_rate("10", 60) == 30, "clamped low: %u", p4dt_parse_rate("10", 60));
    CHECK(p4dt_parse_rate("30", 60) == 30, "30");
    CHECK(p4dt_parse_rate("", 60) == 60, "empty gives the fallback");
    CHECK(p4dt_parse_rate(NULL, 45) == 45, "NULL gives the fallback");
    CHECK(p4dt_parse_rate("fast", 60) == 60, "garbage gives the fallback");
    CHECK(p4dt_parse_rate("0", 60) == 60, "zero gives the fallback");
    CHECK(p4dt_clamp_rate(-5) == 30 && p4dt_clamp_rate(1000000) == 144, "clamp");
}

/* Updates at `rate` on the exact nominal times: the ticks and the sum of dt over a tick. */
static void run_rate(uint32_t rate, uint64_t seconds)
{
    P4DtClock c;
    uint64_t n, ticks = 0, sub = 0;
    double dtsum = 0.0;
    float dt;
    int32_t t;

    p4dtc_reset(&c, rate);
    for (n = 1; n <= seconds * rate; n++) {
        p4dtc_begin(&c, 1000000000ull * 3u + p4dtc_nominal(rate, n), &dt, &t);
        CHECK(t == 0 || t == 1, "ticks is 0 or 1: %d", (int)t);
        CHECK(dt > 0.0f && dt <= 1.0f, "dt in (0, 1]: %g", (double)dt);
        ticks += (uint64_t)t;
        sub += t == 0;
        dtsum += (double)dt;
    }
    /* No drift: exactly 30 ticks a second (the first update counts one nominal period, the rest are exact). */
    CHECK(ticks == seconds * 30u, "rate %u: %llu ticks over %llu s", (unsigned)rate, (unsigned long long)ticks, (unsigned long long)seconds);
    CHECK(fabs(dtsum - (double)ticks) < 1e-3 * (double)ticks + 1e-6, "rate %u: dt sums to %.6f for %llu ticks", (unsigned)rate, dtsum, (unsigned long long)ticks);
    if (rate == 30)
        CHECK(sub == 0, "30 has no sub-tick update");
    else
        CHECK(sub == seconds * (uint64_t)rate - ticks, "sub-tick updates %llu", (unsigned long long)sub);
}

static void test_rates(void)
{
    run_rate(30, 10);
    run_rate(60, 10);
    run_rate(90, 10);
    run_rate(120, 10);
    run_rate(144, 10);
    run_rate(31, 10);
    run_rate(75, 10);
    /* An hour of 144 (no cumulative rounding error): the tick count is exact. */
    run_rate(144, 3600);
}

/* At 60 the pattern is sub, tick, sub, tick, and dt is exactly 0.5; at 30 every update is a tick and dt is exactly 1.0f: the pinned values. */
static void test_exact_values(void)
{
    P4DtClock c;
    float dt;
    int32_t t;
    uint64_t n;

    p4dtc_reset(&c, 60);
    for (n = 1; n <= 8; n++) {
        p4dtc_begin(&c, 3000000000ull + p4dtc_nominal(60, n), &dt, &t);
        CHECK(dt == 0.5f, "60: dt %.9g", (double)dt);
        CHECK(t == (int32_t)(n % 2 == 0), "60: update %llu ticks %d", (unsigned long long)n, (int)t);
    }
    p4dtc_reset(&c, 30);
    for (n = 1; n <= 8; n++) {
        p4dtc_begin(&c, 3000000000ull + p4dtc_nominal(30, n), &dt, &t);
        CHECK(dt == 1.0f && t == 1, "30: dt %.9g ticks %d", (double)dt, (int)t);
    }
    p4dtc_reset(&c, 120);
    for (n = 1; n <= 8; n++) {
        p4dtc_begin(&c, 3000000000ull + p4dtc_nominal(120, n), &dt, &t);
        CHECK(dt == 0.25f, "120: dt %.9g", (double)dt);
        CHECK(t == (int32_t)(n % 4 == 0), "120: update %llu ticks %d", (unsigned long long)n, (int)t);
    }
}

/* A hitch, a load, a slow frame: never a step larger than a tick, and one tick (the game runs slow, as the PS2 does). */
static void test_gaps(void)
{
    P4DtClock c;
    float dt;
    int32_t t;
    uint64_t now = 3000000000ull;

    p4dtc_reset(&c, 60);
    p4dtc_begin(&c, now, &dt, &t); /* the first update: one nominal period */
    CHECK(dt == 0.5f, "first update dt %.9g", (double)dt);
    now += 5 * P4DT_TICK_UNITS; /* five ticks of nothing */
    p4dtc_begin(&c, now, &dt, &t);
    CHECK(dt == 1.0f && t == 1, "five-tick gap: dt %.9g ticks %d", (double)dt, (int)t);
    now += P4DT_TICK_UNITS / 4u; /* 144-ish update after it */
    p4dtc_begin(&c, now, &dt, &t);
    CHECK(dt == 0.25f, "after the gap dt %.9g", (double)dt);
    /* a clock that did not move */
    p4dtc_begin(&c, now, &dt, &t);
    CHECK(dt == 0.5f, "a stopped clock takes one nominal period: %.9g", (double)dt);
    /* a slow frame of 1.5 ticks: one tick, the remainder is dropped (the accumulator keeps below a tick) */
    now += P4DT_TICK_UNITS * 3u / 2u;
    p4dtc_begin(&c, now, &dt, &t);
    CHECK(dt == 1.0f && t == 1, "slow frame: dt %.9g", (double)dt);
    CHECK(c.acc < P4DT_TICK_UNITS, "accumulator stays below a tick");
}

static void test_deadlines(void)
{
    P4DtClock c;
    uint64_t now = 5000000000ull, d, prev = 0;
    int i;

    p4dtc_reset(&c, 144);
    for (i = 1; i <= 288; i++) {
        d = p4dtc_deadline(&c, now);
        if (i == 1)
            CHECK(d == now + p4dtc_nominal(144, 1), "first deadline %llu", (unsigned long long)d);
        else
            CHECK(d > prev, "deadlines increase");
        prev = d;
        now = d; /* on time */
    }
    /* two seconds of 144 per second: the grid is origin + 288 periods = exactly 2 s (6e9 units) from the origin */
    CHECK(prev == 5000000000ull + 6000000000ull, "288 deadlines of 144 span two seconds: %llu", (unsigned long long)(prev - 5000000000ull));
    /* a slow frame by less than three periods keeps the grid (it catches up), a long stall restarts it */
    d = p4dtc_deadline(&c, prev + 2u * (3000000000ull / 144u));
    CHECK(d == 5000000000ull + p4dtc_nominal(144, 289), "within three periods: the grid goes on");
    now = d + 10u * (3000000000ull / 144u);
    d = p4dtc_deadline(&c, now);
    CHECK(d == now + p4dtc_nominal(144, 1), "a long stall restarts the grid at now: %llu", (unsigned long long)(d - now));
}

int main(void)
{
    test_rate_settings();
    test_rates();
    test_exact_values();
    test_gaps();
    test_deadlines();
    if (failures != 0) {
        fprintf(stderr, "dt_test: %d failure(s)\n", failures);
        return 1;
    }
    printf("dt_test: ok\n");
    return 0;
}
