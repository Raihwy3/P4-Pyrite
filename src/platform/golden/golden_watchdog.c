/* Golden hang watchdog: see golden_watchdog.h. */
#include "golden_watchdog.h"
#include "p4pc/platform.h"
/* As p4gl_rt.c: let SDL create the thread itself so the CRT guard sees no foreign start/exit callbacks. */
#define SDL_BeginThreadFunction NULL
#define SDL_EndThreadFunction NULL
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

static int watch(void *arg)
{
    uint64_t limit_ms = (uint64_t)(uintptr_t)arg;
    P4GoldenWatchdog w = {0, 0, 0};
    for (;;) {
        SDL_Delay(1000);
        uint64_t now = SDL_GetTicks();
        uint32_t frame = p4pc_game_frame_count();
        if (p4_golden_watchdog_step(&w, frame, now, limit_ms)) {
            fprintf(stderr, "p4pc: Golden watchdog: no game frame for %llu s (frame counter stuck at %u); stopping the hung session\n",
                    (unsigned long long)(limit_ms / 1000u), (unsigned)frame);
            fflush(stderr);
            _Exit(P4_GOLDEN_WATCHDOG_EXIT);
        }
    }
    return 0;
}

int p4_golden_watchdog_start(void)
{
    static int started;
    if (started) return 0;
    unsigned seconds = p4_golden_watchdog_limit_seconds(getenv("P4PC_GOLDEN_WATCHDOG_SECONDS"));
    if (!seconds) {
        fprintf(stderr, "p4pc: Golden watchdog disabled by P4PC_GOLDEN_WATCHDOG_SECONDS=0\n");
        return 0;
    }
    SDL_Thread *t = SDL_CreateThread(watch, "golden watchdog", (void *)(uintptr_t)((uint64_t)seconds * 1000u));
    if (!t) {
        fprintf(stderr, "p4pc: Golden watchdog could not start: %s\n", SDL_GetError());
        return -1;
    }
    SDL_DetachThread(t);
    started = 1;
    return 0;
}
