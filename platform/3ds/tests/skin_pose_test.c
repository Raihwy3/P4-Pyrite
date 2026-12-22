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
 float nodes[64]={0}, m[16]={0};
 m[0]=1; m[5]=2; m[11]=1;
 for(int i=14;i<64;i+=16) nodes[i]=600;
 assert(p4_skin_distant(nodes,m));
 nodes[14]=300;
 assert(!p4_skin_distant(nodes,m));
 nodes[14]=600;
 spans[0]=(P4SkinPoseSpan){nodes,sizeof nodes};
 p4_skin_pose_store(&pose,spans);
 nodes[60]=1;
 assert(!p4_skin_pose_matches(&pose,spans));
 assert(p4_skin_small_motion(&pose,spans,m));
 nodes[60]=2.5f;
 assert(!p4_skin_small_motion(&pose,spans,m));
 nodes[60]=1;
 nodes[48]=0.1f;
 assert(!p4_skin_small_motion(&pose,spans,m));
 nodes[48]=0;
 bytes[6][0]++;
 assert(!p4_skin_small_motion(&pose,spans,m));
 bytes[6][0]--;
 nodes[62]=-1;
 assert(!p4_skin_small_motion(&pose,spans,m));
 p4_skin_pose_free(&pose);
 assert(!p4_skin_pose_allocated);
 return 0;
}
