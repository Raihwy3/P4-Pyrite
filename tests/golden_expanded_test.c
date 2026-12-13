/* Synthetic Golden-shaped banks: the R5/R7b/R8 declaration rows. No game data. */
#include "../src/platform/golden/golden_expanded.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %d: %s (%s)\n", __LINE__, #x, reason); return 1; } } while (0)
static uint8_t model0[11 * 382], model1[368 * 232], model2[256 * 88];
static uint8_t skill_names[624 * 23], enemy_names[368 * 21], item_names[2560 * 24], item_rows[2560 * 68];
static uint32_t get32(const uint8_t *p)
{ return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void name(uint8_t *bank, unsigned width, unsigned id, const char *text)
{ memset(bank + (size_t)id * width, 0, width); strcpy((char *)bank + (size_t)id * width, text); }
int main(void)
{
    char reason[192] = "";
    const P4GoldenDomainShape shape = {624, 472, 368, 2560, 256};
    P4GoldenDomainMap map;
    CHECK(!p4_golden_domain_map_build(&map, &shape, reason, sizeof reason));
    P4GoldenExtraTable model = {0};
    model.span_count = 3;
    model.spans[0] = (P4GoldenSpan){model0, sizeof model0};
    model.spans[1] = (P4GoldenSpan){model1, sizeof model1};
    model.spans[2] = (P4GoldenSpan){model2, sizeof model2};

    /* R5: retail rows name themselves, every Golden-only enemy is NATIVE. */
    uint8_t *sources = NULL; size_t sources_size = 0;
    CHECK(!p4_golden_expanded_enemy_sources(&map, &model, &sources, &sources_size, reason, sizeof reason));
    CHECK(sources && sources_size == 368u * 4u);
    for (uint32_t id = 0; id < 368; ++id)
        CHECK(get32(sources + id * 4u) == (id < 336 ? id : P4_ENEMY_MODEL_SOURCE_NATIVE));
    free(sources);
    model.spans[1].size -= 232;
    sources = NULL;
    CHECK(p4_golden_expanded_enemy_sources(&map, &model, &sources, &sources_size, reason, sizeof reason) == -1);
    CHECK(!sources && strstr(reason, "MODEL1"));
    model.spans[1].size += 232;
    model.span_count = 2;
    CHECK(p4_golden_expanded_enemy_sources(&map, &model, &sources, &sources_size, reason, sizeof reason) == -1);
    model.span_count = 3;

    /* R7b: no Golden-only weapon may exist; the first one is named. */
    for (uint32_t id = 0; id < 2560; ++id) item_rows[id * 68u] = (uint8_t)(id < 1536 ? id / 256u : 6u + id % 4u);
    CHECK(!p4_golden_expanded_item_models(&map, item_rows, sizeof item_rows, reason, sizeof reason));
    item_rows[1600u * 68u] = 0;
    CHECK(p4_golden_expanded_item_models(&map, item_rows, sizeof item_rows, reason, sizeof reason) == -1);
    CHECK(strstr(reason, "1600") && strstr(reason, "R7b"));
    item_rows[1600u * 68u] = 6;
    CHECK(p4_golden_expanded_item_models(&map, item_rows, sizeof item_rows - 68u, reason, sizeof reason) == -1);
    CHECK(p4_golden_expanded_item_models(&map, NULL, sizeof item_rows, reason, sizeof reason) == -1);

    /* R8: names and empty descriptions of every Golden-only skill, enemy and item. */
    P4GoldenModeProjection p = {0};
    p.skill_names = (P4GoldenModeBytes){skill_names, sizeof skill_names};
    p.enemy_names = (P4GoldenModeBytes){enemy_names, sizeof enemy_names};
    p.item_names = (P4GoldenModeBytes){item_names, sizeof item_names};
    for (unsigned i = 0; i < 624; ++i) { char n[24]; snprintf(n, sizeof n, "Skill %u", i); name(skill_names, 23, i, n); }
    for (unsigned i = 0; i < 368; ++i) { char n[24]; snprintf(n, sizeof n, "Foe %u", i); name(enemy_names, 21, i, n); }
    for (unsigned i = 0; i < 2560; ++i) { char n[24]; snprintf(n, sizeof n, "Thing %u", i); name(item_names, 24, i, n); }
    uint8_t *text = NULL; size_t text_size = 0;
    CHECK(!p4_golden_expanded_text(&map, &p, &text, &text_size, reason, sizeof reason));
    const unsigned skills = p4_golden_domain_expanded_count(&map, P4_GOLDEN_DOMAIN_SKILL);
    const unsigned rows = get32(text);
    CHECK(skills && rows == skills * 2u + 32u + 1024u * 2u);
    {
        size_t offset = 4; unsigned names[4] = {0}, descriptions[4] = {0};
        for (unsigned i = 0; i < rows; ++i) {
            CHECK(offset + 16 <= text_size);
            const unsigned table = get32(text + offset), id = get32(text + offset + 4);
            const unsigned role = get32(text + offset + 8), size = get32(text + offset + 12);
            offset += 16;
            CHECK(table < 4 && table != P4_TEXT_PERSONA && role < 2 && size && offset + size <= text_size &&
                  !text[offset + size - 1]);
            if (role) { CHECK(size == 1); ++descriptions[table]; }
            else {
                char want[24];
                snprintf(want, sizeof want, "%s %u", table == P4_TEXT_ITEM ? "Thing" :
                         table == P4_TEXT_SKILL ? "Skill" : "Foe", id);
                CHECK(!strcmp((const char *)text + offset, want) && size == strlen(want) + 1u);
                ++names[table];
            }
            offset += size;
        }
        CHECK(offset == text_size);
        CHECK(names[P4_TEXT_ITEM] == 1024 && descriptions[P4_TEXT_ITEM] == 1024);
        CHECK(names[P4_TEXT_SKILL] == skills && descriptions[P4_TEXT_SKILL] == skills);
        CHECK(names[P4_TEXT_ENEMY] == 32 && !descriptions[P4_TEXT_ENEMY]);
    }
    free(text);

    /* A name that is empty, unterminated or not printable ASCII refuses by ID. */
    name(enemy_names, 21, 340, "");
    CHECK(p4_golden_expanded_text(&map, &p, &text, &text_size, reason, sizeof reason) == -1 && strstr(reason, "340"));
    name(enemy_names, 21, 340, "Foe 340");
    memset(item_names + 1700u * 24u, 'A', 24);
    CHECK(p4_golden_expanded_text(&map, &p, &text, &text_size, reason, sizeof reason) == -1 && strstr(reason, "1700"));
    name(item_names, 24, 1700, "Thing 1700");
    item_names[1701u * 24u] = 0x01;
    CHECK(p4_golden_expanded_text(&map, &p, &text, &text_size, reason, sizeof reason) == -1 && strstr(reason, "1701"));
    name(item_names, 24, 1701, "Thing 1701");
    p.enemy_names.size = 367u * 21u;
    CHECK(p4_golden_expanded_text(&map, &p, &text, &text_size, reason, sizeof reason) == -1 && strstr(reason, "367"));
    p.enemy_names.size = 368u * 21u;
    p.item_names.data = NULL;
    CHECK(p4_golden_expanded_text(&map, &p, &text, &text_size, reason, sizeof reason) == -1);
    puts("golden_expanded: ok");
    return 0;
}
