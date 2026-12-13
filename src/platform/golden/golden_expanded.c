/* Declaration rows for Golden-only enemies, items and skills (R5, R7b, R8). */
#include "golden_expanded.h"
#include "p4pc/game_enemies.h"
#include "p4pc/game_items_native.h"
#include "p4pc/game_text.h"
#include "p4pc/golden_names_native.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(char *reason, size_t capacity, const char *format, unsigned value)
{
    if (reason && capacity) snprintf(reason, capacity, format, value);
    return -1;
}
static void put32(uint8_t *p, uint32_t n)
{ p[0] = (uint8_t)n; p[1] = (uint8_t)(n >> 8); p[2] = (uint8_t)(n >> 16); p[3] = (uint8_t)(n >> 24); }
static uint32_t get32(const uint8_t *p)
{ return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

int p4_golden_expanded_enemy_sources(const P4GoldenDomainMap *map, const P4GoldenExtraTable *model,
                                     uint8_t **sources, size_t *sources_size, char *reason, size_t capacity)
{
    if (!map || !model || !sources || !sources_size || map->shape.enemies <= P4_ENEMY_RETAIL_ROWS ||
        model->span_count != 3 || !model->spans[1].bytes ||
        model->spans[1].size != (size_t)map->shape.enemies * P4_ENEMY_MODEL_SIZE)
        return fail(reason, capacity, "Golden MODEL1 enemy rows do not cover the enemy domain (%u)", 0);
    size_t size = (size_t)map->shape.enemies * 4u;
    uint8_t *out = calloc(1, size);
    if (!out) return fail(reason, capacity, "cannot allocate Golden enemy model sources (%u)", 0);
    for (uint32_t id = 0; id < map->shape.enemies; ++id)
        put32(out + (size_t)id * 4u, id < P4_ENEMY_RETAIL_ROWS ? id : P4_ENEMY_MODEL_SOURCE_NATIVE);
    *sources = out; *sources_size = size;
    return 0;
}
int p4_golden_expanded_item_models(const P4GoldenDomainMap *map, const uint8_t *item_metadata, size_t size,
                                   char *reason, size_t capacity)
{
    if (!map || !item_metadata || map->shape.items < P4_ITEM_RETAIL_COUNT ||
        size != (size_t)map->shape.items * P4_ITEM_ROW_SIZE)
        return fail(reason, capacity, "Golden item rows do not cover the item domain (%u)", 0);
    for (uint32_t id = P4_ITEM_RETAIL_COUNT; id < map->shape.items; ++id)
        if (!get32(item_metadata + (size_t)id * P4_ITEM_ROW_SIZE))
            return fail(reason, capacity, "Golden-only weapon %u has no model mapping (R7b)", id);
    return 0;
}

typedef struct Text { uint8_t *data; size_t size, capacity; uint32_t rows; } Text;
static int grow(Text *t, size_t extra)
{
    if (extra > SIZE_MAX - t->size) return -1;
    if (t->size + extra > t->capacity) {
        size_t capacity = t->capacity ? t->capacity : 4096u;
        while (capacity < t->size + extra) capacity *= 2u;
        uint8_t *data = realloc(t->data, capacity);
        if (!data) return -1;
        t->data = data; t->capacity = capacity;
    }
    return 0;
}
static int row(Text *t, uint32_t table, uint32_t id, uint32_t role, const uint8_t *bytes, size_t size)
{
    if (grow(t, 16u + size)) return -1;
    uint8_t *p = t->data + t->size;
    put32(p, table); put32(p + 4, id); put32(p + 8, role); put32(p + 12, (uint32_t)size);
    memcpy(p + 16, bytes, size);
    t->size += 16u + size; ++t->rows;
    return 0;
}
/* A fixed-width, NUL-terminated and zero-padded name of at least one printable ASCII character. */
static int name_row(Text *t, uint32_t table, uint32_t id, const uint8_t *bank, size_t bank_size, unsigned width,
                    const P4TextProfile *profile, char *reason, size_t capacity)
{
    if ((size_t)(id + 1u) * width > bank_size)
        return fail(reason, capacity, "Golden name bank does not reach expanded ID %u (R8)", id);
    const uint8_t *name = bank + (size_t)id * width;
    size_t length = 0;
    while (length < width && name[length]) ++length;
    if (length == width || !length)
        return fail(reason, capacity, "Golden expanded name %u is empty or unterminated (R8)", id);
    for (size_t i = 0; i < length; ++i)
        if (name[i] < 0x20 || name[i] > 0x7e)
            return fail(reason, capacity, "Golden expanded name %u is not printable ASCII (R8)", id);
    if (p4_game_tables_text_validate(profile, P4_TEXT_NAME, name, length + 1u))
        return fail(reason, capacity, "Golden expanded name %u is refused by the text registry (R8)", id);
    return row(t, table, id, P4_TEXT_NAME, name, length + 1u) ?
        fail(reason, capacity, "cannot allocate Golden declaration text (%u)", 0) : 0;
}
static int empty_description(Text *t, uint32_t table, uint32_t id, char *reason, size_t capacity)
{
    static const uint8_t none[1] = {0};
    static const P4TextProfile message = {P4_TEXT_ENCODING_US_NATIVE, P4_TEXT_FONT_US_NATIVE};
    if (p4_game_tables_text_validate(&message, P4_TEXT_DESCRIPTION, none, sizeof none))
        return fail(reason, capacity, "the text registry refuses an empty description (%u)", id);
    return row(t, table, id, P4_TEXT_DESCRIPTION, none, sizeof none) ?
        fail(reason, capacity, "cannot allocate Golden declaration text (%u)", 0) : 0;
}
int p4_golden_expanded_text(const P4GoldenDomainMap *map, const P4GoldenModeProjection *p,
                            uint8_t **text, size_t *text_size, char *reason, size_t capacity)
{
    /* The builder's name registries use the raw native flavour for every table, its descriptions the message one. */
    static const P4TextProfile raw = {P4_TEXT_ENCODING_US_RAW_NATIVE, P4_TEXT_FONT_US_NATIVE};
    Text t = {0};
    if (!map || !p || !text || !text_size || !p->skill_names.data || !p->enemy_names.data || !p->item_names.data ||
        p4_golden_domain_expanded_count(map, P4_GOLDEN_DOMAIN_PERSONA))
        return fail(reason, capacity, "Golden converted name banks are unavailable (%u)", 0);
    if (grow(&t, 4u)) return fail(reason, capacity, "cannot allocate Golden declaration text (%u)", 0);
    t.size = 4u;
    for (uint32_t golden = 0; golden < map->shape.skills; ++golden) {
        uint32_t port; int expanded;
        if (p4_golden_domain_to_port(map, P4_GOLDEN_DOMAIN_SKILL, golden, &port, &expanded)) goto invalid;
        if (!expanded) continue;
        if (name_row(&t, P4_TEXT_SKILL, port, p->skill_names.data, p->skill_names.size, P4_GOLDEN_SKILL_NAME_SIZE,
                     &raw, reason, capacity) ||
            empty_description(&t, P4_TEXT_SKILL, port, reason, capacity)) goto failed;
    }
    for (uint32_t id = P4_ENEMY_RETAIL_ROWS; id < map->shape.enemies; ++id)
        if (name_row(&t, P4_TEXT_ENEMY, id, p->enemy_names.data, p->enemy_names.size, P4_ENEMY_NAME_SIZE,
                     &raw, reason, capacity)) goto failed;
    for (uint32_t id = P4_ITEM_RETAIL_COUNT; id < map->shape.items; ++id)
        if (name_row(&t, P4_TEXT_ITEM, id, p->item_names.data, p->item_names.size, 24u,
                     &raw, reason, capacity) ||
            empty_description(&t, P4_TEXT_ITEM, id, reason, capacity)) goto failed;
    if (!t.rows) goto invalid;
    put32(t.data, t.rows);
    *text = t.data; *text_size = t.size;
    return 0;
invalid:
    fail(reason, capacity, "Golden converted name banks are unavailable (%u)", 0);
failed:
    free(t.data);
    return -1;
}
