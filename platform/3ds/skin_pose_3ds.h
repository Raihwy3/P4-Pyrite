/* Exact pose reuse. Sources can change in place: compare their bytes, never
 * just their pointers. A fixed total budget bounds additional New 3DS RAM. */
#ifndef P4_SKIN_POSE_3DS_H
#define P4_SKIN_POSE_3DS_H
#include <stddef.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define P4_SKIN_POSE_SPANS 7
#define P4_SKIN_POSE_BUDGET (2u * 1024u * 1024u)
typedef struct { const void *data; size_t size; } P4SkinPoseSpan;
typedef struct { unsigned char *data; size_t size[P4_SKIN_POSE_SPANS], allocated; } P4SkinPose;
static size_t p4_skin_pose_allocated;
static void p4_skin_pose_free(P4SkinPose *pose)
{
    p4_skin_pose_allocated -= pose->allocated;
    free(pose->data);
    memset(pose, 0, sizeof *pose);
}
static int p4_skin_pose_matches(const P4SkinPose *pose, const P4SkinPoseSpan spans[P4_SKIN_POSE_SPANS])
{
    size_t off = 0;
    if (!pose->data) return 0;
    for (unsigned i = 0; i < P4_SKIN_POSE_SPANS; i++) {
        if (pose->size[i] != spans[i].size) return 0;
        if (spans[i].size && memcmp(pose->data + off, spans[i].data, spans[i].size)) return 0;
        off += spans[i].size;
    }
    return 1;
}
/* World-space bone origins, projected at native screen dimensions.
 * Compare to the last baked pose, never to the last animation tick, so
 * slow motion accumulates until the mesh must be skinned again. */
static inline int p4_skin_distant(const float *bone, const float m[16])
{
    float w = m[3]*bone[12] + m[7]*bone[13] + m[11]*bone[14] + m[15];
    float scale2 = m[1]*m[1] + m[5]*m[5] + m[9]*m[9];
    /* A 180-unit figure projects to less than 108 pixels. */
    return w > 0 && scale2 > 0 && w*w > 40000.0f*scale2;
}

static inline int p4_skin_small_motion(const P4SkinPose *pose,
                                      const P4SkinPoseSpan spans[P4_SKIN_POSE_SPANS],
                                      const float m[16])
{
    if (!pose->data || pose->size[0] != spans[0].size) return 0;
    const float *prev = (const float *)pose->data;
    const float *now = (const float *)spans[0].data;
    for (size_t i = 0; i < spans[0].size / sizeof(float); i += 16) {
        const float *a = prev+i, *b = now+i;
        /* Bound rotation as well as translation for hands and accessories. */
        for (int j = 0; j < 12; j += 4)
            for (int k = 0; k < 3; ++k)
                if (!(fabsf(a[j+k]-b[j+k]) <= .04f)) return 0;
        float dx = b[12]-a[12], dy = b[13]-a[13], dz = b[14]-a[14];
        if (!(dx*dx + dy*dy + dz*dz <= 9.0f)) return 0;
        float w = m[3]*b[12] + m[7]*b[13] + m[11]*b[14] + m[15];
        float dw = m[3]*dx + m[7]*dy + m[11]*dz;
        if (!(w > 0 && w > dw)) return 0;
        for (int k = 0; k < 2; ++k) {
            float x = m[k]*b[12] + m[k+4]*b[13] + m[k+8]*b[14] + m[k+12];
            float delta = m[k]*dx + m[k+4]*dy + m[k+8]*dz;
            if (!(fabsf(delta*w - x*dw) * (k ? 120 : 200) <= .8f*w*(w-dw))) return 0;
        }
    }
    /* Only the skeleton may differ. Check the original mesh, weights,
     * bind matrices and material bytes just like the exact pose cache. */
    P4SkinPoseSpan check[P4_SKIN_POSE_SPANS];
    memcpy(check, spans, sizeof check);
    check[0].data = pose->data;
    return p4_skin_pose_matches(pose, check);
}

static void p4_skin_pose_store(P4SkinPose *pose, const P4SkinPoseSpan spans[P4_SKIN_POSE_SPANS])
{
    size_t size = 0, off = 0;
    for (unsigned i = 0; i < P4_SKIN_POSE_SPANS; i++) {
        if (spans[i].size > P4_SKIN_POSE_BUDGET - size) { p4_skin_pose_free(pose); return; }
        size += spans[i].size;
    }
    if (!size) { p4_skin_pose_free(pose); return; }
    if (pose->allocated != size) {
        p4_skin_pose_free(pose);
        if (size > P4_SKIN_POSE_BUDGET - p4_skin_pose_allocated) return;
        pose->data = malloc(size);
        if (!pose->data) return;
        pose->allocated = size;
        p4_skin_pose_allocated += size;
    }
    for (unsigned i = 0; i < P4_SKIN_POSE_SPANS; i++) {
        if (spans[i].size) memcpy(pose->data + off, spans[i].data, spans[i].size);
        pose->size[i] = spans[i].size;
        off += spans[i].size;
    }
}
#endif
