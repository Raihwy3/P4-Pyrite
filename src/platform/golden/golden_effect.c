/* Clean-room bounded wire decoder. Source: committed m8f-*.md contracts.
 * Parsing preserves unknown semantics; it never installs a render-ready handle. */
#include "p4pc/golden_effect.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NONE P4_GOLDEN_EFFECT_NONE
#define MAX_NODES (1u << 20)
#define MAX_DEPTH 64u

typedef struct Walk {
    const uint8_t *bytes;
    P4GoldenEffectNode *nodes;
    uint32_t count, operations;
    const char *path;
    char *error;
    size_t capacity;
} Walk;
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] | (uint16_t)p[1] << 8); }
static uint32_t u32(const uint8_t *p) {
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static int bad(Walk *w, uint32_t at, const char *why) {
    if (w->error && w->capacity)
        snprintf(w->error, w->capacity, "%s +0x%X: %s", w->path, (unsigned)at, why);
    return -1;
}
static int work(Walk *w, uint32_t at) {
    if (w->operations++ >= MAX_NODES) return bad(w, at, "effect graph work budget");
    return 0;
}
static int span(Walk *w, uint32_t base, uint32_t size, uint32_t off, uint32_t length) {
    if (off > size || length > size - off) return bad(w, base, "effect relative span bound");
    return 0;
}
static int array(Walk *w, uint32_t base, uint32_t size, uint32_t off,
                 uint32_t count, uint32_t stride) {
    if (off > size || count > (size - off) / stride)
        return bad(w, base, "effect count/stride bound");
    return 0;
}
static uint32_t add(Walk *w, uint32_t kind, uint32_t parent, uint32_t *last,
                    uint32_t at, uint32_t size) {
    uint32_t id = w->count++;
    if (w->nodes) {
        P4GoldenEffectNode *n = &w->nodes[id];
        *n = (P4GoldenEffectNode){kind,parent,NONE,NONE,at,size,at,size,at+size,0,0,NONE};
        if (parent != NONE) {
            if (*last == NONE) w->nodes[parent].first = id;
            else w->nodes[*last].next = id;
        }
    }
    *last = id;
    return id;
}
static void region(Walk *w, uint32_t node, uint32_t data, uint32_t length, uint32_t suffix) {
    if (w->nodes) {
        w->nodes[node].data = data; w->nodes[node].length = length; w->nodes[node].suffix = suffix;
    }
}
static void fields(Walk *w, uint32_t node, uint32_t type, uint32_t flags, uint32_t reference) {
    if (w->nodes) {
        w->nodes[node].type = type; w->nodes[node].flags = flags; w->nodes[node].reference = reference;
    }
}
static int decode(Walk *, enum P4GoldenEffectFormat, uint32_t, uint32_t,
                  uint32_t, uint32_t *, unsigned);

static int tlp(Walk *w, uint32_t at, uint32_t size, uint32_t node) {
    const uint8_t *p = w->bytes + at;
    if (size < 16 || memcmp(p, "TLP0", 4)) return bad(w, at, "TLP0 header");
    uint32_t count = u32(p+4), pos, last = NONE;
    if (array(w, at, size, 16, count, 16)) return -1;
    pos = 16 + count * 16;
    uint64_t duration = 0;
    fields(w,node,count,u32(p+8),NONE);
    for (uint32_t i=0; i<count; ++i) {
        if (work(w,at)) return -1;
        const uint8_t *entry = p+16+i*16;
        uint32_t hold = u32(entry), n = u32(entry+4);
        if ((int32_t)hold < 0) return bad(w,at+16+i*16,"negative TLP holdMinusOne");
        duration += (uint64_t)hold+1;
        if (duration > UINT32_MAX) return bad(w,at,"TLP duration overflow");
        if (span(w,at,size,pos,n)) return -1;
        uint32_t child=add(w,P4_GE_TEXTURE,node,&last,at+16+i*16,16);
        region(w,child,at+pos,n,at+pos+n);
        fields(w,child,hold,0,NONE);
        pos+=n;
    }
    region(w,node,at+16,count*16,at+pos);
    return 0;
}
static int p2a(Walk *w, uint32_t at, uint32_t size, uint32_t node) {
    const uint8_t *p=w->bytes+at;
    if (size<8) return bad(w,at,"short P2A header");
    uint32_t directory=u32(p), count=u32(p+4), last=NONE;
    if ((int32_t)directory<0 || (int32_t)count<0 || directory<8 ||
        array(w,at,directory,8,count,20) || span(w,at,size,directory,4))
        return bad(w,at,"P2A directory bound");
    uint32_t textures=u32(p+directory);
    if (array(w,at,size,directory+4,textures,4)) return -1;
    fields(w,node,count,0,NONE);
    for (uint32_t i=0; i<count; ++i) {
        if (work(w,at)) return -1;
        uint32_t off=8+i*20;
        const uint8_t *s=p+off;
        uint32_t frames=u32(s+12), payload=u32(s), controls=u32(s+16), selection=u32(s+8);
        if (array(w,at,directory,payload,frames,24)) return -1;
        if ((selection&0xC0) && i+1>=count) return bad(w,at+off,"P2A paired stream bound");
        if (!(controls&0x10000000) && (controls&1) &&
            array(w,at,directory,u32(s+4),frames,4)) return -1;
        uint32_t stream=add(w,P4_GE_STREAM,node,&last,at+off,20), child_last=NONE;
        region(w,stream,at+payload,frames*24,at+directory);
        fields(w,stream,selection,controls,NONE);
        for (uint32_t f=0; f<frames; ++f) {
            if (work(w,at)) return -1;
            const uint8_t *v=p+payload+f*24;
            uint32_t child=add(w,P4_GE_FRAME,stream,&child_last,at+payload+f*24,24);
            if (controls&0x10000000) {
                int16_t index=(int16_t)u16(v);
                if (index<0 || (uint32_t)index>=count) return bad(w,at+payload+f*24,"P2A group stream bound");
                const uint8_t *target=p+8+(uint32_t)index*20;
                if (u32(target+16)&0x10000000) return bad(w,at+payload+f*24,"P2A group child is not ordinary");
                fields(w,child,(uint32_t)index,u16(v+2),at+8+(uint32_t)index*20);
            } else {
                int16_t texture=(int16_t)u16(v+16);
                if (texture<0 || (uint32_t)texture>=textures) return bad(w,at+payload+f*24,"P2A texture index bound");
                fields(w,child,(uint32_t)texture,0,NONE);
            }
        }
    }
    for (uint32_t i=0; i<textures; ++i) {
        if (work(w,at)) return -1;
        uint32_t off=u32(p+directory+4+i*4);
        if (off>=size) return bad(w,at+directory+4+i*4,"P2A texture offset bound");
        /* Directory supplies no image size. Preserve a bounded suffix, not a guessed
         * next-offset image extent. The M8a image parser owns the actual extent. */
        uint32_t child=add(w,P4_GE_TEXTURE,node,&last,at+off,size-off);
        fields(w,child,i,0,NONE);
    }
    region(w,node,at, directory,at+directory+4+textures*4);
    return 0;
}
static int track(Walk *w, uint32_t at, uint32_t size, uint32_t node) {
    const uint8_t *p=w->bytes+at;
    if (size<16 || memcmp(p,"TRCK",4)) return bad(w,at,"TRCK header");
    uint32_t count=u32(p+8), last=NONE;
    if (array(w,at,size,16,count,68)) return -1;
    uint32_t end=16+count*68;
    if (u32(p+4)!=end) return bad(w,at+4,"TRCK record-region end");
    fields(w,node,count,0,NONE);
    region(w,node,at+16,count*68,at+end);
    for (uint32_t i=0; i<count; ++i) {
        if (work(w,at)) return -1;
        uint32_t off=16+i*68;
        uint32_t child=add(w,P4_GE_TRACK_RECORD,node,&last,at+off,68);
        /* Geometry mode and legacy words are preserved even if unsupported by draw. */
        fields(w,child,u32(p+off),u32(p+off+8),NONE);
    }
    return 0;
}
static int descriptor(Walk *w, uint32_t at, uint32_t size, uint32_t node, unsigned depth) {
    const uint8_t *p=w->bytes+at;
    if (size<44) return bad(w,at,"short EP descriptor");
    uint32_t version=u32(p), kind=u16(p+4), primary=u32(p+16), n=u32(p+20);
    uint32_t adjunct=u32(p+32), bytes=u32(p+36), adjunct_kind=u16(p+28), last=NONE;
    if (version!=200 && version!=210 && version!=220) return bad(w,at,"unsupported EP version");
    if (kind>33 || adjunct_kind>7) return bad(w,at,"EP dispatch selector bound");
    if (u32(p+8)||u32(p+24)||u32(p+40)) return bad(w,at,"serialized EP native pointer marker");
    if ((!primary && n) || (!adjunct && bytes)) return bad(w,at,"absent EP span with nonzero length");
    fields(w,node,kind,version,u16(p+12));
    if (primary) {
        if (span(w,at,size,primary,n)) return -1;
        add(w,P4_GE_PRIMARY,node,&last,at+primary,n);
    }
    if (adjunct) {
        if (span(w,at,size,adjunct,bytes)) return -1;
        uint32_t child=add(w,P4_GE_ADJUNCT,node,&last,at+adjunct,bytes), child_last=NONE;
        fields(w,child,adjunct_kind,0,NONE);
        switch (adjunct_kind) {
        case 2: return decode(w,P4_GE_P2A,at+adjunct,bytes,child,&child_last,depth+1);
        case 3:
            if (bytes>=4 && !memcmp(w->bytes+at+adjunct,"CHNK",4))
                return decode(w,P4_GE_AMD,at+adjunct,bytes,child,&child_last,depth+1);
            add(w,P4_GE_MODEL,child,&child_last,at+adjunct,bytes);
            break;
        case 4:
            if (bytes!=4) return bad(w,at+adjunct,"external EP resource-id size");
            fields(w,child,adjunct_kind,0,u32(w->bytes+at+adjunct));
            break;
        case 5: return decode(w,P4_GE_EP,at+adjunct,bytes,child,&child_last,depth+1);
        case 6: return decode(w,P4_GE_EPL,at+adjunct,bytes,child,&child_last,depth+1);
        case 7: return decode(w,P4_GE_TLP,at+adjunct,bytes,child,&child_last,depth+1);
        default: break; /* Raw texture/unknown-zero adjunct: retained, never drawn. */
        }
    }
    return 0;
}
static int epl(Walk *w, uint32_t at, uint32_t size, uint32_t node, unsigned depth) {
    const uint8_t *p=w->bytes+at;
    if (size<144) return bad(w,at,"short EPL root");
    uint32_t count=u32(p+128), off=u32(p+136), last=NONE;
    if ((int32_t)count<0 || u32(p+140)) return bad(w,at,"EPL count/native linked-list marker");
    if (array(w,at,size,off,count,192)) return -1;
    fields(w,node,count,u32(p+104),NONE);
    region(w,node,at+off,count*192,at+off+count*192);
    for (uint32_t i=0; i<count; ++i) {
        if (work(w,at)) return -1;
        uint32_t pos=off+i*192;
        const uint8_t *part=p+pos;
        uint32_t source=u32(part+144), flags=u32(part+152);
        uint32_t child=add(w,P4_GE_PART,node,&last,at+pos,192), child_last=NONE;
        fields(w,child,0,flags,NONE);
        if (flags&1) {
            if (source>=i) return bad(w,at+pos,"EPL forward/absent clone");
            fields(w,child,0,flags,at+off+source*192);
            continue;
        }
        if (span(w,at,size,source,44)) return -1;
        if (flags&2) {
            uint32_t index=u32(part+148);
            if (index>=i) return bad(w,at+pos,"EPL forward/absent adjunct sharing");
            if (u32(p+source+32)||u32(p+source+36)) return bad(w,at+source,"EPL shared descriptor has own adjunct");
            fields(w,child,0,flags,at+off+index*192);
            /* Earlier parts are already fully validated. Keep the typed source
             * reference; do not substitute pointers into immutable descriptors. */
        }
        if (decode(w,P4_GE_EP,at+source,size-source,child,&child_last,depth+1)) return -1;
    }
    return 0;
}
static int bed(Walk *w, uint32_t at, uint32_t size, uint32_t node, unsigned depth) {
    const uint8_t *p=w->bytes+at;
    static const uint8_t signature[8]={'B','E','D','4','0','0',0,0};
    static const uint8_t dummy[8]={1,0,0x77,0x76,0x78,0x77,0x33,0x72};
    if (size==8 && !memcmp(p,dummy,8)) return bad(w,at,"pending:M8f-O07 dummy BED disposition");
    if (size<0x630 || memcmp(p,signature,8)) return bad(w,at,"BED400 signature/prefix");
    uint32_t last=NONE;
    for (uint32_t b=0; b<2; ++b) {
        uint32_t h=8+b*0x314, count=u16(p+h+8), slot_last=NONE;
        if (count>32) return bad(w,at+h,"BED bank count");
        uint32_t bank=add(w,P4_GE_BANK,node,&last,at+h,0x314);
        fields(w,bank,count,0,NONE);
        for (uint32_t i=0; i<32; ++i) {
            if (work(w,at)) return -1;
            uint32_t s=h+0x14+i*24;
            uint32_t slot=add(w,P4_GE_SLOT,bank,&slot_last,at+s,24), child_last=NONE;
            uint32_t kind=p[s], resource=u32(p+s+4);
            fields(w,slot,kind,i<count,resource);
            if (i>=count || kind==0xFE) continue;
            if (kind==0xFF) {
                uint32_t rb=resource>>5, ri=resource&31;
                if (rb>1 || rb>b || (rb==b && ri>=i) || ri>=u16(p+8+rb*0x314+8))
                    return bad(w,at+s,"BED unavailable clone");
                uint32_t target=8+rb*0x314+0x14+ri*24;
                if (p[target]==0xFE) return bad(w,at+s,"BED absent clone");
                fields(w,slot,kind,1,at+target);
            } else if (kind==7) {
                if (!resource || span(w,at,size,resource,144)) return bad(w,at+s,"BED EPL offset");
                if (decode(w,P4_GE_EPL,at+resource,size-resource,slot,&child_last,depth+1)) return -1;
            } else return bad(w,at+s,"unsupported serialized BED slot kind");
        }
    }
    return 0;
}
static int amd(Walk *w, uint32_t at, uint32_t size, uint32_t node, unsigned depth) {
    const uint8_t *p=w->bytes+at;
    if (size<8 || memcmp(p,"CHNK",4)) return bad(w,at,"AMD CHNK header");
    uint32_t count=u32(p+4), pos=8, last=NONE;
    if (array(w,at,size,8,count,24)) return -1;
    fields(w,node,count,0,NONE);
    for (uint32_t i=0; i<count; ++i) {
        if (work(w,at)) return -1;
        if (span(w,at,size,pos,24)) return -1;
        const uint8_t *h=p+pos;
        uint32_t tag=u32(h+16), length=u32(h+20), body=pos+24, child_last=NONE;
        if (!memchr(h,0,16) || span(w,at,size,body,length)) return bad(w,at+pos,"AMD member name/length");
        uint32_t member=add(w,P4_GE_MEMBER,node,&last,at+body,length);
        fields(w,member,tag,0,NONE);
        if (tag>=0x2E0 && tag<=0x2E5) {
            const char *name=(tag==0x2E0||tag==0x2E2)?"EFFECT_EPL":
                (tag==0x2E1||tag==0x2E3)?"EFFECT_TRACK":tag==0x2E4?"EFFECT_ADDMOT":"EFFECT_EDGE";
            if (strcmp((const char *)h,name)) return bad(w,at+pos,"AMD effect name/tag mismatch");
        }
        if (tag==0x2E0 || tag==0x2E2) {
            if (length<20) return bad(w,at+body,"short attached EPL prefix");
            uint32_t n=u32(p+body+4);
            if (span(w,at+body,length,20,n)) return -1;
            region(w,member,at+body+20,n,at+body+20+n);
            fields(w,member,tag,u32(p+body+12),u32(p+body+16));
            if (decode(w,P4_GE_EPL,at+body+20,n,member,&child_last,depth+1)) return -1;
        } else if (tag==0x2E1 || tag==0x2E3) {
            if (length<8) return bad(w,at+body,"short attached TRACK prefix");
            uint32_t n=u32(p+body);
            if (span(w,at+body,length,8,n)) return -1;
            region(w,member,at+body+8,n,at+body+8+n);
            fields(w,member,tag,0,u32(p+body+4));
            if (decode(w,P4_GE_TRCK,at+body+8,n,member,&child_last,depth+1)) return -1;
        } else if (tag==0x2E4) {
            if (length<8) return bad(w,at+body,"short ADDMOT prefix");
            uint32_t n=u32(p+body);
            if (array(w,at+body,length,8,n,128)) return -1;
            region(w,member,at+body+8,n*128,at+body+8+n*128);
            fields(w,member,tag,0,u32(p+body+4));
            for (uint32_t j=0; j<n; ++j) {
                if (work(w,at)) return -1;
                uint32_t off=body+8+j*128;
                if (!memchr(p+off,0,128)) return bad(w,at+off,"unterminated ADDMOT name");
                add(w,P4_GE_NAME,member,&child_last,at+off,128);
            }
        } else if (tag==0x2E5) {
            if (length<12) return bad(w,at+body,"short EDGE parameters");
            add(w,P4_GE_EDGE,member,&child_last,at+body,12);
            region(w,member,at+body,12,at+body+12);
        }
        pos=body+length; /* No inferred CHNK alignment. */
    }
    region(w,node,at+8,pos-8,at+pos);
    return 0;
}
static int hflc(Walk *w, uint32_t at, uint32_t size, uint32_t node) {
    const uint8_t *p=w->bytes+at;
    if (size<12 || memcmp(p,"HFLC",4) || u32(p+4)) return bad(w,at,"HFLC header/version");
    uint32_t count=u32(p+8), pos=12, total=0, last=NONE;
    fields(w,node,count,0,NONE);
    for (uint32_t b=0; b<256; ++b) {
        if (work(w,at) || span(w,at,size,pos,4)) return -1;
        uint32_t n=u32(p+pos), records=pos+4, child_last=NONE;
        if (array(w,at,size,records,n,24) || n>count-total) return bad(w,at+pos,"HFLC bucket count");
        total+=n;
        uint32_t bucket=add(w,P4_GE_BUCKET,node,&last,at+pos,4+n*24);
        fields(w,bucket,b,0,NONE);
        for (uint32_t j=0; j<n; ++j) {
            if (work(w,at)) return -1;
            uint32_t off=records+j*24;
            const uint8_t *r=p+off;
            static const uint8_t empty[24]={0};
            int exception=!memcmp(r,empty,24);
            if (!exception && (r[0]!=b || u32(r+16) || u32(r+20)>=count))
                return bad(w,at+off,"HFLC bucket/name index or reserved word");
            uint32_t entry=add(w,P4_GE_HASH_RECORD,bucket,&child_last,at+off,24);
            fields(w,entry,b,(uint32_t)exception,u32(r+20));
        }
        pos=records+n*24;
    }
    if (total!=count || array(w,at,size,pos,count,0x220) || count!=(size-pos)/0x220 ||
        (size-pos)%0x220) return bad(w,at+pos,"HFLC name directory/end");
    for (uint32_t i=0; i<count; ++i) {
        if (work(w,at)) return -1;
        uint32_t off=pos+i*0x220;
        if (!memchr(p+off,0,0x104) || !memchr(p+off+0x104,0,0x104))
            return bad(w,at+off,"HFLC unterminated name");
        uint32_t name=add(w,P4_GE_NAME,node,&last,at+off,0x220);
        fields(w,name,i,0,NONE);
    }
    region(w,node,at+pos,count*0x220,at+size);
    return 0;
}
static int decode(Walk *w, enum P4GoldenEffectFormat format, uint32_t at,
                  uint32_t size, uint32_t parent, uint32_t *last, unsigned depth) {
    if (depth>MAX_DEPTH) return bad(w,at,"effect nesting depth");
    if (work(w,at)) return -1;
    uint32_t node=add(w,format==P4_GE_EP?P4_GE_DESCRIPTOR:(uint32_t)format,parent,last,at,size);
    switch (format) {
    case P4_GE_BED: return bed(w,at,size,node,depth);
    case P4_GE_EPL: return epl(w,at,size,node,depth);
    case P4_GE_EP: return descriptor(w,at,size,node,depth);
    case P4_GE_AMD: return amd(w,at,size,node,depth);
    case P4_GE_TRCK: return track(w,at,size,node);
    case P4_GE_P2A: return p2a(w,at,size,node);
    case P4_GE_TLP: return tlp(w,at,size,node);
    case P4_GE_HFLC: return hflc(w,at,size,node);
    case P4_GE_PB: return bad(w,at,"pending:M8f-O06 PB/PIB0 grammar");
    }
    return bad(w,at,"unknown effect grammar");
}
int p4_golden_effect_parse(const uint8_t *bytes, size_t size, enum P4GoldenEffectFormat format,
                          const char *path, P4GoldenEffect *out, char *error, size_t capacity) {
    Walk w={bytes,NULL,0,0,path?path:"<effect>",error,capacity};
    if (!bytes || !out || out->bytes || out->nodes || size> P4_GOLDEN_EFFECT_BUDGET || size>UINT32_MAX)
        return bad(&w,0,"effect input/owner budget");
    uint32_t last=NONE;
    if (decode(&w,format,0,(uint32_t)size,NONE,&last,0)) return -1;
    if (w.count>(P4_GOLDEN_EFFECT_BUDGET-size)/sizeof(P4GoldenEffectNode))
        return bad(&w,0,"effect allocation budget");
    P4GoldenEffect result={0};
    result.bytes=malloc(size?size:1);
    result.nodes=malloc((size_t)w.count*sizeof(*result.nodes));
    if (!result.bytes || !result.nodes) {
        p4_golden_effect_free(&result); return bad(&w,0,"effect allocation");
    }
    memcpy(result.bytes,bytes,size); result.size=size; result.count=w.count;
    w.bytes=result.bytes; w.nodes=result.nodes; w.count=0; w.operations=0; last=NONE;
    if (decode(&w,format,0,(uint32_t)size,NONE,&last,0)) {
        p4_golden_effect_free(&result); return -1;
    }
    *out=result;
    if (error && capacity) error[0]=0;
    return 0;
}
void p4_golden_effect_free(P4GoldenEffect *effect) {
    if (!effect) return;
    free(effect->nodes); free(effect->bytes); memset(effect,0,sizeof(*effect));
}
void p4_golden_effect_counts(const P4GoldenEffect *effect, P4GoldenEffectCounts *out) {
    if (!out) return;
    memset(out,0,sizeof(*out));
    if (!effect) return;
    for (uint32_t i=0; i<effect->count; ++i) {
        const P4GoldenEffectNode *n=&effect->nodes[i];
        switch (n->kind) {
        case P4_GE_BED: ++out->beds; break;
        case P4_GE_EPL: ++out->epls; break;
        case P4_GE_PART: ++out->parts; if (n->flags&1) ++out->clones; else if (n->flags&2) ++out->shared_adjuncts; break;
        case P4_GE_DESCRIPTOR: ++out->descriptors; break;
        case P4_GE_P2A: ++out->p2as; break;
        case P4_GE_TLP: ++out->tlps; break;
        case P4_GE_TRCK: ++out->tracks; break;
        case P4_GE_MEMBER: if (n->type>=0x2E0 && n->type<=0x2E5) ++out->amd_members[n->type-0x2E0]; break;
        default: break;
        }
    }
}
int p4_golden_effect_track_helpers(const P4GoldenEffect *e, uint32_t record, int16_t helpers[2]) {
    if (!e || !helpers || record>=e->count) return -1;
    const P4GoldenEffectNode *n=&e->nodes[record];
    if (n->kind!=P4_GE_TRACK_RECORD || n->parent>=e->count) return -1;
    const uint8_t *root=e->bytes+e->nodes[n->parent].offset, *p=e->bytes+n->offset;
    if (root[13]!=0xFF) { helpers[0]=(int16_t)u16(root+12); helpers[1]=(int16_t)u16(root+14); }
    else { helpers[0]=(int16_t)u16(p+52); helpers[1]=(int16_t)u16(p+54); }
    return 0;
}
int p4_golden_effect_edge(const P4GoldenEffect *e, uint32_t node,
                          uint16_t raw[6], float color[3], float controls[3]) {
    if (!e || !raw || !color || !controls || node>=e->count || e->nodes[node].kind!=P4_GE_EDGE) return -1;
    const uint8_t *p=e->bytes+e->nodes[node].offset;
    for (unsigned i=0; i<6; ++i) raw[i]=u16(p+2*i);
    for (unsigned i=0; i<3; ++i) { color[i]=raw[i+3]/1000.0f; controls[i]=raw[i]/(i==2?10.0f:1000.0f); }
    return 0;
}
const char *p4_golden_effect_witness_refusal(unsigned witness, unsigned open) {
    if (witness<1 || witness>18) return NULL;
    switch (open) {
    case 3: return "pending:M8f-O03";
    case 4: return witness<=16?"pending:M8f-O04":NULL;
    case 5: return witness<=16?"pending:M8f-O05":NULL;
    case 6: return "pending:M8f-O06";
    default: return NULL;
    }
}
uint32_t p4_golden_effect_hflc_lookup(const P4GoldenEffect *e, const uint8_t digest[16]) {
    if (!e || !digest || !e->count || e->nodes[0].kind!=P4_GE_HFLC) return NONE;
    uint32_t bucket=e->nodes[0].first;
    while (bucket!=NONE && e->nodes[bucket].type!=digest[0]) bucket=e->nodes[bucket].next;
    if (bucket==NONE || e->nodes[bucket].kind!=P4_GE_BUCKET) return NONE;
    for (uint32_t i=e->nodes[bucket].first; i!=NONE; i=e->nodes[i].next) {
        const P4GoldenEffectNode *n=&e->nodes[i];
        const uint8_t *r=e->bytes+n->offset;
        unsigned a=digest[0]?0:1, b=r[0]?0:1;
        while (a<16 && b<16 && digest[a] && r[b] && digest[a]==r[b]) { ++a; ++b; }
        if ((a==16 || !digest[a]) && (b==16 || !r[b])) {
            for (uint32_t name=e->nodes[0].first; name!=NONE; name=e->nodes[name].next)
                if (e->nodes[name].kind==P4_GE_NAME && e->nodes[name].type==n->reference) return name;
            return NONE;
        }
    }
    return NONE;
}
static const uint8_t *view(const P4GoldenEffect *e, uint32_t node, uint32_t kind) {
    return e && node<e->count && e->nodes[node].kind==kind?e->bytes+e->nodes[node].offset:NULL;
}
int p4_golden_effect_bank(const P4GoldenEffect *e, uint32_t node, P4GoldenEffectBank *out) {
    const uint8_t *p=view(e,node,P4_GE_BANK);
    if (!p || !out) return -1;
    *out=(P4GoldenEffectBank){u32(p),u32(p+4),u32(p+12),u16(p+8),p[16]};
    return 0;
}
int p4_golden_effect_slot(const P4GoldenEffect *e, uint32_t node, P4GoldenEffectSlot *out) {
    const uint8_t *p=view(e,node,P4_GE_SLOT);
    if (!p || !out) return -1;
    *out=(P4GoldenEffectSlot){u32(p+4),u32(p+16),u16(p+12),u16(p+14),p[0],p[8],p[9],p[10],p[20]};
    return 0;
}
int p4_golden_effect_descriptor(const P4GoldenEffect *e, uint32_t node, P4GoldenEffectDescriptor *out) {
    const uint8_t *p=view(e,node,P4_GE_DESCRIPTOR);
    if (!p || !out) return -1;
    uint32_t at=e->nodes[node].offset, primary=u32(p+16), adjunct=u32(p+32);
    *out=(P4GoldenEffectDescriptor){u32(p),u16(p+4),u16(p+12),u16(p+28),
        {primary?at+primary:0,u32(p+20)},{adjunct?at+adjunct:0,u32(p+36)}};
    return 0;
}
int p4_golden_effect_attached(const P4GoldenEffect *e, uint32_t node, P4GoldenEffectAttached *out) {
    const uint8_t *p=view(e,node,P4_GE_MEMBER);
    if (!p || !out) return -1;
    const P4GoldenEffectNode *n=&e->nodes[node];
    if (n->type<0x2E0 || n->type>0x2E5) return -1;
    P4GoldenEffectAttached a={0};
    a.tag=n->type;
    a.child=(P4GoldenEffectRange){n->data,n->length};
    a.suffix=(P4GoldenEffectRange){n->suffix,n->offset+n->size-n->suffix};
    if (a.tag==0x2E0 || a.tag==0x2E2) {
        a.first_helper=u16(p); a.last_helper=u16(p+2);
        a.count=a.last_helper>a.first_helper?(uint32_t)a.last_helper-a.first_helper+1:1;
        a.reserved=u32(p+8); a.flags=u32(p+12); a.motion_group=(int32_t)u32(p+16);
    } else if (a.tag==0x2E1 || a.tag==0x2E3) {
        a.motion_group=(int32_t)u32(p+4); a.count=u32(e->bytes+n->data+8);
    } else if (a.tag==0x2E4) {
        a.count=u32(p); a.motion_group=(int32_t)u32(p+4);
    } else a.count=1;
    *out=a;
    return 0;
}
int p4_golden_effect_track_record(const P4GoldenEffect *e, uint32_t node, P4GoldenEffectTrackRecord *out) {
    const uint8_t *p=view(e,node,P4_GE_TRACK_RECORD);
    if (!p || !out) return -1;
    P4GoldenEffectTrackRecord r={0};
    r.geometry=u32(p); r.subdivisions=u32(p+4); r.textured=u32(p+8);
    r.start=(int32_t)u32(p+12); r.length=(int32_t)u32(p+16);
    r.hold=(int32_t)u32(p+28); r.fade=(int32_t)u32(p+32);
    for (unsigned i=0;i<4;++i) r.colors[i]=u32(p+36+4*i);
    r.legacy[0]=u32(p+20); r.legacy[1]=u32(p+24);
    for (unsigned i=0;i<3;++i) r.legacy[i+2]=u32(p+56+4*i);
    if (p4_golden_effect_track_helpers(e,node,r.helpers)) return -1;
    *out=r;
    return 0;
}
