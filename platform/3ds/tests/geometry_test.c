#include <assert.h>
#include <math.h>
#include <string.h>
#include "citro3d_p4.h"

int citro3d_p4_atomic_draw(const void *v,const uint16_t *i,uint32_t count,const float d[24][4],GLuint t)
{(void)v;(void)i;(void)count;(void)d;(void)t;return 0;}
int citro3d_p4_native_mesh_enabled(void) { return 0; }
int citro3d_p4_uses_indexed_stream(void) { return 0; }
int citro3d_p4_array_fallback(void) { return 0; }
int citro3d_p4_cpu_lod_enabled(void) { return 0; }
int citro3d_p4_lod_material(GLuint t, const P4C3dDrawState *s, int a) {(void)t;(void)s;(void)a;return 0;}
int citro3d_p4_display_actual(void) { return 0; }
static float test_clip_hscale = 1.0f;
float citro3d_p4_clip_horizontal_scale(void) { return test_clip_hscale; }
uint32_t citro3d_p4_static_generation(void) { return 0; }
size_t citro3d_p4_reclaim_static_meshes(void) { return 0; }
int citro3d_p4_store_static_mesh(P4StaticMesh *m, const P4ClipVertex *v, uint32_t first, uint32_t end,
                                 const uint32_t *ix, uint32_t count, const P4MeshStrip *strip, GLuint t)
{(void)m;(void)v;(void)first;(void)end;(void)ix;(void)count;(void)strip;(void)t;return 0;}
int citro3d_p4_draw_static_mesh(const P4StaticMesh *m, const float d[24][4], GLuint t, const P4C3dDrawState *s)
{(void)m;(void)d;(void)t;(void)s;return 0;}
int citro3d_p4_redraw_mesh(const P4FrameMesh *m, GLuint t, const P4C3dDrawState *s)
{(void)m;(void)t;(void)s;return 0;}
int citro3d_p4_draw_cached(const P4PackedTriangles *p, GLuint t, const P4C3dDrawState *s, P4FrameMesh *m)
{(void)p;(void)t;(void)s;(void)m;return 0;}
void citro3d_p4_wait_gpu(void) {p4_3ds_geometry_fence();}
static unsigned draws;
static P4ClipVertex submitted[3];
static GLuint submitted_texture;
static P4C3dDrawState submitted_state;
GLuint p4gl_3ds_bound_tex(void) { return 73; }
int p4gl_texture_bind(uint32_t raster) { return raster != 0; }
int p4gl_texture_bind_sampler(uint32_t raster,uint32_t sampler)
{ assert(sampler == 2); return raster != 0; }
void p4gl_gs_alpha_apply(uint64_t alpha) { (void)alpha; p4_3ds_draw_state.blend = 1; }
void p4gl_sky_apply_blend(void) { p4_3ds_draw_state.blend = 1; }
void p4gl_cull_apply(void) {}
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
    assert(mode == GL_TRIANGLES && n == 3 && (count == 3 || count == 96));
    if(indices) { assert(type == GL_UNSIGNED_INT); assert(((const uint32_t *)indices)[0]==0); }
    memcpy(submitted, verts, sizeof submitted); submitted_texture=texture;
    submitted_state=*state; draws++;
}
void citro3d_p4_clip_mesh(GLenum mode, const P4ClipVertex *verts, uint32_t first, uint32_t end,
                          const uint32_t *indices, uint32_t count, GLuint texture,
                          const P4C3dDrawState *state, const P4MeshStrip *strip,
                          P4PackedTriangles *packed, P4FrameMesh *mesh)
{
    (void)strip;(void)packed;(void)mesh;
    assert(first == 0);
    citro3d_p4_clip_draw(mode, verts, end - first, indices, GL_UNSIGNED_INT, count, texture, state);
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
    params.sampler=2; before=draws;
    assert(p4_3ds_clip_draw(GL_TRIANGLES,clip,3,NULL,GL_UNSIGNED_INT,3,&params));
    assert(draws==before+1 && submitted_texture==73);
    params.raster=0;
    assert(p4_3ds_clip_draw(GL_TRIANGLES,clip,3,NULL,GL_UNSIGNED_INT,3,&params));
    assert(draws==before+1);
    /* Stereo horizontal clip bounds: edge box rejected in mono (1.0), kept in stereo (1.05). */
    struct { float pos[3], nrm[3], uv[2]; unsigned char rgba[4]; float uv2[2]; } sv[3] = {0};
    sv[0].pos[0]=2.02f; sv[0].pos[1]=-0.2f; sv[0].pos[2]=2.0f;
    sv[1].pos[0]=2.04f; sv[1].pos[1]=-0.2f; sv[1].pos[2]=2.0f;
    sv[2].pos[0]=2.02f; sv[2].pos[1]= 0.2f; sv[2].pos[2]=2.0f;
    uint32_t six[96];
    for (int i=0;i<96;i++) six[i]=(uint32_t)(i%3);
    p4_3ds_bind_buffer(GL_ARRAY_BUFFER,9);
    p4_3ds_buffer_data(GL_ARRAY_BUFFER,sizeof sv,sv,GL_STATIC_DRAW);
    p4_3ds_bind_buffer(GL_ELEMENT_ARRAY_BUFFER,10);
    p4_3ds_buffer_data(GL_ELEMENT_ARRAY_BUFFER,sizeof six,six,GL_STATIC_DRAW);
    float sm[24][4]={{0}};
    sm[0][0]=1; sm[1][1]=1; sm[2][2]=101.f/99.f; sm[2][3]=1; sm[3][2]=-200.f/99.f;
    for (int i=0;i<4;i++) sm[16][i]=1;
    /* First draw builds bounds; second draw tests material_outside_clip with mono vs stereo. */
    before=draws;
    test_clip_hscale = 1.0f;
    p4_3ds_atomic_elements(GL_TRIANGLES,96,GL_UNSIGNED_INT,0,sm);
    /* Shift projection slightly so it's a cache miss with matching_range (triggers bounds cull). */
    sm[3][2]=-199.f/99.f;
    unsigned after_first=draws;
    p4_3ds_atomic_elements(GL_TRIANGLES,96,GL_UNSIGNED_INT,0,sm);
    assert(draws==after_first); /* Culled in mono! */
    test_clip_hscale = 1.05f;
    p4_3ds_atomic_elements(GL_TRIANGLES,96,GL_UNSIGNED_INT,0,sm);
    assert(draws==after_first+1); /* Survives in stereo! */
    test_clip_hscale = 1.0f;
    p4_3ds_geometry_shutdown();
    return 0;
}
