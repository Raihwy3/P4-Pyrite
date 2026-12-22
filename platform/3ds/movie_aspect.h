#ifndef P4_3DS_MOVIE_ASPECT_H
#define P4_3DS_MOVIE_ASPECT_H

#include "p4gl.h"
#include <string.h>

typedef enum {
    MOVIE_PADDED_448, MOVIE_PADDED_368, MOVIE_FULL_448
} P4MovieLayout;

P4MovieLayout p4_3ds_movie_layout(void);

/* ply_open_stream has already normalised the path to uppercase. The original
 * P4CT004 uses the whole raster. Its Golden replacement has encoded bars. */
static inline P4MovieLayout p4_3ds_movie_source(const char *path, int replacement)
{
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    if (!strcmp(name, "P3CTOP.SFD")) return MOVIE_PADDED_368;
    if (!replacement && (!strcmp(name, "P4CT004.SFD") || !strcmp(name, "P4SR.SFD")))
        return MOVIE_FULL_448;
    return MOVIE_PADDED_448;
}

/* Sofdec uses a 640x448 screen and a power-of-two 1024x512 texture.
 * The half-resolution decoder halves both extents, leaving UVs identical.
 * Keep the original quad intact since the movie task reuses it every frame. */
static inline void p4_3ds_movie_quad(P4Sky2Vertex out[4], const P4Sky2Vertex in[4],
                                     int fill, P4MovieLayout layout)
{
    /* The converted movies carry 360 picture lines plus 44 black lines per
     * side. Keeping 12 of those lines gives exactly 400x225 on the top LCD.
     * The short opening and full-frame original have no such spare lines. */
    const int padded = layout == MOVIE_PADDED_448;
    const int height = layout == MOVIE_PADDED_368 ? 368 : 448;
    const int picture = layout == MOVIE_FULL_448 ? 448 : 360;
    const int sampled = !fill && padded ? 384 : picture;
    const int inset = (height - sampled) / 2;
    const int margin = !fill && !padded ? 14 : 0;
    for (int i = 0; i < 4; ++i) {
        out[i] = in[i];
        /* Native strip order is TL, BL, TR, BR. 5:3 trims 20 pixels per side. */
        out[i].u = ((i & 2) ? (fill ? 620 : 640) : (fill ? 20 : 0)) / 1024.f;
        out[i].v = (inset + ((i & 1) ? sampled : 0)) / 512.f;
        out[i].y = (i & 1) ? 448 - margin : margin;
    }
}

#endif
