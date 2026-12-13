/* Clean-room implementation written from psx-spx hardware documentation:
 * https://psx-spx.consoledev.net/soundprocessingunitspu/
 * Sections: SPU Reverb Registers, SPU Reverb Formula, Reverb Buffer Resampling.
 */
#include "p4snd_reverb.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* The documented 39-tap half-band filter, in 1.15 fixed point, is { -1, 0, 2, 0, -10, 0, 35, 0, -103, 0, 266, 0, -616, 0, 1332, 0, -2960, 0, 10246, 16384,
 * 10246, 0, -2960, 0, 1332, 0, -616, 0, 266, 0, -103, 0, 35, 0, -10, 0, 2, 0, -1 }: zero at every odd tap but the centre, symmetric about tap 19.
 * filter() below spells out its 10 distinct pairs and the centre. */

/* The 39 history samples of a side live twice in a 78-entry array (at i and i + 39), so the 39 samples ending at position `pos` are the contiguous run
 * ending at hist[pos + 39] and the filter needs no wrap. */
#define TAPS 39

static struct {
    int16_t reg[32];
    int16_t *ram;
    uint32_t length, cursor;
    int enabled;
    int32_t volume[2];
    int16_t input[2][2 * TAPS], output[2][2 * TAPS];
    unsigned history, phase;
    /* 4 * (uint16_t)reg[r] reduced modulo `length`, so an address is one add and one conditional subtract. */
    int32_t reg_off[32];
    /* Set at the first non-zero input since p4rev_setup. Until then every sample of the work area, the histories and the filter state is zero, and a zero
     * input keeps them zero, so a frame can be skipped except for the positions it advances. */
    int touched;
} rev;

static int16_t clamp16(int64_t x)
{
    if (x > 32767) return 32767;
    if (x < -32768) return -32768;
    return (int16_t)x;
}

/* Not specified by psx-spx; chosen arithmetic right shifts for fixed-point
 * products, and a causal FIR with unity DC gain and 2x interpolation gain. */
static int32_t mul15(int32_t x, int32_t y)
{
    return (int32_t)(((int64_t)x * y) >> 15);
}

/* The half-band filter has 18 zero taps and is symmetric about tap 19: kFir[i] == kFir[38 - i]. The sum is exact integer arithmetic (no overflow: 39 products
 * below 2^30), so folding the pairs and skipping the zeros gives the same value as the 39-term loop. `hist` ends at the newest sample. */
static int16_t filter(const int16_t *hist, int gain)
{
    int64_t sum = (int64_t)0x4000 * hist[-19]
        + (int64_t)0x2806 * ((int32_t)hist[-18] + hist[-20])
        - (int64_t)0x0b90 * ((int32_t)hist[-16] + hist[-22])
        + (int64_t)0x0534 * ((int32_t)hist[-14] + hist[-24])
        - (int64_t)0x0268 * ((int32_t)hist[-12] + hist[-26])
        + (int64_t)0x010a * ((int32_t)hist[-10] + hist[-28])
        - (int64_t)0x0067 * ((int32_t)hist[-8] + hist[-30])
        + (int64_t)0x0023 * ((int32_t)hist[-6] + hist[-32])
        - (int64_t)0x000a * ((int32_t)hist[-4] + hist[-34])
        + (int64_t)0x0002 * ((int32_t)hist[-2] + hist[-36])
        - (int64_t)0x0001 * ((int32_t)hist[0] + hist[-38]);
    return clamp16((sum * gain) >> 15);
}

/* Register addresses are in eight-byte units, while RAM contains halfwords.
 * The previous-sample reflection tap is one halfword before its destination. */
static uint32_t address(int reg, int subtract, int previous)
{
    /* cursor < length and the offsets are in [0, length), so a is in [-length, 2 * length - 2]: one conditional step replaces the division. */
    int64_t a = (int64_t)rev.cursor + rev.reg_off[reg] - (subtract >= 0 ? rev.reg_off[subtract] : 0) - previous;
    if (a < 0) a += rev.length;
    else if (a >= (int64_t)rev.length) a -= rev.length;
    return (uint32_t)a;
}

static int32_t load(int reg, int subtract, int previous)
{
    return rev.ram[address(reg, subtract, previous)];
}

static void store(int reg, int32_t value)
{
    rev.ram[address(reg, -1, 0)] = clamp16(value);
}

/* SPU Reverb Formula: reflection taps feed four combs and two all-pass stages.
 * The documented -8000h IIR quirk negates the complete reflection result. */
static void reflect(int dest, int source, int32_t input)
{
    int32_t old = load(dest, -1, 1);
    int32_t result = mul15(input + mul15(load(source, -1, 0), rev.reg[7]) - old, rev.reg[2]) + old;
    if (rev.reg[2] == -32768) result = -result;
    store(dest, result);
}

static int16_t channel(int side, int16_t sample)
{
    int32_t x, delayed;
    int apf;

    /* psx-spx writes reflections before reading combs; aliased addresses may
     * consequently behave differently from other implementations. */
    if (rev.enabled) {
        int32_t input = mul15(sample, rev.reg[30 + side]);
        reflect(10 + side, 16 + side, input);
        reflect(18 + side, 24 + (side ^ 1), input);
    }
    x = mul15(load(12 + side, -1, 0), rev.reg[3])
      + mul15(load(14 + side, -1, 0), rev.reg[4])
      + mul15(load(20 + side, -1, 0), rev.reg[5])
      + mul15(load(22 + side, -1, 0), rev.reg[6]);
    for (apf = 0; apf < 2; ++apf) {
        int dest = 26 + 2 * apf + side;
        delayed = load(dest, apf, 0);
        x -= mul15(delayed, rev.reg[8 + apf]);
        if (rev.enabled) store(dest, x);
        x = mul15(x, rev.reg[8 + apf]) + delayed;
    }
    return clamp16(x);
}

void p4rev_setup(const int16_t regs[32], uint32_t size_bytes)
{
    int16_t *ram = NULL;
    uint32_t length = size_bytes / sizeof(*ram);
    if (length) ram = (int16_t *)calloc(length, sizeof(*ram));
    free(rev.ram);
    rev.ram = ram;
    rev.length = ram ? length : 0;
    rev.cursor = 0;
    memcpy(rev.reg, regs, sizeof(rev.reg));
    memset(rev.input, 0, sizeof(rev.input));
    memset(rev.output, 0, sizeof(rev.output));
    rev.history = 0;
    rev.phase = 1;
    rev.touched = 0;
    for (int i = 0; i < 32; ++i)
        rev.reg_off[i] = rev.length ? (int32_t)((4 * (uint32_t)(uint16_t)rev.reg[i]) % rev.length) : 0;
}

void p4rev_enable(int on)
{
    rev.enabled = on != 0;
}

void p4rev_volume(int32_t evol_l, int32_t evol_r)
{
    rev.volume[0] = evol_l;
    rev.volume[1] = evol_r;
}

int p4rev_active(void)
{
    return rev.enabled && rev.length != 0;
}

void p4rev_process(const float *in, float *out, int frames)
{
    int frame, side;
    if (!rev.length) return;
    for (frame = 0; frame < frames; ++frame) {
        unsigned pos = rev.history;
        int16_t sample[2];
        for (side = 0; side < 2; ++side) {
            float value = in[2 * frame + side];
            /* Mixer sends are floats; clamp before converting to SPU samples. */
            if (value > 1.0f) value = 1.0f;
            if (value < -1.0f) value = -1.0f;
            sample[side] = clamp16((int32_t)(value * 32768.0f));
        }
        if (!rev.touched && (sample[0] | sample[1]) == 0) {
            /* Nothing has ever fed the unit: its output is zero and its state stays zero; only the positions advance. */
            if (rev.phase && ++rev.cursor == rev.length) rev.cursor = 0;
            out[2 * frame] += 0.0f;
            out[2 * frame + 1] += 0.0f;
        } else {
            rev.touched = 1;
            for (side = 0; side < 2; ++side) {
                rev.input[side][pos] = rev.input[side][pos + TAPS] = sample[side];
                rev.output[side][pos] = rev.output[side][pos + TAPS] = 0;
            }
            /* Not specified by psx-spx; chosen right-first causal resampling phase.
             * The hardware calculates one side per output sample and advances its
             * work pointer after the right side. */
            side = (int)rev.phase;
            rev.output[side][pos] = rev.output[side][pos + TAPS] = channel(side, filter(rev.input[side] + pos + TAPS, 1));
            if (side && ++rev.cursor == rev.length) rev.cursor = 0;
            for (side = 0; side < 2; ++side) {
                int32_t value = mul15(filter(rev.output[side] + pos + TAPS, 2), rev.volume[side]);
                out[2 * frame + side] += (float)value / 32768.0f;
            }
        }
        rev.history = pos + 1 == TAPS ? 0 : pos + 1;
        rev.phase ^= 1;
    }
}
