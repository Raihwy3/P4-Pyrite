/* CPU side of the PICA mesh path. The shared renderer already skins vertices;
 * retain its buffers and packed material data instead of emulating GLSL. */
#include <3ds.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "citro3d_p4.h"

typedef struct {
    uint8_t *data;
    size_t size;
    uint16_t *indices;
    uint32_t maxIndex;
    int linear, dynamic;
    uint32_t drawn_gen, revision;
} Buffer;
typedef struct Retired { void *data; struct Retired *next; } Retired;
static Retired *s_retired;
static size_t s_retired_bytes;
static uint32_t s_frame_gen = 1;
void p4_3ds_geometry_fence(void)
{
    while (s_retired) {
        Retired *r = s_retired; s_retired = r->next;
        linearFree(r->data); free(r);
    }
    s_retired_bytes = 0;
    s_frame_gen++;
}
static void retire(void *data, size_t size)
{
    if (!data) return;
    if (s_retired_bytes + size > 4*1024*1024) citro3d_p4_wait_gpu();
    Retired *r = malloc(sizeof *r);
    if (!r) { citro3d_p4_wait_gpu(); linearFree(data); return; }
    *r = (Retired){data, s_retired}; s_retired = r; s_retired_bytes += size;
}
static void release_buffer(Buffer *b)
{
    if (b->linear) retire(b->data, b->size); else free(b->data);
    retire(b->indices, b->size/2);
    *b = (Buffer){0};
}
static Buffer *s_buffers;
static size_t s_capacity;
static uint32_t s_buffer_revision;
static GLuint s_array, s_elements;
static P4ClipVertex *s_clip;
static size_t s_clip_capacity;
static uint32_t *s_selected;
static uint32_t s_selected_capacity;
unsigned p4_3ds_sparse_saved;
P4GeometryProfile p4_3ds_geometry_profile = {.sampling = 1};

/* Keep prepared static materials across frames, within a fixed RAM budget. */
enum {
    CLIP_CACHE_COUNT = 256,
    CLIP_CACHE_WAYS = 8,
    CLIP_CACHE_BYTES = 2 * 1024 * 1024,
    UNFOGGED_CACHE_BYTES = 512 * 1024,
    PACKED_CACHE_BYTES = 32768 * sizeof(P4ClipVertex)
};
typedef struct {
    float lo[3], hi[3], magnitude[3];
    int valid;
} MaterialBounds;

typedef struct {
    P4ClipVertex *vertices;
    float (*unfogged)[3];
    P4PackedTriangles packed;
    P4FrameMesh frame_mesh;
    size_t capacity, unfogged_capacity;
    GLuint vertex_buffer, index_buffer;
    uint32_t vertex_revision, index_revision;
    size_t index_offset;
    uint32_t count, first, end, used;
    MaterialBounds bounds;
    float uniforms[24][4];
    int valid;
} ClipCache;
static ClipCache clip_cache[CLIP_CACHE_COUNT];
static size_t clip_cache_bytes;
static size_t unfogged_cache_bytes;
static size_t packed_cache_bytes;
static uint32_t clip_cache_clock;
unsigned p4_3ds_mesh_reused;

enum {
    STATIC_MATERIALS = 256, STATIC_PROBES = 8,
    STATIC_CLUSTER_REFS = 192, STATIC_CLUSTER_LIMIT = 512,
};
typedef struct {
    GLuint vbo, ibo;
    uint32_t vertex_revision, index_revision;
    size_t offset;
    uint32_t count;
    P4StaticMesh mesh;
    MaterialBounds bounds;
    uint16_t first_cluster, clusters;
    float uniforms[24][4];
} StaticMaterial;
static StaticMaterial static_materials[STATIC_MATERIALS];
static MaterialBounds static_clusters[STATIC_CLUSTER_LIMIT];
static uint32_t static_cluster_generation;
static unsigned static_cluster_count;

size_t p4_3ds_geometry_reclaim(size_t bytes, GLuint protected_buffer)
{
    /* No GPU allocation can be released while a queued draw still reads it. */
    citro3d_p4_wait_gpu();
    size_t reclaimed = citro3d_p4_reclaim_static_meshes();
    while (reclaimed < bytes) {
        Buffer *oldest = NULL;
        for (size_t i = 1; i < s_capacity; ++i) {
            Buffer *candidate = &s_buffers[i];
            if (i == protected_buffer || !candidate->linear || !candidate->data) continue;
            if (!oldest || candidate->drawn_gen < oldest->drawn_gen) oldest = candidate;
        }
        if (!oldest) break;
        uint8_t *copy = malloc(oldest->size);
        if (!copy) break;
        memcpy(copy, oldest->data, oldest->size);
        linearFree(oldest->data);
        oldest->data = copy;
        oldest->linear = 0;
        reclaimed += oldest->size;
    }
    if (reclaimed) fprintf(stderr, "[P4PyriteCTR] reclaimed %zu KiB GPU mesh cache into CPU storage\n", reclaimed / 1024);
    return reclaimed;
}
P4C3dDrawState p4_3ds_draw_state = { .zwrite = 1, .src = GL_SRC_ALPHA,
                                      .dst = GL_ONE_MINUS_SRC_ALPHA };

void p4_3ds_bind_buffer(GLenum target, GLuint id)
{
    if (target == GL_ARRAY_BUFFER) s_array = id;
    if (target == GL_ELEMENT_ARRAY_BUFFER) s_elements = id;
}

static size_t packed_bytes(const P4PackedTriangles *packed)
{
    return packed->count * sizeof(P4ClipVertex) + packed->index_count * sizeof(uint16_t);
}

static void discard_packed(ClipCache *entry)
{
    packed_cache_bytes -= packed_bytes(&entry->packed);
    free(entry->packed.vertices);
    entry->packed = (P4PackedTriangles){0};
}

static void discard_unfogged(ClipCache *entry)
{
    unfogged_cache_bytes -= entry->unfogged_capacity * sizeof *entry->unfogged;
    free(entry->unfogged);
    entry->unfogged = NULL;
    entry->unfogged_capacity = 0;
}

static void revise_buffer(Buffer *buffer)
{
    if (++s_buffer_revision == 0) {
        s_buffer_revision = 1;
        for (unsigned i = 0; i < STATIC_MATERIALS; ++i) static_materials[i].mesh.count = 0;
        for (unsigned i = 0; i < CLIP_CACHE_COUNT; ++i) clip_cache[i].valid = 0;
    }
    buffer->revision = s_buffer_revision;
}

void p4_3ds_buffer_data(GLenum target, GLsizeiptr size, const void *data, GLenum usage)
{
    GLuint id = target == GL_ARRAY_BUFFER ? s_array : s_elements;
    if (!id || size < 0 || id > 1048576u) return;
    if (id >= s_capacity) {
        size_t cap = (size_t)id + 256;
        Buffer *grown = realloc(s_buffers, cap * sizeof *grown);
        if (!grown) return;
        memset(grown + s_capacity, 0, (cap - s_capacity) * sizeof *grown);
        s_buffers = grown; s_capacity = cap;
    }
    Buffer *b = s_buffers + id;
    const int vertex = target == GL_ARRAY_BUFFER;
    const int native = citro3d_p4_native_mesh_enabled();
    int linear = vertex && native;
    const int reusable = vertex && usage == GL_DYNAMIC_DRAW && b->data &&
        (!native || b->linear) && size > 0 && (size_t)size == b->size;
    if (reusable && b->drawn_gen != s_frame_gen) {
        b->dynamic = 1;
        revise_buffer(b);
        if (data) memcpy(b->data, data, (size_t)size);
        else memset(b->data, 0, (size_t)size);
        if (native) GSPGPU_FlushDataCache(b->data, (u32)size);
        return;
    }
    if ((size_t)size == b->size &&
        (!size || (data && !memcmp(b->data, data, (size_t)size)))) {
        b->dynamic = usage == GL_DYNAMIC_DRAW;
        return;
    }
    uint8_t *grown = size ? (linear ? linearAlloc((size_t)size) : malloc((size_t)size)) : NULL;
    if (size && !grown && linear) {
        citro3d_p4_wait_gpu();
        if (reusable) {
            /* The fence released all GPU readers of this buffer. Reuse it
             * before evicting an unrelated mesh to get a new allocation. */
            revise_buffer(b);
            b->dynamic = 1;
            if (data) memcpy(b->data, data, (size_t)size);
            else memset(b->data, 0, (size_t)size);
            GSPGPU_FlushDataCache(b->data, (u32)size);
            return;
        }
        grown = linearAlloc((size_t)size);
    }
    if (size && !grown && linear && p4_3ds_geometry_reclaim((size_t)size, id))
        grown = linearAlloc((size_t)size);
    if (size && !grown && linear) {
        static int warned;
        if (!warned++) fprintf(stderr, "[P4PyriteCTR] linear mesh cache full; using CPU fallback\n");
        linear = 0; grown = malloc((size_t)size);
    }
    if (size && !grown && vertex && !native) {
        grown = linearAlloc((size_t)size);
        linear = grown != NULL;
    }
    if (size && !grown) return;
    if (size) {
        if (data) memcpy(grown, data, (size_t)size);
        else memset(grown, 0, (size_t)size);
    }
    release_buffer(b);
    revise_buffer(b);
    b->data = grown; b->size = (size_t)size; b->linear = linear;
    b->dynamic = usage == GL_DYNAMIC_DRAW;
    if (linear && native && size) GSPGPU_FlushDataCache(grown, (u32)size);
    if (!vertex && native && size && size % 4 == 0) {
        const uint32_t *src = (const uint32_t *)grown;
        for (size_t i = 0; i < (size_t)size/4; ++i)
            if (src[i] > b->maxIndex) b->maxIndex = src[i];
        if (b->maxIndex <= UINT16_MAX) {
            b->indices = linearAlloc((size_t)size/2);
            if (b->indices) {
                for (size_t i = 0; i < (size_t)size/4; ++i) b->indices[i] = (uint16_t)src[i];
                GSPGPU_FlushDataCache(b->indices, (u32)size/2);
            }
        }
    }
}

void *p4_3ds_vbo_map_inplace(GLuint id, size_t size)
{
    if (!id || id >= s_capacity || size == 0) return NULL;
    Buffer *b = s_buffers + id;
    if (!b->data || b->size != size || b->drawn_gen == s_frame_gen) return NULL;
    revise_buffer(b);
    b->dynamic = 1;
    return b->data;
}

void p4_3ds_vbo_flush_inplace(GLuint id, size_t size)
{
    if (!id || id >= s_capacity || size == 0) return;
    Buffer *b = s_buffers + id;
    if (citro3d_p4_native_mesh_enabled() && b->linear && b->data && b->size >= size) {
        GSPGPU_FlushDataCache(b->data, (u32)size);
    }
}

void p4_3ds_delete_buffers(GLsizei count, const GLuint *ids)
{
    if (!ids) return;
    for (GLsizei i = 0; i < count; ++i) {
        if (ids[i] < s_capacity) release_buffer(s_buffers + ids[i]);
        if (s_array == ids[i]) s_array = 0;
        if (s_elements == ids[i]) s_elements = 0;
    }
}

static void stop_transform_worker(void);

void p4_3ds_geometry_shutdown(void)
{
    stop_transform_worker();
    for (unsigned i = 0; i < CLIP_CACHE_COUNT; ++i) {
        discard_packed(&clip_cache[i]);
        discard_unfogged(&clip_cache[i]);
        free(clip_cache[i].vertices);
    }
    memset(clip_cache, 0, sizeof clip_cache);
    memset(static_materials, 0, sizeof static_materials);
    static_cluster_generation = 0;
    static_cluster_count = 0;
    clip_cache_bytes = 0;
    clip_cache_clock = 0;
    for (size_t i = 0; i < s_capacity; i++) release_buffer(s_buffers + i);
    p4_3ds_geometry_fence();
    free(s_buffers); s_buffers = NULL; s_capacity = 0;
    free(s_clip); s_clip = NULL; s_clip_capacity = 0;
    free(s_selected); s_selected = NULL; s_selected_capacity = 0;
    s_array = s_elements = 0;
}

static P4ClipVertex *scratch(size_t count)
{
    if (count > s_clip_capacity) {
        P4ClipVertex *grown = realloc(s_clip, count * sizeof *grown);
        if (!grown) return NULL;
        s_clip = grown; s_clip_capacity = count;
    }
    return s_clip;
}

static inline float saturate(float x)
{
    /* A NaN takes the lower bound, as it does with fmaxf(0, x). */
    if (!(x >= 0.0f)) return 0.0f;
    return x > 1.0f ? 1.0f : x;
}

/* Layout is P4AtomicVertex in p4gl_atomic.c, including the second UV set. */
typedef struct {
    float pos[3], nrm[3], uv[2];
    uint8_t rgba[4];
    float uv2[2];
} AtomicVertex;
_Static_assert(sizeof(AtomicVertex) == 44, "shared atomic vertex ABI");

static inline void project_vertex(P4ClipVertex *c, const AtomicVertex *v, const float d[24][4])
{
    for (int k = 0; k < 4; ++k)
        c->pos[k] = d[0][k]*v->pos[0] + d[1][k]*v->pos[1] + d[2][k]*v->pos[2] + d[3][k];
}

static inline void fog_vertex(P4ClipVertex *c, const float rgb[3], const float d[24][4],
                              float fogInv)
{
    const float opacity = saturate((d[19][1] - c->pos[3]) * fogInv);
    for (int k = 0; k < 3; ++k)
        c->col[k] = d[17][k] + (rgb[k] - d[17][k]) * opacity;
}

static void reproject_material(const AtomicVertex *verts, P4ClipVertex *out,
                               const float d[24][4], const uint32_t *selected,
                               uint32_t base, uint32_t first, uint32_t end,
                               const float (*unfogged)[3])
{
    const float fogInv = unfogged ? 1.0f / fmaxf(d[19][1] - d[19][0], 1e-3f) : 0.0f;
    for (uint32_t at = first; at < end; ++at) {
        const uint32_t i = selected ? selected[at] : at;
        const uint32_t local = i - base;
        P4ClipVertex *c = out + local;
        project_vertex(c, verts + i, d);
        if (unfogged) fog_vertex(c, unfogged[local], d, fogInv);
    }
}

static void transform_material(const AtomicVertex *verts, P4ClipVertex *out,
                               const float d[24][4], const uint32_t *selected,
                               uint32_t base, uint32_t first, uint32_t end,
                               float (*unfogged)[3])
{
    const int lit = d[10][3] != 0.0f;
    const int textured = d[11][3] != 0.0f;
    const int useUv2 = d[19][3] != 0.0f;
    const int useModelUv = d[10][0] > 1.0f;
    const int envMap = d[23][0] != 0.0f;
    const int fog = d[17][3] != 0.0f;
    const float fogInv = fog ? 1.0f / fmaxf(d[19][1]-d[19][0], 1e-3f) : 0.0f;
    float tint[4];
    for (int k = 0; k < 4; ++k)
        tint[k] = d[16][k] * (1.0f/255.0f);

    for (uint32_t at = first; at < end; ++at) {
        const uint32_t i = selected ? selected[at] : at;
        const AtomicVertex *v = verts + i;
        P4ClipVertex *c = out + (i - base);
        project_vertex(c, v, d);

        if (envMap) {
            for (int k = 0; k < 3; ++k) c->col[k] = d[23][1];
            c->col[3] = 1;
        } else if (lit) {
            float normal[3];
            for (int k = 0; k < 3; ++k)
                normal[k] = d[7][k]*v->nrm[0] + d[8][k]*v->nrm[1] + d[9][k]*v->nrm[2];
            const float length = sqrtf(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
            if (length > 1e-12f) {
                const float inverseLength = 1.0f / length;
                for (int k = 0; k < 3; ++k) normal[k] *= inverseLength;
            }
            float light[2] = {0, 0};
            for (int l = 0; l < 2; ++l)
                for (int k = 0; k < 3; ++k) light[l] -= normal[k] * d[12+l][k];
            const float firstLight = light[0] > 0.0f ? light[0] : 0.0f;
            const float secondLight = light[1] > 0.0f ? light[1] : 0.0f;
            for (int k = 0; k < 3; ++k) {
                const float color = v->rgba[k] * (1.0f/255.0f);
                c->col[k] = saturate(color + d[11][k] + d[14][k]*firstLight +
                                     d[15][k]*secondLight) * d[16][k];
            }
            c->col[3] = v->rgba[3] * tint[3];
        } else {
            for (int k = 0; k < 4; ++k) c->col[k] = v->rgba[k] * tint[k];
        }

        if (!textured) {
            c->uv[0] = c->uv[1] = 0.0f;
        } else if (envMap) {
            const float nx = d[4][0]*v->nrm[0] + d[5][0]*v->nrm[1] + d[6][0]*v->nrm[2];
            const float ny = d[4][1]*v->nrm[0] + d[5][1]*v->nrm[1] + d[6][1]*v->nrm[2];
            c->uv[0] = 0.5f + 0.5f*nx;
            c->uv[1] = 0.5f - 0.5f*ny;
        } else if (useModelUv) {
            c->uv[0] = v->uv[0]*d[10][0] + d[10][1];
            c->uv[1] = v->uv[1]*d[10][0] + d[10][2];
        } else {
            const float *uv = useUv2 ? v->uv2 : v->uv;
            for (int k = 0; k < 2; ++k)
                c->uv[k] = d[20][k]*uv[0] + d[21][k]*uv[1] + d[22][k];
        }
        if (fog) {
            if (unfogged) memcpy(unfogged[i - base], c->col, sizeof *unfogged);
            fog_vertex(c, c->col, d, fogInv);
        }
    }
}

typedef struct {
    Thread thread;
    LightEvent ready, done;
    atomic_int state;
    int core;
} TransformWorker;

enum { WORKER_IDLE, WORKER_PENDING, WORKER_RUNNING };

static struct {
    TransformWorker workers[2];
    unsigned count;
    int tried;
    int raised_limit;
    u32 old_limit;
    atomic_int quit;
    atomic_uint next;
    P4WorkSlice run;
    void *context;
    uint32_t grain, end;
} transform_pool;

static void drain_transform_jobs(void)
{
    for (;;) {
        const uint32_t first = atomic_fetch_add_explicit(&transform_pool.next, transform_pool.grain,
                                                        memory_order_relaxed);
        if (first >= transform_pool.end) return;
        uint32_t end = first + transform_pool.grain;
        if (end > transform_pool.end) end = transform_pool.end;
        transform_pool.run(transform_pool.context, first, end);
    }
}

static void transform_worker_main(void *arg)
{
    TransformWorker *worker = arg;
    for (;;) {
        LightEvent_Wait(&worker->ready);
        if (atomic_load(&transform_pool.quit)) return;
        int pending = WORKER_PENDING;
        if (!atomic_compare_exchange_strong_explicit(&worker->state, &pending, WORKER_RUNNING,
                                                      memory_order_acquire, memory_order_relaxed))
            continue;
        drain_transform_jobs();
        __dmb();
        LightEvent_Signal(&worker->done);
    }
}

static int start_transform_worker(int core, s32 priority)
{
    TransformWorker *worker = &transform_pool.workers[transform_pool.count];
    atomic_init(&worker->state, WORKER_IDLE);
    LightEvent_Init(&worker->ready, RESET_ONESHOT);
    LightEvent_Init(&worker->done, RESET_ONESHOT);
    worker->thread = threadCreate(transform_worker_main, worker, 16 * 1024,
                                  priority, core, false);
    if (!worker->thread) return 0;
    worker->core = core;
    ++transform_pool.count;
    fprintf(stderr, "[P4PyriteCTR] CPU mesh transform worker active on core %d\n", core);
    return 1;
}

static void start_transform_pool(void)
{
    s32 priority = 0x30;
    svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
    if (priority < 0x3f) ++priority;
    transform_pool.tried = 1;
    atomic_store(&transform_pool.quit, 0);
    start_transform_worker(2, priority);

    /* Core 1 shares time with the system. Keep its worker optional and
     * lower priority than either audio backend. */
    if (R_FAILED(APT_GetAppCpuTimeLimit(&transform_pool.old_limit)))
        return;
    if (transform_pool.old_limit < 50) {
        if (R_FAILED(APT_SetAppCpuTimeLimit(50)))
            return;
        transform_pool.raised_limit = 1;
    }
    if (!start_transform_worker(1, priority) && transform_pool.raised_limit) {
        APT_SetAppCpuTimeLimit(transform_pool.old_limit);
        transform_pool.raised_limit = 0;
    }
}

static void stop_transform_worker(void)
{
    atomic_store(&transform_pool.quit, 1);
    for (unsigned i = 0; i < transform_pool.count; ++i)
        LightEvent_Signal(&transform_pool.workers[i].ready);
    for (unsigned i = 0; i < transform_pool.count; ++i) {
        Thread thread = transform_pool.workers[i].thread;
        threadJoin(thread, U64_MAX);
        threadFree(thread);
    }
    if (transform_pool.raised_limit)
        APT_SetAppCpuTimeLimit(transform_pool.old_limit);
    transform_pool.raised_limit = 0;
    transform_pool.count = 0;
    transform_pool.tried = 0;
}

/* The caller owns the job and all its buffers until this returns. Each
 * worker takes distinct ranges from the same queue as the calling core. */
int p4_3ds_parallel_work(uint32_t count, uint32_t grain, unsigned workers,
                         P4WorkSlice run, void *context)
{
    if (!citro3d_p4_scene_workers_enabled()) {
        run(context, 0, count);
        return 0;
    }
    if (!transform_pool.tried) start_transform_pool();
    if (workers > transform_pool.count) workers = transform_pool.count;
    if (!workers) {
        run(context, 0, count);
        return 0;
    }

    P4GeometryProfile *profile = &p4_3ds_geometry_profile;
    transform_pool.run = run;
    transform_pool.context = context;
    transform_pool.grain = grain;
    transform_pool.end = count;
    atomic_store_explicit(&transform_pool.next, 0, memory_order_release);
    __dmb();
    for (unsigned i = 0; i < workers; ++i) {
        TransformWorker *worker = &transform_pool.workers[i];
        atomic_store_explicit(&worker->state, WORKER_PENDING, memory_order_release);
        LightEvent_Signal(&worker->ready);
    }
    drain_transform_jobs();
    for (unsigned i = 0; i < workers; ++i) {
        TransformWorker *worker = &transform_pool.workers[i];
        int pending = WORKER_PENDING;
        /* Once all ranges have been claimed, a worker that has yet to wake
         * has no work. Cancel its claim before retiring the job context. */
        if (atomic_compare_exchange_strong_explicit(&worker->state, &pending, WORKER_IDLE,
                                                     memory_order_relaxed, memory_order_relaxed))
            continue;
        const uint64_t started = profile->sampling ? svcGetSystemTick() : 0;
        LightEvent_Wait(&worker->done);
        atomic_store_explicit(&worker->state, WORKER_IDLE, memory_order_relaxed);
        if (profile->sampling)
            profile->worker_wait_ticks[2 - worker->core] += svcGetSystemTick() - started;
    }
    __dmb();
    return 1;
}

typedef struct {
    const AtomicVertex *vertices;
    P4ClipVertex *output;
    float (*unfogged)[3];
    const uint32_t *selected;
    const float (*uniforms)[4];
    uint32_t base, first;
} MaterialJob;

static void transform_slice(void *context, uint32_t first, uint32_t end)
{
    const MaterialJob *job = context;
    transform_material(job->vertices, job->output, job->uniforms, job->selected,
                       job->base, job->first + first, job->first + end, job->unfogged);
}

static void transform_material_parallel(const AtomicVertex *vertices, P4ClipVertex *output,
                                        const float uniforms[24][4], const uint32_t *selected,
                                        uint32_t base, uint32_t first, uint32_t end,
                                        float (*unfogged)[3])
{
    const uint32_t count = end - first;
    if (count < 512) {
        transform_material(vertices, output, uniforms, selected, base, first, end, unfogged);
        return;
    }
    MaterialJob job = {vertices, output, unfogged, selected, uniforms, base, first};
    if (p4_3ds_parallel_work(count, 128, count < 1024 ? 1 : 2, transform_slice, &job) &&
        p4_3ds_geometry_profile.sampling)
        ++p4_3ds_geometry_profile.parallel_draws;
}

/* A material can reference a handful of vertices spread across a large
 * shared model VBO. For sparse ranges, visit its unique indices only. */
static uint32_t select_material_vertices(const uint32_t *indices, uint32_t count,
                                         uint32_t first, uint32_t end)
{
    const uint32_t span = end - first;
    if (span < 128 || count / 2 >= span) return 0;
    if (span > s_selected_capacity) {
        void *grown = realloc(s_selected, (size_t)span * (sizeof *s_selected + 1));
        if (!grown) return 0;
        s_selected = grown;
        s_selected_capacity = span;
    }
    uint8_t *seen = (uint8_t *)(s_selected + s_selected_capacity);
    memset(seen, 0, span);
    uint32_t used = 0;
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t index = indices[i];
        if (seen[index - first]) continue;
        seen[index - first] = 1;
        s_selected[used++] = index;
    }
    return used;
}

static ClipCache *clip_cache_oldest(const ClipCache *exclude, int allocated_only)
{
    ClipCache *oldest = NULL;
    for (unsigned i = 0; i < CLIP_CACHE_COUNT; ++i) {
        ClipCache *entry = &clip_cache[i];
        if (entry == exclude || (allocated_only && !entry->vertices)) continue;
        if (!oldest || entry->valid < oldest->valid ||
            (entry->valid == oldest->valid && entry->used < oldest->used))
            oldest = entry;
    }
    return oldest;
}

static P4ClipVertex *clip_cache_reserve(ClipCache *entry, uint32_t span)
{
    const size_t bytes = (size_t)span * sizeof(P4ClipVertex);
    if (bytes > CLIP_CACHE_BYTES) return NULL;
    if (entry->capacity >= span) return entry->vertices;
    const size_t old_bytes = entry->capacity * sizeof(P4ClipVertex);
    while (clip_cache_bytes - old_bytes + bytes > CLIP_CACHE_BYTES) {
        ClipCache *victim = clip_cache_oldest(entry, 1);
        if (!victim) return NULL;
        clip_cache_bytes -= victim->capacity * sizeof(P4ClipVertex);
        discard_packed(victim);
        discard_unfogged(victim);
        free(victim->vertices);
        memset(victim, 0, sizeof(*victim));
    }
    P4ClipVertex *grown = realloc(entry->vertices, bytes);
    if (!grown) return NULL;
    entry->vertices = grown;
    entry->capacity = span;
    clip_cache_bytes += bytes - old_bytes;
    return grown;
}

static int reserve_unfogged(ClipCache *entry, uint32_t span)
{
    if (entry->unfogged_capacity >= span) return 1;
    const size_t bytes = (size_t)span * sizeof *entry->unfogged;
    const size_t old_bytes = entry->unfogged_capacity * sizeof *entry->unfogged;
    if (bytes > UNFOGGED_CACHE_BYTES - unfogged_cache_bytes + old_bytes) return 0;
    void *grown = realloc(entry->unfogged, bytes);
    if (!grown) return 0;
    entry->unfogged = grown;
    entry->unfogged_capacity = span;
    unfogged_cache_bytes += bytes - old_bytes;
    return 1;
}

static void transform_cache_key(float key[24][4], const float d[24][4])
{
    /* Fragment state and inactive shader inputs can change between passes
     * without changing any of the prepared vertices. */
    memset(key, 0, 24 * sizeof key[0]);
    memcpy(key, d, 4 * sizeof key[0]);
    const int env = d[23][0] != 0, lit = d[10][3] != 0, textured = d[11][3] != 0;
    key[23][0] = (float)env;
    if (env) key[23][1] = d[23][1];
    else {
        memcpy(key[16], d[16], sizeof key[16]);
        key[10][3] = (float)lit;
        if (lit) {
            for (int i = 7; i <= 9; ++i) memcpy(key[i], d[i], 3 * sizeof(float));
            for (int i = 11; i <= 15; ++i) memcpy(key[i], d[i], 3 * sizeof(float));
        }
    }

    key[11][3] = (float)textured;
    if (textured) {
        if (env) {
            for (int i = 4; i <= 6; ++i) memcpy(key[i], d[i], 2 * sizeof(float));
        } else if (d[10][0] > 1.0f) {
            memcpy(key[10], d[10], 3 * sizeof(float));
        } else {
            key[19][3] = d[19][3] != 0.0f;
            for (int i = 20; i <= 22; ++i) memcpy(key[i], d[i], 2 * sizeof(float));
        }
    }
    if (d[17][3] != 0.0f) {
        memcpy(key[17], d[17], 3 * sizeof(float));
        key[17][3] = 1.0f;
        memcpy(key[19], d[19], 2 * sizeof(float));
    }
}

static int same_material_inputs(const float a[24][4], const float b[24][4])
{
    /* Projection and fog can change while the cached colour and UV stay valid.
     * The normalized environment-map vectors are part of the material inputs. */
    return !memcmp(&a[4], &b[4], 13 * sizeof a[0]) &&
           a[19][3] == b[19][3] &&
           !memcmp(&a[20], &b[20], 4 * sizeof a[0]);
}

static int material_clip_bounds(const MaterialBounds *bounds, const float m[24][4], int *partial)
{
    /* A linear homogeneous clip plane reaches its maximum at a corner of
     * the box. Leave an error margin for the separate X/Y/Z and W products
     * in project_vertex, including cancellation near the plane. */
    for (unsigned axis = 0; axis < 3; ++axis) {
        float error = fabsf(m[3][3]) + fabsf(m[3][axis]);
        for (unsigned k = 0; k < 3; ++k)
            error += bounds->magnitude[k] * (fabsf(m[k][3]) + fabsf(m[k][axis]));
        const float cutoff = -1.e-4f * error - 1.e-6f;
        for (int sign = -1; sign <= 1; sign += 2) {
            float maximum = m[3][3] + sign * m[3][axis], minimum = maximum;
            for (unsigned k = 0; k < 3; ++k) {
                const float coefficient = m[k][3] + sign * m[k][axis];
                maximum += coefficient * (coefficient < 0 ? bounds->lo[k] : bounds->hi[k]);
                if (partial && !*partial)
                    minimum += coefficient * (coefficient < 0 ? bounds->hi[k] : bounds->lo[k]);
            }
            if (maximum < cutoff) return 1;
            if (partial && minimum <= -cutoff) *partial = 1;
        }
    }
    return 0;
}

static int material_outside_clip(const MaterialBounds *bounds, const float m[24][4])
{
    return material_clip_bounds(bounds, m, NULL);
}

static void prepare_static_clusters(StaticMaterial *entry, const AtomicVertex *vertices,
                                    const uint32_t *indices, uint32_t count)
{
    if (entry->mesh.strip || count < 2 * STATIC_CLUSTER_REFS) return;
    const unsigned clusters = (count + STATIC_CLUSTER_REFS - 1) / STATIC_CLUSTER_REFS;
    if (clusters > STATIC_CLUSTER_LIMIT - static_cluster_count) return;
    entry->first_cluster = (uint16_t)static_cluster_count;
    entry->clusters = (uint16_t)clusters;
    for (unsigned c = 0; c < clusters; ++c) {
        const uint32_t first = c * STATIC_CLUSTER_REFS;
        const uint32_t limit = first + STATIC_CLUSTER_REFS;
        const uint32_t end = limit < count ? limit : count;
        MaterialBounds *bounds = &static_clusters[static_cluster_count++];
        for (unsigned k = 0; k < 3; ++k) {
            float lo = vertices[indices[first]].pos[k], hi = lo;
            for (uint32_t i = first + 1; i < end; ++i) {
                const float v = vertices[indices[i]].pos[k];
                if (v < lo) lo = v;
                if (v > hi) hi = v;
            }
            bounds->lo[k] = lo;
            bounds->hi[k] = hi;
            bounds->magnitude[k] = fmaxf(fabsf(lo), fabsf(hi));
        }
    }
}

static int submit_static_material(const StaticMaterial *entry, const float d[24][4],
                                  GLuint texture, const P4C3dDrawState *state)
{
    int partial = 0;
    if (material_clip_bounds(&entry->bounds, d, entry->clusters ? &partial : NULL)) {
        if (p4_3ds_geometry_profile.sampling)
            p4_3ds_geometry_profile.culled_references += entry->mesh.count;
        return 1;
    }
    if (!partial || !entry->clusters)
        return citro3d_p4_draw_static_mesh(&entry->mesh, d, texture, state);

    P4StaticMesh runs[4];
    unsigned nruns = 0, skipped = 0;
    for (unsigned c = 0; c < entry->clusters; ++c) {
        const uint32_t first = c * STATIC_CLUSTER_REFS;
        const uint32_t remaining = entry->mesh.count - first;
        const uint32_t count = remaining < STATIC_CLUSTER_REFS ? remaining : STATIC_CLUSTER_REFS;
        if (material_outside_clip(&static_clusters[entry->first_cluster + c], d)) {
            skipped += count;
            continue;
        }
        const uint32_t offset = entry->mesh.first + first;
        if (nruns && runs[nruns - 1].first + runs[nruns - 1].count == offset) {
            runs[nruns - 1].count += count;
        } else {
            if (nruns == sizeof runs / sizeof runs[0])
                return citro3d_p4_draw_static_mesh(&entry->mesh, d, texture, state);
            runs[nruns] = entry->mesh;
            runs[nruns].first = offset;
            runs[nruns++].count = count;
        }
    }
    /* Avoid trading several extra draw calls for one small rejected cluster. */
    if (nruns > 1 && skipped < nruns * STATIC_CLUSTER_REFS)
        return citro3d_p4_draw_static_mesh(&entry->mesh, d, texture, state);

    for (unsigned i = 0; i < nruns; ++i)
        if (!citro3d_p4_draw_static_mesh(&runs[i], d, texture, state)) return 0;
    if (p4_3ds_geometry_profile.sampling)
        p4_3ds_geometry_profile.culled_references += skipped;
    return 1;
}

static int draw_static_material(const AtomicVertex *vertices, uint32_t vertex_count,
                                size_t offset, const uint32_t *indices, uint32_t count,
                                const P4MeshStrip *strip, const float d[24][4],
                                const float key[24][4], GLuint texture, const P4C3dDrawState *state)
{
    const uint32_t generation = citro3d_p4_static_generation();
    if (!generation || count < 48 || count >= 32768 || count % 3 || d[14][3] != 0.0f ||
        d[23][0] != 0.0f || d[10][0] > 1.0f)
        return 0;
    if (generation != static_cluster_generation) {
        static_cluster_generation = generation;
        static_cluster_count = 0;
    }

    const unsigned start = (s_array * 31u ^ s_elements * 101u ^ (unsigned)(offset / 4)) %
        STATIC_MATERIALS;
    const uint32_t vertex_revision = s_buffers[s_array].revision;
    const uint32_t index_revision = s_buffers[s_elements].revision;
    StaticMaterial *empty = NULL;
    for (unsigned i = 0; i < STATIC_PROBES; ++i) {
        StaticMaterial *entry = &static_materials[(start + i) % STATIC_MATERIALS];
        if (entry->mesh.generation != generation || !entry->mesh.count) {
            if (!empty) empty = entry;
        } else if (entry->vbo == s_array && entry->ibo == s_elements &&
                   entry->offset == offset && entry->count == count) {
            if (entry->vertex_revision != vertex_revision || entry->index_revision != index_revision) {
                if (!empty) empty = entry;
            } else if (entry->mesh.strip == (strip != NULL) && same_material_inputs(entry->uniforms, key)) {
                return submit_static_material(entry, d, texture, state);
            }
        }
    }
    if (!empty) return 0;

    uint32_t lo = UINT32_MAX, end = 0;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t index = indices[i];
        if (index >= vertex_count) return 0;
        if (index < lo) lo = index;
        if (index >= end) end = index + 1;
    }
    if (end - lo > count) return 0;
    MaterialBounds bounds = {0};
    for (unsigned axis = 0; axis < 3; ++axis) {
        bounds.lo[axis] = bounds.hi[axis] = vertices[lo].pos[axis];
        for (uint32_t i = lo; i < end; ++i) {
            const float p = vertices[i].pos[axis];
            if (!(fabsf(p) <= 1.e18f)) return 0;
            if (p < bounds.lo[axis]) bounds.lo[axis] = p;
            if (p > bounds.hi[axis]) bounds.hi[axis] = p;
        }
        bounds.magnitude[axis] = fmaxf(fabsf(bounds.lo[axis]), fabsf(bounds.hi[axis]));
    }
    if (material_outside_clip(&bounds, d)) return 1;

    P4ClipVertex *prepared = scratch(end - lo);
    if (!prepared) return 0;
    float material[24][4];
    memcpy(material, d, sizeof material);
    material[17][3] = 0.0f;
    transform_material_parallel(vertices, prepared, material, NULL, lo, lo, end, NULL);
    for (uint32_t i = lo; i < end; ++i) {
        memcpy(prepared[i - lo].pos, vertices[i].pos, sizeof vertices[i].pos);
        prepared[i - lo].pos[3] = 1.0f;
    }

    P4StaticMesh mesh;
    if (!citro3d_p4_store_static_mesh(&mesh, prepared, lo, end, indices, count, strip, texture))
        return 0;
    *empty = (StaticMaterial){
        .vbo = s_array, .ibo = s_elements, .offset = offset, .count = count,
        .vertex_revision = vertex_revision, .index_revision = index_revision,
        .mesh = mesh, .bounds = bounds,
    };
    memcpy(empty->uniforms, key, sizeof empty->uniforms);
    prepare_static_clusters(empty, vertices, indices, count);
    return submit_static_material(empty, d, texture, state);
}

static void atomic_elements(GLenum mode, GLsizei count, GLenum type, const void *offset,
                            const float d[24][4], const P4MeshStrip *strip)
{
    if (count <= 0 || type != GL_UNSIGNED_INT || s_array >= s_capacity ||
        s_elements >= s_capacity) return;
    /* These alpha tests reject the entire material pass. Avoid skin output
     * transforms and index expansion on the CPU path for that pass. */
    const int alpha = (int)d[15][3];
    const int inverted = d[19][2] != 0.0f;
    if ((alpha == 8 && !inverted) || (alpha == 1 && inverted) ||
        (!p4_3ds_draw_state.zwrite && p4_3ds_draw_state.colorMaskDisabled == 15u))
        return;
    const Buffer *vbo = &s_buffers[s_array], *ibo = &s_buffers[s_elements];
    size_t off = (size_t)offset;
    if (!vbo->data || !ibo->data || off > ibo->size ||
        (size_t)count > (ibo->size - off) / sizeof(uint32_t)) return;
    uint32_t n = (uint32_t)(vbo->size / sizeof(AtomicVertex));
    if (off % sizeof(uint32_t)) return;
    if (!strip && mode == GL_TRIANGLES && vbo->linear && ibo->indices && ibo->maxIndex < n &&
        citro3d_p4_atomic_draw(vbo->data, ibo->indices + off/4, (uint32_t)count, d,
                              d[11][3] != 0.0f ? p4gl_3ds_bound_tex() : 0)) {
        s_buffers[s_array].drawn_gen = s_frame_gen;
        return;
    }
    const uint32_t *indices = (const uint32_t *)(ibo->data + off);
    float vertex_uniforms[24][4];
    transform_cache_key(vertex_uniforms, d);
    const GLuint texture = d[11][3] != 0.0f ? p4gl_3ds_bound_tex() : 0;
    P4C3dDrawState state = p4_3ds_draw_state;
    state.alphaFunc = (int)d[15][3]; state.alphaRef = d[18][3];
    state.alphaInvert = d[19][2] != 0.0f;
    if (mode == GL_TRIANGLES && !vbo->dynamic && !ibo->dynamic &&
        draw_static_material((const AtomicVertex *)vbo->data, n, off, indices,
                             (uint32_t)count, strip, d, vertex_uniforms, texture, &state))
        return;

    ClipCache *matching_range = NULL;
    ClipCache *hit = NULL;
    const uint32_t hash = s_array * 0x9e3779b1u ^ s_elements * 0x85ebca6bu ^
                          (uint32_t)(off / 4) * 0xc2b2ae35u ^ (uint32_t)count;
    const unsigned set = (hash ^ (hash >> 16)) % (CLIP_CACHE_COUNT / CLIP_CACHE_WAYS);
    ClipCache *bucket = &clip_cache[set * CLIP_CACHE_WAYS];
    ClipCache *victim = bucket;
    for (unsigned i = 0; i < CLIP_CACHE_WAYS; ++i) {
        ClipCache *entry = bucket + i;
        if (!entry->valid || (victim->valid && entry->used < victim->used)) victim = entry;
        if (!entry->valid || entry->vertex_buffer != s_array ||
            entry->index_buffer != s_elements || entry->index_offset != off ||
            entry->count != (uint32_t)count)
            continue;
        if (entry->vertex_revision != vbo->revision || entry->index_revision != ibo->revision) {
            victim = entry;
            break;
        }
        matching_range = entry;
        if (!memcmp(vertex_uniforms, entry->uniforms, sizeof vertex_uniforms)) {
            hit = entry;
            break;
        }
    }

    uint32_t lo = UINT32_MAX, end = 0;
    MaterialBounds bounds = {0};
    if (matching_range) {
        lo = matching_range->first;
        end = matching_range->end;
        if (mode == GL_TRIANGLES && !vbo->dynamic && matching_range->bounds.valid &&
            (!hit || (!hit->frame_mesh.count && !hit->packed.vertices)) &&
            material_outside_clip(&matching_range->bounds, d)) {
            matching_range->used = ++clip_cache_clock;
            if (p4_3ds_geometry_profile.sampling) {
                ++p4_3ds_geometry_profile.culled_materials;
                p4_3ds_geometry_profile.culled_references += (unsigned)count;
            }
            return;
        }
    } else {
        bounds.valid = !vbo->dynamic && mode == GL_TRIANGLES && count >= 96;
        const AtomicVertex *vertices = (const AtomicVertex *)vbo->data;
        for (int i = 0; i < count; ++i) {
            if (indices[i] >= n) return;
            if (indices[i] < lo) lo = indices[i];
            if (indices[i] >= end) end = indices[i] + 1;
            if (bounds.valid) {
                for (unsigned k = 0; k < 3; ++k) {
                    const float p = vertices[indices[i]].pos[k];
                    if (!(fabsf(p) <= 1.e18f)) bounds.valid = 0;
                    if (!i || p < bounds.lo[k]) bounds.lo[k] = p;
                    if (!i || p > bounds.hi[k]) bounds.hi[k] = p;
                }
            }
        }
        if (bounds.valid) {
            for (unsigned k = 0; k < 3; ++k)
                bounds.magnitude[k] = fmaxf(fabsf(bounds.lo[k]), fabsf(bounds.hi[k]));
        }
    }

    P4ClipVertex *out;
    P4FrameMesh *frame_mesh = NULL;
    if (hit) {
        ++p4_3ds_mesh_reused;
        hit->used = ++clip_cache_clock;
        if (mode == GL_TRIANGLES && (!strip || strip->ordered)) {
            frame_mesh = &hit->frame_mesh;
            if (frame_mesh->strip == (strip != NULL) &&
                citro3d_p4_redraw_mesh(frame_mesh, texture, &state)) return;
        }
        if (!strip && frame_mesh) {
            if (citro3d_p4_draw_cached(&hit->packed, texture, &state, frame_mesh)) return;
            discard_packed(hit);
            if ((uint32_t)count <= (PACKED_CACHE_BYTES - packed_cache_bytes) / sizeof(P4ClipVertex)) {
                citro3d_p4_clip_mesh(mode, hit->vertices, lo, end, indices, (uint32_t)count,
                                     texture, &state, NULL, &hit->packed, frame_mesh);
                packed_cache_bytes += packed_bytes(&hit->packed);
                return;
            }
        }
        out = hit->vertices;
    } else {
        ClipCache *entry = matching_range ? matching_range : victim;
        const int fog = vertex_uniforms[17][3] != 0.0f;
        const uint32_t span = end - lo;
        const int reproject = matching_range && !vbo->dynamic &&
            matching_range->uniforms[17][3] == vertex_uniforms[17][3] &&
            (!fog || matching_range->unfogged_capacity >= span) &&
            same_material_inputs(matching_range->uniforms, vertex_uniforms);
        float (*unfogged)[3] = NULL;
        out = clip_cache_reserve(entry, span);
        if (out) {
            discard_packed(entry);
            entry->frame_mesh.count = 0;
            if (mode == GL_TRIANGLES && (!strip || strip->ordered)) frame_mesh = &entry->frame_mesh;
            if (!fog || vbo->dynamic || !reserve_unfogged(entry, span))
                discard_unfogged(entry);
            unfogged = entry->unfogged;
            entry->vertex_buffer = s_array;
            entry->index_buffer = s_elements;
            entry->vertex_revision = vbo->revision;
            entry->index_revision = ibo->revision;
            entry->index_offset = off;
            entry->count = (uint32_t)count;
            entry->first = lo;
            entry->end = end;
            if (!matching_range) entry->bounds = bounds;
            entry->used = ++clip_cache_clock;
            memcpy(entry->uniforms, vertex_uniforms, sizeof vertex_uniforms);
            entry->valid = 1;
        } else {
            out = scratch(span);
            if (!out) return;
        }
        P4GeometryProfile *profile = &p4_3ds_geometry_profile;
        const uint64_t started = profile->sampling ? svcGetSystemTick() : 0;
        const uint32_t selected = select_material_vertices(indices, (uint32_t)count, lo, end);
        if (selected) p4_3ds_sparse_saved += end - lo - selected;
        const uint32_t first = selected ? 0 : lo;
        const uint32_t last = selected ? selected : end;
        if (reproject && out == entry->vertices) {
            reproject_material((const AtomicVertex *)vbo->data, out, d,
                               selected ? s_selected : NULL, lo, first, last, unfogged);
            if (profile->sampling) profile->reprojected_vertices += last - first;
        } else {
            transform_material_parallel((const AtomicVertex *)vbo->data, out, d,
                                        selected ? s_selected : NULL, lo, first, last, unfogged);
        }
        if (profile->sampling) {
            profile->transformed_vertices += selected ? selected : end - lo;
            profile->transform_ticks += svcGetSystemTick() - started;
        }
    }
    citro3d_p4_clip_mesh(mode, out, lo, end, indices, (uint32_t)count, texture, &state,
                         strip, NULL, frame_mesh);
}

void p4_3ds_atomic_elements(GLenum mode, GLsizei count, GLenum type,
                           const void *offset, const float d[24][4])
{
    atomic_elements(mode, count, type, offset, d, NULL);
}

void p4_3ds_atomic_strip_elements(GLsizei count, const void *offset,
                                 const float d[24][4], const P4MeshStrip *strip)
{
    const P4C3dDrawState *state = &p4_3ds_draw_state;
    /* The original PS2 strips can reorder triangles inside a material.
     * Keep the list for passes that depend on the previous fragment. */
    if (citro3d_p4_uses_indexed_stream() || !strip->indices || (!strip->ordered &&
        (state->blend || !state->ztest || !state->zwrite || state->depthAlways ||
         state->colorMaskDisabled || d[14][3] != 0.0f)))
        strip = NULL;
    atomic_elements(GL_TRIANGLES, count, GL_UNSIGNED_INT, offset, d, strip);
}

int p4_3ds_clip_draw(GLenum mode, const P4ClipVertex *verts, uint32_t numVerts,
                     const void *indices, GLenum indexType, uint32_t count,
                     const P4ClipDrawParams *params)
{
    P4ClipVertex *out = scratch(numVerts);
    if (!out) return 0;
    for (uint32_t i = 0; i < numVerts; ++i) {
        out[i] = verts[i];
        for (int k = 0; k < 4; ++k) out[i].col[k] *= params->color[k];
    }
    int textured = params->raster && p4gl_texture_bind(params->raster);
    if (params->own) {
        if (params->blend) p4gl_gs_alpha_apply(params->alpha);
        else p4gl_glDisable(GL_BLEND);
        p4gl_depth_apply_values(params->zTest, params->zWrite);
    } else {
        p4gl_sky_apply_blend(); p4gl_depth_apply();
    }
    if (params->own || mode == GL_LINES || mode == GL_LINE_STRIP)
        p4gl_glDisable(GL_CULL_FACE);
    else
        p4gl_cull_apply();
    P4C3dDrawState state = p4_3ds_draw_state;
    state.alphaFunc = params->own ? p4gl_gs_test_func(params->test) : p4gl_sky_alpha_func();
    state.alphaRef = params->own ? p4gl_gs_test_ref(params->test) : p4gl_sky_alpha_ref();
    state.alphaInvert = 0;
    citro3d_p4_clip_draw(mode, out, numVerts, indices, indexType, count,
                        textured ? p4gl_3ds_bound_tex() : 0, &state);
    p4gl_depth_restore();
    return 1;
}
