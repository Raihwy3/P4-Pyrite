/* SPDX-License-Identifier: LicenseRef-reconstructed */
/* Delta time (docs/platform/delta_time.md).
 *
 * The PS2 game updates once per tick (1/30 s). The delta-time mode runs the update at the display rate (video.framerate 31..144; opt-in, a
 * player run starts at 30 too) for the parts of the game that have been converted, as Persona 4 Golden does; everything else keeps the PS2's tick.
 *
 *   p4_dt        how many ticks of continuous (float) state this update advances: exactly 1.0f whenever the mode is off. A converted site
 *                writes `x = x + v * p4_dt;` (two statements, never fused): at 1.0f the product is v bit for bit, so the pinned game (30,
 *                the lockstep and the gates) does not change.
 *   p4_dt_ticks  whole 30 Hz ticks this update crosses: exactly 1 whenever the mode is off, else 0 or 1. Integer counters, waits, one-shot
 *                work and every random draw stay on the tick: they run when p4_dt_ticks != 0 (a converted counter does `c += p4_dt_ticks`).
 *   p4_dt_active 1 while the update loop runs at display rate (dt mode on for this update), else 0.
 *
 * All three are read-only for the game; src/platform/dt.c sets them once per update, before kwlnRunFrame. */
#ifndef P4PC_DT_H
#define P4PC_DT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern float p4_dt;
extern int32_t p4_dt_ticks;
extern int32_t p4_dt_active;

#define P4DT_RATE_MIN 30
#define P4DT_RATE_MAX 144
#define P4DT_RATE_DEFAULT 60       /* the first rate the Config row offers above 30 */
#define P4DT_RATE_PLAYER_DEFAULT 30 /* what a run with no setting gets: the mode is opt-in until its slices are verified (phone, audio, pacing) */

/* ---- the clock (src/platform/dt_core.c; pure, no guest or host dependencies) ---- */

/* Time unit of the clock: 1/(3e9) s, so a tick (1/30 s) is exactly P4DT_TICK_UNITS and a nanosecond is 3 units. */
#define P4DT_TICK_UNITS 100000000ull
#define P4DT_NS_UNITS 3ull

typedef struct P4DtClock {
    uint32_t rate;       /* target updates per second, P4DT_RATE_MIN..P4DT_RATE_MAX */
    uint64_t last_units; /* time of the previous update's start (units); 0 before the first */
    uint64_t acc;        /* time since the last whole tick (units), 0..P4DT_TICK_UNITS-1 */
    uint64_t frames;     /* updates since the reset */
    uint64_t base_units; /* the deadline grid's origin (units) */
    uint64_t grid;       /* deadlines handed out since the origin */
} P4DtClock;

/* A rate from a setting, clamped to 30..144 (30 is "off": the PS2's own update). */
uint32_t p4dt_clamp_rate(long value);
/* Parses a setting string ("60"); NULL or garbage gives `fallback`, anything else is clamped. */
uint32_t p4dt_parse_rate(const char *text, uint32_t fallback);

void p4dtc_reset(P4DtClock *c, uint32_t rate);
/* One update begins at `now_units` (a monotonic time): sets *dt (ticks, 0 < dt <= 1.0f) and *ticks (0 or 1). The first update after a reset
 * takes one nominal period. A gap of a tick or more (a load, a hitch, a slow frame) gives dt = 1.0f and one tick, the PS2's own step: the game
 * runs slow, it never takes a step larger than the pinned one. */
void p4dtc_begin(P4DtClock *c, uint64_t now_units, float *dt, int32_t *ticks);
/* The next deadline of the fixed grid (units): origin + n * period, n counted from the first call after a reset; a deadline already more
 * than three periods behind `now_units` restarts the grid at now. */
uint64_t p4dtc_deadline(P4DtClock *c, uint64_t now_units);
/* A schedule is a list of per-update intervals (units): "60" is the nominal period of that rate, "jitter:60:3" one with a deterministic spread.
 * p4dtc_nominal(rate, n) is the exact time of update n (units), without cumulative rounding. */
uint64_t p4dtc_nominal(uint32_t rate, uint64_t n);

/* ---- the driver (src/platform/dt.c) ---- */

/* The configured rate (video.framerate / P4PC_FRAMERATE): 30 means off. */
uint32_t p4dt_rate(void);
/* Before kwlnRunFrame: decides this update (on or off, tick or sub-tick) and publishes p4_dt, p4_dt_ticks and p4_dt_active. */
void p4dt_begin_update(void);
/* After kwlnRunFrame. */
void p4dt_end_update(void);
/* The flip (RASTERSHOWRASTER): in the mode, waits for the display-rate deadline instead of the next 60 Hz tick; otherwise p4pc_vsync_wait(). */
void p4dt_flip(void);
/* 1 when this update is a sub-tick one: dt mode on and no tick crossed. */
int p4dt_sub_update(void);
/* The live pad record for tasks that run on a sub-tick update (0x94 bytes, as D_008C0240): the master record with the current held buttons
 * and sticks and no new edges. */
void p4dt_pad_live(uint8_t *out94);
/* Whether the task named `name` runs on a sub-tick update (the converted ones); every other task runs on ticks only. */
int p4dt_task_runs_sub(const char *name);
/* P4PC_DT_PROBE: per-task bookkeeping around one task update (kwlnTaskRunUpdate); both are no-ops unless the probe is on. */
void p4dt_probe_task_begin(const void *task);
void p4dt_probe_task_end(const void *task);

#ifdef __cplusplus
}
#endif

#endif
