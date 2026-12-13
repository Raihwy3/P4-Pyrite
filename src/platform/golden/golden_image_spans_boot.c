#include "golden_image_spans_boot.h"
#include "p4pc/golden_source.h"
#include "../config/p4cfg.h"
#include <SDL3/SDL.h>
#include <stdio.h>

int p4_golden_image_spans_boot(P4GoldenImageSpanCache *cache, const P4GoldenImageSpanPlan *plan,
    char *reason, size_t capacity)
{
    if (plan && !plan->payload_count) {
        const P4GoldenCachePaths paths = {0};
        return p4_golden_image_spans_open(cache, plan, &paths, reason, capacity);
    }
    char directory[1024];
    if (p4_golden_locate(p4cfg_get("golden.install"), directory, sizeof directory)) {
        if (reason && capacity) snprintf(reason, capacity, "Steam install absent for composed image cache");
        return -1;
    }
    /* The existing cache atomically prunes obsolete cohorts within its root.
     * Isolate this image family from the independently published M6 table set. */
    char *preference = SDL_GetPrefPath("p4pc", "Persona4Image");
    const char *program = SDL_GetBasePath();
    if (!preference || !program) {
        SDL_free(preference);
        if (reason && capacity) snprintf(reason, capacity, "cannot locate private composed image cache");
        return -1;
    }
    const P4GoldenCachePaths paths = {preference, directory, program, NULL};
    int result = p4_golden_image_spans_open(cache, plan, &paths, reason, capacity);
    SDL_free(preference);
    return result;
}
