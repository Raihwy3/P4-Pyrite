/* Native Golden source admission at the existing model manager's load/cache seams.
 * The guest registry still owns Model allocation, buckets, draw queue and destruction.
 * Host records own pending publication and native AMD resources, never guest pointers. */
#include "p4pc/golden_model_game.h"
#include "p4pc/golden_model.h"
#include "p4pc/golden_resources.h"
#include "p4pc/game_mode.h"
#include "p4pc/game_table_admission_native.h"
#include "p4pc/frame_alarm_seam.h"
#include "p4pc/platform.h"
#include "p4pc/guest.h"
#include "../files/vfs.h"
#include "golden_field_objects.h"
#include "golden_model_rw.h"
#include "p4pc/gmem.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODEL_CLUMP 0xdc
#define MODEL_AUX 0x30c
#define MODEL_TYPE 0xd4
#define MODEL_ID 0xd6

typedef struct GameModel {
    struct GameModel *next;
    void *model, *clump;
    int32_t alarm;
    int deferred;   /* the frame-boundary alarm table (16 slots) was full when the model was created: the alarm is taken by a later poll */
    int published;
    int inert;      /* title character/shadow model: no node/motion producer yet (labelled stage-A deviation) */
    int door;       /* a field object from a P3FieldPos ..._door (1) or ..._door_atari (2) bone: stands for the PS2's per4DungeonDoor / per4DungeonDoorCollis clump user data */
    int hold_pose;  /* real Golden title character: frame 0 of Golden's one motion is held until the PS2 title asks for its reaction clip (animation id 2) */
    int32_t clip_alarm;     /* the reaction clip's time driver (a repeating 1/60 s alarm), 0 when idle */
    double clip_seconds;    /* elapsed clip time: one tick per alarm, so the clip is deterministic in lockstep runs */
} GameModel;
static GameModel *models;

int p4_golden_game_models_active(void) { return p4_game_mode() == P4_GAME_MODE_GOLDEN; }
static int fail(char *error, size_t capacity, const char *reason)
{
    if (error && capacity) snprintf(error, capacity, "%s", reason);
    return -1;
}
int p4_golden_game_model_name(uint32_t type, uint16_t id,
    const P4GoldenModelSelectors *s, const uint8_t *definition, size_t size,
    int packed, char *out, size_t capacity, char *error, size_t error_capacity)
{
    char name[256]; int n = -1;
    type &= 0xffffu;
    switch (type) {
    case 1:
        if (!s || !s->character_ready)
            return fail(error,error_capacity,"pending:M11m-costume-calendar-state");
        if (id == 1 && s->hero_special)
            n = snprintf(name,sizeof name,"model/player/bc%03X_cff.AMD",(unsigned)id);
        else if (s->costume)
            n = snprintf(name,sizeof name,"model/player/bc%03X_c%x.AMD",(unsigned)id,(unsigned)s->costume);
        else n = snprintf(name,sizeof name,"model/player/bc%03X.AMD",(unsigned)id);
        break;
    case 2: n = snprintf(name,sizeof name,"model/enemy/em%03X.AMD",(unsigned)id); break;
    case 3:
    case 11: n = snprintf(name,sizeof name,"model/persona/ps%03X.AMD",(unsigned)id); break;     /* PS2 type 11 (facilityp) = the combine effect's persona model */
    case 4:
    case 9: n = snprintf(name,sizeof name,"model/field/fc_%02u_%02u.AMD",id >> 8,id & 255u); break;     /* PS2 type 9 = %sfield/fc_%02d_%02d (btlBossResolveModelName) */
    case 7:
    case 10: n = snprintf(name,sizeof name,"model/weapon/wp%03X.AMD",(unsigned)id); break;           /* PS2: %sweapon/wp%03X (the costume form _c1 is the PS2's winter model: not selected) */
    case 8: n = snprintf(name,sizeof name,"model/symbol/es%03X.AMD",(unsigned)id); break;           /* PS2: %ssymbol/es%03X */
    case 5: {
        uint32_t variant;
        if (!definition) return fail(error,error_capacity,"pending:U12-npc-definition-source");
        P4GoldenNpcSelectors npc = {0};
        if (s) npc = (P4GoldenNpcSelectors){s->npc_f0,s->npc_f1,s->npc_context,
            s->npc_has_f0,s->npc_has_f1,s->npc_has_context};
        if (p4_golden_npc_variant(definition,size,id,s ? &npc : NULL,&variant))
            return fail(error,error_capacity,"pending:M11m-costume-calendar-state");
        n = snprintf(name,sizeof name,"model/%s/n%u_%u.AMD",id < 0xc50u ? "npc" : "npc2",id,variant);
        break;
    }
    default: {
        char reason[96];
        snprintf(reason,sizeof reason,"pending:U12-model-kind-selector type=%u id=%u",(unsigned)type,(unsigned)id);
        return fail(error,error_capacity,reason);
    }
    }
    if (n < 4 || (size_t)n >= sizeof name || !out || !capacity)
        return fail(error,error_capacity,"Golden model name capacity");
    /* The registered predicate packs unsigned low-u16 types below three.
     * Persona/field/NPC remain direct; no source-presence retry or ID aliases. */
    if (packed && type < 3) {
        const char *base = strrchr(name,'/');
        name[n-3] = 'p'; name[n-2] = 'a'; name[n-1] = 'c';
        n = snprintf(out,capacity,"model/pack%s",base);
    } else n = snprintf(out,capacity,"%s",name);
    if (n < 0 || (size_t)n >= capacity) return fail(error,error_capacity,"Golden model name capacity");
    if (error && error_capacity) error[0] = 0;
    return 0;
}
static _Noreturn void refuse(const char *error)
{
    p4_game_table_admission_golden_fail(error,-1);
}
int p4_golden_game_model_path(uint32_t type, uint16_t id, int packed, char *out)
{
    uint8_t definition[1508];
    size_t size = 0;
    char error[256];
    /* Stage A (labelled deviation): the live costume, calendar, flag and encounter state of M11m has no producer yet. The player model is the normal (field, no
     * encounter) uniform with no costume suffix and not the special hero model, and an NPC takes the variant of the default state (selector f0 = 0, no secondary
     * selectors): its costume/season does not follow the calendar. Pending items: M11m-model-mode-current-encounter, M11m-costume-calendar-state, M11m-flag1438. */
    static const P4GoldenModelSelectors stage_a = {1, 0, 0, 0, 0, 0, 1, 0, 0};
    static int noted;
    if (!noted) {
        noted = 1;
        fprintf(stderr, "Golden model names: the costume/calendar state of the player and NPC models is the default (stage-A deviation: pending M11m)%c", 10);
    }
    if ((type & 0xffffu) == 5) {
        int fd = vfs_open("event/npc_def.dat",0);
        P4VfsOrigin origin;
        if (fd < 0) refuse("pending:U12-npc-definition-source");
        long long length = vfs_seek(fd,0,2);
        if (length != (long long)sizeof definition || vfs_origin(fd,&origin) || origin.kind != P4_VFS_GOLDEN ||
            vfs_seek(fd,0,0) < 0 || vfs_read(fd,definition,(int)sizeof definition) != (int)sizeof definition) {
            vfs_close(fd); refuse("pending:U12-npc-definition-source");
        }
        vfs_close(fd); size = sizeof definition;
    }
    if (p4_golden_game_model_name(type,id,&stage_a,size?definition:NULL,size,packed,out,256,error,sizeof error))
        refuse(error);
    return 1;
}
/* The same name as p4_golden_game_model_path, but 0 instead of the named refusal (the memory seam below tries it for a model it has no path for). */
static int model_path_try(uint32_t type, uint16_t id, int packed, char *out)
{
    uint8_t definition[1508];
    size_t size = 0;
    char error[256];
    static const P4GoldenModelSelectors stage_a = {1, 0, 0, 0, 0, 0, 1, 0, 0};
    if ((type & 0xffffu) == 5) {
        int fd = vfs_open("event/npc_def.dat",0);
        P4VfsOrigin origin;
        if (fd < 0) return 0;
        long long length = vfs_seek(fd,0,2);
        if (length != (long long)sizeof definition || vfs_origin(fd,&origin) || origin.kind != P4_VFS_GOLDEN ||
            vfs_seek(fd,0,0) < 0 || vfs_read(fd,definition,(int)sizeof definition) != (int)sizeof definition) {
            vfs_close(fd); return 0;
        }
        vfs_close(fd); size = sizeof definition;
    }
    return !p4_golden_game_model_name(type,id,&stage_a,size?definition:NULL,size,packed,out,256,error,sizeof error);
}
static GameModel *find(const void *model)
{
    for (GameModel *r = models; r; r = r->next) if (r->model == model) return r;
    return NULL;
}
static void put_pointer(void *model, size_t offset, void *pointer)
{
    uint32_t guest = pointer ? P4_H2G(pointer) : 0;
    memcpy((uint8_t *)model + offset,&guest,4);
}
static void *get_pointer(void *model, size_t offset)
{
    uint32_t guest; memcpy(&guest,(uint8_t *)model + offset,4);
    return guest ? P4_G2H(guest) : NULL;
}
static uint32_t complete(int32_t alarm, void *user)
{
    GameModel *r = user;
    if (r->alarm == alarm) r->alarm = 0;
    return 0;
}
static void model_begin(void *model, const char *path, const uint8_t *memory, size_t memory_size)
{
    if (!p4_golden_game_models_active()) return;
    if (!model || !((path && *path) || memory) || find(model))
        refuse("pending:U12-model-source-identity");
    GameModel *r = calloc(1,sizeof *r);
    if (!r) refuse("Golden model pending allocation");
    r->model = model;
    char error[256] = "";
    /* Every in-game model (field objects, NPCs, party, enemies) is built without its EFFECT_* adjuncts and with the stage-A material leniency, as the field scenery is
     * (labelled stage-A deviation): an NPC such as the car N22801_0 carries multiple material layers that the native builder refuses (U05) */
    int object_model = 1;
    int previous_ignore = object_model ? p4_golden_model_ignore_effect_adjuncts(1) : 0;
    r->clump = memory ? p4_golden_model_load_memory(memory,memory_size,error,sizeof error) : p4_golden_model_load_ingame(path,error,sizeof error);
    if (object_model) p4_golden_model_ignore_effect_adjuncts(previous_ignore);
    if (!r->clump) { free(r); refuse(error); }
    r->alarm = p4pc_set_frame_boundary_alarm(complete,r);
    if (r->alarm < 0) {
        /* A field with many models (NPCs, objects) creates more than the 16 alarm slots within one frame (seen in an unpaced run): the model is published once a slot is free */
        r->alarm = 0; r->deferred = 1;
    }
    r->next = models; models = r;
}
void p4_golden_game_model_begin(void *model, const char *path) { model_begin(model,path,NULL,0); }
/* The eight Golden title characters (title/title.bin fc001..fc008_title01.AMD == the PS2 tc01..tc08.RMD, title-models-golden-vs-ps2.md) carry ONE motion = the PS2 animation id 2;
 * the PS2 idle clips (ids 0 and 1) have no Golden clip. Until a time driver forwards the motion, the character holds frame 0 of that motion and every motion request is a no-op. */
#define CLIP_TICK_US 16667u         /* one PS2 frame */
#define CLIP_SECONDS (20.0 / 30.0)  /* Golden's one motion: frames 0..20 at 30 fps = the PS2 title clip id 2 (0.667 s in all eight characters) */
static void hold_title_pose(void *clump)
{
    char error[160] = "";
    if (p4_golden_model_play_physical(clump, 0, 1, 0.0, 0, error, sizeof error))
        fprintf(stderr, "Golden title model: no motion to hold (%s), the model stays at its rest pose%c", error, 10);
}
/* Time driver of the title reaction clip (title-models-golden-vs-ps2.md U08): PS2 animation id 2 of a title character plays Golden's one motion once from frame 0 to
 * frame 20 and holds the last frame (= the rest pose of a loop); the idle clips (ids 0 and 1) have no Golden clip and stay no-ops. */
static uint32_t clip_tick(int32_t alarm, void *user)
{
    GameModel *r = user;
    char error[160] = "";
    (void)alarm;
    if (!r->clip_alarm) return 0;
    r->clip_seconds += CLIP_TICK_US / 1e6;
    if (r->clip_seconds > CLIP_SECONDS) r->clip_seconds = CLIP_SECONDS;
    if (p4_golden_model_play_physical(r->clump, 0, 1, r->clip_seconds, 0, error, sizeof error)) {
        fprintf(stderr, "Golden title model: the reaction clip stopped (%s)%c", error, 10);
        r->clip_alarm = 0;
        return 0;
    }
    if (r->clip_seconds >= CLIP_SECONDS) { r->clip_alarm = 0; return 0; }
    return CLIP_TICK_US;
}
static void clip_stop(GameModel *r)
{
    if (r->clip_alarm) { p4pc_cancel_alarm(r->clip_alarm); r->clip_alarm = 0; }
}
int p4_golden_game_model_poll(void *model)
{
    GameModel *r = find(model);
    if (!r) refuse("pending:U12-model-memory-source");
    {   /* a model created with the synchronous flag (0x4000: an effect's model, mdlCreateModelObjectFromMemory flags 1) is read by its creator right after the call: no frame-boundary wait */
        uint32_t flags; memcpy(&flags,(const uint8_t *)model + 0xd8,4);
        if ((flags & 0x4000u) && (r->alarm || r->deferred)) {
            if (r->alarm) { p4pc_cancel_alarm(r->alarm); r->alarm = 0; }
            r->deferred = 0;
        }
    }
    if (r->deferred) {
        int32_t alarm = p4pc_set_frame_boundary_alarm(complete,r);
        if (alarm > 0) { r->alarm = alarm; r->deferred = 0; }
        return 0;
    }
    if (r->alarm) return 0;
    if (!r->published) {
        put_pointer(model,MODEL_CLUMP,r->clump);
        r->published = 1;
    }
    return 1;
}
void p4_golden_game_model_copy(void *source, void *destination)
{
    GameModel *from = find(source);
    if (!from || !from->published || find(destination)) refuse("pending:U12-model-cache-source");
    GameModel *r = calloc(1,sizeof *r);
    if (!r) refuse("Golden model clone allocation");
    r->model = destination;
    char error[256] = "";
    r->clump = p4_golden_model_clone(from->clump,error,sizeof error);
    if (!r->clump) { free(r); refuse(error); }
    r->published = 1;
    r->inert = from->inert;
    r->door = from->door;       /* the cloned part keeps its door objects' kind (FldResource_CloneRotated clones the child models of a part) */
    r->hold_pose = from->hold_pose;
    if (r->hold_pose) hold_title_pose(r->clump);
    put_pointer(destination,MODEL_CLUMP,r->clump);
    r->next = models; models = r;
}
void p4_golden_game_model_release(void *model)
{
    GameModel **slot = &models;
    while (*slot && (*slot)->model != model) slot = &(*slot)->next;
    if (!*slot) return;
    GameModel *r = *slot; *slot = r->next;
    if (r->alarm) p4pc_cancel_alarm(r->alarm);
    clip_stop(r);
    p4_golden_model_destroy(r->clump);
    put_pointer(model,MODEL_CLUMP,NULL);
    /* A not-yet-ready model still owns its ordinary auxiliary allocation. */
    if (get_pointer(model,MODEL_AUX)) {
        extern void mdlFreeAuxBlock(void *model);
        mdlFreeAuxBlock(model);
    }
    free(r);
}
void p4_golden_game_model_memory_refuse(void) { refuse("pending:U12-model-memory-source"); }
/* The PS2 field data task reads FIELD/BASE.RMD from the volume and builds the base model from that memory (type 4, id 2000).
 * The Golden VFS serves the volume file as Golden's own field/base.AMD, byte for byte; the model is then built from the
 * native source, not from the PS2 bytes. Identity is proved by comparing the guest memory with the qualified file, named by its
 * volume key (the VFS resolves Golden members only through its routes; the key yields Golden's AMD bytes). */
static const char *const qualified_memory_sources[] = {"field/base.RMD", "title/model/tc01.RMD", "title/model/tc02.RMD", "title/model/tc03.RMD", "title/model/tc04.RMD",
                                                         "title/model/tc05.RMD", "title/model/tc06.RMD", "title/model/tc07.RMD", "title/model/tc08.RMD"};
static int memory_is_source(const char *path, const uint8_t *memory, size_t size)
{
    uint8_t chunk[4096];
    P4VfsOrigin origin;
    int fd = vfs_open(path,0), same = 0;
    if (fd < 0) return 0;
    if (vfs_seek(fd,0,2) == (long long)size && !vfs_origin(fd,&origin) && origin.kind == P4_VFS_GOLDEN &&
        vfs_seek(fd,0,0) == 0) {
        size_t done = 0;
        same = 1;
        while (same && done < size) {
            size_t n = size - done < sizeof chunk ? size - done : sizeof chunk;
            if (vfs_read(fd,chunk,(int)n) != (int)n || memcmp(chunk,memory + done,n)) same = 0;
            done += n;
        }
    }
    vfs_close(fd);
    return same;
}
/* A packed model (model/pack/<name>.pac): the VFS serves it as the PS2 kind-1 archive {AMD, sound bank}; the pair the guest hands over is entry 0, the AMD member: its 0x100-byte header names the size
 * (u32 at +0xFC) and the payload follows. The memory is that member when the size matches and every byte is equal. */
static int memory_is_pac_model(const char *path, const uint8_t *memory, size_t size)
{
    uint8_t chunk[4096];
    P4VfsOrigin origin;
    int fd = vfs_open(path,0), same = 0;
    if (fd < 0) return 0;
    uint8_t header[0x100];
    if (!vfs_origin(fd,&origin) && origin.kind == P4_VFS_GOLDEN && vfs_seek(fd,0,0) == 0 && vfs_read(fd,header,(int)sizeof header) == (int)sizeof header &&
        ((uint32_t)header[0xFC] | (uint32_t)header[0xFD] << 8 | (uint32_t)header[0xFE] << 16 | (uint32_t)header[0xFF] << 24) == (uint32_t)size) {
        size_t done = 0;
        same = 1;
        while (same && done < size) {
            size_t n = size - done < sizeof chunk ? size - done : sizeof chunk;
            if (vfs_read(fd,chunk,(int)n) != (int)n || memcmp(chunk,memory + done,n)) same = 0;
            done += n;
        }
    }
    vfs_close(fd);
    return same;
}
void p4_golden_game_model_memory(void *model, const void *pair)
{
    uint32_t guest, size;
    if (!pair) refuse("pending:U12-model-memory-source");
    memcpy(&guest,pair,4); memcpy(&size,(const uint8_t *)pair + 4,4);
    if (guest && size) {
        const uint8_t *memory = P4_G2H(guest);
        for (size_t i = 0; i < sizeof qualified_memory_sources / sizeof qualified_memory_sources[0]; ++i)
            if (memory_is_source(qualified_memory_sources[i],memory,size)) {
                p4_golden_game_model_begin(model,qualified_memory_sources[i]);
                /* The PS2 title task builds fifteen models (type 9, id 0xFF01) from memory: tc01..tc08 carry Golden's title characters (qualified sources 1..8), the seven shadow
                 * models carry the field base model, a two-bone placeholder with no motion records and none of the character nodes the title asks for. */
                uint16_t type, id;
                memcpy(&type,(const uint8_t *)model + MODEL_TYPE,2); memcpy(&id,(const uint8_t *)model + MODEL_ID,2);
                GameModel *r = find(model);
                if (r && type == 9 && id == 0xff01) {
                    r->inert = 1;                                                /* no node/motion producer: lookups answer "not found", motion requests do nothing */
                    if (i) { r->hold_pose = 1; hold_title_pose(r->clump); }      /* a real Golden title character (the other title members carry the base placeholder) */
                }
                return;
            }
    }
    /* A model the guest loaded from the volume itself (an event's attached or packed model, read through the filer and built from memory): when the memory is byte for byte the Golden file
     * its (type, id) selects, under either name form (the packed PAC of the PS2 pack form, or the plain AMD), the model is that file's native build (stage A: costume/calendar default,
     * PAC sound member not played). Anything else keeps the named refusal. */
    if (guest && size) {
        uint16_t type, id;
        char path[256];
        memcpy(&type,(const uint8_t *)model + MODEL_TYPE,2); memcpy(&id,(const uint8_t *)model + MODEL_ID,2);
        const uint8_t *memory = P4_G2H(guest);
        for (int packed = 1; packed >= 0; --packed)
            if (model_path_try(type,id,packed,path) && (packed ? memory_is_pac_model(path,memory,size) : memory_is_source(path,memory,size))) {
                static unsigned noted;
                if (noted++ < 12) fprintf(stderr,"Golden model memory: type %u id %u (%u bytes) is %s%c",(unsigned)type,(unsigned)id,(unsigned)size,path,10);
                p4_golden_game_model_begin(model,path);
                return;
            }
        /* No file by that name (the event asks for an NPC id Golden has no file for and uses a placeholder it holds in memory): a Golden AMD in memory is built as it is. */
        if (size >= 16 && (!memcmp(memory,"CHNK",4) || !memcmp(memory,"OMG.",4))) {
            static unsigned noted;
            if (noted++ < 12) fprintf(stderr,"Golden model memory: type %u id %u (%u bytes) is a Golden AMD held in memory, built as it is%c",(unsigned)type,(unsigned)id,(unsigned)size,10);
            model_begin(model,NULL,memory,size);
            return;
        }
        {
            uint8_t head[16] = {0};
            memcpy(head,P4_G2H(guest),size < sizeof head ? size : sizeof head);
            fprintf(stderr,"Golden model memory refused: type %u id %u, %u bytes at guest 0x%08x, head %02x%02x%02x%02x %02x%02x%02x%02x %02x%02x%02x%02x %02x%02x%02x%02x%c",(unsigned)type,(unsigned)id,(unsigned)size,(unsigned)guest,
                    head[0],head[1],head[2],head[3],head[4],head[5],head[6],head[7],head[8],head[9],head[10],head[11],head[12],head[13],head[14],head[15],10);
        }
    }
    refuse("pending:U12-model-memory-source");
}
/* ---- Field scenery ---------------------------------------------------------------------------------------------------------------------------
 * One native clump per PS2 field resource (FldResource: majorId s16 at +4, minorId s16 at +6, main scenery clump word at +8). The record keys the clump by the resource's
 * host address; it is released by FldResource_Destroy before the PS2 code frees the resource. */
typedef struct FieldObject {
    P4GoldenFieldObject o;
    void *frame;                    /* RwFrame carrying the placement (child of the scenery clump's root frame; freed with the clump) */
    uint16_t entry_type, entry_flags;
    int has_entry;
    char key[48];                   /* VFS key of the object's model */
} FieldObject;
typedef struct FieldScenery { struct FieldScenery *next; const void *resource; void *clump, *hit; unsigned major, minor; FieldObject *objects; size_t object_count; } FieldScenery;
static FieldScenery *sceneries;
static int bone_translation_euler(const P4GoldenModel *m, uint32_t node, float t[3], float e[3])
{
    t[0] = t[1] = t[2] = e[0] = e[1] = e[2] = 0;
    for (uint32_t i = m->nodes[node].first; i != P4_GOLDEN_MODEL_NONE; i = m->nodes[i].next) {
        uint32_t type = m->nodes[i].type;
        float *v = type == 0x8048 ? t : type == 0x8049 ? e : NULL;
        if (!v) continue;
        const uint8_t *p = m->bytes + m->nodes[i].args;
        for (unsigned k = 0; k < 3; ++k) {
            uint32_t u = (uint32_t)p[k * 4] | (uint32_t)p[k * 4 + 1] << 8 | (uint32_t)p[k * 4 + 2] << 16 | (uint32_t)p[k * 4 + 3] << 24;
            memcpy(&v[k], &u, 4);
            if (!isfinite(v[k])) return -1;
        }
    }
    return 0;
}
/* The field model's P3FieldPos bones are the field's objects (field-object-metadata-golden-vs-ps2.md): every one gets a placement frame (anchors for scripts included), the
 * ones the PS2 loader makes an entry for also a model key. Frames are children of the clump's root frame, so the clump frees them. */
static void build_field_objects(FieldScenery *s)
{
    const P4GoldenModelScene *scene = p4_golden_model_scene_of(s->clump);
    void *root = get_pointer(s->clump, 4);
    if (!scene || !root) return;
    const P4GoldenModel *m = &scene->source;
    unsigned model_major = s->major >= 60 && s->major < 70 ? s->major - 20 : s->major, arc_major, arc_minor;
    p4_golden_rmd_arc(s->major, s->minor, &arc_major, &arc_minor);
    size_t entries = 0;
    for (uint32_t b = 0; b < scene->bone_count; ++b) {
        const P4GoldenModelNode *n = &m->nodes[scene->bones[b].node];
        P4GoldenFieldObject o;
        if (!p4_golden_p3_parse_name((const char *)m->bytes + n->name, n->name_size, &o)) continue;
        float t[3], e[3], rw[16];
        if (bone_translation_euler(m, scene->bones[b].node, t, e)) continue;
        FieldObject *grown = realloc(s->objects, (s->object_count + 1) * sizeof *grown);
        if (!grown) return;
        s->objects = grown;
        FieldObject *f = &s->objects[s->object_count];
        memset(f, 0, sizeof *f);
        f->o = o;
        p4_golden_p3_pose(t, e, rw);
        f->frame = RwFrameCreate();
        if (!f->frame) return;
        func_003e9cb0(f->frame, rw, 0);
        RwFrameAddChild(root, f->frame);
        if (p4_golden_field_object_entry(&o, &f->entry_type, &f->entry_flags)) {
            f->has_entry = 1;
            f->entry_flags |= 1;    /* animated objects are held static: the Golden motion route into the PS2 object animation is not built (labelled stage-A deviation) */
            if (o.type == 0) snprintf(f->key, sizeof f->key, "FIELD/OBJ/F%03u_%03u/M%03u_%03u.AMD", arc_major, arc_minor, model_major, (unsigned)o.id);
            else snprintf(f->key, sizeof f->key, "FIELD/GRMD/FOBJ%03u.AMD", (unsigned)o.id);
            ++entries;
        }
        ++s->object_count;
    }
    fprintf(stderr, "Golden field objects f%03u_%03u: %zu placed objects, %zu with a model entry%c", s->major, s->minor, s->object_count, entries, 10);
}
int p4_golden_game_field_objects(void *resource)
{
    FieldScenery *s = sceneries;
    while (s && s->resource != resource) s = s->next;
    if (!s) return 0;
    uint8_t *res = resource;
    uint32_t count;
    memcpy(&count, res + 0x11C, 4);
    for (size_t i = 0; i < s->object_count; ++i) {
        FieldObject *f = &s->objects[i];
        if (!f->has_entry) continue;
        if (count >= 96) { fprintf(stderr, "Golden field objects f%03u_%03u: more than 96 entries, the rest are dropped%c", s->major, s->minor, 10); break; }
        /* A model the native path cannot build is skipped here: the model manager's own load refuses fatally, and a field object is not worth that. */
        char error[256] = "";
        int previous = p4_golden_model_ignore_effect_adjuncts(1);
        void *probe = p4_golden_model_load_ingame(f->key, error, sizeof error);
        p4_golden_model_ignore_effect_adjuncts(previous);
        if (!probe) {
            fprintf(stderr, "Golden field objects f%03u_%03u: Resid %u (%s) has no native model (%s); skipped%c", s->major, s->minor, (unsigned)f->o.resid, f->key,
                    error[0] ? error : "not served", 10);
            continue;
        }
        p4_golden_model_destroy(probe);
        extern void *mdlCreateModelObjectFromData(uint32_t type, uint16_t id, void *path, uint32_t flags);
        void *model = mdlCreateModelObjectFromData(4, f->entry_type == 2 ? (uint16_t)(f->o.id + 0x3E8) : f->o.id, P4_G2H(p4_gport_str(f->key)), 0);
        if (!model) continue;
        { GameModel *door = find(model); if (door) door->door = (f->o.flags & 2u) ? 2 : (f->o.flags & 1u) ? 1 : 0; }
        uint8_t *e = res + 0x120 + 0x18 * (size_t)count;
        uint32_t frame = P4_H2G(f->frame), mdl = P4_H2G(model);
        uint16_t v;
        memset(e, 0, 0x18);
        v = f->entry_type; memcpy(e, &v, 2);
        v = f->entry_flags; memcpy(e + 2, &v, 2);
        v = f->o.resid; memcpy(e + 4, &v, 2);
        memcpy(e + 8, &frame, 4); memcpy(e + 12, &mdl, 4);
        ++count;
    }
    memcpy(res + 0x11C, &count, 4);
    return 1;
}
uint32_t p4_golden_game_field_frame_for_id(const void *resource, int32_t entry_id, int32_t *flags_out)
{
    const FieldScenery *s = sceneries;
    while (s && s->resource != resource) s = s->next;
    if (!s) return 0;
    for (size_t i = 0; i < s->object_count; ++i) {
        const FieldObject *f = &s->objects[i];
        if (f->o.resid != (uint16_t)entry_id) continue;
        if (flags_out) *flags_out = (f->o.flags & (2u | 0x200000u)) ? 1 : 0;
        return P4_H2G(f->frame);
    }
    return 0;
}
void *p4_golden_game_field_scenery(void *resource)
{
    if (!p4_golden_game_models_active() || !resource) return NULL;
    for (const FieldScenery *s = sceneries; s; s = s->next)
        if (s->resource == resource) {
            static unsigned logged;
            if (logged < 8) { ++logged; fprintf(stderr, "Golden field scenery f%03u_%03u: the resource already owns its native model; none installed again (the main clump slot is empty)%c", (unsigned)s->major, (unsigned)s->minor, 10); }
            return NULL;
        }
    uint16_t major, minor;
    memcpy(&major, (const uint8_t *)resource + 4, 2); memcpy(&minor, (const uint8_t *)resource + 6, 2);
    char key[40], error[256] = "";
    snprintf(key, sizeof key, "FIELD/MODEL/F%03u_%03u.AMD", (unsigned)major % 1000u, (unsigned)minor % 1000u);
    /* Field scenery is built without its EFFECT_* adjuncts (water/tree/lamp effects; the native effect path is M8f): labelled stage-A deviation */
    int previous_ignore = p4_golden_model_ignore_effect_adjuncts(1);
    int previous_space = p4_golden_model_ps2_space(1);
    void *clump = p4_golden_model_load_ingame(key, error, sizeof error);
    /* A dungeon floor's pieces (majors 40..49, minor = piece number) live as members fNNN_PPP.AMD of the floor's model arcs fNNN_000/001/002.arc (route form Fnnn_ppp_k.AMD, k = arc minor) */
    for (unsigned arc = 0; !clump && major >= 40 && major <= 49 && arc < 3; ++arc) {
        snprintf(key, sizeof key, "FIELD/MODEL/F%03u_%03u_%u.AMD", (unsigned)major, (unsigned)minor % 1000u, arc);
        error[0] = 0;
        clump = p4_golden_model_load_ingame(key, error, sizeof error);
    }
    p4_golden_model_ps2_space(previous_space);
    p4_golden_model_ignore_effect_adjuncts(previous_ignore);
    if (!clump) {
        fprintf(stderr, "Golden field scenery f%03u_%03u: no native model (%s); the field stays without scenery (labelled stage-A deviation)%c", (unsigned)major, (unsigned)minor,
                error[0] ? error : "not served", 10);
        return NULL;
    }
    FieldScenery *s = calloc(1, sizeof *s);
    if (!s) { p4_golden_model_destroy(clump); return NULL; }
    s->resource = resource; s->clump = clump; s->major = major; s->minor = minor; s->next = sceneries; sceneries = s;
    /* The field's collision volume (hNNN_MMM.AMD: the atari_NN parts, same space as the scenery) is the resource's main clump slot, as the dungeon parts' hit volume is; a field without one has no collision */
    {
        char hkey[40], herror[256] = "";
        snprintf(hkey, sizeof hkey, "FIELD/MODEL/H%03u_%03u.AMD", (unsigned)major % 1000u, (unsigned)minor % 1000u);
        int hprev = p4_golden_model_ignore_effect_adjuncts(1), hspace = p4_golden_model_ps2_space(1);
        if (major < 40 || major > 59) s->hit = p4_golden_model_load_ingame(hkey, herror, sizeof herror);
        /* a dungeon part: hNNN_PPP.AMD sits in the same one of the floor's three arcs as the part's scenery */
        for (unsigned arc = 0; !s->hit && major >= 40 && major <= 59 && arc < 3; ++arc) {
            snprintf(hkey, sizeof hkey, "FIELD/MODEL/H%03u_%03u_%u.AMD", (unsigned)major, (unsigned)minor % 1000u, arc);
            herror[0] = 0;
            s->hit = p4_golden_model_load_ingame(hkey, herror, sizeof herror);
        }
        p4_golden_model_ps2_space(hspace);
        p4_golden_model_ignore_effect_adjuncts(hprev);
        fprintf(stderr, "Golden field hit volume f%03u_%03u: %s%s%s%c", major, minor, s->hit ? "native collision clump installed" : "none (", s->hit ? "" : (herror[0] ? herror : "not served"), s->hit ? "" : "); the field has no collision", 10);
    }
    build_field_objects(s);
    fprintf(stderr, "Golden field scenery f%03u_%03u: native model installed as the main scenery clump%c", (unsigned)major, (unsigned)minor, 10);
    return clump;
}
/* FldStepRefreshBandResVisibility asks whether a field model's clump carries the RenderWare user data per4DungeonDoor (kind 1: play the open request when the cell opens) or per4DungeonDoorCollis (kind 2:
 * switch the collision off): a native Golden door object (the bones named ..._door and ..._door_atari) answers yes, so a closed door opens when its cell does (the open motion itself is the no-op of every
 * in-game model: the door keeps its closed pose, stage-A deviation pending U08), instead of blocking the corridor for good. `model` is the guest address of the model object. */
int p4_golden_game_door_model(int32_t model, int kind)
{
    if (!p4_golden_game_models_active() || model <= 0) return 0;
    const GameModel *r = find(P4_G2H((uint32_t)model));
    if (r && r->door) {
        static int traced; static const char *on;
        if (!on) on = getenv("P4PC_DOOR_TRACE") ? "1" : "0";
        if (on[0] == '1' && traced < 40 && r->door == kind) fprintf(stderr, "Golden door query: model %08x kind %d%c", (unsigned)model, kind, 10), traced++;
    }
    return r && r->door == kind;
}
void *p4_golden_game_field_hit(const void *resource)
{
    for (const FieldScenery *s = sceneries; s; s = s->next)
        if (s->resource == resource) return s->hit;
    return NULL;
}
uint32_t p4_golden_game_field_hit_slot(const void *resource)
{
    void *hit = p4_golden_game_field_hit(resource);
    return hit ? P4_H2G(hit) : 0u;
}
/* The guest's script/message pool (sdkMalloc.c poolAlloc, set up once at boot by the kernel init): 0x62000 bytes on the PS2, enough for its field scripts; Golden's are up to 200 KB each
 * and the pool held the field script, the event scripts and the message banks together, so Golden mode asks for 4 MiB (hook in config/mirror_fixes.txt). */
unsigned p4_golden_pool_bytes(void)
{
    return p4_game_mode() == P4_GAME_MODE_GOLDEN ? 0x400000u : 0x62000u;
}
int p4_golden_game_field_scenery_owned(const void *resource)
{
    for (const FieldScenery *s = sceneries; s; s = s->next)
        if (s->resource == resource) return 1;
    return 0;
}
void p4_golden_game_field_scenery_release(void *resource)
{
    FieldScenery **slot = &sceneries;
    while (*slot && (*slot)->resource != resource) slot = &(*slot)->next;
    if (!*slot) return;
    FieldScenery *s = *slot; *slot = s->next;
    put_pointer(resource, 8, NULL);
    if (s->hit) p4_golden_model_destroy(s->hit);
    p4_golden_model_destroy(s->clump);
    free(s->objects);
    free(s);
}
int p4_golden_game_model_inert(void *model)
{
    GameModel *r = find(model);
    return r && r->inert;
}
int p4_golden_game_model_inert_motion(void *model, int animation)
{
    GameModel *r = find(model);
    if (!r || !r->inert) return 0;
    if (animation == 2 && r->hold_pose && r->published) {
        char error[160] = "";
        clip_stop(r);
        r->clip_seconds = 0.0;
        if (p4_golden_model_play_physical(r->clump, 0, 1, 0.0, 0, error, sizeof error)) {
            fprintf(stderr, "Golden title model: the reaction clip cannot start (%s)%c", error, 10);
            return 1;
        }
        r->clip_alarm = p4pc_set_alarm(CLIP_TICK_US, clip_tick, r);
        if (r->clip_alarm < 0) r->clip_alarm = 0;
    }
    return 1;
}
/* Stage A (labelled deviation, specs title-bin / M8c3 U08 and U09): an in-game Golden model has no producer for the PS2 motion ids (the record-to-clip route is
 * open) and no helper/node namespace for the PS2 traversal indices, so its motion requests change nothing (the model keeps its bind pose) and its node
 * lookups answer "not found"; each distinct request is logged (a bounded number of lines). 0 for a model this module does not own. */
int p4_golden_game_model_motion_noop(void *model, int animation)
{
    static unsigned logged;
    if (!find(model)) return 0;
    if (logged < 48) { ++logged; fprintf(stderr, "Golden model: animation request %d on an in-game model is a no-op, static pose (stage-A deviation: pending U08)%c", animation, 10); }
    return 1;
}
int p4_golden_game_model_node_missing(void *model)
{
    static unsigned logged;
    if (!find(model)) return 0;
    if (logged < 16) { ++logged; fprintf(stderr, "Golden model: a PS2 node/helper lookup on an in-game model answers not found (stage-A deviation: pending U09)%c", 10); }
    return 1;
}
