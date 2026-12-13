#include <assert.h>
#include <math.h>
#include <string.h>
#include "citro3d_p4.h"

int citro3d_p4_atomic_draw(const void *v,const uint16_t *i,uint32_t count,const float d[24][4],GLuint t)
{(void)v;(void)i;(void)count;(void)d;(void)t;return 0;}
void citro3d_p4_wait_gpu(void) {p4_3ds_geometry_fence();}
static unsigned draws;
static P4ClipVertex submitted[3];
static GLuint submitted_texture;
static P4C3dDrawState submitted_state;
GLuint p4gl_3ds_bound_tex(void) { return 73; }
int p4gl_texture_bind(uint32_t raster) { return raster != 0; }
void p4gl_gs_alpha_apply(uint64_t alpha) { (void)alpha; p4_3ds_draw_state.blend = 1; }
void p4gl_sky_apply_blend(void) { p4_3ds_draw_state.blend = 1; }
void p4gl_depth_apply_values(int test, int write) { p4_3ds_draw_state.ztest=test; p4_3ds_draw_state.zwrite=write; }
void p4gl_depth_apply(void) { p4gl_depth_apply_values(1,0); }
void p4gl_depth_restore(void) {}
int32_t p4gl_gs_test_func(uint32_t test) { return test; }
float p4gl_gs_test_ref(uint32_t test) { return (float)test; }
int32_t p4gl_sky_alpha_func(void) { return 6; }
float p4gl_sky_alpha_ref(void) { return 64; }
static void disable(GLenum e) { (void)e; p4_3ds_draw_state.blend=0; }
void (P4GL_APIENTRY *p4gl_glDisable)(GLenum) = disable;
void citro3d_p4_clip_draw(GLenum mode, const P4ClipVertex *verts, uint32_t n,
                          const void *indices, GLenum type, uint32_t count,
                          GLuint texture, const P4C3dDrawState *state)
{
    assert(mode == GL_TRIANGLES && n == 3 && count == 3);
    if(indices) { assert(type == GL_UNSIGNED_INT); assert(((const uint32_t *)indices)[0]==0); }
    memcpy(submitted, verts, sizeof submitted); submitted_texture=texture;
    submitted_state=*state; draws++;
}
static void equal(float a, float b) { assert(fabsf(a-b)<1e-5f); }
int main(void)
{
    struct { float pos[3], nrm[3], uv[2]; unsigned char rgba[4]; float uv2[2]; } v[3] = {0};
    for (int i=0;i<3;i++) {
        v[i].pos[0]=i; v[i].nrm[2]=1; v[i].uv[0]=0.25f; v[i].uv[1]=0.5f;
        v[i].uv2[0]=0.75f; v[i].uv2[1]=1; memset(v[i].rgba,255,4);
    }
    uint32_t ix[6]={2,1,0,0,1,2};
    p4_3ds_bind_buffer(GL_ARRAY_BUFFER,3);
    p4_3ds_buffer_data(GL_ARRAY_BUFFER,sizeof v,v,GL_STATIC_DRAW);
    p4_3ds_bind_buffer(GL_ELEMENT_ARRAY_BUFFER,5);
    p4_3ds_buffer_data(GL_ELEMENT_ARRAY_BUFFER,sizeof ix,ix,GL_STATIC_DRAW);
    float d[24][4]={{0}};
    for(int i=0;i<4;i++)d[i][i]=1;
    for(int i=0;i<3;i++){d[7+i][i]=1;d[20+i][i]=1;}
    for(int i=0;i<4;i++)d[16][i]=1;
    d[3][0]=10; d[3][3]=2; d[11][3]=1;
    d[16][0]=0.5f; d[15][3]=6;d[18][3]=64;
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,(void *)12,d);
    assert(draws==1 && submitted_texture==73);
    equal(submitted[2].pos[0],12); equal(submitted[2].pos[3],2);
    equal(submitted[0].col[0],0.5f);equal(submitted[0].col[1],1);
    equal(submitted[0].uv[0],0.25f);
    assert(submitted_state.alphaFunc==6);equal(submitted_state.alphaRef,64);
    d[19][3]=1;d[20][0]=2;d[22][0]=0.1f;
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,(void *)12,d);
    equal(submitted[0].uv[0],1.6f);
    d[17][3]=1;d[19][0]=0;d[19][1]=4;d[17][0]=1;
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,(void *)12,d);
    equal(submitted[0].col[0],0.75f);
    d[17][3]=0;d[10][3]=1;d[11][0]=0.25f;
    memset(v[0].rgba,0,3);
    p4_3ds_buffer_data(GL_ARRAY_BUFFER,sizeof v,v,GL_STATIC_DRAW);
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,(void *)12,d);
    equal(submitted[0].col[0],0.125f);
    unsigned before=draws;
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,(void *)sizeof ix,d);
    ix[3]=3;p4_3ds_buffer_data(GL_ELEMENT_ARRAY_BUFFER,sizeof ix,ix,GL_STATIC_DRAW);
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,(void *)12,d);
    assert(draws==before);
    GLuint del=3;p4_3ds_delete_buffers(1,&del);
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,(void *)12,d);
    assert(draws==before);
    P4ClipVertex clip[3]={0};for(int i=0;i<3;i++)clip[i].col[0]=1;
    P4ClipDrawParams params={0};params.color[0]=0.25f;params.raster=1;
    assert(p4_3ds_clip_draw(GL_TRIANGLES,clip,3,NULL,GL_UNSIGNED_INT,3,&params));
    equal(submitted[0].col[0],0.25f);equal(clip[0].col[0],1);
    assert(submitted_state.ztest && !submitted_state.zwrite);
    p4_3ds_geometry_shutdown();
    return 0;
}
