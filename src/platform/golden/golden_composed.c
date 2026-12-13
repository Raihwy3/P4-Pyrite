/* No retail input, fallback path, or runtime byte-pattern inference. */
#include "p4pc/golden_composed.h"
#include <stdio.h>
#include <string.h>

static int fail(char *reason, size_t capacity, const char *message)
{
    if (reason && capacity) snprintf(reason, capacity, "%s", message);
    return -1;
}
int p4_golden_composed_validate(const P4GoldenComposedObject *objects, size_t count,
    uint32_t base_address, size_t arena_size, P4GoldenComposedSupplier supplier, void *context,
    char *reason, size_t capacity)
{
    uint64_t previous = 0;
    size_t missing = 0;
    if (!objects || !count || !arena_size)
        return fail(reason, capacity, "empty Golden image manifest/arena");
    for (size_t i = 0; i < count; ++i) {
        const P4GoldenComposedObject *o = objects + i;
        const unsigned char *supplied = NULL;
        if (!o->name || !*o->name || !o->status || !o->size ||
            o->address < base_address || o->address < previous ||
            (uint64_t)o->address - base_address >= arena_size ||
            o->size > arena_size - (o->address - base_address) ||
            (o->kind != P4_COMPOSED_ZERO && o->kind != P4_COMPOSED_BYTES && o->kind != P4_COMPOSED_MISSING) ||
            ((o->kind == P4_COMPOSED_BYTES) != (o->bytes != NULL)))
            return fail(reason, capacity, "invalid Golden image object/extent/supplier");
        previous = (uint64_t)o->address + o->size;
        if (o->kind == P4_COMPOSED_MISSING && o->code_referenced &&
            (!supplier || supplier(o, context, &supplied))) {
            fprintf(stderr, "golden_composed: unsupplied %s address=0x%08x size=%u status=%s\n",
                o->name, (unsigned)o->address, (unsigned)o->size, o->status);
            ++missing;
        }
    }
    if (missing) {
        if (reason && capacity) snprintf(reason, capacity, "%zu code-referenced Golden image objects are unsupplied", missing);
        return -1;
    }
    if (reason && capacity) reason[0] = 0;
    return 0;
}
int p4_golden_composed_build(const P4GoldenComposedObject *objects, size_t count,
    void *arena, uint32_t base_address, size_t arena_size, P4GoldenComposedSupplier supplier, void *context,
    char *reason, size_t capacity)
{
    if (!arena) return fail(reason, capacity, "no Golden guest arena");
    if (p4_golden_composed_validate(objects, count, base_address, arena_size, supplier, context, reason, capacity)) return -1;
    memset(arena, 0, arena_size);
    for (size_t i = 0; i < count; ++i) {
        const P4GoldenComposedObject *o = objects + i;
        if (o->kind == P4_COMPOSED_BYTES)
            memcpy((unsigned char *)arena + (o->address - base_address), o->bytes, o->size);
        else if (o->kind == P4_COMPOSED_MISSING && supplier) {
            const unsigned char *bytes = NULL;
            if (!supplier(o, context, &bytes) && bytes)
                memcpy((unsigned char *)arena + (o->address - base_address), bytes, o->size);
        }
    }
    return 0;
}
