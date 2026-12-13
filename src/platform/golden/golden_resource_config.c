/* Golden SYSTEM/Voice is a raw u32, independent of text locale. */
#include "p4pc/golden_resources.h"
#include "p4pc/game_mode.h"
#include "../config/p4cfg.h"
#include <stdio.h>

static uint32_t voice; /* actual process-zero default, hydrated by Golden boot */
int p4_golden_voice_load(char *reason, size_t capacity)
{
    P4GameMode mode = p4_game_mode();
    if (mode == P4_GAME_MODE_PS2) return 0;
    if (mode != P4_GAME_MODE_GOLDEN) return -1;
    p4cfg_load();
    const char *text = p4cfg_get("system.voice");
    uint32_t value = 0;
    if (text) {
        if (!*text) goto bad;
        for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
            if (*p < '0' || *p > '9' || value > (UINT32_MAX - (unsigned)(*p - '0')) / 10u) goto bad;
            value = value * 10u + (unsigned)(*p - '0');
        }
    }
    voice = value;
    if (reason && capacity) reason[0] = 0;
    return 0;
bad:
    if (reason && capacity) snprintf(reason, capacity, "Golden SYSTEM/Voice must be a raw decimal u32");
    return -1;
}
uint32_t p4_golden_voice_get(void)
{
    return p4_game_mode() == P4_GAME_MODE_GOLDEN ? voice : 0;
}
int p4_golden_voice_set(uint32_t value)
{
    if (p4_game_mode() != P4_GAME_MODE_GOLDEN) return -1;
    char text[11];
    snprintf(text, sizeof text, "%u", (unsigned)value);
    if (p4cfg_set_str("system.voice", text)) return -1;
    voice = value;
    return 0;
}
