#include <assert.h>
#include "../skin_pose_3ds.h"
int main(void) {
 unsigned char bytes[7][16]={{0}};
 P4SkinPose pose={0}; P4SkinPoseSpan spans[7];
 for (int i=0;i<7;i++) spans[i]=(P4SkinPoseSpan){bytes[i],16};
 assert(!p4_skin_pose_matches(&pose,spans));
 p4_skin_pose_store(&pose,spans); assert(p4_skin_pose_matches(&pose,spans));
 for(int i=0;i<7;i++) {
  bytes[i][5]++;assert(!p4_skin_pose_matches(&pose,spans));
  p4_skin_pose_store(&pose,spans);assert(p4_skin_pose_matches(&pose,spans));
 }
 spans[3]=(P4SkinPoseSpan){NULL,0};assert(!p4_skin_pose_matches(&pose,spans));
 p4_skin_pose_store(&pose,spans);assert(p4_skin_pose_matches(&pose,spans));
 p4_skin_pose_free(&pose);assert(!p4_skin_pose_allocated);
 spans[0].size=P4_SKIN_POSE_BUDGET+1u;
 p4_skin_pose_store(&pose,spans);assert(!pose.data&&!p4_skin_pose_allocated);
 return 0;
}
