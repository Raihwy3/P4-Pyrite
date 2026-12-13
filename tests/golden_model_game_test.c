/* Production name/cache/publication bridge with synthetic RW/VFS boundaries.
 * Decoder/scene/image vectors separately exercise the real parser and renderer adapter. */
#include "p4pc/golden_model_game.h"
#include "p4pc/golden_model.h"
#include "p4pc/game_mode.h"
#include "p4pc/guest.h"
#include "p4pc/frame_alarm_seam.h"
#include "../src/platform/files/vfs.h"
#include "guest_test.h"
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

static P4GameMode mode=P4_GAME_MODE_GOLDEN;
static jmp_buf failure;
static char refused[256], loaded_path[768];
static unsigned loads, clones, destroys, cancels, auxiliary_frees, vfs_opens;
static uint8_t definition[1508];
static void *clumps[32];
static struct { uint32_t (*fn)(int32_t,void *); void *arg; } alarms[32];
P4GameMode p4_game_mode(void) { return mode; }
_Noreturn void p4_game_table_admission_golden_fail(const char *reason,int result)
{ (void)result; snprintf(refused,sizeof refused,"%s",reason); longjmp(failure,1); }
int32_t p4pc_set_frame_boundary_alarm(uint32_t (*fn)(int32_t,void *),void *arg)
{
    for (int i=1;i<32;++i) if (!alarms[i].fn) { alarms[i].fn=fn; alarms[i].arg=arg; return i; }
    return -1;
}
static struct { uint32_t (*fn)(int32_t,void *); void *arg; } timers[8];   /* repeating alarms (ids 100+): the title clip time driver */
int32_t p4pc_set_alarm(uint32_t us,uint32_t (*fn)(int32_t,void *),void *arg)
{
    assert(us==16667);
    for (int i=1;i<8;++i) if (!timers[i].fn) { timers[i].fn=fn; timers[i].arg=arg; return 100+i; }
    return -1;
}
int32_t p4pc_cancel_alarm(int32_t id)
{
    if (id>=100) { assert(timers[id-100].fn); timers[id-100].fn=NULL; ++cancels; return 0; }
    assert(id>0 && id<32 && alarms[id].fn); alarms[id].fn=NULL; ++cancels; return 0;
}
static unsigned timers_active(void) { unsigned n=0; for (int i=1;i<8;++i) n+=timers[i].fn!=NULL; return n; }
static uint32_t fire_timer(int slot)   /* the kernel's alarm service: a handler that returns 0 is done and its alarm is freed */
{
    assert(timers[slot].fn);
    uint32_t again=timers[slot].fn(100+slot,timers[slot].arg);
    if (!again && timers[slot].fn) timers[slot].fn=NULL;
    return again;
}
static void frame(void)
{
    for (int i=1;i<32;++i) if (alarms[i].fn) {
        uint32_t (*fn)(int32_t,void *)=alarms[i].fn; void *arg=alarms[i].arg;
        alarms[i].fn=NULL; assert(!fn(i,arg));
    }
}
static void *scenery_clump; static int scenery_missing; static const char *scenery_only;   /* only this key is served when set */
static void *hit_clump; static unsigned hit_loads; static char hit_path[48];            /* the field collision volume (FIELD/MODEL/Hnnn_mmm.AMD): NULL = not served */
const P4GoldenModelScene *p4_golden_model_scene_of(void *clump) { (void)clump; return NULL; }   /* the scenery here is a stub clump: no P3FieldPos bones, so no field objects */
void *RwFrameCreate(void) { return NULL; }
void *RwFrameAddChild(void *parent,void *child) { (void)parent; return child; }
void *func_003e9cb0(void *frame,const void *matrix,int32_t combine) { (void)matrix; (void)combine; return frame; }
void *mdlCreateModelObjectFromData(uint32_t type,uint16_t id,void *path,uint32_t flags) { (void)type; (void)id; (void)path; (void)flags; return NULL; }
static int ignore_effects_now, ignore_effects_seen;   /* the field scenery load runs with the effect adjuncts skipped, and restores the switch */
static int ps2_space_now, ps2_space_seen;   /* the field scenery and its hit volume are built in the PS2 field space, and the switch is restored */
int p4_golden_model_ps2_space(int on) { int previous=ps2_space_now; ps2_space_now=on!=0; return previous; }
int p4_golden_model_ignore_effect_adjuncts(int ignore) { int previous=ignore_effects_now; ignore_effects_now=ignore!=0; return previous; }
void *p4_golden_model_load_ingame(const char *path,char *error,size_t capacity)
{
    if (!strncmp(path,"FIELD/MODEL/H",13)) { ++hit_loads; if (ps2_space_now) ps2_space_seen=1; snprintf(hit_path,sizeof hit_path,"%s",path); if (!hit_clump) { snprintf(error,capacity,"not served"); return NULL; } return hit_clump; }
    if (!strncmp(path,"FIELD/MODEL/",12)) {
        snprintf(loaded_path,sizeof loaded_path,"%s",path); ++loads; if (ignore_effects_now) ignore_effects_seen=1; if (ps2_space_now) ps2_space_seen=1;
        if (scenery_missing || (scenery_only && strcmp(path,scenery_only))) { snprintf(error,capacity,"not served"); return NULL; }
        return scenery_clump;
    }
    (void)error; (void)capacity;
    snprintf(loaded_path,sizeof loaded_path,"%s",path);
    void *p=clumps[loads+clones]; ++loads; return p;
}
static unsigned memory_loads; static uint8_t memory_seen[16];
void *p4_golden_model_load_memory(const uint8_t *bytes,size_t size,char *error,size_t capacity)
{
    (void)error; (void)capacity; assert(size==16); memcpy(memory_seen,bytes,16); ++memory_loads;
    return clumps[27];
}
void *p4_golden_model_clone(void *source,char *error,size_t capacity)
{
    (void)error; (void)capacity; assert(source);
    void *p=clumps[loads+clones]; ++clones; return p;
}
void p4_golden_model_destroy(void *clump) { assert(clump); ++destroys; }
void mdlFreeAuxBlock(void *model)
{ uint32_t zero=0; memcpy((uint8_t *)model+0x30c,&zero,4); ++auxiliary_frees; }
static const uint8_t base_source[]={'A','M','D',0,1,2,3,4,5,6,7,8,9,10,11,12};
static uint8_t title_source[8][16];
static int open_kind;   /* 0 npc definition, 1 field base, 2..9 the title characters */
static int play_calls, play_fail;
static double played_seconds;
int p4_golden_model_play_physical(void *clump,uint32_t model_ordinal,uint32_t physical,double seconds,int loop,char *error,size_t capacity)
{
    assert(clump && model_ordinal==0 && physical==1 && !loop); played_seconds=seconds; ++play_calls;
    if (play_fail) { snprintf(error,capacity,"no clip"); return -1; }
    return 0;
}
int vfs_open(const char *path,int flags)
{
    assert(!flags); ++vfs_opens;
    if (!strcmp(path,"field/base.RMD")) { open_kind=1; return 1; }
    if (!strncmp(path,"title/model/tc0",15) && path[15]>='1' && path[15]<='8' && !strcmp(path+16,".RMD")) { open_kind=2+(path[15]-'1'); return 1; }
    assert(!strcmp(path,"event/npc_def.dat")); open_kind=0; return 1;
}
static const uint8_t *open_bytes(size_t *size)
{
    if (open_kind==1) { *size=sizeof base_source; return base_source; }
    if (open_kind>=2) { *size=sizeof title_source[0]; return title_source[open_kind-2]; }
    *size=sizeof definition; return definition;
}
long long vfs_seek(int fd,long long offset,int whence)
{
    size_t size; assert(fd==1); open_bytes(&size);
    assert(!offset); return whence==2 ? (long long)size : 0;
}
int vfs_origin(int fd,P4VfsOrigin *origin)
{ assert(fd==1); memset(origin,0,sizeof *origin); origin->kind=P4_VFS_GOLDEN; return 0; }
int vfs_read(int fd,void *bytes,int size)
{
    size_t have; const uint8_t *source=open_bytes(&have);
    assert(fd==1 && size==(int)have); memcpy(bytes,source,(size_t)size); return size; }
int vfs_close(int fd) { assert(fd==1); return 0; }
static uint32_t clump_word(void *model) { uint32_t n; memcpy(&n,(uint8_t *)model+0xdc,4); return n; }
static void expect_name(uint32_t type,uint16_t id,int packed,const char *expected)
{
    char out[256],error[256];
    assert(!p4_golden_game_model_name(type,id,NULL,definition,sizeof definition,packed,out,sizeof out,error,sizeof error));
    assert(!strcmp(out,expected));
}
int main(void)
{
    assert(!p4t_guest_init());
    for (unsigned i=0;i<32;++i) clumps[i]=p4t_galloc(16,16);
    definition[4]=119; definition[5]=1; /* all 375 real-shape records, no matching mask */
    expect_name(2,0x111,1,"model/pack/em111.pac"); /* generic manager does not apply battle override */
    expect_name(0x10002,0x12,0,"model/enemy/em012.AMD");
    expect_name(3,0x123,1,"model/persona/ps123.AMD");
    expect_name(4,0xff01,1,"model/field/fc_255_01.AMD");
    expect_name(5,1001,1,"model/npc/n1001_0.AMD");
    expect_name(5,0xc50,0,"model/npc2/n3152_0.AMD");
    char out[256],error[256];
    unsigned before_opens=vfs_opens;
    strcpy(out,"untouched");
    /* stage A: the player model path uses the default costume state (no encounter, no costume suffix, not the special hero) */
    assert(p4_golden_game_model_path(0x10001,1,1,out)==1 && !strcmp(out,"model/pack/bc001.pac") && vfs_opens==before_opens);
    assert(p4_golden_game_model_name(1,1,NULL,NULL,0,1,out,sizeof out,error,sizeof error));
    assert(strstr(error,"pending:M11m-costume-calendar-state"));
    P4GoldenModelSelectors s={0}; s.character_ready=1; s.costume=3;
    assert(!p4_golden_game_model_name(1,7,&s,NULL,0,1,out,sizeof out,error,sizeof error));
    assert(!strcmp(out,"model/pack/bc007_c3.pac"));
    s.hero_special=1;
    assert(!p4_golden_game_model_name(1,1,&s,NULL,0,0,out,sizeof out,error,sizeof error));
    assert(!strcmp(out,"model/player/bc001_cff.AMD"));
    definition[8]=0xe9; definition[9]=3; definition[10]=1;
    assert(p4_golden_game_model_name(5,1001,NULL,definition,sizeof definition,0,out,sizeof out,error,sizeof error));
    assert(strstr(error,"pending:M11m-costume-calendar-state"));
    s.npc_has_f0=1; s.npc_f0=0;
    assert(!p4_golden_game_model_name(5,1001,&s,definition,sizeof definition,0,out,sizeof out,error,sizeof error));
    assert(!strcmp(out,"model/npc/n1001_1.AMD"));
    memset(definition+8,0,4);
    assert(p4_golden_game_model_path(3,0x12,1,out)==1 && !strcmp(out,"model/persona/ps012.AMD"));
    assert(p4_golden_game_model_path(5,1001,0,out)==1 && !strcmp(out,"model/npc/n1001_0.AMD"));
    void *a=p4t_galloc(0x310,16), *b=p4t_galloc(0x310,16), *c=p4t_galloc(0x310,16);
    p4_golden_game_model_begin(a,"model/enemy/em001.AMD");
    assert(!strcmp(loaded_path,"model/enemy/em001.AMD"));
    assert(!p4_golden_game_model_poll(a) && !clump_word(a));
    uint32_t auxiliary=P4_H2G(p4t_galloc(0x48,16));
    memcpy((uint8_t *)b+0x30c,&auxiliary,4);
    p4_golden_game_model_begin(b,"model/persona/ps012.AMD");
    p4_golden_game_model_release(b); assert(cancels==1 && destroys==1 && auxiliary_frees==1);
    frame(); assert(p4_golden_game_model_poll(a)==1 && clump_word(a)==P4_H2G(clumps[0]));
    p4_golden_game_model_copy(a,c);
    assert(clones==1 && clump_word(c)!=clump_word(a));
    p4_golden_game_model_release(a); assert(p4_golden_game_model_poll(c)==1);
    refused[0]=0;
    /* stage A: requests on an owned in-game model are consumed (no-op / not found), never forwarded to the PS2 engine; a model that is not owned runs the PS2 code */
    assert(p4_golden_game_model_node_missing(c)==1 && p4_golden_game_model_motion_noop(c,3)==1);
    assert(p4_golden_game_model_node_missing(&refused)==0 && p4_golden_game_model_motion_noop(&refused,3)==0);
    assert(!refused[0]);
    p4_golden_game_model_release(c); assert(destroys==3);
    p4_golden_game_model_release(c); assert(destroys==3); /* no double destruction */
    /* Memory pair: a byte-identical copy of the qualified Golden source builds the native model, anything else refuses by name. */
    {
        void *d=p4t_galloc(0x310,16), *e=p4t_galloc(0x310,16);
        uint8_t *memory=p4t_galloc(sizeof base_source,16);
        uint32_t pair[2]={P4_H2G(memory),(uint32_t)sizeof base_source};
        memcpy(memory,base_source,sizeof base_source);
        unsigned before_loads=loads;
        p4_golden_game_model_memory(d,pair);
        assert(loads==before_loads+1 && !strcmp(loaded_path,"field/base.RMD"));
        frame(); assert(p4_golden_game_model_poll(d)==1);
        assert(!p4_golden_game_model_inert(d));                                  /* the field base model is a real model */
        p4_golden_game_model_release(d);
        {   /* the stage-A title models (type 9, id 0xFF01) built from the same qualified memory are inert placeholders */
            void *f=p4t_galloc(0x310,16), *g=p4t_galloc(0x310,16);
            uint16_t type=9, id=0xff01;
            memcpy((uint8_t *)f+0xd4,&type,2); memcpy((uint8_t *)f+0xd6,&id,2);
            p4_golden_game_model_memory(f,pair);
            assert(p4_golden_game_model_inert(f) && !p4_golden_game_model_inert(a));
            frame(); assert(p4_golden_game_model_poll(f)==1);
            p4_golden_game_model_copy(f,g);
            assert(p4_golden_game_model_inert(g));
            p4_golden_game_model_release(f); p4_golden_game_model_release(g);
            assert(!p4_golden_game_model_inert(f));
        }
        {   /* the real Golden title characters: the memory equals the title route file, the model is built from it, requests are no-ops and frame 0 of its motion is held */
            for (unsigned k=0;k<8;++k) memset(title_source[k],0x40+(int)k,sizeof title_source[k]);
            void *h=p4t_galloc(0x310,16), *j=p4t_galloc(0x310,16);
            uint16_t type=9, id=0xff01;
            uint8_t *tmem=p4t_galloc(16,16);
            uint32_t tpair[2]={P4_H2G(tmem),16u};
            memcpy((uint8_t *)h+0xd4,&type,2); memcpy((uint8_t *)h+0xd6,&id,2);
            memcpy((uint8_t *)j+0xd4,&type,2); memcpy((uint8_t *)j+0xd6,&id,2);
            memcpy(tmem,title_source[2],16);                                              /* tc03 */
            unsigned loads_before=loads; play_calls=0; played_seconds=-1; play_fail=0;
            p4_golden_game_model_memory(h,tpair);
            assert(loads==loads_before+1 && !strcmp(loaded_path,"title/model/tc03.RMD"));
            assert(p4_golden_game_model_inert(h) && play_calls==1 && played_seconds==0.0);
            frame(); assert(p4_golden_game_model_poll(h)==1);
            p4_golden_game_model_copy(h,j);
            assert(p4_golden_game_model_inert(j) && play_calls==2);                       /* a cache copy holds the pose too */
            p4_golden_game_model_release(h); p4_golden_game_model_release(j);
            {   /* the reaction clip (animation id 2): frame 0 at the request, then one 1/60 s tick per alarm up to 20/30 s, last frame held; other requests are no-ops */
                unsigned saved=play_calls;
                p4_golden_game_model_memory(h,tpair); frame(); assert(p4_golden_game_model_poll(h)==1);
                assert(p4_golden_game_model_inert_motion(h,0)==1 && p4_golden_game_model_inert_motion(h,1)==1 && !timers_active());
                play_calls=0; played_seconds=-1;
                assert(p4_golden_game_model_inert_motion(h,2)==1 && timers_active()==1 && play_calls==1 && played_seconds==0.0);
                assert(fire_timer(1)==16667 && play_calls==2 && played_seconds>0.0166 && played_seconds<0.0167);
                for (int i=0;i<38;++i) assert(fire_timer(1)==16667);
                assert(played_seconds>0.65 && played_seconds<(20.0/30.0) && timers_active()==1);
                assert(fire_timer(1)==0 && played_seconds==20.0/30.0 && !timers_active());
                assert(p4_golden_game_model_inert_motion(h,2)==1 && timers_active()==1 && played_seconds==0.0);   /* a new request restarts it */
                p4_golden_game_model_release(h); assert(!timers_active());                                          /* release cancels the driver */
                assert(!p4_golden_game_model_inert_motion(h,2));                                                    /* not a Golden model any more */
                play_calls=(int)saved;
            }
            memcpy(tmem,title_source[7],16); play_fail=1;                                 /* tc08, a model without a motion: logged, still built */
            p4_golden_game_model_memory(h,tpair);
            assert(!strcmp(loaded_path,"title/model/tc08.RMD") && p4_golden_game_model_inert(h) && play_calls==3);
            frame(); p4_golden_game_model_release(h); play_fail=0;
            memcpy(tmem,base_source,16);                                                  /* the shadow models carry the field base: placeholder, no pose */
            p4_golden_game_model_memory(h,tpair);
            assert(!strcmp(loaded_path,"field/base.RMD") && p4_golden_game_model_inert(h) && play_calls==3);
            p4_golden_game_model_release(h);
        }
        unsigned loads_after_title=loads;                                                 /* the title block above built three models; a refused memory pair loads nothing */
        memory[7]^=1; refused[0]=0;
        if (!setjmp(failure)) { p4_golden_game_model_memory(e,pair); assert(0); }
        assert(strstr(refused,"pending:U12-model-memory-source") && loads==loads_after_title);
        pair[1]=4; refused[0]=0;
        if (!setjmp(failure)) { p4_golden_game_model_memory(e,pair); assert(0); }
        assert(strstr(refused,"pending:U12-model-memory-source") && loads==loads_after_title);
        {   /* a Golden AMD (CHNK) the guest holds: built as it is, the stub standing for p4_golden_model_load_memory */
            void *m=p4t_galloc(0x310,16);
            uint8_t *cmem=p4t_galloc(16,16);
            memcpy(cmem,"CHNK\1\0\0\0MODEL_DA",16);
            uint32_t cpair[2]={P4_H2G(cmem),16u};
            refused[0]=0;
            p4_golden_game_model_memory(m,cpair);
            assert(!refused[0] && memory_loads==1 && !memcmp(memory_seen,"CHNK",4) && loads==loads_after_title);
            frame(); assert(p4_golden_game_model_poll(m)==1);
            p4_golden_game_model_release(m);
        }
    }
    /* Field scenery: one native clump per field resource (majorId +4, minorId +6, main scenery slot +8), keyed by the resource, released before the resource is freed. */
    {
        uint8_t *resource=p4t_galloc(64,16), *other=p4t_galloc(64,16);
        memset(resource,0,64); memset(other,0,64);
        int16_t major=8, minor=3, major2=41, minor2=1; memcpy(resource+4,&major,2); memcpy(resource+6,&minor,2); memcpy(other+4,&major2,2); memcpy(other+6,&minor2,2);
        scenery_clump=clumps[31]; scenery_missing=0;
        unsigned loads_before=loads, destroys_before=destroys;
        assert(!p4_golden_game_field_scenery_owned(resource));
        assert(p4_golden_game_field_scenery(resource)==clumps[31] && !strcmp(loaded_path,"FIELD/MODEL/F008_003.AMD") && loads==loads_before+1);
        assert(ignore_effects_seen && !ignore_effects_now && ps2_space_seen && !ps2_space_now);
        assert(p4_golden_game_field_scenery_owned(resource) && !p4_golden_game_field_scenery_owned(other));
        assert(p4_golden_game_field_scenery(resource)==NULL && loads==loads_before+1);          /* a resource owns one clump */
        uint32_t guest=P4_H2G(clumps[31]); memcpy(resource+8,&guest,4);
        scenery_missing=1;
        assert(p4_golden_game_field_scenery(other)==NULL && !strcmp(loaded_path,"FIELD/MODEL/F041_001_2.AMD") && !p4_golden_game_field_scenery_owned(other));
        scenery_missing=0; scenery_clump=clumps[30]; scenery_only="FIELD/MODEL/F041_001_1.AMD";   /* a floor piece: the exact arc, then the floor's arcs 0, 1 */
        unsigned probes_before=loads;
        assert(p4_golden_game_field_scenery(other)==clumps[30] && p4_golden_game_field_scenery_owned(other) && loads==probes_before+3 && !strcmp(loaded_path,"FIELD/MODEL/F041_001_1.AMD"));
        scenery_only=NULL;
        p4_golden_game_field_scenery_release(resource);
        uint32_t slot; memcpy(&slot,resource+8,4);
        assert(slot==0 && !p4_golden_game_field_scenery_owned(resource) && p4_golden_game_field_scenery_owned(other) && destroys==destroys_before+1);
        p4_golden_game_field_scenery_release(resource);                                         /* unknown resource: nothing */
        p4_golden_game_field_scenery_release(other);
        assert(destroys==destroys_before+2);
        /* the collision volume: loaded next to the scenery (a field: hNNN_MMM.AMD; a floor piece: hNNN_PPP in the floor's three arcs), handed out by the resource, destroyed with the scenery */
        assert(hit_loads==4 && !strcmp(hit_path,"FIELD/MODEL/H041_001_2.AMD") && p4_golden_game_field_hit(resource)==NULL);   /* the first field (H008_003) found none, the floor piece probed its three arcs */
        uint8_t *third=p4t_galloc(64,16); memset(third,0,64);
        int16_t major3=8, minor3=2; memcpy(third+4,&major3,2); memcpy(third+6,&minor3,2);
        scenery_clump=clumps[28]; hit_clump=clumps[29];
        unsigned destroys_hit=destroys;
        assert(p4_golden_game_field_scenery(third)==clumps[28] && p4_golden_game_field_hit(third)==clumps[29] && hit_loads==5 && !strcmp(hit_path,"FIELD/MODEL/H008_002.AMD"));
        assert(p4_golden_game_field_hit(other)==NULL);
        p4_golden_game_field_scenery_release(third);
        assert(destroys==destroys_hit+2 && p4_golden_game_field_hit(third)==NULL);
    }
    mode=P4_GAME_MODE_PS2;
    assert(p4_golden_game_field_scenery(NULL)==NULL);
    unsigned before=loads; p4_golden_game_model_begin(a,"never-read"); assert(loads==before);
    puts("Golden production model selectors/cache/publication/lifetime vectors passed");
    return 0;
}
