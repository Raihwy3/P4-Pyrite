#ifndef P4_MESH_LOD_3DS_H
#define P4_MESH_LOD_3DS_H

/* Remove an interior vertex only when its oriented one-ring is a convex,
 * almost coplanar polygon with affine attributes. Keep the ring's original
 * vertices and edges, so material borders and UV seams stay in place. */
enum { LOD_MAX_RING = 8, LOD_MIN_REFS = 24, LOD_MAX_REFS = 8192 };

typedef struct {
    uint16_t triangle[LOD_MAX_RING];
    unsigned count;
} LodIncidence;

typedef struct {
    const P4ClipVertex *projected;
    float pixels_per_ndc[2];
} LodView;

static int lod_near_plane_clear(const float p[4])
{
    return p[3] > 1.e-4f && p[2] > -0.98f * p[3] && p[2] < 0.98f * p[3];
}

static int lod_motion_small(const LodView *view, unsigned first, unsigned second)
{
    const float *a = view->projected[first].pos;
    const float *b = view->projected[second].pos;
    const float az = a[2] / a[3], bz = b[2] / b[3];
    if (!(fabsf(az - bz) <= 0.008f)) return 0;
    float distance2 = 0.0f;
    for (unsigned k = 0; k < 2; ++k) {
        const float delta = (a[k] / a[3] - b[k] / b[3]) * view->pixels_per_ndc[k];
        distance2 += delta * delta;
    }
    return distance2 <= 0.85f * 0.85f;
}

static float lod_dot(const float a[3], const float b[3])
{
    return a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
}

static void lod_difference(float delta[3], const float a[3], const float b[3])
{
    for (unsigned i = 0; i < 3; ++i) delta[i] = a[i] - b[i];
}

static float lod_turn(const float a[3], const float b[3], const float c[3], const float normal[3])
{
    float ab[3], ac[3];
    lod_difference(ab, b, a);
    lod_difference(ac, c, a);
    const float cross[] = {ab[1]*ac[2] - ab[2]*ac[1], ab[2]*ac[0] - ab[0]*ac[2],
                           ab[0]*ac[1] - ab[1]*ac[0]};
    return lod_dot(cross, normal);
}

static int lod_affine_ring(const P4ClipVertex *vertices, unsigned center,
                           const uint16_t ring[LOD_MAX_RING], unsigned count,
                           float normal[3], float *turn_tolerance)
{
    const P4ClipVertex *a = vertices + ring[0], *b = vertices + ring[1];
    float u[3], v[3];
    lod_difference(u, b->pos, a->pos);
    const float uu = lod_dot(u, u);
    const P4ClipVertex *c = NULL;
    float uv = 0.0f, vv = 0.0f, determinant = 0.0f;
    for (unsigned i = 2; i < count; ++i) {
        float delta[3];
        lod_difference(delta, vertices[ring[i]].pos, a->pos);
        const float candidate_uv = lod_dot(u, delta), candidate_vv = lod_dot(delta, delta);
        const float area = uu * candidate_vv - candidate_uv * candidate_uv;
        if (!(area > determinant && area > uu * candidate_vv * 1.e-6f) || !isfinite(area))
            continue;
        c = vertices + ring[i];
        memcpy(v, delta, sizeof v);
        uv = candidate_uv;
        vv = candidate_vv;
        determinant = area;
    }
    if (!c) return 0;
    normal[0] = u[1]*v[2] - u[2]*v[1];
    normal[1] = u[2]*v[0] - u[0]*v[2];
    normal[2] = u[0]*v[1] - u[1]*v[0];
    const float inverse = 1.0f / determinant;
    const float plane_tolerance = determinant * fmaxf(uu, vv) * 1.e-8f;
    *turn_tolerance = determinant * 1.e-5f;
    for (unsigned i = 0; i <= count; ++i) {
        const P4ClipVertex *point = vertices + (i == count ? center : ring[i]);
        if (i < count) {
            const float *end = vertices[ring[(i + 1) % count]].pos;
            if (!(lod_turn(point->pos, end, vertices[center].pos, normal) > *turn_tolerance))
                return 0;
            for (unsigned j = 2; j < count; ++j)
                if (!(lod_turn(point->pos, end, vertices[ring[(i + j) % count]].pos, normal)
                      >= -*turn_tolerance)) return 0;
        }
        float delta[3];
        lod_difference(delta, point->pos, a->pos);
        const float plane = lod_dot(delta, normal);
        if (!(plane * plane <= plane_tolerance)) return 0;
        const float pu = lod_dot(delta, u), pv = lod_dot(delta, v);
        const float x = (pu * vv - pv * uv) * inverse;
        const float y = (pv * uu - pu * uv) * inverse;
        for (unsigned k = 0; k < 2; ++k)
            if (!(fabsf(point->uv[k] - (a->uv[k] + x * (b->uv[k] - a->uv[k]) +
                        y * (c->uv[k] - a->uv[k]))) <= 1.0f / 2048.0f)) return 0;
        for (unsigned k = 0; k < 4; ++k)
            if (!(fabsf(point->col[k] - (a->col[k] + x * (b->col[k] - a->col[k]) +
                        y * (c->col[k] - a->col[k]))) <= 1.0f / 255.0f)) return 0;
    }
    return 1;
}

static int triangulate_lod_ring(const P4ClipVertex *vertices, uint16_t ring[LOD_MAX_RING],
                                unsigned count, const float normal[3], float tolerance,
                                uint16_t *output)
{
    /* Clip convex ears while keeping any collinear vertices on the outside
     * edges. A triangle fan could skip those shared edges or emit degenerates. */
    while (count > 3) {
        unsigned i;
        for (i = 0; i < count; ++i) {
            const uint16_t a = ring[(i + count - 1) % count], b = ring[i], c = ring[(i + 1) % count];
            if (!(lod_turn(vertices[a].pos, vertices[b].pos, vertices[c].pos, normal) > tolerance))
                continue;
            unsigned j;
            for (j = 2; j < count - 1; ++j) {
                if (lod_turn(vertices[a].pos, vertices[c].pos,
                             vertices[ring[(i + j) % count]].pos, normal) > tolerance) break;
            }
            if (j == count - 1) continue;
            *output++ = a;
            *output++ = b;
            *output++ = c;
            memmove(&ring[i], &ring[i + 1], (count - i - 1) * sizeof *ring);
            break;
        }
        if (i == count) return 0;
        --count;
    }
    if (!(lod_turn(vertices[ring[0]].pos, vertices[ring[1]].pos,
                   vertices[ring[2]].pos, normal) > tolerance)) return 0;
    memcpy(output, ring, 3 * sizeof *ring);
    return 1;
}

static int lod_unit_normal(const float a[3], const float b[3], const float c[3], float out[3])
{
    float ab[3], ac[3];
    lod_difference(ab, b, a);
    lod_difference(ac, c, a);
    out[0] = ab[1]*ac[2] - ab[2]*ac[1];
    out[1] = ab[2]*ac[0] - ab[0]*ac[2];
    out[2] = ab[0]*ac[1] - ab[1]*ac[0];
    const float len2 = lod_dot(out, out);
    if (!(len2 > 1.e-12f) || !isfinite(len2)) return 0;
    const float inv = 1.0f / sqrtf(len2);
    out[0] *= inv;
    out[1] *= inv;
    out[2] *= inv;
    return 1;
}

static int collapse_lod_ring(const P4ClipVertex *vertices, unsigned center,
                             const uint16_t ring[LOD_MAX_RING], unsigned count,
                             float error[3], uint16_t *output, const LodView *view)
{
    const P4ClipVertex *source = &vertices[center];
    /* Preserve silhouettes, roofs, doorways, poles, and hard creases:
     * only collapse interior vertices whose incident triangles form a
     * smooth local surface (all pairs within ~20 degrees). */
    float ring_normals[LOD_MAX_RING][3];
    for (unsigned k = 0; k < count; ++k) {
        const float *a = vertices[ring[k]].pos;
        const float *b = vertices[ring[(k + 1) % count]].pos;
        if (!lod_unit_normal(a, b, source->pos, ring_normals[k])) return 0;
    }
    for (unsigned k = 0; k < count; ++k) {
        for (unsigned j = k + 1; j < count; ++j) {
            if (!(lod_dot(ring_normals[k], ring_normals[j]) >= 0.94f)) return 0;
        }
    }

    unsigned best = count;
    float best_distance = INFINITY;
    for (unsigned i = 0; i < count; ++i) {
        const P4ClipVertex *target = &vertices[ring[i]];
        float delta[3];
        lod_difference(delta, target->pos, source->pos);
        const float distance = lod_dot(delta, delta);
        if (!(distance < best_distance && fabsf(source->uv[0] - target->uv[0]) <= 0.015f &&
              fabsf(source->uv[1] - target->uv[1]) <= 0.015f)) continue;
        if (view && !lod_motion_small(view, center, ring[i])) continue;
        unsigned k = 0;
        while (k < 4 && fabsf(source->col[k] - target->col[k]) <= 0.035f) ++k;
        if (k != 4) continue;

        /* Remove the two triangles incident to this edge. The other
         * triangles must retain their local orientation and smooth normal. */
        for (k = 1; k + 1 < count; ++k) {
            const unsigned idx = (i + k) % count;
            const float *a = vertices[ring[idx]].pos;
            const float *b = vertices[ring[(i + k + 1) % count]].pos;
            float ab[3], as[3];
            lod_difference(ab, b, a);
            lod_difference(as, source->pos, a);
            const float normal[] = {ab[1]*as[2] - ab[2]*as[1], ab[2]*as[0] - ab[0]*as[2],
                                    ab[0]*as[1] - ab[1]*as[0]};
            if (!(lod_turn(a, b, target->pos, normal) > lod_dot(normal, normal) * 0.25f))
                break;
            float new_normal[3];
            if (!lod_unit_normal(a, b, target->pos, new_normal) ||
                !(lod_dot(new_normal, ring_normals[idx]) >= 0.94f))
                break;
        }
        if (k + 1 == count) {
            best = i;
            best_distance = distance;
        }
    }
    if (best == count) return 0;
    for (unsigned k = 0; k < 3; ++k)
        error[k] = fmaxf(error[k], fabsf(source->pos[k] - vertices[ring[best]].pos[k]));
    for (unsigned k = 1; k + 1 < count; ++k) {
        *output++ = ring[best];
        *output++ = ring[(best + k) % count];
        *output++ = ring[(best + k + 1) % count];
    }
    return 1;
}

static unsigned build_mesh_lod(const P4ClipVertex *vertices, unsigned first, unsigned span,
                               const uint32_t *indices, unsigned count, uint16_t *out,
                               float error[3], const LodView *view)
{
    if (count < LOD_MIN_REFS || count > LOD_MAX_REFS || count % 3 || !span || span > count) return 0;
    const unsigned triangles = count / 3;
    LodIncidence *incident = calloc(span, sizeof *incident);
    uint8_t *claimed = calloc(triangles, 1);
    if (!incident || !claimed) {
        free(incident);
        free(claimed);
        return 0;
    }

    /* The caller validated the source indices before building the full mesh. */
    for (unsigned t = 0; t < triangles; ++t) {
        for (unsigned k = 0; k < 3; ++k) {
            LodIncidence *list = &incident[indices[3*t+k] - first];
            if (list->count < LOD_MAX_RING) list->triangle[list->count] = (uint16_t)t;
            ++list->count;
        }
    }

    unsigned written = 0;
    for (unsigned center = 0; center < span; ++center) {
        const LodIncidence *list = incident + center;
        const unsigned n = list->count;
        if (n < 3 || n > LOD_MAX_RING) continue;
        uint16_t from[LOD_MAX_RING], to[LOD_MAX_RING], ring[LOD_MAX_RING];
        unsigned count_ring = 0;
        for (unsigned i = 0; i < n; ++i) {
            const unsigned triangle = list->triangle[i];
            const uint32_t *corner = indices + triangle * 3;
            if (claimed[triangle] || corner[0] == corner[1] ||
                corner[1] == corner[2] || corner[2] == corner[0]) break;
            unsigned pivot = corner[0] == center + first ? 0 : corner[1] == center + first ? 1 : 2;
            from[count_ring] = (uint16_t)(corner[(pivot + 1) % 3] - first);
            to[count_ring++] = (uint16_t)(corner[(pivot + 2) % 3] - first);
        }
        if (count_ring != n) continue;
        ring[0] = from[0];
        unsigned current = to[0], used = 1;
        for (unsigned i = 1; i < n; ++i) {
            unsigned next = 1;
            while (next < n && (from[next] != current || (used & (1u << next)))) ++next;
            if (next == n) break;
            unsigned j = 0;
            while (j < i && ring[j] != current) ++j;
            if (j != i) break;
            ring[i] = (uint16_t)current;
            used |= 1u << next;
            current = to[next];
        }
        float normal[3], tolerance;
        if (used != (1u << n) - 1 || current != ring[0]) continue;
        if (view) {
            if (!lod_near_plane_clear(view->projected[center].pos)) continue;
            unsigned i = 0;
            while (i < n && lod_near_plane_clear(view->projected[ring[i]].pos)) ++i;
            if (i != n) continue;
        }
        uint16_t original[LOD_MAX_RING];
        memcpy(original, ring, n * sizeof *ring);
        if (!(lod_affine_ring(vertices, center, ring, n, normal, &tolerance) &&
              triangulate_lod_ring(vertices, ring, n, normal, tolerance, out + written)) &&
            !collapse_lod_ring(vertices, center, original, n, error, out + written, view)) continue;
        for (unsigned i = 0; i < n; ++i) claimed[list->triangle[i]] = 1;
        written += 3 * (n - 2);
    }
    for (unsigned t = 0; t < triangles; ++t) {
        if (claimed[t]) continue;
        for (unsigned k = 0; k < 3; ++k) out[written++] = (uint16_t)(indices[3*t+k] - first);
    }
    free(claimed);
    free(incident);
    const unsigned minimum_saved = view ? 6 : count / 12 > 6 ? count / 12 : 6;
    return written <= count - minimum_saved ? written : 0;
}

#endif
