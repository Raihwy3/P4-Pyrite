/* golden_hwvideo_test: the hardware VP9 decoder (src/platform/golden/golden_hwvideo.c) against libavcodec.
 *
 *   golden_hwvideo_test                  the embedded synthetic streams (tests/golden_hwvideo_streams.h)
 *   golden_hwvideo_test --ivf FILE...    IVF files (e.g. 720p/1080p libvpx streams kept outside the repository)
 *   options: --require-hw   fail when the hardware decoder was not used for a stream (default: a refusal is a pass, the player falls back)
 *            --bench N      after the comparison, decode each IVF N times flat out with each decoder and print ms and CPU ms per picture
 *
 * Every platform checks p4_vp9_frame_colour against the colour libavcodec puts on each frame. Where a hardware decoder exists, every picture it
 * decodes is compared byte for byte with libavcodec's (VP9 decoding is exact by specification): all three planes, all visible samples. */
#define _GNU_SOURCE
#include "p4pc/golden_hwvideo.h"

#include <libavcodec/avcodec.h>
#include <libavutil/frame.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "golden_hwvideo_streams.h"

typedef struct {
    const uint8_t *bytes;
    size_t size;
    int width, height, count;
    uint32_t fps_n, fps_d;
    size_t *offset;  /* frame payloads (after the 12-byte frame header) */
    uint32_t *length;
} Ivf;

static uint32_t le32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

static int ivf_parse(Ivf *v, const uint8_t *b, size_t n)
{
    size_t pos = 32;
    int cap = 0;
    memset(v, 0, sizeof *v);
    if (n < 32 || memcmp(b, "DKIF", 4) || memcmp(b + 8, "VP90", 4)) return -1;
    v->bytes = b; v->size = n;
    v->width = b[12] | b[13] << 8; v->height = b[14] | b[15] << 8;
    v->fps_n = le32(b + 16); v->fps_d = le32(b + 20);
    while (pos + 12 <= n) {
        uint32_t len = le32(b + pos);
        if (pos + 12 + len > n) return -1;
        if (v->count == cap) {
            cap = cap ? cap * 2 : 64;
            v->offset = realloc(v->offset, (size_t)cap * sizeof *v->offset);
            v->length = realloc(v->length, (size_t)cap * sizeof *v->length);
            if (!v->offset || !v->length) return -1;
        }
        v->offset[v->count] = pos + 12; v->length[v->count] = len; ++v->count;
        pos += 12 + len;
    }
    return v->count ? 0 : -1;
}
static void ivf_free(Ivf *v) { free(v->offset); free(v->length); }

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    uint8_t *b;
    long n;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    b = n > 0 ? malloc((size_t)n) : NULL;
    if (b && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = NULL; }
    fclose(f);
    *size = b ? (size_t)n : 0;
    return b;
}

enum { CL_MONO, CL_PROCESS, CL_THREAD };
#if defined(__linux__) || defined(__APPLE__)
static double now(int c)
{
    struct timespec t;
    clock_gettime(c == CL_MONO ? CLOCK_MONOTONIC : c == CL_PROCESS ? CLOCK_PROCESS_CPUTIME_ID : CLOCK_THREAD_CPUTIME_ID, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec * 1e-6;
}
#else /* the timings are Android/Linux numbers; elsewhere only the comparison matters */
static double now(int c) { (void)c; return (double)clock() * 1e3 / CLOCKS_PER_SEC; }
#endif

/* ---- libavcodec ---------------------------------------------------------------------------------- */
typedef struct { AVCodecContext *ctx; AVPacket *pkt; } Sw;
static int sw_open(Sw *s)
{
    const AVCodec *c = avcodec_find_decoder(AV_CODEC_ID_VP9);
    memset(s, 0, sizeof *s);
    if (!c) return -1;
    s->ctx = avcodec_alloc_context3(c);
    s->pkt = av_packet_alloc();
    if (!s->ctx || !s->pkt) return -1;
    s->ctx->thread_count = 1;
    return avcodec_open2(s->ctx, c, NULL);
}
static void sw_close(Sw *s) { av_packet_free(&s->pkt); avcodec_free_context(&s->ctx); }
/* Decodes packet i (padded copy) into *out (cleared first). 0 ok. */
static int sw_decode(Sw *s, const Ivf *v, int i, AVFrame *out)
{
    uint8_t *copy = calloc(1, v->length[i] + AV_INPUT_BUFFER_PADDING_SIZE);
    int rc;
    if (!copy) return -1;
    memcpy(copy, v->bytes + v->offset[i], v->length[i]);
    av_packet_unref(s->pkt);
    s->pkt->data = copy; s->pkt->size = (int)v->length[i]; s->pkt->pts = i;
    rc = avcodec_send_packet(s->ctx, s->pkt);
    s->pkt->data = NULL; s->pkt->size = 0;
    free(copy);
    if (rc < 0) return -1;
    av_frame_unref(out);
    return avcodec_receive_frame(s->ctx, out) == 0 ? 0 : -1;
}

/* ---- the comparison ------------------------------------------------------------------------------- */
#define RING 64
static int g_failed;
static int g_require_hw;
#define FAIL(...) do { fprintf(stderr, "FAIL: "); fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); g_failed = 1; } while (0)

static int planes_equal(const AVFrame *f, uint8_t *const p[3], const int st[3], int w, int h, long *first_bad)
{
    for (int c = 0; c < 3; ++c) {
        int pw = c ? (w + 1) / 2 : w, ph = c ? (h + 1) / 2 : h;
        for (int y = 0; y < ph; ++y) {
            const uint8_t *a = f->data[c] + (size_t)y * (size_t)f->linesize[c], *b = p[c] + (size_t)y * (size_t)st[c];
            if (memcmp(a, b, (size_t)pw)) {
                int x = 0;
                while (a[x] == b[x]) ++x;
                *first_bad = (long)c * 100000000L + (long)y * 10000L + x;
                return 0;
            }
        }
    }
    return 1;
}

static int check_stream(const char *name, const Ivf *v, int expect_cs, int expect_full)
{
    Sw sw;
    AVFrame *ring[RING] = {0};
    int colour_bad = 0, cs = 2, full = 0, got = 0, hw_i = 0, sw_i = 0, eos = 0, compared = 0, mismatches = 0, hw_used = 0;
    char why[160] = "";
    P4HwVp9 *hw = NULL;
    uint8_t *planes[3] = {0};
    int stride[3];
    double t0 = now(CL_MONO);

    if (sw_open(&sw)) { FAIL("%s: libavcodec VP9 decoder missing", name); return -1; }
    hw = p4_hwvp9_open(v->width, v->height, (int)v->fps_n, (int)v->fps_d, why, sizeof why);
    if (hw) {
        int w = v->width, h = v->height;
        stride[0] = (w + 63) & ~63; stride[1] = stride[2] = (((w + 1) / 2) + 63) & ~63;
        planes[0] = calloc(1, (size_t)stride[0] * (size_t)(h + 1));
        planes[1] = calloc(1, (size_t)stride[1] * (size_t)((h + 1) / 2 + 1));
        planes[2] = calloc(1, (size_t)stride[2] * (size_t)((h + 1) / 2 + 1));
        if (!planes[0] || !planes[1] || !planes[2]) return -1;
    } else {
        printf("%s: no hardware decoder (%s)\n", name, why[0] ? why : "unsupported");
        if (g_require_hw) FAIL("%s: hardware decoder required but unavailable", name);
    }
    for (int i = 0; i < RING; ++i) ring[i] = av_frame_alloc();

    for (int idle = 0; got < v->count;) {
        int64_t index;
        int r;
        if (idle > 500) { FAIL("%s: stalled after %d pictures", name, got); break; }
        /* libavcodec runs ahead of the hardware by at most 16 packets, so the ring always holds the picture the hardware returns */
        if (sw_i < v->count && (!hw || sw_i < hw_i + 16)) {
            AVFrame *f = ring[sw_i % RING];
            int key = 0, ccs = 0, cfull = 0, c;
            if (sw_decode(&sw, v, sw_i, f)) { FAIL("%s: libavcodec failed on packet %d", name, sw_i); break; }
            c = p4_vp9_frame_colour(v->bytes + v->offset[sw_i], v->length[sw_i], &key, &ccs, &cfull);
            if (c < 0) { FAIL("%s: p4_vp9_frame_colour failed on packet %d", name, sw_i); ++colour_bad; }
            if (c > 0) { cs = ccs; full = cfull; }
            if (c >= 0 && (cs != (int)f->colorspace || full != (f->color_range == AVCOL_RANGE_JPEG))) {
                FAIL("%s: packet %d colour %d/%d, libavcodec %d/%d", name, sw_i, cs, full, (int)f->colorspace, f->color_range == AVCOL_RANGE_JPEG);
                ++colour_bad;
            }
            if (sw_i == 0 && (!key || cs != expect_cs || full != expect_full)) {
                FAIL("%s: first picture colour %d/%d (key %d), expected %d/%d", name, cs, full, key, expect_cs, expect_full);
                ++colour_bad;
            }
            ++sw_i;
            if (!hw) { ++got; continue; }
        }
        if (!hw) continue;
        if (hw_i < v->count && hw_i < sw_i) {
            r = p4_hwvp9_send(hw, v->bytes + v->offset[hw_i], v->length[hw_i], hw_i, 0);
            if (r < 0) { snprintf(why, sizeof why, "queueing packet %d failed", hw_i); goto refused; }
            if (r > 0) ++hw_i;
        } else if (hw_i == v->count && !eos) {
            r = p4_hwvp9_send(hw, NULL, 0, 0, 1);
            if (r < 0) { snprintf(why, sizeof why, "queueing the end of stream failed"); goto refused; }
            if (r > 0) eos = 1;
        }
        r = p4_hwvp9_receive(hw, (hw_i > got || eos) ? 20000 : 0, &index);
        idle = r == 0 ? idle + 1 : 0;
        if (r < 0) { snprintf(why, sizeof why, "dequeue failed after %d pictures", got); goto refused; }
        if (r == 2) {
            if (got < v->count) { snprintf(why, sizeof why, "the stream ended after %d of %d pictures", got, v->count); goto refused; }
            break;
        }
        if (r == 1) {
            long bad = 0;
            if (index != got) { FAIL("%s: picture %d came back with index %lld", name, got, (long long)index); p4_hwvp9_drop(hw); break; }
            if (!hw_used) {
                const P4HwVp9Info *in = p4_hwvp9_info(hw);
                printf("%s: decoder %s software=%d format=%d stride=%d slice=%d crop=%d,%d size=%dx%d codec colour standard=%d range=%d\n", name, in->name,
                       in->software, in->color_format, in->stride, in->slice_height, in->crop_left, in->crop_top, in->width, in->height,
                       in->codec_standard, in->codec_range);
                if (in->width != v->width || in->height != v->height) { snprintf(why, sizeof why, "output %dx%d, stream %dx%d", in->width, in->height, v->width, v->height); p4_hwvp9_drop(hw); goto refused; }
            }
            hw_used = 1;
            if (p4_hwvp9_take(hw, planes, stride)) { snprintf(why, sizeof why, "unsupported output layout"); goto refused; }
            if (!planes_equal(ring[got % RING], planes, stride, v->width, v->height, &bad)) {
                ++mismatches;
                if (mismatches <= 3) FAIL("%s: picture %d differs from libavcodec (first sample plane %ld row %ld x %ld)", name, got, bad / 100000000L, (bad / 10000L) % 10000L, bad % 10000L);
            }
            ++compared;
            ++got;
        }
    }
    goto finish;
refused:
    if (hw_used && got > 0) {
        FAIL("%s: hardware decoder failed after %d pictures: %s", name, got, why);
    } else {
        printf("%s: hardware decoder refused: %s\n", name, why);
        if (g_require_hw) FAIL("%s: hardware decoder required: %s", name, why);
    }
finish:
    printf("%s: %d packets, colour %s, %d pictures compared with the hardware decoder, %d differ\n", name, v->count, colour_bad ? "MISMATCH" : "ok", compared, mismatches);
    if (hw && hw_used && !compared) FAIL("%s: no hardware picture compared", name);
    for (int i = 0; i < RING; ++i) av_frame_free(&ring[i]);
    p4_hwvp9_close(hw);
    for (int c = 0; c < 3; ++c) free(planes[c]);
    sw_close(&sw);
    printf("%s: %.0f ms\n", name, now(CL_MONO) - t0);
    return mismatches || colour_bad ? -1 : 0;
}

/* ---- the benchmark ---------------------------------------------------------------------------------- */
#ifdef __linux__
static void cpu_stat(double *busy, double *total)
{
    FILE *f = fopen("/proc/stat", "r");
    unsigned long long u = 0, n = 0, s = 0, id = 0, io = 0, irq = 0, sirq = 0, st = 0;
    char line[256];
    *busy = *total = 0;
    if (!f) return;
    if (fgets(line, sizeof line, f) && sscanf(line, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &u, &n, &s, &id, &io, &irq, &sirq, &st) >= 4) {
        *total = (double)(u + n + s + id + io + irq + sirq + st);
        *busy = *total - (double)(id + io);
    }
    fclose(f);
}
#else
static void cpu_stat(double *busy, double *total) { *busy = *total = 0; }
#endif

static int bench_hw(const Ivf *v, int loops)
{
    P4HwVp9 *hw = p4_hwvp9_open(v->width, v->height, (int)v->fps_n, (int)v->fps_d, NULL, 0);
    uint8_t *planes[3];
    int stride[3] = {(v->width + 63) & ~63, (((v->width + 1) / 2) + 63) & ~63, (((v->width + 1) / 2) + 63) & ~63};
    double take_ms = 0, w0, c0, p0, b0, t0, b1, t1;
    int got = 0, total = v->count * loops;

    if (!hw) return -1;
    for (int c = 0; c < 3; ++c) planes[c] = calloc(1, (size_t)stride[c] * (size_t)(v->height + 1));
    cpu_stat(&b0, &t0);
    w0 = now(CL_MONO); c0 = now(CL_PROCESS); p0 = now(CL_THREAD);
    {
        int sent = 0, eos = 0;
        while (got < total) {
            int64_t index;
            int r;
            while (sent < total && sent - got < 8) {
                int k = sent % v->count;
                r = p4_hwvp9_send(hw, v->bytes + v->offset[k], v->length[k], sent, 0);
                if (r < 0) { fprintf(stderr, "bench: send failed\n"); return -1; }
                if (!r) break;
                ++sent;
            }
            if (sent == total && !eos) { r = p4_hwvp9_send(hw, NULL, 0, 0, 1); if (r > 0) eos = 1; }
            r = p4_hwvp9_receive(hw, 20000, &index);
            if (r == 1) {
                double a = now(CL_MONO);
                if (p4_hwvp9_take(hw, planes, stride)) { fprintf(stderr, "bench: take failed\n"); return -1; }
                take_ms += now(CL_MONO) - a;
                ++got;
            } else if (r < 0 || r == 2) {
                fprintf(stderr, "bench: receive %d after %d\n", r, got);
                return -1;
            }
        }
    }
    {
        double w = now(CL_MONO) - w0, c = now(CL_PROCESS) - c0, p = now(CL_THREAD) - p0;
        cpu_stat(&b1, &t1);
        printf("BENCH hw %dx%d pictures=%d wall_ms_per_picture=%.3f process_cpu_ms_per_picture=%.3f thread_cpu_ms_per_picture=%.3f copy_ms_per_picture=%.3f system_cpu_pct_of_all_cores=%.1f\n",
               v->width, v->height, total, w / total, c / total, p / total, take_ms / total, t1 > t0 ? 100.0 * (b1 - b0) / (t1 - t0) : 0.0);
    }
    p4_hwvp9_close(hw);
    for (int c = 0; c < 3; ++c) free(planes[c]);
    return 0;
}

static int bench_sw(const Ivf *v, int loops)
{
    Sw sw;
    AVFrame *f = av_frame_alloc();
    double w0, c0, b0, t0, b1, t1;
    int n = 0;

    if (sw_open(&sw) || !f) return -1;
    cpu_stat(&b0, &t0);
    w0 = now(CL_MONO); c0 = now(CL_PROCESS);
    for (int l = 0; l < loops; ++l)
        for (int i = 0; i < v->count; ++i) {
            if (sw_decode(&sw, v, i, f)) { fprintf(stderr, "bench: libavcodec failed\n"); return -1; }
            ++n;
        }
    {
        double w = now(CL_MONO) - w0, c = now(CL_PROCESS) - c0;
        cpu_stat(&b1, &t1);
        printf("BENCH sw %dx%d pictures=%d wall_ms_per_picture=%.3f process_cpu_ms_per_picture=%.3f system_cpu_pct_of_all_cores=%.1f\n", v->width, v->height, n, w / n, c / n,
               t1 > t0 ? 100.0 * (b1 - b0) / (t1 - t0) : 0.0);
    }
    av_frame_free(&f);
    sw_close(&sw);
    return 0;
}

int main(int argc, char **argv)
{
    int bench = 0, files = 0;
    Ivf v;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--require-hw")) g_require_hw = 1;
        else if (!strcmp(argv[i], "--bench") && i + 1 < argc) bench = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--ivf")) { files = i + 1; break; }
        else { fprintf(stderr, "usage: golden_hwvideo_test [--require-hw] [--bench N] [--ivf FILE...]\n"); return 2; }
    }
    printf("hardware decoder support: %s\n", p4_hwvp9_supported() ? "yes" : "no");
    if (!files) {
        struct { const char *name; const unsigned char *data; size_t size; int cs, full; } s[] = {
            {"small_a", k_small_a, sizeof k_small_a, 1, 0}, {"small_b", k_small_b, sizeof k_small_b, 6, 1}, {"small_c", k_small_c, sizeof k_small_c, 1, 0}};
        for (size_t i = 0; i < sizeof s / sizeof *s; ++i) {
            if (ivf_parse(&v, s[i].data, s[i].size)) { FAIL("%s: bad fixture", s[i].name); continue; }
            check_stream(s[i].name, &v, s[i].cs, s[i].full);
            ivf_free(&v);
        }
    } else {
        for (int i = files; i < argc; ++i) {
            size_t n;
            uint8_t *b = read_file(argv[i], &n);
            if (!b || ivf_parse(&v, b, n)) { FAIL("%s: cannot read the IVF", argv[i]); continue; }
            /* the first picture's colour is whatever the stream says: take libavcodec's as the expectation */
            {
                Sw sw; AVFrame *f = av_frame_alloc(); int cs = 2, full = 0;
                if (!sw_open(&sw) && f && !sw_decode(&sw, &v, 0, f)) { cs = (int)f->colorspace; full = f->color_range == AVCOL_RANGE_JPEG; }
                av_frame_free(&f); sw_close(&sw);
                check_stream(argv[i], &v, cs, full);
            }
            for (int pass = 0; pass < (bench ? 2 : 0); ++pass) {
                if (bench_sw(&v, bench)) FAIL("%s: software bench failed", argv[i]);
                if (bench_hw(&v, bench)) printf("BENCH hw unavailable\n");
            }
            ivf_free(&v);
            free(b);
        }
    }
    printf("%s\n", g_failed ? "FAILED" : "PASSED");
    return g_failed ? 1 : 0;
}
