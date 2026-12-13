/* Hardware VP9 decode through the NDK's AMediaCodec (Android), byte-buffer output. See include/p4pc/golden_hwvideo.h and docs/golden_mode/movies.md.
 *
 * libmediandk is loaded with dlopen: the game links nothing new, a device without the library (or without a VP9 decoder) just reports "no decoder"
 * and the player decodes with libavcodec. The decoder is synchronous (dequeue/queue with short timeouts): the movie player asks for one picture per
 * game update and keeps a few packets queued ahead so the hardware works while the game does. */
#include "p4pc/golden_hwvideo.h"

#include <stdio.h>
#include <string.h>

#ifdef __ANDROID__
#include <dlfcn.h>
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaFormat.h>
#include <stdlib.h>

#define MIME_VP9 "video/x-vnd.on2.vp9"
#define COLOR_FORMAT_YUV420_PLANAR 19
#define COLOR_FORMAT_YUV420_SEMIPLANAR 21
#define COLOR_FORMAT_QCOM_NV12_32M 0x7FA30C04 /* QOMX_COLOR_FormatYUV420PackedSemiPlanar32m: NV12 with 128/32 alignment (Venus) */

/* API 21-27 functions are declared by the NDK headers; the dlsym'd table below names them all, so the symbols are only needed at run time. */
static struct {
    void *lib;
    AMediaCodec *(*createDecoderByType)(const char *);
    media_status_t (*configure)(AMediaCodec *, const AMediaFormat *, ANativeWindow *, AMediaCrypto *, uint32_t);
    media_status_t (*start)(AMediaCodec *);
    media_status_t (*stop)(AMediaCodec *);
    media_status_t (*del)(AMediaCodec *);
    ssize_t (*dequeueInput)(AMediaCodec *, int64_t);
    uint8_t *(*getInput)(AMediaCodec *, size_t, size_t *);
    media_status_t (*queueInput)(AMediaCodec *, size_t, off_t, size_t, uint64_t, uint32_t);
    ssize_t (*dequeueOutput)(AMediaCodec *, AMediaCodecBufferInfo *, int64_t);
    uint8_t *(*getOutput)(AMediaCodec *, size_t, size_t *);
    AMediaFormat *(*getOutputFormat)(AMediaCodec *);
    media_status_t (*releaseOutput)(AMediaCodec *, size_t, bool);
    media_status_t (*getName)(AMediaCodec *, char **); /* API 28 */
    void (*releaseName)(AMediaCodec *, char *);   /* API 28 */
    AMediaFormat *(*fmtNew)(void);
    media_status_t (*fmtDelete)(AMediaFormat *);
    void (*setString)(AMediaFormat *, const char *, const char *);
    void (*setInt32)(AMediaFormat *, const char *, int32_t);
    bool (*getInt32)(AMediaFormat *, const char *, int32_t *);
    int loaded; /* 0 not tried, 1 ok, -1 failed */
} N;

static int load(void)
{
    if (N.loaded) return N.loaded > 0;
    N.loaded = -1;
    N.lib = dlopen("libmediandk.so", RTLD_NOW | RTLD_LOCAL);
    if (!N.lib) return 0;
#define SYM(field, name) do { *(void **)&N.field = dlsym(N.lib, name); if (!N.field) return 0; } while (0)
    SYM(createDecoderByType, "AMediaCodec_createDecoderByType");
    SYM(configure, "AMediaCodec_configure");
    SYM(start, "AMediaCodec_start");
    SYM(stop, "AMediaCodec_stop");
    SYM(del, "AMediaCodec_delete");
    SYM(dequeueInput, "AMediaCodec_dequeueInputBuffer");
    SYM(getInput, "AMediaCodec_getInputBuffer");
    SYM(queueInput, "AMediaCodec_queueInputBuffer");
    SYM(dequeueOutput, "AMediaCodec_dequeueOutputBuffer");
    SYM(getOutput, "AMediaCodec_getOutputBuffer");
    SYM(getOutputFormat, "AMediaCodec_getOutputFormat");
    SYM(releaseOutput, "AMediaCodec_releaseOutputBuffer");
    SYM(fmtNew, "AMediaFormat_new");
    SYM(fmtDelete, "AMediaFormat_delete");
    SYM(setString, "AMediaFormat_setString");
    SYM(setInt32, "AMediaFormat_setInt32");
    SYM(getInt32, "AMediaFormat_getInt32");
#undef SYM
    *(void **)&N.getName = dlsym(N.lib, "AMediaCodec_getName");           /* optional (API 28) */
    *(void **)&N.releaseName = dlsym(N.lib, "AMediaCodec_releaseName");
    N.loaded = 1;
    return 1;
}

struct P4HwVp9 {
    AMediaCodec *codec;
    int width, height;
    P4HwVp9Info info;
    int have_format;
    ssize_t held;            /* output buffer index held between receive and take/drop, -1 none */
    AMediaCodecBufferInfo held_info;
};

int p4_hwvp9_supported(void) { return load(); }

/* P4PC_MOVIE_HWTRACE=1: one line per MediaCodec call on stderr (logcat), for a phone whose decoder misbehaves. */
static int trace_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("P4PC_MOVIE_HWTRACE");
        on = e && e[0] == '1';
    }
    return on;
}
#define TRACE(...) do { if (trace_on()) { fprintf(stderr, "p4: hwvp9: " __VA_ARGS__); fputc(10, stderr); } } while (0)

static void note(char *why, size_t n, const char *s)
{
    if (why && n) snprintf(why, n, "%s", s);
}

static int is_software(const char *name)
{
    return !strncmp(name, "c2.android.", 11) || !strncmp(name, "OMX.google.", 11) || !strncmp(name, "c2.google.", 10) || strstr(name, ".sw.") != NULL;
}

P4HwVp9 *p4_hwvp9_open(int width, int height, int fps_n, int fps_d, char *why, size_t whylen)
{
    P4HwVp9 *d;
    AMediaFormat *f;
    media_status_t st;

    note(why, whylen, "");
    if (width <= 0 || height <= 0 || width > 8192 || height > 8192) {
        note(why, whylen, "unsupported frame size");
        return NULL;
    }
    if (!load()) {
        note(why, whylen, "libmediandk is not available");
        return NULL;
    }
    d = calloc(1, sizeof *d);
    if (!d) return NULL;
    d->width = width;
    d->height = height;
    d->held = -1;
    TRACE("createDecoderByType");
    d->codec = N.createDecoderByType(MIME_VP9);
    if (!d->codec) {
        note(why, whylen, "no VP9 decoder");
        goto fail;
    }
    TRACE("created %p", (void *)d->codec);
    snprintf(d->info.name, sizeof d->info.name, "?");
    if (N.getName) {
        char *name = NULL;
        if (N.getName(d->codec, &name) == AMEDIA_OK && name) {
            snprintf(d->info.name, sizeof d->info.name, "%s", name);
            if (N.releaseName) N.releaseName(d->codec, name);
            d->info.software = is_software(d->info.name);
        }
    }
    if (d->info.software) {
        note(why, whylen, "only a software VP9 decoder (no gain over libavcodec)");
        goto fail;
    }
    TRACE("codec %s", d->info.name);
    f = N.fmtNew();
    if (!f) goto fail;
    N.setString(f, "mime", MIME_VP9);
    N.setInt32(f, "width", width);
    N.setInt32(f, "height", height);
    if (fps_n > 0 && fps_d > 0) N.setInt32(f, "frame-rate", (fps_n + fps_d / 2) / fps_d);
    N.setInt32(f, "low-latency", 1);   /* API 30; older codecs ignore a key they do not know */
    N.setInt32(f, "priority", 0);      /* realtime (API 23) */
    TRACE("configure");
    st = N.configure(d->codec, f, NULL, NULL, 0);
    N.fmtDelete(f);
    TRACE("configure -> %d", (int)st);
    if (st != AMEDIA_OK) {
        note(why, whylen, "the decoder refused the configuration");
        goto fail;
    }
    TRACE("start");
    if (N.start(d->codec) != AMEDIA_OK) {
        note(why, whylen, "the decoder did not start");
        goto fail;
    }
    return d;
fail:
    p4_hwvp9_close(d);
    return NULL;
}

void p4_hwvp9_close(P4HwVp9 *d)
{
    if (!d) return;
    if (d->codec) {
        TRACE("stop+delete");
        if (d->held >= 0) N.releaseOutput(d->codec, (size_t)d->held, false);
        N.stop(d->codec);
        N.del(d->codec);
    }
    free(d);
}

const P4HwVp9Info *p4_hwvp9_info(const P4HwVp9 *d) { return d ? &d->info : NULL; }

int p4_hwvp9_send(P4HwVp9 *d, const uint8_t *data, size_t size, int64_t index, int eos)
{
    ssize_t i;
    size_t cap = 0;
    uint8_t *buf;

    if (!d || (!eos && (!data || !size))) return -1;
    i = N.dequeueInput(d->codec, 0);
    if (i == AMEDIACODEC_INFO_TRY_AGAIN_LATER) return 0;
    if (i < 0) return -1;
    buf = N.getInput(d->codec, (size_t)i, &cap);
    if (!buf || cap < size) {
        /* give the buffer back empty so the codec is not left short of one */
        N.queueInput(d->codec, (size_t)i, 0, 0, 0, 0);
        return -1;
    }
    if (size) memcpy(buf, data, size);
    return N.queueInput(d->codec, (size_t)i, 0, size, (uint64_t)index, eos ? AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM : 0) == AMEDIA_OK ? 1 : -1;
}

static void read_format(P4HwVp9 *d)
{
    AMediaFormat *f = N.getOutputFormat(d->codec);
    P4HwVp9Info *o = &d->info;
    int32_t v, l = 0, t = 0, r = -1, b = -1, w = 0, h = 0;

    if (!f) return;
    o->color_format = N.getInt32(f, "color-format", &v) ? v : 0;
    N.getInt32(f, "width", &w);
    N.getInt32(f, "height", &h);
    o->stride = N.getInt32(f, "stride", &v) ? v : w;
    o->slice_height = N.getInt32(f, "slice-height", &v) ? v : h;
    N.getInt32(f, "crop-left", &l);
    N.getInt32(f, "crop-top", &t);
    if (!N.getInt32(f, "crop-right", &r)) r = -1;
    if (!N.getInt32(f, "crop-bottom", &b)) b = -1;
    o->crop_left = l;
    o->crop_top = t;
    o->width = r >= 0 ? r - l + 1 : w;
    o->height = b >= 0 ? b - t + 1 : h;
    o->codec_standard = N.getInt32(f, "color-standard", &v) ? v : 0;
    o->codec_range = N.getInt32(f, "color-range", &v) ? v : 0;
    N.fmtDelete(f);
    d->have_format = 1;
}

int p4_hwvp9_receive(P4HwVp9 *d, int64_t timeout_us, int64_t *index)
{
    if (!d || !index || d->held >= 0) return -1;
    for (;;) {
        ssize_t i = N.dequeueOutput(d->codec, &d->held_info, timeout_us);
        if (i == AMEDIACODEC_INFO_TRY_AGAIN_LATER) return 0;
        if (i == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
            read_format(d);
            continue;
        }
        if (i == AMEDIACODEC_INFO_OUTPUT_BUFFERS_CHANGED) continue;
        if (i < 0) return -1;
        if (!d->have_format) read_format(d);
        if (d->held_info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM) {
            N.releaseOutput(d->codec, (size_t)i, false);
            return 2;
        }
        if (d->held_info.flags & AMEDIACODEC_BUFFER_FLAG_CODEC_CONFIG) {
            N.releaseOutput(d->codec, (size_t)i, false);
            continue;
        }
        if (d->held_info.size == 0) { /* an empty buffer carries no picture */
            N.releaseOutput(d->codec, (size_t)i, false);
            continue;
        }
        d->held = i;
        *index = d->held_info.presentationTimeUs;
        return 1;
    }
}

void p4_hwvp9_drop(P4HwVp9 *d)
{
    if (d && d->held >= 0) {
        N.releaseOutput(d->codec, (size_t)d->held, false);
        d->held = -1;
    }
}

int p4_hwvp9_take(P4HwVp9 *d, uint8_t *const dst[3], const int stride[3])
{
    const P4HwVp9Info *o;
    size_t cap = 0;
    const uint8_t *src;
    int rc = -1, w, h, cw, ch, x, y;

    if (!d || d->held < 0) return -1;
    o = &d->info;
    src = N.getOutput(d->codec, (size_t)d->held, &cap);
    w = o->width;
    h = o->height;
    cw = (w + 1) / 2;
    ch = (h + 1) / 2;
    if (!src || w <= 0 || h <= 0 || o->stride < w + o->crop_left || o->slice_height < h + o->crop_top) goto done;
    if ((o->crop_left | o->crop_top) & 1) goto done; /* 4:2:0 chroma cannot start on an odd luma position */
    src += d->held_info.offset;
    cap -= (size_t)d->held_info.offset;
    {
        int ystride = o->stride, yrows = o->slice_height;
        size_t ysize = (size_t)ystride * (size_t)yrows;
        const uint8_t *yp = src + (size_t)o->crop_top * ystride + o->crop_left;
        int fmt = o->color_format;

        if (fmt == COLOR_FORMAT_YUV420_SEMIPLANAR || fmt == COLOR_FORMAT_QCOM_NV12_32M) {
            const uint8_t *uv;
            /* Venus (Qualcomm) keeps its planes 4 KiB aligned; the stride and slice height come from the format. */
            if (fmt == COLOR_FORMAT_QCOM_NV12_32M) ysize = (ysize + 4095) & ~(size_t)4095;
            if (ysize + (size_t)(o->crop_top / 2 + ch) * (size_t)ystride > cap) goto done;
            uv = src + ysize + (size_t)(o->crop_top / 2) * ystride + o->crop_left;
            for (y = 0; y < h; ++y) memcpy(dst[0] + (size_t)y * stride[0], yp + (size_t)y * ystride, (size_t)w);
            for (y = 0; y < ch; ++y) {
                const uint8_t *s = uv + (size_t)y * ystride;
                uint8_t *u = dst[1] + (size_t)y * stride[1], *v = dst[2] + (size_t)y * stride[2];
                for (x = 0; x < cw; ++x) {
                    u[x] = s[2 * x];
                    v[x] = s[2 * x + 1];
                }
            }
            rc = 0;
        } else if (fmt == COLOR_FORMAT_YUV420_PLANAR) {
            int cstride = ystride / 2;
            size_t csize = (size_t)cstride * (size_t)((yrows + 1) / 2);
            const uint8_t *up = src + ysize + (size_t)(o->crop_top / 2) * cstride + o->crop_left / 2;
            const uint8_t *vp = src + ysize + csize + (size_t)(o->crop_top / 2) * cstride + o->crop_left / 2;
            if (ysize + 2 * csize > cap) goto done;
            for (y = 0; y < h; ++y) memcpy(dst[0] + (size_t)y * stride[0], yp + (size_t)y * ystride, (size_t)w);
            for (y = 0; y < ch; ++y) {
                memcpy(dst[1] + (size_t)y * stride[1], up + (size_t)y * cstride, (size_t)cw);
                memcpy(dst[2] + (size_t)y * stride[2], vp + (size_t)y * cstride, (size_t)cw);
            }
            rc = 0;
        }
    }
done:
    p4_hwvp9_drop(d);
    return rc;
}

#else /* not Android: no hardware decoder */

int p4_hwvp9_supported(void) { return 0; }
P4HwVp9 *p4_hwvp9_open(int width, int height, int fps_n, int fps_d, char *why, size_t whylen)
{
    (void)width; (void)height; (void)fps_n; (void)fps_d;
    if (why && whylen) snprintf(why, whylen, "no hardware decoder on this platform");
    return NULL;
}
void p4_hwvp9_close(P4HwVp9 *d) { (void)d; }
const P4HwVp9Info *p4_hwvp9_info(const P4HwVp9 *d) { (void)d; return NULL; }
int p4_hwvp9_send(P4HwVp9 *d, const uint8_t *data, size_t size, int64_t index, int eos)
{ (void)d; (void)data; (void)size; (void)index; (void)eos; return -1; }
int p4_hwvp9_receive(P4HwVp9 *d, int64_t timeout_us, int64_t *index) { (void)d; (void)timeout_us; (void)index; return -1; }
int p4_hwvp9_take(P4HwVp9 *d, uint8_t *const dst[3], const int stride[3]) { (void)d; (void)dst; (void)stride; return -1; }
void p4_hwvp9_drop(P4HwVp9 *d) { (void)d; }
#endif
