/* Synthetic wire vectors only: no source-text pins or retail payload. */
#include "p4pc/golden_effect.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define NONE P4_GOLDEN_EFFECT_NONE
static uint8_t b[16384];
static void w16(uint8_t *p, uint32_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static void w32(uint8_t *p, uint32_t v) { w16(p,v); w16(p+2,v>>16); }
static P4GoldenEffect parse(enum P4GoldenEffectFormat f, size_t n) {
    P4GoldenEffect e={0}; char error[256];
    int rc=p4_golden_effect_parse(b,n,f,"synthetic::effect",&e,error,sizeof error);
    if (rc) fprintf(stderr,"%s\n",error);
    assert(!rc); assert(e.bytes!=b && !memcmp(e.bytes,b,n)); return e;
}
static void reject(enum P4GoldenEffectFormat f, size_t n, const char *reason) {
    P4GoldenEffect e={0}; char error[256];
    assert(p4_golden_effect_parse(b,n,f,"synthetic::effect",&e,error,sizeof error));
    assert(!e.bytes && !e.nodes && !e.count);
    assert(strstr(error,"synthetic::effect +0x"));
    if (reason) assert(strstr(error,reason));
}
static uint32_t find(const P4GoldenEffect *e, uint32_t kind, unsigned ordinal) {
    for (uint32_t i=0; i<e->count; ++i) if (e->nodes[i].kind==kind && !ordinal--) return i;
    return NONE;
}
static uint32_t make_epl(void) {
    memset(b,0,sizeof b); w32(b+128,3); w32(b+136,144);
    w32(b+144+144,720); /* part0 descriptor offset, EPL-relative */
    w32(b+336+144,0); w32(b+336+152,3); /* bit0 wins over sharing */
    w32(b+528+144,772); w32(b+528+148,1); w32(b+528+152,2);
    w32(b+720,210); w16(b+724,1); w16(b+732,2);
    w32(b+736,44); w32(b+740,4); w16(b+748,4); w32(b+752,48); w32(b+756,4);
    w32(b+764,0x11223344); w32(b+768,0xAABBCCDD);
    w32(b+772,220); w16(b+776,32); w32(b+788,44); w32(b+792,4);
    return 820;
}
static void epl_vectors(void) {
    uint32_t n=make_epl(); P4GoldenEffect e=parse(P4_GE_EPL,n); P4GoldenEffectCounts c;
    p4_golden_effect_counts(&e,&c);
    assert(c.epls==1 && c.parts==3 && c.descriptors==2 && c.clones==1 && c.shared_adjuncts==1);
    uint32_t clone=find(&e,P4_GE_PART,1), shared=find(&e,P4_GE_PART,2);
    assert(e.nodes[clone].reference==144 && e.nodes[shared].reference==336);
    assert(e.nodes[clone].first==NONE && e.nodes[shared].first!=NONE);
    P4GoldenEffectDescriptor d;
    assert(!p4_golden_effect_descriptor(&e,find(&e,P4_GE_DESCRIPTOR,0),&d));
    assert(d.version==210 && d.kind==1 && d.subtype==2 && d.primary.offset==764 && d.adjunct.offset==768);
    assert(p4_golden_effect_descriptor(&e,clone,&d));
    b[764]=0; assert(e.bytes[764]==0x44); p4_golden_effect_free(&e); assert(!e.bytes && !e.count);
    make_epl(); w32(b+336+144,1); reject(P4_GE_EPL,n,"clone");
    make_epl(); w32(b+528+148,2); reject(P4_GE_EPL,n,"sharing");
    make_epl(); w32(b+772+32,44); reject(P4_GE_EPL,n,"own adjunct");
    make_epl(); w32(b+720+24,1); reject(P4_GE_EPL,n,"pointer marker");
    make_epl(); w32(b+128,UINT32_MAX); reject(P4_GE_EPL,n,"count");
    make_epl(); w32(b+136,UINT32_MAX); reject(P4_GE_EPL,n,"bound");
    make_epl(); w32(b+140,1); reject(P4_GE_EPL,n,"linked-list");
    make_epl(); for (uint32_t i=0;i<n;++i) reject(P4_GE_EPL,i,NULL);
    memset(b,0,sizeof b);
    for (unsigned i=0;i<66;++i) {
        uint8_t *p=b+i*44; w32(p,210); w16(p+4,1); w16(p+28,5);
        w32(p+32,44); w32(p+36,(66-i-1)*44);
    }
    w32(b+65*44+32,0); reject(P4_GE_EP,66*44,"nesting");
    memset(b,0,sizeof b); w32(b,210); w16(b+4,33);
    e=parse(P4_GE_EP,44); assert(e.nodes[0].type==33); p4_golden_effect_free(&e);
    w32(b+16,UINT32_MAX); w32(b+20,8); reject(P4_GE_EP,44,"bound");
    memset(b,0,sizeof b); w32(b,200); w16(b+4,8);
    e=parse(P4_GE_EP,44); p4_golden_effect_free(&e); /* Historical framing is NOT render support. */
}
static void bed_vectors(void) {
    memset(b,0,sizeof b); memcpy(b,"BED400",6);
    for (unsigned bank=0;bank<2;++bank) for (unsigned i=0;i<32;++i) b[8+bank*0x314+20+i*24]=0xFE;
    w16(b+16,1); b[28]=7; w32(b+32,0x630); w32(b+0x630+136,144);
    w16(b+0x31C+8,1); b[0x31C+20]=0xFF; w32(b+0x31C+24,0);
    P4GoldenEffect e=parse(P4_GE_BED,0x6C0); P4GoldenEffectCounts c;
    p4_golden_effect_counts(&e,&c); assert(c.beds==1 && c.epls==1);
    assert(e.count==68); uint32_t clone=find(&e,P4_GE_SLOT,32); assert(e.nodes[clone].reference==28);
    P4GoldenEffectBank bank; P4GoldenEffectSlot slot;
    assert(!p4_golden_effect_bank(&e,find(&e,P4_GE_BANK,0),&bank) && bank.count==1);
    assert(!p4_golden_effect_slot(&e,find(&e,P4_GE_SLOT,0),&slot) && slot.kind==7 && slot.resource==0x630);
    assert(p4_golden_effect_bank(&e,0,&bank) && p4_golden_effect_slot(&e,0,&slot));
    p4_golden_effect_free(&e);
    for (unsigned n=0;n<0x6C0;++n) reject(P4_GE_BED,n,NULL);
    w16(b+16,33); reject(P4_GE_BED,0x6C0,"bank count"); w16(b+16,1);
    b[28]=0xFE; reject(P4_GE_BED,0x6C0,"absent clone");
    b[28]=0xFD; reject(P4_GE_BED,0x6C0,"serialized BED");
    static const uint8_t dummy[8]={1,0,0x77,0x76,0x78,0x77,0x33,0x72};
    memcpy(b,dummy,8); reject(P4_GE_BED,8,"pending:M8f-O07");
}
static void texture_vectors(void) {
    memset(b,0,sizeof b); memcpy(b,"TLP0",4); w32(b+4,2); w32(b+8,0x1B);
    w32(b+16,0); w32(b+20,4); w32(b+32,2); w32(b+36,4); memset(b+48,0xAA,8);
    P4GoldenEffect e=parse(P4_GE_TLP,76); assert(e.nodes[0].suffix==56);
    assert(find(&e,P4_GE_TEXTURE,2)==NONE); p4_golden_effect_free(&e);
    for (unsigned n=0;n<56;++n) reject(P4_GE_TLP,n,NULL);
    w32(b+16,UINT32_MAX); reject(P4_GE_TLP,76,"negative TLP");
    memset(b,0,sizeof b); w32(b,52); w32(b+4,1); w32(b+8,28); w32(b+12,48);
    w32(b+16,0x20); w32(b+20,1); w32(b+24,1); w16(b+44,0); w32(b+52,1); w32(b+56,60);
    e=parse(P4_GE_P2A,64); assert(find(&e,P4_GE_FRAME,0)!=NONE); p4_golden_effect_free(&e);
    w16(b+44,1); reject(P4_GE_P2A,64,"texture index"); w16(b+44,0);
    w32(b+16,0xC0); reject(P4_GE_P2A,64,"paired stream"); w32(b+16,0x20);
    w32(b+12,UINT32_MAX); reject(P4_GE_P2A,64,"bound");
    memset(b,0,sizeof b); w32(b,96); w32(b+4,2);
    w32(b+8,48); w32(b+20,1); w32(b+24,0x10000000); /* group -> ordinary stream1 */
    w32(b+28,72); w32(b+40,1); w16(b+48,1); w16(b+88,0);
    w32(b+96,1); w32(b+100,104);
    e=parse(P4_GE_P2A,108); assert(e.nodes[find(&e,P4_GE_FRAME,0)].reference==28); p4_golden_effect_free(&e);
    w16(b+48,0); reject(P4_GE_P2A,108,"not ordinary");
}
static uint32_t member(uint32_t at, const char *name, uint32_t tag, uint32_t length) {
    memcpy(b+at,name,strlen(name)); w32(b+at+16,tag); w32(b+at+20,length); return at+24;
}
static void amd_vectors(void) {
    for (unsigned tag=0x2E0;tag<=0x2E3;++tag) {
        memset(b,0,sizeof b); memcpy(b,"CHNK",4); w32(b+4,2);
        uint32_t pos=member(8,"UNKNOWN",0x999,1); b[pos]=0xFA; pos++;
        int is_epl=tag==0x2E0 || tag==0x2E2;
        uint32_t body=member(pos,is_epl?"EFFECT_EPL":"EFFECT_TRACK",tag,is_epl?176:116);
        if (is_epl) {
            w16(b+body,1008); w16(b+body+2,0); w32(b+body+4,144); w32(b+body+12,1); w32(b+body+16,14);
            w32(b+body+20+136,144);
        } else {
            w32(b+body,84); w32(b+body+4,3); memcpy(b+body+8,"TRCK",4);
            w32(b+body+12,84); w32(b+body+16,1); w16(b+body+20,100); w16(b+body+22,101);
            w32(b+body+24,1); w16(b+body+24+52,4); w16(b+body+24+54,5);
        }
        uint32_t size=body+(is_epl?176:116);
        P4GoldenEffect e=parse(P4_GE_AMD,size); P4GoldenEffectCounts c; p4_golden_effect_counts(&e,&c);
        assert(c.amd_members[tag-0x2E0]==1 && c.epls==(unsigned)is_epl);
        uint32_t m=find(&e,P4_GE_MEMBER,1); assert(e.nodes[m].suffix==body+(is_epl?164:92));
        P4GoldenEffectAttached a;
        assert(!p4_golden_effect_attached(&e,m,&a) && a.tag==tag);
        assert(a.count==1 && a.motion_group==(is_epl?14:3));
        if (is_epl) assert(a.first_helper==1008 && !a.last_helper && a.flags==1);
        if (!is_epl) {
            uint32_t record=find(&e,P4_GE_TRACK_RECORD,0); int16_t helpers[2];
            assert(!p4_golden_effect_track_helpers(&e,record,helpers)); assert(helpers[0]==100 && helpers[1]==101);
            P4GoldenEffectTrackRecord r;
            assert(!p4_golden_effect_track_record(&e,record,&r) && r.geometry==1 && r.helpers[1]==101);
            assert(p4_golden_effect_track_record(&e,m,&r));
            p4_golden_effect_free(&e); w16(b+body+20,0xFF01); w16(b+body+24+52,0xFFFF);
            e=parse(P4_GE_AMD,size); assert(!p4_golden_effect_track_helpers(&e,record,helpers)); assert(helpers[0]==-1 && helpers[1]==5);
        }
        p4_golden_effect_free(&e);
        w32(b+pos+20,UINT32_MAX); reject(P4_GE_AMD,size,"member");
    }
    memset(b,0,sizeof b); memcpy(b,"CHNK",4); w32(b+4,2);
    uint32_t body=member(8,"EFFECT_ADDMOT",0x2E4,160); w32(b+body,1); w32(b+body+4,5); memcpy(b+body+8,"curve",6);
    body=member(body+160,"EFFECT_EDGE",0x2E5,32);
    const unsigned raw[6]={600,800,30,700,700,1000}; for (unsigned i=0;i<6;++i) w16(b+body+2*i,raw[i]);
    P4GoldenEffect e=parse(P4_GE_AMD,body+32); uint16_t values[6]; float color[3],controls[3];
    assert(!p4_golden_effect_edge(&e,find(&e,P4_GE_EDGE,0),values,color,controls));
    assert(values[0]==600 && color[2]==1 && controls[2]==3); assert(e.nodes[find(&e,P4_GE_MEMBER,1)].suffix==body+12);
    p4_golden_effect_free(&e);
    memset(b+40,'A',128); reject(P4_GE_AMD,body+32,"unterminated ADDMOT");
}
static void hflc_vectors(void) {
    memset(b,0,sizeof b); memcpy(b,"HFLC",4); w32(b+8,6);
    uint32_t pos=12, candidate=0, blank127=0;
    for (unsigned bucket=0;bucket<256;++bucket) {
        unsigned count=(bucket==0 || bucket==1)?2:(bucket==127 || bucket==250)?1:0;
        w32(b+pos,count); pos+=4;
        for (unsigned i=0;i<count;++i) {
            if (bucket==0 && i==1) { b[pos+1]=2; w32(b+pos+20,2); }
            else if (bucket==1) { b[pos]=1; b[pos+2]=(uint8_t)(i+3); w32(b+pos+20,i); if (!i) candidate=pos; }
            else if (bucket==127) blank127=pos;
            pos+=24;
        }
    }
    uint32_t names=pos; pos+=6*0x220;
    P4GoldenEffect e=parse(P4_GE_HFLC,pos); uint8_t digest[16]={1,0,99};
    uint32_t name=p4_golden_effect_hflc_lookup(&e,digest); assert(name!=NONE && e.nodes[name].offset==names);
    memset(digest,0,16); digest[1]=2; name=p4_golden_effect_hflc_lookup(&e,digest);
    assert(name!=NONE && e.nodes[name].offset==names+2*0x220);
    memset(digest,0,16); name=p4_golden_effect_hflc_lookup(&e,digest);
    assert(name!=NONE && e.nodes[name].offset==names); /* Empty adjusted digest matches blank index0. */
    digest[0]=127; assert(p4_golden_effect_hflc_lookup(&e,digest)==NONE);
    digest[0]=250; assert(p4_golden_effect_hflc_lookup(&e,digest)==NONE);
    p4_golden_effect_free(&e);
    b[blank127+16]=1; reject(P4_GE_HFLC,pos,"bucket/name"); b[blank127+16]=0;
    b[candidate+16]=1; reject(P4_GE_HFLC,pos,"reserved"); b[candidate+16]=0;
    b[candidate]=2; reject(P4_GE_HFLC,pos,"bucket/name"); b[candidate]=1;
    memset(b+names,'A',0x104); reject(P4_GE_HFLC,pos,"unterminated name");
}
int main(void) {
    epl_vectors(); bed_vectors(); texture_vectors(); amd_vectors(); hflc_vectors();
    for (unsigned w=1;w<=18;++w) {
        assert(!strcmp(p4_golden_effect_witness_refusal(w,3),"pending:M8f-O03"));
        assert(!strcmp(p4_golden_effect_witness_refusal(w,6),"pending:M8f-O06"));
        assert(!p4_golden_effect_witness_refusal(w,7));
    }
    assert(!p4_golden_effect_witness_refusal(0,3) && !p4_golden_effect_witness_refusal(19,3));
    puts("golden_effect: bounded BED/EPL/EP/P2A/TLP/TRCK/AMD/HFLC, sharing, immutable owners and named refusals passed; no rendering claimed");
    return 0;
}
