#include "p4pc/golden_debug.h"
#include "p4pc/game_mode.h"
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>

static atomic_int controls_validated;
int p4_golden_debug_controls_ready(char *reason, size_t capacity)
{
    if (atomic_load_explicit(&controls_validated, memory_order_acquire)) return 0;
    const P4GoldenDebugPolicy *p = p4_golden_debug_policy();
    if (p4_golden_debug_validate(p, reason, capacity)) return -1;
    size_t count = p->function_count + (p->sequence_count != 0);
    if (count != p4_golden_debug_guarded_entry_count) goto invalid;
    size_t function = 0;
    int api_pending = p->sequence_count != 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t expected;
        if (api_pending && (function == p->function_count ||
                            p->sequences[0].api < p->functions[function].address)) {
            expected = p->sequences[0].api;
            api_pending = 0;
        } else expected = p->functions[function++].address;
        if (p4_golden_debug_guarded_entries[i] != expected) goto invalid;
    }
    atomic_store_explicit(&controls_validated, 1, memory_order_release);
    return 0;
invalid:
    if (reason && capacity) snprintf(reason, capacity,
        "golden-debug-exclusion-contract-invalid: compiled entry guards disagree with image policy");
    return -1;
}
void p4_golden_debug_require_entry(uint32_t pc, uint32_t table, uint32_t selector)
{
    P4GameMode mode = p4_game_mode();
    if (mode == P4_GAME_MODE_PS2) return;
    char reason[256];
    if (mode == P4_GAME_MODE_GOLDEN) {
        if (!p4_golden_debug_controls_ready(reason, sizeof reason) &&
            !p4_golden_debug_dispatch(p4_golden_debug_policy(), pc, table, selector,
                reason, sizeof reason)) return;
    } else snprintf(reason, sizeof reason, "golden-debug-exclusion-contract-invalid: game mode");
    fprintf(stderr, "%s\n", reason);
    exit(2);
}
