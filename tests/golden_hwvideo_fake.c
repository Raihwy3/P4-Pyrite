/* A stand-in for src/platform/golden/golden_hwvideo.c in golden_hwvideo_player_test: the same p4_hwvp9_* interface on top of libavcodec, with the
 * misbehaviour a real MediaCodec decoder can show, selected by P4_FAKE_HW (comma separated):
 *   refuse        open fails (no decoder)
 *   delay=N       the decoder holds N pictures before it returns the first (default 3)
 *   inputs=N      only N packets may be queued before a picture is taken (default 5)
 *   badpic=N      picture N has a wrong luma sample
 *   fail=N        the decoder reports an error when picture N is due
 *   stall=N       picture N never arrives
 *   early=N       the stream ends after N pictures
 *   order=N       picture N carries the wrong index
 *   layout=N      take() refuses picture N's layout
 *   size          the output size differs from the stream's */
#include "p4pc/golden_hwvideo.h"
#include "p4pc/hostpath.h"

#include <libavcodec/avcodec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int64_t index; uint8_t *plane[3]; } Pic;
struct P4HwVp9 {
    AVCodecContext *ctx;
    AVPacket *pkt;
    AVFrame *frame;
    int width, height;
    Pic queue[64];
    int head, count;
    int eos_in, out_n, delay, inputs;
    int badpic, fail, stall, early, order, layout, size;
    int held;
    Pic held_pic;
    P4HwVp9Info info;
};

static int opt(const char *name, int def)
{
    const char *e = p4_host_getenv("P4_FAKE_HW"), *p;
    size_t n = strlen(name);
    for (p = e; p && (p = strstr(p, name)); p += n)
        if ((p == e || p[-1] == ',') && (p[n] == '=' || p[n] == ',' || p[n] == 0)) return p[n] == '=' ? atoi(p + n + 1) : 1;
    return def;
}

int p4_hwvp9_supported(void) { return 1; }
P4HwVp9 *p4_hwvp9_open(int width, int height, int fps_n, int fps_d, char *why, size_t whylen)
{
    P4HwVp9 *d;
    const AVCodec *c = avcodec_find_decoder(AV_CODEC_ID_VP9);
    (void)fps_n; (void)fps_d;
    if (why && whylen) why[0] = 0;
    if (opt("refuse", 0)) { if (why) snprintf(why, whylen, "fake: refused"); return NULL; }
    d = calloc(1, sizeof *d);
    if (!d || !c) return NULL;
    d->ctx = avcodec_alloc_context3(c);
    d->pkt = av_packet_alloc();
    d->frame = av_frame_alloc();
    d->ctx->thread_count = 1;
    if (avcodec_open2(d->ctx, c, NULL) < 0) return NULL;
    d->width = width; d->height = height;
    d->delay = opt("delay", 3); d->inputs = opt("inputs", 5);
    d->badpic = opt("badpic", -1); d->fail = opt("fail", -1); d->stall = opt("stall", -1); d->early = opt("early", -1);
    d->order = opt("order", -1); d->layout = opt("layout", -1); d->size = opt("size", 0);
    snprintf(d->info.name, sizeof d->info.name, "fake");
    d->info.width = width + (d->size ? 2 : 0); d->info.height = height;
    return d;
}
void p4_hwvp9_close(P4HwVp9 *d)
{
    if (!d) return;
    for (int i = 0; i < d->count; ++i) for (int c = 0; c < 3; ++c) free(d->queue[(d->head + i) % 64].plane[c]);
    for (int c = 0; c < 3; ++c) free(d->held_pic.plane[c]);
    av_packet_free(&d->pkt); av_frame_free(&d->frame); avcodec_free_context(&d->ctx);
    free(d);
}
const P4HwVp9Info *p4_hwvp9_info(const P4HwVp9 *d) { return d ? &d->info : NULL; }

int p4_hwvp9_send(P4HwVp9 *d, const uint8_t *data, size_t size, int64_t index, int eos)
{
    if (!d) return -1;
    if (eos) { d->eos_in = 1; return 1; }
    if (d->count >= d->inputs) return 0;
    uint8_t *copy = calloc(1, size + AV_INPUT_BUFFER_PADDING_SIZE);
    if (!copy) return -1;
    memcpy(copy, data, size);
    av_packet_unref(d->pkt);
    d->pkt->data = copy; d->pkt->size = (int)size;
    int rc = avcodec_send_packet(d->ctx, d->pkt);
    d->pkt->data = NULL; d->pkt->size = 0;
    free(copy);
    if (rc < 0) return -1;
    av_frame_unref(d->frame);
    if (avcodec_receive_frame(d->ctx, d->frame) < 0) return -1;
    Pic *p = &d->queue[(d->head + d->count) % 64];
    p->index = index;
    for (int c = 0; c < 3; ++c) {
        int w = c ? (d->width + 1) / 2 : d->width, h = c ? (d->height + 1) / 2 : d->height;
        p->plane[c] = malloc((size_t)w * (size_t)h);
        for (int y = 0; y < h; ++y) memcpy(p->plane[c] + (size_t)y * w, d->frame->data[c] + (size_t)y * d->frame->linesize[c], (size_t)w);
    }
    ++d->count;
    return 1;
}
int p4_hwvp9_receive(P4HwVp9 *d, int64_t timeout_us, int64_t *index)
{
    (void)timeout_us;
    if (!d || d->held) return -1;
    if (d->fail == d->out_n) return -1;
    if (d->stall >= 0 && d->out_n >= d->stall) return 0;
    if (d->early >= 0 && d->out_n >= d->early) return 2;
    if (d->count == 0 && d->eos_in) return 2;
    if (d->count <= d->delay && !d->eos_in) return 0;
    if (d->count == 0) return 0;
    d->held_pic = d->queue[d->head];
    d->head = (d->head + 1) % 64; --d->count;
    d->held = 1;
    *index = d->order == d->out_n ? d->held_pic.index + 1 : d->held_pic.index;
    return 1;
}
void p4_hwvp9_drop(P4HwVp9 *d)
{
    if (!d || !d->held) return;
    for (int c = 0; c < 3; ++c) { free(d->held_pic.plane[c]); d->held_pic.plane[c] = NULL; }
    d->held = 0; ++d->out_n;
}
int p4_hwvp9_take(P4HwVp9 *d, uint8_t *const dst[3], const int stride[3])
{
    int rc = 0;
    if (!d || !d->held) return -1;
    if (d->layout == d->out_n) rc = -1;
    else
        for (int c = 0; c < 3; ++c) {
            int w = c ? (d->width + 1) / 2 : d->width, h = c ? (d->height + 1) / 2 : d->height;
            for (int y = 0; y < h; ++y) memcpy(dst[c] + (size_t)y * stride[c], d->held_pic.plane[c] + (size_t)y * w, (size_t)w);
        }
    if (rc == 0 && d->badpic == d->out_n) dst[0][0] ^= 0x55;
    p4_hwvp9_drop(d);
    return rc;
}
