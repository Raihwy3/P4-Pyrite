#ifndef P4_RAIN_3DS_H
#define P4_RAIN_3DS_H

#include <stdint.h>

/* Match the decoded stock textures by size and alpha histogram. No effect
 * on custom rain textures with different coverage or the fog variants.
 * Operate on the upload copy only, before bilinear sampling. */
static void p4_3ds_filter_rain(uint8_t *rgba, int width, int height,
                               uint8_t *lo, uint8_t hi)
{
    if (width != height) return;
    if (width == 128 && *lo == 0 && hi == 68) {
        /* FLDEFF_RAINA: PS2 alpha 1 covers large patches between streaks. */
        unsigned faint = 0, dim = 0, bright = 0;
        for (int i = 0; i < 128*128; ++i) {
            switch (rgba[4*i+3]) {
            case 0: break;
            case 2: ++faint; break;
            case 54: ++dim; break;
            case 68: ++bright; break;
            default: return;
            }
        }
        if (faint != 3112 || dim != 77 || bright != 319) return;
        for (int i = 0; i < 128*128; ++i)
            if (rgba[4*i+3] == 2) rgba[4*i+3] = 0;
    } else if (width == 64 && *lo == 6 && hi == 10) {
        /* FLDEFF_RAINB: every pixel of the large haze quad is translucent,
         * even the outermost row. Taper the outer quarter on both axes. */
        unsigned low = 0, high = 0;
        for (int i = 0; i < 64*64; ++i) {
            switch (rgba[4*i+3]) {
            case 6: ++low; break;
            case 8: break;
            case 10: ++high; break;
            default: return;
            }
        }
        if (low != 1923 || high != 15) return;
        for (int y = 0; y < 64; ++y) {
            int dy = y < 32 ? y : 63-y;
            for (int x = 0; x < 64; ++x) {
                int dx = x < 32 ? x : 63-x;
                int edge = dx < dy ? dx : dy;
                if (edge >= 16) continue;
                uint8_t *a = &rgba[4*(64*y+x)+3];
                *a = (uint8_t)((*a * edge + 8) / 16);
            }
        }
        *lo = 0;
    }
}
#endif
