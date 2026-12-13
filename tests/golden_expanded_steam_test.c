/* Owner-PC comparison against the installed Steam build (skips without P4PC_GOLDEN_STEAM, exit 77): the R5/R7b/R8
 * declaration rows are produced from the real converted banks and compared with the install itself. Nothing from
 * the install is printed beyond counts and IDs, and nothing is written. */
#include "../src/platform/golden/golden_expanded.h"
#include "p4pc/golden_source.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %d: %s (%s)\n", __LINE__, #x, reason); return 1; } } while (0)
static uint32_t get32(const uint8_t *p)
{ return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
int main(void)
{
    const char *install = getenv("P4PC_GOLDEN_STEAM");
    char reason[256] = "";
    if (!install || !*install) { puts("golden_expanded_steam: skipped (P4PC_GOLDEN_STEAM unset)"); return 77; }
    static const P4GoldenDomainShape shape = {624, 472, 368, 2560, 256};
    P4GoldenDomainMap map;
    P4GoldenSource source; P4GoldenExtraSource extra = {0}; P4GoldenModeProjection p = {0};
    CHECK(!p4_golden_domain_map_build(&map, &shape, reason, sizeof reason));
    CHECK(!p4_golden_load(&source, install, reason, sizeof reason));
    CHECK(!p4_golden_extra_load(&extra, install, reason, sizeof reason));
    CHECK(!p4_golden_mode_project(&map, &source, &p, reason, sizeof reason));

    /* R5: the 32 Golden-only enemies are NATIVE and the MODEL1 bank covers all 368 rows. */
    uint8_t *sources = NULL; size_t sources_size = 0;
    CHECK(!p4_golden_expanded_enemy_sources(&map, &extra.tables[P4_GOLDEN_EXTRA_MODEL], &sources, &sources_size,
                                            reason, sizeof reason));
    CHECK(sources_size == 368u * 4u);
    unsigned native = 0;
    for (uint32_t id = 0; id < 368; ++id) native += get32(sources + id * 4u) == P4_ENEMY_MODEL_SOURCE_NATIVE;
    CHECK(native == 32);
    free(sources);

    /* R7b: the measured Golden item table has no Golden-only weapon: kinds 6..9 only. */
    CHECK(!p4_golden_expanded_item_models(&map, p.item_metadata.data, p.item_metadata.size, reason, sizeof reason));
    unsigned kinds[10] = {0};
    for (uint32_t id = 1536; id < 2560; ++id) {
        uint32_t kind = get32(p.item_metadata.data + (size_t)id * 68u);
        CHECK(kind < 10);
        ++kinds[kind];
    }
    CHECK(!kinds[0] && !kinds[1] && !kinds[2] && !kinds[3] && !kinds[4] && !kinds[5]);
    CHECK(kinds[6] == 256 && kinds[7] == 256 && kinds[8] == 256 && kinds[9] == 256);

    /* R8: every Golden-only name converts; each row is a bounded printable name. */
    uint8_t *text = NULL; size_t text_size = 0;
    CHECK(!p4_golden_expanded_text(&map, &p, &text, &text_size, reason, sizeof reason));
    const unsigned skills = p4_golden_domain_expanded_count(&map, P4_GOLDEN_DOMAIN_SKILL);
    CHECK(get32(text) == skills * 2u + 32u + 1024u * 2u);
    printf("golden_expanded_steam: ok (%u skills, 32 enemies, 1024 items, %u text rows, %zu bytes)\n",
           skills, get32(text), text_size);
    free(text);
    p4_golden_mode_projection_free(&p);
    p4_golden_extra_free(&extra);
    p4_golden_free(&source);
    return 0;
}
