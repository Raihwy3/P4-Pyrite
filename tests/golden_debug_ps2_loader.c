/* Isolated ELF/read/CRT fixtures have a PS2-only image and no Golden guest
 * cohort. Link the real admission implementation, with an empty fixture policy
 * and the fixture's fixed PS2 mode; no production Golden path uses these data. */
#include "p4pc/game_mode.h"
#include "p4pc/golden_debug.h"
P4GameMode p4_game_mode(void) { return P4_GAME_MODE_PS2; }
const P4GoldenDebugPolicy *p4_golden_debug_policy(void)
{
    static const P4GoldenDebugPolicy empty = {0};
    return &empty;
}
const uint32_t p4_golden_debug_guarded_entries[] = {0};
const size_t p4_golden_debug_guarded_entry_count = 0;
