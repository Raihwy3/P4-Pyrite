/* golden_hwvideo_player_test: Golden's movie player with a hardware decoder that misbehaves (tests/golden_hwvideo_fake.c, libavcodec behind the
 * hardware interface): every way the decoder can fail must end with the same pictures, in the same order, as a player that only has libavcodec, and the
 * pictures already handed out stay valid while it carries on. The synthetic movie is a USM built here around the embedded libvpx streams. */
#include "p4pc/golden_hwvideo.h"
#include "p4pc/golden_movie.h"
#include "p4pc/game_mode.h"
#include "p4pc/os.h"
#include "mpeg2_dec.h"

#include <libavcodec/avcodec.h>
#include <libavutil/frame.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "golden_hwvideo_streams.h"

static void be32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static uint32_t le32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

typedef struct { uint8_t *b; size_t n, cap; } Buf;
static void put(Buf *o, const void *d, size_t n)
{
    if (o->n + n > o->cap) { o->cap = (o->n + n) * 2; o->b = realloc(o->b, o->cap); }
    memcpy(o->b + o->n, d, n);
    o->n += n;
}
/* A one-row @UTF table of u32 columns. */
static void utf(Buf *o, const char *name, const char *const col[], const uint32_t val[], int n)
{
    uint8_t schema[16 * 5], body[16 * 4], strings[512] = {0}, header[24], packet[1024];
    size_t sn = 1, np = 0;
    uint32_t off[17];
    for (int i = 0; i < n; ++i) { off[i] = (uint32_t)sn; memcpy(strings + sn, col[i], strlen(col[i]) + 1); sn += strlen(col[i]) + 1; }
    off[n] = (uint32_t)sn; memcpy(strings + sn, name, strlen(name) + 1); sn += strlen(name) + 1;
    for (int i = 0; i < n; ++i) { schema[i * 5] = 0x54; be32(schema + i * 5 + 1, off[i]); be32(body + i * 4, val[i]); }
    uint32_t ro = 24 + (uint32_t)n * 5, so = ro + (uint32_t)n * 4, dof = so + (uint32_t)sn;
    header[0] = 0; header[1] = 1; header[2] = (uint8_t)(ro >> 8); header[3] = (uint8_t)ro;
    be32(header + 4, so); be32(header + 8, dof); be32(header + 12, off[n]);
    header[16] = 0; header[17] = (uint8_t)n; header[18] = (uint8_t)((n * 4) >> 8); header[19] = (uint8_t)(n * 4); be32(header + 20, 1);
    memcpy(packet + np, header, 24); np += 24;
    memcpy(packet + np, schema, (size_t)n * 5); np += (size_t)n * 5;
    memcpy(packet + np, body, (size_t)n * 4); np += (size_t)n * 4;
    memcpy(packet + np, strings, sn); np += sn;
    put(o, "@UTF", 4);
    uint8_t len[4]; be32(len, (uint32_t)np); put(o, len, 4);
    put(o, packet, np);
}
static void chunk(Buf *o, const char *tag, const uint8_t *payload, size_t n, int kind)
{
    uint8_t h[32] = {0};
    memcpy(h, tag, 4);
    be32(h + 4, (uint32_t)(24 + n));
    h[9] = 24; h[15] = (uint8_t)kind;
    be32(h + 20, 3000);
    put(o, h, 32);
    put(o, payload, n);
}

/* The movie: header chunks, then one chunk per VP9 frame (the first carries the IVF header). */
static uint8_t *make_usm(const unsigned char *ivf, size_t size, uint32_t dw, uint32_t dh, size_t *out_size)
{
    Buf o = {0}, t = {0};
    uint32_t w = (uint32_t)(ivf[12] | ivf[13] << 8), h = (uint32_t)(ivf[14] | ivf[15] << 8), fn = le32(ivf + 16), fd = le32(ivf + 20), frames = 0;
    size_t pos = 32;
    const char *dir_cols[] = {"fmtver"};
    const uint32_t dir_vals[] = {1};
    const char *vc[] = {"mpeg_codec", "width", "height", "disp_width", "disp_height", "total_frames", "framerate_n", "framerate_d"};
    for (size_t p = 32; p + 12 <= size; p += 12 + le32(ivf + p)) ++frames;
    {
        const uint32_t vv[] = {9, w, h, dw, dh, frames, fn, fd};
        utf(&t, "CRID", dir_cols, dir_vals, 1);
        chunk(&o, "CRID", t.b, t.n, 1);
        t.n = 0;
        utf(&t, "VIDEO_HDRINFO", vc, vv, 8);
        chunk(&o, "@SFV", t.b, t.n, 1);
    }
    for (uint32_t i = 0; i < frames; ++i) {
        size_t n = 12 + le32(ivf + pos);
        Buf p = {0};
        if (i == 0) put(&p, ivf, 32);
        put(&p, ivf + pos, n);
        chunk(&o, "@SFV", p.b, p.n, 0);
        free(p.b);
        pos += n;
    }
    free(t.b);
    *out_size = o.n;
    return o.b;
}

typedef struct { const uint8_t *b; size_t n; } Mem;
static int mem_read(void *ctx, uint64_t off, void *out, size_t n)
{
    const Mem *m = ctx;
    if (off > m->n || n > m->n - off) return -1;
    memcpy(out, m->b + off, n);
    return 0;
}

/* The reference: libavcodec alone, every picture kept (display crop, tight rows). */
typedef struct { uint8_t *plane[3]; int cs, full; } Ref;
static int reference(const unsigned char *ivf, size_t size, int w, int h, Ref *ref, int max)
{
    const AVCodec *c = avcodec_find_decoder(AV_CODEC_ID_VP9);
    AVCodecContext *x = avcodec_alloc_context3(c);
    AVPacket *pkt = av_packet_alloc();
    AVFrame *f = av_frame_alloc();
    int n = 0;
    x->thread_count = 1;
    if (avcodec_open2(x, c, NULL) < 0) return -1;
    for (size_t p = 32; p + 12 <= size && n < max; p += 12 + le32(ivf + p)) {
        uint32_t len = le32(ivf + p);
        uint8_t *copy = calloc(1, len + AV_INPUT_BUFFER_PADDING_SIZE);
        memcpy(copy, ivf + p + 12, len);
        pkt->data = copy; pkt->size = (int)len;
        if (avcodec_send_packet(x, pkt) < 0 || avcodec_receive_frame(x, f) < 0) return -1;
        pkt->data = NULL; pkt->size = 0;
        free(copy);
        for (int k = 0; k < 3; ++k) {
            int pw = k ? (w + 1) / 2 : w, ph = k ? (h + 1) / 2 : h;
            ref[n].plane[k] = malloc((size_t)pw * (size_t)ph);
            for (int y = 0; y < ph; ++y) memcpy(ref[n].plane[k] + (size_t)y * pw, f->data[k] + (size_t)y * f->linesize[k], (size_t)pw);
        }
        ref[n].cs = (int)f->colorspace; ref[n].full = f->color_range == AVCOL_RANGE_JPEG;
        ++n;
    }
    av_frame_free(&f); av_packet_free(&pkt); avcodec_free_context(&x);
    return n;
}

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); ++failures; } } while (0)

typedef struct {
    const char *fake;          /* P4_FAKE_HW */
    const char *verify;        /* P4PC_MOVIE_HWVERIFY */
    int hw_frames;             /* expected pictures from the hardware decoder, -1: not checked */
    int fell_back;
    int active_at_end;
    const char *hwdecode;      /* P4PC_MOVIE_HWDECODE, NULL: auto */
} Case;

static void run_case(const char *stream, const unsigned char *ivf, size_t size, uint32_t dw, uint32_t dh, const Case *cs)
{
    size_t usm_size;
    uint8_t *usm = make_usm(ivf, size, dw, dh, &usm_size);
    Mem mem = {usm, usm_size};
    int w = ivf[12] | ivf[13] << 8, h = ivf[14] | ivf[15] << 8;
    Ref ref[64] = {0};
    AVFrame *held[64] = {0};
    int frames = reference(ivf, size, w, h, ref, 64), n = 0, rc;
    P4GoldenMovie *m = NULL;
    P4Mpeg2Frame f;
    P4GoldenMovieHw st;
    char tag[200];

    snprintf(tag, sizeof tag, "%s [%s verify=%s%s%s]", stream, cs->fake ? cs->fake : "", cs->verify ? cs->verify : "1", cs->hwdecode ? " hwdecode=" : "", cs->hwdecode ? cs->hwdecode : "");
    p4_os_setenv("P4_FAKE_HW", cs->fake ? cs->fake : "", 1);
    p4_os_setenv("P4PC_MOVIE_HWVERIFY", cs->verify ? cs->verify : "1", 1);
    p4_os_setenv("P4PC_MOVIE_HWDECODE", cs->hwdecode ? cs->hwdecode : "auto", 1);
    CHECK(frames > 0 && !p4_golden_movie_open(&m, mem_read, &mem, usm_size, 0, 0), "%s: open", tag);
    if (!m) { free(usm); return; }
    while ((rc = p4_golden_movie_next(m, &f)) > 0 && n < 64) {
        held[n] = av_frame_alloc();
        CHECK(f.av && av_frame_ref(held[n], f.av) == 0, "%s: hold picture %d", tag, n);
        CHECK(f.width == (int)dw && f.height == (int)dh, "%s: picture %d is %dx%d", tag, n, f.width, f.height);
        CHECK(n >= frames || (f.colorspace == ref[n].cs && (f.color_range == 2) == ref[n].full), "%s: picture %d colour %d/%d, libavcodec %d/%d", tag, n, f.colorspace, f.color_range,
              n < frames ? ref[n].cs : -1, n < frames ? ref[n].full + 1 : -1);
        ++n;
    }
    CHECK(rc == 0, "%s: ended with %d after %d pictures", tag, rc, n);
    CHECK(n == frames, "%s: %d pictures, libavcodec gives %d", tag, n, frames);
    /* every held picture is still intact after the player went on (and after a fall-back replaced the decoder) */
    for (int i = 0; i < n && i < frames; ++i) {
        for (int k = 0; k < 3; ++k) {
            int pw = k ? ((int)dw + 1) / 2 : (int)dw, ph = k ? ((int)dh + 1) / 2 : (int)dh, rw = k ? (w + 1) / 2 : w, bad = 0;
            for (int y = 0; y < ph && !bad; ++y) bad = memcmp(held[i]->data[k] + (size_t)y * held[i]->linesize[k], ref[i].plane[k] + (size_t)y * rw, (size_t)pw) != 0;
            CHECK(!bad, "%s: picture %d plane %d differs from libavcodec", tag, i, k);
        }
    }
    p4_golden_movie_hw_status(m, &st);
    printf("%-60s hw=%d sw=%d fell_back=%d active=%d  %s\n", tag, st.hw_frames, st.sw_frames, st.fell_back, st.active, st.note);
    CHECK(cs->hw_frames < 0 || (int)st.hw_frames == cs->hw_frames, "%s: %u pictures from the hardware decoder, expected %d", tag, st.hw_frames, cs->hw_frames);
    CHECK((int)st.hw_frames + (int)st.sw_frames == n, "%s: %u + %u pictures counted, %d delivered", tag, st.hw_frames, st.sw_frames, n);
    CHECK(st.fell_back == cs->fell_back, "%s: fell_back %d, expected %d", tag, st.fell_back, cs->fell_back);
    CHECK(st.active == cs->active_at_end, "%s: hardware decoder active %d at the end, expected %d", tag, st.active, cs->active_at_end);
    p4_golden_movie_close(m);
    for (int i = 0; i < 64; ++i) { av_frame_free(&held[i]); for (int k = 0; k < 3; ++k) free(ref[i].plane[k]); }
    free(usm);
}

int main(void)
{
    static const struct { const char *name; const unsigned char *d; size_t n; uint32_t dw, dh; } streams[] = {
        {"small_a", k_small_a, sizeof k_small_a, 256, 144},
        {"small_a crop", k_small_a, sizeof k_small_a, 250, 140},
        {"small_b", k_small_b, sizeof k_small_b, 288, 160},
    };
    static const Case cases[] = {
        /* fake                  verify hw  fb act */
        {"",                     "1",  -1, 0, 1, NULL},                /* a decoder that works: all pictures from it, none from libavcodec */
        {"",                     "-1", -1, 0, 1, NULL},
        {"",                     "0",  -1, 0, 1, NULL},
        {"delay=0,inputs=1",     "1",  -1, 0, 1, NULL},                /* a decoder that takes one packet at a time and holds nothing */
        {"delay=8,inputs=12",    "1",  -1, 0, 1, NULL},                /* one that holds more pictures than the player queues packets: the queue grows */
        {"delay=8",              "1",   0, 1, 0, NULL},                /* ... and one whose input queue is too small for that deadlocks: given up (stall) */
        {"",                     "1",   0, 0, 0, "off"},               /* movie.hwdecode=off: libavcodec only, the decoder is never opened */
        {"refuse",               "1",   0, 0, 0, NULL},                /* no decoder */
        {"badpic=0",             "1",   0, 1, 0, NULL},                /* a wrong first picture is caught by the check against libavcodec */
        {"badpic=5",             "-1",  5, 1, 0, NULL},                /* ... and a later one when every picture is checked */
        {"fail=0",               "1",   0, 1, 0, NULL},                /* errors at the first picture ... */
        {"fail=6",               "1",   6, 1, 0, NULL},                /* ... in mid-stream (libavcodec replays from the last key frame) ... */
        {"fail=8",               "1",   8, 1, 0, NULL},                /* ... on the last picture */
        {"stall=3",              "1",   3, 1, 0, NULL},                /* a picture that never comes */
        {"early=7",              "1",   7, 1, 0, NULL},                /* an end of stream before the last picture (the demuxer is already at its end) */
        {"order=2",              "1",   2, 1, 0, NULL},                /* a picture with the wrong index */
        {"layout=4",             "1",   4, 1, 0, NULL},                /* an output layout the copy does not know */
        {"size",                 "1",   0, 1, 0, NULL},                /* an output size that is not the stream's */
    };
    for (size_t s = 0; s < sizeof streams / sizeof *streams; ++s)
        for (size_t c = 0; c < sizeof cases / sizeof *cases; ++c) {
            /* the 9-picture stream exercises every case; the others the common ones (they have fewer pictures than some cases' failure points) */
            if (s && !(1u << c & 0x5cbu)) continue;
            run_case(streams[s].name, streams[s].d, streams[s].n, streams[s].dw, streams[s].dh, &cases[c]);
        }
    printf("%s\n", failures ? "FAILED" : "PASSED");
    return failures ? 1 : 0;
}
