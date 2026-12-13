/* The clock hold decision (include/p4pc/clock_hold.h): a phone whose flips take 4 to 8 ms never spins; one whose flips are close to the tick starts within
 * a few frames; a burst of heavy flips (a load) is held three seconds, a need that comes back or lasts is held ten; a quiet stretch ends it. */
#include <stdio.h>
#include <string.h>

#include "p4pc/clock_hold.h"

static int bad;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            printf("clock_hold_test: line %d: %s\n", __LINE__, #cond); \
            bad = 1; \
        } \
    } while (0)

#define MS 1000000ull

/* Runs `n` flips of `work_ms` and returns how many of them were held. */
static unsigned run(P4ClockHold *h, unsigned *flip, unsigned n, unsigned work_ms)
{
    unsigned i, held = 0;

    for (i = 0; i < n; i++) {
        held += (unsigned)p4_clock_hold_flip(h, ++*flip, (uint64_t)work_ms * MS);
    }
    return held;
}

/* The flips after the last heavy one until the hold ends (up to `limit`). */
static unsigned tail_of_hold(P4ClockHold *h, unsigned *flip, unsigned limit)
{
    unsigned n = 0;

    while (n < limit && p4_clock_hold_flip(h, ++*flip, 4 * MS)) {
        n++;
    }
    return n;
}

int main(void)
{
    P4ClockHold h;
    unsigned flip = 0, i, started = 0;

    memset(&h, 0, sizeof h);

    /* light play (4 to 8 ms, with an odd 12 ms flip) never holds */
    {
        unsigned held = 0;

        for (i = 0; i < 3000; i++) {
            held += (unsigned)p4_clock_hold_flip(&h, ++flip, (i % 97 == 0 ? 12u : 4u + i % 5u) * MS);
        }
        CHECK(held == 0);
    }

    /* a load: twelve heavy flips in a row start a hold, and it ends about three seconds after the last of them (the window of heavy flips lasts two seconds more:
     * the limits are the heavy window plus the first-hold length) */
    for (i = 0; i < 12; i++) {
        started |= (unsigned)p4_clock_hold_flip(&h, ++flip, 14 * MS);
    }
    CHECK(started && h.hold);
    {
        const unsigned tail = tail_of_hold(&h, &flip, 1000);

        CHECK(tail >= P4_HOLD_KEEP_FIRST && tail <= P4_HOLD_WINDOW + P4_HOLD_KEEP_FIRST + 1);
        CHECK(!h.hold && h.ended != 0);
    }

    /* the same heavy flips come back within thirty seconds: the need is proven, and the hold lasts ten seconds past the last of them */
    run(&h, &flip, 200, 5);
    for (i = 0; i < 12; i++) {
        p4_clock_hold_flip(&h, ++flip, 14 * MS);
    }
    CHECK(h.hold && h.proven);
    {
        const unsigned tail = tail_of_hold(&h, &flip, 2000);

        CHECK(tail >= P4_HOLD_KEEP && tail <= P4_HOLD_WINDOW + P4_HOLD_KEEP + 1);
        CHECK(!h.hold);
    }

    /* heavy flips after a long quiet time are a new burst: three seconds again */
    run(&h, &flip, P4_HOLD_PROVEN_AGE + 100, 5);
    for (i = 0; i < 12; i++) {
        p4_clock_hold_flip(&h, ++flip, 14 * MS);
    }
    CHECK(h.hold && !h.proven);
    CHECK(tail_of_hold(&h, &flip, 2000) <= P4_HOLD_WINDOW + P4_HOLD_KEEP_FIRST + 1);

    /* heavy flips that go on past the first three seconds prove the need at once, and every one of them renews the hold */
    run(&h, &flip, P4_HOLD_PROVEN_AGE + 100, 5);
    for (i = 0; i < 250; i++) {
        CHECK(p4_clock_hold_flip(&h, ++flip, (i % 2 ? 13u : 6u) * MS) || i < 12);
    }
    CHECK(h.hold && h.proven);
    CHECK(tail_of_hold(&h, &flip, 2000) >= P4_HOLD_KEEP);

    /* the clock being held makes the work shorter (6 ms flips): a proven hold stays for its ten seconds and ends after them */
    run(&h, &flip, P4_HOLD_PROVEN_AGE + 100, 5);
    for (i = 0; i < 12; i++) {
        p4_clock_hold_flip(&h, ++flip, 14 * MS);
    }
    run(&h, &flip, 150, 6);
    for (i = 0; i < 12; i++) {
        p4_clock_hold_flip(&h, ++flip, 14 * MS);
    }
    CHECK(h.hold && h.proven);
    CHECK(run(&h, &flip, 200, 6) == 200);
    run(&h, &flip, 200, 6);
    CHECK(!p4_clock_hold_flip(&h, ++flip, 6 * MS));

    if (!bad) {
        puts("clock_hold_test: ok");
    }
    return bad;
}
