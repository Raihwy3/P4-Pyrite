/* The VP9 uncompressed header facts the movie player needs whatever decoder produced the picture (include/p4pc/golden_hwvideo.h). Portable. */
#include "p4pc/golden_hwvideo.h"

/* ---- The VP9 uncompressed header (portable) ---------------------------------------------------- */

typedef struct {
    const uint8_t *p;
    size_t bits, pos;
} Bits;
static int bit(Bits *b)
{
    if (b->pos >= b->bits) return -1;
    int v = (b->p[b->pos >> 3] >> (7 - (b->pos & 7))) & 1;
    ++b->pos;
    return v;
}
static int bitsn(Bits *b, int n)
{
    int v = 0;
    while (n-- > 0) {
        int x = bit(b);
        if (x < 0) return -1;
        v = v << 1 | x;
    }
    return v;
}
/* libavcodec's table (vp9.c): the 3-bit color_space of the bitstream to AVCOL_SPC_*. */
static const int kColourSpaces[8] = {2 /* unspecified */, 5 /* BT470BG */, 1 /* BT709 */, 6 /* SMPTE170M */,
                                     7 /* SMPTE240M */, 9 /* BT2020_NCL */, 3 /* reserved */, 0 /* RGB */};

int p4_vp9_frame_colour(const uint8_t *data, size_t size, int *key, int *colorspace, int *full_range)
{
    Bits b = {data, size < 64 ? size * 8 : 64 * 8, 0}; /* the headers of interest sit in the first bytes */
    int profile, v;

    if (!data || !key || !colorspace || !full_range) return -1;
    *key = 0;
    if (bitsn(&b, 2) != 2) return -1;
    v = bit(&b);
    profile = bit(&b) << 1;
    if (v < 0 || profile < 0) return -1;
    profile |= v;
    if (profile == 3 && bit(&b) != 0) return -1;
    v = bit(&b);
    if (v < 0) return -1;
    if (v) return 0; /* show_existing_frame: a repeat of an earlier picture, no new header */
    int frame_type = bit(&b), show = bit(&b), error_res = bit(&b);
    if (frame_type < 0 || show < 0 || error_res < 0) return -1;
    int intra_only = 0;
    if (frame_type == 0) {
        *key = 1;
    } else {
        if (!show) intra_only = bit(&b);
        if (intra_only < 0) return -1;
        if (!error_res && bitsn(&b, 2) < 0) return -1;
        if (!intra_only) return 0;
    }
    if (bitsn(&b, 24) != 0x498342) return -1;
    if (!*key && profile == 0) { /* intra-only, profile 0: libavcodec resets to BT.601 limited range, 4:2:0 8 bit */
        *colorspace = 5;
        *full_range = 0;
        return 1;
    }
    if (profile >= 2 && bit(&b) < 0) return -1;
    int cs = bitsn(&b, 3);
    if (cs < 0) return -1;
    *colorspace = kColourSpaces[cs];
    if (cs != 7) {
        int range = bit(&b);
        if (range < 0) return -1;
        *full_range = range;
    } else {
        *full_range = 1;
    }
    return 1;
}

