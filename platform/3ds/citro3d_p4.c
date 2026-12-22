/* Hardware-accelerated PICA200 (citro3d) renderer for P4PyriteCTR on New 3DS.
 * Handles Im2D quads/UI/text/portraits first, with a Morton-swizzled C3D_Tex cache
 * backed by Izanagi's p4gl_raster.c RGBA8 uploads. */
#include <3ds.h>
#include <citro3d.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "citro3d_p4.h"
#include "mesh_lod_3ds.h"
#include "touch_ui.h"
#include "p4pc/guest.h"
#include "vendor/PICASR/fsr3ds.h"
#include "../../build/3ds/p4_im2d_shbin.h"
#include "../../build/3ds/p4_atomic_shbin.h"
#include "../../build/3ds/p4_clip_shbin.h"
#include "../../build/3ds/p4_static_shbin.h"
#include "../../build/3ds/p4_upscale_shbin.h"
#include "../../build/3ds/p4_stereo_shbin.h"
#include "../../build/3ds/p4_stereo_clip_shbin.h"

uint64_t p4_3ds_mesh_ticks, p4_3ds_cache_ticks, p4_3ds_skin_ticks, p4_3ds_sleep_ticks;

#define MAX_TEX_SLOTS 1024
#define STREAM_BASE_VERTICES 32768
#define STREAM_LARGE_VERTICES 81920
#define STREAM_INDEX_MAX_VERTEX 65536
#define STREAM_INDEX_CAPACITY (2 * STREAM_INDEX_MAX_VERTEX)

typedef struct {
    float x, y, z, w;
    float r, g, b, a;
    float u, v;
} C3dP4Vtx;
_Static_assert(sizeof(C3dP4Vtx) == C3D_P4_PACKED_VERTEX_SIZE, "packed mesh cache stride");

static inline void pack_clip_vtx(C3dP4Vtx * __restrict dst, const P4ClipVertex * __restrict src,
                                 float us, float vs)
{
    dst->x = src->pos[0]; dst->y = src->pos[1]; dst->z = src->pos[2]; dst->w = src->pos[3];
    dst->r = src->col[0]; dst->g = src->col[1]; dst->b = src->col[2]; dst->a = src->col[3];
    dst->u = src->uv[0] * us;
    dst->v = 1.0f - src->uv[1] * vs;
}

typedef struct {
    GLuint id;
    C3D_Tex tex;
    void *linear_data;
    void *spare_data;
    int w, h;
    int pw, ph;
    int valid;
    int is_rgb565;
    int opaque;
    unsigned resident_mips;
    int mip_mirror_in_linear;
    unsigned glyph_cell;
    int glyph;
    int portrait_filtered;
    GPU_TEXCOLOR format;
    uint32_t gpu_read_epoch;
    uint32_t spare_read_epoch;
    GPU_TEXTURE_WRAP_PARAM wrap_s, wrap_t;
    GPU_TEXTURE_FILTER_PARAM filter;
} C3dTexSlot;

static int s_inited;
static int s_in_frame;
static C3D_RenderTarget *s_top;
static C3D_RenderTarget *s_right;
static int s_display_requested = -1;
static int s_display_actual = P4_DISPLAY_NATIVE;
static float s_stereo_slider, s_stereo_z, s_stereo_w, s_stereo_limit, s_stereo_hud;
static DVLB_s *s_stereo_dvlb;
static shaderProgram_s s_stereo_prog;
static int s_stereo_projection, s_stereo_fog, s_stereo_fog_range;
static int s_stereo_warp;
static DVLB_s *s_stereo_clip_dvlb;
static shaderProgram_s s_stereo_clip_prog;
static int s_stereo_clip_warp;
static C3D_RenderTarget *s_bottom;
static C3D_RenderTarget *s_world_target;
static C3dTexSlot s_world_texture;
typedef struct { float x, y, uv[3][2], rgba[4]; } C3dUpscaleVertex;
enum { UPSCALE_VERTICES = 18 };
static C3dUpscaleVertex *s_world_quad;
static u32 s_world_quad_phys;
static C3D_Mtx s_upscale_projection;
static int s_upscale_projection_loc;
static int s_scaled_unavailable;
static int s_picasr_enabled;
enum { WORLD_NATIVE = 0, WORLD_SHARPEN = 2 };
static DVLB_s *s_upscale_dvlb;
static shaderProgram_s s_upscale_prog;
static int s_upscale_failed;
static unsigned s_frame_upscale, s_gpu_upscale;
static int s_trace_upscale_complete;
enum { WORLD_WIDTH = 192, WORLD_HEIGHT = 320, WORLD_TEX_WIDTH = 256, WORLD_TEX_HEIGHT = 512 };
static int s_choice_scope, s_choice_draw, s_bottom_drawn, s_on_bottom;
static int s_bottom_choice;
static int s_dialogue_accent;
static int s_bottom_transfer_pending;
static unsigned s_choice_node_count;
static const void *s_choice_nodes[512];
static u32 s_top_transfer_flags;
static DVLB_s *s_dvlb;
static shaderProgram_s s_prog;
static DVLB_s *s_clip_dvlb;
static shaderProgram_s s_clip_prog;
static shaderProgram_s *s_stream_program;
static DVLB_s *s_static_dvlb;
static shaderProgram_s s_static_prog;
static int s_static_projection, s_static_fog, s_static_fog_range, s_static_use_fog;
static C3dP4Vtx *s_static_vbuf;
static uint32_t s_static_pos, s_static_generation = 1;
static int s_static_unavailable, s_static_indexed;
enum { STATIC_BYTES = 3 * 1024 * 1024 };
static uint32_t s_static_capacity = STATIC_BYTES;
static uint32_t s_static_index_begin = STATIC_BYTES;
static unsigned s_static_draws_frame, s_static_full_misses_frame;
enum { STATIC_LOD_BYTES = 256 * 1024, STATIC_LOD_REFS_PER_FRAME = 2 * LOD_MAX_REFS };
static uint32_t s_static_lod_bytes, s_static_lod_frame, s_static_lod_refs;
static uint16_t s_static_lod_indices[LOD_MAX_REFS];
static unsigned s_static_index_draws, s_static_index_refs;
static unsigned s_ui_draws_batched;
static const C3dP4Vtx *s_stream_buffer;
static int s_u_proj;
static DVLB_s *s_atomic_dvlb;
static shaderProgram_s s_atomic_prog;
static int s_atomic_data, s_atomic_uv, s_atomic_flags[5], s_atomic_bound;
static unsigned s_atomic_draws, s_atomic_indices, s_packed_reused;
static unsigned s_strip_draws, s_strip_vertices_saved;
static unsigned s_indexed_draws, s_indexed_saved, s_indexed_indices;
static unsigned s_alpha_draws_folded, s_alpha_vertices_reused;
static uint64_t s_wait_ticks, s_barrier_ticks, s_submit_ticks, s_upload_ticks;
static uint64_t s_hitch_mesh_ticks, s_hitch_wait_ticks, s_hitch_upload_ticks, s_hitch_sleep_ticks;

void p4_3ds_frame_render_times(double ms[4])
{
    const double scale = 1000.0 / SYSCLOCK_ARM11;
    ms[0] = s_hitch_mesh_ticks * scale;
    ms[1] = s_hitch_wait_ticks * scale;
    ms[2] = s_hitch_upload_ticks * scale;
    ms[3] = (s_hitch_sleep_ticks + p4_3ds_sleep_ticks) * scale;
}
static void bind_stream(shaderProgram_s *program, const C3dP4Vtx *buffer);
static C3D_Mtx s_proj_2d;
static C3D_Mtx s_proj_choices;
static C3D_Mtx s_proj_clip;
static const C3D_Mtx *s_stream_projection;
static int s_tev_textured = -1;
static C3dP4Vtx *s_vbuf;
static C3dP4Vtx *s_streams[2];
static uint16_t *s_indexbuf;
static uint32_t s_index_pos, s_index_flushed;
static int s_indexed_stream;
static int s_clip_indices;
static int s_field_ready, title_cpu_transform;
static int s_station_fallback;
static int s_station_frame_started;
static int s_field_assets, s_compact_field_buffers;
static int s_prepare_vram_textures, s_prepare_linear_mips, s_vram_textures;
static int s_field_array_fallback;
static int s_static_projection_enabled;
static int s_vram_promote_enabled;
static int s_dynres_enabled;
static int s_bg_cache_enabled;
static int s_diag_scissor;
static int s_dynres_active;
static unsigned s_dynres_high_streak, s_dynres_low_streak;
static uint64_t s_bg_prefix_hash;
static unsigned s_bg_prefix_draws;
static unsigned s_stationary_streak, s_stationary_frames;
static int s_test_field7; /* 0=safe, 1=vram, 2=static, 3=nocore1 */
static int s_test_vram_only, s_test_static_only, s_test_nocore1;
static unsigned s_test_trace_frames;
enum { FIELD_FRAME_FIRST, FIELD_FRAME_PENDING, FIELD_FRAME_COMPLETE };
static int s_field_first_frame;
enum { FIELD_COPIES_PER_FRAME = 2 };
static void *s_texture_staging[FIELD_COPIES_PER_FRAME];
static unsigned s_texture_staging_count, s_field_copies, s_field_mip_textures;
static size_t s_vram_texture_bytes, s_vram_mip_bytes, s_linear_mip_bytes;
static size_t s_texture_spare_bytes;
enum { RETIRED_PORTRAIT_LIMIT = 8 };
static void *s_retired_portraits[RETIRED_PORTRAIT_LIMIT];
static unsigned s_retired_portrait_count;
static unsigned s_vram_draws, s_textured_scene_draws, s_mip_draws;
static unsigned s_stream_slot, s_stream_capacity;
static unsigned s_stream_rollovers, s_clear_barriers, s_resource_barriers;
static uint32_t s_stream_emitted;
static uint32_t s_stream_generation;
static C3D_RenderTarget *s_active_target;
static uint32_t s_vbuf_pos;
static C3dTexSlot s_texs[MAX_TEX_SLOTS];
/* The game has 256 glyph rasters. The extra cells let queued draws keep
 * their previous pixels when the game's cache overwrites a glyph. */
enum { GLYPH_SIZE = 32, GLYPH_CELL = 40, GLYPH_ATLAS_W = 1024, GLYPH_ATLAS_H = 512,
       GLYPH_COLUMNS = GLYPH_ATLAS_W / GLYPH_CELL,
       GLYPH_CELLS = GLYPH_COLUMNS * (GLYPH_ATLAS_H / GLYPH_CELL) };
typedef struct {
    uint32_t released_frame;
    uint8_t used, retired, repeat;
} GlyphCell;
static GlyphCell s_glyph_cells[GLYPH_CELLS];
static C3dTexSlot s_glyph_atlas;
static int s_glyph_atlas_unavailable;
static C3D_Tex *s_bound_texture;
static C3dTexSlot *s_tex_lookup[2 * MAX_TEX_SLOTS];
static unsigned s_frames;
static unsigned s_draws_this_frame;
/* Citro3D publishes queue time asynchronously. Sample the finished frame at
 * the next wait and keep the counters from that same submission. */
typedef struct { unsigned draws, references; } PassWork;
enum { PASS_OPAQUE, PASS_BLEND, PASS_2D, PASS_COUNT };
static PassWork s_pass_work[PASS_COUNT];
static unsigned s_cull_draws;
static unsigned s_fast_clip_refs;
static unsigned s_static_refs;
static unsigned s_static_uniform_uploads;
static unsigned s_scaled_frames;
static unsigned s_gpu_sample_frame;
static float s_gpu_previous_ms;
static uint32_t s_gpu_epoch = 1;
static uint32_t s_static_read_epoch;
static unsigned s_queued_clear_commands, s_stereo_gx_entries;
/* End a batch with enough GX slots for a command list and three LCD transfers.
 * Leave room in the PICA buffer for state changes and finalization. */
enum { STEREO_GX_BUDGET = 8, STEREO_CMD_RESERVE_WORDS = 8192 };
static P4C3dDrawState s_applied_state;
static int s_applied_state_valid;

#define TOP_TRANSFER_FLAGS (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | \
    GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | \
    GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8))

typedef enum { PROJECTION_2D, PROJECTION_CLIP, PROJECTION_CHOICES, PROJECTION_STATIC } StreamProjection;

typedef struct {
    C3D_RenderTarget *target;
    C3dTexSlot *texture;
    u32 texture_param;
    P4C3dDrawState state;
    StreamProjection projection;
    float stereo_z, stereo_w;
    C3D_Mtx choice_matrix;
} StreamState;

typedef struct {
    StreamState stream;
    uint32_t first, count;
    int strip, indexed;
    C3D_ClearBits clear;
    u32 clear_color;
    float projection[4][4];
    float fog[4], fog_end, fog_inverse;
} FrameCommand;

#define MAX_FRAME_COMMANDS 1024
static FrameCommand s_commands[MAX_FRAME_COMMANDS];
static unsigned s_command_count;
static void submit_commands(void);
static void select_target(C3D_RenderTarget *target);
static void release_texture_mirrors(void);
static void release_glyph_atlas(void);
static int indexed_range_fits(uint32_t vertices, uint32_t first_index, uint32_t indices);
static uint32_t next_index_offset(const StreamState *stream, uint32_t count, int replayable);
static void record_indexed(const StreamState *stream, uint32_t first_index, uint32_t indices,
                           uint32_t vertices);

static uint32_t s_vbuf_flushed;
#define FRAME_STAT_WINDOW 120u
static uint32_t s_frame_us[FRAME_STAT_WINDOW];
static unsigned s_frame_stat_count;
static uint64_t s_last_present_tick;
static unsigned s_over_33ms, s_over_50ms;

static int cmp_u32_asc(const void *a, const void *b)
{
    const uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}

static void record_frame_timing(uint64_t now_tick)
{
    if (s_last_present_tick) {
        const uint64_t dt = now_tick - s_last_present_tick;
        const uint32_t us = (uint32_t)((dt * 1000000ull) / SYSCLOCK_ARM11);
        if (s_frame_stat_count < FRAME_STAT_WINDOW) s_frame_us[s_frame_stat_count++] = us;
        if (us > 33333u) ++s_over_33ms;
        if (us > 50000u) ++s_over_50ms;
    }
    s_last_present_tick = now_tick;
}

static void dump_frame_timing_summary(unsigned frame_num)
{
    if (!s_frame_stat_count) return;
    uint32_t sorted[FRAME_STAT_WINDOW];
    const unsigned n = s_frame_stat_count;
    memcpy(sorted, s_frame_us, n * sizeof(uint32_t));
    qsort(sorted, n, sizeof(uint32_t), cmp_u32_asc);
    const uint32_t p50 = sorted[n / 2u];
    const uint32_t p95 = sorted[(n * 95u) / 100u < n ? (n * 95u) / 100u : n - 1u];
    const uint32_t p99 = sorted[(n * 99u) / 100u < n ? (n * 99u) / 100u : n - 1u];
    const uint32_t worst = sorted[n - 1u];
    unsigned audio_empty = 0, audio_gaps = 0;
#ifdef __3DS__
    extern void p4_3ds_audio_diag_counts(unsigned *empty, unsigned *long_gaps);
    p4_3ds_audio_diag_counts(&audio_empty, &audio_gaps);
#endif
    fprintf(stderr, "[P4PyriteCTR] perf window frame %u (n=%u field=%d fallback=%d med=%.2fms p95=%.2fms p99=%.2fms worst=%.2fms over33=%u over50=%u linear_free=%uKiB vram_free=%uKiB audio_gaps=%u/%u dynres=%d stationary=%u workers=%u)\n",
            frame_num, n, citro3d_p4_current_field(), s_field_array_fallback,
            p50 * 0.001, p95 * 0.001, p99 * 0.001, worst * 0.001,
            s_over_33ms, s_over_50ms,
            (unsigned)(linearSpaceFree() / 1024u), (unsigned)(vramSpaceFree() / 1024u),
            audio_empty, audio_gaps, s_dynres_active, s_stationary_frames,
            citro3d_p4_scene_worker_limit());
    s_frame_stat_count = 0;
    s_over_33ms = 0;
    s_over_50ms = 0;
    s_stationary_frames = 0;
}
void p4_3ds_trace_title(int state, uint16_t buttons)
{
    static int previous = -1;
    if (state != previous || buttons) {
        fprintf(stderr, "[title] state=%d buttons=%04x\n", state, (unsigned)buttons);
    }
    if (state == 0)
        s_field_ready = s_field_assets = s_station_fallback = s_field_array_fallback = 0;
    previous = state;
}

static int current_field = -1;

int citro3d_p4_current_field(void)
{
    return current_field;
}

void citro3d_p4_set_field(int field, int room)
{
    current_field = field;
    /* The first outdoor station scene has repeatedly frozen after its
     * resources load. Keep it on the CPU-projected triangle path. */
    s_station_fallback = field == 17 && room == 3;
    s_test_vram_only = (field == 7 && s_test_field7 == 1);
    s_test_static_only = (field == 7 && s_test_field7 == 2);
    s_test_nocore1 = (field == 7 && s_test_field7 == 3);
    /* The static-cache / indexed-stream / VRAM-mirror path freezes on the
     * first field frame on real New 3DS hardware across every tested field
     * (17:3, 8:2, 7:*, 100:3). Keep all fields on the hardware-verified
     * CPU-projected triangle-array path unless explicitly opted in. */
    const char *static_opt = getenv("P4PC_3DS_STATIC_CACHE");
    s_field_array_fallback = !(static_opt && static_opt[0] == '1') && !s_test_nocore1;
    s_station_frame_started = 0;
}

unsigned citro3d_p4_scene_worker_limit(void)
{
    static int env_workers = -1;
    if (env_workers < 0) {
        const char *v = getenv("P4PC_3DS_WORKERS");
        env_workers = (v && (v[0] == '0' || v[0] == '1' || v[0] == '2')) ? (v[0] - '0') : -2;
    }
    if (env_workers >= 0) return (unsigned)env_workers;
    /* Enable both core 2 and core 1 workers unless nocore1 is requested. */
    return s_test_nocore1 ? 1 : 2;
}

static int field_cache_has_readers(void)
{
    if (s_static_read_epoch == s_gpu_epoch || s_glyph_atlas.gpu_read_epoch == s_gpu_epoch)
        return 1;
    for (unsigned i = 0; i < s_command_count; ++i) {
        const StreamState *stream = &s_commands[i].stream;
        if (stream->projection == PROJECTION_STATIC ||
            (stream->texture && (stream->texture->linear_data || stream->texture == &s_glyph_atlas)))
            return 1;
    }
    if (s_vram_texture_bytes || s_linear_mip_bytes) {
        for (unsigned i = 0; i < MAX_TEX_SLOTS; ++i)
            if (s_texs[i].linear_data && s_texs[i].gpu_read_epoch == s_gpu_epoch) return 1;
    }
    return 0;
}

void citro3d_p4_field_ready(int ready)
{
    s_field_assets = 1;
    if (!ready && (s_static_vbuf || s_vram_texture_bytes || s_linear_mip_bytes || s_glyph_atlas.valid)) {
        /* Movie frames can retire all old field reads before the next room
         * starts. Only fence when this storage still has a reader. */
        if (field_cache_has_readers()) citro3d_p4_wait_gpu();
        else p4_3ds_geometry_fence();
        release_texture_mirrors();
        release_glyph_atlas();
        citro3d_p4_reclaim_static_meshes();
        s_static_read_epoch = 0;
    }
    if (!ready) {
        s_static_unavailable = 0;
        s_dynres_active = 0;
        s_dynres_high_streak = s_dynres_low_streak = 0;
        s_bg_prefix_draws = 0;
        s_stationary_streak = 0;
        p4_3ds_geometry_clear_caches();
    }
    if (ready != s_field_ready) {
        s_prepare_vram_textures = ready && s_vram_textures && (!s_field_array_fallback || s_test_vram_only);
        s_prepare_linear_mips = ready && s_vram_textures && s_field_array_fallback && !s_test_vram_only;
        s_field_first_frame = FIELD_FRAME_FIRST;
        s_field_copies = s_field_mip_textures = 0;
        s_test_trace_frames = (ready && s_test_field7) ? 5u : 0u;
    }
    s_field_ready = ready;
}

typedef struct {
    const void *window;
    float left, top, right, height;
    float first_row;
    int count;
} ChoiceTouch;

static int lcd_replies;
static ChoiceTouch choice_touch_pending, choice_touch_visible;
static float choice_left, choice_top, choice_width, choice_height;

static const void *message_window(int handle)
{
    /* D_00881808 is the window-pointer field of the manager's 32-byte entry. */
    if (!p4_guest_base || handle < 0 || handle >= 64) return NULL;
    uint32_t guest_window;
    memcpy(&guest_window, P4_G2H(0x00881808u + (uint32_t)handle * 32u), sizeof guest_window);
    return guest_window && guest_window < P4_GUEST_SIZE ? P4_G2H(guest_window) : NULL;
}

void p4_3ds_choice_phase(int handle, int operation)
{
    if (s_choice_scope) lcd_replies = touch_ui_reply_phase(handle, operation);
}

void p4_3ds_choice_touch_rows(int handle, float left, float right,
                             float first_row, int count)
{
    if (!s_choice_scope || count <= 0) return;
    if (lcd_replies) return;
    choice_touch_pending = (ChoiceTouch){
        message_window(handle),
        (left - choice_left) * 320.0f / choice_width, choice_top,
        (right - choice_left) * 320.0f / choice_width, choice_height,
        first_row, count
    };
}

int p4_3ds_choice_touch(const void *window)
{
    extern int p4_3ds_touch_point(unsigned *x, unsigned *y);
    extern void p4_3ds_touch_consume(void);
    int row_hit=touch_ui_reply_tap(window);
    if(row_hit!=-2) return row_hit;
    const ChoiceTouch *hit = &choice_touch_visible;
    unsigned x, y;

    if (!hit->window || window != hit->window || !p4_3ds_touch_point(&x, &y) ||
        x < hit->left || x >= hit->right)
        return -1;
    const float row = (hit->top + y * hit->height / 240.0f - hit->first_row) / 30.0f;
    if (row < 0 || row >= hit->count)
        return -1;
    p4_3ds_touch_consume();
    return (int)row;
}

typedef struct {
    const void *sprite;
    const void *window;
    float x, y;
} DialogueIndicator;

static DialogueIndicator indicator_queue[32], indicator_setup;
static unsigned indicator_count;
static const DialogueIndicator *indicator_draw;
static const void *dialogue_pending, *dialogue_visible;

void p4_3ds_indicator_setup(int handle, float x, float y)
{
    if(handle>=0) touch_ui_log_ready(handle);
    indicator_setup = (DialogueIndicator){ .window = message_window(handle), .x = x, .y = y };
}

void p4_3ds_indicator_tag(const void *sprite)
{
    if (!indicator_setup.window || indicator_setup.x == 0.0f ||
        indicator_count == sizeof indicator_queue / sizeof *indicator_queue)
        return;
    indicator_queue[indicator_count] = indicator_setup;
    indicator_queue[indicator_count++].sprite = sprite;
}

void p4_3ds_indicator_draw(const void *sprite)
{
    extern int p4pc_movie_is_active(void);
    indicator_draw = NULL;
    if (!sprite || !indicator_count || !s_bottom || s_bottom_choice || p4pc_movie_is_active()) return;
    for (unsigned i = 0; i < indicator_count; ++i) {
        if (indicator_queue[i].sprite == sprite) {
            indicator_draw = &indicator_queue[i];
            indicator_queue[i].sprite = NULL;
            return;
        }
    }
}

int p4_3ds_dialogue_touch(const void *window)
{
    extern int p4_3ds_touch_point(unsigned *x, unsigned *y);
    extern void p4_3ds_touch_consume(void);
    unsigned x, y;
    int log_hit=touch_ui_log_tap(window);
    if(log_hit>=0) return log_hit;
    if (!window || window != dialogue_visible || !p4_3ds_touch_point(&x, &y) ||
        x >= 320 || y >= 240)
        return 0;
    p4_3ds_touch_consume();
    return 1;
}

void p4_3ds_choice_bounds(float left, float top, float right, float bottom)
{
    if (!s_choice_scope) return;
    /* Fit within 320x240 at the same proportions as the top LCD. */
    const float centerX = (left + right) * 0.5f;
    const float centerY = (top + bottom) * 0.5f;
    const float widthToHeight = (320.0f / 400.0f) * (640.0f / 448.0f);
    const float width = fmaxf(right - left, (bottom - top) * widthToHeight);
    const float halfHeight = width / (2.0f * widthToHeight);
    choice_left = centerX - width * 0.5f;
    choice_top = centerY - halfHeight;
    choice_width = width;
    choice_height = 2.0f * halfHeight;
    Mtx_OrthoTilt(&s_proj_choices, centerX - width * 0.5f, centerX + width * 0.5f,
                 centerY + halfHeight, centerY - halfHeight, -1.0f, 1.0f, true);
    s_proj_choices.r[2] = s_proj_2d.r[2];
}

int p4_3ds_choice_scope(int enabled)
{
    const int previous = s_choice_scope;
    s_choice_scope = enabled && s_bottom != NULL;
    if (s_choice_scope && !previous)
        p4_3ds_choice_bounds(12.0f, 112.0f, 612.0f, 478.0f);
    return previous;
}

int p4_3ds_choice_route(int enabled)
{
    const int previous = s_choice_draw;
    s_choice_draw = enabled && s_bottom != NULL;
    if (!s_choice_draw) s_on_bottom = 0;
    return previous;
}

void p4_3ds_choice_queue_node(const void *node)
{
    if (!node || !s_choice_scope || s_choice_node_count == 511) return;
    unsigned slot = ((uintptr_t)node >> 4) % 512;
    while (s_choice_nodes[slot] && s_choice_nodes[slot] != node)
        slot = (slot + 1) % 512;
    if (!s_choice_nodes[slot]) {
        s_choice_nodes[slot] = node;
        ++s_choice_node_count;
    }
}

int p4_3ds_choice_route_node(const void *node)
{
    if (!s_choice_node_count || s_choice_draw)
        return s_choice_draw;
    unsigned slot = ((uintptr_t)node >> 4) % 512;
    while (s_choice_nodes[slot] && s_choice_nodes[slot] != node)
        slot = (slot + 1) % 512;
    return p4_3ds_choice_route(s_choice_draw || s_choice_nodes[slot] == node);
}

int citro3d_p4_bottom_drawn(void) { return s_bottom_drawn; }

static void flush_vbuf(void)
{
    if (s_vbuf_pos > s_vbuf_flushed) {
        GSPGPU_FlushDataCache(s_vbuf + s_vbuf_flushed,
                              (u32)(s_vbuf_pos - s_vbuf_flushed) * sizeof *s_vbuf);
        s_vbuf_flushed = s_vbuf_pos;
    }
    if (s_index_pos > s_index_flushed) {
        GSPGPU_FlushDataCache(s_indexbuf + s_index_flushed,
                              (u32)(s_index_pos - s_index_flushed) * sizeof *s_indexbuf);
        s_index_flushed = s_index_pos;
    }
}

static void reset_stream(void)
{
    ++s_stream_generation;
    if (!s_stream_generation) ++s_stream_generation;
    s_vbuf_pos = s_vbuf_flushed = 0;
    s_index_pos = s_index_flushed = 0;
    if (s_clip_indices) {
        s_indexbuf = (uint16_t *)(s_vbuf + s_stream_capacity);
        if (s_indexed_stream) {
            /* The full indexed trial reserves the leading vertices. */
            memset(s_vbuf, 0, 3 * sizeof *s_vbuf);
            s_vbuf_pos = 3;
        }
    }
}

static void retire_texture_reads(void)
{
    while (s_texture_staging_count) linearFree(s_texture_staging[--s_texture_staging_count]);
    while (s_retired_portrait_count) linearFree(s_retired_portraits[--s_retired_portrait_count]);
    if (++s_gpu_epoch == 0) {
        s_gpu_epoch = 1;
        for (unsigned i = 0; i < MAX_TEX_SLOTS; ++i)
            s_texs[i].gpu_read_epoch = s_texs[i].spare_read_epoch = 0;
        s_glyph_atlas.gpu_read_epoch = s_static_read_epoch = 0;
    }
}

/* FrameSync only waits for VBlank. A detached FrameEnd/FrameBegin completes
 * queued GPU reads before reusing CPU memory, without displaying a partial frame. */
static void sync_gpu(void)
{
    uint64_t started = svcGetSystemTick();
    flush_vbuf();
    C3D_RenderTargetSetOutput(NULL, GFX_TOP, GFX_LEFT, 0);
    if (s_stereo_slider) C3D_RenderTargetSetOutput(NULL, GFX_TOP, GFX_RIGHT, 0);
    if (s_bottom) C3D_RenderTargetSetOutput(NULL, GFX_BOTTOM, GFX_LEFT, 0);
    if (s_in_frame) {
        C3D_FrameEnd(GX_CMDLIST_FLUSH);
        C3D_FrameBegin(0);
        s_queued_clear_commands = s_stereo_gx_entries = 0;
    }
    p4_3ds_geometry_fence();
    /* Recycle the static PICA vertex pool when it is full of off-screen meshes
     * from another part of the room (e.g. hallway -> classroom in f6:r6). */
    if (s_static_vbuf && s_static_full_misses_frame >= 4u && s_static_draws_frame == 0u) {
        s_static_pos = 0;
        s_static_index_begin = s_static_capacity;
        s_static_lod_bytes = 0;
        if (++s_static_generation == 0) ++s_static_generation;
        fprintf(stderr, "[P4PyriteCTR] static pool recycled for new view (misses=%u cap=%uKiB)\n",
                s_static_full_misses_frame, s_static_capacity / 1024u);
    }
    s_static_draws_frame = 0;
    s_static_full_misses_frame = 0;
    retire_texture_reads();
    s_bottom_transfer_pending = 0;
    s_vbuf_flushed = s_vbuf_pos;
    s_barrier_ticks += svcGetSystemTick() - started;
    /* Outside a frame, detaching above already waits for the pending queue. */
    C3D_RenderTargetSetOutput(s_top, GFX_TOP, GFX_LEFT, s_top_transfer_flags);
    if (s_stereo_slider) C3D_RenderTargetSetOutput(s_right, GFX_TOP, GFX_RIGHT, s_top_transfer_flags);
    if (s_bottom) C3D_RenderTargetSetOutput(s_bottom, GFX_BOTTOM, GFX_LEFT, TOP_TRANSFER_FLAGS);
    s_applied_state_valid = 0;
    s_stream_projection = NULL;
    s_tev_textured = -1;
    if (s_in_frame) {
        /* FrameBegin clears target usage. Renew both outputs if the choice
         * pass already drew before this mid-frame texture upload. */
        C3D_RenderTarget *previous = s_active_target;
        s_active_target = NULL;
        select_target(s_top);
        if (s_stereo_slider) select_target(s_right);
        if (s_bottom_drawn) select_target(s_bottom);
        select_target(previous);
    }
}

static void texture_barrier(void)
{
    ++s_resource_barriers;
    submit_commands();
    sync_gpu();
}

static int has_queued_texture_reads(const C3dTexSlot *slot)
{
    for (unsigned i = 0; i < s_command_count; ++i)
        if (s_commands[i].stream.texture == slot) return 1;
    return 0;
}

static void wait_texture_reads(const C3dTexSlot *slot)
{
    if (slot->gpu_read_epoch == s_gpu_epoch || has_queued_texture_reads(slot))
        texture_barrier();
}

void citro3d_p4_wait_gpu(void)
{
    if (s_inited) texture_barrier();
    else p4_3ds_geometry_fence();
}

void citro3d_p4_wait_bottom_transfer(void)
{
    if (!s_inited || !s_bottom_transfer_pending || s_in_frame) return;
    /* Reattaching outside a frame waits for the previous Citro3D queue.
     * The CPU must acquire the writable LCD buffer after that queue swaps it. */
    C3D_RenderTargetSetOutput(s_bottom, GFX_BOTTOM, GFX_LEFT, TOP_TRANSFER_FLAGS);
    s_bottom_transfer_pending = 0;
}

static int next_pow2(int v)
{
    int p = 8;
    while (p < v && p < 1024) p <<= 1;
    return p;
}

static C3dTexSlot *find_tex(GLuint id, int create)
{
    if (id == 0) return NULL;
    C3dTexSlot **hint = &s_tex_lookup[id % (2 * MAX_TEX_SLOTS)];
    if (*hint && (*hint)->valid && (*hint)->id == id) return *hint;
    C3dTexSlot *free_slot = NULL;
    for (int i = 0; i < MAX_TEX_SLOTS; i++) {
        if (s_texs[i].valid && s_texs[i].id == id) {
            *hint = &s_texs[i];
            return *hint;
        }
        if (!s_texs[i].valid && !free_slot) free_slot = &s_texs[i];
    }
    if (!create || !free_slot) return NULL;
    memset(free_slot, 0, sizeof *free_slot);
    free_slot->id = id;
    *hint = free_slot;
    return free_slot;
}

/* Morton (Z-order) tile swizzle from linear RGBA8 into PICA200 8x8 tiled ABGR8.
 * Memory rows stay top-down. PICA samples row zero at V=1, so both
 * vertex paths convert game V with 1 - V * height/paddedHeight. */
static int swizzle_rgba8_to_pica(const uint8_t *src, int w, int h, uint32_t *dst, int pw, int ph)
{
    static const uint8_t tile_order[64] = {
         0,  1,  8,  9,  2,  3, 10, 11, 16, 17, 24, 25, 18, 19, 26, 27,
         4,  5, 12, 13,  6,  7, 14, 15, 20, 21, 28, 29, 22, 23, 30, 31,
        32, 33, 40, 41, 34, 35, 42, 43, 48, 49, 56, 57, 50, 51, 58, 59,
        36, 37, 44, 45, 38, 39, 46, 47, 52, 53, 60, 61, 54, 55, 62, 63,
    };
    unsigned alpha = 255;
    const int tiles_x = pw >> 3;
    const int active_tx = (w + 7) >> 3;
    const int active_ty = (h + 7) >> 3;
    const int full_tx = w >> 3;
    const int full_ty = h >> 3;
    for (int ty = 0; ty < active_ty; ty++) {
        const int y_base = ty << 3;
        const int full_row = (ty < full_ty);
        for (int tx = 0; tx < active_tx; tx++) {
            uint32_t *tile = dst + ((ty * tiles_x + tx) << 6);
            const int x_base = tx << 3;
            if (full_row && tx < full_tx) {
                for (int k = 0; k < 64; k++) {
                    const int lx = tile_order[k] & 7;
                    const int ly = tile_order[k] >> 3;
                    const uint8_t *p = src + ((size_t)(y_base + ly) * (size_t)w + (size_t)(x_base + lx)) * 4u;
                    tile[k] = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
                              ((uint32_t)p[2] << 8)  | (uint32_t)p[3];
                    alpha &= p[3];
                }
            } else {
                for (int k = 0; k < 64; k++) {
                    const int lx = tile_order[k] & 7;
                    const int ly = tile_order[k] >> 3;
                    const int x = x_base + lx;
                    const int y = y_base + ly;
                    if (x < w && y < h) {
                        const uint8_t *p = src + ((size_t)y * (size_t)w + (size_t)x) * 4u;
                        tile[k] = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
                                  ((uint32_t)p[2] << 8)  | (uint32_t)p[3];
                    } else {
                        tile[k] = 0;
                    }
                }
            }
        }
    }
    return w == pw && h == ph && alpha == 255;
}

static unsigned texture_pixel_bytes(GPU_TEXCOLOR format)
{
    switch (format) {
    case GPU_RGBA8: return 4;
    case GPU_RGB8: return 3;
    case GPU_L8: return 1;
    default: return 2;
    }
}

static unsigned replicate_5bits(unsigned n)
{
    return (n << 3) | (n >> 2);
}

static GPU_TEXCOLOR texture_upload_format(const uint8_t *rgba, int w, int h, int pw, int ph)
{
    enum { OPAQUE = 1, GRAY = 2, RGBA4 = 4, RGBA5551 = 8 };
    unsigned formats = GRAY | RGBA4 | RGBA5551;
    if (w == pw && h == ph) formats |= OPAQUE;
    const uint8_t *end = rgba + (size_t)w * h * 4u;
    for (const uint8_t *p = rgba; p < end && formats; p += 4) {
        if (p[3] != 255) formats &= ~OPAQUE;
        if (p[0] != p[1] || p[1] != p[2]) formats &= ~GRAY;
        if (((p[0] ^ (p[0] >> 4)) | (p[1] ^ (p[1] >> 4)) |
             (p[2] ^ (p[2] >> 4)) | (p[3] ^ (p[3] >> 4))) & 15u)
            formats &= ~RGBA4;
        if ((formats & RGBA5551) &&
            (p[0] != replicate_5bits(p[0] >> 3) || p[1] != replicate_5bits(p[1] >> 3) ||
             p[2] != replicate_5bits(p[2] >> 3) || (p[3] != 0 && p[3] != 255)))
            formats &= ~RGBA5551;
    }
    if (formats & GRAY) return formats & OPAQUE ? GPU_L8 : GPU_LA8;
    if (formats & RGBA4) return GPU_RGBA4;
    if (formats & RGBA5551) return GPU_RGBA5551;
    return formats & OPAQUE ? GPU_RGB8 : GPU_RGBA8;
}

static const unsigned morton_xy[8] = {0, 1, 4, 5, 16, 17, 20, 21};

static int swizzle_compact(const uint8_t *src, int w, int h, uint8_t *dst, int pw, int ph,
                           GPU_TEXCOLOR format)
{
    const unsigned bytes = texture_pixel_bytes(format);
    unsigned alpha = 255;
    for (int y = 0; y < h; ++y) {
        size_t row = (size_t)(y >> 3) * (pw >> 3);
        for (int x = 0; x < w; ++x, src += 4) {
            size_t pixel = ((row + (x >> 3)) << 6) + morton_xy[x & 7] + 2 * morton_xy[y & 7];
            uint8_t *out = dst + pixel * bytes;
            alpha &= src[3];
            switch (format) {
            case GPU_RGB8: out[0] = src[2]; out[1] = src[1]; out[2] = src[0]; break;
            case GPU_L8: out[0] = src[0]; break;
            case GPU_LA8: out[0] = src[3]; out[1] = src[0]; break;
            case GPU_RGBA4:
                out[0] = (src[2] & 0xf0) | (src[3] >> 4);
                out[1] = (src[0] & 0xf0) | (src[1] >> 4);
                break;
            case GPU_RGBA5551: {
                const uint16_t packed = ((uint16_t)(src[0] >> 3) << 11) |
                    ((uint16_t)(src[1] >> 3) << 6) | ((uint16_t)(src[2] >> 3) << 1) |
                    (src[3] >> 7);
                out[0] = (uint8_t)packed;
                out[1] = (uint8_t)(packed >> 8);
                break;
            }
            default: break;
            }
        }
    }
    return w == pw && h == ph && alpha == 255;
}

static uint32_t expand_texture_pixel(const uint8_t *pixel, GPU_TEXCOLOR format)
{
    switch (format) {
    case GPU_RGB8:
        return (uint32_t)pixel[2] << 24 | (uint32_t)pixel[1] << 16 | (uint32_t)pixel[0] << 8 | 255u;
    case GPU_L8: return (uint32_t)pixel[0] * 0x01010100u | 255u;
    case GPU_LA8: return (uint32_t)pixel[1] * 0x01010100u | pixel[0];
    case GPU_RGBA4:
        return (uint32_t)(pixel[1] >> 4) * 0x11000000u |
            (uint32_t)(pixel[1] & 15) * 0x00110000u |
            (uint32_t)(pixel[0] >> 4) * 0x00001100u | (uint32_t)(pixel[0] & 15) * 17u;
    default: { /* RGBA5551 */
        const unsigned n = (unsigned)pixel[1] << 8 | pixel[0];
        return (uint32_t)replicate_5bits(n >> 11) << 24 |
            (uint32_t)replicate_5bits((n >> 6) & 31u) << 16 |
            (uint32_t)replicate_5bits((n >> 1) & 31u) << 8 | (n & 1u) * 255u;
    }
    }
}

static void release_glyph_cell(C3dTexSlot *slot)
{
    if (!slot->glyph_cell) return;
    GlyphCell *cell = &s_glyph_cells[slot->glyph_cell - 1];
    /* A queued draw stores atlas UVs. Keep the old cell until the frame
     * that could reference it has passed the next blocking FrameBegin. */
    cell->released_frame = s_frames;
    cell->retired = 1;
    slot->glyph_cell = 0;
}

static unsigned tiled_pixel_offset(unsigned x, unsigned y, unsigned tiles_per_row)
{
    return (((y >> 3) * tiles_per_row + (x >> 3)) << 6) +
           morton_xy[x & 7] + (morton_xy[y & 7] << 1);
}

static int glyph_source_coord(int coord, int repeat)
{
    if (repeat) return coord & (GLYPH_SIZE - 1);
    if (coord < 0) return 0;
    return coord >= GLYPH_SIZE ? GLYPH_SIZE - 1 : coord;
}

static C3dTexSlot *glyph_atlas_texture(C3dTexSlot *slot, float *u, float *v, u32 *param)
{
    if (s_glyph_atlas_unavailable || (s_field_assets && !s_field_ready) || !slot || !slot->glyph ||
        slot->w != GLYPH_SIZE || slot->h != GLYPH_SIZE) return slot;
    const unsigned repeat = (slot->wrap_s == GPU_REPEAT) | ((slot->wrap_t == GPU_REPEAT) << 1);
    if (slot->glyph_cell && s_glyph_cells[slot->glyph_cell - 1].repeat != repeat)
        release_glyph_cell(slot);

    if (!slot->glyph_cell) {
        unsigned index = 0;
        for (; index < GLYPH_CELLS; ++index) {
            const GlyphCell *cell = &s_glyph_cells[index];
            if (!cell->used || (cell->retired && s_frames - cell->released_frame >= 2)) break;
        }
        if (index == GLYPH_CELLS) return slot;
        if (!s_glyph_atlas.valid) {
            if (!C3D_TexInit(&s_glyph_atlas.tex, GLYPH_ATLAS_W, GLYPH_ATLAS_H, GPU_RGBA8)) {
                s_glyph_atlas_unavailable = 1;
                return slot;
            }
            C3D_TexSetWrap(&s_glyph_atlas.tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
            C3D_TexSetFilter(&s_glyph_atlas.tex, GPU_LINEAR, GPU_LINEAR);
            s_glyph_atlas.valid = 1;
        }

        const uint64_t started = svcGetSystemTick();
        const unsigned x = (index % GLYPH_COLUMNS) * GLYPH_CELL;
        const unsigned y = (index / GLYPH_COLUMNS) * GLYPH_CELL;
        const unsigned bytes = texture_pixel_bytes(slot->format);
        const uint8_t *source = slot->tex.data;
        uint32_t *target = s_glyph_atlas.tex.data;
        /* One texel on each edge preserves the original 32x32 sampler
         * across glyph boundaries, including linear filtering at 0 and 1. */
        for (int dy = -1; dy <= GLYPH_SIZE; ++dy) {
            const unsigned sy = glyph_source_coord(dy, repeat & 2);
            for (int dx = -1; dx <= GLYPH_SIZE; ++dx) {
                const unsigned sx = glyph_source_coord(dx, repeat & 1);
                const unsigned from = tiled_pixel_offset(sx, sy, GLYPH_SIZE / 8);
                const unsigned to = tiled_pixel_offset(x + 1 + dx, y + 1 + dy, GLYPH_ATLAS_W / 8);
                target[to] = slot->format == GPU_RGBA8 ? ((const uint32_t *)source)[from] :
                    expand_texture_pixel(source + from * bytes, slot->format);
            }
        }
        for (unsigned row = 0; row < GLYPH_CELL; row += 8) {
            const unsigned offset = tiled_pixel_offset(x, y + row, GLYPH_ATLAS_W / 8);
            GSPGPU_FlushDataCache(target + offset, GLYPH_CELL * 8 * sizeof *target);
        }
        s_glyph_cells[index] = (GlyphCell){ .used = 1, .repeat = repeat };
        slot->glyph_cell = index + 1;
        s_upload_ticks += svcGetSystemTick() - started;
    }

    const unsigned index = slot->glyph_cell - 1;
    *u = (float)((index % GLYPH_COLUMNS) * GLYPH_CELL + 1) / GLYPH_ATLAS_W;
    *v = (float)((index / GLYPH_COLUMNS) * GLYPH_CELL + 1) / GLYPH_ATLAS_H;
    *param = s_glyph_atlas.tex.param & ~(GPU_TEXTURE_MIN_FILTER(GPU_LINEAR) | GPU_TEXTURE_MAG_FILTER(GPU_LINEAR));
    *param |= GPU_TEXTURE_MIN_FILTER(slot->filter) | GPU_TEXTURE_MAG_FILTER(slot->filter);
    return &s_glyph_atlas;
}

void citro3d_p4_tex_mark_glyph(GLuint id)
{
    C3dTexSlot *slot = find_tex(id, 0);
    if (slot) slot->glyph = 1;
}

int citro3d_p4_opaque_alpha_blend(GLuint texture)
{
    const P4C3dDrawState *state = &p4_3ds_draw_state;
    if (!s_field_ready || title_cpu_transform || !state->blend ||
        state->src != GL_SRC_ALPHA ||
        (state->dst != GL_ONE_MINUS_SRC_ALPHA && state->dst != GL_ZERO) ||
        state->blendEquation == GL_FUNC_REVERSE_SUBTRACT)
        return 0;
    if (!texture) return 1;
    const C3dTexSlot *slot = find_tex(texture, 0);
    return slot && slot->opaque;
}

static void bind_texture(C3D_Tex *texture)
{
    C3D_TexBind(0, texture);
    s_bound_texture = texture;
}

static void release_glyph_atlas(void)
{
    if (s_glyph_atlas.valid) {
        if (s_bound_texture == &s_glyph_atlas.tex) bind_texture(NULL);
        C3D_TexDelete(&s_glyph_atlas.tex);
        memset(&s_glyph_atlas, 0, sizeof s_glyph_atlas);
        memset(s_glyph_cells, 0, sizeof s_glyph_cells);
        for (unsigned i = 0; i < MAX_TEX_SLOTS; ++i) s_texs[i].glyph_cell = 0;
    }
    s_glyph_atlas_unavailable = 0;
}

static size_t texture_storage_size(const C3dTexSlot *slot)
{
    return (size_t)slot->pw * slot->ph * texture_pixel_bytes(slot->format);
}

static void release_texture_spare(C3dTexSlot *slot)
{
    if (!slot->spare_data) return;
    if (slot->spare_read_epoch == s_gpu_epoch) texture_barrier();
    linearFree(slot->spare_data);
    slot->spare_data = NULL;
    slot->spare_read_epoch = 0;
    s_texture_spare_bytes -= texture_storage_size(slot);
}

static void prepare_full_texture_write(C3dTexSlot *slot)
{
    enum { SPARE_BUDGET = 1536 * 1024 };
    if (has_queued_texture_reads(slot)) {
        texture_barrier();
        return;
    }
    if (slot->gpu_read_epoch != s_gpu_epoch) return;

    /* A submitted draw already contains its texture address. Keep those
     * pixels alive and write the new image while that draw runs. */
    if (!slot->linear_data && slot->spare_read_epoch != s_gpu_epoch) {
        if (!slot->spare_data) {
            const size_t size = texture_storage_size(slot);
            if (size <= SPARE_BUDGET - s_texture_spare_bytes) {
                slot->spare_data = linearAlloc(size);
                if (slot->spare_data) {
                    if (slot->is_rgb565) memset(slot->spare_data, 0, size);
                    s_texture_spare_bytes += size;
                }
            }
        }
        if (slot->spare_data) {
            void *old = slot->tex.data;
            slot->tex.data = slot->spare_data;
            slot->spare_data = old;
            slot->spare_read_epoch = s_gpu_epoch;
            slot->gpu_read_epoch = 0;
            if (s_bound_texture == &slot->tex) bind_texture(&slot->tex);
            return;
        }
    }
    texture_barrier();
}

/* Call after draining any queued reads of the mirror. For VRAM mirrors the
 * linear copy holds the original tiled pixels; for single-chain linear mips
 * slot->tex.data already holds level 0 at offset 0. */
static void release_texture_mirror(C3dTexSlot *slot)
{
    if (!slot->linear_data && !slot->mip_mirror_in_linear) return;
    const u32 base = (u32)texture_storage_size(slot);
    const u32 size = C3D_TexCalcTotalSize(base, slot->resident_mips);
    if (slot->mip_mirror_in_linear) {
        if (slot->linear_data) {
            linearFree(slot->tex.data);
            slot->tex.data = slot->linear_data;
            slot->linear_data = NULL;
            s_linear_mip_bytes -= size;
        } else {
            s_linear_mip_bytes -= size - base;
        }
        slot->mip_mirror_in_linear = 0;
    } else {
        vramFree(slot->tex.data);
        s_vram_texture_bytes -= size;
        s_vram_mip_bytes -= size - base;
        slot->tex.data = slot->linear_data;
        slot->linear_data = NULL;
    }
    slot->resident_mips = slot->tex.maxLevel = 0;
    if (s_bound_texture == &slot->tex) bind_texture(&slot->tex);
}

static void release_texture_mirrors(void)
{
    if (!s_vram_texture_bytes && !s_linear_mip_bytes) return;
    for (unsigned i = 0; i < MAX_TEX_SLOTS; ++i) release_texture_mirror(&s_texs[i]);
}

static void flush_texture(C3dTexSlot *s, uint64_t started)
{
    const unsigned bytes_per_pixel = texture_pixel_bytes(s->format);
    GSPGPU_FlushDataCache(s->tex.data, (u32)s->pw * (u32)s->ph * bytes_per_pixel);
    if (s_field_ready && !title_cpu_transform && s_bound_texture == &s->tex)
        bind_texture(&s->tex);
    s_upload_ticks += svcGetSystemTick() - started;
}

static void apply_texture(C3dTexSlot *slot)
{
    C3D_Tex *texture = slot ? &slot->tex : NULL;
    if (s_bound_texture != texture)
        bind_texture(texture);

    const int textured = texture != NULL;
    if (s_tev_textured == textured) return;
    C3D_TexEnv *env = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env);
    if (textured) {
        C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR, 0);
        C3D_TexEnvFunc(env, C3D_Both, GPU_MODULATE);
    } else {
        C3D_TexEnvSrc(env, C3D_Both, GPU_PRIMARY_COLOR, 0, 0);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    }
    s_tev_textured = textured;
}

static unsigned texture_mips_for_draw(const C3dTexSlot *slot, int scene, u32 param)
{
    return scene && (param & GPU_TEXTURE_MIN_FILTER(GPU_LINEAR)) ? slot->resident_mips : 0;
}

static void set_texture_mips(C3dTexSlot *slot, unsigned levels)
{
    if (slot->tex.maxLevel == levels) return;
    slot->tex.maxLevel = levels;
    if (s_bound_texture == &slot->tex) bind_texture(&slot->tex);
}

static void delete_texture(C3dTexSlot *slot)
{
    release_glyph_cell(slot);
    /* Submitted draws already contain the address. Defer freeing portrait
     * pixels until the normal queue fence, instead of blocking the dialogue. */
    const int retire = slot->portrait_filtered && !slot->linear_data && !slot->spare_data &&
        slot->gpu_read_epoch == s_gpu_epoch && s_retired_portrait_count < RETIRED_PORTRAIT_LIMIT &&
        !has_queued_texture_reads(slot);
    if (!retire) wait_texture_reads(slot);
    release_texture_spare(slot);
    release_texture_mirror(slot);
    /* Citro3D keeps a pointer to the texture descriptor. Detach it before
     * returning its pixels to the allocator or resetting the descriptor. */
    if (s_bound_texture == &slot->tex)
        bind_texture(NULL);
    if (retire) {
        s_retired_portraits[s_retired_portrait_count++] = slot->tex.data;
        slot->tex.data = NULL;
        slot->gpu_read_epoch = 0;
    } else {
        C3D_TexDelete(&slot->tex);
    }
    slot->portrait_filtered = 0;
    slot->valid = 0;
}

static uint32_t portrait_source_pixel(const uint8_t *pixel, GPU_TEXCOLOR format)
{
    if (format != GPU_RGBA8) return expand_texture_pixel(pixel, format);
    uint32_t rgba;
    memcpy(&rgba, pixel, sizeof rgba);
    return rgba;
}

static uint32_t portrait_box_sample(const uint8_t *block, unsigned stride, GPU_TEXCOLOR format)
{
    uint32_t p[4];
    unsigned coverage = 0;
    for (unsigned i = 0; i < 4; ++i) {
        p[i] = portrait_source_pixel(block + i * stride, format);
        coverage += p[i] & 255u;
    }
    if (coverage == 0) return 0;
    uint32_t rgba = (coverage + 2u) / 4u;
    for (unsigned shift = 8; shift <= 24; shift += 8) {
        unsigned sum = 0;
        if (coverage == 4u * 255u) {
            for (unsigned i = 0; i < 4; ++i) sum += (p[i] >> shift) & 255u;
            rgba |= ((sum + 2u) / 4u) << shift;
        } else {
            for (unsigned i = 0; i < 4; ++i) sum += ((p[i] >> shift) & 255u) * (p[i] & 255u);
            rgba |= ((sum + coverage / 2u) / coverage) << shift;
        }
    }
    return rgba;
}

static void downsample_portrait(const C3dTexSlot *source, uint32_t *out)
{
    const unsigned w = source->pw / 2, h = source->ph / 2;
    const unsigned stride = texture_pixel_bytes(source->format);
    const uint8_t *pixels = source->linear_data ? source->linear_data : source->tex.data;
    for (unsigned y = 0; y < h; ++y) {
        for (unsigned x = 0; x < w; ++x) {
            /* The four texels of an aligned 2x2 block are adjacent in Morton order. */
            const unsigned start = tiled_pixel_offset(2 * x, 2 * y, source->pw / 8);
            out[tiled_pixel_offset(x, y, w / 8)] = portrait_box_sample(pixels + start * stride, stride, source->format);
        }
    }
    if (source->opaque) return;
    /* Give fully transparent texels next to the silhouette a matching RGB.
     * The final bilinear sample can cross the edge without mixing in black. */
    for (unsigned y = 0; y < h; ++y) {
        for (unsigned x = 0; x < w; ++x) {
            uint32_t *p = out + tiled_pixel_offset(x, y, w / 8);
            if (*p & 255u) continue;
            const uint32_t neighbor[] = {
                x ? out[tiled_pixel_offset(x - 1, y, w / 8)] : 0,
                x + 1 < w ? out[tiled_pixel_offset(x + 1, y, w / 8)] : 0,
                y ? out[tiled_pixel_offset(x, y - 1, w / 8)] : 0,
                y + 1 < h ? out[tiled_pixel_offset(x, y + 1, w / 8)] : 0,
            };
            uint32_t best = 0;
            for (unsigned i = 0; i < 4; ++i)
                if ((neighbor[i] & 255u) > (best & 255u)) best = neighbor[i];
            *p = best & ~255u;
        }
    }
}

void citro3d_p4_tex_filter_portrait(GLuint id)
{
    C3dTexSlot *slot = find_tex(id, 0);
    /* Dialogue packs use full 512x256 body and 512x64 eye/mouth UVs. */
    if (!slot || slot->is_rgb565 || slot->w != 512 || (slot->h != 256 && slot->h != 64) ||
        slot->w != slot->pw || slot->h != slot->ph) return;
    const uint64_t started = svcGetSystemTick();
    const int w = slot->w / 2, h = slot->h / 2;
    C3D_Tex reduced;
    if (!C3D_TexInit(&reduced, (u16)w, (u16)h, GPU_RGBA8)) return;
    downsample_portrait(slot, reduced.data);
    delete_texture(slot);
    slot->tex = reduced;
    slot->w = slot->pw = w;
    slot->h = slot->ph = h;
    slot->format = GPU_RGBA8;
    slot->portrait_filtered = 1;
    slot->valid = 1;
    C3D_TexSetFilter(&slot->tex, slot->filter, slot->filter);
    C3D_TexSetWrap(&slot->tex, slot->wrap_s, slot->wrap_t);
    flush_texture(slot, started);
}

void citro3d_p4_tex_upload(GLuint id, int w, int h, const uint8_t *rgba)
{
    if (!s_inited || id == 0 || w <= 0 || h <= 0) return;
    /* Clamping dimensions would also change the source row stride. */
    if (w > 1024 || h > 1024) return;
    int pw = next_pow2(w);
    int ph = next_pow2(h);

    C3dTexSlot *s = find_tex(id, 1);
    if (!s) return;
    const GPU_TEXCOLOR format = rgba && s_field_assets && (s_compact_field_buffers || s_vram_textures) ?
        texture_upload_format(rgba, w, h, pw, ph) : GPU_RGBA8;

    if (!s->valid || s->is_rgb565 || s->format != format || s->pw != pw || s->ph != ph) {
        const int same_raster = s->valid && !s->is_rgb565 && s->pw == pw && s->ph == ph;
        const GPU_TEXTURE_FILTER_PARAM filter = same_raster ? s->filter : GPU_LINEAR;
        const GPU_TEXTURE_WRAP_PARAM wrap_s = same_raster ? s->wrap_s : GPU_CLAMP_TO_EDGE;
        const GPU_TEXTURE_WRAP_PARAM wrap_t = same_raster ? s->wrap_t : GPU_CLAMP_TO_EDGE;
        if (s->valid) {
            delete_texture(s);
        }
        if (!C3D_TexInit(&s->tex, (u16)pw, (u16)ph, format) &&
            (!p4_3ds_geometry_reclaim((size_t)pw * ph * texture_pixel_bytes(format), 0) ||
             !C3D_TexInit(&s->tex, (u16)pw, (u16)ph, format))) {
            fprintf(stderr, "[P4PyriteCTR] texture allocation failed id=%u size=%dx%d\n", (unsigned)id, pw, ph);
            return;
        }
        s->filter = filter;
        C3D_TexSetFilter(&s->tex, s->filter, s->filter);
        s->wrap_s = wrap_s;
        s->wrap_t = wrap_t;
        C3D_TexSetWrap(&s->tex, s->wrap_s, s->wrap_t);
        s->pw = pw;
        s->ph = ph;
        s->is_rgb565 = 0;
        s->format = format;
        s->valid = 1;
    } else {
        release_glyph_cell(s);
        prepare_full_texture_write(s);
        release_texture_mirror(s);
    }

    s->w = w;
    s->h = h;
    uint64_t started = svcGetSystemTick();
    /* Swizzle directly into GPU-visible storage. A second full-size copy
     * can silently fail on the host heap even after C3D_TexInit succeeds. */
    if (!rgba || w != pw || h != ph) {
        memset(s->tex.data, 0, (size_t)pw * ph * texture_pixel_bytes(format));
    }
    s->opaque = rgba && (format == GPU_RGBA8 ?
        swizzle_rgba8_to_pica(rgba, w, h, s->tex.data, pw, ph) :
        swizzle_compact(rgba, w, h, s->tex.data, pw, ph, format));
    flush_texture(s, started);
}

/* Immutable text masks. Keep IDs separate so entering the field doesn't
 * require loading the root menu. Reload after renderer recreation. */
typedef struct { GLuint id; unsigned retry_delay; } LabelSheet;

static GLuint label_sheet(LabelSheet *sheet, const uint8_t *coverage, int height)
{
    if (!s_inited) return 0;
    if (!sheet->id) p4gl_glGenTextures(1, &sheet->id);
    if (find_tex(sheet->id, 0)) return sheet->id;
    if (sheet->retry_delay) { --sheet->retry_delay; return 0; }
    sheet->retry_delay = 60;

    if (height == 128) {
        /* Field HUD and stars already carry full RGBA. */
        citro3d_p4_tex_upload(sheet->id, 256, height, coverage);
    } else {
        uint8_t *rgba = malloc(256 * height * 4);
        if (!rgba) {
            p4_3ds_geometry_clear_caches();
            rgba = malloc(256 * height * 4);
        }
        if (!rgba) return 0;
        for (int i = 0; i < 256 * height; ++i) {
            unsigned v = coverage[i];
            unsigned ink = v < 128 ? 255 : 255 - ((v - 128) * 210 + 63) / 127;
            rgba[i*4] = rgba[i*4+1] = rgba[i*4+2] = ink;
            rgba[i*4+3] = v < 128 ? v * 2 : 255;
        }
        citro3d_p4_tex_upload(sheet->id, 256, height, rgba);
        free(rgba);
    }
    if (!find_tex(sheet->id, 0)) return 0;
    sheet->retry_delay = 0;
    return sheet->id;
}

GLuint citro3d_p4_camp_atlas(const uint8_t *coverage)
{
    static LabelSheet sheet;
    return label_sheet(&sheet, coverage, 256);
}

GLuint citro3d_p4_hud_atlas(const uint8_t *coverage)
{
    static LabelSheet sheet;
    return label_sheet(&sheet, coverage, 128);
}

void citro3d_p4_tex_sub_upload(GLuint id, int x, int y, int w, int h, const uint8_t *rgba)
{
    C3dTexSlot *s = find_tex(id, 0);
    if (!s || s->is_rgb565 || !rgba) return;
    if (w <= 0 || h <= 0) return;
    if (x <= -w || y <= -h || x >= s->w || y >= s->h) return;
    if (x == 0 && y == 0 && w == s->w && h == s->h) {
        citro3d_p4_tex_upload(id, w, h, rgba);
        return;
    }
    int sx = x < 0 ? -x : 0, sy = y < 0 ? -y : 0;
    int ex = w < s->w - x ? w : s->w - x;
    int ey = h < s->h - y ? h : s->h - y;
    if (sx >= ex || sy >= ey) return;
    release_glyph_cell(s);
    wait_texture_reads(s);
    release_texture_mirror(s);
    uint64_t started = svcGetSystemTick();
    if (s->format != GPU_RGBA8) {
        C3D_Tex expanded;
        const size_t pixels = (size_t)s->pw * s->ph;
        if (!C3D_TexInit(&expanded, (u16)s->pw, (u16)s->ph, GPU_RGBA8) &&
            (!p4_3ds_geometry_reclaim(pixels * 4u, 0) ||
             !C3D_TexInit(&expanded, (u16)s->pw, (u16)s->ph, GPU_RGBA8))) {
            fprintf(stderr, "[P4PyriteCTR] could not expand compact texture %u for an update\n", (unsigned)id);
            return;
        }
        const unsigned stride = texture_pixel_bytes(s->format);
        const uint8_t *src = s->tex.data;
        uint32_t *dst = expanded.data;
        for (size_t i = 0; i < pixels; ++i, src += stride) dst[i] = expand_texture_pixel(src, s->format);
        release_texture_spare(s);
        if (s_bound_texture == &s->tex) bind_texture(NULL);
        C3D_TexDelete(&s->tex);
        s->tex = expanded;
        s->format = GPU_RGBA8;
        C3D_TexSetFilter(&s->tex, s->filter, s->filter);
        C3D_TexSetWrap(&s->tex, s->wrap_s, s->wrap_t);
    }
    uint32_t *dst = s->tex.data;
    unsigned alpha = 255;
    for (int row = sy; row < ey; row++) {
        const unsigned ty = (unsigned)(y + row);
        const unsigned tile_row = (ty >> 3) * ((unsigned)s->pw >> 3);
        const uint8_t *p = rgba + ((size_t)row * w + sx) * 4u;
        for (int col = sx; col < ex; col++, p += 4) {
            const unsigned tx = (unsigned)(x + col);
            const unsigned offset = ((tile_row + (tx >> 3)) << 6) +
                                    morton_xy[tx & 7] + (morton_xy[ty & 7] << 1);
            dst[offset] = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
                          ((uint32_t)p[2] << 8) | p[3];
            alpha &= p[3];
        }
    }
    if (alpha != 255) s->opaque = 0;
    flush_texture(s, started);
}

void citro3d_p4_tex_delete(GLuint id)
{
    C3dTexSlot *s = find_tex(id, 0);
    if (!s) return;
    if (s->valid) delete_texture(s);
    memset(s, 0, sizeof *s);
}

/* Fused BT.601 YUV420P -> PICA200 8x8 tiled RGB565 upload. Processes 2x2 pixel
 * blocks directly into contiguous 4-texel Morton quads, computing chroma offsets
 * once per 2x2 block and using pre-shifted RGB565 LUTs (zero branches/pixel). */
int citro3d_p4_tex_upload_yuv420(GLuint id, int w, int h,
                                 const uint8_t *y_plane, int y_stride,
                                 const uint8_t *u_plane, int u_stride,
                                 const uint8_t *v_plane, int v_stride)
{
    static const uint8_t quad_off[4][4] = {
        {  0,  4, 16, 20 },
        {  8, 12, 24, 28 },
        { 32, 36, 48, 52 },
        { 40, 44, 56, 60 },
    };
    static uint16_t r5_tbl[1024], g6_tbl[1024], b5_tbl[1024];
    static int lut_inited;
    if (!lut_inited) {
        for (int i = 0; i < 1024; i++) {
            int v = i - 384;
            int c = v < 0 ? 0 : (v > 255 ? 255 : v);
            r5_tbl[i] = (uint16_t)((c & 0xF8) << 8);
            g6_tbl[i] = (uint16_t)((c & 0xFC) << 3);
            b5_tbl[i] = (uint16_t)(c >> 3);
        }
        lut_inited = 1;
    }
    if (!s_inited || id == 0 || w <= 0 || h <= 0 || !y_plane || !u_plane || !v_plane) return -1;
    if (w > 1024 || h > 1024) return -1;

    const int pw = next_pow2(w);
    const int ph = next_pow2(h);

    C3dTexSlot *s = find_tex(id, 1);
    if (!s) return -1;

    if (!s->valid || !s->is_rgb565 || s->pw != pw || s->ph != ph) {
        if (s->valid) {
            delete_texture(s);
        }
        if (!C3D_TexInit(&s->tex, (u16)pw, (u16)ph, GPU_RGB565) &&
            (!p4_3ds_geometry_reclaim((size_t)pw * ph * 2u, 0) ||
             !C3D_TexInit(&s->tex, (u16)pw, (u16)ph, GPU_RGB565))) return -1;
        memset(s->tex.data, 0, (size_t)pw * (size_t)ph * 2u);
        s->filter = GPU_LINEAR;
        C3D_TexSetFilter(&s->tex, s->filter, s->filter);
        s->wrap_s = s->wrap_t = GPU_CLAMP_TO_EDGE;
        C3D_TexSetWrap(&s->tex, s->wrap_s, s->wrap_t);
        s->pw = pw;
        s->ph = ph;
        s->is_rgb565 = 1;
        s->format = GPU_RGB565;
        s->valid = 1;
    } else {
        prepare_full_texture_write(s);
    }
    /* Movie quad UVs are already normalized to the PS2 power-of-two padded
     * raster (e.g. 640/1024 = 320/512, 448/512 = 224/256). Keep s->w = pw and
     * s->h = ph so draw_2d uses us = vs = 1.0f instead of scaling UVs twice. */
    s->w = pw;
    s->h = ph;
    s->opaque = 1;

    uint64_t started = svcGetSystemTick();
    uint16_t *dst = (uint16_t *)s->tex.data;
    const int tiles_x = pw >> 3;
    const int full_tx = w >> 3;
    const int full_ty = h >> 3;
    const int active_tx = (w + 7) >> 3;
    const int active_ty = (h + 7) >> 3;
    const uint16_t *r5 = r5_tbl + 384;
    const uint16_t *g6 = g6_tbl + 384;
    const uint16_t *b5 = b5_tbl + 384;

    for (int ty = 0; ty < active_ty; ty++) {
        const int y_base = ty << 3;
        const int full_row = (ty < full_ty);
        for (int tx = 0; tx < active_tx; tx++) {
            uint16_t *tile = dst + ((ty * tiles_x + tx) << 6);
            const int x_base = tx << 3;
            if (full_row && tx < full_tx) {
                for (int by = 0; by < 4; by++) {
                    const uint8_t *yr0 = y_plane + (size_t)(y_base + by * 2) * (size_t)y_stride + (size_t)x_base;
                    const uint8_t *yr1 = yr0 + y_stride;
                    const uint8_t *ur  = u_plane + (size_t)((y_base >> 1) + by) * (size_t)u_stride + (size_t)(x_base >> 1);
                    const uint8_t *vr  = v_plane + (size_t)((y_base >> 1) + by) * (size_t)v_stride + (size_t)(x_base >> 1);
                    for (int bx = 0; bx < 4; bx++) {
                        const int d = (int)ur[bx] - 128;
                        const int e = (int)vr[bx] - 128;
                        const int dr = 409 * e + 128;
                        const int dg = -100 * d - 208 * e + 128;
                        const int db = 516 * d + 128;
                        uint16_t *q = tile + quad_off[by][bx];
                        int c;
                        c = ((int)yr0[bx * 2]     - 16) * 298;
                        q[0] = r5[(c + dr) >> 8] | g6[(c + dg) >> 8] | b5[(c + db) >> 8];
                        c = ((int)yr0[bx * 2 + 1] - 16) * 298;
                        q[1] = r5[(c + dr) >> 8] | g6[(c + dg) >> 8] | b5[(c + db) >> 8];
                        c = ((int)yr1[bx * 2]     - 16) * 298;
                        q[2] = r5[(c + dr) >> 8] | g6[(c + dg) >> 8] | b5[(c + db) >> 8];
                        c = ((int)yr1[bx * 2 + 1] - 16) * 298;
                        q[3] = r5[(c + dr) >> 8] | g6[(c + dg) >> 8] | b5[(c + db) >> 8];
                    }
                }
            } else {
                for (int by = 0; by < 4; by++) {
                    for (int bx = 0; bx < 4; bx++) {
                        uint16_t *q = tile + quad_off[by][bx];
                        for (int py = 0; py < 2; py++) {
                            for (int px = 0; px < 2; px++) {
                                const int ox = x_base + bx * 2 + px;
                                const int oy = y_base + by * 2 + py;
                                if (ox < w && oy < h) {
                                    const int c = ((int)y_plane[(size_t)oy * (size_t)y_stride + (size_t)ox] - 16) * 298 + 128;
                                    const int d = (int)u_plane[(size_t)(oy >> 1) * (size_t)u_stride + (size_t)(ox >> 1)] - 128;
                                    const int e = (int)v_plane[(size_t)(oy >> 1) * (size_t)v_stride + (size_t)(ox >> 1)] - 128;
                                    q[py * 2 + px] = r5[(c + 409 * e) >> 8] | g6[(c - 100 * d - 208 * e) >> 8] | b5[(c + 516 * d) >> 8];
                                } else {
                                    q[py * 2 + px] = 0;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    flush_texture(s, started);
    return 0;
}

static int display_model(void)
{
    u8 model;
    if (R_FAILED(cfguInit())) return -1;
    const Result result = CFGU_GetSystemModel(&model);
    cfguExit();
    return R_SUCCEEDED(result) ? model : -1;
}

static int supported_display_mode(int mode, int model)
{
    if (mode == P4_DISPLAY_WIDE) {
        s64 info = 0;
        if (model == CFG_MODEL_2DS || R_SUCCEEDED(svcGetSystemInfo(&info, 0x20000, 0)))
            return P4_DISPLAY_NATIVE;
    }
    return mode;
}

static C3D_RenderTarget *create_top_target(int mode)
{
    const int height = mode == P4_DISPLAY_SSAA ? 480 : 240;
    const int width = mode == P4_DISPLAY_NATIVE ? 400 : 800;
    /* Retain destination alpha for RenderWare blending in both eyes. */
    return C3D_RenderTargetCreate(height, width, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
}

static int apply_display_mode(void)
{
    const int requested = p4_3ds_display_mode();
    if (s_top && s_display_requested == requested) return 1;
    const int model = display_model();
    const int mode = supported_display_mode(requested, model);
    const int enable_stereo = requested == P4_DISPLAY_NATIVE && s_stereo_dvlb &&
        model != CFG_MODEL_2DS && model != CFG_MODEL_N2DSXL;
    s_display_requested = requested;
    if (s_top && mode == s_display_actual && enable_stereo == (s_right != NULL)) return 1;
    if (s_top) {
        /* Detach after FrameEnd. Citro3D drains GX before the targets or their
         * texture inputs are freed. Keep the old surfaces until allocation succeeds. */
        C3D_RenderTargetSetOutput(NULL, GFX_TOP, GFX_LEFT, 0);
        if (s_stereo_slider) C3D_RenderTargetSetOutput(NULL, GFX_TOP, GFX_RIGHT, 0);
        p4_3ds_geometry_fence();
    /* Recycle the static PICA vertex pool when it is full of off-screen meshes
     * from another part of the room (e.g. hallway -> classroom in f6:r6). */
    if (s_static_vbuf && s_static_full_misses_frame >= 4u && s_static_draws_frame == 0u) {
        s_static_pos = 0;
        s_static_index_begin = s_static_capacity;
        s_static_lod_bytes = 0;
        if (++s_static_generation == 0) ++s_static_generation;
        fprintf(stderr, "[P4PyriteCTR] static pool recycled for new view (misses=%u cap=%uKiB)\n",
                s_static_full_misses_frame, s_static_capacity / 1024u);
    }
    s_static_draws_frame = 0;
    s_static_full_misses_frame = 0;
        retire_texture_reads();
        s_bottom_transfer_pending = 0;
        release_texture_mirrors();
        s_field_copies = s_field_mip_textures = 0;
        s_prepare_vram_textures = s_field_ready && s_vram_textures && (!s_field_array_fallback || s_test_vram_only);
        s_prepare_linear_mips = s_field_ready && s_vram_textures && s_field_array_fallback && !s_test_vram_only;
        if (s_prepare_vram_textures || s_prepare_linear_mips) s_field_first_frame = FIELD_FRAME_FIRST;
        if (s_world_target) {
            C3D_RenderTargetDelete(s_world_target);
            C3D_TexDelete(&s_world_texture.tex);
            linearFree(s_world_quad);
            s_world_target = NULL;
            s_world_quad = NULL;
            s_scaled_unavailable = 0;
        }
    }

    int actual = mode;
    C3D_RenderTarget *left = create_top_target(mode);
    if (!left && !s_top && mode != P4_DISPLAY_NATIVE) {
        actual = P4_DISPLAY_NATIVE;
        left = create_top_target(actual);
    }
    if (left) {
        C3D_RenderTarget *right = enable_stereo ? create_top_target(P4_DISPLAY_NATIVE) : NULL;
        if (s_top) C3D_RenderTargetDelete(s_top);
        if (s_right) C3D_RenderTargetDelete(s_right);
        s_top = left;
        s_right = right;
        s_display_actual = actual;
        s_active_target = NULL;
        s_stereo_slider = s_stereo_z = s_stereo_w = 0;
        /* libctru stores wide and stereo as mutually exclusive top LCD modes. */
        if (actual == P4_DISPLAY_WIDE) gfxSetWide(true);
        else gfxSet3D(false);
        const u32 scale = actual == P4_DISPLAY_SSAA ? GX_TRANSFER_SCALE_XY : GX_TRANSFER_SCALE_NO;
        s_top_transfer_flags = TOP_TRANSFER_FLAGS | GX_TRANSFER_SCALING(scale);
    }
    if (!s_top) return 0;
    C3D_RenderTargetSetOutput(s_top, GFX_TOP, GFX_LEFT, s_top_transfer_flags);
    if (s_stereo_slider) C3D_RenderTargetSetOutput(s_right, GFX_TOP, GFX_RIGHT, s_top_transfer_flags);
    fprintf(stderr, "[P4PyriteCTR] display mode requested=%d actual=%d eyes=%d allocated=%d\n",
            requested, s_display_actual, s_right ? 2 : 1, left != NULL);
    return 1;
}

int citro3d_p4_display_actual(void)
{
    return s_display_actual;
}

int citro3d_p4_stereo_autofocus(void)
{
    return s_right && p4_3ds_stereo_option(P4_STEREO_AUTO) && osGet3DSliderState() > 0.001f;
}

void citro3d_p4_stereo_camera(float near_clip, float far_clip, float focus_depth)
{
    s_stereo_z = s_stereo_w = 0.0f;
    if (!s_right || !isfinite(near_clip) || !isfinite(far_clip) ||
        near_clip <= 0.0f || far_clip <= near_clip) return;
    /* PICA clip Z is near*far/(far-near) - W*far/(far-near).
     * Express depth disparity as a linear offset in clip Z and W so
     * the displacement after perspective divide vanishes at convergence. */
    const float reference = isfinite(focus_depth) && focus_depth > near_clip
        ? fminf(focus_depth, far_clip) : fminf(24.0f * near_clip, 0.25f * far_clip);
    const float convergence = fmaxf(near_clip, fminf(far_clip,
        reference * (0.01f * p4_3ds_stereo_option(P4_STEREO_CONVERGENCE))));
    const float strength = reference * (0.0002f * p4_3ds_stereo_option(P4_STEREO_STRENGTH));
    const float relative_strength = strength / near_clip;
    if (!isfinite(relative_strength)) return;
    s_stereo_z = relative_strength * (1.0f - near_clip / far_clip);
    s_stereo_w = relative_strength - strength / convergence;
}

float citro3d_p4_clip_horizontal_scale(void)
{
    return s_stereo_z > 0.0f ? 1.05f : 1.0f;
}

static void init_stereo_shader(void)
{
    s_stereo_dvlb = DVLB_ParseFile((u32 *)p4_stereo_shbin, p4_stereo_shbin_size);
    if (!s_stereo_dvlb) return;
    if (R_SUCCEEDED(shaderProgramInit(&s_stereo_prog))) {
        if (R_SUCCEEDED(shaderProgramSetVsh(&s_stereo_prog, &s_stereo_dvlb->DVLE[0]))) {
            shaderInstance_s *vsh = s_stereo_prog.vertexShader;
            s_stereo_projection = shaderInstanceGetUniformLocation(vsh, "projection");
            s_stereo_fog = shaderInstanceGetUniformLocation(vsh, "fog");
            s_stereo_fog_range = shaderInstanceGetUniformLocation(vsh, "fogRange");
            s_stereo_warp = shaderInstanceGetUniformLocation(vsh, "stereo");
            return;
        }
        shaderProgramFree(&s_stereo_prog);
    }
    DVLB_Free(s_stereo_dvlb);
    s_stereo_dvlb = NULL;
}

static void init_stereo_clip_shader(void)
{
    s_stereo_clip_dvlb = DVLB_ParseFile((u32 *)p4_stereo_clip_shbin, p4_stereo_clip_shbin_size);
    if (!s_stereo_clip_dvlb) return;
    if (R_SUCCEEDED(shaderProgramInit(&s_stereo_clip_prog))) {
        if (R_SUCCEEDED(shaderProgramSetVsh(&s_stereo_clip_prog, &s_stereo_clip_dvlb->DVLE[0]))) {
            s_stereo_clip_warp = shaderInstanceGetUniformLocation(s_stereo_clip_prog.vertexShader, "stereo");
            if (s_stereo_clip_warp >= 0) return;
        }
        shaderProgramFree(&s_stereo_clip_prog);
    }
    DVLB_Free(s_stereo_clip_dvlb);
    s_stereo_clip_dvlb = NULL;
}

static int gpu_linear_span(const void *buffer, size_t bytes)
{
    const u32 first = osConvertVirtToPhys(buffer);
    const u32 last = osConvertVirtToPhys((const uint8_t *)buffer + bytes - 1);
    /* New 3DS extended FCRAM is valid when the buffer's offsets are rebased. */
    return first >= 0x18000000u && !(first & 15u) && last <= 0x2fffffffu &&
           last >= first && last - first == bytes - 1;
}

int citro3d_p4_init(void)
{
    if (s_inited) return 0;

    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 4)) return -1;
    const char *bandwidth = getenv("P4PC_3DS_FRAME_BANDWIDTH");
    const char *picasr = getenv("P4PC_3DS_PICASR");
    s_picasr_enabled = picasr && picasr[0] == '1';
    s_compact_field_buffers = bandwidth && bandwidth[0] == '1';
    const char *vram_textures = getenv("P4PC_3DS_VRAM_TEXTURES");
    s_vram_textures = !vram_textures || vram_textures[0] != '0';
    const char *static_proj = getenv("P4PC_3DS_STATIC_PROJECTION");
    s_static_projection_enabled = !static_proj || static_proj[0] != '0';
    const char *vram_promote = getenv("P4PC_3DS_VRAM_PROMOTE");
    s_vram_promote_enabled = !vram_promote || vram_promote[0] != '0';
    const char *dynres = getenv("P4PC_3DS_DYNRES");
    s_dynres_enabled = dynres && dynres[0] == '1';
    const char *bg_cache = getenv("P4PC_3DS_BG_CACHE");
    s_bg_cache_enabled = !bg_cache || bg_cache[0] != '0';
    const char *diag_scissor = getenv("P4PC_3DS_DIAG_SCISSOR");
    s_diag_scissor = diag_scissor && diag_scissor[0] == '1';
    s_dynres_active = 0;
    s_dynres_high_streak = s_dynres_low_streak = 0;
    s_bg_prefix_hash = 0;
    s_bg_prefix_draws = s_stationary_streak = s_stationary_frames = 0;
    fprintf(stderr, "[P4PyriteCTR] features static_proj=%d vram_promote=%d dynres=%d bg_cache=%d diag_scissor=%d workers=%u\n",
            s_static_projection_enabled, s_vram_promote_enabled, s_dynres_enabled,
            s_bg_cache_enabled, s_diag_scissor, citro3d_p4_scene_worker_limit());
    const char *test_f7 = getenv("P4PC_3DS_TEST_FIELD7");
    if (test_f7) {
        if (!strcmp(test_f7, "vram")) s_test_field7 = 1;
        else if (!strcmp(test_f7, "static")) s_test_field7 = 2;
        else if (!strcmp(test_f7, "nocore1")) s_test_field7 = 3;
    }
    s_prepare_vram_textures = s_vram_textures && s_field_ready;
    s_prepare_linear_mips = 0;
    s_trace_upscale_complete = 0;
    init_stereo_shader();
    if (!apply_display_mode()) {
        fprintf(stderr, "[P4PyriteCTR] top render target allocation failed\n");
        C3D_Fini();
        return -1;
    }
    s_bottom = C3D_RenderTargetCreate(240, 320, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    if (s_bottom) C3D_RenderTargetSetOutput(s_bottom, GFX_BOTTOM, GFX_LEFT, TOP_TRANSFER_FLAGS);

    s_dvlb = DVLB_ParseFile((u32 *)p4_im2d_shbin, p4_im2d_shbin_size);
    if (!s_dvlb) return -1;
    shaderProgramInit(&s_prog);
    shaderProgramSetVsh(&s_prog, &s_dvlb->DVLE[0]);
    C3D_BindProgram(&s_prog);
    s_u_proj = shaderInstanceGetUniformLocation(s_prog.vertexShader, "projection");
    const char *fast_clip = getenv("P4PC_3DS_FAST_CLIP");
    if (!fast_clip || fast_clip[0] != '0') {
        s_clip_dvlb = DVLB_ParseFile((u32 *)p4_clip_shbin, p4_clip_shbin_size);
        if (s_clip_dvlb) {
            shaderProgramInit(&s_clip_prog);
            shaderProgramSetVsh(&s_clip_prog, &s_clip_dvlb->DVLE[0]);
            if (s_stereo_dvlb) init_stereo_clip_shader();
        }
    }
    s_stream_program = &s_prog;
    const char *static_mesh = getenv("P4PC_3DS_STATIC_MESH");
    const char *static_index = getenv("P4PC_3DS_STATIC_INDEX");
    s_static_indexed = !static_index || static_index[0] != '0';
    if (!static_mesh || static_mesh[0] != '0') {
        s_static_dvlb = DVLB_ParseFile((u32 *)p4_static_shbin, p4_static_shbin_size);
        if (s_static_dvlb) {
            shaderProgramInit(&s_static_prog);
            shaderProgramSetVsh(&s_static_prog, &s_static_dvlb->DVLE[0]);
            s_static_projection = shaderInstanceGetUniformLocation(s_static_prog.vertexShader, "projection");
            s_static_fog = shaderInstanceGetUniformLocation(s_static_prog.vertexShader, "fog");
            s_static_fog_range = shaderInstanceGetUniformLocation(s_static_prog.vertexShader, "fogRange");
            s_static_use_fog = shaderInstanceGetUniformLocation(s_static_prog.vertexShader, "useFog");
        }
    }
    s_atomic_dvlb = DVLB_ParseFile((u32 *)p4_atomic_shbin, p4_atomic_shbin_size);
    if (!s_atomic_dvlb) return -1;
    shaderProgramInit(&s_atomic_prog);
    shaderProgramSetVsh(&s_atomic_prog, &s_atomic_dvlb->DVLE[0]);
    s_atomic_data = shaderInstanceGetUniformLocation(s_atomic_prog.vertexShader, "data");
    s_atomic_uv = shaderInstanceGetUniformLocation(s_atomic_prog.vertexShader, "uvScaleFog");
    const char *names[] = {"useLighting", "useUv2", "useModelUv", "useEnvMap", "useFog"};
    for (int i = 0; i < 5; ++i)
        s_atomic_flags[i] = shaderInstanceGetUniformLocation(s_atomic_prog.vertexShader, names[i]);


    C3D_AttrInfo *attr = C3D_GetAttrInfo();
    AttrInfo_Init(attr);
    AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 4); /* v0: pos */
    AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 4); /* v1: color */
    AttrInfo_AddLoader(attr, 2, GPU_FLOAT, 2); /* v2: uv */

    /* Map PS2 640x448 virtual screen (top-left origin) to 3DS 400x240 top LCD.
     * emit_vtx adds +0.5 virtual pixels for GS subpixel parity; offset the ortho
     * bounds by +0.5 so (0, 0)..(640, 448) covers the entire target (including
     * row 0 and column 0 at 800x480 SSAA). */
    Mtx_OrthoTilt(&s_proj_2d, 0.5f, 640.5f, 448.5f, 0.5f, -1.0f, 1.0f, true);
    /* Im2D feeds normalized depth, with near=0 and far=0.999. The PICA clip
     * interval is [-W,0], matching the 3D shader's OpenGL conversion. */
    s_proj_2d.r[2].x = s_proj_2d.r[2].y = s_proj_2d.r[2].w = 0.0f;
    s_proj_2d.r[2].z = -1.0f;
    s_proj_choices = s_proj_2d;

    /* OpenGL clip coordinates -> tilted LCD, PICA depth [-W,0]. */
    Mtx_Zeros(&s_proj_clip);
    s_proj_clip.r[0].y = 1.0f;
    s_proj_clip.r[1].x = -1.0f;
    s_proj_clip.r[2].z = -0.5f;
    s_proj_clip.r[2].w = -0.5f;
    s_proj_clip.r[3].w = 1.0f;

    s_stream_slot = 0;
    const char *indexed_option = getenv("P4PC_3DS_INDEXED_CLIP");
    const int indexed_requested = !indexed_option || indexed_option[0] != '0';
    s_stream_capacity = STREAM_LARGE_VERTICES;
    const size_t large_bytes = STREAM_LARGE_VERTICES * sizeof *s_vbuf;
    const size_t arena_bytes = large_bytes + (indexed_requested ?
        STREAM_INDEX_CAPACITY * sizeof *s_indexbuf : 0);
    s_streams[0] = linearAlloc(arena_bytes);
    s_streams[1] = s_streams[0] ? linearAlloc(arena_bytes) : NULL;
    s_clip_indices = indexed_requested && s_streams[1] != NULL;
    for (unsigned i = 0; s_clip_indices && i < 2; ++i) {
        if (!gpu_linear_span(s_streams[i], arena_bytes)) s_clip_indices = 0;
    }
    if (indexed_requested && !s_clip_indices) {
        for (unsigned i = 0; i < 2; ++i) {
            if (s_streams[i]) linearFree(s_streams[i]);
            s_streams[i] = linearAlloc(large_bytes);
        }
        fprintf(stderr, "[P4PyriteCTR] compact indices unavailable; using triangle arrays\n");
    }
    s_indexed_stream = s_clip_indices && indexed_option && indexed_option[0] == '1';
    if (!s_streams[1]) {
        if (s_streams[0]) linearFree(s_streams[0]);
        s_stream_capacity = STREAM_BASE_VERTICES;
        const size_t base_bytes = STREAM_BASE_VERTICES * sizeof *s_vbuf;
        s_streams[0] = linearAlloc(base_bytes);
        s_streams[1] = s_streams[0] ? linearAlloc(base_bytes) : NULL;
    }
    s_vbuf = s_streams[0];
    if (!s_vbuf) {
        fprintf(stderr, "[P4PyriteCTR] linearAlloc vertex buffer failed\n");
        return -1;
    }
    fprintf(stderr, "[P4PyriteCTR] renderer vertex stream %u x %u vertices\n",
            s_streams[1] ? 2 : 1, s_stream_capacity);

    s_inited = 1;
    s_in_frame = 0;
    s_gpu_sample_frame = 0;
    s_gpu_previous_ms = 0;
    s_cull_draws = 0;
    s_fast_clip_refs = 0;
    s_static_refs = 0;
    s_static_uniform_uploads = 0;
    s_scaled_frames = 0;
    s_frame_upscale = s_gpu_upscale = 0;
    memset(s_pass_work, 0, sizeof s_pass_work);
    reset_stream();
    fprintf(stderr, "[P4PyriteCTR] title uses triangle arrays; field renderer=%s\n",
            s_indexed_stream ? "indexed trial" : s_clip_indices ? "static cache + indexed visible meshes" : "triangle arrays");
    fprintf(stderr, "[P4PyriteCTR] citro3d PICA200 initialized\n");
    fprintf(stderr, "[P4PyriteCTR] renderer title depth/AFAIL r2\n");
    fprintf(stderr, "[P4PyriteCTR] renderer GPU memory recovery r3\n");
    fflush(stderr);
    return 0;
}

void citro3d_p4_shutdown(void)
{
    if (!s_inited) return;
    submit_commands();
    if (s_in_frame) {
        flush_vbuf();
        C3D_FrameEnd(GX_CMDLIST_FLUSH);
        s_in_frame = 0;
    }
    C3D_RenderTargetSetOutput(NULL, GFX_TOP, GFX_LEFT, 0);
    if (s_right) C3D_RenderTargetSetOutput(NULL, GFX_TOP, GFX_RIGHT, 0);
    retire_texture_reads();
    if (s_bound_texture) bind_texture(NULL);
    release_texture_mirrors();
    if (s_world_target) {
        C3D_RenderTargetDelete(s_world_target);
        C3D_TexDelete(&s_world_texture.tex);
        linearFree(s_world_quad);
        s_world_target = NULL;
        s_world_quad = NULL;
    }
    s_scaled_unavailable = 0;
    if (s_upscale_dvlb) {
        shaderProgramFree(&s_upscale_prog);
        DVLB_Free(s_upscale_dvlb);
        s_upscale_dvlb = NULL;
    }
    s_upscale_failed = 0;
    for (int i = 0; i < MAX_TEX_SLOTS; i++) {
        release_texture_spare(&s_texs[i]);
        if (s_texs[i].valid) C3D_TexDelete(&s_texs[i].tex);
    }
    release_glyph_atlas();
    memset(s_texs, 0, sizeof s_texs);
    memset(s_tex_lookup, 0, sizeof s_tex_lookup);
    p4_3ds_geometry_shutdown();
    for (unsigned i = 0; i < 2; ++i) {
        if (s_streams[i]) linearFree(s_streams[i]);
        s_streams[i] = NULL;
    }
    s_vbuf = NULL;
    s_indexbuf = NULL;
    s_indexed_stream = s_clip_indices = 0;
    if (s_static_vbuf) linearFree(s_static_vbuf);
    s_static_vbuf = NULL;
    s_static_pos = 0;
    s_static_index_begin = STATIC_BYTES;
    s_static_lod_bytes = s_static_lod_refs = 0;
    s_static_unavailable = 0;
    s_stream_buffer = NULL;
    if (s_static_dvlb) {
        shaderProgramFree(&s_static_prog);
        DVLB_Free(s_static_dvlb);
        s_static_dvlb = NULL;
    }
    shaderProgramFree(&s_atomic_prog);
    if (s_atomic_dvlb) { DVLB_Free(s_atomic_dvlb); s_atomic_dvlb = NULL; }
    if (s_clip_dvlb) {
        shaderProgramFree(&s_clip_prog);
        DVLB_Free(s_clip_dvlb);
        s_clip_dvlb = NULL;
    }
    shaderProgramFree(&s_prog);
    if (s_dvlb) { DVLB_Free(s_dvlb); s_dvlb = NULL; }
    if (s_stereo_dvlb) {
        shaderProgramFree(&s_stereo_prog);
        DVLB_Free(s_stereo_dvlb);
        s_stereo_dvlb = NULL;
    }
    if (s_stereo_clip_dvlb) {
        shaderProgramFree(&s_stereo_clip_prog);
        DVLB_Free(s_stereo_clip_dvlb);
        s_stereo_clip_dvlb = NULL;
    }
    if (s_right) C3D_RenderTargetDelete(s_right);
    s_right = NULL;
    s_stereo_slider = 0;
    if (s_top) C3D_RenderTargetDelete(s_top);
    s_top = NULL;
    if (s_bottom) {
        C3D_RenderTargetSetOutput(NULL, GFX_BOTTOM, GFX_LEFT, 0);
        C3D_RenderTargetDelete(s_bottom);
        s_bottom = NULL;
    }
    C3D_Fini();
    s_inited = 0;
    s_bottom_transfer_pending = 0;
}

static void begin_frame(u32 clear_color)
{
    if (s_in_frame || !s_inited) return;
    const uint64_t started = svcGetSystemTick();
    C3D_FrameBegin(0); /* Drain previous transfers before changing the LCD mode. */
    const int was_stereo = s_stereo_slider > 0.0f;
    extern int p4pc_movie_is_active(void);
    const float slider = s_right && !p4pc_movie_is_active() ? osGet3DSliderState() : 0.0f;
    s_stereo_slider = slider > 0.001f ? fminf(slider, 1.0f) : 0.0f;
    const int stereo = s_stereo_slider > 0.0f;
    if (stereo != was_stereo) {
        /* Match the LCD mode to the actual transfers submitted for this frame.
         * Keep the right target allocated so slider movement never churns VRAM. */
        gfxSet3D(stereo);
        C3D_RenderTargetSetOutput(stereo ? s_right : NULL, GFX_TOP, GFX_RIGHT,
                                  stereo ? s_top_transfer_flags : 0);
    }
    s_stereo_limit = s_stereo_hud = 0.0f;
    if (s_stereo_slider) {
        s_stereo_limit = 0.00025f * s_stereo_slider * p4_3ds_stereo_option(P4_STEREO_POPOUT);
        const int hud = p4_3ds_stereo_option(P4_STEREO_HUD) - 50;
        extern int p4_settings_native_active(void);
        if (hud && s_field_ready && !title_cpu_transform && !p4_settings_native_active()) {
            s_stereo_hud = 0.0004f * hud * s_stereo_slider;
        }
    }
    s_bottom_transfer_pending = 0;
    retire_texture_reads();
    s_gpu_previous_ms = C3D_GetDrawingTime();
    /* Stage 13: hysteresis-based adaptive world resolution (320x192 world,
     * native 400x240 HUD/text/portraits) under sustained GPU overload in mono. */
    if (!s_dynres_enabled || s_right || s_stereo_slider > 0.0f ||
        s_display_actual != P4_DISPLAY_NATIVE || !s_field_ready ||
        title_cpu_transform || s_field_first_frame != FIELD_FRAME_COMPLETE) {
        s_dynres_active = 0;
        s_dynres_high_streak = s_dynres_low_streak = 0;
    } else if (!s_dynres_active) {
        if (s_gpu_previous_ms > 34.0f) {
            if (++s_dynres_high_streak >= 12u) {
                s_dynres_active = 1;
                s_dynres_high_streak = s_dynres_low_streak = 0;
                fprintf(stderr, "[P4PyriteCTR] dynres engaged (320x192 world, native HUD) gpu=%.1fms\n",
                        (double)s_gpu_previous_ms);
            }
        } else {
            s_dynres_high_streak = 0;
        }
    } else {
        if (s_gpu_previous_ms < 20.0f) {
            if (++s_dynres_low_streak >= 45u) {
                s_dynres_active = 0;
                s_dynres_high_streak = s_dynres_low_streak = 0;
                fprintf(stderr, "[P4PyriteCTR] dynres recovered (native 400x240) gpu=%.1fms\n",
                        (double)s_gpu_previous_ms);
            }
        } else {
            s_dynres_low_streak = 0;
        }
    }
    if (s_field_first_frame == FIELD_FRAME_PENDING) {
        s_field_first_frame = FIELD_FRAME_COMPLETE;
        fprintf(stderr, "[P4PyriteCTR] first field frame %u completed gpu=%.2fms\n",
                s_frames, (double)s_gpu_previous_ms);
        fflush(stderr);
    }
    if (s_trace_upscale_complete) {
        fprintf(stderr, "[P4PyriteCTR] first PICASR frame %u completed gpu=%.2fms\n",
                s_frames, (double)s_gpu_previous_ms);
        fflush(stderr);
        s_trace_upscale_complete = 0;
    }
    if (s_gpu_sample_frame) {
        fprintf(stderr, "[P4PyriteCTR] gpu queue frame %u (gpu=%.2fms opaque3d=%u/%u blend3d=%u/%u ui=%u/%u face_cull_draws=%u fast_clip_refs=%u static_refs=%u static_uniform_uploads=%u static_indexed=%u/%u ui_batched=%u vram_3d_draws=%u textured_3d_draws=%u mip_3d_draws=%u upscale=%u)\n",
                s_gpu_sample_frame, (double)s_gpu_previous_ms,
                s_pass_work[PASS_OPAQUE].draws, s_pass_work[PASS_OPAQUE].references,
                s_pass_work[PASS_BLEND].draws, s_pass_work[PASS_BLEND].references,
                s_pass_work[PASS_2D].draws, s_pass_work[PASS_2D].references, s_cull_draws,
                s_fast_clip_refs, s_static_refs, s_static_uniform_uploads,
                s_static_index_draws, s_static_index_refs, s_ui_draws_batched, s_vram_draws, s_textured_scene_draws,
                s_mip_draws,
                s_gpu_upscale);
        s_gpu_sample_frame = 0;
        memset(s_pass_work, 0, sizeof s_pass_work);
        s_cull_draws = 0;
        s_fast_clip_refs = 0;
        s_static_refs = 0;
        s_static_uniform_uploads = 0;
        s_static_index_draws = s_static_index_refs = 0;
        s_ui_draws_batched = 0;
        s_vram_draws = s_textured_scene_draws = s_mip_draws = 0;
    }
    p4_3ds_geometry_fence();
    /* Recycle the static PICA vertex pool when it is full of off-screen meshes
     * from another part of the room (e.g. hallway -> classroom in f6:r6). */
    if (s_static_vbuf && s_static_full_misses_frame >= 4u && s_static_draws_frame == 0u) {
        s_static_pos = 0;
        s_static_index_begin = s_static_capacity;
        s_static_lod_bytes = 0;
        if (++s_static_generation == 0) ++s_static_generation;
        fprintf(stderr, "[P4PyriteCTR] static pool recycled for new view (misses=%u cap=%uKiB)\n",
                s_static_full_misses_frame, s_static_capacity / 1024u);
    }
    s_static_draws_frame = 0;
    s_static_full_misses_frame = 0;
    s_wait_ticks += svcGetSystemTick() - started;
    s_atomic_bound = 1;
    bind_stream(s_stream_program == &s_static_prog || s_stream_program == &s_stereo_prog ||
        s_stream_program == &s_stereo_clip_prog ? &s_prog : s_stream_program, s_vbuf);
    const GPU_DEPTHBUF depth = s_compact_field_buffers && s_field_ready ?
        GPU_RB_DEPTH24 : GPU_RB_DEPTH24_STENCIL8;
    C3D_FrameBufDepth(&s_top->frameBuf, s_top->frameBuf.depthBuf, depth);
    C3D_RenderTargetClear(s_top, C3D_CLEAR_ALL, clear_color, 0xFFFFFF);
    s_active_target = NULL;
    if (s_stereo_slider) {
        C3D_FrameBufDepth(&s_right->frameBuf, s_right->frameBuf.depthBuf, depth);
        C3D_RenderTargetClear(s_right, C3D_CLEAR_ALL, clear_color, 0xFFFFFF);
        select_target(s_right);
    }
    select_target(s_top);
    s_tev_textured = -1;
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_ALL);
    C3D_CullFace(GPU_CULL_NONE);
    s_applied_state_valid = 0;

    s_queued_clear_commands = s_stereo_slider ? 2 : 1;
    s_stereo_gx_entries = s_stereo_slider ? 2 : 0;
    s_in_frame = 1;
}

static void ensure_frame(void)
{
    begin_frame(0x000000FF);
}

static void bind_stream(shaderProgram_s *program, const C3dP4Vtx *buffer)
{
    if (s_atomic_bound || s_stream_program != program) {
        C3D_BindProgram(program);
        s_stream_program = program;
        s_stream_projection = NULL;
    }
    if (s_atomic_bound) {
        C3D_AttrInfo *attr = C3D_GetAttrInfo();
        AttrInfo_Init(attr);
        AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 4);
        AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 4);
        AttrInfo_AddLoader(attr, 2, GPU_FLOAT, 2);
    }
    if (s_atomic_bound || s_stream_buffer != buffer) {
        C3D_BufInfo *buf = C3D_GetBufInfo();
        BufInfo_Init(buf);
        buf->base_paddr = osConvertVirtToPhys(buffer) & ~15u;
        BufInfo_Add(buf, buffer, sizeof(C3dP4Vtx), 3, 0x210);
        s_stream_buffer = buffer;
    }
    s_atomic_bound = 0;
}

static void set_stream_projection(const C3D_Mtx *projection)
{
    if (s_stream_projection != projection) {
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_u_proj, projection);
        s_stream_projection = projection;
    }
}

static void draw_stream(int first, int count)
{
    C3D_DrawArrays(GPU_TRIANGLES, first, count);
}

static void select_target(C3D_RenderTarget *target)
{
    if (s_active_target == target) return;
    C3D_FrameDrawOn(target);
    if (target == s_world_target) C3D_SetViewport(0, 0, WORLD_WIDTH, WORLD_HEIGHT);
#ifdef __3DS__
    if (s_diag_scissor && (target == s_top || target == s_world_target)) {
        const u32 w = target == s_world_target ? WORLD_WIDTH : 400u;
        const u32 h = target == s_world_target ? WORLD_HEIGHT : 240u;
        C3D_SetScissor(GPU_SCISSOR_NORMAL, h / 4u, w / 4u, (h * 3u) / 4u, (w * 3u) / 4u);
    }
#endif
    s_active_target = target;
}

static FrameCommand *append_command(void)
{
    if (s_command_count == MAX_FRAME_COMMANDS) submit_commands();
    return &s_commands[s_command_count++];
}

static int can_merge_draw(const FrameCommand *last, const StreamState *stream,
                          uint32_t count, int indexed)
{
    const StreamState *p = &last->stream;
    return !last->clear && !last->strip && last->indexed == indexed &&
            last->count + count < STREAM_BASE_VERTICES &&
            p->target == stream->target && p->texture == stream->texture &&
            p->texture_param == stream->texture_param && p->projection == stream->projection &&
            p->stereo_z == stream->stereo_z && p->stereo_w == stream->stereo_w &&
            !memcmp(&p->state, &stream->state, sizeof p->state) &&
            (stream->projection != PROJECTION_CHOICES ||
             !memcmp(&p->choice_matrix, &stream->choice_matrix, sizeof p->choice_matrix));
}

static void record_triangles(const StreamState *stream, uint32_t first, uint32_t count, int indexed)
{
    if (!count) return;
    if (s_command_count) {
        FrameCommand *last = &s_commands[s_command_count - 1];
        if (last->first + last->count == first && can_merge_draw(last, stream, count, indexed)) {
            if (stream->texture == &s_glyph_atlas && p4_3ds_geometry_profile.sampling)
                ++s_ui_draws_batched;
            last->count += count;
            return;
        }
    }
    *append_command() = (FrameCommand){
        .stream = *stream, .first = first, .count = count, .indexed = indexed,
    };
}

static void record_draw(const StreamState *stream, uint32_t first, uint32_t count)
{
    record_triangles(stream, first, count, 0);
}

static int alpha_test_reference(float reference)
{
    const float scaled = reference * (255.0f / 128.0f) + 0.5f;
    if (!(scaled > 0.0f)) return 0;
    if (scaled >= 255.0f) return 255;
    return (int)scaled;
}

static int alpha_test_requires_opaque(const P4C3dDrawState *state)
{
    const int reference = alpha_test_reference(state->alphaRef);
    if (state->alphaInvert) {
        return (reference == 254 && state->alphaFunc == 3) ||
            (reference == 255 && (state->alphaFunc == 2 || state->alphaFunc == 7));
    }
    return (reference == 254 && state->alphaFunc == 6) ||
        (reference == 255 && (state->alphaFunc == 4 || state->alphaFunc == 5));
}

static P4C3dDrawState draw_state_for_gpu(const P4C3dDrawState *state)
{
    P4C3dDrawState result = *state;
    if (title_cpu_transform) result.cull = P4_3DS_CULL_NONE;
    if (!s_field_ready || title_cpu_transform) return result;
    if (result.alphaFunc == 1 && !result.alphaInvert) result.alphaFunc = 0;
    if (!result.alphaFunc) result.alphaRef = 0.0f;
    if (result.blend && result.blendEquation != GL_FUNC_REVERSE_SUBTRACT &&
        result.dst == GL_ZERO && (result.src == GL_ONE ||
          (result.src == GL_CONSTANT_ALPHA && result.blendConstantAlpha >= 1.0f))) {
        /* GS stores source alpha in both cases. This blend is a plain copy. */
        result.blend = 0;
    }
    if (result.blend && result.blendEquation != GL_FUNC_REVERSE_SUBTRACT &&
        (result.src == GL_SRC_ALPHA || result.src == GL_ONE) &&
        (result.dst == GL_ONE_MINUS_SRC_ALPHA || result.dst == GL_ZERO) &&
        alpha_test_requires_opaque(&result)) {
        /* The alpha test admits only fragments with a blend factor of one. */
        result.blend = 0;
    }
    if (!result.blend) {
        result.src = result.dst = result.blendEquation = 0;
        result.blendConstantAlpha = 0.0f;
    }
    return result;
}

static GPU_BLENDFACTOR map_blend(GLenum f)
{
    switch (f) {
    case GL_ZERO: return GPU_ZERO;
    case GL_ONE: return GPU_ONE;
    case GL_SRC_ALPHA: return GPU_SRC_ALPHA;
    case GL_ONE_MINUS_SRC_ALPHA: return GPU_ONE_MINUS_SRC_ALPHA;
    case GL_DST_ALPHA: return GPU_DST_ALPHA;
    case GL_ONE_MINUS_DST_ALPHA: return GPU_ONE_MINUS_DST_ALPHA;
    case GL_SRC_COLOR: return GPU_SRC_COLOR;
    case GL_ONE_MINUS_SRC_COLOR: return GPU_ONE_MINUS_SRC_COLOR;
    case GL_CONSTANT_ALPHA: return GPU_CONSTANT_ALPHA;
    case GL_ONE_MINUS_CONSTANT_ALPHA: return GPU_ONE_MINUS_CONSTANT_ALPHA;
    default: return GPU_SRC_ALPHA;
    }
}

/* All three native draw paths consume the GS-derived blend state. In particular,
 * flare textures have opaque black texels and rely on additive colour blending. */
static void apply_blend(const P4C3dDrawState *state)
{
    if (!state->blend) {
        C3D_ColorLogicOp(GPU_LOGICOP_COPY);
        return;
    }
    float alpha = fminf(1, fmaxf(0, state->blendConstantAlpha));
    C3D_BlendingColor((u32)(alpha * 255.0f + 0.5f) << 24);
    C3D_AlphaBlend(state->blendEquation == GL_FUNC_REVERSE_SUBTRACT ?
        GPU_BLEND_REVERSE_SUBTRACT : GPU_BLEND_ADD, GPU_BLEND_ADD,
        map_blend(state->src), map_blend(state->dst),
        GPU_ONE, GPU_ZERO); /* GS stores source alpha without colour blending. */
}

static void reserve_vertices(const StreamState *stream, uint32_t *start, unsigned needed)
{
    if (s_vbuf_pos + needed <= s_stream_capacity &&
        s_vbuf_pos - *start + needed < STREAM_BASE_VERTICES)
        return;
    record_draw(stream, *start, s_vbuf_pos - *start);
    *start = s_vbuf_pos;
    if (s_vbuf_pos + needed <= s_stream_capacity) return;

    ++s_stream_rollovers;
    s_stream_emitted += s_vbuf_pos;
    submit_commands();
    sync_gpu();
    reset_stream();
    *start = s_vbuf_pos;
}

typedef struct { float u, v, scale_u, scale_v; } UiTexCoords;

static inline void emit_vtx(C3dP4Vtx *dst, const P4Sky2Vertex *v, int textured, const UiTexCoords *uv)
{
    dst->x = floorf(v->x * 16.0f) * (1.0f / 16.0f) + 0.5f;
    dst->y = floorf(v->y * 16.0f) * (1.0f / 16.0f) + 0.5f;
    dst->z = (1.0f - fminf(65535.0f, fmaxf(0.0f, v->z)) / 65535.0f) * 0.999f;
    dst->w = 1.0f;
    /* RwIm2DVertex colour is 0..255 per channel (RenderWare convention). */
    float r = v->r * (1.0f / 255.0f);
    float g = v->g * (1.0f / 255.0f);
    float b = v->b * (1.0f / 255.0f);
    float a = v->a * (1.0f / 255.0f);
    dst->r = r > 1.0f ? 1.0f : (r < 0.0f ? 0.0f : r);
    dst->g = g > 1.0f ? 1.0f : (g < 0.0f ? 0.0f : g);
    dst->b = b > 1.0f ? 1.0f : (b < 0.0f ? 0.0f : b);
    dst->a = a > 1.0f ? 1.0f : (a < 0.0f ? 0.0f : a);
    if (textured) {
        dst->u = uv->u + v->u * uv->scale_u;
        dst->v = (1.0f - uv->v) - v->v * uv->scale_v;
    } else {
        dst->u = 0.0f;
        dst->v = 0.0f;
    }
}

static unsigned color_write_mask(const P4C3dDrawState *state)
{
    /* PICA write-mask RGBA bits match the GL shim's per-channel bits. */
    return GPU_WRITE_COLOR & ~state->colorMaskDisabled;
}

static int draw_has_output(const P4C3dDrawState *state)
{
    if (!state->zwrite && !color_write_mask(state)) return 0;
    if (s_field_ready && !title_cpu_transform &&
        !state->zwrite && (state->colorMaskDisabled & 8u) && state->blend &&
        state->blendEquation != GL_FUNC_REVERSE_SUBTRACT &&
        state->src == GL_ZERO && state->dst == GL_ONE) return 0;
    if (state->alphaFunc == 8 && !state->alphaInvert) return 0;
    if (state->alphaFunc == 1 && state->alphaInvert) return 0;
    return 1;
}

static void apply_alpha_test(const P4C3dDrawState *state)
{
    static const GPU_TESTFUNC tests[] = { GPU_ALWAYS, GPU_ALWAYS, GPU_LESS, GPU_LEQUAL,
        GPU_EQUAL, GPU_GEQUAL, GPU_GREATER, GPU_NOTEQUAL, GPU_NEVER };
    static const GPU_TESTFUNC inverse[] = { GPU_NEVER, GPU_NEVER, GPU_GEQUAL, GPU_GREATER,
        GPU_NOTEQUAL, GPU_LESS, GPU_LEQUAL, GPU_EQUAL, GPU_ALWAYS };
    int f = state->alphaFunc;
    if (f < 0 || f > 8) f = 0;
    C3D_AlphaTest(f != 0, state->alphaInvert ? inverse[f] : tests[f],
                  (u8)alpha_test_reference(state->alphaRef));
}

static void apply_draw_state(const P4C3dDrawState *state)
{
    const P4C3dDrawState *prev = &s_applied_state;
    const int first = !s_applied_state_valid;
    if (first) {
        C3D_DepthMap(true, -1.0f, 0.0f);
    }
    if (first || prev->cull != state->cull) {
        /* The clip projection rotates by 90 degrees, preserving winding. */
        C3D_CullFace(state->cull == P4_3DS_KEEP_CCW ? GPU_CULL_BACK_CCW :
                     state->cull == P4_3DS_KEEP_CW ? GPU_CULL_FRONT_CCW : GPU_CULL_NONE);
    }
    if (first || prev->ztest != state->ztest || prev->zwrite != state->zwrite ||
        prev->depthAlways != state->depthAlways || prev->colorMaskDisabled != state->colorMaskDisabled) {
        /* Depth writes remain possible with comparison disabled. */
        C3D_DepthTest(state->ztest || state->zwrite,
                      state->ztest && !state->depthAlways ? GPU_LEQUAL : GPU_ALWAYS,
                      color_write_mask(state) | (state->zwrite ? GPU_WRITE_DEPTH : 0));
    }
    if (first || prev->alphaFunc != state->alphaFunc || prev->alphaInvert != state->alphaInvert ||
        prev->alphaRef != state->alphaRef) {
        apply_alpha_test(state);
    }
    if (first || prev->blend != state->blend || prev->src != state->src ||
        prev->dst != state->dst || prev->blendEquation != state->blendEquation ||
        prev->blendConstantAlpha != state->blendConstantAlpha) {
        apply_blend(state);
    }
    s_applied_state = *state;
    s_applied_state_valid = 1;
}

static void queue_target_clear(C3D_RenderTarget *target, C3D_ClearBits flags, u32 color)
{
    if (s_field_ready && !title_cpu_transform && s_command_count) {
        FrameCommand *last = &s_commands[s_command_count - 1];
        if (last->clear && last->stream.target == target) {
            last->clear |= flags;
            if (flags & C3D_CLEAR_COLOR) last->clear_color = color;
            return;
        }
    }
    *append_command() = (FrameCommand){.stream.target = target, .clear = flags, .clear_color = color};
}

static int create_scaled_world(void)
{
    if (s_world_target) return 1;
    if (s_scaled_unavailable) return 0;
    s_scaled_unavailable = 1;
    if (!C3D_TexInitVRAM(&s_world_texture.tex, WORLD_TEX_WIDTH, WORLD_TEX_HEIGHT, GPU_RGBA8)) {
        fprintf(stderr, "[P4PyriteCTR] upscale preview has no VRAM target; using native\n");
        return 0;
    }
    s_world_target = C3D_RenderTargetCreateFromTex(&s_world_texture.tex, GPU_TEXFACE_2D, 0,
                                                  GPU_RB_DEPTH24_STENCIL8);
    if (s_world_target) s_world_quad = linearAlloc(UPSCALE_VERTICES * sizeof *s_world_quad);
    s_world_quad_phys = s_world_quad ? osConvertVirtToPhys(s_world_quad) : 0;
    if (!s_world_quad_phys) {
        if (s_world_quad) linearFree(s_world_quad);
        s_world_quad = NULL;
        if (s_world_target) C3D_RenderTargetDelete(s_world_target);
        s_world_target = NULL;
        C3D_TexDelete(&s_world_texture.tex);
        fprintf(stderr, "[P4PyriteCTR] upscale preview target setup failed; using native\n");
        return 0;
    }
    C3D_TexSetFilter(&s_world_texture.tex, GPU_LINEAR, GPU_LINEAR);
    C3D_TexSetWrap(&s_world_texture.tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
    const float u0 = 0.5f / WORLD_TEX_WIDTH, u1 = (WORLD_WIDTH - 0.5f) / WORLD_TEX_WIDTH;
    const float v0 = 0.5f / WORLD_TEX_HEIGHT, v1 = (WORLD_HEIGHT - 0.5f) / WORLD_TEX_HEIGHT;
    const float dv = 1.0f / WORLD_TEX_HEIGHT;
    const float edge = 2.0f / (WORLD_HEIGHT - 1);
    const float y[] = {-1, -1 + edge, 1 - edge, 1};
    const float v[] = {v0, v0 + dv, v1 - dv, v1};
    const unsigned indices[6] = {0, 1, 2, 0, 2, 3};
    /* Two one-texel edge bands clamp the adjacent taps to the viewport,
     * while the main band preserves their full one-texel spacing. */
    for (unsigned band = 0; band < 3; ++band) {
        for (unsigned i = 0; i < 6; ++i) {
            const unsigned corner = indices[i];
            const unsigned row = band + (corner >= 2);
            const int right = corner == 1 || corner == 2;
            const float u = right ? u1 : u0;
            s_world_quad[band * 6 + i] = (C3dUpscaleVertex){
                .x = right ? 1 : -1, .y = y[row],
                .uv = {{u, v[row]}, {u, fmaxf(v0, v[row] - dv)}, {u, fminf(v1, v[row] + dv)}},
                .rgba = {1, 1, 1, 1},
            };
        }
    }
    GSPGPU_FlushDataCache(s_world_quad, UPSCALE_VERTICES * sizeof *s_world_quad);
    fprintf(stderr, "[P4PyriteCTR] PICASR Lite world target ready (320x192)\n");
    fflush(stderr);
    return 1;
}

static void prepare_upscale_filter(void)
{
    if (s_upscale_dvlb || s_upscale_failed) return;
    s_upscale_dvlb = DVLB_ParseFile((u32 *)p4_upscale_shbin, p4_upscale_shbin_size);
    if (!s_upscale_dvlb) goto unavailable;
    if (R_FAILED(shaderProgramInit(&s_upscale_prog))) goto unavailable;
    if (R_FAILED(shaderProgramSetVsh(&s_upscale_prog, &s_upscale_dvlb->DVLE[0]))) {
        shaderProgramFree(&s_upscale_prog);
        goto unavailable;
    }
    s_upscale_projection_loc = shaderInstanceGetUniformLocation(s_upscale_prog.vertexShader, "projection");
    if (s_upscale_projection_loc < 0) {
        shaderProgramFree(&s_upscale_prog);
        goto unavailable;
    }
    Mtx_Identity(&s_upscale_projection);
    s_upscale_projection.r[2].w = -0.5f;
    return;

unavailable:
    if (s_upscale_dvlb) DVLB_Free(s_upscale_dvlb);
    s_upscale_dvlb = NULL;
    s_upscale_failed = 1;
    fprintf(stderr, "[P4PyriteCTR] PICASR shader unavailable; using native\n");
}

/* Keep draws that depend on the scene depth with the scene. The remaining
 * suffix can draw at native resolution after the colour resolve. */
static unsigned scaled_world_end(unsigned first)
{
    /* Native by default; engages when PICASR is forced or Stage 13 dynres triggers. */
    const int active = (s_picasr_enabled && !s_field_array_fallback) || s_dynres_active;
    if (s_right || s_stereo_slider > 0.0f || s_display_actual != P4_DISPLAY_NATIVE || !active ||
        s_in_frame || !s_field_ready || title_cpu_transform) return 0;
    unsigned end = 0, refs = 0, clears = 0;
    for (unsigned i = first; i < s_command_count; ++i) {
        const FrameCommand *cmd = &s_commands[i];
        if (cmd->stream.target != s_top) continue;
        if (cmd->clear && ++clears > 2) return 0;
        if (!cmd->clear &&
            (cmd->stream.projection == PROJECTION_CLIP || cmd->stream.projection == PROJECTION_STATIC)) {
            end = i + 1;
            refs += cmd->count;
        }
    }
    /* The New Game transition submits screen quads as 3D meshes. Wait for
     * substantial world geometry before allocating a render-to-texture pass. */
    if (refs < 4000) return 0;
    for (unsigned i = end; i < s_command_count; ++i) {
        const FrameCommand *cmd = &s_commands[i];
        if (cmd->stream.target != s_top) continue;
        if (cmd->clear & C3D_CLEAR_DEPTH) break;
        if (!cmd->clear && cmd->stream.state.ztest && !cmd->stream.state.depthAlways)
            end = i + 1;
    }
    if (!s_world_target && !s_scaled_unavailable && !s_upscale_failed) {
        fprintf(stderr, "[P4PyriteCTR] first PICASR scene frame %u prepare refs=%u\n", s_frames + 1, refs);
        fflush(stderr);
    }
    prepare_upscale_filter();
    return s_upscale_dvlb && create_scaled_world() ? end : 0;
}

/* Emit the extra sampler registers for this draw only. The Citro3D version
 * used by the port dereferences NULL when asked to unbind units 1 and 2. */
extern void C3Di_UpdateContext(void);
extern void C3Di_SetTex(int unit, C3D_Tex *texture);

static void resolve_scaled_world(void)
{
    if (!s_scaled_frames) {
        fprintf(stderr, "[P4PyriteCTR] first PICASR world frame %u submit\n", s_frames + 1);
        fflush(stderr);
        sync_gpu();
        fprintf(stderr, "[P4PyriteCTR] first PICASR world frame %u completed\n", s_frames + 1);
        fflush(stderr);
    }
    select_target(s_top);
    C3D_BindProgram(&s_upscale_prog);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_upscale_projection_loc, &s_upscale_projection);
    C3D_AttrInfo *attributes = C3D_GetAttrInfo();
    AttrInfo_Init(attributes);
    for (unsigned i = 0; i < 4; ++i) AttrInfo_AddLoader(attributes, i, GPU_FLOAT, 2);
    AttrInfo_AddLoader(attributes, 4, GPU_FLOAT, 4);
    C3D_BufInfo *buffer = C3D_GetBufInfo();
    BufInfo_Init(buffer);
    buffer->base_paddr = s_world_quad_phys & ~15u;
    BufInfo_Add(buffer, s_world_quad, sizeof *s_world_quad, 5, 0x43210);
    const P4C3dDrawState state = {0};
    apply_draw_state(&state);
    apply_texture(&s_world_texture);
    fsr3dsTevKernel(FSR3DS_KERNEL_LITE, 0);
    C3Di_UpdateContext();
    C3Di_SetTex(1, &s_world_texture.tex);
    C3Di_SetTex(2, &s_world_texture.tex);
    /* Update only the low byte, which holds the texture enable bits. */
    GPUCMD_AddMaskedWrite(GPUREG_TEXUNIT_CONFIG, 1, 7);
    draw_stream(0, UPSCALE_VERTICES);
    GPUCMD_AddMaskedWrite(GPUREG_TEXUNIT_CONFIG, 1, 1);
    fsr3dsTevReset();
    s_atomic_bound = 1;
    s_tev_textured = -1;
    s_frame_upscale = WORLD_SHARPEN;
    ++s_draws_this_frame;
    ++s_scaled_frames;
}

typedef struct { float left, right, top, bottom; } UiDrawBounds;

static int ui_draws_disjoint(const UiDrawBounds *a, const UiDrawBounds *b)
{
    /* Leave room for subpixel rasterization at the native output size. */
    return a->right + 2.0f < b->left || b->right + 2.0f < a->left ||
        a->bottom + 2.0f < b->top || b->bottom + 2.0f < a->top;
}

static void batch_top_screen_ui(void)
{
    enum { MAX_DRAWS = 384, LOOKAHEAD = 64, MIN_SAVED_DRAWS = 2 };
    static uint16_t top_cmds[MAX_DRAWS], order[MAX_DRAWS], run_end[MAX_DRAWS];
    static UiDrawBounds bounds[MAX_DRAWS];
    static uint8_t removed[MAX_FRAME_COMMANDS];
    unsigned top_count = 0;
    unsigned scan = s_command_count;
    while (scan && top_count < MAX_DRAWS) {
        const FrameCommand *cmd = &s_commands[scan - 1];
        if (cmd->stream.target == s_bottom) {
            --scan;
            continue;
        }
        if (cmd->clear || cmd->strip || cmd->indexed || !cmd->count ||
            cmd->stream.target != s_top || cmd->stream.projection != PROJECTION_2D)
            break;
        top_cmds[top_count++] = (uint16_t)(scan - 1);
        --scan;
    }
    if (top_count < 2 * MIN_SAVED_DRAWS) return;
    for (unsigned l = 0, r = top_count - 1; l < r; ++l, --r) {
        uint16_t tmp = top_cmds[l];
        top_cmds[l] = top_cmds[r];
        top_cmds[r] = tmp;
    }
    const unsigned suffix_start = top_cmds[0];

    for (unsigned i = 0; i < top_count; ++i) {
        const FrameCommand *cmd = &s_commands[top_cmds[i]];
        const C3dP4Vtx *vertices = s_vbuf + cmd->first;
        float left = vertices[0].x, right = left, top = vertices[0].y, bottom = top;
        for (unsigned j = 0; j < cmd->count; ++j) {
            const float x = vertices[j].x, y = vertices[j].y;
            if (!(fabsf(x) <= 32768.0f && fabsf(y) <= 32768.0f)) return;
            if (x < left) left = x;
            if (x > right) right = x;
            if (y < top) top = y;
            if (y > bottom) bottom = y;
        }
        bounds[i] = (UiDrawBounds){left, right, top, bottom};
        order[i] = (uint16_t)i;
    }

    uint32_t copy_vertices = 0;
    unsigned saved = 0;
    for (unsigned i = 0; i < top_count; i = run_end[i]) {
        const FrameCommand *lead = &s_commands[top_cmds[order[i]]];
        unsigned end = i + 1;
        uint32_t combined = lead->count;
        for (unsigned j = end; j < top_count && j - i <= LOOKAHEAD; ++j) {
            const unsigned next = order[j];
            const FrameCommand *cmd = &s_commands[top_cmds[next]];
            if (combined + cmd->count >= STREAM_BASE_VERTICES ||
                !can_merge_draw(lead, &cmd->stream, cmd->count, 0)) continue;
            unsigned k = end;
            while (k < j && ui_draws_disjoint(&bounds[next], &bounds[order[k]])) ++k;
            if (k != j) continue;

            memmove(&order[end + 1], &order[end], (j - end) * sizeof *order);
            order[end++] = (uint16_t)next;
            combined += cmd->count;
        }
        run_end[i] = (uint16_t)end;
        if (end > i + 1) {
            copy_vertices += combined;
            saved += end - i - 1;
        }
    }
    if (saved < MIN_SAVED_DRAWS || copy_vertices > s_stream_capacity - s_vbuf_pos) return;

    /* Append the new runs so previously submitted draws and replay handles
     * can still use their original vertex ranges, and preserve s_bottom draws/clears. */
    memset(removed + suffix_start, 0, s_command_count - suffix_start);
    for (unsigned i = 0; i < top_count; i = run_end[i]) {
        if (run_end[i] == i + 1) continue;
        const uint32_t start = s_vbuf_pos;
        const uint16_t head_slot = top_cmds[order[i]];
        for (unsigned j = i; j < run_end[i]; ++j) {
            const uint16_t slot = top_cmds[order[j]];
            FrameCommand *cmd = &s_commands[slot];
            memcpy(s_vbuf + s_vbuf_pos, s_vbuf + cmd->first, cmd->count * sizeof *s_vbuf);
            s_vbuf_pos += cmd->count;
            if (j > i) removed[slot] = 1;
        }
        s_commands[head_slot].first = start;
        s_commands[head_slot].count = s_vbuf_pos - start;
    }
    unsigned output = suffix_start;
    for (unsigned i = suffix_start; i < s_command_count; ++i) {
        if (removed[i]) continue;
        if (output != i) s_commands[output] = s_commands[i];
        ++output;
    }
    s_command_count = output;
    if (p4_3ds_geometry_profile.sampling) s_ui_draws_batched += saved;
}

static unsigned box_channel(const uint16_t samples[4], unsigned shift, unsigned mask)
{
    unsigned sum = 2;
    for (unsigned i = 0; i < 4; ++i) sum += (samples[i] >> shift) & mask;
    return sum >> 2;
}

static void generate_compact_mips(C3D_Tex *tex, unsigned width, unsigned height,
                                  GPU_TEXCOLOR format, unsigned base)
{
    uint8_t *source = tex->data;
    unsigned level_size = base;
    const unsigned stride = format == GPU_L8 ? 1 : 2;
    for (unsigned level = 1; level <= tex->maxLevel; ++level) {
        uint8_t *dest = source + level_size;
        width >>= 1;
        height >>= 1;
        for (unsigned y = 0; y < height; ++y) {
            for (unsigned x = 0; x < width; ++x) {
                /* The four texels of an aligned 2x2 quad are adjacent in Morton order. */
                const uint8_t *p = source + stride * tiled_pixel_offset(2*x, 2*y, width / 4);
                uint8_t *out = dest + stride * tiled_pixel_offset(x, y, width / 8);
                if (format == GPU_L8) {
                    out[0] = (uint8_t)((p[0] + p[1] + p[2] + p[3] + 2) >> 2);
                } else {
                    uint16_t samples[4];
                    for (unsigned i = 0; i < 4; ++i)
                        samples[i] = (uint16_t)(p[2*i] | (p[2*i+1] << 8));
                    const unsigned packed = format == GPU_RGBA4 ?
                        (box_channel(samples, 12, 15) << 12) | (box_channel(samples, 8, 15) << 8) |
                        (box_channel(samples, 4, 15) << 4) | 15 :
                        (box_channel(samples, 11, 31) << 11) | (box_channel(samples, 6, 31) << 6) |
                        (box_channel(samples, 1, 31) << 1) | 1;
                    out[0] = (uint8_t)packed;
                    out[1] = (uint8_t)(packed >> 8);
                }
            }
        }
        source = dest;
        level_size >>= 2;
    }
}

/* Alpha-weighted 2x2 box filter in PICA200 Morton order for non-opaque RGBA8
 * textures (e.g. foliage and grass). Weighting RGB by alpha prevents transparent
 * black texels from bleeding dark fringes into leaf edges while preserving alpha. */
static void generate_rgba8_alpha_mips(C3D_Tex *tex, unsigned width, unsigned height, unsigned base)
{
    uint32_t *source = tex->data;
    unsigned level_texels = base >> 2;
    for (unsigned level = 1; level <= tex->maxLevel; ++level) {
        uint32_t *dest = source + level_texels;
        width >>= 1;
        height >>= 1;
        for (unsigned y = 0; y < height; ++y) {
            for (unsigned x = 0; x < width; ++x) {
                const uint32_t *q = source + tiled_pixel_offset(2 * x, 2 * y, width / 4);
                unsigned a_sum = 0, r_sum = 0, g_sum = 0, b_sum = 0;
                for (unsigned i = 0; i < 4; ++i) {
                    const uint32_t p = q[i];
                    const unsigned a = p & 0xffu;
                    a_sum += a;
                    r_sum += ((p >> 24) & 0xffu) * a;
                    g_sum += ((p >> 16) & 0xffu) * a;
                    b_sum += ((p >> 8) & 0xffu) * a;
                }
                const unsigned a_out = (a_sum + 2u) >> 2;
                unsigned r_out, g_out, b_out;
                if (a_sum) {
                    const unsigned half = a_sum >> 1;
                    r_out = (r_sum + half) / a_sum;
                    g_out = (g_sum + half) / a_sum;
                    b_out = (b_sum + half) / a_sum;
                } else {
                    unsigned ru = 2, gu = 2, bu = 2;
                    for (unsigned i = 0; i < 4; ++i) {
                        const uint32_t p = q[i];
                        ru += (p >> 24) & 0xffu;
                        gu += (p >> 16) & 0xffu;
                        bu += (p >> 8) & 0xffu;
                    }
                    r_out = ru >> 2;
                    g_out = gu >> 2;
                    b_out = bu >> 2;
                }
                dest[tiled_pixel_offset(x, y, width / 8)] =
                    (r_out << 24) | (g_out << 16) | (b_out << 8) | a_out;
            }
        }
        source = dest;
        level_texels >>= 2;
    }
}

static int mip_level_count(const C3dTexSlot *slot)
{
    if (slot->glyph || slot->portrait_filtered ||
        slot->w != slot->pw || slot->h != slot->ph ||
        slot->format == GPU_LA8 || slot->is_rgb565) return 0;
    if (!slot->opaque && slot->format != GPU_RGBA8) return 0;
    const int levels = C3D_TexCalcMaxLevel(slot->pw, slot->ph);
    return levels > 3 ? 3 : levels;
}

static void make_mip_chain(const C3dTexSlot *slot, void *data, u32 base, int levels)
{
    memcpy(data, slot->tex.data, base);
    C3D_Tex tex = slot->tex;
    tex.data = data;
    tex.maxLevel = (u8)levels;
    if (slot->format == GPU_RGBA8 && !slot->opaque)
        generate_rgba8_alpha_mips(&tex, slot->pw, slot->ph, base);
    else if (slot->format == GPU_RGB8 || slot->format == GPU_RGBA8)
        C3D_TexGenerateMipmap(&tex, GPU_TEXFACE_2D);
    else
        generate_compact_mips(&tex, slot->pw, slot->ph, slot->format, base);
    GSPGPU_FlushDataCache(data, C3D_TexCalcTotalSize(base, levels));
}

static void install_texture_mirror(C3dTexSlot *slot, void *mirror, int levels)
{
    slot->linear_data = slot->tex.data;
    slot->tex.data = mirror;
    slot->resident_mips = (unsigned)levels;
    if (levels) C3D_TexSetFilterMipmap(&slot->tex, GPU_NEAREST);
    if (s_bound_texture == &slot->tex) bind_texture(&slot->tex);
    ++s_field_copies;
    s_field_mip_textures += levels != 0;
}

static int queue_vram_texture(C3dTexSlot *slot, size_t mip_budget)
{
    const u32 base = (u32)texture_storage_size(slot);
    int levels = mip_level_count(slot);
    while (levels > 0 && C3D_TexCalcTotalSize(base, levels) - base > mip_budget) --levels;

    u32 size = C3D_TexCalcTotalSize(base, levels);
    void *mirror = vramAlloc(size);
    void *staging = mirror && levels ? linearAlloc(size) : NULL;
    if (levels && !staging) {
        if (mirror) vramFree(mirror);
        levels = 0;
        size = base;
        mirror = vramAlloc(size);
    }
    if (!mirror) return 0;

    const void *source = slot->tex.data;
    if (staging) {
        make_mip_chain(slot, staging, base, levels);
        source = staging;
    }

    /* Executed after the previous frame has retired, in the same GX queue
     * as the draw that will read the mirror. No per-copy PPF event wait. */
    if (R_FAILED(GX_TextureCopy((u32 *)source, 0, mirror, 0, size, GX_TRANSFER_RAW_COPY(1)))) {
        if (staging) linearFree(staging);
        vramFree(mirror);
        return 0;
    }
    if (s_stereo_slider) ++s_stereo_gx_entries;
    if (staging) s_texture_staging[s_texture_staging_count++] = staging;
    slot->gpu_read_epoch = s_gpu_epoch;
    install_texture_mirror(slot, mirror, levels);
    s_vram_texture_bytes += size;
    s_vram_mip_bytes += size - base;
    return 1;
}

static int install_linear_mips(C3dTexSlot *slot, u32 base, int levels)
{
    if (slot->resident_mips || slot->linear_data) return 0;
    const u32 bytes = C3D_TexCalcTotalSize(base, levels);
    void *mirror = linearAlloc(bytes);
    if (!mirror) return 0;
    make_mip_chain(slot, mirror, base, levels);
    /* prepare_field_textures runs right after begin_frame() retired prior
     * GPU readers, so the old level-0 allocation can be replaced in place
     * without retaining a duplicate base copy in linear memory. */
    void *old = slot->tex.data;
    slot->tex.data = mirror;
    linearFree(old);
    slot->resident_mips = (unsigned)levels;
    slot->mip_mirror_in_linear = 1;
    C3D_TexSetFilterMipmap(&slot->tex, GPU_NEAREST);
    if (s_bound_texture == &slot->tex) bind_texture(&slot->tex);
    ++s_field_copies;
    s_field_mip_textures += levels != 0;
    s_linear_mip_bytes += bytes - base;
    return 1;
}

static void prepare_field_textures(void)
{
    enum { BUDGET = 3 * 1024 * 1024, RESERVE = 1024 * 1024,
           MIP_BUDGET = 256 * 1024, LINEAR_BUDGET = 2560 * 1024, MAX_COPIES = 48 };
    const int linear = s_prepare_linear_mips;

    uint32_t weights[MAX_TEX_SLOTS] = {0};
    uint32_t textured_refs = 0;
    for (unsigned i = 0; i < s_command_count; ++i) {
        const FrameCommand *cmd = &s_commands[i];
        const C3dTexSlot *slot = cmd->stream.texture;
        if (!slot || !slot->valid || slot->is_rgb565 ||
            (cmd->stream.projection != PROJECTION_STATIC && cmd->stream.projection != PROJECTION_CLIP))
            continue;
        textured_refs += cmd->count;
        if (!slot->linear_data && !slot->resident_mips &&
            (!linear || (cmd->stream.texture_param & GPU_TEXTURE_MIN_FILTER(GPU_LINEAR))))
            weights[slot - s_texs] += cmd->count;
    }
    if (textured_refs < 2048) return;
    if (s_field_first_frame == FIELD_FRAME_FIRST) {
        /* Let the first world frame present with its original textures. */
        s_field_first_frame = FIELD_FRAME_PENDING;
        return;
    }
    if (linear && s_field_first_frame != FIELD_FRAME_COMPLETE) return;
    const uint64_t started = svcGetSystemTick();

    /* Bound the GX work added to any one frame. Normal rendering works
     * from the original linear textures until each mirror is queued. */
    unsigned copied = 0;
    const unsigned copies_per_frame = linear ? 2 : FIELD_COPIES_PER_FRAME;
    while (copied < copies_per_frame && s_field_copies < MAX_COPIES) {
        const size_t free = linear ? 0 : vramSpaceFree();
        const size_t base_bytes = s_vram_texture_bytes - s_vram_mip_bytes;
        if (!linear && (free <= RESERVE || base_bytes >= BUDGET)) break;
        size_t available = linear ? LINEAR_BUDGET - s_linear_mip_bytes : BUDGET - base_bytes;
        if (!linear && available > free - RESERVE) available = free - RESERVE;
        unsigned best = MAX_TEX_SLOTS;
        uint32_t best_weight = 0;
        int levels = 0;
        for (unsigned i = 0; i < MAX_TEX_SLOTS; ++i) {
            if (weights[i] <= best_weight) continue;
            const size_t size = texture_storage_size(&s_texs[i]);
            const int candidate_levels = linear ? mip_level_count(&s_texs[i]) : 0;
            if (size >= 4096 &&
                (!linear ? (size <= available) :
                 (size <= 256 * 1024 && candidate_levels > 0 &&
                  C3D_TexCalcTotalSize(size, candidate_levels) - size <= available))) {
                best = i;
                best_weight = weights[i];
                levels = candidate_levels;
            }
        }
        if (best == MAX_TEX_SLOTS) break;

        weights[best] = 0;
        C3dTexSlot *slot = &s_texs[best];
        if (linear) {
            /* Stage 9: selectively promote top-weighted immutable field textures
             * into fast on-chip VRAM after the first frame retires, keeping a
             * >= 1.0 MiB VRAM reserve for displays and transitions. */
            enum { VRAM_SELECTIVE_BUDGET = 2816 * 1024, VRAM_SELECTIVE_RESERVE = 1024 * 1024 };
            const size_t slot_base = texture_storage_size(slot);
            const size_t vfree = s_vram_promote_enabled ? vramSpaceFree() : 0;
            const size_t vbase = s_vram_texture_bytes - s_vram_mip_bytes;
            if (s_vram_promote_enabled &&
                vfree > VRAM_SELECTIVE_RESERVE + slot_base &&
                vbase + slot_base <= VRAM_SELECTIVE_BUDGET) {
                const size_t headroom = vfree - VRAM_SELECTIVE_RESERVE - slot_base;
                const size_t remaining = MIP_BUDGET > s_vram_mip_bytes ? MIP_BUDGET - s_vram_mip_bytes : 0;
                if (queue_vram_texture(slot, headroom < remaining ? headroom : remaining)) {
                    ++copied;
                    continue;
                }
            }
            if (install_linear_mips(slot, slot_base, levels)) ++copied;
            continue;
        }
        const size_t headroom = free - RESERVE - texture_storage_size(slot);
        const size_t remaining = MIP_BUDGET - s_vram_mip_bytes;
        if (queue_vram_texture(slot, headroom < remaining ? headroom : remaining)) ++copied;
    }
    if (copied < copies_per_frame || s_field_copies == MAX_COPIES) {
        s_prepare_vram_textures = s_prepare_linear_mips = 0;
        fprintf(stderr, "[P4PyriteCTR] field %s textures=%u bytes=%zu mip_textures=%u mip_bytes=%zu last_prepare=%.2fms\n",
                linear ? "linear" : "VRAM", s_field_copies, linear ? s_linear_mip_bytes : s_vram_texture_bytes,
                s_field_mip_textures, linear ? s_linear_mip_bytes : s_vram_mip_bytes,
                (double)(svcGetSystemTick() - started) * 1000.0 / SYSCLOCK_ARM11);
    }
}

static void stereo_split(void)
{
    if (s_stereo_gx_entries >= STEREO_GX_BUDGET) sync_gpu();
    else {
        C3D_FrameSplit(GX_CMDLIST_FLUSH);
        ++s_stereo_gx_entries;
    }
}

static void disable_stereo_fog(void)
{
    C3D_FVUnifSet(GPU_VERTEX_SHADER, s_stereo_fog, 0.0f, 0.0f, 0.0f, 0.0f);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, s_stereo_fog_range, 0.0f, 0.0f, 1.0f, 0.0f);
}

/* A second eye replays the same vertices and state using its own depth buffer.
 * Bottom-screen commands only run in the first pass, even across a barrier. */
static void submit_eye(unsigned first, unsigned world_end, int right_eye)
{
    unsigned clip_end = 0;
    int fast_clip = 0;
    const FrameCommand *static_uniforms = NULL;
    float last_z = 0.0f, last_w = 0.0f, last_limit = 0.0f;
    const float sign = right_eye ? 1.0f : -1.0f;
    for (unsigned i = first; i < s_command_count; ++i) {
        if (world_end && i == world_end) {
            resolve_scaled_world();
            static_uniforms = NULL;
        }
        const FrameCommand *cmd = &s_commands[i];
        const StreamState *stream = &cmd->stream;
        if (right_eye && stream->target != s_top) continue;
        C3D_RenderTarget *target = right_eye ? s_right : stream->target;
        if (world_end && i < world_end && target == s_top) target = s_world_target;
        if (cmd->clear) {
            static_uniforms = NULL;
            /* Keep room for the final draw and display transfer in the GX queue. */
            if (s_stereo_slider) {
                if (s_draws_this_frame) stereo_split();
                if (s_stereo_gx_entries >= STEREO_GX_BUDGET) {
                    ++s_clear_barriers;
                    sync_gpu();
                }
                ++s_stereo_gx_entries;
            } else if (s_queued_clear_commands >= 6) {
                ++s_clear_barriers;
                sync_gpu();
            } else if (s_draws_this_frame) C3D_FrameSplit(GX_CMDLIST_FLUSH);
            C3D_RenderTargetClear(target, cmd->clear, cmd->clear_color, 0xFFFFFF);
            ++s_queued_clear_commands;
            continue;
        }
        if (s_stereo_slider && (s_draws_this_frame & 15u) == 0) {
            u32 capacity, used;
            GPUCMD_GetBuffer(NULL, &capacity, &used);
            if (used >= capacity || capacity - used < STEREO_CMD_RESERVE_WORDS) {
                sync_gpu();
                static_uniforms = NULL;
            }
        }
        select_target(target);
        if (i >= clip_end) {
            clip_end = i + 1;
            fast_clip = 0;
            if (s_clip_dvlb && s_field_ready &&
                (!s_field_array_fallback || s_field_first_frame == FIELD_FRAME_COMPLETE) &&
                stream->projection == PROJECTION_CLIP) {
                uint32_t refs = cmd->count;
                while (clip_end < s_command_count && !s_commands[clip_end].clear &&
                       s_commands[clip_end].stream.projection == PROJECTION_CLIP)
                    refs += s_commands[clip_end++].count;
                fast_clip = refs >= 768;
            }
        }
        const int scene = stream->projection == PROJECTION_CLIP || stream->projection == PROJECTION_STATIC;
        const int warp_scene = s_stereo_limit > 0.0f && scene && stream->stereo_z > 0.0f &&
            stream->target == s_top && !title_cpu_transform;
        const int warp_hud = s_stereo_hud != 0.0f && stream->projection == PROJECTION_2D &&
            stream->target == s_top;
        const int warp = warp_scene || warp_hud;
        const float stereo_z = warp_scene ? s_stereo_slider * stream->stereo_z : 0.0f;
        const float stereo_w = warp_scene ? s_stereo_slider * stream->stereo_w : s_stereo_hud;
        const float limit = warp_scene ? s_stereo_limit : 0.025f;
        const int stereo_clip = warp_scene && fast_clip && s_stereo_clip_dvlb;
        shaderProgram_s *stereo_program = stereo_clip ? &s_stereo_clip_prog : &s_stereo_prog;
        const int upload_warp = warp && (s_stream_program != stereo_program ||
            last_z != stereo_z || last_w != stereo_w || last_limit != limit);
        if (stream->projection == PROJECTION_STATIC) {
            shaderProgram_s *program = warp ? &s_stereo_prog : &s_static_prog;
            if (s_stream_program != program) static_uniforms = NULL;
            bind_stream(program, s_static_vbuf);
            if (!static_uniforms ||
                memcmp(static_uniforms->projection, cmd->projection, sizeof cmd->projection)) {
                C3D_FVec *m = C3D_FVUnifWritePtr(GPU_VERTEX_SHADER, warp ? s_stereo_projection : s_static_projection, 4);
                for (unsigned row = 0; row < 4; ++row) {
                    m[row].x = cmd->projection[row][0]; m[row].y = cmd->projection[row][1];
                    m[row].z = cmd->projection[row][2]; m[row].w = cmd->projection[row][3];
                }
                if (p4_3ds_geometry_profile.sampling) ++s_static_uniform_uploads;
            }
            const int fog_enabled = cmd->fog[3] != 0.0f;
            const int fog_changed = !static_uniforms || (static_uniforms->fog[3] != 0.0f) != fog_enabled;
            if (fog_changed && !warp) C3D_BoolUnifSet(GPU_VERTEX_SHADER, s_static_use_fog, fog_enabled);
            if (fog_changed && warp && !fog_enabled) disable_stereo_fog();
            if (fog_enabled && (!static_uniforms || !static_uniforms->fog[3] ||
                memcmp(static_uniforms->fog, cmd->fog, 3 * sizeof(float)))) {
                C3D_FVUnifSet(GPU_VERTEX_SHADER, warp ? s_stereo_fog : s_static_fog, cmd->fog[0], cmd->fog[1], cmd->fog[2], 0);
            }
            if (fog_enabled && (!static_uniforms || !static_uniforms->fog[3] ||
                static_uniforms->fog_end != cmd->fog_end ||
                static_uniforms->fog_inverse != cmd->fog_inverse)) {
                C3D_FVUnifSet(GPU_VERTEX_SHADER, warp ? s_stereo_fog_range : s_static_fog_range, cmd->fog_end, cmd->fog_inverse, 0, 0);
            }
            s_stream_projection = NULL;
            static_uniforms = cmd;
            if (p4_3ds_geometry_profile.sampling) s_static_refs += cmd->count;
        } else {
            static_uniforms = NULL;
            bind_stream(warp ? stereo_program : fast_clip ? &s_clip_prog : &s_prog, s_vbuf);
            if (warp && !stereo_clip) {
                const C3D_Mtx *projection = warp_scene ? &s_proj_clip : &s_proj_2d;
                if (s_stream_projection != projection) {
                    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_stereo_projection, projection);
                    disable_stereo_fog();
                    s_stream_projection = projection;
                }
            }
        }
        if (upload_warp) {
            last_z = stereo_z;
            last_w = stereo_w;
            last_limit = limit;
            C3D_FVUnifSet(GPU_VERTEX_SHADER, stereo_clip ? s_stereo_clip_warp : s_stereo_warp,
                          sign * stereo_z, sign * stereo_w, limit, 0);
        }
        if (!warp) {
            if (fast_clip) {
                if (p4_3ds_geometry_profile.sampling) s_fast_clip_refs += cmd->count;
            } else if (stream->projection == PROJECTION_CHOICES) {
                C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, s_u_proj, &stream->choice_matrix);
                s_stream_projection = NULL;
            } else if (stream->projection != PROJECTION_STATIC) {
                set_stream_projection(stream->projection == PROJECTION_CLIP ? &s_proj_clip : &s_proj_2d);
            }
        }
        apply_draw_state(&stream->state);
        C3dTexSlot *slot = stream->texture;
        if (slot) slot->gpu_read_epoch = s_gpu_epoch;
        if (stream->projection == PROJECTION_STATIC) s_static_read_epoch = s_gpu_epoch;
        u32 draw_param = stream->texture_param;
        /* Bound distant texture fetches on the station's linear-memory path.
         * Magnification and draws with alpha keep their existing sampler. */
        if (s_station_fallback && scene && slot && slot->opaque && !slot->resident_mips &&
            slot->pw >= 64 && slot->ph >= 64)
            draw_param &= ~GPU_TEXTURE_MIN_FILTER(GPU_LINEAR);
        const unsigned mips = slot ? texture_mips_for_draw(slot, scene, draw_param) : 0;
        /* Citro3D records the descriptor immediately. Restore the game's
         * current sampler setting after recording this draw's GPU registers. */
        const u32 live_param = slot ? slot->tex.param : 0;
        if (slot && live_param != draw_param) {
            slot->tex.param = draw_param;
            bind_texture(&slot->tex);
        }
        if (slot) set_texture_mips(slot, mips);
        apply_texture(slot);
        if (cmd->indexed) {
            const int is_static = stream->projection == PROJECTION_STATIC;
            const uint16_t *indices = is_static ? (const uint16_t *)s_static_vbuf : s_indexbuf;
            C3D_DrawElements(cmd->strip ? GPU_TRIANGLE_STRIP : GPU_TRIANGLES,
                             cmd->count, C3D_UNSIGNED_SHORT, indices + cmd->first);
            if (is_static && p4_3ds_geometry_profile.sampling) {
                ++s_static_index_draws;
                s_static_index_refs += cmd->count;
            }
        } else if (cmd->strip) C3D_DrawArrays(GPU_TRIANGLE_STRIP, cmd->first, cmd->count);
        else draw_stream(cmd->first, cmd->count);
        if (slot && live_param != draw_param) {
            slot->tex.param = live_param;
            bind_texture(&slot->tex);
        }
        ++s_draws_this_frame;
        if (p4_3ds_geometry_profile.sampling) {
            const unsigned pass = !scene ? PASS_2D : (stream->state.blend ? PASS_BLEND : PASS_OPAQUE);
            if (scene && slot) {
                ++s_textured_scene_draws;
                if (slot->linear_data && !slot->mip_mirror_in_linear) ++s_vram_draws;
                if (mips) ++s_mip_draws;
            }
            ++s_pass_work[pass].draws;
            s_pass_work[pass].references += cmd->count;
            if (stream->state.cull != P4_3DS_CULL_NONE) ++s_cull_draws;
        }
    }
    if (world_end && world_end == s_command_count) resolve_scaled_world();
}

static void submit_queued_commands(int complete_frame)
{
    if (!s_command_count) return;
    if (complete_frame && s_field_ready && !title_cpu_transform) batch_top_screen_ui();
    if (complete_frame && s_bg_cache_enabled && s_field_ready && !title_cpu_transform && !s_stereo_slider) {
        /* Stage 11: hash the opaque static/world prefix to measure consecutive
         * stationary environment frames (e.g. fixed dialogue views). */
        uint64_t h = 14695981039346656037ull;
        unsigned env_draws = 0;
        for (unsigned i = 0; i < s_command_count; ++i) {
            const FrameCommand *c = &s_commands[i];
            if (c->stream.target != s_top) continue;
            if (c->clear) {
                h = (h ^ c->clear_color) * 1099511628211ull;
                continue;
            }
            if (c->stream.projection != PROJECTION_STATIC && c->stream.projection != PROJECTION_CLIP)
                break;
            if (c->stream.state.blend) break;
            h = (h ^ (uint64_t)(uintptr_t)c->stream.texture ^ ((uint64_t)c->count << 32)) * 1099511628211ull;
            if (c->stream.projection == PROJECTION_STATIC) {
                const uint32_t *mp = (const uint32_t *)&c->projection[0][0];
                for (unsigned k = 0; k < 16; ++k) h = (h ^ mp[k]) * 1099511628211ull;
            }
            ++env_draws;
        }
        if (env_draws >= 4u && env_draws == s_bg_prefix_draws && h == s_bg_prefix_hash) {
            ++s_stationary_streak;
            ++s_stationary_frames;
        } else {
            s_bg_prefix_hash = h;
            s_bg_prefix_draws = env_draws;
            s_stationary_streak = 0;
        }
    } else if (complete_frame) {
        s_bg_prefix_draws = 0;
        s_stationary_streak = 0;
    }
    const unsigned first = s_field_ready && !title_cpu_transform && !s_in_frame && s_commands[0].clear &&
        s_commands[0].stream.target == s_top;
    const u32 clear = first && (s_commands[0].clear & C3D_CLEAR_COLOR) ?
        s_commands[0].clear_color : 0x000000FF;
    const unsigned world_end = complete_frame ? scaled_world_end(first) : 0;
    const int prepare_textures = complete_frame && (s_prepare_vram_textures || s_prepare_linear_mips) &&
        s_field_ready && !s_in_frame && !title_cpu_transform;
    if (s_station_fallback && s_field_ready && !s_station_frame_started) {
        for (unsigned i = first; i < s_command_count; ++i) {
            if (s_commands[i].stream.projection != PROJECTION_CLIP) continue;
            s_station_frame_started = 1;
            fprintf(stderr, "[P4PyriteCTR] station first 3D submission (%u queued commands)\n", s_command_count - first);
            fflush(stderr);
            break;
        }
    }
    begin_frame(clear);
    if (s_test_trace_frames) {
        fprintf(stderr, "[P4PyriteCTR] f7-trace frame %u: begin_frame ok (cmds=%u prep=%d vram=%zu static_pos=%u)\n",
                s_frames + 1, s_command_count, prepare_textures, s_vram_texture_bytes, s_static_pos);
        fflush(stderr);
    }
    if (s_station_frame_started == 1) {
        s_station_frame_started = 2;
        s_field_first_frame = FIELD_FRAME_PENDING;
    }
    if (prepare_textures) prepare_field_textures();
    if (s_test_trace_frames) {
        fprintf(stderr, "[P4PyriteCTR] f7-trace frame %u: prepare ok (copies=%u vram=%zu)\n",
                s_frames + 1, s_field_copies, s_vram_texture_bytes);
        fflush(stderr);
    }
    if (world_end) {
        C3D_RenderTargetClear(s_world_target, C3D_CLEAR_ALL, clear, 0xFFFFFF);
        ++s_queued_clear_commands;
    }
    const uint64_t started = svcGetSystemTick();
    const uint64_t barrier_before = s_barrier_ticks;
    flush_vbuf();
    submit_eye(first, world_end, 0);
    if (s_stereo_slider) {
        /* Finish the left target's draw list before emitting the right eye. */
        stereo_split();
        submit_eye(first, 0, 1);
    }
    s_command_count = 0;
    s_submit_ticks += (svcGetSystemTick() - started) - (s_barrier_ticks - barrier_before);
}

static void submit_commands(void)
{
    submit_queued_commands(0);
}

static int im2d_triangles_disjoint(GLenum mode, const C3dP4Vtx *list, uint32_t count)
{
    if (count == 3) return 1;
    if (count != 6 || (mode != GL_TRIANGLE_STRIP && mode != GL_TRIANGLE_FAN)) return 0;
    /* A fan or strip's two triangles are disjoint when their free vertices
     * lie on opposite sides of the shared edge, after screen quantization. */
    const C3dP4Vtx *a = &list[mode == GL_TRIANGLE_FAN ? 0 : 1], *b = &list[2];
    const C3dP4Vtx *c = &list[mode == GL_TRIANGLE_FAN ? 1 : 0], *d = &list[5];
    const float x = b->x - a->x, y = b->y - a->y;
    const float lhs = x * (c->y - a->y) - y * (c->x - a->x);
    const float rhs = x * (d->y - a->y) - y * (d->x - a->x);
    return (lhs < 0 && rhs > 0) || (lhs > 0 && rhs < 0);
}

static void draw_im2d_pass(GLenum mode, const P4Sky2Vertex *verts, int32_t numVerts,
                     const uint16_t *indices, int32_t numIndices, GLuint texId,
                     const P4C3dDrawState *state, const P4C3dDrawState *failure,
                     const DialogueIndicator *indicator)
{
    static unsigned s_im2d_calls;
    s_im2d_calls++;
    if (!s_inited || !verts || numVerts <= 0 || !draw_has_output(state)) return;
    if (!s_streams[1]) ensure_frame();
    if ((s_choice_draw && !s_bottom_choice) || (indicator && !s_bottom_drawn)) {
        extern u32 p4_3ds_bottom_game_color(void);
        u32 bg = p4_3ds_bottom_game_color();
        if (bg == 0x423C2B && p4_3ds_pyrite_ui()) bg = 0x796846;
        queue_target_clear(s_bottom, C3D_CLEAR_ALL, (bg << 8) | 0xFF);
        s_bottom_drawn = 1;
    }
    if (s_choice_draw) s_bottom_choice = 1;
    s_on_bottom = s_choice_draw || indicator != NULL;
    C3dTexSlot *tex = find_tex(texId, 0);
    UiTexCoords uv = { .scale_u = tex ? (float)tex->w / tex->pw : 1.0f,
                      .scale_v = tex ? (float)tex->h / tex->ph : 1.0f };
    u32 texture_param = tex ? tex->tex.param : 0;
    if (tex && tex->portrait_filtered)
        texture_param |= GPU_TEXTURE_MIN_FILTER(GPU_LINEAR) | GPU_TEXTURE_MAG_FILTER(GPU_LINEAR);
    tex = glyph_atlas_texture(tex, &uv.u, &uv.v, &texture_param);
    if (tex == &s_glyph_atlas) {
        uv.scale_u = (float)GLYPH_SIZE / GLYPH_ATLAS_W;
        uv.scale_v = (float)GLYPH_SIZE / GLYPH_ATLAS_H;
    }
    StreamState stream = {
        .target = s_on_bottom ? s_bottom : s_top, .texture = tex,
        .texture_param = texture_param, .state = draw_state_for_gpu(state),
        .projection = s_on_bottom ? PROJECTION_CHOICES : PROJECTION_2D,
    };
    stream.state.cull = P4_3DS_CULL_NONE;
    if (indicator) {
        const float left = indicator->x - 292.0f * (640.0f / 400.0f);
        const float top = indicator->y - 214.0f * (448.0f / 240.0f);
        Mtx_OrthoTilt(&stream.choice_matrix, left, left + 512.0f,
                     top + 448.0f, top, -1.0f, 1.0f, true);
        stream.choice_matrix.r[2] = s_proj_2d.r[2];
        if (indicator->window) dialogue_pending = indicator->window;
    } else if (s_on_bottom) {
        stream.choice_matrix = s_proj_choices;
    }
    int32_t count = indices ? numIndices : numVerts;
    uint32_t start = s_vbuf_pos;
    int textured = (tex && tex->valid) ? 1 : 0;
    #define VTX_AT(i) (&verts[indices ? indices[i] : (i)])
    if (citro3d_p4_uses_indexed_stream() && !failure && count == 4 &&
        (mode == GL_TRIANGLE_FAN || mode == GL_TRIANGLE_STRIP)) {
        const uint32_t first_index = next_index_offset(&stream, 6, 0);
        if (indexed_range_fits(4, first_index, 6)) {
            for (unsigned i = 0; i < 4; ++i)
                emit_vtx(s_vbuf + start + i, VTX_AT(i), textured, &uv);
            uint16_t *out = s_indexbuf + first_index;
            out[0] = start;
            out[1] = start + 1;
            out[2] = start + 2;
            out[3] = start + (mode == GL_TRIANGLE_STRIP ? 1 : 0);
            out[4] = start + 2;
            out[5] = start + 3;
            record_indexed(&stream, first_index, 6, 4);
            return;
        }
    }
    if (mode == GL_TRIANGLES) {
        for (int32_t i = 0; i + 2 < count; i += 3) {
            reserve_vertices(&stream, &start, 3);
            emit_vtx(&s_vbuf[s_vbuf_pos++], VTX_AT(i), textured, &uv);
            emit_vtx(&s_vbuf[s_vbuf_pos++], VTX_AT(i + 1), textured, &uv);
            emit_vtx(&s_vbuf[s_vbuf_pos++], VTX_AT(i + 2), textured, &uv);
        }
    } else if (mode == GL_TRIANGLE_STRIP) {
        for (int32_t i = 0; i + 2 < count; i++) {
            reserve_vertices(&stream, &start, 3);
            emit_vtx(&s_vbuf[s_vbuf_pos++], VTX_AT(i), textured, &uv);
            emit_vtx(&s_vbuf[s_vbuf_pos++], VTX_AT(i + 1), textured, &uv);
            emit_vtx(&s_vbuf[s_vbuf_pos++], VTX_AT(i + 2), textured, &uv);
        }
    } else if (mode == GL_TRIANGLE_FAN) {
        for (int32_t i = 1; i + 1 < count; i++) {
            reserve_vertices(&stream, &start, 3);
            emit_vtx(&s_vbuf[s_vbuf_pos++], VTX_AT(0), textured, &uv);
            emit_vtx(&s_vbuf[s_vbuf_pos++], VTX_AT(i), textured, &uv);
            emit_vtx(&s_vbuf[s_vbuf_pos++], VTX_AT(i + 1), textured, &uv);
        }
    }
    #undef VTX_AT

    const uint32_t emitted = s_vbuf_pos - start;
    if (failure && emitted && !state->zwrite &&
        state->colorMaskDisabled == failure->colorMaskDisabled &&
        im2d_triangles_disjoint(mode, s_vbuf + start, emitted)) {
        stream.state.alphaFunc = 0;
        stream.state.alphaInvert = 0;
        ++s_alpha_draws_folded;
        record_draw(&stream, start, emitted);
        return;
    }
    record_draw(&stream, start, emitted);
    if (failure && emitted) {
        stream.state = draw_state_for_gpu(failure);
        stream.state.cull = P4_3DS_CULL_NONE;
        record_draw(&stream, start, emitted);
        s_alpha_vertices_reused += emitted;
    }
}

void p4_3ds_dialogue_accent(int enabled)
{
    extern int p4_3ds_dialogue_smoothing_enabled(void);
    s_dialogue_accent = enabled && p4_3ds_dialogue_smoothing_enabled();
}

static int draw_dialogue_accent(const P4Sky2Vertex *verts, const P4C3dDrawState *state,
                                const P4C3dDrawState *failure)
{
    enum { POINTS = 10 };
    /* The strip alternates the upper and lower boundaries. Walk its outline
     * once to make a one-LCD-pixel gradient centered on each edge. */
    static const unsigned outline[POINTS] = {0, 2, 4, 6, 8, 9, 7, 5, 3, 1};
    const float sx = 400.0f / 640.0f, sy = 240.0f / 448.0f;
    float area = 0.0f;
    for (unsigned i = 0; i < POINTS; ++i) {
        const P4Sky2Vertex *a = &verts[outline[i]], *b = &verts[outline[(i + 1) % POINTS]];
        area += a->x * b->y - a->y * b->x;
    }
    if (!isfinite(area) || fabsf(area) < 1.0f) return 0;
    const float winding = area > 0.0f ? 1.0f : -1.0f;
    float normals[POINTS][2];
    for (unsigned i = 0; i < POINTS; ++i) {
        const P4Sky2Vertex *a = &verts[outline[i]], *b = &verts[outline[(i + 1) % POINTS]];
        const float dx = (b->x - a->x) * sx, dy = (b->y - a->y) * sy;
        const float length = sqrtf(dx * dx + dy * dy);
        if (!(length > 0.05f)) return 0;
        normals[i][0] = winding * dy / length;
        normals[i][1] = -winding * dx / length;
    }
    P4Sky2Vertex inner[POINTS], outer[POINTS], fringe[6 * POINTS];
    for (unsigned i = 0; i < POINTS; ++i) {
        const unsigned at = outline[i], prev = (i + POINTS - 1) % POINTS;
        const float dot = normals[prev][0] * normals[i][0] + normals[prev][1] * normals[i][1];
        if (!(dot > -0.75f)) return 0;
        const float half_pixel = 0.5f / (1.0f + dot);
        const float x = half_pixel * (normals[prev][0] + normals[i][0]) / sx;
        const float y = half_pixel * (normals[prev][1] + normals[i][1]) / sy;
        inner[at] = outer[at] = verts[at];
        inner[at].x -= x;
        inner[at].y -= y;
        outer[at].x += x;
        outer[at].y += y;
        outer[at].a = 0;
    }
    for (unsigned i = 0; i < POINTS; ++i) {
        const unsigned a = outline[i], b = outline[(i + 1) % POINTS];
        P4Sky2Vertex *edge = fringe + i * 6;
        edge[0] = inner[a]; edge[1] = outer[a]; edge[2] = inner[b];
        edge[3] = inner[b]; edge[4] = outer[a]; edge[5] = outer[b];
    }
    P4C3dDrawState coverage = *state;
    coverage.alphaFunc = 0;
    coverage.alphaInvert = 0;
    coverage.zwrite = 0;
    coverage.blend = 1;
    coverage.blendEquation = GL_FUNC_ADD;
    coverage.src = GL_SRC_ALPHA;
    coverage.dst = GL_ONE_MINUS_SRC_ALPHA;
    draw_im2d_pass(GL_TRIANGLE_STRIP, inner, POINTS, NULL, 0, 0, state, failure, NULL);
    draw_im2d_pass(GL_TRIANGLES, fringe, 6 * POINTS, NULL, 0, 0, &coverage, NULL, NULL);
    return 1;
}

static void draw_im2d(GLenum mode, const P4Sky2Vertex *verts, int32_t numVerts,
                     const uint16_t *indices, int32_t numIndices, GLuint texture,
                     const P4C3dDrawState *state, const P4C3dDrawState *failure)
{
    if (s_choice_draw && lcd_replies) return;
    if (s_dialogue_accent && s_inited && !s_choice_draw && !texture && verts && !indices &&
        mode == GL_TRIANGLE_STRIP && numVerts == 10 && draw_dialogue_accent(verts, state, failure))
        return;
    draw_im2d_pass(mode, verts, numVerts, indices, numIndices, texture, state, failure, NULL);
    if (indicator_draw && !s_bottom_choice && !touch_ui_log_active() && !lcd_replies) {
        draw_im2d_pass(mode, verts, numVerts, indices, numIndices, texture, state, failure, indicator_draw);
        s_on_bottom = 0;
    }
}

void citro3d_p4_im2d_draw(GLenum mode, const P4Sky2Vertex *verts, int32_t numVerts,
                         const uint16_t *indices, int32_t numIndices,
                         GLuint texture, const P4C3dDrawState *state)
{
    draw_im2d(mode, verts, numVerts, indices, numIndices, texture, state, NULL);
}

void citro3d_p4_im2d_alpha_passes(GLenum mode, const P4Sky2Vertex *verts, int32_t numVerts,
                                  const uint16_t *indices, int32_t numIndices,
                                  GLuint texture, const P4C3dDrawState *state, int fail)
{
    P4C3dDrawState failed = *state;
    failed.zwrite = 0;
    failed.alphaInvert = 1;
    if (fail == 3) failed.colorMaskDisabled |= 8u;
    if (!fail || !draw_has_output(&failed)) {
        draw_im2d(mode, verts, numVerts, indices, numIndices, texture, state, NULL);
        return;
    }
    if (!draw_has_output(state)) {
        draw_im2d(mode, verts, numVerts, indices, numIndices, texture, &failed, NULL);
        return;
    }

    const int32_t count = indices ? numIndices : numVerts;
    if (count < 3) return;
    const uint64_t expanded = mode == GL_TRIANGLES ? (uint32_t)count :
        3ull * (uint32_t)(count - 2);
    if (expanded < STREAM_BASE_VERTICES && expanded <= s_stream_capacity - s_vbuf_pos) {
        draw_im2d(mode, verts, numVerts, indices, numIndices, texture, state, &failed);
    } else {
        /* Preserve the full first pass before the second when the list rolls
         * over the frame arena. */
        draw_im2d(mode, verts, numVerts, indices, numIndices, texture, state, NULL);
        draw_im2d(mode, verts, numVerts, indices, numIndices, texture, &failed, NULL);
    }
}

static void present_top_stereo(void)
{
    /* Finish the draw queue with both automatic top transfers detached.
     * Serialize the display transfers, then present the complete eye pair. */
    C3D_RenderTargetSetOutput(NULL, GFX_TOP, GFX_LEFT, 0);
    C3D_RenderTargetSetOutput(NULL, GFX_TOP, GFX_RIGHT, 0);
    C3D_FrameEnd(GX_CMDLIST_FLUSH);
    const u32 dimensions = GX_BUFFER_DIM(s_top->frameBuf.width, s_top->frameBuf.height);
    C3D_SyncDisplayTransfer(s_top->frameBuf.colorBuf, dimensions,
        (u32 *)gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL), dimensions, s_top_transfer_flags);
    C3D_SyncDisplayTransfer(s_right->frameBuf.colorBuf, dimensions,
        (u32 *)gfxGetFramebuffer(GFX_TOP, GFX_RIGHT, NULL, NULL), dimensions, s_top_transfer_flags);
    gfxScreenSwapBuffers(GFX_TOP, true);
    s_top->used = s_right->used = false;
    C3D_RenderTargetSetOutput(s_top, GFX_TOP, GFX_LEFT, s_top_transfer_flags);
    C3D_RenderTargetSetOutput(s_right, GFX_TOP, GFX_RIGHT, s_top_transfer_flags);
}

void citro3d_p4_present(void)
{
    if (!s_inited) return;
    extern void p4_3ds_hitch_add_present(uint64_t ticks);
    const uint64_t present_t0 = svcGetSystemTick();
    submit_queued_commands(1);
    ensure_frame();
    if (s_bottom_drawn && !s_on_bottom) {
        /* A clear-only choice pass also needs a bottom-screen transfer. */
        select_target(s_bottom);
        select_target(s_top);
    } else if (s_bottom_drawn) {
        select_target(s_bottom);
    }
    flush_vbuf();
    if (s_test_trace_frames) {
        fprintf(stderr, "[P4PyriteCTR] f7-trace frame %u: calling FrameEnd (draws=%u vbuf=%u)\n",
                s_frames + 1, s_draws_this_frame, s_vbuf_pos);
        fflush(stderr);
    }
    if (s_frame_upscale == WORLD_SHARPEN && s_scaled_frames == 1) {
        fprintf(stderr, "[P4PyriteCTR] first PICASR frame %u submit\n", s_frames + 1);
        fflush(stderr);
        s_trace_upscale_complete = 1;
    }
    if (s_stereo_slider && !s_bottom_drawn) present_top_stereo();
    else C3D_FrameEnd(GX_CMDLIST_FLUSH);
    if (s_test_trace_frames) {
        --s_test_trace_frames;
        fprintf(stderr, "[P4PyriteCTR] f7-trace frame %u: FrameEnd ok\n", s_frames + 1);
        fflush(stderr);
    }
    p4_3ds_hitch_add_present(svcGetSystemTick() - present_t0);
    s_bottom_transfer_pending = s_bottom_drawn;
    lcd_replies=0;
    choice_touch_visible = s_bottom_choice ? choice_touch_pending : (ChoiceTouch){0};
    choice_touch_pending = (ChoiceTouch){0};
    dialogue_visible = s_bottom_choice ? NULL : dialogue_pending;
    dialogue_pending = NULL;
    indicator_draw = NULL;
    indicator_count = 0;
    s_bottom_drawn = s_bottom_choice = s_on_bottom = 0;
    s_choice_scope = s_choice_draw = 0;
    if (s_choice_node_count) {
        memset(s_choice_nodes, 0, sizeof s_choice_nodes);
        s_choice_node_count = 0;
    }
    s_in_frame = 0;
    s_frames++;
    record_frame_timing(svcGetSystemTick());
    if (p4_3ds_geometry_profile.sampling) {
        s_gpu_sample_frame = s_frames;
        s_gpu_upscale = s_frame_upscale;
    }
    s_frame_upscale = WORLD_NATIVE;
    if (s_frames == 1 || (s_frames % 120) == 0) {
        const P4GeometryProfile *profile = &p4_3ds_geometry_profile;
        if (s_field_ready && s_compact_field_buffers) {
            size_t texture_saved = 0;
            unsigned compact_textures = 0;
            for (unsigned i = 0; i < MAX_TEX_SLOTS; ++i) {
                const C3dTexSlot *slot = &s_texs[i];
                if (!slot->valid || slot->format == GPU_RGBA8 || slot->is_rgb565) continue;
                ++compact_textures;
                texture_saved += (size_t)slot->pw * slot->ph * (4u - texture_pixel_bytes(slot->format));
            }
            fprintf(stderr, "[P4PyriteCTR] compact buffers frame %u (textures=%u saved=%zu bytes depth=24)\n",
                    s_frames, compact_textures, texture_saved);
        }
        if (s_world_target) {
            fprintf(stderr, "[P4PyriteCTR] scaled world frames=%u at frame %u\n", s_scaled_frames, s_frames);
        }
        extern unsigned p4_3ds_mesh_reused;
        if (p4_3ds_mesh_reused) {
            fprintf(stderr, "[P4PyriteCTR] frame %u reused mesh passes=%u\n",
                    s_frames, p4_3ds_mesh_reused);
            p4_3ds_mesh_reused = 0;
        }
        fprintf(stderr, "[P4PyriteCTR] citro3d frame %u (draws=%u stream=%u gpu_meshes=%u indices=%u packed=%u rollover=%u clear_sync=%u resource_sync=%u sparse_saved=%u wait=%.2fms barrier=%.2fms submit=%.2fms upload=%.2fms gpu_prev=%.2fms mesh=%.2fms cache=%.2fms skin=%.2fms sleep=%.2fms)\n",
                s_frames, s_draws_this_frame, (unsigned)(s_stream_emitted + s_vbuf_pos),
                s_atomic_draws, s_atomic_indices, s_packed_reused, s_stream_rollovers,
                s_clear_barriers, s_resource_barriers, p4_3ds_sparse_saved,
                (double)s_wait_ticks / 268123.480, (double)s_barrier_ticks / 268123.480,
                (double)s_submit_ticks / 268123.480, (double)s_upload_ticks / 268123.480,
                (double)s_gpu_previous_ms,
                (double)p4_3ds_mesh_ticks * 1000.0 / SYSCLOCK_ARM11,
                (double)p4_3ds_cache_ticks * 1000.0 / SYSCLOCK_ARM11,
                (double)p4_3ds_skin_ticks * 1000.0 / SYSCLOCK_ARM11,
                (double)p4_3ds_sleep_ticks * 1000.0 / SYSCLOCK_ARM11);
        if (profile->transformed_vertices || profile->pack_ticks || profile->culled_materials ||
            profile->lod_draws || profile->skin_total_verts) {
            const double ms = 1000.0 / SYSCLOCK_ARM11;
            fprintf(stderr, "[P4PyriteCTR] geometry frame %u (vertices=%u reprojected=%u parallel_draws=%u skin_parallel=%u skin_verts=%u skin_rigid=%u/%u pack_parallel=%u pack_inside_refs=%u frustum_materials=%u frustum_indices=%u lod_draws=%u lod_saved_refs=%u transform=%.2fms join_core2=%.2fms join_core1=%.2fms pack=%.2fms)\n",
                    s_frames, profile->transformed_vertices, profile->reprojected_vertices, profile->parallel_draws,
                    profile->parallel_skin_vertices, profile->skin_total_verts,
                    profile->skin_rigid_nrm, profile->skin_rigid_nonrm,
                    profile->parallel_pack_triangles,
                    profile->inside_pack_refs,
                    profile->culled_materials, profile->culled_references,
                    profile->lod_draws, profile->lod_saved_refs,
                    profile->transform_ticks * ms, profile->worker_wait_ticks[0] * ms,
                    profile->worker_wait_ticks[1] * ms, profile->pack_ticks * ms);
        }
        if (s_strip_draws) {
            fprintf(stderr, "[P4PyriteCTR] strip frame %u (draws=%u vertices_saved=%u)\n",
                    s_frames, s_strip_draws, s_strip_vertices_saved);
        }
        if (s_indexed_draws) {
            fprintf(stderr, "[P4PyriteCTR] indexed stream frame %u (batches=%u indices=%u vertices_saved=%u)\n",
                    s_frames, s_indexed_draws, s_indexed_indices, s_indexed_saved);
        }
        if (s_alpha_draws_folded || s_alpha_vertices_reused) {
            fprintf(stderr, "[P4PyriteCTR] alpha frame %u (draws_folded=%u vertices_reused=%u)\n",
                    s_frames, s_alpha_draws_folded, s_alpha_vertices_reused);
        }
        dump_frame_timing_summary(s_frames);
        p4_3ds_geometry_profile.lod_draws = p4_3ds_geometry_profile.lod_saved_refs = 0;
        if (s_frames == 1) fflush(stderr);
    }
    p4_3ds_geometry_profile = (P4GeometryProfile){
        .sampling = (s_frames % 120) == 119,
        .lod_draws = p4_3ds_geometry_profile.lod_draws,
        .lod_saved_refs = p4_3ds_geometry_profile.lod_saved_refs,
    };
    s_hitch_mesh_ticks = p4_3ds_mesh_ticks;
    s_hitch_wait_ticks = s_wait_ticks + s_barrier_ticks;
    s_hitch_upload_ticks = s_upload_ticks;
    s_hitch_sleep_ticks = p4_3ds_sleep_ticks;
    p4_3ds_mesh_ticks = p4_3ds_cache_ticks = p4_3ds_skin_ticks = p4_3ds_sleep_ticks = 0;
    s_atomic_draws = s_atomic_indices = s_packed_reused = 0;
    s_strip_draws = s_strip_vertices_saved = 0;
    s_indexed_draws = s_indexed_saved = s_indexed_indices = 0;
    s_alpha_draws_folded = s_alpha_vertices_reused = 0;
    s_stream_emitted = s_stream_rollovers = s_clear_barriers = s_resource_barriers = 0;
    p4_3ds_sparse_saved = 0;
    s_wait_ticks = s_barrier_ticks = s_submit_ticks = s_upload_ticks = 0;
    s_draws_this_frame = 0;
    if (s_streams[1]) {
        /* Prepare the next frame in storage the submitted frame cannot read. */
        s_stream_slot ^= 1;
        s_vbuf = s_streams[s_stream_slot];
    }
    reset_stream();
    if (!apply_display_mode()) {
        fprintf(stderr, "[P4PyriteCTR] could not restore native display target\n");
        citro3d_p4_shutdown();
    }
}

void citro3d_p4_clear(GLbitfield bits, const float rgba[4])
{
    if (!s_inited) return;
    unsigned color = 0;
    for (int k = 0; k < 4; ++k) {
        float c = fminf(1, fmaxf(0, rgba[k]));
        color = (color << 8) | (unsigned)(c * 255.0f + 0.5f);
    }
    C3D_ClearBits flags = 0;
    if (bits & GL_COLOR_BUFFER_BIT) flags |= C3D_CLEAR_COLOR;
    if (bits & GL_DEPTH_BUFFER_BIT) flags |= C3D_CLEAR_DEPTH;
    if (flags)
        queue_target_clear(s_top, flags, color);
}

void citro3d_p4_tex_parameter(GLuint texture, GLenum pname, GLint value)
{
    C3dTexSlot *s = find_tex(texture, 0);
    if (!s) return;
    if (pname == GL_TEXTURE_MIN_FILTER || pname == GL_TEXTURE_MAG_FILTER) {
        GPU_TEXTURE_FILTER_PARAM f = value == GL_NEAREST ? GPU_NEAREST : GPU_LINEAR;
        if (s->filter == f) return;
        s->filter = f;
        C3D_TexSetFilter(&s->tex, s->filter, s->filter);
        if (s_bound_texture == &s->tex) bind_texture(&s->tex);
    }
    if (pname == GL_TEXTURE_WRAP_S || pname == GL_TEXTURE_WRAP_T) {
        GPU_TEXTURE_WRAP_PARAM wrap = value == GL_REPEAT ? GPU_REPEAT :
            value == GL_MIRRORED_REPEAT ? GPU_MIRRORED_REPEAT : GPU_CLAMP_TO_EDGE;
        GPU_TEXTURE_WRAP_PARAM *current = pname == GL_TEXTURE_WRAP_S ? &s->wrap_s : &s->wrap_t;
        if (*current == wrap) return;
        *current = wrap;
        C3D_TexSetWrap(&s->tex, s->wrap_s, s->wrap_t);
        if (s_bound_texture == &s->tex) bind_texture(&s->tex);
    }
}

static void clip_state(GLuint texture, const P4C3dDrawState *state, float *us, float *vs)
{
    C3dTexSlot *tex = find_tex(texture, 0);
    if (tex) set_texture_mips(tex, texture_mips_for_draw(tex, s_field_ready && !title_cpu_transform, tex->tex.param));
    apply_texture(tex);
    *us = tex ? (float)tex->w / tex->pw : 1.0f;
    *vs = tex ? (float)tex->h / tex->ph : 1.0f;
    const P4C3dDrawState effective = draw_state_for_gpu(state);
    apply_draw_state(&effective);
    if (tex) tex->gpu_read_epoch = s_gpu_epoch;
}

static unsigned clip_planes(const float p[4])
{
    const float w = p[3];
    const float horizontal = w * citro3d_p4_clip_horizontal_scale();
    return (p[0] < -horizontal) | ((p[0] > horizontal) << 1) |
           ((p[1] < -w) << 2) | ((p[1] > w) << 3) |
           ((p[2] < -w) << 4) | ((p[2] > w) << 5);
}

static inline int finite_position(const float p[4])
{
    /* ARM's libc classifies one float per call. Check the IEEE-754 exponent
     * directly so all four coordinates can be checked in the inner loop. */
    uint32_t bits[4];
    memcpy(bits, p, sizeof bits);
    const uint32_t exponent = 0x7f800000u;
    return (bits[0] & exponent) != exponent && (bits[1] & exponent) != exponent &&
           (bits[2] & exponent) != exponent && (bits[3] & exponent) != exponent;
}

/* Pack each shared vertex once on the CPU. The indexed stream keeps shared
 * vertices, with triangle expansion available when a batch cannot be indexed. */
#define CLIP_PACK_CAPACITY 8192
static C3dP4Vtx s_clip_pack[CLIP_PACK_CAPACITY];
static uint8_t s_clip_pack_codes[CLIP_PACK_CAPACITY];
static uint16_t s_clip_index_map[CLIP_PACK_CAPACITY];

static int indexed_range_fits(uint32_t vertices, uint32_t first_index, uint32_t indices)
{
    return s_clip_indices && s_field_ready && !s_field_array_fallback && !title_cpu_transform &&
           indices < STREAM_BASE_VERTICES &&
           s_vbuf_pos <= STREAM_INDEX_MAX_VERTEX &&
           vertices <= STREAM_INDEX_MAX_VERTEX - s_vbuf_pos &&
           vertices <= s_stream_capacity - s_vbuf_pos &&
           first_index <= STREAM_INDEX_CAPACITY && indices <= STREAM_INDEX_CAPACITY - first_index;
}

static uint32_t next_index_offset(const StreamState *stream, uint32_t count, int replayable)
{
    if (!replayable && s_command_count) {
        const FrameCommand *last = &s_commands[s_command_count - 1];
        if (last->first + last->count == s_index_pos && can_merge_draw(last, stream, count, 1))
            return s_index_pos;
    }
    /* Each list starts at a 16-byte boundary inside the GPU arena. */
    return (s_index_pos + 7u) & ~7u;
}

static void record_indexed(const StreamState *stream, uint32_t first_index, uint32_t indices,
                           uint32_t vertices)
{
    s_vbuf_pos += vertices;
    s_index_pos = first_index + indices;
    record_triangles(stream, first_index, indices, 1);
    ++s_indexed_draws;
    s_indexed_indices += indices;
    s_indexed_saved += indices - vertices;
}

static int draw_indexed_triangles(uint32_t first, uint32_t span, const uint32_t *indices,
                                  uint32_t count, const StreamState *stream,
                                  float us, float vs, P4PackedTriangles *packed, P4FrameMesh *mesh,
                                  int all_inside)
{
    const uint32_t vertex_start = s_vbuf_pos;
    const uint32_t index_start = next_index_offset(stream, count, mesh != NULL);
    if (!indexed_range_fits(span, index_start, count)) return 0;
    uint32_t vertices = 0, emitted = 0;
    uint16_t *output = s_indexbuf + index_start;
    if (all_inside) {
        /* Use the original relative indices when every vertex passes the
         * clipping checks. This avoids the per-reference remapping work. */
        memcpy(s_vbuf + vertex_start, s_clip_pack, span * sizeof *s_clip_pack);
        for (uint32_t i = 0; i < count; ++i)
            output[i] = (uint16_t)(vertex_start + indices[i] - first);
        vertices = span;
        emitted = count;
    } else {
        memset(s_clip_index_map, 0xff, span * sizeof *s_clip_index_map);
        for (uint32_t i = 0; i < count; i += 3) {
            const uint32_t a = indices[i] - first;
            const uint32_t b = indices[i + 1] - first;
            const uint32_t c = indices[i + 2] - first;
            const unsigned ca = s_clip_pack_codes[a], cb = s_clip_pack_codes[b], cc = s_clip_pack_codes[c];
            if (((ca | cb | cc) & 0x80) || (ca & cb & cc)) continue;
            const uint32_t triangle[] = {a, b, c};
            for (unsigned corner = 0; corner < 3; ++corner) {
                const uint32_t j = triangle[corner];
                uint16_t *slot = &s_clip_index_map[j];
                if (*slot == UINT16_MAX) {
                    *slot = (uint16_t)vertices;
                    s_vbuf[vertex_start + vertices++] = s_clip_pack[j];
                }
                output[emitted++] = (uint16_t)(vertex_start + *slot);
            }
        }
    }
    if (!emitted) return 1;
    const size_t vertex_bytes = vertices * sizeof *s_vbuf;
    const size_t index_bytes = emitted * sizeof *output;
    if (vertex_bytes + index_bytes >= emitted * sizeof *s_vbuf) return 0;

    if (packed) {
        void *copy = malloc(vertex_bytes + index_bytes);
        if (copy) {
            memcpy(copy, s_vbuf + vertex_start, vertex_bytes);
            uint16_t *local = (uint16_t *)((uint8_t *)copy + vertex_bytes);
            for (uint32_t i = 0; i < emitted; ++i)
                local[i] = output[i] - vertex_start;
            *packed = (P4PackedTriangles){
                .vertices = copy, .count = vertices, .u_scale = us, .v_scale = vs,
                .index_count = emitted,
            };
        }
    }
    record_indexed(stream, index_start, emitted, vertices);
    if (mesh) *mesh = (P4FrameMesh){
        .generation = s_stream_generation, .first = index_start, .count = emitted,
        .u_scale = us, .v_scale = vs, .indexed = 1,
    };
    return 1;
}

enum { PACK_GROUP = 384, PACK_GROUPS = (STREAM_BASE_VERTICES + PACK_GROUP - 1) / PACK_GROUP };

typedef struct {
    const uint32_t *indices;
    C3dP4Vtx *output;
    uint32_t first, count, group_size;
    uint16_t *written;
    int all_inside;
} TrianglePackJob;

static void pack_triangle_groups(void *context, uint32_t first_group, uint32_t end_group)
{
    const TrianglePackJob *job = context;
    const uint32_t * __restrict indices = job->indices;
    C3dP4Vtx * __restrict base_out = job->output;
    const uint32_t base_idx = job->first;
    const uint32_t total = job->count;
    const uint32_t group_size = job->group_size;
    uint16_t * __restrict written = job->written;
    const int all_inside = job->all_inside;
    const C3dP4Vtx * __restrict pack = s_clip_pack;
    const uint8_t * __restrict codes = s_clip_pack_codes;
    for (uint32_t group = first_group; group < end_group; ++group) {
        const uint32_t first = group * group_size;
        const uint32_t limit = first + group_size;
        const uint32_t end = limit < total ? limit : total;
        C3dP4Vtx * __restrict out = base_out + first;
        if (all_inside) {
            for (uint32_t i = first; i < end; ++i)
                *out++ = pack[indices[i] - base_idx];
            written[group] = (uint16_t)(end - first);
            continue;
        }
        for (uint32_t i = first; i < end; i += 3) {
            const uint32_t a = indices[i] - base_idx;
            const uint32_t b = indices[i + 1] - base_idx;
            const uint32_t c = indices[i + 2] - base_idx;
            const unsigned ca = codes[a], cb = codes[b], cc = codes[c];
            if (((ca | cb | cc) & 0x80) || (ca & cb & cc)) continue;
            *out++ = pack[a];
            *out++ = pack[b];
            *out++ = pack[c];
        }
        written[group] = (uint16_t)(out - (base_out + first));
    }
}

static int draw_contiguous_triangles(const StreamState *stream, uint32_t first,
                                     const uint32_t *indices, uint32_t count, int all_inside)
{
    if ((!s_field_ready && count < 1152) ||
        count >= STREAM_BASE_VERTICES || count > s_stream_capacity - s_vbuf_pos)
        return 0;
    const uint32_t group_size = count < 1152 ? count : PACK_GROUP;
    const uint32_t start = s_vbuf_pos;
    const uint32_t groups = (count + group_size - 1) / group_size;
    uint16_t written[PACK_GROUPS];
    TrianglePackJob job = {indices, s_vbuf + start, first, count, group_size, written, all_inside};
    int parallel = 0;
    if (groups == 1) pack_triangle_groups(&job, 0, 1);
    else parallel = p4_3ds_parallel_work(groups, 1, count < 3072 ? 1 : 2, pack_triangle_groups, &job);
    uint32_t emitted = 0;
    for (uint32_t group = 0; group < groups; ++group) {
        const uint32_t offset = group * group_size;
        if (emitted != offset && written[group])
            memmove(job.output + emitted, job.output + offset, written[group] * sizeof *job.output);
        emitted += written[group];
    }
    s_vbuf_pos += emitted;
    record_draw(stream, start, emitted);
    if (p4_3ds_geometry_profile.sampling) {
        if (parallel) p4_3ds_geometry_profile.parallel_pack_triangles += count / 3;
        if (all_inside) p4_3ds_geometry_profile.inside_pack_refs += count;
    }
    return 1;
}

static int draw_packed_triangles(const P4ClipVertex *verts, uint32_t base, uint32_t end,
                                 const uint32_t *indices, uint32_t count,
                                 float us, float vs, const StreamState *stream,
                                 int range_validated, P4PackedTriangles *packed, P4FrameMesh *mesh)
{
    if (count < (s_field_ready ? 24u : 96u) || count % 3) return 0;
    uint32_t first = base, last = end - 1;
    if (!range_validated) {
        first = UINT32_MAX;
        last = 0;
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t j = indices[i];
            if (j < base || j >= end) return 0;
            if (j < first) first = j;
            if (j > last) last = j;
        }
    }
    const uint32_t span = last - first + 1;
    const uint32_t max_span = range_validated ? (count * 3u) / 4u : count / 2u;
    if (span > CLIP_PACK_CAPACITY || span > max_span) return 0;

    unsigned outside = 0;
    const P4ClipVertex * __restrict src = verts + (first - base);
    C3dP4Vtx * __restrict dst = s_clip_pack;
    uint8_t * __restrict codes = s_clip_pack_codes;
    for (uint32_t i = 0; i < span; ++i) {
        const P4ClipVertex *v = src + i;
        const float *p = v->pos;
        if (!finite_position(p)) {
            codes[i] = 0x80;
            outside |= 0x80;
            continue;
        }
        const uint8_t code = (uint8_t)clip_planes(p);
        codes[i] = code;
        outside |= code;
        pack_clip_vtx(&dst[i], v, us, vs);
    }

    if ((citro3d_p4_uses_indexed_stream() || (!outside && count >= 96)) &&
        draw_indexed_triangles(first, span, indices, count, stream, us, vs, packed, mesh, !outside))
        return 2;
    if (draw_contiguous_triangles(stream, first, indices, count, !outside)) return 1;

    uint32_t start = s_vbuf_pos;
    for (uint32_t i = 0; i < count; i += 3) {
        const uint32_t a = indices[i] - first;
        const uint32_t b = indices[i+1] - first;
        const uint32_t c = indices[i+2] - first;
        const unsigned ca = s_clip_pack_codes[a], cb = s_clip_pack_codes[b], cc = s_clip_pack_codes[c];
        if (((ca | cb | cc) & 0x80) || (ca & cb & cc)) continue;
        reserve_vertices(stream, &start, 3);
        s_vbuf[s_vbuf_pos++] = s_clip_pack[a];
        s_vbuf[s_vbuf_pos++] = s_clip_pack[b];
        s_vbuf[s_vbuf_pos++] = s_clip_pack[c];
    }
    record_draw(stream, start, s_vbuf_pos - start);
    return 1;
}

static StreamState clip_stream(C3dTexSlot *tex, const P4C3dDrawState *state)
{
    return (StreamState){
        .target = s_on_bottom ? s_bottom : s_top, .texture = tex,
        .texture_param = tex ? tex->tex.param : 0, .state = draw_state_for_gpu(state),
        .projection = PROJECTION_CLIP,
        .stereo_z = s_stereo_z, .stereo_w = s_stereo_w,
    };
}

int citro3d_p4_cpu_lod_enabled(void)
{
    return s_field_ready && s_field_array_fallback && !title_cpu_transform;
}

int citro3d_p4_lod_material(GLuint texture, const P4C3dDrawState *state, int constant_alpha)
{
    const P4C3dDrawState effective = draw_state_for_gpu(state);
    if (!effective.ztest || !effective.zwrite || effective.depthAlways ||
        effective.blend || (!constant_alpha && (effective.alphaFunc || effective.alphaInvert)) ||
        effective.colorMaskDisabled) return 0;
    if (!texture) return 1;
    const C3dTexSlot *slot = find_tex(texture, 0);
    return slot && slot->opaque;
}

uint32_t citro3d_p4_static_generation(void)
{
    const int allow_static = !s_field_array_fallback || s_test_static_only ||
        (s_static_projection_enabled && s_field_first_frame == FIELD_FRAME_COMPLETE);
    return s_static_dvlb && !s_static_unavailable && s_field_ready &&
        allow_static && !title_cpu_transform && !s_indexed_stream ?
        s_static_generation : 0;
}

/* The geometry allocator fences the command queue before reclaiming storage. */
size_t citro3d_p4_reclaim_static_meshes(void)
{
    if (!s_static_vbuf) return 0;
    const size_t freed = s_static_capacity;
    if (s_stream_buffer == s_static_vbuf) s_stream_buffer = NULL;
    linearFree(s_static_vbuf);
    s_static_vbuf = NULL;
    s_static_pos = 0;
    s_static_capacity = STATIC_BYTES;
    s_static_index_begin = STATIC_BYTES;
    s_static_lod_bytes = 0;
    s_static_unavailable = 1;
    if (++s_static_generation == 0) ++s_static_generation;
    return freed;
}

static void pack_static_vertex(C3dP4Vtx *out, const P4ClipVertex *vertex, float us, float vs)
{
    pack_clip_vtx(out, vertex, us, vs);
}

int citro3d_p4_store_static_mesh(P4StaticMesh *mesh, const P4ClipVertex *vertices,
                                 uint32_t first, uint32_t end, const uint32_t *indices,
                                 uint32_t count, const P4MeshStrip *strip, GLuint texture)
{
    const uint32_t generation = citro3d_p4_static_generation();
    const int safe_no_strips = s_field_array_fallback && !s_test_static_only;
    if (safe_no_strips && strip) return 0;
    const uint32_t refs = strip ? strip->count : count;
    if (!generation || refs < 3 || refs >= STREAM_BASE_VERTICES || first >= end)
        return 0;
    const uint32_t span = end - first;
    const uint32_t *list = indices;
    const int try_indexed = s_static_indexed && refs >= 24 &&
        span <= CLIP_PACK_CAPACITY && s_static_pos < STREAM_INDEX_MAX_VERTEX;
    uint32_t unique = 0;
    if (try_indexed) memset(s_clip_index_map, 0xff, span * sizeof *s_clip_index_map);
    for (uint32_t i = 0; i < refs; ++i) {
        const uint32_t index = strip ? strip->indices[i] : list[i];
        if (index < first || index >= end) return 0;
        const uint32_t local = index - first;
        if (!try_indexed || s_clip_index_map[local] == UINT16_MAX) {
            if (!finite_position(vertices[local].pos)) return 0;
            if (try_indexed) s_clip_index_map[local] = (uint16_t)unique++;
        }
    }

    /* Vertices grow up from the base and index lists grow down from the
     * end, so both modes share the existing linear-memory budget. */
    const size_t start = s_static_pos * sizeof *s_static_vbuf;
    const size_t index_bytes = (refs * sizeof(uint16_t) + 15u) & ~15u;
    const size_t available = start < s_static_index_begin ? s_static_index_begin - start : 0u;
    const size_t expanded_bytes = refs * sizeof *s_static_vbuf;
    const size_t compact_bytes = unique * sizeof *s_static_vbuf + index_bytes;
    const int indexed = try_indexed && s_static_pos + unique <= STREAM_INDEX_MAX_VERTEX &&
        compact_bytes <= available &&
        compact_bytes <= expanded_bytes - expanded_bytes / 5;
    if (!indexed && expanded_bytes > available) {
        if (s_static_vbuf) ++s_static_full_misses_frame;
        return 0;
    }
    if (!s_static_vbuf) {
        uint32_t alloc_bytes = STATIC_BYTES;
#ifdef __3DS__
        /* Size pool to 3 MiB / 2 MiB / 1.5 MiB while leaving >= 1.5 MiB linear RAM. */
        const size_t lfree = linearSpaceFree();
        if (lfree >= 3u * 1024u * 1024u + 1536u * 1024u) alloc_bytes = 3u * 1024u * 1024u;
        else if (lfree >= 2u * 1024u * 1024u + 1536u * 1024u) alloc_bytes = 2u * 1024u * 1024u;
        else if (lfree >= 1536u * 1024u + 1024u * 1024u) alloc_bytes = 1536u * 1024u;
        else {
            s_static_unavailable = 1;
            return 0;
        }
#endif
        s_static_vbuf = linearAlloc(alloc_bytes);
        if (!s_static_vbuf) {
            s_static_unavailable = 1;
            return 0;
        }
        if (!gpu_linear_span(s_static_vbuf, alloc_bytes)) {
            linearFree(s_static_vbuf);
            s_static_vbuf = NULL;
            s_static_unavailable = 1;
            return 0;
        }
        s_static_capacity = alloc_bytes;
        s_static_index_begin = alloc_bytes;
        if (!indexed && expanded_bytes > alloc_bytes) return 0;
    }

    C3dTexSlot *tex = find_tex(texture, 0);
    const float us = tex ? (float)tex->w / tex->pw : 1.0f;
    const float vs = tex ? (float)tex->h / tex->ph : 1.0f;
    C3dP4Vtx *out = s_static_vbuf + s_static_pos;
    uint32_t draw_first = s_static_pos;
    if (indexed) {
        for (uint32_t i = 0; i < span; ++i) {
            if (s_clip_index_map[i] != UINT16_MAX)
                pack_static_vertex(&out[s_clip_index_map[i]], &vertices[i], us, vs);
        }
        s_static_index_begin -= index_bytes;
        draw_first = s_static_index_begin / sizeof(uint16_t);
        uint16_t *elements = (uint16_t *)s_static_vbuf + draw_first;
        for (uint32_t i = 0; i < refs; ++i) {
            const uint32_t index = strip ? strip->indices[i] : list[i];
            elements[i] = (uint16_t)(s_static_pos + s_clip_index_map[index - first]);
        }
        GSPGPU_FlushDataCache(elements, refs * sizeof *elements);
    } else {
        for (uint32_t i = 0; i < refs; ++i) {
            const uint32_t index = strip ? strip->indices[i] : list[i];
            pack_static_vertex(&out[i], &vertices[index - first], us, vs);
        }
    }
    const uint32_t stored = indexed ? unique : refs;
    GSPGPU_FlushDataCache(out, stored * sizeof *out);
    *mesh = (P4StaticMesh){
        .generation = generation, .first = draw_first, .count = refs,
        .u_scale = us, .v_scale = vs, .strip = strip != NULL, .indexed = indexed,
    };
    if (s_static_lod_frame != s_frames) {
        s_static_lod_frame = s_frames;
        s_static_lod_refs = 0;
    }
    if (indexed && count >= LOD_MIN_REFS && count <= LOD_MAX_REFS &&
        count <= STATIC_LOD_REFS_PER_FRAME - s_static_lod_refs &&
        index_bytes <= STATIC_LOD_BYTES - s_static_lod_bytes &&
        index_bytes <= available - compact_bytes && (!texture || (tex && tex->opaque))) {
        /* A converted strip can only reuse vertices present in its GPU cache. */
        uint32_t i = 0;
        while (strip && i < count && list[i] >= first && list[i] < end &&
               s_clip_index_map[list[i] - first] != UINT16_MAX) ++i;
        s_static_lod_refs += count;
        const unsigned lod_refs = !strip || i == count ?
            build_mesh_lod(vertices, first, span, list, count, s_static_lod_indices, mesh->lod_error, NULL) : 0;
        if (lod_refs && lod_refs <= refs - refs / 12) {
            const size_t lod_bytes = (lod_refs * sizeof(uint16_t) + 15u) & ~15u;
            s_static_index_begin -= lod_bytes;
            s_static_lod_bytes += lod_bytes;
            mesh->lod_first = s_static_index_begin / sizeof(uint16_t);
            mesh->lod_count = lod_refs;
            uint16_t *elements = (uint16_t *)s_static_vbuf + mesh->lod_first;
            for (unsigned i = 0; i < lod_refs; ++i)
                elements[i] = (uint16_t)(s_static_pos + s_clip_index_map[s_static_lod_indices[i]]);
            GSPGPU_FlushDataCache(elements, lod_refs * sizeof *elements);
        }
    }
    s_static_pos += stored;
    return 1;
}

int citro3d_p4_draw_static_mesh(const P4StaticMesh *mesh, const float d[24][4],
                                GLuint texture, const P4C3dDrawState *state)
{
    if (!mesh->count || mesh->generation != citro3d_p4_static_generation()) return 0;
    if (!draw_has_output(state)) return 1;
    C3dTexSlot *tex = find_tex(texture, 0);
    if (mesh->lod_count && mesh->first == mesh->lod_first &&
        !citro3d_p4_lod_material(texture, state, 0)) return 0;
    const float us = tex ? (float)tex->w / tex->pw : 1.0f;
    const float vs = tex ? (float)tex->h / tex->ph : 1.0f;
    if (us != mesh->u_scale || vs != mesh->v_scale) return 0;

    FrameCommand *cmd = append_command();
    ++s_static_draws_frame;
    *cmd = (FrameCommand){
        .stream = clip_stream(tex, state), .first = mesh->first, .count = mesh->count,
        .strip = mesh->strip, .indexed = mesh->indexed,
    };
    cmd->stream.projection = PROJECTION_STATIC;
    for (unsigned column = 0; column < 4; ++column) {
        cmd->projection[0][column] = d[column][1];
        cmd->projection[1][column] = -d[column][0];
        cmd->projection[2][column] = -0.5f * (d[column][2] + d[column][3]);
        cmd->projection[3][column] = d[column][3];
    }
    memcpy(cmd->fog, d[17], sizeof cmd->fog);
    if (cmd->fog[3] != 0.0f) {
        cmd->fog_end = d[19][1];
        cmd->fog_inverse = 1.0f / fmaxf(d[19][1] - d[19][0], 1.e-3f);
    }
    return 1;
}

int citro3d_p4_redraw_mesh(const P4FrameMesh *mesh, GLuint texture, const P4C3dDrawState *state)
{
    if (!s_inited || !mesh->count || mesh->generation != s_stream_generation ||
        (mesh->indexed && (!s_clip_indices || !s_field_ready || s_field_array_fallback || title_cpu_transform))) return 0;
    if (!draw_has_output(state)) return 1;
    C3dTexSlot *tex = find_tex(texture, 0);
    const float us = tex ? (float)tex->w / tex->pw : 1.0f;
    const float vs = tex ? (float)tex->h / tex->ph : 1.0f;
    if (us != mesh->u_scale || vs != mesh->v_scale) return 0;
    const StreamState stream = clip_stream(tex, state);
    if (mesh->strip) {
        FrameCommand *cmd = append_command();
    ++s_static_draws_frame;
        *cmd = (FrameCommand){.stream = stream, .first = mesh->first, .count = mesh->count, .strip = 1, .indexed = mesh->indexed};
    } else {
        record_triangles(&stream, mesh->first, mesh->count, mesh->indexed);
    }
    s_alpha_vertices_reused += mesh->count;
    return 1;
}

static int clip_strip(const P4ClipVertex *verts, uint32_t first_vertex, uint32_t end,
                      const P4MeshStrip *strip, uint32_t list_count,
                      GLuint texture, const P4C3dDrawState *state, P4FrameMesh *mesh)
{
    if (!s_inited || !strip->indices || strip->count < 3 || strip->count >= STREAM_BASE_VERTICES)
        return 0;
    if (!draw_has_output(state)) return 1;
    /* A strip must stay contiguous. Keep the regular list if using the strip
     * would require a mid-frame wait. */
    if (strip->count > s_stream_capacity - s_vbuf_pos) return 0;
    if (!s_streams[1]) ensure_frame();

    P4GeometryProfile *profile = &p4_3ds_geometry_profile;
    const uint64_t started = profile->sampling ? svcGetSystemTick() : 0;
    C3dTexSlot *tex = find_tex(texture, 0);
    const StreamState stream = clip_stream(tex, state);
    const float us = tex ? (float)tex->w / tex->pw : 1.0f;
    const float vs = tex ? (float)tex->h / tex->ph : 1.0f;
    const uint32_t first = s_vbuf_pos;
    /* Animated strips have a stable topology but new positions every frame.
     * Pack each vertex once when the material span is dense. The sparse
     * transform path can leave holes, so never read that span directly. */
    const uint32_t span = end - first_vertex;
    const uint32_t index_start = next_index_offset(&stream, strip->count, 1);
    const int indexed = span && span <= list_count / 2 && strip->count >= 64 &&
        span <= strip->count - strip->count / 5 &&
        indexed_range_fits(span, index_start, strip->count);
    unsigned outside = 0x3f;
    if (indexed) {
        uint16_t *indices = s_indexbuf + index_start;
        for (uint32_t i = 0; i < strip->count; ++i) {
            uint32_t local = strip->indices[i] - first_vertex;
            if (local >= span) return 0;
            indices[i] = (uint16_t)(first + local);
        }
    }
    const uint32_t vertices = indexed ? span : strip->count;
    for (uint32_t i = 0; i < vertices; ++i) {
        uint32_t local = indexed ? i : strip->indices[i] - first_vertex;
        if (local >= span) return 0;
        const P4ClipVertex *v = verts + local;
        if (!finite_position(v->pos)) return 0;
        /* Once there is no common rejecting plane, subsequent vertices
         * cannot make the strip invisible. PICA clips partial triangles. */
        if (outside) outside &= clip_planes(v->pos);
        pack_clip_vtx(s_vbuf + first + i, v, us, vs);
    }
    if (!outside) {
        uint32_t start = indexed ? index_start : first;
        FrameCommand *cmd = append_command();
    ++s_static_draws_frame;
        *cmd = (FrameCommand){.stream = stream, .first = start, .count = strip->count,
                              .strip = 1, .indexed = indexed};
        s_vbuf_pos += vertices;
        if (indexed) {
            s_index_pos = index_start + strip->count;
            ++s_indexed_draws;
            s_indexed_indices += strip->count;
            s_indexed_saved += strip->count - vertices;
        }
        if (mesh) *mesh = (P4FrameMesh){
            .generation = s_stream_generation, .first = start, .count = strip->count,
            .u_scale = us, .v_scale = vs, .strip = 1, .indexed = indexed,
        };
        ++s_strip_draws;
        s_strip_vertices_saved += list_count - strip->count;
    }
    if (profile->sampling) profile->pack_ticks += svcGetSystemTick() - started;
    return 1;
}

int citro3d_p4_draw_cached(const P4PackedTriangles *packed, GLuint texture,
                          const P4C3dDrawState *state, P4FrameMesh *mesh)
{
    if (mesh) mesh->count = 0;
    if (!s_inited || !packed->vertices) return 0;
    C3dTexSlot *tex = find_tex(texture, 0);
    const float us = tex ? (float)tex->w / tex->pw : 1.0f;
    const float vs = tex ? (float)tex->h / tex->ph : 1.0f;
    if (packed->u_scale != us || packed->v_scale != vs) return 0;
    if (!draw_has_output(state)) return 1;

    if (!s_streams[1]) ensure_frame();
    const StreamState stream = clip_stream(tex, state);
    if (packed->index_count) {
        const uint32_t first_index = next_index_offset(&stream, packed->index_count, mesh != NULL);
        if (!indexed_range_fits(packed->count, first_index, packed->index_count)) return 0;
        const size_t bytes = packed->count * sizeof *s_vbuf;
        memcpy(s_vbuf + s_vbuf_pos, packed->vertices, bytes);
        const uint16_t *local = (const uint16_t *)((const uint8_t *)packed->vertices + bytes);
        for (uint32_t i = 0; i < packed->index_count; ++i)
            s_indexbuf[first_index + i] = (uint16_t)(local[i] + s_vbuf_pos);
        record_indexed(&stream, first_index, packed->index_count, packed->count);
        if (mesh) *mesh = (P4FrameMesh){
            .generation = s_stream_generation, .first = first_index, .count = packed->index_count,
            .u_scale = us, .v_scale = vs, .indexed = 1,
        };
        ++s_packed_reused;
        return 1;
    }
    uint32_t start = s_vbuf_pos;
    reserve_vertices(&stream, &start, packed->count);
    /* Keep cached storage on the CPU heap. Eviction is independent of GPU
     * lifetime, and the draw uses the same vertex binding as dynamic meshes. */
    memcpy(s_vbuf + start, packed->vertices, packed->count * sizeof *s_vbuf);
    s_vbuf_pos += packed->count;
    record_draw(&stream, start, packed->count);
    if (mesh) *mesh = (P4FrameMesh){s_stream_generation, start, packed->count, us, vs, 0, 0};
    ++s_packed_reused;
    return 1;
}

static void clip_draw(GLenum mode, const P4ClipVertex *verts, uint32_t base, uint32_t end,
                      const void *indices, GLenum indexType, uint32_t count,
                      GLuint texture, const P4C3dDrawState *state, P4PackedTriangles *packed,
                      int range_validated, P4FrameMesh *mesh)
{
    if (!s_inited || !verts || base >= end || count < 2 || !draw_has_output(state)) return;
    if (mode != GL_TRIANGLES && mode != GL_TRIANGLE_STRIP && mode != GL_TRIANGLE_FAN &&
        mode != GL_LINES && mode != GL_LINE_STRIP) return;
    if (indices && indexType != GL_UNSIGNED_SHORT && indexType != GL_UNSIGNED_INT) return;
    P4GeometryProfile *profile = &p4_3ds_geometry_profile;
    const uint64_t started = profile->sampling ? svcGetSystemTick() : 0;
    const uint64_t gpu_before = s_wait_ticks + s_barrier_ticks + s_submit_ticks;
    if (!s_streams[1]) ensure_frame();
    C3dTexSlot *tex = find_tex(texture, 0);
    StreamState stream = clip_stream(tex, state);
    if (mode == GL_LINES || mode == GL_LINE_STRIP) stream.state.cull = P4_3DS_CULL_NONE;
    const float us = tex ? (float)tex->w / tex->pw : 1.0f;
    const float vs = tex ? (float)tex->h / tex->ph : 1.0f;
    const uint32_t initial = s_vbuf_pos;
    const uint32_t generation = s_stream_generation;
    if (packed && (count >= STREAM_BASE_VERTICES || count > s_stream_capacity - initial))
        packed = NULL;
    if (mode == GL_TRIANGLES && indices && indexType == GL_UNSIGNED_INT) {
        const int handled = draw_packed_triangles(verts, base, end, indices, count, us, vs,
                                                  &stream, range_validated, packed, mesh);
        if (handled) {
            if (handled == 2) {
                packed = NULL; /* The indexed path wrote its own cache entry. */
                mesh = NULL;
            }
            goto cache_result;
        }
    }

    uint32_t start = s_vbuf_pos;
    /* PICA has no line primitive. Triangles keep perspective W for near-plane
     * clipping and texture interpolation; small UI lines are expanded in screen space. */
    uint32_t step = mode == GL_TRIANGLES ? 3 : mode == GL_LINES ? 2 : 1;
    uint32_t corners = mode == GL_LINES || mode == GL_LINE_STRIP ? 2 : 3;
    uint32_t first = mode == GL_TRIANGLE_FAN ? 1 : 0;
    for (uint32_t i = first; i + (mode == GL_TRIANGLE_FAN ? 1 : corners - 1) < count; i += step) {
        uint32_t at[3] = { i, i+1, i+2 };
        if (mode == GL_TRIANGLE_FAN) { at[0] = 0; at[1] = i; at[2] = i+1; }
        const P4ClipVertex *v[3];
        int valid = 1;
        for (uint32_t k = 0; k < corners; ++k) {
            uint32_t j = indices ? (indexType == GL_UNSIGNED_INT ?
                ((const uint32_t *)indices)[at[k]] : ((const uint16_t *)indices)[at[k]]) : at[k];
            if (j < base || j >= end) { valid = 0; break; }
            v[k] = verts + (j - base);
            if (!finite_position(v[k]->pos)) { valid = 0; break; }
        }
        if (!valid) continue;
        if (corners == 3 &&
            (clip_planes(v[0]->pos) & clip_planes(v[1]->pos) & clip_planes(v[2]->pos)))
            continue;
        unsigned needed = corners == 2 ? 6 : 3;
        reserve_vertices(&stream, &start, needed);
        if (corners == 2) {
            if (v[0]->pos[3] <= 0 || v[1]->pos[3] <= 0) continue;
            float dx = v[1]->pos[0]/v[1]->pos[3] - v[0]->pos[0]/v[0]->pos[3];
            float dy = v[1]->pos[1]/v[1]->pos[3] - v[0]->pos[1]/v[0]->pos[3];
            float len = sqrtf(dx*dx + dy*dy);
            if (len < 1e-10f) continue;
            static const unsigned endpoints[6] = {0,0,1,1,0,1};
            static const float sides[6] = {-1,1,-1,-1,1,1};
            for (unsigned k = 0; k < 6; ++k) {
                const P4ClipVertex *p = v[endpoints[k]];
                C3dP4Vtx *o = s_vbuf + s_vbuf_pos++;
                pack_clip_vtx(o, p, us, vs);
                o->x += sides[k]*(-dy/len)/400.0f * o->w;
                o->y += sides[k]*( dx/len)/240.0f * o->w;
            }
        } else {
            for (unsigned k = 0; k < 3; ++k) {
                C3dP4Vtx *o = s_vbuf + s_vbuf_pos++;
                pack_clip_vtx(o, v[k], us, vs);
            }
        }
    }
    record_draw(&stream, start, s_vbuf_pos - start);

cache_result:
    if (mesh && generation == s_stream_generation && s_vbuf_pos > initial &&
        s_vbuf_pos - initial < STREAM_BASE_VERTICES)
        *mesh = (P4FrameMesh){generation, initial, s_vbuf_pos - initial, us, vs, 0, 0};
    if (packed && s_vbuf_pos > initial) {
        const uint32_t emitted = s_vbuf_pos - initial;
        const size_t bytes = emitted * sizeof *s_vbuf;
        void *copy = malloc(bytes);
        if (copy) {
            memcpy(copy, s_vbuf + initial, bytes);
            *packed = (P4PackedTriangles){
                .vertices = copy, .count = emitted, .u_scale = us, .v_scale = vs,
            };
        }
    }
    if (profile->sampling) {
        const uint64_t elapsed = svcGetSystemTick() - started;
        const uint64_t gpu = s_wait_ticks + s_barrier_ticks + s_submit_ticks - gpu_before;
        if (elapsed > gpu) profile->pack_ticks += elapsed - gpu;
    }
}

void citro3d_p4_clip_draw(GLenum mode, const P4ClipVertex *verts, uint32_t numVerts,
                        const void *indices, GLenum indexType, uint32_t count,
                        GLuint texture, const P4C3dDrawState *state)
{
    clip_draw(mode, verts, 0, numVerts, indices, indexType, count, texture, state, NULL, 0, NULL);
}

void citro3d_p4_clip_mesh(GLenum mode, const P4ClipVertex *verts, uint32_t first, uint32_t end,
                         const uint32_t *indices, uint32_t count, GLuint texture,
                         const P4C3dDrawState *state, const P4MeshStrip *strip,
                         P4PackedTriangles *packed, P4FrameMesh *mesh)
{
    if (mesh) mesh->count = 0;
    if (strip && !s_field_array_fallback && !citro3d_p4_uses_indexed_stream() &&
        clip_strip(verts, first, end, strip, count, texture, state, mesh)) return;
    clip_draw(mode, verts, first, end, indices, GL_UNSIGNED_INT, count, texture, state, packed, 1, mesh);
}

/* Cached linear mesh/index buffers remain indexed and object-space on the CPU.
 * Transform, lighting, material UVs and vertex fog execute on PICA instead. */
int p4_3ds_title_cpu_transform(int enabled)
{
    const int previous = title_cpu_transform;
    title_cpu_transform = enabled;
    return previous;
}

/* Both PICA buffer offsets are limited to 28 bits. Citro3D defaults to
 * a 0x18000000 base and checks only for addresses below it. A New 3DS
 * allocation at or above 0x28000000 can lose its upper offset bits. */
static int indexed_buffer_info(C3D_BufInfo *info, const void *vertices,
                               const uint16_t *indices)
{
    const u32 vertex_phys = osConvertVirtToPhys(vertices);
    const u32 index_phys = osConvertVirtToPhys(indices);
    const u32 base = (vertex_phys < index_phys ? vertex_phys : index_phys) & ~15u;

    if (!vertex_phys || !index_phys || (vertex_phys & 3u) || (index_phys & 1u) ||
        vertex_phys - base > 0x0fffffffu || index_phys - base > 0x0fffffffu)
        return 0;

    static int reported_high_address;
    if (!reported_high_address &&
        (vertex_phys >= 0x28000000u || index_phys >= 0x28000000u)) {
        reported_high_address = 1;
        fprintf(stderr, "[P4PyriteCTR] rebased indexed buffers: vertices=%08lx indices=%08lx base=%08lx\n",
                (unsigned long)vertex_phys, (unsigned long)index_phys, (unsigned long)base);
    }
    BufInfo_Init(info);
    info->base_paddr = base;
    return BufInfo_Add(info, vertices, 44, 5, 0x43210) >= 0;
}

int citro3d_p4_native_mesh_enabled(void)
{
    static int enabled = -1;
    if (enabled < 0) {
        const char *v = getenv("P4PC_3DS_GPU_MESH");
        /* Use the hardware-tested array renderer by default in the field
         * as well as at the title. Native meshes remain an explicit opt-in. */
        enabled = v && v[0] == '1';
    }
    return enabled && !s_field_array_fallback && !s_indexed_stream;
}

int citro3d_p4_uses_indexed_stream(void)
{
    return s_indexed_stream && s_field_ready && !s_field_array_fallback && !title_cpu_transform;
}

int citro3d_p4_array_fallback(void)
{
    return s_field_array_fallback;
}

int citro3d_p4_atomic_draw(const void *vertices, const uint16_t *indices, uint32_t count,
                           const float d[24][4], GLuint texture)
{
    /* Keep the title's animated meshes on the shared transform path. Its
     * first mesh draw is where hardware stops completing the GPU queue. */
    if (!s_inited || s_right || !citro3d_p4_native_mesh_enabled() || title_cpu_transform ||
        !vertices || !indices || count < 3)
        return 0;
    C3D_BufInfo buffers;
    if (!indexed_buffer_info(&buffers, vertices, indices))
        return 0;
    submit_commands();
    ensure_frame();
    select_target(s_on_bottom ? s_bottom : s_top);
    P4C3dDrawState state = p4_3ds_draw_state;
    state.alphaFunc = (int)d[15][3]; state.alphaRef = d[18][3];
    state.alphaInvert = d[19][2] != 0;
    float us, vs;
    clip_state(texture, &state, &us, &vs);
    if (!s_atomic_bound) {
        C3D_BindProgram(&s_atomic_prog);
        C3D_AttrInfo *attr = C3D_GetAttrInfo();
        AttrInfo_Init(attr);
        AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);
        AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 3);
        AttrInfo_AddLoader(attr, 2, GPU_FLOAT, 2);
        AttrInfo_AddLoader(attr, 3, GPU_UNSIGNED_BYTE, 4);
        AttrInfo_AddLoader(attr, 4, GPU_FLOAT, 2);
        s_atomic_bound = 1;
    }
    C3D_SetBufInfo(&buffers);
    C3D_FVec *uniform = C3D_FVUnifWritePtr(GPU_VERTEX_SHADER, s_atomic_data, 24);
    for (int i = 0; i < 24; ++i) {
        uniform[i].x = d[i][0]; uniform[i].y = d[i][1];
        uniform[i].z = d[i][2]; uniform[i].w = d[i][3];
    }
    C3D_FVUnifSet(GPU_VERTEX_SHADER, s_atomic_uv, us, vs,
                  1.0f/fmaxf(d[19][1]-d[19][0], 1e-3f), 0);
    const int flags[] = { d[10][3] != 0, d[19][3] != 0, d[10][0] > 1,
                          d[23][0] != 0, d[17][3] != 0 };
    for (int i = 0; i < 5; ++i) C3D_BoolUnifSet(GPU_VERTEX_SHADER, s_atomic_flags[i], flags[i]);
    C3D_DrawElements(GPU_TRIANGLES, (int)count, C3D_UNSIGNED_SHORT, indices);
    s_atomic_indices += count;
    s_draws_this_frame++;
    s_atomic_draws++;
    return 1;
}
