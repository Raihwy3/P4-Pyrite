/* mixer_ring_test: a stream voice's ring (a capacity that is no power of two, and a read position that crosses 2^32) and the reverb behind the wet send, through
 * p4snd_render. The PCM is hashed (FNV-1a over the float bits); the constant below was taken from the mixer before the ring modulo and the reverb filter were
 * reworked (x86-64 and, on the Galaxy S20+, arm64 give the same value: the levels stay under the limiter's knee and the envelopes avoid powf, so no libm
 * result enters the hash), so a change that alters a single output bit fails. The looped sample voice that feeds the reverb is resampled either way:
 * with the old linear interpolation the hash is still the one taken before the rework (EXPECTED_HASH_LINEAR: the ring, the reverb and everything else are
 * bit-identical), and with the SPU2's 4-point Gaussian (the default since the Gaussian landed) it is EXPECTED_HASH_GAUSS, which only the sample voices'
 * resampling moves (the stream voices have no interpolation). Usage: mixer_ring_test [print]. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "p4pc/os.h"
#include "../src/platform/sound/p4snd_mixer.c"

#define EXPECTED_HASH_LINEAR 0x61f9ef53u
#define EXPECTED_HASH_GAUSS 0x6259a1bcu

static uint64_t rng = 0x1234567887654321ull;
static uint32_t rnd(void)
{
    rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
    return (uint32_t)(rng >> 16);
}

static uint32_t fnv(uint32_t h, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p;
    while (n--) h = (h ^ *b++) * 16777619u;
    return h;
}

static uint32_t run(uint32_t start, uint32_t cap, int nch, double rate, int wet, int interp)
{
    static const int16_t regs[32] = {
        3, 5, 0x6000, 0x3000, 0x2000, 0x1000, 0x0800, 0x4000,
        0x5000, 0x4000, 8, 40, 7, 39, 12, 44,
        4, 36, 16, 48, 20, 52, 24, 56,
        28, 60, 64, 96, 80, 112, 0x7fff, 0x6000,
    };
    uint32_t h = 2166136261u;
    static int16_t noise[5000];
    P4SndSample sample = { noise, 5000, 1200, 1 };
    const P4SndEnv env = { 0.01f, 0.0f, 0.7f, 0.0f, 0.0f }; /* no decay or release time: env_decay() would call powf, whose last bit differs between libms */
    P4SndVoice *v, *sv = NULL;
    int round, ch;
    int loud = 0;

    p4snd_use_offline();
    v = p4snd_stream_create(nch, cap);
    if (v == NULL) return 0;
    atomic_store(&v->wr, start);
    atomic_store(&v->rd, start);
    v->rd_local = start;
    p4snd_voice_set_rate(v, rate);
    for (ch = 0; ch < nch; ch++) p4snd_voice_set_gain(v, ch, 0.6f - 0.2f * (float)ch, 0.3f + 0.25f * (float)ch);
    p4snd_voice_set_mix(v, 1, 1, wet, wet);
    if (wet) {
        p4snd_reverb_setup(regs, 0x4000);
        p4snd_reverb_volume(0x3000, 0x2800);
        p4snd_reverb_enable(1);
    }
    p4snd_voice_play(v, 1);
    if (wet) {
        /* A looped sample voice with a wet send feeds the reverb (a stream has no send); it is keyed off part way, and the unit keeps ringing. */
        size_t k;
        for (k = 0; k < 5000; k++) noise[k] = (int16_t)((int32_t)(rnd() % 16384) - 8192);
        p4snd_set_sample_interp(interp); /* read when the sample starts */
        sv = p4snd_sample_create();
        p4snd_voice_set_gain(sv, 0, 0.7f, 0.5f);
        p4snd_voice_set_mix(sv, 1, 1, 1, 1);
        p4snd_sample_start(sv, &sample, 30000.0, &env);
        p4snd_voice_play(sv, 1);
    }
    for (round = 0; round < 140; round++) {
        static int16_t pcm[700];
        static float out[2 * 480];
        uint32_t room = p4snd_stream_room(v), n = rnd() % 700, i;
        int frames = 1 + (int)(rnd() % 479);

        if (sv != NULL && round == 70) p4snd_sample_release(sv);
        if (n > room) n = room;
        for (ch = 0; ch < nch; ch++) {
            for (i = 0; i < n; i++) pcm[i] = (int16_t)((int32_t)(rnd() % 32768) - 16384);
            p4snd_stream_write(v, ch, 0, pcm, n);
        }
        p4snd_stream_commit(v, n);
        memset(out, 0, sizeof(out));
        p4snd_render(out, frames);
        for (i = 0; i < (uint32_t)frames * 2; i++)
            if (out[i] > 0.9f || out[i] < -0.9f) loud = 1; /* the limiter's tanhf is libm dependent: the levels must stay under its knee */
        h = fnv(h, out, (size_t)frames * 2 * sizeof(float));
        h = fnv(h, &v->rd_local, sizeof(v->rd_local));
    }
    p4snd_shutdown();
    if (loud) {
        fprintf(stderr, "mixer_ring_test: FAIL the mix reached the limiter's knee (the hash would depend on libm)\n");
        return 0;
    }
    return h;
}

static uint32_t all_cases(int interp, int verbose)
{
    uint32_t h = 2166136261u, part;
    static const struct { uint32_t start, cap; int nch; double rate; int wet; } cases[] = {
        { 0, 1000, 2, 31000.0, 0 }, { 0, 1024, 1, 48000.0, 0 }, { 0, 777, 2, 22050.0, 1 },
        { 0xffffff00u, 1000, 2, 36000.0, 1 }, { 0xfffffffeu, 513, 2, 60000.0, 0 }, { 123456u, 2, 1, 7000.0, 0 },
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        part = run(cases[i].start, cases[i].cap, cases[i].nch, cases[i].rate, cases[i].wet, interp);
        h = fnv(h, &part, sizeof(part));
        if (verbose) printf("case %zu: %08x\n", i, part);
    }
    return h;
}

int main(int argc, char **argv)
{
    uint32_t linear = all_cases(P4SND_INTERP_LINEAR, argc > 2);
    uint32_t gauss = all_cases(P4SND_INTERP_GAUSS, argc > 2);

    if (argc > 1 && strcmp(argv[1], "print") == 0) {
        printf("linear 0x%08xu\ngauss 0x%08xu\n", linear, gauss);
        return 0;
    }
    if (linear != EXPECTED_HASH_LINEAR) {
        fprintf(stderr, "mixer_ring_test: FAIL pcm hash (linear sample interpolation) %08x, expected %08x\n", linear, (uint32_t)EXPECTED_HASH_LINEAR);
        return 1;
    }
    if (gauss != EXPECTED_HASH_GAUSS) {
        fprintf(stderr, "mixer_ring_test: FAIL pcm hash (SPU2 Gaussian sample interpolation) %08x, expected %08x\n", gauss, (uint32_t)EXPECTED_HASH_GAUSS);
        return 1;
    }
    return 0;
}
