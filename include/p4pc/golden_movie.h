/* Original clean-room USM reader. Public framing facts: docs/golden_mode/movies.md. */
#ifndef P4PC_GOLDEN_MOVIE_H
#define P4PC_GOLDEN_MOVIE_H
#include "p4pc/golden_source.h"
#define P4_USM_AUDIO_TRACKS 16
/* Exact random-access read: 0 success, -1 error. Reader and input outlive demux. */
typedef int (*P4UsmRead)(void *context, uint64_t offset, void *out, size_t size);
typedef struct P4UsmAudioInfo {
    uint32_t codec, rate, channels, samples;
    uint64_t bytes, packets;
    int present;
} P4UsmAudioInfo;
typedef struct P4UsmInfo {
    uint32_t width, height, display_width, display_height, frames, fps_n, fps_d;
    uint64_t chunks, video_packets;
    P4UsmAudioInfo audio[P4_USM_AUDIO_TRACKS];
} P4UsmInfo;
typedef struct P4UsmPacket {
    char tag[5];
    uint8_t channel, type;
    uint32_t time, timebase;
    P4GoldenSpan payload; /* valid until next read; includes IVF framing */
} P4UsmPacket;
typedef struct P4Usm P4Usm;
/* Full framing/header/IVF scan; no decoder, device, key or guest state. */
int p4_usm_open(P4Usm **out, P4UsmRead read, void *context, uint64_t size);
const P4UsmInfo *p4_usm_info(const P4Usm *demux);
/* Next video data packet: 1 packet, 0 exact EOF, -1 malformed/read failure.
 * Metadata and other channels' bodies are skipped without loading/copying. */
int p4_usm_next_video(P4Usm *demux, P4UsmPacket *packet);
void p4_usm_rewind(P4Usm *demux);
/* Caller owns the selected compressed audio stream. Other channels are not mixed. */
int p4_usm_audio(P4Usm *demux, unsigned channel, uint8_t **out, size_t *size);
/* Strip first IVF header and per-frame record. 0 valid; -1 malformed.
 * frame_index is required to be sequential from zero. */
int p4_usm_video(const P4UsmInfo *info, const P4UsmPacket *packet, uint32_t frame_index,
                  P4GoldenSpan *encoded, uint64_t *timestamp);
void p4_usm_close(P4Usm *demux);

typedef struct P4GoldenMovie P4GoldenMovie;
struct P4Mpeg2Frame;
/* Golden-mode only, before reader/key access. key is supplied by private settings;
 * channel selects one embedded language track. Caller owns reader context. */
int p4_golden_movie_open(P4GoldenMovie **out, P4UsmRead read, void *context,
                          uint64_t size, unsigned channel, uint64_t user_key);
const P4UsmInfo *p4_golden_movie_info(const P4GoldenMovie *movie);
/* Native display-sized YUV420 frame, valid until next; 1 frame, 0 end, -1 error. */
int p4_golden_movie_next(P4GoldenMovie *movie, struct P4Mpeg2Frame *frame);
int p4_golden_movie_audio(P4GoldenMovie *movie, int16_t *pcm, uint32_t frames);
/* Which decoder produced the pictures (docs/golden_mode/movies.md, "Hardware decode"). */
typedef struct P4GoldenMovieHw {
    int active;           /* 1: the hardware decoder is producing the pictures now */
    int fell_back;        /* 1: it was in use and failed; libavcodec continued the movie */
    uint32_t hw_frames, sw_frames;
    char decoder[96];     /* the hardware decoder's name ("" when none was opened) */
    char note[160];       /* why there is none / why it failed ("" otherwise) */
} P4GoldenMovieHw;
void p4_golden_movie_hw_status(const P4GoldenMovie *movie, P4GoldenMovieHw *status);
void p4_golden_movie_close(P4GoldenMovie *movie);
struct SwsContext;
/* Correct source matrix/range, display crop already expressed by frame dimensions.
 * Cached context belongs to caller; release with sws_freeContext. */
int p4_golden_movie_rgba(struct SwsContext **context, const struct P4Mpeg2Frame *frame,
                          uint8_t *rgba, int width, int height);
#endif
