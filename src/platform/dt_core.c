/* SPDX-License-Identifier: LicenseRef-reconstructed */
/* The delta-time clock (include/p4pc/dt.h): whole-tick accumulator, step size and deadline grid, all in integers so that a run on a virtual clock
 * is exact and a rate's cumulative time never drifts. No guest, host or game dependency: tests/dt_test.c drives it directly. */
#include "p4pc/dt.h"

#include <stdlib.h>

/* The nominal period of a rate in units, rounded down to a whole unit would drift by a fraction of a unit per update; p4dtc_nominal divides the
 * cumulative time instead. */
uint64_t p4dtc_nominal(uint32_t rate, uint64_t n)
{
    /* n updates at `rate` take n / rate seconds = n * 3e9 / rate units. 3e9 * n fits 64 bits for n up to 6e9 (a month at 144/s). */
    return (n * 3000000000ull) / (rate != 0 ? rate : 1u);
}

uint32_t p4dt_clamp_rate(long value)
{
    return value < P4DT_RATE_MIN ? P4DT_RATE_MIN : value > P4DT_RATE_MAX ? P4DT_RATE_MAX : (uint32_t)value;
}

uint32_t p4dt_parse_rate(const char *text, uint32_t fallback)
{
    char *end;
    long v;

    if (text == NULL || text[0] == '\0')
        return fallback;
    v = strtol(text, &end, 10);
    if (end == text || v < 1)
        return fallback;
    return p4dt_clamp_rate(v);
}

void p4dtc_reset(P4DtClock *c, uint32_t rate)
{
    c->rate = rate < P4DT_RATE_MIN ? P4DT_RATE_MIN : rate > P4DT_RATE_MAX ? P4DT_RATE_MAX : rate;
    c->last_units = 0;
    c->acc = 0;
    c->frames = 0;
    c->base_units = 0;
    c->grid = 0;
}

void p4dtc_begin(P4DtClock *c, uint64_t now_units, float *dt, int32_t *ticks)
{
    uint64_t step;

    if (c->last_units == 0 || now_units <= c->last_units) {
        /* The first update after a reset (or a clock that did not move): one nominal period. */
        step = P4DT_TICK_UNITS * 30u / c->rate;
    } else {
        step = now_units - c->last_units;
        if (step > P4DT_TICK_UNITS)
            step = P4DT_TICK_UNITS;
    }
    c->last_units = now_units;
    c->frames++;
    c->acc += step;
    if (c->acc >= P4DT_TICK_UNITS) {
        c->acc -= P4DT_TICK_UNITS;
        *ticks = 1;
    } else {
        *ticks = 0;
    }
    /* step is an integer number of units, a whole tick is 1e8 of them: the quotient is exact for the nominal periods of 30, 60 and 120. */
    *dt = (float)((double)step / (double)P4DT_TICK_UNITS);
}

uint64_t p4dtc_deadline(P4DtClock *c, uint64_t now_units)
{
    uint64_t due;
    uint64_t late_limit = 3u * (3000000000ull / c->rate);

    if (c->grid == 0 && c->base_units == 0)
        c->base_units = now_units;
    c->grid++;
    due = c->base_units + p4dtc_nominal(c->rate, c->grid);
    if (now_units > due + late_limit) {
        /* Far behind (a load, the app in the background): restart the grid here instead of replaying the lost time. */
        c->base_units = now_units;
        c->grid = 1;
        due = c->base_units + p4dtc_nominal(c->rate, 1);
    }
    return due;
}
