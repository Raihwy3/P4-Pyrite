#ifndef P4_3DS_CITRO3D_P4_H
#define P4_3DS_CITRO3D_P4_H

#include <stdint.h>
#include "p4gl.h"
#include "p4gl_gl.h"

/* Game-thread elapsed timings, reset at presentation. */
extern uint64_t p4_3ds_mesh_ticks, p4_3ds_cache_ticks, p4_3ds_skin_ticks, p4_3ds_sleep_ticks;
extern unsigned p4_3ds_sparse_saved;
typedef struct {
    int sampling;
    unsigned transformed_vertices, reprojected_vertices, parallel_draws;
    unsigned parallel_skin_vertices, parallel_pack_triangles;
    unsigned skin_total_verts, skin_rigid_nrm, skin_rigid_nonrm;
    unsigned inside_pack_refs;
    unsigned culled_materials, culled_references;
    unsigned lod_draws, lod_saved_refs;
    uint64_t transform_ticks, worker_wait_ticks[2], pack_ticks;
} P4GeometryProfile;
extern P4GeometryProfile p4_3ds_geometry_profile;
typedef void (*P4WorkSlice)(void *context, uint32_t first, uint32_t end);
int p4_3ds_parallel_work(uint32_t count, uint32_t grain, unsigned workers,
                         P4WorkSlice run, void *context);

int  citro3d_p4_init(void);
void citro3d_p4_shutdown(void);
void citro3d_p4_present(void);
int citro3d_p4_bottom_drawn(void);
void citro3d_p4_wait_bottom_transfer(void);

typedef enum {
    P4_DISPLAY_NATIVE = 0, P4_DISPLAY_WIDE = 1, P4_DISPLAY_SSAA = 3
} P4DisplayMode;
typedef enum {
    P4_STEREO_STRENGTH, P4_STEREO_AUTO, P4_STEREO_CONVERGENCE,
    P4_STEREO_POPOUT, P4_STEREO_HUD, P4_STEREO_COUNT
} P4StereoOption;
int p4_3ds_movie_fill(void);
int p4_3ds_movie_fill_set(int fill);
int p4_3ds_display_mode(void);
int p4_3ds_display_set(P4DisplayMode mode);
int p4_3ds_stereo_option(P4StereoOption option);
int p4_3ds_stereo_adjust(P4StereoOption option, int direction);
int p4_3ds_stereo_save(void);
int citro3d_p4_display_actual(void);
int citro3d_p4_stereo_autofocus(void);
void citro3d_p4_stereo_camera(float near_clip, float far_clip, float focus_depth);
float citro3d_p4_clip_horizontal_scale(void);

void citro3d_p4_tex_upload(GLuint id, int w, int h, const uint8_t *rgba);
void citro3d_p4_tex_sub_upload(GLuint id, int x, int y, int w, int h, const uint8_t *rgba);
void citro3d_p4_tex_delete(GLuint id);
void citro3d_p4_tex_mark_glyph(GLuint id);
GLuint citro3d_p4_hud_atlas(const uint8_t *coverage);
GLuint citro3d_p4_camp_atlas(const uint8_t *coverage);
void citro3d_p4_tex_filter_portrait(GLuint id);

/* The desktop cache keeps CPU-skinned meshes in these buffers on 3DS. */
void p4_3ds_bind_buffer(GLenum target, GLuint id);
void p4_3ds_buffer_data(GLenum target, GLsizeiptr size, const void *data, GLenum usage);
void p4_3ds_delete_buffers(GLsizei count, const GLuint *ids);
void p4_3ds_atomic_elements(GLenum mode, GLsizei count, GLenum type,
                            const void *offset, const float d[24][4]);
typedef struct {
    uint16_t *indices;
    uint32_t count;
    int ordered;
} P4MeshStrip;
void p4_3ds_atomic_strip_elements(GLsizei count, const void *offset,
                                 const float d[24][4], const P4MeshStrip *strip);
int p4_3ds_clip_draw(GLenum mode, const P4ClipVertex *verts, uint32_t numVerts,
                     const void *indices, GLenum indexType, uint32_t count,
                     const P4ClipDrawParams *params);
void p4_3ds_geometry_shutdown(void);
void p4_3ds_geometry_fence(void);
void p4_3ds_geometry_clear_caches(void);
/* Move cached vertex data to CPU RAM after completing queued GPU readers. */
size_t p4_3ds_geometry_reclaim(size_t bytes, GLuint protected_buffer);
void citro3d_p4_wait_gpu(void);
int citro3d_p4_atomic_draw(const void *vertices, const uint16_t *indices, uint32_t count,
                           const float data[24][4], GLuint texture);
int citro3d_p4_native_mesh_enabled(void);
int citro3d_p4_uses_indexed_stream(void);
int citro3d_p4_array_fallback(void);
void citro3d_p4_field_ready(int ready);
int citro3d_p4_current_field(void);
void citro3d_p4_set_field(int field, int room);
unsigned citro3d_p4_scene_worker_limit(void);
int citro3d_p4_opaque_alpha_blend(GLuint texture);
GLuint p4gl_3ds_bound_tex(void);

typedef enum {
    P4_3DS_CULL_NONE,
    P4_3DS_KEEP_CW,
    P4_3DS_KEEP_CCW,
} P4C3dCull;

typedef struct {
    int blend, ztest, zwrite;
    int depthAlways; /* GL_ALWAYS also writes depth when the test is enabled. */
    unsigned colorMaskDisabled; /* RGBA bits 0..3: preserve the channel when set. */
    GLenum src, dst, blendEquation;
    float blendConstantAlpha;
    int alphaFunc, alphaInvert;
    float alphaRef;
    P4C3dCull cull;
} P4C3dDrawState;
extern P4C3dDrawState p4_3ds_draw_state;
typedef struct {
    uint32_t generation, first, count;
    float u_scale, v_scale;
    int strip, indexed;
    uint32_t lod_first, lod_count;
    float lod_error[3];
} P4StaticMesh;
int citro3d_p4_cpu_lod_enabled(void);
int citro3d_p4_lod_material(GLuint texture, const P4C3dDrawState *state, int constant_alpha);
uint32_t citro3d_p4_static_generation(void);
size_t citro3d_p4_reclaim_static_meshes(void);
int citro3d_p4_store_static_mesh(P4StaticMesh *mesh, const P4ClipVertex *vertices,
                                 uint32_t first, uint32_t end, const uint32_t *indices,
                                 uint32_t count, const P4MeshStrip *strip, GLuint texture);
int citro3d_p4_draw_static_mesh(const P4StaticMesh *mesh, const float d[24][4],
                                GLuint texture, const P4C3dDrawState *state);
void citro3d_p4_im2d_draw(GLenum mode, const P4Sky2Vertex *verts, int32_t numVerts,
                          const uint16_t *indices, int32_t numIndices,
                          GLuint texId, const P4C3dDrawState *state);
void citro3d_p4_im2d_alpha_passes(GLenum mode, const P4Sky2Vertex *verts, int32_t numVerts,
                                  const uint16_t *indices, int32_t numIndices,
                                  GLuint texture, const P4C3dDrawState *state, int fail);
#define C3D_P4_PACKED_VERTEX_SIZE 40u

typedef struct {
    void *vertices;
    uint32_t count;
    float u_scale, v_scale;
    uint32_t index_count;
} P4PackedTriangles;
typedef struct {
    uint32_t generation, first, count;
    float u_scale, v_scale;
    int indexed, strip;
} P4FrameMesh;

int citro3d_p4_redraw_mesh(const P4FrameMesh *mesh, GLuint texture, const P4C3dDrawState *state);
int citro3d_p4_draw_cached(const P4PackedTriangles *packed, GLuint texture,
                          const P4C3dDrawState *state, P4FrameMesh *mesh);
void citro3d_p4_clip_mesh(GLenum mode, const P4ClipVertex *verts, uint32_t first, uint32_t end,
                         const uint32_t *indices, uint32_t count, GLuint texture,
                         const P4C3dDrawState *state, const P4MeshStrip *strip,
                         P4PackedTriangles *packed, P4FrameMesh *mesh);
void citro3d_p4_clip_draw(GLenum mode, const P4ClipVertex *verts, uint32_t numVerts,
                          const void *indices, GLenum indexType, uint32_t count,
                          GLuint texture, const P4C3dDrawState *state);
void citro3d_p4_clear(GLbitfield bits, const float rgba[4]);
void citro3d_p4_tex_parameter(GLuint texture, GLenum pname, GLint value);
int citro3d_p4_tex_upload_yuv420(GLuint id, int w, int h,
                                 const uint8_t *y_plane, int y_stride,
                                 const uint8_t *u_plane, int u_stride,
                                 const uint8_t *v_plane, int v_stride);

#endif /* P4_3DS_CITRO3D_P4_H */
