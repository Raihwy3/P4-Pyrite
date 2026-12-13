#include "p4pc/golden_image_spans.h"
#include "p4pc/content_digest.h"
#include "p4pc/hostpath.h"
#include "p4pc/golden_source.h"
#include "golden_archive_source.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(char *reason, size_t capacity, const char *message)
{
    if (reason && capacity) snprintf(reason, capacity, "%s", message);
    return -1;
}
static int digest_valid(const char *s)
{
    if (!s || strlen(s) != 64) return 0;
    for (size_t i = 0; i < 64; ++i)
        if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f'))) return 0;
    return 1;
}
static int plan_valid(const P4GoldenImageSpanPlan *p)
{
    if (!p || !p->identity || (p->source_count && !p->sources) ||
        (p->payload_count && !p->payloads) || (p->target_count && !p->targets)) return 0;
    if (!p->payload_count) return !p->source_count && !p->target_count && !p->cache_size;
    if (!p->source_count || p->cache_size > 256u * 1024u * 1024u) return 0;
    for (size_t i = 0; i < p->source_count; ++i) {
        const P4GoldenImageSpanSource *s = p->sources + i;
        if (!s->path || !s->size || !digest_valid(s->sha256)) return 0;
        if (s->kind == P4_GOLDEN_IMAGE_LOOSE_FILE) {
            if (strcmp(s->path, "P4G.exe") || s->chain_count) return 0;
        } else if (s->kind == P4_GOLDEN_IMAGE_ARCHIVE_MEMBER) {
            if ((strcmp(s->path, "data.cpk") && strcmp(s->path, "data_e.cpk")) ||
                !s->chain_count || s->chain_count > 9 || !s->chain) return 0;
            for (size_t j = 0; j < s->chain_count; ++j)
                if (!s->chain[j] || !*s->chain[j]) return 0;
        } else return 0;
    }
    size_t packed = 0;
    for (size_t i = 0; i < p->payload_count; ++i) {
        const P4GoldenImageSpanPayload *v = p->payloads + i;
        if (v->source >= p->source_count || !v->size || !digest_valid(v->sha256) ||
            v->cache_offset != packed || v->size > p->cache_size - packed) return 0;
        const P4GoldenImageSpanSource *s = p->sources + v->source;
        if (v->offset > s->size || v->size > s->size - v->offset) return 0;
        if (i && (v->source < p->payloads[i - 1].source ||
            (v->source == p->payloads[i - 1].source && v->offset < p->payloads[i - 1].offset))) return 0;
        packed += v->size;
    }
    if (packed != p->cache_size) return 0;
    uint64_t end = 0;
    for (size_t i = 0; i < p->target_count; ++i) {
        const P4GoldenImageSpanTarget *t = p->targets + i;
        if (!t->size || t->payload >= p->payload_count || t->size != p->payloads[t->payload].size ||
            t->address < end) return 0;
        end = (uint64_t)t->address + t->size;
        if (end > UINT64_C(0x100000000)) return 0;
    }
    return 1;
}
static const P4GoldenImageSpanTarget *find_target(const P4GoldenImageSpanPlan *p,
    uint32_t address, uint32_t size)
{
    if (!p || !p->targets) return NULL;
    size_t lo = 0, hi = p->target_count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (p->targets[mid].address < address) lo = mid + 1; else hi = mid;
    }
    return lo < p->target_count && p->targets[lo].address == address &&
        p->targets[lo].size == size ? p->targets + lo : NULL;
}
int p4_golden_image_spans_contains(const P4GoldenImageSpanPlan *p, uint32_t address, uint32_t size)
{ return find_target(p, address, size) != NULL; }
const uint8_t *p4_golden_image_spans_payload(const P4GoldenImageSpanCache *cache,
    size_t payload, size_t size)
{
    if (!cache || !cache->plan || !cache->table.data ||
        cache->table.size != cache->plan->cache_size ||
        payload >= cache->plan->payload_count) return NULL;
    const P4GoldenImageSpanPayload *p = cache->plan->payloads + payload;
    if (size != p->size || p->cache_offset > cache->table.size ||
        size > cache->table.size - p->cache_offset) return NULL;
    return cache->table.data + p->cache_offset;
}
const uint8_t *p4_golden_image_spans_bytes(const P4GoldenImageSpanCache *cache,
    uint32_t address, uint32_t size)
{
    if (!cache) return NULL;
    const P4GoldenImageSpanTarget *t = find_target(cache->plan, address, size);
    return t ? p4_golden_image_spans_payload(cache, t->payload, size) : NULL;
}
void p4_golden_image_spans_close(P4GoldenImageSpanCache *cache)
{
    if (!cache) return;
    p4_golden_cache_free(&cache->table, 1);
    memset(cache, 0, sizeof *cache);
}
static int payloads_valid(const P4GoldenImageSpanPlan *p, const uint8_t *data)
{
    char hex[65];
    for (size_t i = 0; i < p->payload_count; ++i) {
        const P4GoldenImageSpanPayload *v = p->payloads + i;
        p4_content_digest(data + v->cache_offset, v->size, hex);
        if (strcmp(hex, v->sha256)) return 0;
    }
    return 1;
}
/* One streaming pass verifies the complete file and fills every admitted span.
 * The executable is opaque: no PE/code decoding, relocation or instruction reads. */
static int read_loose(const char *path, const P4GoldenImageSpanSource *s,
    const P4GoldenImageSpanPayload *values, size_t count, uint8_t *out,
    char *reason, size_t capacity)
{
    FILE *f = p4_host_fopen(path, "rb");
    if (!f) return fail(reason, capacity, "cannot open pinned Golden loose source");
    P4ContentDigest digest;
    p4_content_digest_begin(&digest);
    uint8_t block[65536];
    uint64_t offset = 0;
    size_t first = 0, n;
    int bad = 0;
    while ((n = fread(block, 1, sizeof block, f)) != 0) {
        if (offset > s->size || n > s->size - offset) { bad = 1; break; }
        uint64_t end = offset + n;
        p4_content_digest_update(&digest, block, n);
        while (first < count && values[first].offset + values[first].size <= offset) ++first;
        for (size_t i = first; i < count && values[i].offset < end; ++i) {
            const P4GoldenImageSpanPayload *v = values + i;
            uint64_t start = v->offset > offset ? v->offset : offset;
            uint64_t stop = v->offset + v->size < end ? v->offset + v->size : end;
            if (stop > start) memcpy(out + v->cache_offset + (size_t)(start - v->offset),
                block + (size_t)(start - offset), (size_t)(stop - start));
        }
        offset = end;
    }
    if (ferror(f)) bad = 1;
    if (fclose(f)) bad = 1;
    char hex[65];
    p4_content_digest_end(&digest, hex);
    if (bad || offset != s->size || strcmp(hex, s->sha256))
        return fail(reason, capacity, "Golden whole loose-source size/hash mismatch");
    return 0;
}
static int read_archive(P4GoldenCpk *archive, const P4GoldenImageSpanSource *s,
    const P4GoldenImageSpanPayload *values, size_t count, uint8_t *out,
    char *reason, size_t capacity)
{
    P4GoldenCpkEntry entry;
    if (p4_golden_cpk_find(archive, s->chain[0], &entry))
        return fail(reason, capacity, "pinned Golden archive root member absent or malformed");
    uint8_t *storage = NULL;
    const uint8_t *bytes;
    size_t size;
    if (p4_golden_cpk_read(archive, &entry, &storage, &size, reason, capacity)) return -1;
    bytes = storage;
    if (p4_golden_unpack_members(s->chain[0], s->chain + 1, s->chain_count - 1,
        &storage, &bytes, &size, reason, capacity)) return -1;
    char hex[65];
    p4_content_digest(bytes, size, hex);
    if (size != s->size || strcmp(hex, s->sha256)) {
        free(storage);
        return fail(reason, capacity, "Golden terminal-member size/hash mismatch");
    }
    for (size_t i = 0; i < count; ++i) {
        const P4GoldenImageSpanPayload *v = values + i;
        memcpy(out + v->cache_offset, bytes + (size_t)v->offset, v->size);
    }
    free(storage);
    return 0;
}
static int read_sources(P4GoldenImageSpanCache *cache, const P4GoldenImageSpanPlan *p,
    const char *directory, char *reason, size_t capacity)
{
    if (!directory || !*directory)
        return fail(reason, capacity, "Golden Steam install absent for image source read");
    cache->table.name = "image-l0.bin";
    cache->table.size = p->cache_size;
    cache->table.data = malloc(p->cache_size);
    if (!cache->table.data)
        return fail(reason, capacity, "out of memory building Golden image spans");
    P4GoldenCpk archive = {0};
    const char *archive_path = NULL;
    size_t first = 0;
    int bad = 0;
    for (size_t i = 0; i < p->source_count; ++i) {
        const P4GoldenImageSpanSource *s = p->sources + i;
        size_t stop = first;
        while (stop < p->payload_count && p->payloads[stop].source == i) ++stop;
        if (first == stop) continue;
        char path[2048];
        int length = snprintf(path, sizeof path, "%s/%s", directory, s->path);
        if (length < 0 || (size_t)length >= sizeof path) {
            bad = fail(reason, capacity, "Golden source path too long"); break;
        }
        if (s->kind == P4_GOLDEN_IMAGE_LOOSE_FILE) {
            bad = read_loose(path, s, p->payloads + first, stop - first,
                cache->table.data, reason, capacity);
        } else {
            if (!archive_path || strcmp(archive_path, s->path)) {
                p4_golden_cpk_close(&archive); archive_path = NULL;
                if (p4_golden_cpk_open(&archive, path, reason, capacity)) { bad = -1; break; }
                archive_path = s->path;
            }
            bad = read_archive(&archive, s, p->payloads + first, stop - first,
                cache->table.data, reason, capacity);
        }
        if (bad) break;
        first = stop;
    }
    p4_golden_cpk_close(&archive);
    if (bad) return -1;
    if (!payloads_valid(p, cache->table.data))
        return fail(reason, capacity, "Golden complete source-span hash mismatch");
    return 0;
}
int p4_golden_image_spans_read(P4GoldenImageSpanCache *cache,
    const P4GoldenImageSpanPlan *p, const char *directory,
    char *reason, size_t capacity)
{
    if (!cache || cache->plan || cache->table.data || !plan_valid(p))
        return fail(reason, capacity, "invalid Golden Steam-span plan/cache lifetime");
    if (p->payload_count && read_sources(cache, p, directory, reason, capacity)) {
        p4_golden_image_spans_close(cache); return -1;
    }
    cache->plan = p;
    return 0;
}
int p4_golden_image_spans_open(P4GoldenImageSpanCache *cache,
    const P4GoldenImageSpanPlan *p, const P4GoldenCachePaths *paths,
    char *reason, size_t capacity)
{
    if (!cache || cache->plan || cache->table.data || !plan_valid(p) || !paths)
        return fail(reason, capacity, "invalid Golden Steam-span plan/cache lifetime");
    if (!p->payload_count) { cache->plan = p; return 0; }
    cache->table.name = "image-l0.bin";
    char key[65];
    int loaded = p4_golden_cache_load(paths, p->identity, &cache->table, 1, key, reason, capacity);
    if (loaded < 0) goto failed;
    if (!loaded) {
        if (cache->table.size != p->cache_size) {
            fail(reason, capacity, "cached Golden Steam-span extent mismatch"); goto failed;
        }
        if (!payloads_valid(p, cache->table.data)) {
            fail(reason, capacity, "cached Golden Steam-span hash mismatch"); goto failed;
        }
    } else {
        if (read_sources(cache, p, paths->install, reason, capacity)) goto failed;
        if (p4_golden_cache_store(paths, p->identity, &cache->table, 1, key, reason, capacity)) goto failed;
    }
    cache->plan = p;
    return 0;
failed:
    p4_golden_image_spans_close(cache);
    return -1;
}
