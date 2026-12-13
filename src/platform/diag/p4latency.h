/* Input-to-screen latency trace (docs/platform/latency.md): P4PC_LATENCY_TRACE=1 (summary lines) or =<file.csv> (a line per frame as well).
 *
 * Stamps, per presented frame, all on the host's monotonic clock (p4_os_now_ns): the guest's pad read (func_0042ffa0), the game thread's handoff of the frame
 * (p4gl_rt_frame_end), the render thread starting and finishing the frame's records, the swap call and its return, and the blank the frame is shown at.
 * The blank is real where the platform reports it (Windows: the DWM's composition timing; Android: EGL_ANDROID_get_frame_timestamps) and inferred from the
 * swap's return elsewhere (a blocking swap returns at the blank). Nothing here touches guest state or the game's clock; off, every entry is one test.
 *
 * The functions take the time as an argument so the test can drive them with exact numbers. */
#ifndef P4PC_DIAG_P4LATENCY_H
#define P4PC_DIAG_P4LATENCY_H

#include <stddef.h>
#include <stdint.h>

/* 1 when P4PC_LATENCY_TRACE asks for the trace (read once). */
int p4lat_enabled(void);
/* Puts the trace on the render thread's and the pad reader's hooks when it is asked for (p4latency_install.c; the loader calls it at start-up). */
void p4lat_install(void);

/* ---- the game thread ---- */
/* A pad read at `now`; `pump_ns` is when SDL's events were last pumped (the state the read returns is that old) and `pumped` says this read did it (a read that
 * pumped is not held back by the throttle; one that did not found the state up to 2 ms old). */
void p4lat_pad_read(uint64_t now, uint64_t pump_ns, int pumped);
/* The frame is handed to the render thread (or, with no render thread, to the swap): closes the pad reads of this update, opens frame `seq` (1, 2, ...). */
void p4lat_handoff(uint64_t now);

/* ---- the render thread (or the game thread, with none) ---- */
/* The render thread starts (or restarts after a context replacement): the frames it executes from now on are the ones handed off from now on. */
void p4lat_rt_start(void);
/* The render thread begins executing the next frame's records at `now` (idempotent until the frame ends). */
void p4lat_rt_begin(uint64_t now);
/* Just before the swap of the frame being executed (the platform may need a frame id from the window system before the swap). */
void p4lat_pre_swap(void);
/* The swap of the frame being executed: called at `call`, returned at `ret`. */
void p4lat_rt_swap(uint64_t call, uint64_t ret);
/* The frame being executed is finished. */
void p4lat_rt_end(uint64_t now);
/* No render thread: the frame is handed off, swapped and finished on the game thread. */
void p4lat_inline_swap(uint64_t handoff, uint64_t call, uint64_t ret);

/* ---- results ---- */
enum { P4LAT_BINS = 400, P4LAT_BIN_NS = 250000 }; /* 0.25 ms bins up to 100 ms; the last bin holds everything longer */

typedef struct P4LatHist {
    uint64_t n, sum_ns, max_ns;
    uint32_t bin[P4LAT_BINS];
} P4LatHist;

void p4lat_hist_add(P4LatHist *h, uint64_t ns);
/* The smallest bin edge in ns that `percent` (1..100) of the samples did not exceed; 0 for none. */
uint64_t p4lat_hist_percentile_ns(const P4LatHist *h, unsigned percent);

typedef struct P4LatStats {
    uint64_t frames, vblank_real, swap_instant;
    uint64_t reads, throttled; /* pad reads, and those the throttle held back from pumping (they returned the state of an earlier pump) */
    P4LatHist pad_to_handoff;   /* last pad read of the update -> handoff (the game thread's work) */
    P4LatHist first_to_handoff; /* first pad read after the previous handoff -> handoff */
    P4LatHist handoff_to_swap;  /* handoff -> swap call (render thread's queue and GPU submit) */
    P4LatHist swap_block;       /* swap call -> swap return */
    P4LatHist swap_to_blank;    /* swap return -> the blank that shows the frame */
    P4LatHist pad_to_blank;     /* last pad read -> the blank (the whole path except the wait for the input itself) */
    P4LatHist first_to_blank;   /* first pad read -> the blank */
    P4LatHist swap_interval;    /* swap return to the previous swap return */
    P4LatHist state_age;        /* a pad read's age of the last event pump */
} P4LatStats;

/* The window and the whole run's statistics (windows are cleared by p4lat_format with reset). */
const P4LatStats *p4lat_total(void);
/* One summary line for the window (reset != 0 clears it) or the run (which == 1). Returns the length, 0 when there is nothing to say. */
int p4lat_format(char *out, size_t cap, int whole_run, int reset);
/* The blank grid of the platform clock: first blank at or after `t` on the grid through `ref` with `period` (0 period: `t`). */
uint64_t p4lat_grid_after(uint64_t ref, uint64_t period, uint64_t t);

/* The player diagnostics (p4diag) take over the periodic and exit summaries: the trace stays quiet by itself from now on. */
void p4lat_diag_attach(void);

/* Test seam: the platform's blank reporter (NULL: the real one). It returns the blank that shows the frame swapped at `ret` (`frame_id`: the window system's
 * id of the frame, 0 when it has none), or 0 when unknown. */
void p4lat_use_blank_source(uint64_t (*blank_after)(uint64_t ret, uint64_t frame_id, void *user), void *user);
/* Test seam: starts the trace without the environment (path NULL: summaries only), and stops it. */
void p4lat_test_start(const char *csv_path);
void p4lat_test_stop(void);

#endif
