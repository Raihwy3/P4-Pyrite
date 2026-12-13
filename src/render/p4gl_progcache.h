/* The program binary cache's pure parts: the cache key and the file container (docs/platform/performance.md; the GL calls and the files are in p4gl_gl.c).
 *
 * A cached program is valid only for the driver that produced it and for exactly the shader text it was built from, so the key is a 128-bit hash of the driver's
 * identity strings and every piece of source text given to both stages (header, probe defines, body), each piece length-prefixed so that moving a byte from one
 * piece to the next changes the key. The file carries its own key, the binary's format code and length and a hash of the binary: a file that does not match all of
 * them is not handed to the driver (a corrupt binary can crash a driver; the program is built from source instead). */
#ifndef P4GL_PROGCACHE_H
#define P4GL_PROGCACHE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct P4ProgKey {
    uint64_t a, b;
} P4ProgKey;

enum { P4_PROGBLOB_HEADER = 48, P4_PROGBLOB_VERSION = 1 };

static inline uint64_t p4gl_progcache_fnv(uint64_t h, const void *data, size_t n)
{
    const uint8_t *p = (const uint8_t *)data;

    for (size_t i = 0; i < n; i++) {
        h = (h ^ p[i]) * 0x100000001b3ull;
    }
    return h;
}

static inline void p4gl_progkey_init(P4ProgKey *k)
{
    k->a = 0xcbf29ce484222325ull;
    k->b = 0x84222325cbf29ce4ull ^ 0x9e3779b97f4a7c15ull;
}

/* Adds one piece (length first, then the bytes); the two halves start from different states, so a collision needs both to agree. */
static inline void p4gl_progkey_add(P4ProgKey *k, const void *data, size_t n)
{
    const uint64_t len = (uint64_t)n;

    k->a = p4gl_progcache_fnv(p4gl_progcache_fnv(k->a, &len, sizeof len), data, n);
    k->b = p4gl_progcache_fnv(p4gl_progcache_fnv(k->b ^ 0xff51afd7ed558ccdull, &len, sizeof len), data, n);
}

static inline void p4gl_progkey_hex(const P4ProgKey *k, char out[33])
{
    static const char digits[] = "0123456789abcdef";

    for (int i = 0; i < 16; i++) {
        out[i] = digits[(k->a >> (60 - 4 * i)) & 15u];
        out[16 + i] = digits[(k->b >> (60 - 4 * i)) & 15u];
    }
    out[32] = '\0';
}

static inline void p4gl_progblob_put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static inline uint32_t p4gl_progblob_get32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static inline void p4gl_progblob_put64(uint8_t *p, uint64_t v)
{
    p4gl_progblob_put32(p, (uint32_t)v);
    p4gl_progblob_put32(p + 4, (uint32_t)(v >> 32));
}

static inline uint64_t p4gl_progblob_get64(const uint8_t *p)
{
    return (uint64_t)p4gl_progblob_get32(p) | (uint64_t)p4gl_progblob_get32(p + 4) << 32;
}

/* The header of a cache file for a binary of `length` bytes (format = the driver's binary format code). */
static inline void p4gl_progblob_header(uint8_t out[P4_PROGBLOB_HEADER], const P4ProgKey *key, uint32_t format, const void *binary, size_t length)
{
    memcpy(out, "P4PB", 4);
    p4gl_progblob_put32(out + 4, P4_PROGBLOB_VERSION);
    p4gl_progblob_put32(out + 8, format);
    p4gl_progblob_put32(out + 12, (uint32_t)length);
    p4gl_progblob_put64(out + 16, key->a);
    p4gl_progblob_put64(out + 24, key->b);
    p4gl_progblob_put64(out + 32, p4gl_progcache_fnv(0xcbf29ce484222325ull, binary, length));
    memset(out + 40, 0, 8);
}

/* 1 when `file` (size bytes) is a well-formed cache file for `key`: sets *format and points *binary at the binary inside it. */
static inline int p4gl_progblob_check(const uint8_t *file, size_t size, const P4ProgKey *key, uint32_t *format, const uint8_t **binary, size_t *length)
{
    size_t n;

    if (file == NULL || size < P4_PROGBLOB_HEADER || memcmp(file, "P4PB", 4) != 0 || p4gl_progblob_get32(file + 4) != P4_PROGBLOB_VERSION) {
        return 0;
    }
    n = p4gl_progblob_get32(file + 12);
    if (n == 0 || n != size - P4_PROGBLOB_HEADER || p4gl_progblob_get64(file + 16) != key->a || p4gl_progblob_get64(file + 24) != key->b
        || p4gl_progblob_get64(file + 32) != p4gl_progcache_fnv(0xcbf29ce484222325ull, file + P4_PROGBLOB_HEADER, n)) {
        return 0;
    }
    *format = p4gl_progblob_get32(file + 8);
    *binary = file + P4_PROGBLOB_HEADER;
    *length = n;
    return 1;
}

#endif
