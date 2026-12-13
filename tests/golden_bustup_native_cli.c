/* Bust-up converter (src/platform/golden/golden_bustup.c): `cli <in.bin> <out.bin> <character> <suffix>` converts a Golden bust-up file and writes the PS2 BIN;
 * tests/golden_bustup_native_test.py compares the bytes with the reference of tests/golden_bustup.py. Without arguments: the transform table and the refusals. */
#include "golden_bustup.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "golden_bustup_native: check failed: %s (line %d)\n", #c, __LINE__); return 1; } } while (0)

static uint8_t *slurp(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    uint8_t *b;
    long n;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    b = malloc(n > 0 ? (size_t)n : 1);
    if (!b || fread(b, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(b); return NULL; }
    fclose(f);
    *size = (size_t)n;
    return b;
}
int main(int argc, char **argv)
{
    char reason[160];
    if (argc == 5) {
        size_t size = 0, out_size = 0;
        uint8_t *in = slurp(argv[1], &size), *out = NULL;
        CHECK(in);
        const int rc = p4_golden_bustup_to_ps2(in, size, (unsigned)atoi(argv[3]), argv[4], &out, &out_size, reason, sizeof reason);
        if (rc) { fprintf(stderr, "converter refused (%d): %s\n", rc, rc < 0 ? reason : "not a 1024 x 1024 RGBA32 body"); return rc < 0 ? 2 : 3; }
        /* the converted file goes to stdout as hex (a path argument is not portable between the Windows runner and the host under Wine) */
        for (size_t i = 0; i < out_size; ++i) printf("%02x", out[i]);
        printf("\nok %lu\n", (unsigned long)out_size);
        free(out); free(in);
        return 0;
    }
    double s;
    int tx, ty;
    p4_golden_bustup_transform(33, &s, &tx, &ty);
    CHECK(s > 0.3999 && s < 0.4001 && tx == 57 && ty == -41);
    p4_golden_bustup_transform(50, &s, &tx, &ty);
    CHECK(s > 0.4199 && s < 0.4201 && tx == 62 && ty == -59);
    p4_golden_bustup_transform(1, &s, &tx, &ty);                                  /* no row: the default */
    CHECK(s > 0.3949 && s < 0.3951 && tx == 57 && ty == -40);
    p4_golden_bustup_transform(27, &s, &tx, &ty);
    CHECK(s > 0.3949 && s < 0.3951 && tx == 57 && ty == -40);
    uint8_t *out = NULL;
    size_t out_size = 0;
    uint8_t tiny[8] = {0};
    CHECK(p4_golden_bustup_to_ps2(tiny, sizeof tiny, 33, "33_1_0", &out, &out_size, reason, sizeof reason) < 0 && !out);
    puts("golden_bustup_native: ok");
    return 0;
}
