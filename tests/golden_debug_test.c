#include "p4pc/golden_debug.h"
#include "p4pc/golden_composed.h"
#include "p4pc/golden_image_spans.h"
#include "p4pc/game_mode.h"
#include "p4pc/mod_hooks.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "golden_debug_image.inc"

static P4GameMode mode = P4_GAME_MODE_GOLDEN;
static int stale;
P4GameMode p4_game_mode(void) { return mode; }
const P4GoldenDebugPolicy *p4_golden_debug_policy(void)
{
    static P4GoldenDebugPolicy changed;
    if (!stale) return &golden_debug_policy;
    changed = golden_debug_policy;
    changed.function_count = 0;
    return &changed;
}
int blocked_direct(void);
int blocked_callback(void);
int call_inline(void);
int eligible_witness(void);
void sequenceRequest(int, int, int, int);
int p4_mod_guard_00100100(void);
int p4_mod_guard_00100400(void);
void p4_mod_guard_001029a0(int, int, int, int);
extern P4ModFunction p4_mod_function_00100100, p4_mod_function_001029a0;
extern P4ModEntry p4_mod_entry_00100100;
/* An observable hook which would manufacture a result if admission were late. */
void p4_mod_dispatch(P4ModFunction *function, P4ModValue *args, P4ModValue *result)
{
    (void)function; (void)args;
    puts("SIDE_EFFECT native mod override");
    result->i = 123;
}
static unsigned supplier_calls;
static int supplier(const P4GoldenComposedObject *object, void *context, const unsigned char **bytes)
{
    (void)object; (void)context; (void)bytes; ++supplier_calls; return -1;
}
static void self_test(void)
{
    char reason[256];
    const P4GoldenDebugPolicy *p = p4_golden_debug_policy();
    assert(!p4_golden_debug_validate(p, reason, sizeof reason));
    assert(!p4_golden_debug_controls_ready(reason, sizeof reason));
    assert(sizeof golden_image_manifest / sizeof golden_image_manifest[0] == 1);
    unsigned char ram[8];
    memset(ram, 0xa5, sizeof ram);
    assert(!p4_golden_composed_build(golden_image_manifest, 1, ram, 0x52da00,
                                   sizeof ram, supplier, NULL, reason, sizeof reason));
    assert(!memcmp(ram, "\0\0\0\0abcd", sizeof ram));
    assert(supplier_calls == 0 && golden_image_span_plan.target_count == 0);
    assert(p4_golden_debug_row_access(p, 0x52da00, 4, reason, sizeof reason));
    assert(!strncmp(reason, "golden-debug-exclusion-row-access", 32));
    assert(p4_golden_debug_omit_fixup(p, 0x52da00, 4, reason, sizeof reason) == 1);
    assert(p4_golden_debug_omit_fixup(p, 0x52da04, 4, reason, sizeof reason) == 0);
    assert(p4_golden_debug_omit_fixup(p, UINT32_MAX, 4, reason, sizeof reason) == -1);
    assert(p4_golden_debug_omit_fixup(p, 0x52d9ff, 6, reason, sizeof reason) == -1);
    assert(!strncmp(reason, "golden-debug-exclusion-row-access", 32));
    assert(p4_golden_debug_row_access(p, 0x52d9ff, 6, reason, sizeof reason));
    assert(!p4_golden_debug_row_access(p, 0x52da04, 4, reason, sizeof reason));
    for (size_t i = 0; i < p->sequence_count; ++i) {
        const P4GoldenDebugSequence *s = p->sequences + i;
        /* Descriptor geometry is not a byte-allocation proof. */
        assert(!p4_golden_debug_row_access(p, s->table + s->id * s->stride, s->stride,
                                         reason, sizeof reason));
        assert(p4_golden_debug_dispatch(p, s->api, s->table, s->id, reason, sizeof reason));
        assert(!p4_golden_debug_dispatch(p, s->api + 4, s->table, s->id, reason, sizeof reason));
        assert(!p4_golden_debug_dispatch(p, s->api, s->table + 4, s->id, reason, sizeof reason));
    }
    assert(!p4_golden_debug_dispatch(p, 0x1029a0, 0x5dcc20, 3, reason, sizeof reason));
    assert(!p4_golden_debug_dispatch(p, 0x100400, 0, 0, reason, sizeof reason));
    P4GoldenDebugPolicy bad = *p;
    P4GoldenDebugSequence wrong = p->sequences[0];
    wrong.count = 32; bad.sequences = &wrong; bad.sequence_count = 1;
    assert(p4_golden_debug_validate(&bad, reason, sizeof reason));
    assert(!strncmp(reason, "golden-debug-exclusion-contract-invalid", 38));
    P4GoldenDebugFunction dispatcher = {0x1029a0, "shared dispatcher"};
    bad = *p; bad.functions = &dispatcher; bad.function_count = 1;
    assert(p4_golden_debug_validate(&bad, reason, sizeof reason));
    puts("debug exclusion: no image bytes/targets/providers; six scoped IDs; malformed controls refused");
}
int main(int argc, char **argv)
{
    assert(argc >= 2);
    const char *command = argv[1];
    if (!strcmp(command, "--self")) { self_test(); return 0; }
    if (!strcmp(command, "--ps2")) { mode = P4_GAME_MODE_PS2; assert(argc >= 3); command = argv[2]; }
    if (!strcmp(command, "--invalid-mode")) { mode = P4_GAME_MODE_INVALID; command = "direct"; }
    if (!strcmp(command, "--stale")) { stale = 1; command = "direct"; }
    if (!strcmp(command, "direct")) (void)blocked_direct();
    else if (!strcmp(command, "mod-alias")) (void)p4_mod_guard_00100100();
    else if (!strcmp(command, "invoke-alias")) {
        P4ModValue result = {0}; p4_mod_function_00100100.invoke(NULL, &result);
    }
    else if (!strcmp(command, "bypass")) {
        p4_mod_entry_00100100.enabled = P4_MOD_BYPASS; (void)blocked_direct();
    }
    else if (!strcmp(command, "callback")) { int (*alias)(void) = blocked_callback; (void)alias(); }
    else if (!strcmp(command, "computed")) { int (*volatile alias)(void) = blocked_callback; (void)alias(); }
    else if (!strcmp(command, "inline")) (void)call_inline();
    else if (!strcmp(command, "witness")) (void)eligible_witness();
    else if (!strcmp(command, "witness-alias")) (void)p4_mod_guard_00100400();
    else if (!strcmp(command, "sequence")) {
        assert(argc >= 3); sequenceRequest(atoi(argv[argc - 1]), 0, 0, 0);
    } else if (!strcmp(command, "sequence-alias")) {
        assert(argc >= 3); p4_mod_guard_001029a0(atoi(argv[argc - 1]), 0, 0, 0);
    } else if (!strcmp(command, "sequence-invoke")) {
        P4ModValue args[4] = {{0}}, result = {0};
        assert(argc >= 3); args[0].i = atoi(argv[argc - 1]);
        p4_mod_function_001029a0.invoke(args, &result);
    } else if (!strcmp(command, "other-namespace")) {
        p4_golden_debug_require_entry(0x200000, 0x5dcc20, 17); puts("OTHER_NAMESPACE_OK");
    } else assert(0);
    return 0;
}
