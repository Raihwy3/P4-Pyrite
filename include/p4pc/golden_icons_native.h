#ifndef P4PC_GOLDEN_ICONS_NATIVE_H
#define P4PC_GOLDEN_ICONS_NATIVE_H
#include <stdint.h>
/* Scalar bridge for translated UI units. Returns zero without touching any
 * Golden state in PS2 mode, one after a Golden draw (including no-icon rows).
 * rgba is the resource renderer's native255 opacity, R in the low byte. */
int p4_golden_icon_native_item(uint32_t item, float x, float y, float depth,
    uint32_t rgba, float scale_y);
/* The badge is centered on center_x using its logical SPR width. Flag 0x815
 * is sampled at each draw, never latched into atlas/cache identity. */
int p4_golden_icon_native_arcana(uint32_t arcana, float center_x, float y,
    float depth, uint32_t opacity);
#endif
