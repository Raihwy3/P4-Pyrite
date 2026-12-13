/* Native VP9 + M8d HCA/ADX, no libavformat. */
#include "p4pc/golden_movie.h"
#include "p4pc/golden_audio.h"
#include "p4pc/game_mode.h"
#include "p4pc/golden_hwvideo.h"
#include "../config/p4cfg.h"
#include "../../movie/mpeg2_dec.h"
#include <libavcodec/avcodec.h>
#include <libavutil/buffer.h>
#include <libavutil/pixfmt.h>
#include <libswscale/swscale.h>
#include <errno.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Hardware decode (golden_hwvideo.c). The compressed packets since the last key frame the player still needs stay in `Replay`, so that a decoder
 * that fails (or whose first pictures differ from libavcodec's) is replaced by libavcodec at the picture it failed on, with the pictures already
 * handed out unrepeated. */
typedef struct { uint32_t index, offset, size; uint8_t key, cs, full; } ReplayPacket;
typedef struct {
    ReplayPacket *packet;
    size_t count, capacity;
    uint8_t *bytes;
    size_t used, byte_capacity;
} Replay;
#define REPLAY_MAX_BYTES ((size_t)96 << 20) /* a stream with no key frames for this long cannot fall back mid-stream */
#define REPLAY_PAD 64
#define HW_AHEAD 6                          /* packets queued in the decoder ahead of the picture the player wants */
#define HW_STALL_FIRST 200                  /* 20 ms waits without a picture before the decoder is given up: the first picture (decoder start-up) ... */
#define HW_STALL_LATER 100                  /* ... and later ones */
typedef struct {
    P4HwVp9 *decoder;
    AVBufferPool *pool;
    int y_stride, c_stride;
    uint32_t sent;      /* packets queued in the decoder */
    int eos_sent;
    int verify;         /* pictures still to compare with libavcodec: -1 all */
    uint32_t ahead;     /* packets allowed in the decoder beyond the picture the player wants */
} Hw;

struct P4GoldenMovie {
    P4Usm *demux;
    AVCodecContext *codec;
    AVFrame *frame;
    AVPacket *packet;
    P4GoldenHca *hca;
    P4GoldenAdx *adx;
    uint8_t *audio;
    unsigned channel;
    uint32_t sent, received, audio_position;
    int flushed;
    atomic_int failed;
    Hw *hw;             /* the hardware decoder while it is in use */
    Replay replay;      /* packets since the key frame at or before `received` (hardware decode, then until libavcodec has caught up) */
    int replay_on;
    uint32_t sw_fed;    /* packets libavcodec has been given, by index */
    int demux_eof;
    int fell_back;
    uint32_t hw_frames, sw_frames;
    char hw_name[96], hw_note[160];
};

/* ---- Replay buffer ------------------------------------------------------------------------------ */
static int replay_append(Replay *r, const uint8_t *data, size_t size, uint32_t index, int key, int cs, int full)
{
    if (r->count==r->capacity) {
        size_t c=r->capacity ? r->capacity*2 : 64;
        ReplayPacket *p=realloc(r->packet,c*sizeof *p);
        if (!p) return -1;
        r->packet=p; r->capacity=c;
    }
    if (r->used+size+REPLAY_PAD>REPLAY_MAX_BYTES) return -1;
    if (r->used+size+REPLAY_PAD>r->byte_capacity) {
        size_t c=r->byte_capacity ? r->byte_capacity : (size_t)1<<20;
        while (c<r->used+size+REPLAY_PAD) c*=2;
        uint8_t *b=realloc(r->bytes,c);
        if (!b) return -1;
        r->bytes=b; r->byte_capacity=c;
    }
    memcpy(r->bytes+r->used,data,size);
    memset(r->bytes+r->used+size,0,REPLAY_PAD); /* libavcodec reads a little past a packet */
    r->packet[r->count++]=(ReplayPacket){index,(uint32_t)r->used,(uint32_t)size,(uint8_t)key,(uint8_t)cs,(uint8_t)full};
    r->used+=size+REPLAY_PAD;
    return 0;
}
static const ReplayPacket *replay_get(const Replay *r, uint32_t index)
{
    if (!r->count || index<r->packet[0].index || index-r->packet[0].index>=r->count) return NULL;
    return &r->packet[index-r->packet[0].index];
}
/* Drops what precedes the last key frame at or before `needed` (the next picture to hand out). */
static void replay_prune(Replay *r, uint32_t needed)
{
    size_t keep=0;
    if (!r->count || needed<r->packet[0].index) return;
    for (size_t j=0;j<r->count && r->packet[j].index<=needed;++j) if (r->packet[j].key) keep=j;
    if (!keep) return;
    uint32_t cut=r->packet[keep].offset;
    memmove(r->bytes,r->bytes+cut,r->used-cut);
    r->used-=cut;
    memmove(r->packet,r->packet+keep,(r->count-keep)*sizeof *r->packet);
    r->count-=keep;
    for (size_t j=0;j<r->count;++j) r->packet[j].offset-=cut;
}
static void replay_free(Replay *r)
{
    free(r->packet); free(r->bytes);
    memset(r,0,sizeof *r);
}

/* ---- Hardware decode ---------------------------------------------------------------------------- */
static void hw_close(P4GoldenMovie *m)
{
    if (!m->hw) return;
    p4_hwvp9_close(m->hw->decoder);
    av_buffer_pool_uninit(&m->hw->pool);
    free(m->hw); m->hw=NULL;
}
/* Called by open, with the demuxer rewound and libavcodec ready: movie.hwdecode (P4PC_MOVIE_HWDECODE) auto (default) | off. */
static void hw_open(P4GoldenMovie *m)
{
    const char *mode=p4cfg_str("movie.hwdecode","auto");
    const P4UsmInfo *i=p4_usm_info(m->demux);
    char why[128];
    if (!mode || !strcmp(mode,"off") || !strcmp(mode,"0") || !p4_hwvp9_supported()) return;
    Hw *h=calloc(1,sizeof *h);
    if (!h) return;
    h->decoder=p4_hwvp9_open((int)i->width,(int)i->height,(int)i->fps_n,(int)i->fps_d,why,sizeof why);
    if (!h->decoder) {
        snprintf(m->hw_note,sizeof m->hw_note,"hardware VP9 decoder unavailable: %s",why);
        fprintf(stderr,"p4: golden movie: %s; using libavcodec\n",m->hw_note);
        free(h); return;
    }
    int cw=((int)i->width+1)/2, ch=((int)i->height+1)/2;
    h->y_stride=(int)((i->width+63)&~63u);
    h->c_stride=(cw+63)&~63;
    size_t size=(size_t)h->y_stride*(i->height+1)+2*(size_t)h->c_stride*(size_t)(ch+1)+64;
    h->pool=av_buffer_pool_init(size,av_buffer_allocz);
    if (!h->pool) { p4_hwvp9_close(h->decoder); free(h); return; }
    h->verify=p4cfg_int("movie.hwverify",1);
    h->ahead=HW_AHEAD;
    m->hw=h;
    m->replay_on=1;
    snprintf(m->hw_name,sizeof m->hw_name,"%s",p4_hwvp9_info(h->decoder)->name);
    fprintf(stderr,"p4: golden movie: hardware VP9 decoder %s (%ux%u), first %d picture(s) checked against libavcodec\n",
            m->hw_name,i->width,i->height,h->verify);
}
enum { HW_OK = 1, HW_END = 0, HW_ERROR = -1, HW_FAILED = -2 };
static int hw_fail(P4GoldenMovie *m, const char *why)
{
    snprintf(m->hw_note,sizeof m->hw_note,"hardware VP9 decode failed at picture %u: %s",m->received,why);
    return HW_FAILED;
}
/* Queues packets in the decoder (reading the demuxer ahead). HW_OK, HW_ERROR (unreadable stream) or HW_FAILED. */
static int hw_feed(P4GoldenMovie *m)
{
    Hw *h=m->hw;
    const P4UsmInfo *i=p4_usm_info(m->demux);
    for (;;) {
        if (h->eos_sent) return HW_OK;
        if (h->sent<m->sent) {
            const ReplayPacket *e=replay_get(&m->replay,h->sent);
            if (!e) return hw_fail(m,"packet history lost");
            int r=p4_hwvp9_send(h->decoder,m->replay.bytes+e->offset,e->size,e->index,0);
            if (r<0) return hw_fail(m,"queueing a packet");
            if (!r) return HW_OK;
            ++h->sent;
            continue;
        }
        if (h->sent-m->received>=h->ahead) return HW_OK;
        if (m->demux_eof) {
            int r=p4_hwvp9_send(h->decoder,NULL,0,0,1);
            if (r<0) return hw_fail(m,"queueing the end of stream");
            if (r) h->eos_sent=1;
            return HW_OK;
        }
        P4UsmPacket p; P4GoldenSpan frame; uint64_t pts;
        int rc=p4_usm_next_video(m->demux,&p);
        if (rc<0) return HW_ERROR;
        if (!rc) { m->demux_eof=1; continue; }
        if (p4_usm_video(i,&p,m->sent,&frame,&pts)) return HW_ERROR;
        int key=0, cs=2, full=0;
        {
            int ccs=2, cfull=0;
            int c=p4_vp9_frame_colour(frame.bytes,frame.size,&key,&ccs,&cfull);
            if (c<0) return hw_fail(m,"unparsable frame header");
            if (c>0) { cs=ccs; full=cfull; }
            else if (m->replay.count) { const ReplayPacket *q=&m->replay.packet[m->replay.count-1]; cs=q->cs; full=q->full; }
        }
        if (m->sent==0 && !key) return HW_ERROR;
        if (replay_append(&m->replay,frame.bytes,frame.size,m->sent,key,cs,full)) return hw_fail(m,"packet history full");
        ++m->sent;
    }
}
static int planes_equal(const AVFrame *a, const AVFrame *b, int w, int h)
{
    for (int c=0;c<3;++c) {
        int pw=c ? (w+1)/2 : w, ph=c ? (h+1)/2 : h;
        for (int y=0;y<ph;++y)
            if (memcmp(a->data[c]+(size_t)y*a->linesize[c],b->data[c]+(size_t)y*b->linesize[c],(size_t)pw)) return 0;
    }
    return 1;
}
/* Decodes packet `index` with libavcodec and compares the picture with the hardware's. */
static int hw_verify(P4GoldenMovie *m, const AVFrame *hw, uint32_t index)
{
    const ReplayPacket *e=replay_get(&m->replay,index);
    if (!e || m->sw_fed!=index) return 0;
    av_packet_unref(m->packet);
    m->packet->data=m->replay.bytes+e->offset; m->packet->size=(int)e->size; m->packet->pts=(int64_t)index;
    int rc=avcodec_send_packet(m->codec,m->packet);
    m->packet->data=NULL; m->packet->size=0;
    if (rc<0) return 0;
    ++m->sw_fed;
    AVFrame *ref=av_frame_alloc();
    if (!ref) return 0;
    rc=avcodec_receive_frame(m->codec,ref);
    int ok=!rc && ref->format==AV_PIX_FMT_YUV420P && ref->width==hw->width && ref->height==hw->height &&
           planes_equal(hw,ref,hw->width,hw->height) && ref->colorspace==hw->colorspace &&
           (ref->color_range==AVCOL_RANGE_JPEG)==(hw->color_range==AVCOL_RANGE_JPEG);
    av_frame_free(&ref);
    return ok;
}
static int hw_next(P4GoldenMovie *m, P4Mpeg2Frame *out)
{
    Hw *h=m->hw;
    const P4UsmInfo *i=p4_usm_info(m->demux);
    int64_t index=0, idle=0;
    for (;;) {
        int rc=hw_feed(m);
        if (rc!=HW_OK) return rc;
        rc=p4_hwvp9_receive(h->decoder,20000,&index);
        if (rc==1) break;
        if (rc==2) return m->received==i->frames ? HW_END : hw_fail(m,"the stream ended early");
        if (rc<0) return hw_fail(m,"dequeuing a picture");
        if (++idle>(m->received ? HW_STALL_LATER : HW_STALL_FIRST)) return hw_fail(m,"no picture (stalled)");
        if (idle%5==0 && h->ahead<32) h->ahead+=2; /* a decoder that holds more pictures than HW_AHEAD packets before it outputs one */
    }
    if (index!=(int64_t)m->received || m->received>=i->frames) { p4_hwvp9_drop(h->decoder); return hw_fail(m,"pictures out of order"); }
    const P4HwVp9Info *info=p4_hwvp9_info(h->decoder);
    if (info->width!=(int)i->width || info->height!=(int)i->height) { p4_hwvp9_drop(h->decoder); return hw_fail(m,"the decoder's picture size differs from the stream's"); }
    const ReplayPacket *e=replay_get(&m->replay,m->received);
    if (!e) { p4_hwvp9_drop(h->decoder); return hw_fail(m,"packet history lost"); }
    AVFrame *f=m->frame;
    av_frame_unref(f);
    AVBufferRef *b=av_buffer_pool_get(h->pool);
    if (!b) { p4_hwvp9_drop(h->decoder); return HW_ERROR; }
    int ch=((int)i->height+1)/2;
    f->buf[0]=b;
    f->data[0]=b->data; f->linesize[0]=h->y_stride;
    f->data[1]=f->data[0]+(size_t)h->y_stride*(i->height+1); f->linesize[1]=h->c_stride;
    f->data[2]=f->data[1]+(size_t)h->c_stride*(size_t)(ch+1); f->linesize[2]=h->c_stride;
    f->extended_data=f->data;
    f->format=AV_PIX_FMT_YUV420P; f->width=(int)i->width; f->height=(int)i->height;
    f->colorspace=(enum AVColorSpace)e->cs;
    f->color_range=e->full ? AVCOL_RANGE_JPEG : AVCOL_RANGE_MPEG;
    f->pict_type=e->key ? AV_PICTURE_TYPE_I : AV_PICTURE_TYPE_P;
    f->pts=(int64_t)m->received;
    uint8_t *const dst[3]={f->data[0],f->data[1],f->data[2]};
    const int stride[3]={f->linesize[0],f->linesize[1],f->linesize[2]};
    if (p4_hwvp9_take(h->decoder,dst,stride)<0) { av_frame_unref(f); return hw_fail(m,"unsupported output layout"); }
    if (h->verify && (h->verify<0 || (int64_t)m->received<h->verify)) {
        if (!hw_verify(m,f,m->received)) { av_frame_unref(f); return hw_fail(m,"differs from libavcodec"); }
    }
    memset(out,0,sizeof *out);
    out->width=(int)i->display_width; out->height=(int)i->display_height;
    for (int c=0;c<3;++c) { out->plane[c]=f->data[c]; out->stride[c]=f->linesize[c]; }
    out->pict_type=f->pict_type;
    out->pts=av_rescale_q(m->received,(AVRational){(int)i->fps_d,(int)i->fps_n},(AVRational){1,90000});
    out->color_range=e->full ? 2 : 1;
    out->colorspace=f->colorspace;
    if (out->colorspace==AVCOL_SPC_UNSPECIFIED) out->colorspace=AVCOL_SPC_BT709;
    out->av=f;
    ++m->received; ++m->hw_frames;
    replay_prune(&m->replay,m->received);
    return HW_OK;
}
/* The hardware decoder is out: libavcodec takes over at picture `received`. It decodes the packets since the last key frame (dropping the
 * pictures already handed out), and the packets the decoder had been given beyond `received` are fed to it from the replay buffer. */
static int hw_fallback(P4GoldenMovie *m)
{
    hw_close(m);
    m->fell_back=1;
    fprintf(stderr,"p4: golden movie: %s; continuing with libavcodec\n",m->hw_note);
    avcodec_flush_buffers(m->codec);
    m->flushed=0;
    if (m->received) {
        size_t from=0;
        for (size_t j=0;j<m->replay.count && m->replay.packet[j].index<m->received;++j) if (m->replay.packet[j].key) from=j;
        if (!m->replay.count || !m->replay.packet[from].key) return -1;
        AVFrame *drop=av_frame_alloc();
        if (!drop) return -1;
        for (uint32_t k=m->replay.packet[from].index;k<m->received;++k) {
            const ReplayPacket *e=replay_get(&m->replay,k);
            av_packet_unref(m->packet);
            m->packet->data=m->replay.bytes+e->offset; m->packet->size=(int)e->size; m->packet->pts=(int64_t)k;
            int rc=avcodec_send_packet(m->codec,m->packet);
            m->packet->data=NULL; m->packet->size=0;
            if (rc<0) { av_frame_free(&drop); return -1; }
            rc=avcodec_receive_frame(m->codec,drop);
            av_frame_unref(drop);
            if (rc<0 && rc!=AVERROR(EAGAIN)) { av_frame_free(&drop); return -1; }
        }
        av_frame_free(&drop);
    }
    m->sw_fed=m->received;
    if (m->sw_fed>=m->sent) replay_free(&m->replay);
    return 0;
}
int p4_golden_movie_open(P4GoldenMovie **out, P4UsmRead read, void *context,
                          uint64_t size, unsigned channel, uint64_t user_key)
{
    /* No source read, allocation, decoder registration or key use in PS2 mode. */
    if (p4_game_mode()!=P4_GAME_MODE_GOLDEN) return -1;
    if (!out || channel>=P4_USM_AUDIO_TRACKS) return -1;
    *out=NULL;
    P4GoldenMovie *m=calloc(1,sizeof *m);
    if (!m) return -1;
    atomic_init(&m->failed,0);
    m->channel=channel;
    if (p4_usm_open(&m->demux,read,context,size)) goto fail;
    const P4UsmInfo *i=p4_usm_info(m->demux);
    const AVCodec *codec=avcodec_find_decoder(AV_CODEC_ID_VP9);
    if (!codec) goto fail;
    m->codec=avcodec_alloc_context3(codec);
    m->frame=av_frame_alloc(); m->packet=av_packet_alloc();
    if (!m->codec || !m->frame || !m->packet) goto fail;
    m->codec->thread_count=1;
    m->codec->err_recognition=AV_EF_EXPLODE;
    m->codec->pkt_timebase=(AVRational){(int)i->fps_d,(int)i->fps_n};
    if (avcodec_open2(m->codec,codec,NULL)<0) goto fail;
    const P4UsmAudioInfo *a=&i->audio[channel];
    if (a->present) {
        size_t n;
        if (p4_usm_audio(m->demux,channel,&m->audio,&n)) goto fail;
        if (n>=4 && (m->audio[0]&0x7f)=='H' && (m->audio[1]&0x7f)=='C' && (m->audio[2]&0x7f)=='A') {
            if (a->codec!=4 || p4_golden_hca_open(&m->hca,m->audio,n,user_key,0,NULL,0)) goto fail;
            const P4GoldenHcaInfo *h=p4_golden_hca_format(m->hca);
            if (h->rate!=a->rate || h->channels!=a->channels || h->frames<a->samples) goto fail;
        } else {
            if (p4_golden_adx_open(&m->adx,m->audio,n)) goto fail;
            const P4GoldenAdxInfo *h=p4_golden_adx_format(m->adx);
            if (h->rate!=a->rate || h->channels!=a->channels || h->frames<a->samples) goto fail;
        }
    } else {
        /* Silent movies are valid only if no alternative language track was ignored. */
        for (unsigned j=0;j<P4_USM_AUDIO_TRACKS;++j) if (i->audio[j].present) goto fail;
    }
    *(volatile uint64_t *)&user_key=0;
    p4_usm_rewind(m->demux);
    hw_open(m);
    *out=m; return 0;
fail:
    *(volatile uint64_t *)&user_key=0;
    p4_golden_movie_close(m); return -1;
}
const P4UsmInfo *p4_golden_movie_info(const P4GoldenMovie *m)
{ return m ? p4_usm_info(m->demux) : NULL; }
static int sw_next(P4GoldenMovie *m, P4Mpeg2Frame *out)
{
    const P4UsmInfo *i=p4_usm_info(m->demux);
    for (;;) {
        av_frame_unref(m->frame);
        int rc=avcodec_receive_frame(m->codec,m->frame);
        if (!rc) {
            AVFrame *f=m->frame;
            if (f->format!=AV_PIX_FMT_YUV420P || f->width!=(int)i->width || f->height!=(int)i->height ||
                m->received>=i->frames) goto fail;
            memset(out,0,sizeof *out);
            out->width=(int)i->display_width; out->height=(int)i->display_height;
            for (int c=0;c<3;++c) { out->plane[c]=f->data[c]; out->stride[c]=f->linesize[c]; }
            out->pict_type=f->pict_type;
            out->pts=av_rescale_q(m->received,(AVRational){(int)i->fps_d,(int)i->fps_n},(AVRational){1,90000});
            out->color_range=f->color_range==AVCOL_RANGE_JPEG ? 2 : 1;
            out->colorspace=f->colorspace;
            /* Owner-approved BT.709 fallback for unspecified HD metadata; explicit signalling wins. */
            if (out->colorspace==AVCOL_SPC_UNSPECIFIED) out->colorspace=AVCOL_SPC_BT709;
            out->av=f;
            ++m->received; ++m->sw_frames;
            return 1;
        }
        if (rc==AVERROR_EOF) {
            if (m->received!=i->frames) goto fail;
            return 0;
        }
        if (rc!=AVERROR(EAGAIN) || m->flushed) goto fail;
        if (m->sw_fed<m->sent) { /* packets the hardware decoder had been given: fed from the replay buffer first */
            const ReplayPacket *e=replay_get(&m->replay,m->sw_fed);
            if (!e) goto fail;
            av_packet_unref(m->packet);
            m->packet->data=m->replay.bytes+e->offset; m->packet->size=(int)e->size; m->packet->pts=(int64_t)e->index;
            rc=avcodec_send_packet(m->codec,m->packet);
            m->packet->data=NULL; m->packet->size=0;
            if (rc<0) goto fail;
            ++m->sw_fed;
            if (m->sw_fed>=m->sent) replay_free(&m->replay);
            continue;
        }
        P4UsmPacket p;
        rc=p4_usm_next_video(m->demux,&p);
        if (rc<0) goto fail;
        if (!rc) {
            if (avcodec_send_packet(m->codec,NULL)<0) goto fail;
            m->flushed=1; continue;
        }
        P4GoldenSpan frame; uint64_t pts;
        if (p4_usm_video(i,&p,m->sent,&frame,&pts)) goto fail;
        av_packet_unref(m->packet);
        m->packet->data=(uint8_t *)frame.bytes; m->packet->size=(int)frame.size;
        m->packet->pts=(int64_t)pts;
        if (avcodec_send_packet(m->codec,m->packet)<0) goto fail;
        ++m->sent; ++m->sw_fed;
    }
fail:
    atomic_store(&m->failed,1); return -1;
}
int p4_golden_movie_next(P4GoldenMovie *m, P4Mpeg2Frame *out)
{
    if (!m || !out || atomic_load(&m->failed)) return -1;
    if (m->hw) {
        int rc=hw_next(m,out);
        if (rc>=HW_END) return rc;
        if (rc==HW_FAILED && hw_fallback(m)==0) return sw_next(m,out);
        atomic_store(&m->failed,1); return -1;
    }
    return sw_next(m,out);
}
void p4_golden_movie_hw_status(const P4GoldenMovie *m, P4GoldenMovieHw *s)
{
    if (!s) return;
    memset(s,0,sizeof *s);
    if (!m) return;
    s->active=m->hw!=NULL; s->fell_back=m->fell_back;
    s->hw_frames=m->hw_frames; s->sw_frames=m->sw_frames;
    snprintf(s->decoder,sizeof s->decoder,"%s",m->hw_name);
    snprintf(s->note,sizeof s->note,"%s",m->hw_note);
}
int p4_golden_movie_audio(P4GoldenMovie *m, int16_t *pcm, uint32_t frames)
{
    if (!m || !pcm || atomic_load(&m->failed)) return -1;
    const P4UsmAudioInfo *a=&p4_usm_info(m->demux)->audio[m->channel];
    uint32_t left=a->samples-m->audio_position;
    if (frames>left) frames=left;
    if (!frames) return 0;
    int rc=m->hca ? p4_golden_hca_pull(m->hca,pcm,frames) :
                   m->adx ? p4_golden_adx_pull(m->adx,pcm,frames) : 0;
    if (rc<=0) { atomic_store(&m->failed,1); return -1; }
    m->audio_position+=(uint32_t)rc;
    return rc;
}
void p4_golden_movie_close(P4GoldenMovie *m)
{
    if (!m) return;
    hw_close(m); replay_free(&m->replay);
    p4_golden_hca_close(m->hca); p4_golden_adx_close(m->adx);
    av_packet_free(&m->packet); av_frame_free(&m->frame); avcodec_free_context(&m->codec);
    p4_usm_close(m->demux); free(m->audio); free(m);
}
int p4_golden_movie_rgba(struct SwsContext **context, const P4Mpeg2Frame *f,
                          uint8_t *rgba, int width, int height)
{
    if (!context || !f || !rgba || width<=0 || width>8192 || height<=0 || height>8192) return -1;
    *context=sws_getCachedContext(*context,f->width,f->height,AV_PIX_FMT_YUV420P,
                                  width,height,AV_PIX_FMT_RGBA,SWS_BILINEAR,NULL,NULL,NULL);
    if (!*context) return -1;
    int matrix=f->colorspace==AVCOL_SPC_BT709 ? SWS_CS_ITU709 :
               f->colorspace==AVCOL_SPC_BT2020_NCL ? SWS_CS_BT2020 : SWS_CS_ITU601;
    if (sws_setColorspaceDetails(*context,sws_getCoefficients(matrix),f->color_range==2,
                                 sws_getCoefficients(matrix),1,0,1<<16,1<<16)<0) return -1;
    const uint8_t *src[4]={f->plane[0],f->plane[1],f->plane[2],NULL};
    int stride[4]={f->stride[0],f->stride[1],f->stride[2],0};
    uint8_t *dst[4]={rgba,NULL,NULL,NULL};
    int dst_stride[4]={width*4,0,0,0};
    return sws_scale(*context,src,stride,0,f->height,dst,dst_stride)==height ? 0 : -1;
}
