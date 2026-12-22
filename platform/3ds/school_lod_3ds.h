#ifndef P4_SCHOOL_LOD_3DS_H
#define P4_SCHOOL_LOD_3DS_H

/* F006_006 repeats the same two geometries across the room. Keep one
 * extra range per geometry in the original GL buffers, shared by every
 * instance. No allocations or vertex processing during LOD selection. */
typedef struct {
    uint16_t vertices, count;
} P4SchoolLod;

typedef struct {
    int key[3];
    float sum[3];
    unsigned size, cell, output;
} P4SchoolCell;

static P4SchoolLod school_build(P4AtomicVertex **verts, uint32_t **indices,
                                unsigned n, unsigned refs)
{
    const P4SchoolLod none = {0};
    const int desk = n == 325 && refs == 942;
    if (!desk && !(n == 425 && refs == 1308)) return none;

    /* Match object-space extents as well as topology. Grid widths are
     * independent on each axis to keep thin legs separate across a cell
     * boundary while collapsing the bevels and seat trim. */
    const float bounds[2][6] = {
        {-24.43f,-0.42f,-28.38f, 24.43f,92.88f,28.38f},
        {-33.85f,-0.15f,-25.82f, 33.85f,81.82f,26.31f}
    };
    const float step[2][3] = {{3,11,4}, {3.5f,8,5.5f}};
    float lo[3] = {100,100,100}, hi[3] = {-100,-100,-100};
    for (unsigned i = 0; i < n; ++i) {
        for (unsigned k = 0; k < 3; ++k) {
            float x = (*verts)[i].pos[k];
            if (!(x >= -100 && x <= 100)) return none;
            if (x < lo[k]) lo[k] = x;
            if (x > hi[k]) hi[k] = x;
        }
    }
    for (unsigned k = 0; k < 3; ++k)
        if (fabsf(lo[k]-bounds[desk][k]) > .05f ||
            fabsf(hi[k]-bounds[desk][k+3]) > .05f) return none;

    P4SchoolCell *cells = calloc(n, sizeof *cells);
    if (!cells) return none;
    unsigned used = 0;
    for (unsigned i = 0; i < n; ++i) {
        int key[3];
        for (unsigned k = 0; k < 3; ++k)
            key[k] = (int)roundf((*verts)[i].pos[k] / step[desk][k]);
        unsigned j = 0;
        while (j < used && memcmp(key, cells[j].key, sizeof key)) ++j;
        if (j == used) {
            memcpy(cells[j].key, key, sizeof key);
            ++used;
        }
        cells[i].cell = j;
        ++cells[j].size;
        for (unsigned k = 0; k < 3; ++k)
            cells[j].sum[k] += (*verts)[i].pos[k];
    }

    P4SchoolLod lod = {0};
    P4AtomicVertex *v = realloc(*verts, 2*n*sizeof *v);
    if (!v) goto done;
    *verts = v;
    uint32_t *ix = realloc(*indices, 2*refs*sizeof *ix);
    if (!ix) goto done;
    *indices = ix;
    for (unsigned i = 0; i < refs; i += 3) {
        /* Input indices are validated by gather_triangles_geometry. */
        unsigned a = cells[ix[i]].cell, b = cells[ix[i+1]].cell, c = cells[ix[i+2]].cell;
        if (a == b || b == c || a == c) continue;
        for (unsigned k = 0; k < 3; ++k) {
            unsigned src = ix[i+k];
            if (!cells[src].output) {
                /* Share positions only. UV, lighting and normal seams stay split. */
                const P4SchoolCell *cell = &cells[cells[src].cell];
                unsigned dst = n + lod.vertices++;
                v[dst] = v[src];
                for (unsigned d = 0; d < 3; ++d)
                    v[dst].pos[d] = cell->sum[d] / cell->size;
                cells[src].output = dst;
            }
            ix[refs + lod.count++] = cells[src].output;
        }
    }
    if (lod.count < 240 || lod.count > refs/2) lod = none;
done:
    free(cells);
    return lod;
}

/* Conservative boxes include both the original and averaged positions.
 * Return -1 outside the frustum, 0 for full detail, 1 for distant props. */
static int school_detail(const float m[16], unsigned n)
{
    const int desk = n == 325;
    const float half[3] = {desk ? 34 : 25, desk ? 42 : 48, desk ? 27 : 29};
    float center[4], radius[4];
    for (unsigned i = 0; i < 4; ++i) {
        center[i] = m[12+i] + m[4+i] * (desk ? 41 : 46);
        radius[i] = fabsf(m[i])*half[0] + fabsf(m[4+i])*half[1] + fabsf(m[8+i])*half[2];
    }
    const float farW = center[3] + radius[3];
    for (unsigned i = 0; i < 3; ++i)
        if (fabsf(center[i]) > farW + radius[i] + .001f*(fabsf(farW)+1)) return -1;
    const float nearW = center[3] - radius[3];
    /* Use projected vertical axis length in native screen pixels. */
    return nearW > 0 && half[1] * (400*fabsf(m[4]) + 240*fabsf(m[5])) < 72*nearW;
}
#endif
