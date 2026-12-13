/* Stub MPEG-2 decoder for Nintendo 3DS (Milestone 1/2 boot).
 * Replaced in Milestone 3 by FFmpeg / N3DS MVD hardware H.264 decode. */
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "mpeg2_dec.h"

struct P4Mpeg2 {
    int dummy;
};

static P4Mpeg2StampFn s_stamp_resolver;

P4Mpeg2 *p4mpeg2_open(void)
{
    fprintf(stderr, "[P4PyriteCTR] p4mpeg2_open (stub -> skip FMV)\n");
    return NULL;
}

void p4mpeg2_close(P4Mpeg2 *d) { free(d); }
int p4mpeg2_feed(P4Mpeg2 *d, const uint8_t *data, int size, int64_t pts)
{
    (void)d; (void)data; (void)size; (void)pts;
    return 0;
}
int p4mpeg2_flush(P4Mpeg2 *d) { (void)d; return 0; }
int p4mpeg2_receive(P4Mpeg2 *d, P4Mpeg2Frame *out)
{
    (void)d; (void)out;
    return 0;
}
int p4mpeg2_frame_hold(const P4Mpeg2Frame *f, P4Mpeg2Frame *out)
{
    (void)f; (void)out;
    return -1;
}
void p4mpeg2_frame_release(P4Mpeg2Frame *f)
{
    if (f) memset(f, 0, sizeof *f);
}
void p4mpeg2_frame_rate(const P4Mpeg2 *d, int *num, int *den)
{
    (void)d;
    if (num) *num = 30000;
    if (den) *den = 1001;
}
int p4mpeg2_send_unit(P4Mpeg2 *d, const uint8_t *data, int size)
{
    (void)d; (void)data; (void)size;
    return 0;
}
int p4mpeg2_end_sequence(P4Mpeg2 *d) { (void)d; return 0; }
void p4mpeg2_reset(P4Mpeg2 *d) { (void)d; }
int p4mpeg2_pending(const P4Mpeg2 *d) { (void)d; return 0; }

int p4mpeg2_to_ipu_rgb32(P4Mpeg2 *d, const P4Mpeg2Frame *f, uint8_t *dst)
{
    (void)d; (void)f; (void)dst;
    return -1;
}
int p4mpeg2_to_ipu_raw8(const P4Mpeg2Frame *f, uint8_t *dst)
{
    (void)f; (void)dst;
    return -1;
}
int p4mpeg2_frame_to_rgba_ipu(const P4Mpeg2Frame *f, uint8_t *dst, int dst_stride)
{
    (void)f; (void)dst; (void)dst_stride;
    return -1;
}

void p4mpeg2_set_stamp_resolver(P4Mpeg2StampFn fn) { s_stamp_resolver = fn; }
const P4Mpeg2Frame *p4mpeg2_resolve_stamp(const void *image)
{
    return s_stamp_resolver ? s_stamp_resolver(image) : NULL;
}

/* ---- Stub ADX movie audio decoder (adx_dec.h) ---- */
#include "adx_dec.h"

struct P4Adx {
    int dummy;
};

P4Adx *p4adx_open(void) { return (P4Adx *)calloc(1, sizeof(P4Adx)); }
void p4adx_close(P4Adx *a) { free(a); }
void p4adx_set_limit(P4Adx *a, int frames) { (void)a; (void)frames; }
int p4adx_feed(P4Adx *a, const uint8_t *data, int size) { (void)a; (void)data; (void)size; return 0; }
int p4adx_sample_rate(const P4Adx *a) { (void)a; return 48000; }
int p4adx_channels(const P4Adx *a) { (void)a; return 2; }
int p4adx_available(P4Adx *a) { (void)a; return 0; }
int64_t p4adx_total(P4Adx *a) { (void)a; return 0; }
int p4adx_pull(P4Adx *a, int16_t *dst, int max_frames) { (void)a; (void)dst; (void)max_frames; return 0; }
