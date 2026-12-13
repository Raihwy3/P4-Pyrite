#ifndef P4_GOLDEN_GATE_H
#define P4_GOLDEN_GATE_H
/* Gated refusals (owner ruling G-D1). A Golden capability that is not
 * implemented no longer stops the boot; the item that needs it is refused where
 * it is loaded or executed, with this one logged line per distinct item:
 *   p4pc: Golden gate: refused <subject>: <capability> (<detail>)
 * Header-only on purpose: every translation unit that refuses keeps its own
 * small dedupe table, so no new link unit is needed. Never fail silently:
 * refusing is the only allowed outcome of an unimplemented capability. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define P4_GOLDEN_GATE_BF "Golden BF command compatibility"
#define P4_GOLDEN_GATE_FEATURE "Golden script feature compatibility"
#define P4_GOLDEN_GATE_ASSET "native Golden asset families"

/* Returns 1 when this (capability, subject) is logged for the first time, else 0. */
static inline int p4_golden_gate_log(const char *capability, const char *subject, const char *detail)
{
    enum { SLOTS = 256 };
    static uint32_t seen[SLOTS];
    static unsigned used;
    static unsigned long long total;
    uint32_t hash = 2166136261u;
    for (const char *p = capability; *p; ++p) hash = (hash ^ (unsigned char)*p) * 16777619u;
    hash = (hash ^ 0xffu) * 16777619u;
    for (const char *p = subject; *p; ++p) hash = (hash ^ (unsigned char)*p) * 16777619u;
    if (!hash) hash = 1;
    ++total;
    for (unsigned i = 0; i < used; ++i)
        if (seen[i] == hash) return 0;
    if (used < SLOTS) seen[used++] = hash;
    fprintf(stderr, "p4pc: Golden gate: refused %s: %s (%s) [refusal #%llu]\n", subject, capability,
            detail ? detail : "no detail", total);
    return 1;
}
#endif
