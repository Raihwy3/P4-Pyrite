/* spu_gauss_test: the SPU2 4-point Gaussian on the mixer's sample voices.
 *
 *   - the 512-entry table: its end and centre weights, the +-1 sum of every four-weight row and a hash of all
 *     entries (tools/spu_gauss_table.py proves the same table equals its definition and the published ROM);
 *   - the mixer's offline output against a model of the SPU2 voice written here from the hardware description
 *     (a 12-bit pitch counter, the four frames the decode buffer holds, integer taps shifted down 15, 16-bit
 *     clamp): exact equality over several pitches, a loop and a one-shot sample that ends;
 *   - the old linear path (P4SND_INTERP_LINEAR) is still there and unchanged: half-rate playback of a ramp. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "p4pc/os.h"
#include "../src/platform/sound/p4snd_mixer.c"

#define FRAMES 4800
#define SKIP 240 /* the first chunk ramps the voice's gain from 0 */

static int failures;

static void fail(const char *what, long a, long b, long c)
{
    fprintf(stderr, "spu_gauss_test: FAIL %s (%ld, %ld, %ld)\n", what, a, b, c);
    failures++;
}

static void table_test(void)
{
    uint32_t h = 2166136261u;
    int i;

    if (p4spu_gauss[0] != -1 || p4spu_gauss[0xFF] != 0x12C7 || p4spu_gauss[0x100] != 0x1307 || p4spu_gauss[0x1FF] != 0x59B3) {
        fail("anchors", p4spu_gauss[0], p4spu_gauss[0xFF], p4spu_gauss[0x1FF]);
    }
    for (i = 0; i < 256; i++) {
        int sum = p4spu_gauss[0xFF - i] + p4spu_gauss[0x1FF - i] + p4spu_gauss[0x100 + i] + p4spu_gauss[i];

        if (sum < 0x7F80 - 1 || sum > 0x7F80 + 1) {
            fail("row sum", i, sum, 0x7F80);
        }
    }
    for (i = 0; i < 512; i++) {
        uint32_t v = (uint32_t)(int32_t)p4spu_gauss[i];
        int b;

        for (b = 0; b < 4; b++) {
            h = (h ^ ((v >> (8 * b)) & 0xffu)) * 16777619u;
        }
    }
    if (h != 0x7336f5e7u) {
        fail("table hash", (long)h, (long)0u, 0);
    }
}

/* The sample: a sine plus a little deterministic noise, so every tap matters. */
static int16_t pcm[700];

static void make_pcm(void)
{
    uint32_t x = 12345u;
    int i;

    for (i = 0; i < 700; i++) {
        double s = sin(i * 0.07) * 14000.0 + sin(i * 0.9) * 3000.0;

        x = x * 1664525u + 1013904223u;
        pcm[i] = (int16_t)(s + (double)((int)(x >> 24) - 128) * 8.0);
    }
}

/* The model: frame k of the voice's source sequence (the sample, then its loop forever; the last frame held past
 * the end of a one-shot), and the output at output frame t of a voice at pitch register `pitch`. */
static int seq(const P4SndSample *s, long k)
{
    if (k >= (long)s->frames) {
        if (s->has_loop) {
            k = (long)s->loop_start + (k - (long)s->frames) % (long)(s->frames - s->loop_start);
        } else {
            k = (long)s->frames - 1;
        }
    }
    return s->pcm[k];
}

static int model(const P4SndSample *s, uint32_t pitch, long t)
{
    uint64_t counter = (uint64_t)t * pitch;
    long n = (long)(counter >> 12);
    int i = (int)((counter & 0xFFF) >> 4);
    int out = (p4spu_gauss[255 - i] * seq(s, n)) >> 15;

    out += (p4spu_gauss[511 - i] * seq(s, n + 1)) >> 15;
    out += (p4spu_gauss[256 + i] * seq(s, n + 2)) >> 15;
    out += (p4spu_gauss[i] * seq(s, n + 3)) >> 15;
    return out > 32767 ? 32767 : out < -32768 ? -32768 : out;
}

static void render_voice(const P4SndSample *s, double rate_hz, int mode, float *out)
{
    static float buf[FRAMES * 2];
    P4SndEnv env = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    P4SndVoice *v;
    int i;

    p4snd_set_sample_interp(mode);
    v = p4snd_sample_create();
    p4snd_voice_set_gain(v, 0, 1.0f, 1.0f);
    p4snd_sample_start(v, s, rate_hz, &env);
    memset(buf, 0, sizeof buf);
    for (i = 0; i < FRAMES; i += 240) {
        p4snd_render(buf + i * 2, 240);
    }
    for (i = 0; i < FRAMES; i++) {
        out[i] = buf[i * 2];
        if (buf[i * 2] != buf[i * 2 + 1]) {
            fail("channels differ", i, 0, 0);
            break;
        }
    }
    p4snd_voice_destroy(v);
}

static void gauss_case(const char *name, int loop, uint32_t pitch, uint32_t pcsx2_hash)
{
    static float out[FRAMES];
    P4SndSample s = {pcm, 700, 130, loop};
    long t;
    long bad = 0;
    uint32_t hash = 2166136261u;

    render_voice(&s, (double)pitch * P4SND_RATE / 4096.0, P4SND_INTERP_GAUSS, out);
    for (t = SKIP; t < FRAMES; t++) {
        float want;

        if (!loop && ((uint64_t)t * pitch >> 12) >= s.frames) {
            want = 0.0f;
        } else {
            want = (float)model(&s, pitch, t) * (1.0f / 32768.0f);
        }
        if (pcsx2_hash) {
            uint32_t v = (uint32_t)(int32_t)(out[t] * 32768.0f);
            int b;

            for (b = 0; b < 4; b++) {
                hash = (hash ^ ((v >> (8 * b)) & 0xffu)) * 16777619u;
            }
        }
        if (out[t] != want) {
            if (bad++ < 3) {
                fprintf(stderr, "spu_gauss_test: %s pitch 0x%x frame %ld: got %.9g want %.9g\n", name, pitch, t, out[t], want);
            }
        }
    }
    if (bad) {
        fail(name, (long)pitch, bad, 0);
    }
    if (pcsx2_hash && hash != pcsx2_hash) {
        fail("PCSX2 voice vectors", (long)pitch, (long)hash, (long)pcsx2_hash);
    }
}

/* The linear path keeps its definition: half rate over a ramp is the source frame, then the midpoint to the next. */
static void linear_test(void)
{
    static int16_t ramp[400];
    static float out[FRAMES];
    P4SndSample s = {ramp, 400, 0, 0};
    long t;
    int i;

    for (i = 0; i < 400; i++) {
        ramp[i] = (int16_t)(i * 50);
    }
    render_voice(&s, P4SND_RATE / 2.0, P4SND_INTERP_LINEAR, out);
    for (t = SKIP; t < 600; t++) {
        float want = ((float)ramp[t / 2] + (t & 1 ? 25.0f : 0.0f)) * (1.0f / 32768.0f);

        if (out[t] < want - 1e-6f || out[t] > want + 1e-6f) {
            fail("linear ramp", t, 0, 0);
            return;
        }
    }
    /* and a DC sample through the Gaussian stays at its level within the table's 0x7F80/0x8000 gain */
    for (i = 0; i < 400; i++) {
        ramp[i] = 16000;
    }
    render_voice(&s, P4SND_RATE * 0.37, P4SND_INTERP_GAUSS, out);
    for (t = SKIP; t < 600; t++) {
        float want = 16000.0f * (0x7F80 / 32768.0f) / 32768.0f;

        if (out[t] < want - 6.0f / 32768.0f || out[t] > want + 6.0f / 32768.0f) {
            fail("gauss dc", t, 0, 0);
            return;
        }
    }
}

int main(void)
{
    static const uint32_t pitches[] = {0x1000, 0x0800, 0x0ECD, 0x2000, 0x3FFF, 0x0123, 0x1AAB};
    /* FNV-1a over output frames SKIP..FRAMES-1 (16-bit values) of PCSX2's SPU2 voice (decode buffer, pitch counter,
     * table, sum >> 15 and clamp) playing the same looped sample at the same pitches; see docs/audio.md. */
    static const uint32_t pcsx2[] = {0x131dc355u, 0x7342537fu, 0xd769c859u, 0xe7d9d1a5u, 0xa49c35b1u, 0xa058752eu, 0x7ce9fa70u};
    size_t i;

    p4snd_use_offline();
    table_test();
    make_pcm();
    for (i = 0; i < sizeof pitches / sizeof pitches[0]; i++) {
        gauss_case("loop", 1, pitches[i], pcsx2[i]);
        gauss_case("one-shot", 0, pitches[i], 0);
    }
    linear_test();
    p4snd_shutdown();
    if (failures == 0) {
        printf("spu_gauss_test: ok\n");
    }
    return failures != 0;
}
