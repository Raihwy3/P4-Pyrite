/* The shipping reverb must give exactly the samples of the reference (the unfolded 39-tap, modulo-addressed unit): same floats, bit for bit, over
 * random presets (aliasing addresses, a work area far smaller than the offsets, the -8000h IIR quirk), random and silent input, enable toggles and
 * odd chunk sizes. Usage: p4snd_reverb_equiv_test [rounds]. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "p4snd_reverb.h"

void ref_p4rev_setup(const int16_t regs[32], uint32_t size_bytes);
void ref_p4rev_enable(int on);
void ref_p4rev_volume(int32_t evol_l, int32_t evol_r);
void ref_p4rev_process(const float *in, float *out, int frames);

static uint64_t rng = 0x9e3779b97f4a7c15ull;
static uint32_t rnd(void)
{
    rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
    return (uint32_t)(rng >> 16);
}

#define MAXF 700
int main(int argc, char **argv)
{
    int rounds = argc > 1 ? atoi(argv[1]) : 60;
    long frames_total = 0;
    int r;
    for (r = 0; r < rounds; ++r) {
        int16_t regs[32];
        uint32_t size = 0, mode = (uint32_t)r % 4;
        int step, i;
        for (i = 0; i < 32; ++i) {
            uint32_t v = rnd();
            regs[i] = (int16_t)(mode == 1 ? v : (i >= 2 && i < 10 ? (v & 0x7fff) : v % 0x400));
        }
        if (r % 7 == 3) regs[2] = -32768;
        size = mode == 0 ? 0x1000 : mode == 1 ? 0x3001 + (rnd() % 0x4000) : 2u * (1 + rnd() % 0x2000);
        ref_p4rev_setup(regs, size); p4rev_setup(regs, size);
        {
            int32_t vl = (int32_t)(rnd() % 0x8000), vr = (int32_t)(rnd() % 0x8000);
            if (r % 5 == 1) vl = vr = 0;
            ref_p4rev_volume(vl, vr); p4rev_volume(vl, vr);
        }
        ref_p4rev_enable(1); p4rev_enable(1);
        for (step = 0; step < 60; ++step) {
            static float in[MAXF * 2], a[MAXF * 2], b[MAXF * 2];
            int n = 1 + (int)(rnd() % MAXF), kind = (int)(rnd() % 4);
            if (step % 11 == 5) { int on = (int)(rnd() & 1); ref_p4rev_enable(on); p4rev_enable(on); }
            if (step == 40 && r % 3 == 0) { /* a new volume mid-run */
                int32_t vl = (int32_t)(rnd() % 0x8000), vr = (int32_t)(rnd() % 0x8000);
                ref_p4rev_volume(vl, vr); p4rev_volume(vl, vr);
            }
            for (i = 0; i < n * 2; ++i) {
                float x = 0.0f;
                /* the first rounds start silent so the skip path is crossed into live state */
                if (kind == 1 || (kind == 2 && (rnd() & 7) == 0) || (kind == 0 && step > 3 + r % 9)) x = ((int32_t)(rnd() % 70000) - 35000) / 32768.0f * ((rnd() & 3) ? 0.3f : 1.0f);
                if (kind == 3 && step == 2 && i == 0) x = -0.0f;
                in[i] = x;
                a[i] = b[i] = ((int32_t)(rnd() % 2001) - 1000) / 4096.0f;
                if (rnd() % 97 == 0) a[i] = b[i] = -0.0f;
            }
            ref_p4rev_process(in, a, n); p4rev_process(in, b, n);
            frames_total += n;
            if (memcmp(a, b, (size_t)n * 2 * sizeof(float)) != 0) {
                for (i = 0; i < n * 2; ++i)
                    if (memcmp(&a[i], &b[i], sizeof(float)) != 0) break;
                fprintf(stderr, "round %d step %d: sample %d differs (%a vs %a)\n", r, step, i, a[i], b[i]);
                return 1;
            }
        }
    }
    printf("reverb equivalent over %ld frames\n", frames_total);
    return 0;
}
