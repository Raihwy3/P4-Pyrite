#ifndef P4_GOLDEN_BGM_H
#define P4_GOLDEN_BGM_H
/* The BGM route of Golden mode (docs/golden_mode/specs/re/bgm-golden-vs-ps2.md): the PS2 asks for BGM/NN.ADX; Golden's music is the cue sheet
 * sound/adx2/bgm/snd00_bgm.acb with its stream bank. The VFS answers a track with a PS2 CRI ADX file built from the cue's wave (HCA decode, ADX encode,
 * the cue's loop pair in the version 4 loop block). Real Golden audio; the loop points are rounded to whole 32-sample frames (<= 0.7 ms). */
#include <stddef.h>
#include <stdint.h>

/* The Golden cue id that stands for PS2 track `track` (1..115), 0 when no cue is claimed (the track stays silent). Plain table, see the map in the spec. */
unsigned p4_golden_bgm_cue_for_track(unsigned track);

/* Where the bytes come from (the VFS reads them from the install; tests use memory). */
typedef struct P4GoldenBgmSource {
    void *user;
    /* the whole cue sheet file, malloc'd (the caller frees it after the call returns) */
    int (*read_cue_sheet)(void *user, uint8_t **bytes, size_t *size);
    /* a byte range of the stream bank file; 0 on success */
    int (*read_bank)(void *user, uint64_t offset, void *out, size_t size);
    uint64_t bank_size;
} P4GoldenBgmSource;

/* One HCA wave -> PS2 ADX. rate/channels/samples are the cue's waveform metadata (must match the HCA); loop != 0 when the cue loops [loop_start, loop_end);
 * loop_end == 0 takes the HCA header's own loop pair when it has one. Returns 0 and a malloc'd file, -1 with a reason. */
int p4_golden_bgm_wave_to_adx(const uint8_t *hca, size_t hca_size, uint16_t subkey, uint32_t rate, unsigned channels, uint32_t samples,
                              int loop, uint32_t loop_start, uint32_t loop_end, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* Track -> ADX: 1 when the track claims no cue (silent), else p4_golden_bgm_cue_to_adx of its cue. */
int p4_golden_bgm_track_to_adx(const P4GoldenBgmSource *source, unsigned track, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* Cue id -> ADX through the cue sheet and the stream bank (single-wave cues only). */
int p4_golden_bgm_cue_to_adx(const P4GoldenBgmSource *source, unsigned cue_id, uint8_t **out, size_t *out_size, char *reason, size_t capacity);

#endif
