/* When to keep a phone's CPU clock up: the decision behind p4pc_clock_hold (include/p4pc/pace.h, the waits in src/platform/kernel_thread.c;
 * tests/clock_hold_test.c).
 *
 * A flip passes one 60 Hz tick when the game thread's work for it is longer than 16.7 ms; the game then takes three ticks for the frame, not two. A phone's
 * frequency governor sets the clock from how busy the core looked in the last few milliseconds, and the game thread sleeps for the part of every frame it
 * does not need: a core that was busy 45 % of the time is given the clock for 45 %, the work takes longer, and the next frame is closer to the tick.
 * Touching the screen makes the system raise the clock for a moment (touch boost), which is why a player saw full speed only while turning the on-screen pad.
 * The work of each flip is watched here; when a tenth of the last two seconds' flips took more than 10 ms, the host spins out its waits instead of sleeping
 * (the core is then busy all the time and gets the clock the work needs). A phone whose flips take 4 to 8 ms never starts to spin, and a run that is not close to
 * the tick costs nothing.
 *
 * A spinning core costs battery and heat, so the hold lasts only as long as the need has been seen. A cluster of heavy flips (an area load, a battle start) is not
 * a slow clock: the first hold after a quiet time ends three seconds after the last heavy flip. If the heavy flips come back within thirty seconds of its end (a
 * phone that is slow whenever the clock drops: the spin was what kept it fast), or kept coming through those three seconds, the need is proven and the hold lasts
 * ten seconds past the last heavy flip, as it always did. */
#ifndef P4PC_CLOCK_HOLD_H
#define P4PC_CLOCK_HOLD_H

#include <stdint.h>

enum {
    P4_HOLD_WINDOW = 60,            /* flips watched: two seconds at 30 fps */
    P4_HOLD_HEAVY_NS = 10000000,    /* a flip whose work took longer than this is heavy: 60 % of a tick */
    P4_HOLD_COUNT = 6,              /* heavy flips in the window that start the hold */
    P4_HOLD_KEEP = 300,             /* flips (ten seconds) a proven hold lasts after its last trigger */
    P4_HOLD_KEEP_FIRST = 90,        /* flips (three seconds) an unproven hold lasts after its last trigger */
    P4_HOLD_PROVEN_AGE = 900        /* flips (thirty seconds): a trigger this soon after a hold ended proves the need */
};

typedef struct {
    uint8_t heavy[P4_HOLD_WINDOW];
    unsigned filled, heavyCount;
    unsigned until; /* the flip at which the hold may end */
    int hold;
    unsigned started; /* the flip the current hold began at */
    unsigned ended;   /* the flip the last hold ended at (0: none yet) */
    int proven;       /* the current hold is one the need was seen for: it lasts P4_HOLD_KEEP */
} P4ClockHold;

/* One flip's work; returns whether the clock is held from now on. */
static inline int p4_clock_hold_flip(P4ClockHold *h, unsigned flip, uint64_t work_ns)
{
    const unsigned slot = h->filled % P4_HOLD_WINDOW;
    const unsigned now = work_ns > (uint64_t)P4_HOLD_HEAVY_NS;

    if (h->filled >= P4_HOLD_WINDOW) {
        h->heavyCount -= h->heavy[slot];
    }
    h->heavy[slot] = (uint8_t)now;
    h->heavyCount += now;
    h->filled++;
    if (h->heavyCount >= P4_HOLD_COUNT) {
        if (!h->hold) {
            h->hold = 1;
            h->started = flip;
            h->proven = h->ended != 0 && flip - h->ended <= P4_HOLD_PROVEN_AGE;
        } else if (flip - h->started >= P4_HOLD_KEEP_FIRST) {
            h->proven = 1; /* heavy flips kept coming through the first seconds of the hold */
        }
        h->until = flip + (h->proven ? P4_HOLD_KEEP : P4_HOLD_KEEP_FIRST);
    } else if (h->hold && flip >= h->until) {
        h->hold = 0;
        h->ended = flip;
    }
    return h->hold;
}

#endif
