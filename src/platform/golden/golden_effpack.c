#include "golden_effpack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MEMBERS 64u
#define PS2_NAME 0xFCu
#define PS2_HEADER 0x100u

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static int refuse(char *reason, size_t capacity, const char *text)
{
    if (reason && capacity) snprintf(reason, capacity, "%s", text);
    return -1;
}
static int name_is(const uint8_t *name, unsigned index)
{
    char want[32];
    snprintf(want, sizeof want, "GENERAL_%02u.tmx", index);
    for (size_t i = 0; i < 32; ++i) {
        char c = (char)name[i];
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        char w = want[i];
        if (w >= 'a' && w <= 'z') w = (char)(w - 32);
        if (c != w) return 0;
        if (!w) return 1;
    }
    return 0;
}
int p4_golden_effpack_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!pak2 || !out || !out_size || size < 4) return refuse(reason, capacity, "effect pack: missing or truncated");
    uint32_t count = rd32(pak2);
    if (!count || count > MAX_MEMBERS) return refuse(reason, capacity, "effect pack: member count out of range");
    size_t total = PS2_HEADER, offset = 4;
    for (uint32_t i = 0; i < count; ++i) {
        if (size - offset < 36 || !name_is(pak2 + offset, i)) return refuse(reason, capacity, "effect pack: member name or header is not GENERAL_NN.tmx in order");
        uint32_t payload = rd32(pak2 + offset + 32);
        if (payload > size - offset - 36) return refuse(reason, capacity, "effect pack: member runs past the end");
        total += PS2_HEADER + ((size_t)payload + 0x3F) / 0x40 * 0x40;
        offset += 36 + payload;
    }
    if (offset != size) return refuse(reason, capacity, "effect pack: trailing bytes after the last member");
    uint8_t *pack = calloc(1, total);
    if (!pack) return refuse(reason, capacity, "effect pack: out of memory");
    size_t at = 0;
    offset = 4;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t payload = rd32(pak2 + offset + 32);
        char name[PS2_NAME];
        snprintf(name, sizeof name, "be_%04u.tmx", (unsigned)(i + 1));
        memcpy(pack + at, name, strlen(name));
        pack[at + PS2_NAME] = (uint8_t)payload; pack[at + PS2_NAME + 1] = (uint8_t)(payload >> 8);
        pack[at + PS2_NAME + 2] = (uint8_t)(payload >> 16); pack[at + PS2_NAME + 3] = (uint8_t)(payload >> 24);
        memcpy(pack + at + PS2_HEADER, pak2 + offset + 36, payload);
        at += PS2_HEADER + ((size_t)payload + 0x3F) / 0x40 * 0x40;
        offset += 36 + payload;
    }
    /* the explicit all-zero terminator entry is the trailing PS2_HEADER bytes calloc already zeroed */
    *out = pack; *out_size = total;
    return 0;
}
