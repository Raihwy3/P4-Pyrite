/* PS2 effect-pack synthesis from Golden's PAK v2 (src/platform/golden/golden_effpack.c): the container shape H_Cdvd_ParseArchive reads. */
#include "../src/platform/golden/golden_effpack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); return 1; } } while (0)

static size_t put_member(uint8_t *p, const char *name, uint32_t size, uint8_t fill)
{
    memset(p, 0, 36 + size);
    strcpy((char *)p, name);
    p[32] = (uint8_t)size; p[33] = (uint8_t)(size >> 8); p[34] = (uint8_t)(size >> 16); p[35] = (uint8_t)(size >> 24);
    memset(p + 36, fill, size);
    return 36 + size;
}
/* The model of H_Cdvd_ParseArchive kind 1: entries until a NUL-first-byte name; payload padded to 0x40. */
static int parse(const uint8_t *data, size_t size, unsigned *count, uint32_t *sizes, char names[][16], const uint8_t **payloads)
{
    size_t off = 0;
    *count = 0;
    while (off + 0x100 <= size && data[off]) {
        uint32_t n = (uint32_t)data[off + 0xFC] | (uint32_t)data[off + 0xFD] << 8 | (uint32_t)data[off + 0xFE] << 16 | (uint32_t)data[off + 0xFF] << 24;
        if (off + 0x100 + n > size) return -1;
        snprintf(names[*count], 16, "%s", (const char *)data + off);
        sizes[*count] = n; payloads[*count] = data + off + 0x100; ++*count;
        off += 0x100 + (n + 0x3F) / 0x40 * 0x40;
    }
    return off + 0x100 <= size ? 0 : -1;
}
int main(void)
{
    static uint8_t pak[4096];
    uint8_t *out = NULL;
    size_t out_size = 0, at = 4;
    char reason[160];
    const uint32_t sizes_in[3] = {64, 100, 640};
    memset(pak, 0, sizeof pak);
    pak[0] = 3;
    at += put_member(pak + at, "GENERAL_00.tmx", sizes_in[0], 0xA0);
    at += put_member(pak + at, "general_01.TMX", sizes_in[1], 0xB1);
    at += put_member(pak + at, "GENERAL_02.tmx", sizes_in[2], 0xC2);
    CHECK(!p4_golden_effpack_to_ps2(pak, at, &out, &out_size, reason, sizeof reason));
    CHECK(out_size == 0x100 + (0x100 + 64) + (0x100 + 128) + (0x100 + 640));
    unsigned count; uint32_t sizes[8]; char names[8][16]; const uint8_t *payloads[8];
    CHECK(!parse(out, out_size, &count, sizes, names, payloads) && count == 3);
    CHECK(!strcmp(names[0], "be_0001.tmx") && !strcmp(names[1], "be_0002.tmx") && !strcmp(names[2], "be_0003.tmx"));
    for (unsigned i = 0; i < 3; ++i) {
        CHECK(sizes[i] == sizes_in[i]);
        for (uint32_t b = 0; b < sizes[i]; ++b) CHECK(payloads[i][b] == (uint8_t)(0xA0 + 0x11 * i));
    }
    /* padding bytes and the terminator are zero, and the name field is NUL padded */
    CHECK(out[0x100 + 64 + 0x100 + 100] == 0 && out[out_size - 1] == 0);
    for (size_t b = out_size - 0x100; b < out_size; ++b) CHECK(out[b] == 0);
    for (size_t b = 11; b < 0xFC; ++b) CHECK(out[b] == 0);
    free(out);

    /* refusals: wrong name, out of order, trailing bytes, truncated member, count 0, count too large */
    uint8_t bad[4096];
    memcpy(bad, pak, at); memcpy(bad + 4, "GENERAL_01.tmx", 15);
    CHECK(p4_golden_effpack_to_ps2(bad, at, &out, &out_size, reason, sizeof reason) && !out && strstr(reason, "GENERAL_NN"));
    CHECK(p4_golden_effpack_to_ps2(pak, at + 1, &out, &out_size, reason, sizeof reason) && strstr(reason, "trailing"));
    CHECK(p4_golden_effpack_to_ps2(pak, at - 1, &out, &out_size, reason, sizeof reason) && strstr(reason, "past the end"));
    memcpy(bad, pak, at); bad[0] = 0;
    CHECK(p4_golden_effpack_to_ps2(bad, at, &out, &out_size, reason, sizeof reason) && strstr(reason, "count"));
    bad[0] = 200;
    CHECK(p4_golden_effpack_to_ps2(bad, at, &out, &out_size, reason, sizeof reason) && strstr(reason, "count"));
    CHECK(p4_golden_effpack_to_ps2(NULL, 0, &out, &out_size, reason, sizeof reason) && !out);
    puts("golden_effpack: ok");
    return 0;
}
