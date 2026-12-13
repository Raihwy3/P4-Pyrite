/* Exact clean-room addendum 8924b7aea7c85d16ff67ae1bb5e2012beb3eef3c. */
#include "p4pc/golden_resources.h"
#include <limits.h>

uint32_t p4_golden_npc_flags(int16_t day_argument, int16_t current_day, uint8_t calendar_byte)
{
    uint32_t flags = (uint32_t)(int32_t)day_argument < 0x49u ||
        (uint32_t)((int32_t)day_argument - 0xc0) < 0x16du;
    int remainder = current_day % 366; /* C signed remainder truncates toward zero. */
    if (calendar_byte) flags |= 2u;
    if (remainder >= 275 && remainder < 335) flags |= 4u;
    return flags;
}
int p4_golden_npc_field_context(uint16_t group, uint16_t field)
{
    static const uint16_t pairs[][2] = {
        {6,15},{6,18},{7,1},{7,4},
        {8,1},{8,2},{8,3},{8,4},{8,6},{8,7},{8,8},{8,9},{8,10},{8,12},{8,13},{8,14},
        {9,1},{9,2},{9,3},{9,4},{9,5},
        {10,1},{10,2},{10,3},{10,4},{10,5},{10,6},
        {11,1},{11,2},{12,2},{13,8},{13,9},{14,2},
        {17,1},{17,2},{17,3},{17,4},{17,5},{17,6},{18,1},{18,2},{18,3}
    };
    for (size_t i = 0; i < sizeof pairs / sizeof pairs[0]; ++i)
        if (pairs[i][0] == group && pairs[i][1] == field) return 1;
    return 0;
}
static uint32_t u32(const uint8_t *p)
{ return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t u16(const uint8_t *p)
{ return (uint16_t)(p[0] | (unsigned)p[1] << 8); }
int p4_golden_npc_variant(const uint8_t *definition, size_t size, uint16_t id,
    const P4GoldenNpcSelectors *selectors, uint32_t *variant)
{
    if (!definition || size < 8 || !variant) return -1;
    uint32_t count = u32(definition + 4);
    *variant = 0;
    if (!count || count > INT32_MAX) return 0; /* signed count <= 0 */
    if (count > (size - 8) / 4) return -1;
    uint16_t mask = 0;
    for (uint32_t n = 0; n < count; ++n) {
        const uint8_t *row = definition + 8u + (size_t)n * 4u;
        if (u16(row) == id) { mask = u16(row + 2); break; }
    }
    if (!mask || mask > INT16_MAX) return 0; /* first match, signed mask <= 0 */
    if (!selectors || !selectors->has_f0) return -1;
    unsigned f0 = selectors->f0, f1 = 0, context = 0, shift;
    if (f0 & 1u) {
        if (!selectors->has_f1) return -1;
        f1 = selectors->f1;
        if (f1 & 4u) {
            if (!selectors->has_context) return -1;
            context = selectors->context;
        }
    }
    if (!(f0 & 1u)) shift = mask & 3u ? 0 : mask & 12u ? 2 : 4;
    else if (!(f1 & 4u)) shift = mask & 12u ? 2 : mask & 3u ? 0 : 4;
    else if (context) shift = mask & 48u ? 4 : mask & 12u ? 2 : 0;
    else shift = mask & 12u ? 2 : mask & 48u ? 4 : 0;
    unsigned pair = (mask >> shift) & 3u;
    *variant = shift + 1u + ((f0 & 2u) ? ((pair >> 1) & 1u) : !(pair & 1u));
    return 0;
}
int p4_golden_boss_end_cue(uint16_t boss_id, uint32_t *cue)
{
    static const uint32_t cues[22] = {
        1903,1904,1905,1906,1903,1908,1909,1910,1911,1903,1913,
        1914,1903,1903,1903,1903,1903,1903,1903,1903,1903,1916
    };
    uint32_t index = (uint32_t)boss_id - 0x200u;
    if (!cue) return -1;
    if (index > 0x15u || !((0x00200defu >> index) & 1u)) return 1;
    *cue = cues[index];
    return 0;
}
