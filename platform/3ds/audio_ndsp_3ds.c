/* Nintendo 3DS OpenDSP/NDSP audio backend for P4PyriteCTR.
 * Pulls stereo float PCM from Izanagi's p4snd_render() and streams it to NDSP
 * (48 kHz stereo PCM16, three 1024-sample wave buffers).
 * If DSP firmware is unavailable, falls back to a real-time pacing loop so
 * CRI ADX / SPU2 stream clocks and SE sequencers always advance. */
#include <3ds.h>
#include <opendsp.h>
#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "p4snd.h"

#define NDSP_CH 0
#define NDSP_BUFS 3
#define NDSP_SAMPLES 1024

static Thread s_audio_thread;
static _Atomic int s_audio_run;
static int s_audio_started;
static int s_ndsp_ok;
static int s_opendsp;
static LightEvent s_audio_ready;
static unsigned s_audio_submitted, s_audio_empty, s_audio_long_gaps, s_audio_max_refill_us;

void p4_3ds_audio_diag_counts(unsigned *empty, unsigned *long_gaps)
{
    if (empty) *empty = s_audio_empty;
    if (long_gaps) *long_gaps = s_audio_long_gaps;
}
static u32 s_audio_initial_drops;

static void audio_ready_callback(void *arg)
{
    (void)arg;
    LightEvent_Signal(&s_audio_ready);
}

static int wave_buffer_available(const volatile ndspWaveBuf *buf)
{
    const unsigned status = buf->status;
    return status == NDSP_WBUF_DONE || status == NDSP_WBUF_FREE;
}

static void float_to_pcm16(const float *in, int16_t *out, int frames)
{
    for (int i = 0; i < frames * 2; i++) {
        float v = in[i];
        if (v > 1.0f) v = 1.0f;
        else if (v < -1.0f) v = -1.0f;
        out[i] = (int16_t)(v * 32767.0f);
    }
}

static void audio_thread_main(void *arg)
{
    (void)arg;
    float mix[NDSP_SAMPLES * 2];

    if (s_ndsp_ok) {
        size_t buf_bytes = NDSP_SAMPLES * 2 * sizeof(int16_t);
        int16_t *pcm = (int16_t *)linearAlloc(buf_bytes * NDSP_BUFS);
        ndspWaveBuf wbufs[NDSP_BUFS];
        memset(wbufs, 0, sizeof wbufs);

        if (pcm) {
            memset(pcm, 0, buf_bytes * NDSP_BUFS);
            ndspChnReset(NDSP_CH);
            ndspChnSetInterp(NDSP_CH, NDSP_INTERP_LINEAR);
            ndspChnSetRate(NDSP_CH, (float)P4SND_RATE);
            ndspChnSetFormat(NDSP_CH, NDSP_FORMAT_STEREO_PCM16);
            float mix_vol[12] = { 1.0f, 1.0f };
            ndspChnSetMix(NDSP_CH, mix_vol);

            for (int i = 0; i < NDSP_BUFS; i++) {
                wbufs[i].data_vaddr = pcm + i * NDSP_SAMPLES * 2;
                wbufs[i].nsamples = NDSP_SAMPLES;
                wbufs[i].status = NDSP_WBUF_FREE;
            }

            ndspSetCallback(audio_ready_callback, NULL);
            uint64_t last_submit = 0;
            unsigned cursor = 0;
            while (atomic_load(&s_audio_run)) {
                if (!wave_buffer_available(&wbufs[cursor])) {
                    LightEvent_WaitTimeout(&s_audio_ready, 8000000ll);
                    continue;
                }
                const uint64_t now = svcGetSystemTick();
                if (last_submit) {
                    unsigned available = 0;
                    for (int i = 0; i < NDSP_BUFS; i++)
                        available += wave_buffer_available(&wbufs[i]);
                    if (available == NDSP_BUFS) {
                        if (now - last_submit < SYSCLOCK_ARM11 / 2) ++s_audio_empty;
                        else ++s_audio_long_gaps;
                    }
                }

                /* NDSP consumes wave buffers in the order they were added.
                 * Refill the oldest first when more than one has completed. */
                for (unsigned i = 0; i < NDSP_BUFS && wave_buffer_available(&wbufs[cursor]); ++i) {
                    ndspWaveBuf *buf = &wbufs[cursor];
                    const uint64_t started = svcGetSystemTick();
                    p4snd_render(mix, NDSP_SAMPLES);
                    float_to_pcm16(mix, (int16_t *)buf->data_vaddr, NDSP_SAMPLES);
                    DSP_FlushDataCache(buf->data_vaddr, buf_bytes);
                    ndspChnWaveBufAdd(NDSP_CH, buf);
                    last_submit = svcGetSystemTick();
                    const unsigned refill_us = (unsigned)((last_submit - started) * 1000000 / SYSCLOCK_ARM11);
                    if (refill_us > s_audio_max_refill_us) s_audio_max_refill_us = refill_us;
                    ++s_audio_submitted;
                    cursor = (cursor + 1) % NDSP_BUFS;
                }
            }

            ndspSetCallback(NULL, NULL);
            ndspChnReset(NDSP_CH);
            linearFree(pcm);
            return;
        }
    }

    /* Fallback real-time pacer: 480 samples = 10 ms at 48 kHz. */
    while (atomic_load(&s_audio_run)) {
        p4snd_render(mix, 480);
        svcSleepThread(10000000ll);
    }
}

void p4_3ds_audio_stop(void);

void p4_3ds_audio_start(void)
{
    if (s_audio_started) return;
    s_audio_started = 1;
    Result result = opendspInit();
    s_opendsp = R_SUCCEEDED(result);
    if (!s_opendsp) {
        fprintf(stderr, "p4snd: OpenDSP init failed (0x%08x); trying NDSP\n", (unsigned)result);
        ndspUseComponent(NULL, 0, 0, 0);
        result = ndspInit();
    }
    s_ndsp_ok = R_SUCCEEDED(result);
    if (s_ndsp_ok) {
        s_audio_initial_drops = ndspGetDroppedFrames();
        LightEvent_Init(&s_audio_ready, RESET_ONESHOT);
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);
        ndspSetMasterVol(1.0f);
        fprintf(stderr, "p4snd: output \"Nintendo 3DS %s\" 48000 Hz stereo PCM16\n", s_opendsp ? "OpenDSP" : "NDSP");
    } else {
        fprintf(stderr, "p4snd: DSP unavailable (0x%08x); running silent real-time pacer\n", (unsigned)result);
    }
    s_audio_submitted = s_audio_empty = s_audio_long_gaps = s_audio_max_refill_us = 0;
    atomic_store(&s_audio_run, 1);
    s32 prio = 0x30;
    svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
    /* Keep software mixing off the game core. Core 2 is available to New 3DS
     * homebrew when the launcher permits it; otherwise use the system-core
     * application time slice, and finally the default application core. */
    const int priority = prio > 0x18 ? prio - 1 : prio;
    int core = 2;
    s_audio_thread = threadCreate(audio_thread_main, NULL, 64 * 1024, priority, core, false);
    if (!s_audio_thread && R_SUCCEEDED(APT_SetAppCpuTimeLimit(30))) {
        core = 1;
        s_audio_thread = threadCreate(audio_thread_main, NULL, 64 * 1024, priority, core, false);
    }
    if (!s_audio_thread) {
        core = -2;
        s_audio_thread = threadCreate(audio_thread_main, NULL, 64 * 1024, priority, core, false);
    }
    if (s_audio_thread) fprintf(stderr, "[P4PyriteCTR] audio mixer core=%d\n", core);
    if (!s_audio_thread) {
        fprintf(stderr, "p4snd: failed to create audio thread\n");
        p4_3ds_audio_stop();
    }
}

void p4_3ds_audio_stop(void)
{
    if (!s_audio_started) return;
    atomic_store(&s_audio_run, 0);
    if (s_ndsp_ok) LightEvent_Signal(&s_audio_ready);
    if (s_audio_thread) {
        threadJoin(s_audio_thread, U64_MAX);
        threadFree(s_audio_thread);
        s_audio_thread = NULL;
    }
    if (s_ndsp_ok) {
        if (s_audio_submitted) {
            P4SndDiag diag;
            p4snd_diag_poll(&diag);
            fprintf(stderr, "[P4PyriteCTR] audio queue buffers=%u empty=%u long_gaps=%u max_refill_us=%u dsp_dropped=%u\n",
                    s_audio_submitted, s_audio_empty, s_audio_long_gaps, s_audio_max_refill_us,
                    (unsigned)(ndspGetDroppedFrames() - s_audio_initial_drops));
            fprintf(stderr, "[P4PyriteCTR] audio stream gaps=%llu output_frames=%llu\n",
                    (unsigned long long)diag.stream_gaps, (unsigned long long)diag.stream_gap_frames);
        }
        if (s_opendsp) opendspExit();
        else ndspExit();
        s_opendsp = 0;
        s_ndsp_ok = 0;
    }
    s_audio_started = 0;
}
