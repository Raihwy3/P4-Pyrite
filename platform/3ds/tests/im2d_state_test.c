/* Exercise the actual native Im2D dispatch and camera-texture update suppression. */
#define __3DS__ 1
#include "../../../src/render/p4gl_im2d.c"
#include "../../../src/render/p4gl_camera.c"
#include <assert.h>
static uint8_t guest_mem[4096];
uint8_t *p4_guest_base = guest_mem;
void *p4_g2h_slow(uint32_t a) { return a ? guest_mem + a : NULL; }
uint32_t p4_h2g_slow(const void *p) { return p ? (uint32_t)((const uint8_t *)p - guest_mem) : 0; }
GLuint p4gl_raster_image_texture(P4RwRaster *r) {(void)r;return 0;}
int p4gl_raster_is_frame(const P4RwRaster *r) {(void)r;return 0;}
int32_t func_003f5070(int32_t,uint32_t);
int32_t RpSkyRenderStateSet(int32_t,uint32_t);
uint32_t p4gl_raster_texture(const P4RwRaster *r) {(void)r;return 0;}
void citro3d_p4_tex_parameter(GLuint id,GLenum name,GLint value) {(void)id;(void)name;(void)value;}
void citro3d_p4_tex_upload(GLuint id,int w,int h,const uint8_t *rgba) {(void)id;(void)w;(void)h;(void)rgba;}
void citro3d_p4_tex_sub_upload(GLuint id,int x,int y,int w,int h,const uint8_t *rgba) {(void)id;(void)x;(void)y;(void)w;(void)h;(void)rgba;}
void citro3d_p4_tex_delete(GLuint id) {(void)id;}
void citro3d_p4_wait_gpu(void) {}
int citro3d_p4_native_mesh_enabled(void) { return 0; }
size_t citro3d_p4_reclaim_static_meshes(void) { return 0; }
int citro3d_p4_stereo_autofocus(void) { return 0; }
void citro3d_p4_stereo_camera(float near_clip, float far_clip, float focus_depth) { (void)near_clip;(void)far_clip;(void)focus_depth; }
float citro3d_p4_clip_horizontal_scale(void) { return 1.0f; }
void p4gl_readback_virtual_size(uint32_t *w,uint32_t *h) {*w=640;*h=448;}
SDL_Window *p4pc_pad_sdl_window(void) {return NULL;}
int p4_battle_sim_renderless;
static int clears;
void citro3d_p4_clear(GLbitfield bits,const float rgba[4]) {(void)bits;(void)rgba;clears++;}
static P4C3dDrawState recorded[4];static int calls;
void citro3d_p4_im2d_draw(GLenum mode,const P4Sky2Vertex *v,int32_t n,const uint16_t *ix,int32_t ni,GLuint tex,const P4C3dDrawState *state) {
 (void)mode;(void)v;(void)n;(void)ix;(void)ni;(void)tex;
 assert(calls<4);recorded[calls++]=*state;
}
void citro3d_p4_im2d_alpha_passes(GLenum mode,const P4Sky2Vertex *v,int32_t n,const uint16_t *ix,int32_t ni,GLuint tex,const P4C3dDrawState *state,int fail) {
 P4C3dDrawState pass=*state;
 citro3d_p4_im2d_draw(mode,v,n,ix,ni,tex,&pass);
 if(!fail) return;
 pass.alphaInvert=1;
 if(fail==1) pass.zwrite=0;
 else if(fail==2) pass.colorMaskDisabled=15;
 else if(fail==3) pass.colorMaskDisabled|=8u;
 citro3d_p4_im2d_draw(mode,v,n,ix,ni,tex,&pass);
}
int main(void) {
 P4Sky2Vertex vertices[3]={0};
 func_003f5070(P4GL_RS_ZTESTENABLE,0);func_003f5070(P4GL_RS_ZWRITEENABLE,1);
 /* ATEST NEVER + FB_ONLY would suppress depth without the invisible-mask exception. */
 RpSkyRenderStateSet(3,0x1001);
 assert(im2d_draw(GL_TRIANGLES,vertices,3,NULL,0));
 assert(calls==1&&recorded[0].zwrite&&recorded[0].depthAlways&&recorded[0].alphaFunc==0);
 calls=0;for(int i=0;i<3;i++)vertices[i].a=114;
 /* GEQUAL 127, AFAIL FB_ONLY: passing fragments write depth, failing ones do not. */
 RpSkyRenderStateSet(3,1u|(5u<<1)|(127u<<4)|(1u<<12));
 assert(im2d_draw(GL_TRIANGLES,vertices,3,NULL,0));
 assert(calls==2&&recorded[0].alphaFunc==5&&!recorded[0].alphaInvert&&recorded[0].zwrite);
 assert(recorded[1].alphaInvert&&!recorded[1].zwrite);
 calls=0;RpSkyRenderStateSet(3,1u|(5u<<1)|(127u<<4)|(3u<<12));
 assert(im2d_draw(GL_TRIANGLES,vertices,3,NULL,0));
 assert(calls==2&&(recorded[1].colorMaskDisabled&8u));
 calls=0;p4gl_frame_mask_set(0x00ffffffu);RpSkyRenderStateSet(3,0);
 assert(im2d_draw(GL_TRIANGLES,vertices,3,NULL,0));
 assert(calls==1&&recorded[0].colorMaskDisabled==7);
 assert(p4_3ds_draw_state.colorMaskDisabled==0);

 /* Field shadow cameras (CAMERATEXTURE) must succeed at BeginUpdate so the
  * game saves/restores actor model colors, while suppressing main-target draws. */
 P4RwRaster *main_fb = (P4RwRaster *)(guest_mem + 0x100);
 main_fb->cType = 2; /* rwRASTERTYPECAMERA */
 main_fb->width = 640; main_fb->height = 448;
 P4RwRaster *shadow_fb = (P4RwRaster *)(guest_mem + 0x200);
 shadow_fb->cType = P4_RASTER_TYPE_CAMERATEXTURE;
 shadow_fb->width = 128; shadow_fb->height = 128;
 uint8_t *main_cam = guest_mem + 0x300;
 uint8_t *shadow_cam = guest_mem + 0x500;
 uint32_t main_fb_addr = 0x100, shadow_fb_addr = 0x200;
 memcpy(main_cam + P4_CAMERA_FRAMEBUFFER, &main_fb_addr, 4);
 memcpy(shadow_cam + P4_CAMERA_FRAMEBUFFER, &shadow_fb_addr, 4);

 /* Top-level shadow camera update (FldShadow_CasterStep outside mainDraw). */
 calls = 0; clears = 0;
 assert(func_003f6a10(NULL, shadow_cam, 0) == 1);
 assert(p4gl_camera_current() == shadow_cam);
 assert(!p4gl_gl_prepare_draw() && !p4gl_gl_draw_enabled());
 int tw = 0, th = 0;
 assert(p4gl_target_size(&tw, &th) && tw == 128 && th == 128);
 p4gl_glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
 assert(im2d_draw(GL_TRIANGLES, vertices, 3, NULL, 0));
 assert(calls == 0 && clears == 0);
 assert(func_003f73d0(NULL, shadow_cam, 0) == 1);
 assert(p4gl_camera_current() == NULL);
 assert(p4gl_gl_prepare_draw() && p4gl_gl_draw_enabled());

 /* Nested shadow camera update inside an active main camera update. */
 assert(func_003f6a10(NULL, main_cam, 0) == 1);
 assert(p4gl_camera_current() == main_cam && p4gl_gl_prepare_draw());
 assert(func_003f6a10(NULL, shadow_cam, 0) == 1);
 assert(p4gl_camera_current() == shadow_cam && !p4gl_gl_prepare_draw());
 assert(im2d_draw(GL_TRIANGLES, vertices, 3, NULL, 0));
 assert(calls == 0);
 assert(func_003f73d0(NULL, shadow_cam, 0) == 1);
 assert(p4gl_camera_current() == main_cam && p4gl_gl_prepare_draw());
 assert(im2d_draw(GL_TRIANGLES, vertices, 3, NULL, 0));
 assert(calls == 1);
 assert(func_003f73d0(NULL, main_cam, 0) == 1);
 assert(p4gl_camera_current() == NULL);

 /* Unbacked CAMERATEXTURE bound to Im2D (crossfade) skips cleanly. */
 calls = 0;
 func_003f5070(P4GL_RS_TEXTURERASTER, shadow_fb_addr);
 assert(im2d_draw(GL_TRIANGLES, vertices, 3, NULL, 0) == 1);
 assert(calls == 0);
 func_003f5070(P4GL_RS_TEXTURERASTER, 0);
 return 0;
}
