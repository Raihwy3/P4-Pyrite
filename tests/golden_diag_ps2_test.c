/* Diagnostic PS2 executable reader (owner decision D-C): synthetic ELF images only, no retail bytes. */
#include "../src/platform/golden/golden_diag_ps2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); return 1; } } while (0)

static void p16(unsigned char *p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void p32(unsigned char *p, uint32_t v) { p16(p, v & 0xffffu); p16(p + 2, v >> 16); }
/* Two loadable segments: A at 0x00100000 (16 file bytes, 32 in memory), B at 0x00100100 (8 file bytes) plus one
 * non-loadable program header. */
static size_t build(unsigned char *out, size_t cap)
{
    memset(out, 0, cap);
    memcpy(out, "\x7f" "ELF", 4); out[4] = 1; out[5] = 1; out[6] = 1;
    p16(out + 16, 2); p16(out + 18, 8); p32(out + 20, 1);
    p32(out + 28, 52); p16(out + 42, 32); p16(out + 44, 3);
    unsigned char *ph = out + 52;
    p32(ph, 1); p32(ph + 4, 0x100); p32(ph + 8, 0x00100000u); p32(ph + 16, 16); p32(ph + 20, 32);
    ph += 32;
    p32(ph, 1); p32(ph + 4, 0x120); p32(ph + 8, 0x00100100u); p32(ph + 16, 8); p32(ph + 20, 8);
    ph += 32;
    p32(ph, 0x70000000u);
    for (unsigned i = 0; i < 16; ++i) out[0x100 + i] = (unsigned char)(0xA0 + i);
    for (unsigned i = 0; i < 8; ++i) out[0x120 + i] = (unsigned char)(0xB0 + i);
    return 0x128;
}
int main(void)
{
    unsigned char elf[0x200];
    size_t size = build(elf, sizeof elf);
    P4GoldenDiagPs2 image;
    char reason[128];
    CHECK(!p4_golden_diag_ps2_parse(&image, elf, size, reason, sizeof reason));
    CHECK(image.base == 0x00100000u && image.span == 0x108u && image.segment_count == 2);
    const unsigned char *a = p4_golden_diag_ps2_bytes(&image, 0x00100004u, 4);
    CHECK(a && a[0] == 0xA4 && a[3] == 0xA7);
    const unsigned char *bss = p4_golden_diag_ps2_bytes(&image, 0x00100010u, 16);   /* zero-initialized tail of A */
    CHECK(bss && !bss[0] && !bss[15]);
    const unsigned char *edge = p4_golden_diag_ps2_bytes(&image, 0x00100008u, 24);  /* file part + bss, still segment A */
    CHECK(edge && edge[0] == 0xA8 && edge[8] == 0 && edge[23] == 0);
    CHECK(!p4_golden_diag_ps2_bytes(&image, 0x00100018u, 16));   /* crosses the end of A */
    CHECK(!p4_golden_diag_ps2_bytes(&image, 0x00100020u, 4));    /* gap between the segments */
    CHECK(!p4_golden_diag_ps2_bytes(&image, 0x000fffffu, 2));    /* starts before the image */
    const unsigned char *b = p4_golden_diag_ps2_bytes(&image, 0x00100100u, 8);
    CHECK(b && b[0] == 0xB0 && b[7] == 0xB7);
    CHECK(!p4_golden_diag_ps2_bytes(&image, 0x00100100u, 9));
    CHECK(!p4_golden_diag_ps2_bytes(&image, 0x00100100u, 0));
    CHECK(!p4_golden_diag_ps2_bytes(&image, 0xfffffffcu, 8));    /* wraps */
    p4_golden_diag_ps2_free(&image);
    CHECK(!image.flat && !p4_golden_diag_ps2_bytes(&image, 0x00100000u, 4));

    /* Refusals. */
    unsigned char bad[0x200];
    memcpy(bad, elf, sizeof bad); bad[1] = 'X';
    CHECK(p4_golden_diag_ps2_parse(&image, bad, size, reason, sizeof reason) && !image.flat);
    memcpy(bad, elf, sizeof bad); p16(bad + 18, 3);              /* not MIPS */
    CHECK(p4_golden_diag_ps2_parse(&image, bad, size, reason, sizeof reason));
    memcpy(bad, elf, sizeof bad); bad[5] = 2;                    /* big endian */
    CHECK(p4_golden_diag_ps2_parse(&image, bad, size, reason, sizeof reason));
    CHECK(p4_golden_diag_ps2_parse(&image, elf, 40, reason, sizeof reason));
    CHECK(p4_golden_diag_ps2_parse(&image, elf, 0x110, reason, sizeof reason));   /* segment A's file part ends past the file */
    memcpy(bad, elf, sizeof bad); p32(bad + 52 + 20, 8);          /* memsz below filesz */
    CHECK(p4_golden_diag_ps2_parse(&image, bad, size, reason, sizeof reason));
    memcpy(bad, elf, sizeof bad); p32(bad + 52 + 8, 0xfffffff0u); /* wraps the address space */
    CHECK(p4_golden_diag_ps2_parse(&image, bad, size, reason, sizeof reason));
    memcpy(bad, elf, sizeof bad); p32(bad + 52 + 32 + 8, 0x20000000u); p32(bad + 52 + 32 + 20, 8); /* span far above the maximum */
    CHECK(p4_golden_diag_ps2_parse(&image, bad, size, reason, sizeof reason));
    memcpy(bad, elf, sizeof bad); p32(bad + 28, 0x1000);         /* program headers outside the file */
    CHECK(p4_golden_diag_ps2_parse(&image, bad, size, reason, sizeof reason));
    memcpy(bad, elf, sizeof bad); p32(bad + 52, 0); p32(bad + 52 + 32, 0);   /* no loadable segment */
    CHECK(p4_golden_diag_ps2_parse(&image, bad, size, reason, sizeof reason));

    /* File loading, including a missing file. */
    const char *path = "golden_diag_ps2_test.tmp";
    FILE *f = fopen(path, "wb");
    CHECK(f && fwrite(elf, 1, size, f) == size);
    fclose(f);
    CHECK(!p4_golden_diag_ps2_load(&image, path, reason, sizeof reason));
    CHECK(p4_golden_diag_ps2_bytes(&image, 0x00100000u, 16));
    p4_golden_diag_ps2_free(&image);
    remove(path);
    CHECK(p4_golden_diag_ps2_load(&image, "golden_diag_ps2_missing.tmp", reason, sizeof reason));
    CHECK(p4_golden_diag_ps2_load(&image, "", reason, sizeof reason));
    return 0;
}
