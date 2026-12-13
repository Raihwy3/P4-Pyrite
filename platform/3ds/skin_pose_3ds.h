/* Exact pose reuse. Sources can change in place: compare their bytes, never
 * just their pointers. A fixed total budget bounds additional New 3DS RAM. */
#ifndef P4_SKIN_POSE_3DS_H
#define P4_SKIN_POSE_3DS_H
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#define P4_SKIN_POSE_SPANS 7
#define P4_SKIN_POSE_BUDGET (4u * 1024u * 1024u)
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
