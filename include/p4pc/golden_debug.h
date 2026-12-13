/* Validated DEBUG-UNREACHABLE controls are deny metadata, never image bytes. */
#ifndef P4PC_GOLDEN_DEBUG_H
#define P4PC_GOLDEN_DEBUG_H
#include <stddef.h>
#include "p4pc/golden_debug_entry.h"

typedef struct P4GoldenDebugRange {
    uint32_t address, size;
    const char *name;
} P4GoldenDebugRange;
typedef struct P4GoldenDebugFunction {
    uint32_t address;
    const char *name;
} P4GoldenDebugFunction;
typedef struct P4GoldenDebugSequence {
    uint32_t api, table, stride, count, id;
    const char *name;
} P4GoldenDebugSequence;
typedef struct P4GoldenDebugPolicy {
    const P4GoldenDebugRange *ranges;
    size_t range_count;
    const P4GoldenDebugFunction *functions;
    size_t function_count;
    const P4GoldenDebugSequence *sequences;
    size_t sequence_count;
} P4GoldenDebugPolicy;

#ifdef __cplusplus
extern "C" {
#endif
int p4_golden_debug_validate(const P4GoldenDebugPolicy *policy, char *reason, size_t capacity);
int p4_golden_debug_row_access(const P4GoldenDebugPolicy *policy,
    uint32_t address, uint32_t size, char *reason, size_t capacity);
/* Golden plan construction only: 1 omits a decided excluded fixup, 0 keeps
 * it, -1 refuses malformed metadata or a partial overlap. No byte access. */
int p4_golden_debug_omit_fixup(const P4GoldenDebugPolicy *policy,
    uint32_t address, uint32_t size, char *reason, size_t capacity);
int p4_golden_debug_dispatch(const P4GoldenDebugPolicy *policy,
    uint32_t pc, uint32_t table, uint32_t selector, char *reason, size_t capacity);
/* Immutable controls emitted from the same validated manifest as the image. */
const P4GoldenDebugPolicy *p4_golden_debug_policy(void);
/* Exact compiler-emitted guard census; no guarded entry may be silently absent. */
extern const uint32_t p4_golden_debug_guarded_entries[];
extern const size_t p4_golden_debug_guarded_entry_count;
int p4_golden_debug_controls_ready(char *reason, size_t capacity);
#ifdef __cplusplus
}
#endif
#endif
