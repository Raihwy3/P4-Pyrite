/* Input-to-screen latency trace: see p4latency.h and docs/platform/latency.md. */
#include "p4latency.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <dwmapi.h>
#endif
#if defined(__ANDROID__)
#include <dlfcn.h>
#endif

enum { RING = 256, RING_MASK = RING - 1, DEFER = 4, PRINT_EVERY = 600, INSTANT_NS = 1000000, BLANK_MARGIN_NS = 250000 };

typedef struct Slot {
    uint64_t padFirst, padLast, handoff, rtBegin, swapCall, swapRet, rtDone, frameId;
    unsigned padReads;
} Slot;

static struct {
    int on;      /* -1 unknown, 0 off, 1 on */
    int attached; /* the player diagnostics print the summaries */
    int atexitSet;
    FILE *csv;
    Slot ring[RING];
    /* game thread: the pad reads since the last handoff */
    uint64_t padFirst, padLast;
    unsigned padReads;
    uint32_t handoffs; /* frames handed off so far */
    /* render thread */
    uint32_t rtNext;   /* the frame the render thread executes next (1-based, in handoff numbering) */
    int rtOpen;        /* the next frame has begun */
    uint32_t finalized; /* every frame up to this one is done with */
    uint64_t lastRet;
    uint64_t (*blank)(uint64_t ret, uint64_t frameId, void *user);
    void *blankUser;
    P4LatStats win, total;
    unsigned sincePrint;
    char line[1024];
} L = {.on = -1};

/* ---------------------------------------------------------------- histograms */

void p4lat_hist_add(P4LatHist *h, uint64_t ns)
{
    uint64_t b = ns / P4LAT_BIN_NS;

    if (b >= P4LAT_BINS) {
        b = P4LAT_BINS - 1;
    }
    h->bin[b]++;
    h->n++;
    h->sum_ns += ns;
    if (ns > h->max_ns) {
        h->max_ns = ns;
    }
}

uint64_t p4lat_hist_percentile_ns(const P4LatHist *h, unsigned percent)
{
    uint64_t need, seen = 0;
    unsigned i;

    if (h->n == 0) {
        return 0;
    }
    need = (h->n * percent + 99u) / 100u;
    for (i = 0; i < P4LAT_BINS; i++) {
        seen += h->bin[i];
        if (seen >= need) {
            return (uint64_t)(i + 1) * P4LAT_BIN_NS;
        }
    }
    return h->max_ns;
}

uint64_t p4lat_grid_after(uint64_t ref, uint64_t period, uint64_t t)
{
    if (period == 0) {
        return t;
    }
    if (t <= ref) {
        const uint64_t back = (ref - t) / period; /* whole periods before ref that still are at or after t */
        return ref - back * period;
    }
    return ref + ((t - ref + period - 1u) / period) * period;
}

/* ---------------------------------------------------------------- the platform's blanks */

#ifdef _WIN32
/* The DWM's composition timing: the last blank and the refresh period on the QPC clock, which is the clock of p4_os_now_ns. */
static uint64_t qpc_to_ns(uint64_t ticks)
{
    static LARGE_INTEGER freq;

    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    return (ticks / (uint64_t)freq.QuadPart) * 1000000000ull + (ticks % (uint64_t)freq.QuadPart) * 1000000000ull / (uint64_t)freq.QuadPart;
}

static uint64_t plat_blank(uint64_t ret, uint64_t frameId, void *user)
{
    static HRESULT(WINAPI * timing)(HWND, DWM_TIMING_INFO *);
    static int resolved;
    DWM_TIMING_INFO info;

    (void)frameId;
    (void)user;
    if (!resolved) {
        HMODULE dwm = LoadLibraryW(L"dwmapi.dll");

        resolved = 1;
        if (dwm != NULL) {
            *(FARPROC *)&timing = GetProcAddress(dwm, "DwmGetCompositionTimingInfo");
        }
    }
    if (timing == NULL) {
        return 0;
    }
    memset(&info, 0, sizeof info);
    info.cbSize = sizeof info;
    if (timing(NULL, &info) != S_OK || info.qpcRefreshPeriod == 0 || info.qpcVBlank == 0) {
        return 0;
    }
    return p4lat_grid_after(qpc_to_ns(info.qpcVBlank), qpc_to_ns(info.qpcRefreshPeriod), ret + BLANK_MARGIN_NS);
}
#elif defined(__ANDROID__)
/* EGL_ANDROID_get_frame_timestamps: the frame id is taken before the swap (p4lat_pre_swap), the display's present time of that frame comes a few frames later. */
enum {
    EGL_TIMESTAMPS_ANDROID_ = 0x3430,
    EGL_DISPLAY_PRESENT_TIME_ANDROID_ = 0x343A,
    EGL_DRAW_ = 0x3059
};
typedef void *(*EglGetCurrent)(int);
typedef void *(*EglGetCurrentDisplay)(void);
typedef unsigned (*EglGetNextFrameId)(void *, void *, uint64_t *);
typedef unsigned (*EglGetFrameTimestamps)(void *, void *, uint64_t, int, const int *, int64_t *);
typedef unsigned (*EglSurfaceAttrib)(void *, void *, int, int);
static struct {
    int resolved, enabled;
    EglGetCurrent surface;
    EglGetCurrentDisplay display;
    EglGetNextFrameId next;
    EglGetFrameTimestamps stamps;
    EglSurfaceAttrib attrib;
} A;

static void android_resolve(void)
{
    void *lib;

    A.resolved = 1;
    lib = dlopen("libEGL.so", RTLD_NOW);
    if (lib == NULL) {
        return;
    }
    *(void **)&A.surface = dlsym(lib, "eglGetCurrentSurface");
    *(void **)&A.display = dlsym(lib, "eglGetCurrentDisplay");
    *(void **)&A.attrib = dlsym(lib, "eglSurfaceAttrib");
    *(void **)&A.next = dlsym(lib, "eglGetNextFrameIdANDROID");
    *(void **)&A.stamps = dlsym(lib, "eglGetFrameTimestampsANDROID");
    if (A.next == NULL || A.stamps == NULL) {
        typedef void (*Fn)(void);
        typedef Fn (*GetProc)(const char *);
        GetProc get = (GetProc)dlsym(lib, "eglGetProcAddress");

        if (get != NULL) {
            *(Fn *)&A.next = get("eglGetNextFrameIdANDROID");
            *(Fn *)&A.stamps = get("eglGetFrameTimestampsANDROID");
        }
    }
}

static uint64_t android_frame_id(void)
{
    void *dpy, *surf;
    uint64_t id = 0;

    if (!A.resolved) {
        android_resolve();
    }
    if (A.surface == NULL || A.display == NULL || A.next == NULL || A.stamps == NULL) {
        return 0;
    }
    dpy = A.display();
    surf = A.surface(EGL_DRAW_);
    if (dpy == NULL || surf == NULL) {
        return 0;
    }
    if (!A.enabled && A.attrib != NULL) {
        A.attrib(dpy, surf, EGL_TIMESTAMPS_ANDROID_, 1);
        A.enabled = 1;
    }
    return A.next(dpy, surf, &id) ? id : 0;
}

static uint64_t plat_blank(uint64_t ret, uint64_t frameId, void *user)
{
    static const int kWhich[1] = {EGL_DISPLAY_PRESENT_TIME_ANDROID_};
    int64_t value = -2;

    (void)ret;
    (void)user;
    if (frameId == 0 || A.stamps == NULL) {
        return 0;
    }
    if (!A.stamps(A.display(), A.surface(EGL_DRAW_), frameId, 1, kWhich, &value) || value <= 0) {
        return 0; /* pending (-2), invalid (-1) or an old frame the compositor forgot */
    }
    return (uint64_t)value; /* CLOCK_MONOTONIC ns: the clock of p4_os_now_ns */
}
#else
static uint64_t plat_blank(uint64_t ret, uint64_t frameId, void *user)
{
    (void)ret;
    (void)frameId;
    (void)user;
    return 0; /* no blank clock: a blocking swap returns at the blank, so the swap's return stands in for it */
}
#endif

void p4lat_use_blank_source(uint64_t (*blank_after)(uint64_t ret, uint64_t frameId, void *user), void *user)
{
    L.blank = blank_after != NULL ? blank_after : plat_blank;
    L.blankUser = user;
}

/* ---------------------------------------------------------------- the trace */

static void print_summary(int whole);

static void at_exit(void)
{
    if (L.on == 1 && !L.attached && L.total.frames != 0) {
        print_summary(1);
    }
    if (L.csv != NULL) {
        fclose(L.csv);
        L.csv = NULL;
    }
}

static void trace_start(const char *value)
{
    L.on = 1;
    if (L.blank == NULL) {
        L.blank = plat_blank;
    }
    if (value != NULL && value[0] != '\0' && strcmp(value, "1") != 0) {
        L.csv = fopen(value, "w"); /* path-audit-ok: a developer trace file named by P4PC_LATENCY_TRACE, like P4PC_PAD_TRACE */
        if (L.csv == NULL) {
            fprintf(stderr, "p4lat: cannot open %s\n", value);
        } else {
            fprintf(L.csv, "seq,pad_first_ns,pad_last_ns,pad_reads,handoff_ns,rt_begin_ns,swap_call_ns,swap_ret_ns,rt_done_ns,blank_ns,real_blank,"
                           "pad_to_handoff_ms,handoff_to_swap_ms,swap_block_ms,swap_to_blank_ms,pad_to_blank_ms,first_to_blank_ms\n");
        }
    }
    if (!L.atexitSet) {
        L.atexitSet = 1;
        atexit(at_exit);
    }
}

int p4lat_enabled(void)
{
    if (L.on < 0) {
        const char *v = getenv("P4PC_LATENCY_TRACE");

        if (v == NULL || v[0] == '\0' || strcmp(v, "0") == 0) {
            L.on = 0;
        } else {
            trace_start(v);
        }
    }
    return L.on == 1;
}

void p4lat_test_start(const char *csv_path)
{
    memset(&L, 0, sizeof L);
    trace_start(csv_path);
    L.attached = 1; /* the test reads the statistics itself */
}

void p4lat_test_stop(void)
{
    if (L.csv != NULL) {
        fclose(L.csv);
    }
    memset(&L, 0, sizeof L);
    L.on = 0;
}

void p4lat_diag_attach(void)
{
    L.attached = 1;
}

const P4LatStats *p4lat_total(void)
{
    return &L.total;
}

void p4lat_pad_read(uint64_t now, uint64_t pump_ns, int pumped)
{
    if (!p4lat_enabled()) {
        return;
    }
    if (L.padReads == 0) {
        L.padFirst = now;
    }
    L.padLast = now;
    L.padReads++;
    L.win.reads++;
    L.total.reads++;
    if (pump_ns != 0 && now >= pump_ns) {
        p4lat_hist_add(&L.win.state_age, now - pump_ns);
        p4lat_hist_add(&L.total.state_age, now - pump_ns);
    }
    if (!pumped) {
        L.win.throttled++;
        L.total.throttled++;
    }
}

void p4lat_handoff(uint64_t now)
{
    Slot *s;

    if (!p4lat_enabled()) {
        return;
    }
    s = &L.ring[++L.handoffs & RING_MASK];
    s->padFirst = L.padFirst;
    s->padLast = L.padLast;
    s->padReads = L.padReads;
    s->handoff = now;
    L.padFirst = L.padLast = 0;
    L.padReads = 0;
}

void p4lat_rt_start(void)
{
    if (!p4lat_enabled()) {
        return;
    }
    memset(L.ring, 0, sizeof L.ring); /* the game thread is the caller and has handed off everything it will; the render thread is not running */
    L.rtNext = L.handoffs + 1u;
    L.finalized = L.handoffs;
    L.rtOpen = 0;
    L.lastRet = 0;
}

static Slot *rt_slot(void)
{
    return &L.ring[L.rtNext & RING_MASK];
}

void p4lat_rt_begin(uint64_t now)
{
    if (!p4lat_enabled() || L.rtOpen) {
        return;
    }
    L.rtOpen = 1;
    rt_slot()->rtBegin = now;
}

void p4lat_pre_swap(void)
{
    if (!p4lat_enabled()) {
        return;
    }
#if defined(__ANDROID__)
    rt_slot()->frameId = android_frame_id();
#endif
}

void p4lat_rt_swap(uint64_t call, uint64_t ret)
{
    Slot *s;

    if (!p4lat_enabled()) {
        return;
    }
    s = rt_slot();
    s->swapCall = call;
    s->swapRet = ret;
}

static void add_both(P4LatHist *w, P4LatHist *t, uint64_t ns)
{
    p4lat_hist_add(w, ns);
    p4lat_hist_add(t, ns);
}

static uint64_t span(uint64_t a, uint64_t b)
{
    return a != 0 && b >= a ? b - a : 0;
}

static void finalize(uint32_t seq)
{
    Slot *s = &L.ring[seq & RING_MASK];
    uint64_t blank = 0;
    int real = 0;

    if (s->swapRet != 0) {
        blank = L.blank != NULL ? L.blank(s->swapRet, s->frameId, L.blankUser) : 0;
        real = blank != 0;
        if (!real) {
            blank = s->swapRet;
        }
        if (blank < s->swapRet) {
            blank = s->swapRet;
        }
        L.win.frames++;
        L.total.frames++;
        if (real) {
            L.win.vblank_real++;
            L.total.vblank_real++;
        }
        if (s->swapRet - s->swapCall < INSTANT_NS) {
            L.win.swap_instant++;
            L.total.swap_instant++;
        }
        if (s->handoff != 0) {
            add_both(&L.win.handoff_to_swap, &L.total.handoff_to_swap, span(s->handoff, s->swapCall));
        }
        add_both(&L.win.swap_block, &L.total.swap_block, span(s->swapCall, s->swapRet));
        add_both(&L.win.swap_to_blank, &L.total.swap_to_blank, blank - s->swapRet);
        if (s->padLast != 0 && s->handoff != 0) {
            add_both(&L.win.pad_to_handoff, &L.total.pad_to_handoff, span(s->padLast, s->handoff));
            add_both(&L.win.first_to_handoff, &L.total.first_to_handoff, span(s->padFirst, s->handoff));
            add_both(&L.win.pad_to_blank, &L.total.pad_to_blank, span(s->padLast, blank));
            add_both(&L.win.first_to_blank, &L.total.first_to_blank, span(s->padFirst, blank));
        }
        if (L.lastRet != 0 && s->swapRet > L.lastRet) {
            add_both(&L.win.swap_interval, &L.total.swap_interval, s->swapRet - L.lastRet);
        }
        L.lastRet = s->swapRet;
        if (L.csv != NULL) {
            fprintf(L.csv, "%u,%llu,%llu,%u,%llu,%llu,%llu,%llu,%llu,%llu,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n", (unsigned)seq, (unsigned long long)s->padFirst,
                    (unsigned long long)s->padLast, s->padReads, (unsigned long long)s->handoff, (unsigned long long)s->rtBegin, (unsigned long long)s->swapCall,
                    (unsigned long long)s->swapRet, (unsigned long long)s->rtDone, (unsigned long long)blank, real,
                    (double)span(s->padLast, s->handoff) / 1e6, (double)span(s->handoff, s->swapCall) / 1e6, (double)span(s->swapCall, s->swapRet) / 1e6,
                    (double)(blank - s->swapRet) / 1e6, (double)span(s->padLast, blank) / 1e6, (double)span(s->padFirst, blank) / 1e6);
        }
        if (!L.attached && ++L.sincePrint >= PRINT_EVERY) {
            L.sincePrint = 0;
            print_summary(0);
        }
    }
    memset(s, 0, sizeof *s);
}

static void settle(void)
{
    /* Frames older than DEFER behind the one just finished are final: the platform's late timestamps (Android) have arrived for them. */
    while (L.finalized + DEFER < L.rtNext) {
        finalize(++L.finalized);
    }
}

void p4lat_rt_end(uint64_t now)
{
    if (!p4lat_enabled()) {
        return;
    }
    if (!L.rtOpen) {
        rt_slot()->rtBegin = now; /* an empty frame: no chunk started it */
    }
    rt_slot()->rtDone = now;
    L.rtOpen = 0;
    L.rtNext++;
    settle();
}

void p4lat_inline_swap(uint64_t handoff, uint64_t call, uint64_t ret)
{
    if (!p4lat_enabled()) {
        return;
    }
    p4lat_handoff(handoff);
    L.rtNext = L.handoffs;
    L.rtOpen = 1;
    L.ring[L.rtNext & RING_MASK].rtBegin = handoff;
    p4lat_rt_swap(call, ret);
    p4lat_rt_end(ret);
}

/* ---------------------------------------------------------------- the lines */

static int fmt_hist(char *out, size_t cap, const char *name, const P4LatHist *h)
{
    if (h->n == 0) {
        return snprintf(out, cap, " %s n/a;", name);
    }
    return snprintf(out, cap, " %s %.1f/%.1f/%.1f/%.1f;", name, (double)h->sum_ns / (double)h->n / 1e6, (double)p4lat_hist_percentile_ns(h, 50) / 1e6,
                    (double)p4lat_hist_percentile_ns(h, 95) / 1e6, (double)h->max_ns / 1e6);
}

int p4lat_format(char *out, size_t cap, int whole_run, int reset)
{
    P4LatStats *s = whole_run ? &L.total : &L.win;
    int n;

    if (s->frames == 0 || cap < 64) {
        return 0;
    }
    n = snprintf(out, cap, "latency (ms, mean/p50/p95/max) %s %llu frames, blank %s:", whole_run ? "run" : "window", (unsigned long long)s->frames,
                 s->vblank_real == s->frames ? "from the platform" : s->vblank_real == 0 ? "inferred from the swap return" : "mixed");
    n += fmt_hist(out + n, cap - (size_t)n, "pad->blank", &s->pad_to_blank);
    n += fmt_hist(out + n, cap - (size_t)n, "pad->handoff", &s->pad_to_handoff);
    n += fmt_hist(out + n, cap - (size_t)n, "handoff->swap", &s->handoff_to_swap);
    n += fmt_hist(out + n, cap - (size_t)n, "swap block", &s->swap_block);
    n += fmt_hist(out + n, cap - (size_t)n, "swap->blank", &s->swap_to_blank);
    n += fmt_hist(out + n, cap - (size_t)n, "swap interval", &s->swap_interval);
    n += snprintf(out + n, cap - (size_t)n, " swaps returning within 1 ms %.1f%%; pad reads %.2f/frame, %.1f%% were held back by the 2 ms pump throttle;",
                  100.0 * (double)s->swap_instant / (double)s->frames, (double)s->reads / (double)s->frames,
                  s->reads != 0 ? 100.0 * (double)s->throttled / (double)s->reads : 0.0);
    n += fmt_hist(out + n, cap - (size_t)n, "event-state age", &s->state_age);
    if (reset && !whole_run) {
        memset(&L.win, 0, sizeof L.win);
    }
    return n < (int)cap ? n : (int)cap - 1;
}

static void print_summary(int whole)
{
    if (p4lat_format(L.line, sizeof L.line, whole, 1) > 0) {
        fprintf(stderr, "p4lat: %s\n", L.line);
    }
}
