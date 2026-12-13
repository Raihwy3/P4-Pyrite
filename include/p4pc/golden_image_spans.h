/* Source metadata only. Steam-derived bytes live exclusively in the user cache. */
#ifndef P4PC_GOLDEN_IMAGE_SPANS_H
#define P4PC_GOLDEN_IMAGE_SPANS_H
#include "p4pc/golden_cache.h"
#include <stdint.h>

typedef enum P4GoldenImageSourceKind {
    P4_GOLDEN_IMAGE_LOOSE_FILE, P4_GOLDEN_IMAGE_ARCHIVE_MEMBER
} P4GoldenImageSourceKind;
typedef struct P4GoldenImageSpanSource {
    P4GoldenImageSourceKind kind;
    const char *path;
    const char *const *chain;
    size_t chain_count;
    uint64_t size;
    const char *sha256; /* whole loose file or decompressed terminal member */
} P4GoldenImageSpanSource;
typedef struct P4GoldenImageSpanPayload {
    size_t source;
    uint64_t offset;
    size_t size, cache_offset;
    const char *sha256;
} P4GoldenImageSpanPayload;
typedef struct P4GoldenImageSpanTarget {
    uint32_t address, size;
    size_t payload;
} P4GoldenImageSpanTarget;
typedef struct P4GoldenImageSpanPlan {
    const P4GoldenImageSpanSource *sources;
    size_t source_count;
    /* Payloads sorted by source, then raw offset; cache offsets packed. */
    const P4GoldenImageSpanPayload *payloads;
    size_t payload_count, cache_size;
    /* Optional guest targets, sorted/nonoverlapping with complete extents.
     * Native-only plans have payloads but no guest targets. */
    const P4GoldenImageSpanTarget *targets;
    size_t target_count;
    const P4GoldenCacheIdentity *identity;
} P4GoldenImageSpanPlan;
typedef struct P4GoldenImageSpanCache {
    const P4GoldenImageSpanPlan *plan;
    P4GoldenCacheTable table;
} P4GoldenImageSpanCache;
/* cache must be zero-initialized; close it before reuse. Cold build verifies
 * every full offset domain and every span before atomic cache publication.
 * Warm reads reverify each span against the compiled plan. Cache paths use
 * the existing private Golden cache format/containment rules. */
int p4_golden_image_spans_open(P4GoldenImageSpanCache *cache, const P4GoldenImageSpanPlan *plan,
    const P4GoldenCachePaths *paths, char *reason, size_t capacity);
/* Read-only qualification: verify all source domains and payloads into owned
 * memory without reading or writing a disk cache. Close before reuse. */
int p4_golden_image_spans_read(P4GoldenImageSpanCache *cache, const P4GoldenImageSpanPlan *plan,
    const char *directory, char *reason, size_t capacity);
void p4_golden_image_spans_close(P4GoldenImageSpanCache *cache);
/* Plan membership alone is not byte availability or permission to publish. */
int p4_golden_image_spans_contains(const P4GoldenImageSpanPlan *plan, uint32_t address, uint32_t size);
const uint8_t *p4_golden_image_spans_bytes(const P4GoldenImageSpanCache *cache, uint32_t address, uint32_t size);
/* Exact-size access to an opened, hash-verified payload, including native-only
 * plans with no guest targets. This is source transport, not an M6 publication
 * seal: native consumers still require their owning typed binder transaction. */
const uint8_t *p4_golden_image_spans_payload(const P4GoldenImageSpanCache *cache,
    size_t payload, size_t size);
#endif
