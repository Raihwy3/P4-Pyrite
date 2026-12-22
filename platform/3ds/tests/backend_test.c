/* Exercise production submission and texture code with a recording GPU API. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <math.h>
#include "../citro3d_p4.c"
#include "../field_cache_3ds.h"
void p4pc_debug_dump_threads(void) {}
void p4_3ds_hitch_add_present(uint64_t ticks) { (void)ticks; }
int p4_3ds_touch_ui_draw(void) { return 0; }
int p4_3ds_touch_ui_active(void) { return 0; }
int p4pc_movie_is_active(void) { return 0; }
int p4_3ds_display_mode(void) { return P4_DISPLAY_NATIVE; }
int p4_3ds_pyrite_ui(void) { return 0; }
u32 p4_3ds_bottom_game_color(void) { return 0; }
int touch_ui_log_active(void) { return 0; }
void fsr3dsTevKernel(Fsr3dsKernel a, int b) { (void)a;(void)b; }
void fsr3dsTevReset(void) {}
int main(void)
{
    setenv("P4PC_3DS_GPU_MESH", "1", 1);
    assert(!citro3d_p4_init());
    unsigned char rgba[4*4*4];
    for (unsigned i=0;i<sizeof rgba;i++)rgba[i]=(unsigned char)i;
    citro3d_p4_tex_upload(4,4,4,rgba);
    C3dTexSlot *t=find_tex(4,0);assert(t && t->pw==8 && t->ph==8);
    const uint32_t *pixels=t->tex.data;
    assert(pixels[0]==0x00010203 && pixels[1]==0x04050607);
    assert(pixels[2]==0x10111213); /* Morton row 1 starts at index 2. */
    unsigned char patch[16]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    citro3d_p4_tex_sub_upload(4,-1,1,2,2,patch);
    assert(pixels[2]==0x05060708 && pixels[8]==0x0d0e0f10);
    assert(pixels[3]==0x14151617); /* Unchanged neighbor in the same tile. */
    citro3d_p4_tex_upload(4,4,4,NULL);
    for(unsigned i=0;i<64;i++)assert(pixels[i]==0);
    P4ClipVertex v[4]={0};
    for(unsigned i=0;i<4;i++){v[i].pos[3]=2;v[i].col[0]=1;v[i].uv[1]=0.25f;}
    P4C3dDrawState state={.ztest=1,.zwrite=1};
    citro3d_p4_clip_draw(GL_TRIANGLE_FAN,v,4,NULL,GL_UNSIGNED_INT,4,4,&state);
    submit_commands();
    assert(mock_vertices==6 && mock_draws==1);
    assert(mock_ztest && (mock_zwrite & GPU_WRITE_DEPTH));
    assert(s_vbuf[0].w==2 && s_vbuf[0].v==0.875f);
    assert(mock_matrix.r[0].y==1 && mock_matrix.r[1].x==-1);
    /* OpenGL near=-W -> PICA 0, far=+W -> PICA -W. */
    assert(mock_matrix.r[2].z*(-2)+mock_matrix.r[2].w*2==0);
    assert(mock_matrix.r[2].z*2+mock_matrix.r[2].w*2==-2);
    /* Depth-only/always-pass passes must not reject previously drawn surfaces. */
    assert(mock_zfunc==GPU_LEQUAL);
    state.depthAlways=1;
    citro3d_p4_clip_draw(GL_TRIANGLES,v,4,NULL,GL_UNSIGNED_INT,3,0,&state);
    submit_commands();
    assert(mock_zfunc==GPU_ALWAYS && (mock_zwrite & GPU_WRITE_DEPTH));
    state.depthAlways=0;
    unsigned previous=mock_vertices;
    citro3d_p4_clip_draw(GL_TRIANGLES,v,4,NULL,GL_UNSIGNED_INT,3,0,&state);
    submit_commands();
    assert(mock_vertices==previous+3);
    state.zwrite=0;
    citro3d_p4_clip_draw(GL_TRIANGLES,v,4,NULL,GL_UNSIGNED_INT,3,0,&state);
    submit_commands();
    assert(!(mock_zwrite & GPU_WRITE_DEPTH));
    uint32_t bad[3]={0,1,4};previous=mock_vertices;
    citro3d_p4_clip_draw(GL_TRIANGLES,v,4,bad,GL_UNSIGNED_INT,3,0,&state);
    submit_commands();
    assert(mock_vertices==previous);
    s_vbuf_pos=s_stream_capacity;previous=mock_begins;
    citro3d_p4_clip_draw(GL_TRIANGLES,v,4,NULL,GL_UNSIGNED_INT,3,0,&state);
    submit_commands();
    assert(mock_begins==previous+1 && s_vbuf_pos==3);
    /* The same padded atlas coordinates must select the same rows in UI and meshes. */
    P4Sky2Vertex ui[3]={0};
    for (unsigned i=0;i<3;i++) { ui[i].u=0.25f; ui[i].v=0.25f; }
    s_vbuf_pos=0;
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,4,&state);
    submit_commands();
    assert(s_vbuf[0].u==0.125f && s_vbuf[0].v==0.875f);
    C3dP4Vtx corner;
    UiTexCoords test_uv={0,0,0.5f,0.5f};
    ui[0].v=0;emit_vtx(&corner,ui,1,&test_uv);assert(corner.v==1);
    ui[0].v=1;emit_vtx(&corner,ui,1,&test_uv);assert(corner.v==0.5f);
    s_vbuf_pos=s_stream_capacity;
    previous=mock_vertices;
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,0,&state);
    submit_commands();
    assert(mock_vertices==previous+3 && s_vbuf_pos==3);

    /* Run the real GS decoder through the real GL shim into native submission.
     * Additive black must preserve the scene behind an opaque flare sprite. */
    p4gl_gs_alpha_apply(0x48);
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,4,&p4_3ds_draw_state);
    submit_commands();
    assert(mock_blend_eq==GPU_BLEND_ADD && mock_blend_src==GPU_SRC_ALPHA);
    assert(mock_blend_dst==GPU_ONE);
    assert(mock_blend_src_alpha==GPU_ONE && mock_blend_dst_alpha==GPU_ZERO);
    p4gl_gs_alpha_apply(0x42);
    citro3d_p4_clip_draw(GL_TRIANGLES,v,4,NULL,GL_UNSIGNED_INT,3,4,&p4_3ds_draw_state);
    submit_commands();
    assert(mock_blend_eq==GPU_BLEND_REVERSE_SUBTRACT && mock_blend_dst==GPU_ONE);
    p4gl_gs_alpha_apply(0x44);
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,4,&p4_3ds_draw_state);
    submit_commands();
    assert(mock_blend_eq==GPU_BLEND_ADD && mock_blend_dst==GPU_ONE_MINUS_SRC_ALPHA);
    p4gl_gs_alpha_apply(0x68ull | (64ull<<32));
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,4,&p4_3ds_draw_state);
    submit_commands();
    assert(mock_blend_src==GPU_CONSTANT_ALPHA && mock_blend_dst==GPU_ONE);
    assert(mock_blend_color==0x80000000u);
    p4gl_gs_alpha_apply(0);
    mock_logic_op = -1;
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,4,&p4_3ds_draw_state);
    submit_commands();
    assert(mock_logic_op==GPU_LOGICOP_COPY);
    p4gl_glDepthFunc(GL_ALWAYS);
    assert(p4_3ds_draw_state.depthAlways);
    p4gl_glDepthFunc(GL_LEQUAL);
    assert(!p4_3ds_draw_state.depthAlways);
    /* Mesh draws retain the shared indexed vertex layout and upload uniforms once. */
    struct {float pos[3],nrm[3],uv[2];uint8_t rgba[4];float uv2[2];} mesh[3]={0};
    uint32_t ix[3]={0,1,2};float data[24][4]={{0}};
    for(int i=0;i<4;i++)data[i][i]=1;
    data[3][0]=10;data[10][3]=1;data[17][3]=1;data[19][1]=100;
    p4_3ds_bind_buffer(GL_ARRAY_BUFFER,101);
    p4_3ds_buffer_data(GL_ARRAY_BUFFER,sizeof mesh,mesh,GL_STATIC_DRAW);
    p4_3ds_bind_buffer(GL_ELEMENT_ARRAY_BUFFER,102);
    p4_3ds_buffer_data(GL_ELEMENT_ARRAY_BUFFER,sizeof ix,ix,GL_STATIC_DRAW);
    unsigned before=s_vbuf_pos;
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,0,data);
    assert(mock_indexed_draws==1 && s_vbuf_pos==before);
    assert(mock_stride==44 && mock_attributes==5);
    assert(mock_uniforms[3].x==10 && mock_bools[0] && mock_bools[4]);
    const void *old=mock_buffer;
    /* Identical uploads preserve the cached GPU allocation. Changed data retires it. */
    p4_3ds_buffer_data(GL_ARRAY_BUFFER,sizeof mesh,mesh,GL_DYNAMIC_DRAW);
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,0,data);
    assert(mock_buffer==old);
    mesh[0].pos[0]=3;
    p4_3ds_buffer_data(GL_ARRAY_BUFFER,sizeof mesh,mesh,GL_DYNAMIC_DRAW);
    assert(((const float *)old)[0]==0); /* still alive while queued GPU work uses it */
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,0,data);
    assert(mock_buffer!=old && ((const float *)mock_buffer)[0]==3);
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,4,&state);
    submit_commands();
    assert(mock_stride==40 && mock_attributes==3 && !s_atomic_bound);
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,0,data);
    assert(s_atomic_bound);
    citro3d_p4_present();
    assert(mock_end_flags==GX_CMDLIST_FLUSH);
    /* The next GPU wait consumes old queued allocations before the retire list frees them. */
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,4,&state);
    submit_commands();
    assert(mock_pending_count==0 && mock_stride==40 && mock_attributes==3);
    assert(mock_vblank_waits == 0);
    /* The title's alpha-only rectangles must preserve visible RGB. */
    p4gl_frame_mask_set(0x00ffffffu);
    p4gl_frame_mask_apply();
    assert(p4_3ds_draw_state.colorMaskDisabled == 7);
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,4,&p4_3ds_draw_state);
    submit_commands();
    assert((mock_zwrite & GPU_WRITE_COLOR) == 8); /* alpha only */
    p4gl_frame_mask_restore();
    assert(p4_3ds_draw_state.colorMaskDisabled == 0);
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,4,&p4_3ds_draw_state);
    submit_commands();
    assert((mock_zwrite & GPU_WRITE_COLOR) == GPU_WRITE_COLOR);
    /* Invisible UI masks retain GS depth instead of flattening to z=0. */
    P4C3dDrawState depthMask={.zwrite=1,.depthAlways=1};
    ui[0].z=65535;ui[1].z=0;ui[2].z=51800;
    uint32_t first=s_vbuf_pos;
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,0,&depthMask);
    submit_commands();
    assert(mock_ztest && mock_zfunc==GPU_ALWAYS && (mock_zwrite & GPU_WRITE_DEPTH));
    assert(s_proj_2d.r[2].z==-1 && s_proj_2d.r[2].w==0);
    assert(s_vbuf[first].z==0 && fabsf(s_vbuf[first+1].z-.999f)<1e-6f);
    assert(fabsf(s_vbuf[first+2].z-(1.0f-51800.0f/65535.0f)*.999f)<1e-6f);
    depthMask.ztest=1;depthMask.zwrite=0;depthMask.depthAlways=0;
    citro3d_p4_im2d_draw(GL_TRIANGLES,ui,3,NULL,0,0,&depthMask);
    submit_commands();
    assert(mock_ztest && mock_zfunc==GPU_LEQUAL && !(mock_zwrite & GPU_WRITE_DEPTH));
    /* The same mask reaches indexed meshes and clipped effects. */
    p4gl_glColorMask(GL_TRUE,GL_FALSE,GL_TRUE,GL_FALSE);
    citro3d_p4_clip_draw(GL_TRIANGLES,v,3,NULL,GL_UNSIGNED_INT,3,4,&p4_3ds_draw_state);
    submit_commands();
    assert((mock_zwrite & GPU_WRITE_COLOR) == 5);
    p4gl_glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);

    /* Memory pressure may reclaim cached meshes, but only after queued GPU
     * readers complete. Protected uploads stay resident; CPU draws keep data. */
    p4_3ds_bind_buffer(GL_ARRAY_BUFFER,101);
    p4_3ds_bind_buffer(GL_ELEMENT_ARRAY_BUFFER,102);
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,0,data);
    assert(mock_pending_count);
    assert(!p4_3ds_geometry_reclaim(sizeof mesh,101));
    assert(!mock_pending_count);
    previous=mock_indexed_draws;
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,0,data);
    assert(mock_indexed_draws==previous+1 && mock_pending_count);
    assert(p4_3ds_geometry_reclaim(sizeof mesh,0)>=sizeof mesh);
    assert(!mock_pending_count);
    previous=mock_indexed_draws;
    first=s_vbuf_pos;
    data[3][3]=20;
    p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,0,data);
    submit_commands();
    assert(mock_indexed_draws==previous && mock_stride==40 && !s_atomic_bound);
    assert(s_vbuf_pos==first+3 && s_vbuf[first].x==13);
    /* A failed portrait/scene texture allocation retries after reclaiming
     * GPU mesh storage, retaining the actual texture bytes. */
    p4_3ds_bind_buffer(GL_ARRAY_BUFFER,103);
    p4_3ds_buffer_data(GL_ARRAY_BUFFER,sizeof mesh,mesh,GL_STATIC_DRAW);
    mock_texture_failures=1;
    citro3d_p4_tex_upload(77,4,4,rgba);
    C3dTexSlot *recovered=find_tex(77,0);
    assert(!mock_texture_failures && recovered && recovered->valid);
    assert(((const uint32_t *)recovered->tex.data)[2]==0x10111213);

    /* Recycling the streaming buffer starts a new dirty range at offset zero. */
    s_vbuf_pos = s_vbuf_flushed = s_stream_capacity - 1;
    citro3d_p4_clip_draw(GL_TRIANGLES,v,3,NULL,GL_UNSIGNED_INT,3,4,&state);
    assert(s_vbuf_pos == 3 && s_vbuf_flushed == 0);

    /* A texture lookup hint may collide, then point to a recycled slot. */
    const GLuint collision = 4 + 2 * MAX_TEX_SLOTS;
    citro3d_p4_tex_upload(collision,4,4,rgba);
    C3dTexSlot *other = find_tex(collision,0);
    assert(other && other != t && find_tex(4,0) == t);
    citro3d_p4_tex_delete(4);
    citro3d_p4_tex_upload(5,4,4,rgba);
    assert(find_tex(5,0) == t && !find_tex(4,0));
    assert(find_tex(collision,0) == other);

    /* Alpha-weighted RGBA8 mipmaps prevent dark fringing on transparent foliage
     * and deduplicate level 0 in linear memory. */
    uint8_t foliage[16 * 16 * 4];
    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < 16; ++x) {
            uint8_t *p = foliage + (y * 16 + x) * 4;
            if ((x & 1) == 0) { p[0] = 0; p[1] = 200; p[2] = 40; p[3] = 255; }
            else { p[0] = 0; p[1] = 0; p[2] = 0; p[3] = 0; }
        }
    }
    citro3d_p4_tex_upload(88, 16, 16, foliage);
    C3dTexSlot *fol = find_tex(88, 0);
    assert(fol && !fol->opaque && fol->format == GPU_RGBA8);
    assert(mip_level_count(fol) == 1);
    const u32 fol_base = (u32)texture_storage_size(fol);
    assert(install_linear_mips(fol, fol_base, 1));
    assert(fol->linear_data == NULL && fol->mip_mirror_in_linear && fol->resident_mips == 1);
    assert(s_linear_mip_bytes == (fol_base >> 2));
    const uint32_t *mip1 = (const uint32_t *)fol->tex.data + (fol_base >> 2);
    /* Every 2x2 quad has two (0,200,40,255) and two (0,0,0,0) texels -> (0,200,40,128). */
    assert(mip1[0] == ((0u << 24) | (200u << 16) | (40u << 8) | 128u));
    release_texture_mirror(fol);
    assert(s_linear_mip_bytes == 0 && fol->resident_mips == 0 && !fol->mip_mirror_in_linear);

    /* Validated dense ranges with span in (count/2, 3*count/4] use shared packing. */
    P4ClipVertex pv[64];
    memset(pv, 0, sizeof pv);
    for (unsigned i = 0; i < 64; ++i) { pv[i].pos[3] = 2.0f; pv[i].col[3] = 1.0f; }
    uint32_t pix[96];
    for (unsigned i = 0; i < 96; ++i) pix[i] = i < 64 ? i : (i - 64);
    StreamState pstream = clip_stream(NULL, &state);
    assert(draw_packed_triangles(pv, 0, 64, pix, 96, 1.0f, 1.0f, &pstream, 0, NULL, NULL) == 0);
    assert(draw_packed_triangles(pv, 0, 64, pix, 96, 1.0f, 1.0f, &pstream, 1, NULL, NULL) != 0);

    /* Stage 8B: Safe PICA static projection activates only after the first field
     * frame completes and forces non-indexed DrawArrays in fallback mode. */
    s_field_array_fallback = 1;
    s_static_projection_enabled = 1;
    s_field_ready = 1;
    s_field_first_frame = FIELD_FRAME_FIRST;
    assert(citro3d_p4_static_generation() == 0);
    s_field_first_frame = FIELD_FRAME_COMPLETE;
    assert(citro3d_p4_static_generation() != 0);
    P4StaticMesh smesh = {0};
    assert(citro3d_p4_store_static_mesh(&smesh, pv, 0, 64, pix, 96, NULL, 0));
    assert(!smesh.strip && smesh.count == 96);
    /* When the static pool fills with off-screen meshes (0 draws, >=4 misses),
     * begin_frame() recycles the pool in place for the new view. */
    const uint32_t old_gen = s_static_generation;
    s_static_pos = s_static_index_begin / sizeof *s_static_vbuf;
    s_static_draws_frame = 0;
    s_static_full_misses_frame = 0;
    s_static_indexed = 0;
    for (int m = 0; m < 4; ++m)
        assert(!citro3d_p4_store_static_mesh(&smesh, pv, 0, 64, pix, 96, NULL, 0));
    s_static_indexed = 1;
    assert(s_static_full_misses_frame == 4);
    s_in_frame = 0;
    begin_frame(0x000000FFu);
    assert(s_static_pos == 0 && s_static_generation != old_gen);
    assert(citro3d_p4_store_static_mesh(&smesh, pv, 0, 64, pix, 96, NULL, 0));
    citro3d_p4_reclaim_static_meshes();
    s_static_unavailable = 0;

    /* Stage 10: P4C3D v1 offline field cache validator accepts valid CRC32
     * payloads and rejects truncated, bad-magic, bad-CRC, or inverted bounds. */
    struct {
        P4FieldCacheHeader hdr;
        P4FieldCacheRecord rec;
    } cache_blob;
    memset(&cache_blob, 0, sizeof cache_blob);
    cache_blob.rec.material_hash = 0x12345678u;
    cache_blob.rec.first_vertex = 0;
    cache_blob.rec.vertex_span = 64;
    cache_blob.rec.index_count = 96;
    cache_blob.rec.flags = P4_3DS_CACHE_FLAG_DENSE | P4_3DS_CACHE_FLAG_STATIC_OK;
    cache_blob.rec.bounds_lo[0] = -1.0f; cache_blob.rec.bounds_hi[0] = 1.0f;
    cache_blob.rec.bounds_lo[1] = -2.0f; cache_blob.rec.bounds_hi[1] = 2.0f;
    cache_blob.rec.bounds_lo[2] = -3.0f; cache_blob.rec.bounds_hi[2] = 3.0f;
    cache_blob.hdr.magic = P4_3DS_FIELD_CACHE_MAGIC;
    cache_blob.hdr.version = P4_3DS_FIELD_CACHE_VERSION;
    cache_blob.hdr.field_id = 6;
    cache_blob.hdr.room_id = 15;
    cache_blob.hdr.record_count = 1;
    cache_blob.hdr.payload_crc32 = p4_3ds_crc32(&cache_blob.rec, sizeof cache_blob.rec);
    P4FieldCacheHeader parsed_hdr = {0};
    assert(p4_3ds_field_cache_validate(&cache_blob, sizeof cache_blob, &parsed_hdr));
    assert(parsed_hdr.field_id == 6 && parsed_hdr.room_id == 15 && parsed_hdr.record_count == 1);
    assert(!p4_3ds_field_cache_validate(&cache_blob, sizeof cache_blob - 1, NULL));
    cache_blob.hdr.payload_crc32 ^= 1u;
    assert(!p4_3ds_field_cache_validate(&cache_blob, sizeof cache_blob, NULL));
    cache_blob.hdr.payload_crc32 ^= 1u;
    cache_blob.rec.bounds_lo[0] = 5.0f;
    cache_blob.hdr.payload_crc32 = p4_3ds_crc32(&cache_blob.rec, sizeof cache_blob.rec);
    assert(!p4_3ds_field_cache_validate(&cache_blob, sizeof cache_blob, NULL));

    citro3d_p4_shutdown();
    return 0;
}
