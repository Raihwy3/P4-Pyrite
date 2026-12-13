#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
typedef int32_t s32;typedef uint32_t u32;typedef int64_t s64;typedef int Result;typedef void *Thread;
#define R_SUCCEEDED(r) ((r)>=0)
#define U64_MAX UINT64_MAX
#define CUR_THREAD_HANDLE 0
#define NDSP_INTERP_LINEAR 0
#define NDSP_FORMAT_STEREO_PCM16 2
#define NDSP_OUTPUT_STEREO 1
#define NDSP_WBUF_FREE 0
#define NDSP_WBUF_DONE 1
#define NDSP_WBUF_QUEUED 2
typedef struct {void *data_vaddr;unsigned nsamples;int status;} ndspWaveBuf;
#define SYSCLOCK_ARM11 268111856u
static uint64_t mock_ticks;
static int mock_fail_core2,mock_fail_core1,mock_apt_result,mock_core,mock_thread_attempts;
static inline uint64_t svcGetSystemTick(void) {return ++mock_ticks;}
static inline Result APT_SetAppCpuTimeLimit(u32 n) {if(n!=30)abort();return mock_apt_result;}
static int mock_opendsp_result,mock_ndsp_result,mock_fail_thread,mock_fail_pcm;
static int mock_opendsp_starts,mock_opendsp_stops,mock_ndsp_starts,mock_ndsp_stops;
static int mock_reset,mock_queued,mock_flush,mock_stereo,mock_stock_component;
static float mock_rate;static void (*mock_thread_main)(void *);
typedef struct { int signaled; } LightEvent;
enum { RESET_ONESHOT };
static void (*mock_ndsp_callback)(void *);
static unsigned mock_waits, mock_completed_per_wait;
static ndspWaveBuf *mock_wave_order[16];
static inline void LightEvent_Init(LightEvent *event, int reset) {(void)reset;event->signaled=0;}
static inline void LightEvent_Signal(LightEvent *event) {event->signaled=1;}
static inline int LightEvent_WaitTimeout(LightEvent *event, s64 timeout) {
    if (timeout != 8000000ll || !mock_ndsp_callback) abort();
    ++mock_waits;
    for (unsigned i=0;i<mock_completed_per_wait;i++)
        mock_wave_order[i]->status=NDSP_WBUF_DONE;
    mock_ndsp_callback(NULL);
    if (!event->signaled) abort();
    event->signaled=0;
    return 0;
}
static inline void ndspSetCallback(void (*callback)(void *), void *arg) {
    if (arg) abort();
    mock_ndsp_callback=callback;
}
static inline u32 ndspGetDroppedFrames(void) {return 0;}
static inline void *linearAlloc(size_t n) {return mock_fail_pcm?NULL:malloc(n);}
static inline void linearFree(void *p) {free(p);}
static inline void ndspUseComponent(const void *p,u32 n,unsigned a,unsigned b) {(void)p;(void)n;(void)a;(void)b;mock_stock_component++;}
static inline void ndspSetMasterVol(float v) {if(v!=1)abort();}
static inline Result ndspInit(void) {mock_ndsp_starts++;return mock_ndsp_result;}
static inline void ndspExit(void) {mock_ndsp_stops++;}
static inline void ndspSetOutputMode(int mode) {mock_stereo=mode;}
static inline void ndspChnReset(int c) {(void)c;mock_reset++;}
static inline void ndspChnSetInterp(int c,int i) {(void)c;(void)i;}
static inline void ndspChnSetRate(int c,float rate) {(void)c;mock_rate=rate;}
static inline void ndspChnSetFormat(int c,int f) {(void)c;(void)f;}
static inline void ndspChnSetMix(int c,float *v) {(void)c;(void)v;}
static inline void DSP_FlushDataCache(void *p,size_t n) {(void)p;(void)n;mock_flush++;}
static inline void ndspChnWaveBufAdd(int c,ndspWaveBuf *buf) {
    (void)c;
    if (mock_queued>=16) abort();
    mock_wave_order[mock_queued++]=buf;
    buf->status=NDSP_WBUF_QUEUED;
    int16_t *pcm=buf->data_vaddr;
    if(pcm[0]!=32767||pcm[1]!=-32767)abort();
}
static inline void svcSleepThread(s64 ns) {(void)ns;}
static inline void svcGetThreadPriority(s32 *p,int h) {(void)h;*p=0x30;}
static inline Thread threadCreate(void (*fn)(void*),void *arg,size_t stack,int prio,int core,bool detached) {
    (void)arg;(void)stack;(void)prio;(void)detached;mock_thread_main=fn;
    mock_core=core;mock_thread_attempts++;
    return mock_fail_thread||(core==2&&mock_fail_core2)||(core==1&&mock_fail_core1)?NULL:(Thread)(uintptr_t)1;
}
static inline void threadJoin(Thread t,uint64_t timeout) {(void)t;(void)timeout;}
static inline void threadFree(Thread t) {(void)t;}
