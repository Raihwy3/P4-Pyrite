#include "p4pc/golden_resources.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static P4GoldenResourceRoute route(P4GoldenResourceIdentity *i,const char *expected)
{
    P4GoldenResourceRoute r; char why[256];
    assert(!p4_golden_resource_route(i,&r,why,sizeof why));
    assert(!strcmp(r.chain,expected));
    return r;
}
static void put16(uint8_t *p,unsigned v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
int main(void)
{
    P4GoldenResourceIdentity i={0}; P4GoldenResourceRoute r; char why[256];
    for (unsigned n=0;n<P4_GR_CLASS_COUNT;++n) assert(p4_golden_resource_class_name((P4GoldenResourceClass)n));
    assert(!p4_golden_resource_class_name(P4_GR_CLASS_COUNT));
    i.resource_class=P4_GR_EVENT_POLYMOVIE;i.id=826;i.subscene=21;i.kind=1;
    route(&i,"event/e820/E826_021.PM1"); /* deliberately no E862 alias */
    i.kind=4;route(&i,"event/e820/E826_021.PAK");
    i.resource_class=P4_GR_EVENT_SCRIPT;i.id=123;i.subscene=4;i.operation=2;i.matching_record=1;i.letter=2;
    route(&i,"event_data/script/E123_004C.bf");
    i.operation=1;assert(p4_golden_resource_route(&i,&r,why,sizeof why)==1);
    i.resource_class=P4_GR_FIELD_SCRIPT;i.id=130;route(&i,"field/script/comu130.bf");
    i.id=131;assert(p4_golden_resource_route(&i,&r,why,sizeof why)==1);
    i.resource_class=P4_GR_FIELD_GRMD;i.id=7;i.kind=0;route(&i,"field/grmd/dobj007.AMD");
    i.kind=1;i.group=-1;route(&i,"field/grmd/fobj007.AMD");
    i.group=8;route(&i,"field/rmd/m008_007.AMD");
    i.resource_class=P4_GR_BATTLE_BOSS;i.id=0x215;route(&i,"battle/boss/e215.bin");
    i.resource_class=P4_GR_SKILL_EFFECTS;i.id=0x1ab;i.flags=0;i.work_flags=0;route(&i,"skill/1AB.pac");
    i.work_flags=1;route(&i,"skill/1AB.ACB");
    i.flags=1;assert(p4_golden_resource_route(&i,&r,why,sizeof why)==1);
    i.resource_class=P4_GR_MINIMAP;i.kind=0;route(&i,"init_free.bin::smap/i_mini_map01x2.spr");
    i.kind=1;route(&i,"init_free.bin::smap/symbol/smap_p.tmx");
    i.kind=2;route(&i,"field/fld_smap.bin");
    i.resource_class=P4_GR_STAFF;route(&i,"oped/p4gstaff.bin");
    i.resource_class=P4_GR_EFFECTS;i.kind=0;route(&i,"init_free.bin::system/effect/effpack.bin");
    i.kind=1;route(&i,"init_free.bin::battle/effect/z0.tmx");
    i.kind=2;i.id=21;route(&i,"init_free.bin::system/effect/effpack.bin::GENERAL_21.tmx");
    i.resource_class=P4_GR_FACILITY;strcpy(i.logical_name,"facility/same.spr");strcpy(i.parent_arc,"facility/cmbroot.arc");
    route(&i,"facility/cmbroot.arc::same.spr");
    strcpy(i.parent_arc,"facility/cmbpslist.arc");route(&i,"facility/cmbpslist.arc::same.spr");
    strcpy(i.parent_arc,"facility/../same.arc");assert(p4_golden_resource_route(&i,&r,why,sizeof why)==-1);
    i.resource_class=P4_GR_MODEL_FIELD;i.id=0x0100;route(&i,"model/field/fc_01_00.AMD");
    i.resource_class=P4_GR_MODEL_NPC;i.id=0xc50;i.variant=6;i.npc_variant_ready=1;route(&i,"model/npc2/n3152_6.AMD");
    i.id=0xc4f;i.variant=0;route(&i,"model/npc/n3151_0.AMD");
    i.npc_variant_ready=0;assert(p4_golden_resource_route(&i,&r,why,sizeof why)==-1);
    i.resource_class=P4_GR_BATTLE_ROOT;assert(p4_golden_resource_route(&i,&r,why,sizeof why)==-1);
    i.resource_class=P4_GR_AUDIO_BGM;i.variant=0;i.cue=60;i.channel=0;
    r=route(&i,"sound/adx2/bgm/snd00_bgm.acb");assert(r.audio&&r.bank==0&&r.cue==60&&r.channel==0);
    assert(!strcmp(r.companion,"sound/adx2/bgm/snd00_bgm.awb"));
    i.resource_class=P4_GR_AUDIO_ENV;i.channel=3;i.cue=380;route(&i,"sound/adx2/bgm/snd00_bgm.acb");
    i.resource_class=P4_GR_AUDIO_EVENT;i.kind=0;i.cue=125;i.variant=21;
    r=route(&i,"sound/adx2/bgm_en/snd00_bgm.acb");assert(r.cue==1125); /* actual dammy_3 graph, not silence */
    i.resource_class=P4_GR_AUDIO_BATTLE;i.kind=0;i.cue=900;
    r=route(&i,"sound/adx2/bgm_en/snd00_bgm.acb");assert(r.cue==1900);
    i.kind=1;i.id=0x215;r=route(&i,"sound/adx2/bgm_en/snd00_bgm.acb");assert(r.cue==1916&&r.channel==2);
    i.id=0x209;assert(p4_golden_resource_route(&i,&r,why,sizeof why)==1);
    i.resource_class=P4_GR_AUDIO_COMMON;i.family=1;i.sequence=5;i.id=7;
    r=route(&i,"sound/adx2/comse/snd04_comse.acb");assert(r.cue==20507&&r.bank==4&&r.channel==4);
    i.id=8;r=route(&i,"sound/adx2/comse/snd04_comse.acb");assert(r.cue==20508);
    i.family=2;assert(p4_golden_resource_route(&i,&r,why,sizeof why)==1);
    P4GoldenAudioBankState ready={1,0,1}, absent={0,0,0}, nocue={1,0,0}, awb={1,1,0};
    assert(p4_golden_audio_partner(0,0,ready,ready)==0);
    assert(p4_golden_audio_partner(0,7,ready,ready)==21);
    assert(p4_golden_audio_partner(13,7,ready,nocue)==13);
    assert(p4_golden_audio_partner(13,7,ready,awb)==17);
    assert(p4_golden_audio_partner(13,7,absent,awb)==13);
    unsigned accepted=0;uint32_t cue=0;
    for (unsigned id=0;id<=0xffffu;++id) {
        int found=p4_golden_boss_end_cue((uint16_t)id,&cue);
        if (!found) { ++accepted;assert(id>=0x200&&id<=0x215); }
    }
    assert(accepted==11);
    assert(p4_golden_npc_flags(72,275,1)==7);
    assert(!(p4_golden_npc_flags(-1,-1,0)&5u));
    assert(p4_golden_npc_flags(0xc0,335,0)==1);
    assert(p4_golden_npc_field_context(6,15)&&!p4_golden_npc_field_context(6,16));
    assert(p4_golden_npc_field_context(18,3)&&!p4_golden_npc_field_context(3,18));
    uint8_t def[16]={0,0,0,0,2,0,0,0};put16(def+8,7);put16(def+10,63);put16(def+12,7);put16(def+14,5);
    P4GoldenNpcSelectors s={0,0,0,1,0,0};uint32_t v=99;
    assert(!p4_golden_npc_variant(def,sizeof def,7,&s,&v)&&v==1);
    s.f0=2;assert(!p4_golden_npc_variant(def,sizeof def,7,&s,&v)&&v==2);
    s.f0=1;assert(p4_golden_npc_variant(def,sizeof def,7,&s,&v)==-1);
    s.has_f1=1;s.f1=4;assert(p4_golden_npc_variant(def,sizeof def,7,&s,&v)==-1);
    s.has_context=1;s.context=1;assert(!p4_golden_npc_variant(def,sizeof def,7,&s,&v)&&v==5);
    s.context=0;s.f0=3;assert(!p4_golden_npc_variant(def,sizeof def,7,&s,&v)&&v==4);
    put16(def+10,0x8000);assert(!p4_golden_npc_variant(def,sizeof def,7,NULL,&v)&&v==0);
    assert(!p4_golden_npc_variant(def,sizeof def,99,NULL,&v)&&v==0);
    assert(p4_golden_npc_variant(NULL,0,7,&s,&v)==-1);
    def[4]=3;assert(p4_golden_npc_variant(def,sizeof def,7,&s,&v)==-1);
    puts("18 Golden route classes: explicit identities, exact NPC selectors, 11 boss cues, no legacy aliases");
    return 0;
}
