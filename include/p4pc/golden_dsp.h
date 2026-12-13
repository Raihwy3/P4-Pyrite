/* Original implementation of the committed ACB DSP contract. */
#ifndef P4PC_GOLDEN_DSP_H
#define P4PC_GOLDEN_DSP_H
#include <stddef.h>
#include <stdint.h>

#define P4_GOLDEN_DSP_RATE 48000u
#define P4_GOLDEN_DSP_CHUNK 256u
#define P4_GOLDEN_AISAC_GRAPHS 8u

typedef struct P4GoldenRng { uint32_t x, y, z, w; } P4GoldenRng;
void p4_golden_rng_seed(P4GoldenRng *rng, uint32_t seed);
uint32_t p4_golden_rng_next(P4GoldenRng *rng);
int p4_golden_rng_range(void *rng, uint32_t upper, uint32_t *value);
/* Global streams seed persistent ordinary/worker player streams, in that order. */
void p4_golden_rng_player(P4GoldenRng player[2], P4GoldenRng global[2], unsigned worker);

typedef struct P4GoldenBiquad {
    float a[2], b[3], x[2], y[2];
} P4GoldenBiquad;
void p4_golden_bandpass(P4GoldenBiquad *filter, float lo, float hi, unsigned rate);
void p4_golden_lowpass(P4GoldenBiquad *filter, float cutoff, float q, unsigned rate);
float p4_golden_filter_sample(P4GoldenBiquad *filter, float input);
int p4_golden_filter_drained(const P4GoldenBiquad *filter);
void p4_golden_filter_flush(P4GoldenBiquad *filter);
float p4_golden_filter_cutoff(float knob);

typedef struct P4GoldenAisacGraph {
    const uint8_t *controls, *destinations;
    uint32_t points, origin; /* output-frame origin of the owning track */
    unsigned type;
} P4GoldenAisacGraph;
float p4_golden_aisac_value(const P4GoldenAisacGraph *graph, float milliseconds);

typedef struct P4GoldenDspSource {
    float gain, angle;
    uint32_t graph_first, graph_count;
} P4GoldenDspSource;

typedef struct P4GoldenDspParams {
    float sends[8], gain, angle, distance, pan_volume, center, lfe;
    float lower, upper, cents, reservation, clock;
    float attack, hold, decay, sustain, release, delay;
    float spatial_gain, inner, outer, min_distance, max_distance, doppler;
    uint32_t envelope_mask, spatial_mask, graph_count, source_count;
    unsigned enabled, pan_mode, priority, pan_send_mask;
    int priority_offset;
    P4GoldenAisacGraph graphs[P4_GOLDEN_AISAC_GRAPHS];
    P4GoldenDspSource sources[32]; /* construction order; fold nearest-first */
} P4GoldenDspParams;
/* Complete stereo matrix, source-major; includes authored/category gain once. */
void p4_golden_pan_matrix(const P4GoldenDspParams *params, unsigned channels,
                          float angle, float gain, float matrix[4]);
float p4_golden_envelope(const P4GoldenDspParams *params, uint64_t frame);
float p4_golden_release_gain(float captured, float milliseconds, uint32_t frame);

typedef struct P4GoldenSpatialInput {
    float source[3], listener[3], focus[3], forward[3], up[3], source_forward[3];
    float source_velocity[3], listener_velocity[3];
    float volume_focus, direction_focus, distance_factor, velocity_unit;
    float radius, interior, outside;
    unsigned attenuation, curve_mode, handed, distance_priority;
} P4GoldenSpatialInput;
typedef struct P4GoldenSpatialOutput {
    float gain, angle, elevation, spread, doppler, normalized_distance;
    int priority;
} P4GoldenSpatialOutput;
int p4_golden_spatial(const P4GoldenDspParams *params, const P4GoldenSpatialInput *input,
                       P4GoldenSpatialOutput *output);

typedef struct P4GoldenReverb P4GoldenReverb;
P4GoldenReverb *p4_golden_reverb_create(unsigned rate);
void p4_golden_reverb_destroy(P4GoldenReverb *reverb);
void p4_golden_reverb_reset(P4GoldenReverb *reverb);
/* At most 256 frames, interleaved stereo, replacing output; 1 means drained. */
int p4_golden_reverb_process(P4GoldenReverb *reverb, const float *input,
                              float *output, unsigned frames, int ended);
#endif
