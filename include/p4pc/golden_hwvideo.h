/* Hardware VP9 decode for Golden mode's movies (Android MediaCodec through the NDK), and the VP9 header facts the player needs
 * whatever decoder produced the picture. docs/golden_mode/movies.md, "Hardware decode". */
#ifndef P4PC_GOLDEN_HWVIDEO_H
#define P4PC_GOLDEN_HWVIDEO_H
#include <stddef.h>
#include <stdint.h>

typedef struct P4HwVp9 P4HwVp9;

typedef struct P4HwVp9Info {
    char name[96];          /* the codec's name (API 28+; "?" before) */
    int software;           /* 1: the codec is Android's own software one (c2.android.*, OMX.google.*), which is no gain over libavcodec */
    int color_format;       /* MediaCodec's KEY_COLOR_FORMAT of the output (21 NV12, 19 I420, ...) */
    int stride, slice_height;
    int crop_left, crop_top, width, height; /* the visible rectangle the planes are copied from */
    int codec_standard, codec_range;        /* the codec's KEY_COLOR_STANDARD / KEY_COLOR_RANGE (0 when it reports none): logged, never used */
} P4HwVp9Info;

/* 1 when this build can try a hardware decoder (Android with libmediandk), 0 otherwise. */
int p4_hwvp9_supported(void);
/* A configured, started decoder for width x height VP9 (the stream's frame size), or NULL (no decoder, refused configuration, not Android).
 * why (optional, whylen bytes) receives the reason. */
P4HwVp9 *p4_hwvp9_open(int width, int height, int fps_n, int fps_d, char *why, size_t whylen);
void p4_hwvp9_close(P4HwVp9 *d);
/* Output description; valid after the first p4_hwvp9_receive returned a frame. */
const P4HwVp9Info *p4_hwvp9_info(const P4HwVp9 *d);
/* Queues one VP9 frame (an IVF frame payload; `index` is its position in the stream). 1 queued, 0 no input buffer free right now, -1 error.
 * eos: queue the end of stream (data NULL, size 0). */
int p4_hwvp9_send(P4HwVp9 *d, const uint8_t *data, size_t size, int64_t index, int eos);
/* Waits up to timeout_us for the next picture. 1: a picture is held (give it to take or drop before the next receive; *index is the index the
 * packet carried), 0: none yet, 2: the end of the stream, -1: error. */
int p4_hwvp9_receive(P4HwVp9 *d, int64_t timeout_us, int64_t *index);
/* Copies the held picture's visible rectangle to three I420 planes (luma width x height, chroma (width+1)/2 x (height+1)/2) and releases it. 0, or -1
 * for an output layout this code does not know (the picture is released anyway). */
int p4_hwvp9_take(P4HwVp9 *d, uint8_t *const dst[3], const int stride[3]);
void p4_hwvp9_drop(P4HwVp9 *d);

/* The uncompressed header of one VP9 frame: whether it is a key frame, and the colour configuration the decoder (libavcodec) would apply to
 * it, in libavutil's numbering (AVCOL_SPC_*, 1 = full range). A frame that carries no colour configuration (an inter frame) leaves the outputs
 * unchanged and returns 0. Returns 1 for a frame that sets the colour (a key frame, or an intra-only frame), 0 for one that does not, -1 for a
 * frame this parser does not understand (not VP9, truncated, a profile other than 0-3). */
int p4_vp9_frame_colour(const uint8_t *data, size_t size, int *key, int *colorspace, int *full_range);
#endif
