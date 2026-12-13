#ifndef P4_GOLDEN_WATCHDOG_H
#define P4_GOLDEN_WATCHDOG_H
/* Golden hang watchdog (owner ruling D-D: a watchdog stands before the E2 forced-retry capability is gated).
 * P10-dep:E2 says positive encounter category totals do not prove that a forced/retry selection terminates; the
 * unbounded loop would live in guest code the port cannot step. Instead of trusting the gate alone, a Golden
 * session is watched from outside: once the guest has produced a frame, a frame counter that stays put for the
 * whole limit means the game is hung (a spin, a deadlock, a retry that never succeeds), and the process stops
 * with a loud one-line reason and exit status P4_GOLDEN_WATCHDOG_EXIT instead of freezing silently.
 * Environment: P4PC_GOLDEN_WATCHDOG_SECONDS overrides the limit (0 disables it, for debuggers). */
#include <stdint.h>

#define P4_GOLDEN_WATCHDOG_DEFAULT_SECONDS 120u
#define P4_GOLDEN_WATCHDOG_EXIT 86

typedef struct P4GoldenWatchdog {
    uint32_t last_frame;
    uint64_t last_change_ms;
    int armed;
} P4GoldenWatchdog;

/* Pure decision step, called with a monotonic clock. Not armed until the first nonzero frame (boot and image
 * loading have no frames yet and are bounded by their own refusals). Returns 1 when the counter has not moved
 * for limit_ms; limit_ms == 0 never fires. */
static inline int p4_golden_watchdog_step(P4GoldenWatchdog *w, uint32_t frame, uint64_t now_ms, uint64_t limit_ms)
{
    if (!w || !limit_ms) return 0;
    if (!w->armed) {
        if (!frame) return 0;
        w->armed = 1; w->last_frame = frame; w->last_change_ms = now_ms;
        return 0;
    }
    if (frame != w->last_frame) { w->last_frame = frame; w->last_change_ms = now_ms; return 0; }
    return now_ms - w->last_change_ms >= limit_ms;
}

/* Parses the override: NULL or empty -> default; a plain decimal number of seconds (0 = off); anything else ->
 * default. */
static inline unsigned p4_golden_watchdog_limit_seconds(const char *env)
{
    if (!env || !*env) return P4_GOLDEN_WATCHDOG_DEFAULT_SECONDS;
    unsigned long v = 0;
    for (const char *p = env; *p; ++p) {
        if (*p < '0' || *p > '9') return P4_GOLDEN_WATCHDOG_DEFAULT_SECONDS;
        v = v * 10ul + (unsigned long)(*p - '0');
        if (v > 86400ul) return P4_GOLDEN_WATCHDOG_DEFAULT_SECONDS;
    }
    return (unsigned)v;
}
/* Starts the watcher thread for the Golden mode (idempotent). Returns 0 on success or when disabled. */
int p4_golden_watchdog_start(void);
#endif
