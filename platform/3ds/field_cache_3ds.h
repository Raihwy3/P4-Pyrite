/* Stage 10: Optional offline native field geometry cache ("P4C3D" v1).
 *
 * Precomputed on PC by tools/models/prepare_field_3ds.py from the user's own
 * disc/override assets. Every field is validated by magic, version, record
 * bounds, and IEEE CRC32 before use; missing, stale, or malformed files fall
 * back silently to the standard runtime RenderWare path.
 */
#ifndef P4_3DS_FIELD_CACHE_H
#define P4_3DS_FIELD_CACHE_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define P4_3DS_FIELD_CACHE_MAGIC   0x44334334u /* "4C3D" little-endian */
#define P4_3DS_FIELD_CACHE_VERSION 1u
#define P4_3DS_FIELD_CACHE_MAX_RECORDS 2048u

#define P4_3DS_CACHE_FLAG_DENSE      (1u << 0)
#define P4_3DS_CACHE_FLAG_OPAQUE     (1u << 1)
#define P4_3DS_CACHE_FLAG_STATIC_OK  (1u << 2)

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t field_id;
    uint32_t room_id;
    uint32_t source_crc32;
    uint32_t record_count;
    uint32_t payload_crc32;
    uint32_t reserved;
} P4FieldCacheHeader;

typedef struct {
    uint32_t material_hash;
    uint32_t first_vertex;
    uint32_t vertex_span;
    uint32_t index_count;
    uint32_t flags;
    float bounds_lo[3];
    float bounds_hi[3];
} P4FieldCacheRecord;

static inline uint32_t p4_3ds_crc32(const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= (uint32_t)p[i];
        for (unsigned b = 0; b < 8u; ++b)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

static inline int p4_3ds_field_cache_validate(const void *buf, size_t size,
                                              P4FieldCacheHeader *out_hdr)
{
    if (!buf || size < sizeof(P4FieldCacheHeader)) return 0;
    P4FieldCacheHeader hdr;
    memcpy(&hdr, buf, sizeof(hdr));
    if (hdr.magic != P4_3DS_FIELD_CACHE_MAGIC ||
        hdr.version != P4_3DS_FIELD_CACHE_VERSION ||
        hdr.record_count > P4_3DS_FIELD_CACHE_MAX_RECORDS)
        return 0;
    const size_t payload_bytes = (size_t)hdr.record_count * sizeof(P4FieldCacheRecord);
    if (size != sizeof(P4FieldCacheHeader) + payload_bytes) return 0;
    const uint8_t *payload = (const uint8_t *)buf + sizeof(P4FieldCacheHeader);
    if (p4_3ds_crc32(payload, payload_bytes) != hdr.payload_crc32) return 0;
    for (uint32_t i = 0; i < hdr.record_count; ++i) {
        P4FieldCacheRecord rec;
        memcpy(&rec, payload + (size_t)i * sizeof(rec), sizeof(rec));
        for (unsigned k = 0; k < 3u; ++k) {
            if (!isfinite(rec.bounds_lo[k]) || !isfinite(rec.bounds_hi[k]) ||
                rec.bounds_lo[k] > rec.bounds_hi[k])
                return 0;
        }
    }
    if (out_hdr) *out_hdr = hdr;
    return 1;
}

#endif /* P4_3DS_FIELD_CACHE_H */
