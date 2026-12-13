/* Original USM framing, not libavformat. See docs/golden_mode/movies.md. */
#include "p4pc/golden_movie.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct P4Usm {
    P4UsmRead read;
    void *context;
    uint64_t size, position;
    uint8_t *buffer;
    size_t capacity;
    P4UsmInfo info;
};
static uint32_t be32(const uint8_t *p)
{ return (uint32_t)p[0]<<24 | (uint32_t)p[1]<<16 | (uint32_t)p[2]<<8 | p[3]; }
static uint32_t le32(const uint8_t *p)
{ return (uint32_t)p[3]<<24 | (uint32_t)p[2]<<16 | (uint32_t)p[1]<<8 | p[0]; }
static uint32_t le16(const uint8_t *p) { return p[0] | (uint32_t)p[1]<<8; }
static int value(P4GoldenUtf *table, const char *key, uint32_t *out)
{
    uint64_t v;
    if (p4_golden_utf_u64(table,0,key,&v) || v>UINT32_MAX) return -1;
    *out=(uint32_t)v;
    return 0;
}
/* Parse extents without reading stream bodies that this pass does not consume. */
static int chunk_header(P4Usm *d, P4UsmPacket *p, uint64_t *payload_offset)
{
    uint8_t h[32];
    if (!d || !p || !payload_offset) return -1;
    if (d->position==d->size) return 0;
    if (d->size-d->position<sizeof h || d->read(d->context,d->position,h,sizeof h)) return -1;
    uint32_t length=be32(h+4), offset=h[9], padding=(uint32_t)h[10]<<8 | h[11];
    if (length<24 || (uint64_t)length+8>d->size-d->position || offset<24 ||
        offset>length || padding>length-offset || h[15]>3) return -1;
    if (memcmp(h,"CRID",4) && memcmp(h,"@SFV",4) && memcmp(h,"@SFA",4)) return -1;
    if ((!memcmp(h,"@SFV",4) && h[12]) || (!memcmp(h,"@SFA",4) && h[12]>=P4_USM_AUDIO_TRACKS)) return -1;
    size_t bytes=length-offset-padding;
    if (bytes>INT_MAX-64) return -1;
    memcpy(p->tag,h,4); p->tag[4]=0;
    p->channel=h[12]; p->type=h[15]; p->time=be32(h+16); p->timebase=be32(h+20);
    p->payload.bytes=NULL; p->payload.size=bytes;
    *payload_offset=d->position+8+offset;
    d->position+=8+(uint64_t)length;
    return 1;
}
static int chunk_payload(P4Usm *d, P4UsmPacket *p, uint64_t offset)
{
    size_t bytes=p->payload.size;
    if (bytes+64>d->capacity) {
        size_t capacity=d->capacity ? d->capacity : 1024;
        while (capacity<bytes+64) capacity*=2; /* bounded by signed-int packet extent above */
        uint8_t *b=realloc(d->buffer,capacity);
        if (!b) return -1;
        d->buffer=b; d->capacity=capacity;
    }
    if (d->read(d->context,offset,d->buffer,bytes)) return -1;
    memset(d->buffer+bytes,0,64);
    p->payload.bytes=d->buffer;
    return 0;
}
int p4_usm_next_video(P4Usm *d, P4UsmPacket *p)
{
    uint64_t offset;
    int rc;
    do { rc=chunk_header(d,p,&offset); }
    while (rc>0 && (p->type || strcmp(p->tag,"@SFV")));
    return rc>0 ? (chunk_payload(d,p,offset) ? -1 : 1) : rc;
}
/* Only the 12/44-byte framing prefix is accessed; n is the full declared span. */
static int ivf_record(const P4UsmInfo *i, const uint8_t *b, size_t n,
                      uint32_t index, uint64_t *timestamp)
{
    int prefix=0;
    if (!index) {
        if (n<32 || memcmp(b,"DKIF",4) || le16(b+4) || le16(b+6)!=32 ||
            memcmp(b+8,"VP90",4) || le16(b+12)!=i->width || le16(b+14)!=i->height ||
            le32(b+16)!=i->fps_n || le32(b+20)!=i->fps_d || le32(b+24)!=i->frames) return -1;
        b+=32; n-=32; prefix=32;
    }
    if (n<=12 || le32(b)!=n-12) return -1;
    *timestamp=(uint64_t)le32(b+4) | (uint64_t)le32(b+8)<<32;
    if (*timestamp!=index) return -1;
    return prefix+12;
}
int p4_usm_video(const P4UsmInfo *i, const P4UsmPacket *p, uint32_t index,
                  P4GoldenSpan *encoded, uint64_t *timestamp)
{
    if (!i || !p || !encoded || !timestamp || !p->payload.bytes ||
        strcmp(p->tag,"@SFV") || p->channel || p->type) return -1;
    int prefix=ivf_record(i,p->payload.bytes,p->payload.size,index,timestamp);
    if (prefix<0) return -1;
    encoded->bytes=p->payload.bytes+prefix; encoded->size=p->payload.size-(size_t)prefix;
    return 0;
}
static int header(P4Usm *d, P4UsmPacket *p, int *directory, int *video)
{
    P4GoldenUtf t;
    if (p4_golden_utf_open(&t,d->buffer,p->payload.size) || !t.row_count) return -1;
    if (!strcmp(p->tag,"CRID")) {
        if ((*directory)++ || d->info.chunks!=1) return -1;
        return 0;
    }
    if (t.row_count!=1) return -1;
    if (!strcmp(p->tag,"@SFV")) {
        uint32_t codec;
        P4UsmInfo *i=&d->info;
        if ((*video)++ || value(&t,"mpeg_codec",&codec) || codec!=9 ||
            value(&t,"width",&i->width) || value(&t,"height",&i->height) ||
            value(&t,"disp_width",&i->display_width) || value(&t,"disp_height",&i->display_height) ||
            value(&t,"total_frames",&i->frames) || value(&t,"framerate_n",&i->fps_n) ||
            value(&t,"framerate_d",&i->fps_d)) return -1;
        if (!i->width || i->width>8192 || !i->height || i->height>8192 ||
            !i->display_width || i->display_width>i->width || !i->display_height ||
            i->display_height>i->height || !i->frames || !i->fps_n || !i->fps_d ||
            i->fps_n>INT_MAX || i->fps_d>INT_MAX) return -1;
    } else {
        P4UsmAudioInfo *a=&d->info.audio[p->channel];
        if (a->present || value(&t,"audio_codec",&a->codec) ||
            value(&t,"sampling_rate",&a->rate) || value(&t,"num_channels",&a->channels) ||
            value(&t,"total_samples",&a->samples)) return -1;
        if (!a->rate || a->rate>192000 || !a->channels || a->channels>2 || !a->samples) return -1;
        a->present=1;
    }
    return 0;
}
int p4_usm_open(P4Usm **out, P4UsmRead read, void *context, uint64_t size)
{
    if (!out || !read) return -1;
    *out=NULL;
    P4Usm *d=calloc(1,sizeof *d);
    if (!d) return -1;
    d->read=read; d->context=context; d->size=size;
    P4UsmPacket p;
    int rc, directory=0, video=0;
    uint64_t offset;
    while ((rc=chunk_header(d,&p,&offset))>0) {
        ++d->info.chunks;
        if (!directory && strcmp(p.tag,"CRID")) goto fail;
        if (p.type==1) {
            if (chunk_payload(d,&p,offset) || header(d,&p,&directory,&video)) goto fail;
        }
        else if (!strcmp(p.tag,"CRID")) goto fail;
        else if (!p.type) {
            if (!strcmp(p.tag,"@SFV")) {
                uint8_t prefix[44]; uint64_t timestamp;
                size_t bytes=d->info.video_packets ? 12 : 44;
                if (!video || d->info.video_packets>=d->info.frames || p.payload.size<bytes ||
                    d->read(d->context,offset,prefix,bytes) ||
                    ivf_record(&d->info,prefix,p.payload.size,(uint32_t)d->info.video_packets,&timestamp)<0) goto fail;
                ++d->info.video_packets;
            } else {
                P4UsmAudioInfo *a=&d->info.audio[p.channel];
                if (!a->present || !p.payload.size || UINT64_MAX-a->bytes<p.payload.size) goto fail;
                a->bytes+=p.payload.size; ++a->packets;
            }
        }
    }
    if (rc<0 || !directory || !video || d->info.video_packets!=d->info.frames) goto fail;
    for (unsigned j=0;j<P4_USM_AUDIO_TRACKS;++j)
        if (d->info.audio[j].present && !d->info.audio[j].bytes) goto fail;
    d->position=0; *out=d; return 0;
fail:
    p4_usm_close(d); return -1;
}
const P4UsmInfo *p4_usm_info(const P4Usm *d) { return d ? &d->info : NULL; }
void p4_usm_rewind(P4Usm *d) { if (d) d->position=0; }
int p4_usm_audio(P4Usm *d, unsigned channel, uint8_t **out, size_t *size)
{
    if (!d || !out || !size || channel>=P4_USM_AUDIO_TRACKS) return -1;
    *out=NULL; *size=0;
    const P4UsmAudioInfo *a=&d->info.audio[channel];
    if (!a->present || !a->bytes || a->bytes>SIZE_MAX) return -1;
    uint8_t *b=malloc((size_t)a->bytes);
    if (!b) return -1;
    uint64_t saved=d->position;
    d->position=0;
    size_t pos=0; int rc; P4UsmPacket p;
    uint64_t offset;
    while ((rc=chunk_header(d,&p,&offset))>0) {
        if (p.type || strcmp(p.tag,"@SFA") || p.channel!=channel) continue;
        if (p.payload.size>(size_t)a->bytes-pos) { rc=-1; break; }
        if (d->read(d->context,offset,b+pos,p.payload.size)) { rc=-1; break; }
        pos+=p.payload.size;
    }
    d->position=saved;
    if (rc<0 || pos!=a->bytes) { free(b); return -1; }
    *out=b; *size=pos; return 0;
}
void p4_usm_close(P4Usm *d)
{
    if (!d) return;
    free(d->buffer); free(d);
}
