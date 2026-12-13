#ifndef P4_MESH_STRIP_3DS_H
#define P4_MESH_STRIP_3DS_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Preserve winding while giving cyclic rotations the same key. */
static inline uint64_t p4_strip_triangle_key(uint32_t a, uint32_t b, uint32_t c)
{
    if (b < a && b < c) return ((uint64_t)b << 32) | ((uint64_t)c << 16) | a;
    if (c < a) return ((uint64_t)c << 32) | ((uint64_t)a << 16) | b;
    return ((uint64_t)a << 32) | ((uint64_t)b << 16) | c;
}

static int p4_strip_compare_keys(const void *lhs, const void *rhs)
{
    const uint64_t a = *(const uint64_t *)lhs, b = *(const uint64_t *)rhs;
    return (a > b) - (a < b);
}

/* Return 1 for the same ordered triangles, 2 for the same triangles in a
 * different order, or 0 if the strip cannot replace this material's list. */
static int p4_strip_matches(const uint16_t *strip, uint32_t strip_count,
                            const uint32_t *list, uint32_t list_count, uint32_t vertices)
{
    const uint32_t triangles = list_count / 3;
    if (strip_count < 3 || !triangles || list_count % 3 || vertices > UINT16_MAX + 1u)
        return 0;
    for (uint32_t i = 0; i < strip_count; ++i)
        if (strip[i] >= vertices) return 0;

    uint64_t *keys = malloc((size_t)triangles * 2 * sizeof *keys);
    if (!keys) return 0;
    uint64_t *expanded = keys + triangles;
    uint32_t expected = 0, actual = 0;
    for (uint32_t i = 0; i < list_count; i += 3) {
        const uint32_t a = list[i], b = list[i + 1], c = list[i + 2];
        if (a == b || b == c || c == a) continue;
        keys[expected++] = p4_strip_triangle_key(a, b, c);
    }
    for (uint32_t i = 0; i + 2 < strip_count; ++i) {
        const uint32_t a = strip[i], b = strip[i + 1], c = strip[i + 2];
        if (a == b || b == c || c == a) continue;
        if (actual == expected) {
            ++actual;
            break;
        }
        expanded[actual++] = !(i & 1) ? p4_strip_triangle_key(a, b, c)
                                     : p4_strip_triangle_key(b, a, c);
    }
    int result = 0;
    if (actual == expected) {
        const size_t bytes = (size_t)expected * sizeof *keys;
        if (!memcmp(keys, expanded, bytes)) {
            result = 1;
        } else {
            qsort(keys, expected, sizeof *keys, p4_strip_compare_keys);
            qsort(expanded, actual, sizeof *expanded, p4_strip_compare_keys);
            if (!memcmp(keys, expanded, bytes)) result = 2;
        }
    }
    free(keys);
    return result;
}

#endif
