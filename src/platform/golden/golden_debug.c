#include "p4pc/golden_debug.h"
#include <stdio.h>

static int invalid(char *reason, size_t capacity)
{
    if (reason && capacity) snprintf(reason, capacity, "golden-debug-exclusion-contract-invalid");
    return -1;
}
static int named(const char *name) { return name && *name; }
static int approved_id(uint32_t id)
{ return id == 2 || id == 4 || id == 14 || id == 17 || id == 18 || id == 21; }
int p4_golden_debug_validate(const P4GoldenDebugPolicy *p, char *reason, size_t capacity)
{
    if (!p || (p->range_count && !p->ranges) || (p->function_count && !p->functions) ||
        (p->sequence_count && !p->sequences)) return invalid(reason, capacity);
    uint64_t end = 0;
    for (size_t i = 0; i < p->range_count; ++i) {
        const P4GoldenDebugRange *r = p->ranges + i;
        if (!r->size || !named(r->name) || r->address < end) return invalid(reason, capacity);
        end = (uint64_t)r->address + r->size;
        if (end > UINT64_C(0x100000000)) return invalid(reason, capacity);
    }
    for (size_t i = 0; i < p->function_count; ++i) {
        const P4GoldenDebugFunction *f = p->functions + i;
        if (!f->address || (f->address & 3) || f->address == 0x001029a0u || !named(f->name) ||
            (i && f->address <= p->functions[i - 1].address)) return invalid(reason, capacity);
    }
    for (size_t i = 0; i < p->sequence_count; ++i) {
        const P4GoldenDebugSequence *s = p->sequences + i;
        if (s->api != 0x001029a0u || s->table != 0x005dcc20u || s->stride != 80 ||
            s->count != 31 || !approved_id(s->id) || !named(s->name) ||
            (i && s->id <= p->sequences[i - 1].id)) return invalid(reason, capacity);
    }
    if (reason && capacity) reason[0] = 0;
    return 0;
}
/* Callers validate the immutable policy before admission. */
static const P4GoldenDebugRange *overlap(const P4GoldenDebugPolicy *p, uint32_t address, uint32_t size)
{
    size_t lo = 0, hi = p->range_count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        const P4GoldenDebugRange *r = p->ranges + mid;
        if ((uint64_t)r->address + r->size <= address) lo = mid + 1; else hi = mid;
    }
    return lo < p->range_count && p->ranges[lo].address < (uint64_t)address + size ? p->ranges + lo : NULL;
}
static int row_refusal(const P4GoldenDebugRange *r, uint32_t address, uint32_t size,
    char *reason, size_t capacity)
{
    if (reason && capacity) snprintf(reason, capacity,
        "golden-debug-exclusion-row-access: %s address=0x%08x size=%u", r->name, address, size);
    return -1;
}
int p4_golden_debug_omit_fixup(const P4GoldenDebugPolicy *p, uint32_t address, uint32_t size,
    char *reason, size_t capacity)
{
    if (!p || !size || (uint64_t)address + size > UINT64_C(0x100000000)) return invalid(reason, capacity);
    const P4GoldenDebugRange *r = overlap(p, address, size);
    if (!r) return 0;
    if (r->address <= address && (uint64_t)r->address + r->size >= (uint64_t)address + size) return 1;
    return row_refusal(r, address, size, reason, capacity);
}
int p4_golden_debug_row_access(const P4GoldenDebugPolicy *p, uint32_t address, uint32_t size,
    char *reason, size_t capacity)
{
    if (!p || !size || (uint64_t)address + size > UINT64_C(0x100000000)) return invalid(reason, capacity);
    const P4GoldenDebugRange *r = overlap(p, address, size);
    if (!r) return 0;
    return row_refusal(r, address, size, reason, capacity);
}
int p4_golden_debug_dispatch(const P4GoldenDebugPolicy *p, uint32_t pc, uint32_t table,
    uint32_t selector, char *reason, size_t capacity)
{
    if (!p) return invalid(reason, capacity);
    if (pc == 0x001029a0u && table == 0x005dcc20u && selector >= 31)
        return invalid(reason, capacity);
    const char *name = NULL;
    const P4GoldenDebugRange *r = overlap(p, pc, 1);
    if (r) name = r->name;
    size_t lo = 0, hi = p->function_count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (p->functions[mid].address < pc) lo = mid + 1; else hi = mid;
    }
    if (lo < p->function_count && p->functions[lo].address == pc) name = p->functions[lo].name;
    for (size_t i = 0; !name && i < p->sequence_count; ++i) {
        const P4GoldenDebugSequence *s = p->sequences + i;
        if (pc == s->api && table == s->table && selector == s->id) name = s->name;
    }
    if (!name) return 0;
    if (reason && capacity) snprintf(reason, capacity,
        "golden-debug-exclusion-dispatch: %s pc=0x%08x table=0x%08x id=%u", name, pc, table, selector);
    return -1;
}
