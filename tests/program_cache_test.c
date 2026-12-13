/* The program binary cache's key and file container (src/render/p4gl_progcache.h): the key depends on every byte and on where the piece boundaries are, and a cache
 * file is accepted only whole and for its own key (a truncated, flipped, wrong-key or wrong-version file is refused before a driver sees it). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "p4gl_progcache.h"

static int bad;

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "program_cache: FAIL line %d: %s\n", __LINE__, #c); bad++; } } while (0)

static P4ProgKey key_of(const char *const *pieces, int n)
{
    P4ProgKey k;

    p4gl_progkey_init(&k);
    for (int i = 0; i < n; i++) {
        p4gl_progkey_add(&k, pieces[i], strlen(pieces[i]));
    }
    return k;
}

static int same(P4ProgKey x, P4ProgKey y)
{
    return x.a == y.a && x.b == y.b;
}

int main(void)
{
    const char *base[] = {"OpenGL ES 3.2", "Adreno (TM) 650", "#version 300 es\n", "void main(){}\n"};
    const char *shifted[] = {"OpenGL ES 3.2", "Adreno (TM) 650", "#version 300 es", "\nvoid main(){}\n"};
    const char *other[] = {"OpenGL ES 3.2", "Adreno (TM) 660", "#version 300 es\n", "void main(){}\n"};
    const char *more[] = {"OpenGL ES 3.2", "Adreno (TM) 650", "#version 300 es\n", "void main(){}\n", ""};
    const P4ProgKey k = key_of(base, 4);
    char hex[33], hex2[33];
    uint8_t bin[300], file[P4_PROGBLOB_HEADER + 300];
    uint32_t format = 0;
    const uint8_t *out = NULL;
    size_t length = 0;

    CHECK(same(k, key_of(base, 4)));
    CHECK(!same(k, key_of(shifted, 4)));
    CHECK(!same(k, key_of(other, 4)));
    CHECK(!same(k, key_of(more, 5)));
    /* every byte of every piece matters */
    for (int piece = 0; piece < 4; piece++) {
        char copy[64];
        const char *mod[4];

        for (size_t i = 0; i < strlen(base[piece]); i++) {
            snprintf(copy, sizeof copy, "%s", base[piece]);
            copy[i] ^= 1;
            memcpy(mod, base, sizeof mod);
            mod[piece] = copy;
            CHECK(!same(k, key_of(mod, 4)));
        }
    }
    p4gl_progkey_hex(&k, hex);
    p4gl_progkey_hex(&k, hex2);
    CHECK(strlen(hex) == 32 && strcmp(hex, hex2) == 0);
    for (int i = 0; i < 32; i++) {
        CHECK((hex[i] >= '0' && hex[i] <= '9') || (hex[i] >= 'a' && hex[i] <= 'f'));
    }

    for (size_t i = 0; i < sizeof bin; i++) {
        bin[i] = (uint8_t)(i * 7 + 3);
    }
    p4gl_progblob_header(file, &k, 0x8E21u, bin, sizeof bin);
    memcpy(file + P4_PROGBLOB_HEADER, bin, sizeof bin);
    CHECK(p4gl_progblob_check(file, sizeof file, &k, &format, &out, &length));
    CHECK(format == 0x8E21u && length == sizeof bin && out == file + P4_PROGBLOB_HEADER && memcmp(out, bin, sizeof bin) == 0);
    CHECK(!p4gl_progblob_check(file, sizeof file, &(P4ProgKey){k.a, k.b ^ 1}, &format, &out, &length));
    CHECK(!p4gl_progblob_check(file, sizeof file - 1, &k, &format, &out, &length));
    CHECK(!p4gl_progblob_check(file, P4_PROGBLOB_HEADER - 1, &k, &format, &out, &length));
    CHECK(!p4gl_progblob_check(NULL, 0, &k, &format, &out, &length));
    /* a flipped bit anywhere in the file is refused (the unused header bytes are the only free ones) */
    for (size_t i = 0; i < sizeof file; i++) {
        uint8_t saved = file[i];

        file[i] ^= 0x10;
        if (i < 40 || i >= P4_PROGBLOB_HEADER) {
            CHECK(!p4gl_progblob_check(file, sizeof file, &k, &format, &out, &length) || (i >= 8 && i < 12));
        }
        file[i] = saved;
    }
    CHECK(p4gl_progblob_check(file, sizeof file, &k, &format, &out, &length));
    if (bad == 0) {
        printf("program_cache: ok\n");
    }
    return bad != 0;
}
