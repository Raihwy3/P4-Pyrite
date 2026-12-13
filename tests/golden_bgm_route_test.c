/* Golden BGM route (src/platform/golden/golden_bgm.c): synthetic HCA/ACB/AWB only. No arguments: the wave -> PS2 ADX checks on an HCA built here.
 * With arguments "<acb> <bank|-> <cue> <out.adx>" (driven by golden_bgm_route_test.py): the cue sheet route, prints the facts of the result. */
#include "../src/platform/golden/golden_bgm.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "golden_bgm_route_test:%d: %s\n", __LINE__, #x); return 1; } } while (0)

static uint16_t crc16(const uint8_t *data, size_t size)
{
    uint16_t crc = 0;
    for (size_t i = 0; i < size; ++i) {
        crc ^= (uint16_t)(data[i] << 8);
        for (int bit = 0; bit < 8; ++bit) crc = (uint16_t)((crc << 1) ^ ((crc & 0x8000) ? 0x8005 : 0));
    }
    return crc;
}
static void be16(uint8_t *p, unsigned v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void be32(uint8_t *p, uint32_t v) { be16(p, v >> 16); be16(p + 2, v & 0xFFFF); }
/* The synthetic HCA of tests/golden_audio_fixtures.py: one channel, 44.1 kHz, silent blocks, delay 128, padding 64. */
static uint8_t *make_hca(unsigned blocks, int loop, size_t *size)
{
    enum { HEAD = 96, BLOCK = 32 };
    uint8_t *out = calloc(1, HEAD + (size_t)blocks * BLOCK);
    uint8_t *p = out;
    memcpy(p, "HCA", 4); be16(p + 4, 0x200); be16(p + 6, HEAD); p += 8;
    memcpy(p, "fmt", 4); p[4] = 1; p[5] = 0; be16(p + 6, 44100); be32(p + 8, blocks); be16(p + 12, 128); be16(p + 14, 64); p += 16;
    memcpy(p, "comp", 4); be16(p + 4, BLOCK); p[6] = 1; p[7] = 15; p[8] = 1; p[9] = 0; p[10] = 1; p[11] = 1; p += 16;
    if (loop) { memcpy(p, "loop", 4); be32(p + 4, 1); be32(p + 8, blocks - 2); be16(p + 12, 0); be16(p + 14, 0); p += 16; }
    memcpy(p, "ciph", 4); be16(p + 4, 0); p += 6;
    memcpy(p, "pad", 4); p += 4;
    be16(out + HEAD - 2, crc16(out, HEAD - 2));
    for (unsigned b = 0; b < blocks; ++b) {
        uint8_t *block = out + HEAD + (size_t)b * BLOCK;
        block[0] = 0xFF; block[1] = 0xFF;
        be16(block + BLOCK - 2, crc16(block, BLOCK - 2));
    }
    *size = HEAD + (size_t)blocks * BLOCK;
    return out;
}
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static int unit(void)
{
    size_t hca_size, adx_size = 0;
    char reason[200];
    uint8_t *adx = NULL;
    uint8_t *hca = make_hca(4, 0, &hca_size);
    CHECK(hca);
    /* 4 blocks of 1024 minus delay and padding = 3904 samples */
    CHECK(!p4_golden_bgm_wave_to_adx(hca, hca_size, 0, 44100, 1, 3904, 1, 100, 3000, &adx, &adx_size, reason, sizeof reason));
    CHECK(adx[0] == 0x80 && adx[1] == 0 && adx[4] == 3 && adx[5] == 18 && adx[6] == 4 && adx[7] == 1 && adx[18] == 4);
    CHECK(rd32(adx + 8) == 44100 && rd32(adx + 12) == 3904);
    CHECK(adx[35] == 1 && rd32(adx + 40) == 96 && rd32(adx + 48) == 3008);                      /* loop [100, 3000) rounded out to whole frames */
    size_t head = (size_t)(adx[2] << 8 | adx[3]) + 4;
    CHECK(head == 0x40 && rd32(adx + 44) == head + 3 * 18 && rd32(adx + 52) == head + 94 * 18);
    uint32_t blocks = (3904 + 31) / 32;
    CHECK(adx_size >= head + (size_t)blocks * 18 + 4 && adx[head + blocks * 18] == 0x80 && adx[head + blocks * 18 + 1] == 1);   /* end marker */
    free(adx);
    /* no loop requested: no loop block; the HCA's own loop pair is taken when the cue loops without one */
    CHECK(!p4_golden_bgm_wave_to_adx(hca, hca_size, 0, 44100, 1, 3904, 0, 0, 0, &adx, &adx_size, reason, sizeof reason) && adx[35] == 0 && rd32(adx + 40) == 0);
    free(adx);
    free(hca);
    hca = make_hca(6, 1, &hca_size);
    CHECK(!p4_golden_bgm_wave_to_adx(hca, hca_size, 0, 44100, 1, 5952, 1, 0, 0, &adx, &adx_size, reason, sizeof reason) && adx[35] == 1);
    CHECK(rd32(adx + 40) / 32 * 32 == rd32(adx + 40) && rd32(adx + 48) <= 5952 && rd32(adx + 48) > rd32(adx + 40));
    free(adx);
    /* metadata that disagrees with the HCA, a bad loop, a truncated file, a too-long cue are refused */
    CHECK(p4_golden_bgm_wave_to_adx(hca, hca_size, 0, 48000, 1, 5952, 0, 0, 0, &adx, &adx_size, reason, sizeof reason) && !adx && strstr(reason, "match"));
    CHECK(p4_golden_bgm_wave_to_adx(hca, hca_size, 0, 44100, 2, 5952, 0, 0, 0, &adx, &adx_size, reason, sizeof reason) && !adx);
    CHECK(p4_golden_bgm_wave_to_adx(hca, hca_size, 0, 44100, 1, 999999, 0, 0, 0, &adx, &adx_size, reason, sizeof reason) && !adx);
    CHECK(p4_golden_bgm_wave_to_adx(hca, hca_size - 8, 0, 44100, 1, 5952, 0, 0, 0, &adx, &adx_size, reason, sizeof reason) && !adx);
    free(hca);
    /* the track table */
    CHECK(p4_golden_bgm_cue_for_track(19) == 19 && p4_golden_bgm_cue_for_track(1) == 1 && p4_golden_bgm_cue_for_track(55) == 16 && p4_golden_bgm_cue_for_track(54) == 20 && p4_golden_bgm_cue_for_track(86) == 14 && p4_golden_bgm_cue_for_track(6) == 0 && p4_golden_bgm_cue_for_track(70) == 0 && p4_golden_bgm_cue_for_track(93) == 0 && p4_golden_bgm_cue_for_track(38) == 0);
    CHECK(p4_golden_bgm_cue_for_track(0) == 0 && p4_golden_bgm_cue_for_track(49) == 0 && p4_golden_bgm_cue_for_track(60) == 0 && p4_golden_bgm_cue_for_track(116) == 0 && p4_golden_bgm_cue_for_track(1000) == 0);
    unsigned claimed = 0;
    for (unsigned t = 0; t < 116; ++t) { unsigned c = p4_golden_bgm_cue_for_track(t); CHECK(c <= 48); claimed += c != 0; }
    CHECK(claimed == 46);
    puts("golden_bgm_route_test: ok");
    return 0;
}

static uint8_t *slurp(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f || fseek(f, 0, SEEK_END)) return NULL;
    long n = ftell(f);
    rewind(f);
    uint8_t *bytes = malloc(n ? (size_t)n : 1);
    if (!bytes || fread(bytes, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(bytes); return NULL; }
    fclose(f);
    *size = (size_t)n;
    return bytes;
}
typedef struct Files { const char *acb, *bank; uint8_t *bank_bytes; size_t bank_size; } Files;
static int files_cue_sheet(void *user, uint8_t **bytes, size_t *size)
{
    Files *files = user;
    *bytes = slurp(files->acb, size);
    return *bytes ? 0 : -1;
}
static int files_bank(void *user, uint64_t offset, void *out, size_t size)
{
    Files *files = user;
    if (!files->bank_bytes || offset > files->bank_size || size > files->bank_size - offset) return -1;
    memcpy(out, files->bank_bytes + offset, size);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 1) return unit();
    if (argc != 5) return 2;
    Files files = {argv[1], argv[2], NULL, 0};
    if (strcmp(argv[2], "-")) { files.bank_bytes = slurp(argv[2], &files.bank_size); if (!files.bank_bytes) return 3; }
    P4GoldenBgmSource source = {&files, files_cue_sheet, files_bank, files.bank_size};
    char reason[200] = "";
    uint8_t *adx = NULL;
    size_t size = 0;
    int result = p4_golden_bgm_cue_to_adx(&source, (unsigned)atoi(argv[3]), &adx, &size, reason, sizeof reason);
    if (result) { printf("refused: %s\n", reason); free(files.bank_bytes); return 0; }
    FILE *out = fopen(argv[4], "wb");
    if (!out || fwrite(adx, 1, size, out) != size) return 4;
    fclose(out);
    printf("ok rate=%u channels=%u total=%u loop=%u start=%u end=%u size=%zu\n", rd32(adx + 8), adx[7], rd32(adx + 12), adx[35], rd32(adx + 40), rd32(adx + 48), size);
    free(adx);
    free(files.bank_bytes);
    return 0;
}
