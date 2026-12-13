/* M9's PS2-shaped flag-icon seam uses the Golden default atlas. The two
 * legacy PS2 banks are not interpreted as Golden sprite indices. */
#include "p4pc/golden_icons_native.h"
#include "p4pc/golden_atlas.h"
#include "p4pc/game_mode.h"
#include "p4pc/mod_resources_boot.h"
#include "p4pc/package_boot.h"
#include "golden_icons.h"
#include <string.h>

extern uint32_t datEntryGetFlags(int16_t item);
extern int32_t datGetFlag(int32_t flag);

static void draw(int sprite, const P4ResourceRef *ref, float x, float y,
    float depth, uint32_t rgba, float scale_y, int centered)
{
    P4GoldenIconLayout layout;
    if (p4_golden_icons_layout(sprite, &layout))
        p4_package_boot_runtime_failed("icons.layout-unavailable");
    const P4Resources *resources = p4_resources_images_runtime();
    const P4ResourceImage *image = p4_resources_find(resources, ref->key);
    if (!image || strcmp(image->owner, ref->owner) || image->revision != ref->revision ||
        image->width != layout.pixels_w || image->height != layout.pixels_h)
        p4_package_boot_runtime_failed("icons.resource-unavailable");
    if (p4_resources_pin(image->token))
        p4_package_boot_runtime_failed("icons.resource-retired");
    const int result = p4_resources_draw(image->token,
        x + (float)layout.offset_x - (centered ? (float)layout.width * 0.5f : 0.0f),
        y + (float)layout.offset_y * scale_y, depth, rgba,
        (float)layout.width / (float)layout.pixels_w,
        (float)layout.height / (float)layout.pixels_h * scale_y);
    const int released = p4_resources_release(image->token);
    if (result || released) p4_package_boot_runtime_failed("icons.draw-failed");
}

int p4_golden_icon_native_item(uint32_t item, float x, float y, float depth,
    uint32_t rgba, float scale_y)
{
    if (p4_game_mode() != P4_GAME_MODE_GOLDEN) return 0;
    if (item >= 2560) p4_package_boot_runtime_failed("icons.item-index");
    const uint32_t flags = datEntryGetFlags((int16_t)item);
    const int sprite = p4_golden_item_sprite(flags);
    if (sprite < 0) return 1; /* Specified no draw, not a missing resource. */
    P4ResourceRef ref;
    if (p4_golden_icons_item_ref(flags, &ref))
        p4_package_boot_runtime_failed("icons.item-reference");
    draw(sprite, &ref, x, y, depth, rgba, scale_y, 0);
    return 1;
}

int p4_golden_icon_native_arcana(uint32_t arcana, float center_x, float y,
    float depth, uint32_t opacity)
{
    if (p4_game_mode() != P4_GAME_MODE_GOLDEN) return 0;
    if (!arcana || arcana > 27) p4_package_boot_runtime_failed("icons.arcana-index");
    const int special = arcana == 25 && datGetFlag(0x815);
    const int sprite = p4_golden_arcana_sprite(arcana, special);
    P4ResourceRef ref;
    if (p4_golden_icons_arcana_ref(arcana, special, &ref))
        p4_package_boot_runtime_failed("icons.arcana-reference");
    draw(sprite, &ref, center_x, y, depth, 0xffffffu | ((opacity & 255u) << 24), 1.0f, 1);
    return 1;
}
