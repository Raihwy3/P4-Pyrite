/* Dynamic resolution (optional, off by default; docs/platform/video_presentation.md): the controller, as a pure function of the GPU's time per frame.
 *
 * At an enhanced resolution (scale:N) the picture costs the GPU about N*N times the 640x448 one. With `video.dynamic = on` the render target's scale moves
 * between 1.0 and N in steps of 1/8 so that the GPU's time per frame stays under a budget (default 22 ms of the 33 ms the game ticks at). The pixels of a
 * given size are what they always were: only the size of the target changes, at a frame boundary, as the window resizing of `native` does.
 *
 * Every WINDOW frames the mean GPU time of the window is compared with the budget. Over the budget: the scale falls at once to what the model "cost grows with
 * the pixel count" says gives 90% of it (rounded down to a step; at least one step). Under 65% of it for three windows in a row: the scale rises to what gives
 * 85%, by at most a quarter. Between the two nothing changes, so a scene that sits near a limit does not make the target flip. Scales are in thousandths. */
#ifndef P4GL_DYNRES_H
#define P4GL_DYNRES_H

#include <math.h>
#include <stdint.h>

enum { P4GL_DYNRES_STEP = 125, P4GL_DYNRES_WINDOW = 24, P4GL_DYNRES_CALM_WINDOWS = 3 };

typedef struct {
    unsigned milli;              /* the current scale, thousandths (1000 = the original 640x448) */
    unsigned minMilli, maxMilli; /* the range, multiples of P4GL_DYNRES_STEP */
    uint64_t targetNs;           /* the budget for the GPU's time per frame */
    unsigned frames, calm;
    uint64_t sumNs;
    uint64_t lastAvgNs;          /* the mean of the window that ended last (for the log) */
    unsigned windows;            /* windows completed */
} P4GlDynRes;

static inline unsigned p4gl_dynres_floor_step(double milli)
{
    return (unsigned)(milli / (double)P4GL_DYNRES_STEP) * (unsigned)P4GL_DYNRES_STEP;
}

/* Starts at the top of the range (the setting asked for it) unless `start` is lower. */
static inline void p4gl_dynres_init(P4GlDynRes *d, unsigned minMilli, unsigned maxMilli, uint64_t targetNs)
{
    d->minMilli = p4gl_dynres_floor_step((double)minMilli);
    d->maxMilli = p4gl_dynres_floor_step((double)maxMilli);
    if (d->minMilli < P4GL_DYNRES_STEP) {
        d->minMilli = P4GL_DYNRES_STEP;
    }
    if (d->maxMilli < d->minMilli) {
        d->maxMilli = d->minMilli;
    }
    d->milli = d->maxMilli;
    d->targetNs = targetNs;
    d->frames = d->calm = 0;
    d->sumNs = 0;
    d->lastAvgNs = 0;
    d->windows = 0;
}

/* Feeds one frame's GPU time. Returns 1 when the scale (d->milli) changed and the target has to be resized. */
static inline int p4gl_dynres_frame(P4GlDynRes *d, uint64_t gpuNs)
{
    uint64_t avg;
    unsigned next;
    double want;

    d->sumNs += gpuNs;
    if (++d->frames < (unsigned)P4GL_DYNRES_WINDOW) {
        return 0;
    }
    avg = d->sumNs / d->frames;
    d->lastAvgNs = avg;
    d->windows++;
    d->sumNs = 0;
    d->frames = 0;
    if (avg == 0 || d->targetNs == 0) {
        return 0;
    }
    if (avg > d->targetNs) {
        d->calm = 0;
        want = (double)d->milli * sqrt((double)d->targetNs * 0.90 / (double)avg);
        next = p4gl_dynres_floor_step(want);
        if (next >= d->milli) {
            next = d->milli > (unsigned)P4GL_DYNRES_STEP ? d->milli - (unsigned)P4GL_DYNRES_STEP : d->milli;
        }
        if (next < d->minMilli) {
            next = d->minMilli;
        }
    } else if (avg * 100u < d->targetNs * 65u) {
        if (++d->calm < (unsigned)P4GL_DYNRES_CALM_WINDOWS) {
            return 0;
        }
        d->calm = 0;
        want = (double)d->milli * sqrt((double)d->targetNs * 0.85 / (double)avg);
        if (want > (double)d->milli * 1.25) {
            want = (double)d->milli * 1.25;
        }
        next = p4gl_dynres_floor_step(want);
        if (next > d->maxMilli) {
            next = d->maxMilli;
        }
        if (next <= d->milli) {
            return 0;
        }
    } else {
        d->calm = 0;
        return 0;
    }
    if (next == d->milli) {
        return 0;
    }
    d->milli = next;
    return 1;
}

/* The target's size at a scale: the 1x size of the aspect (width native_width, height 448) times milli/1000, rounded to a pixel. */
static inline unsigned p4gl_dynres_pixels(unsigned base, unsigned milli)
{
    return (unsigned)(((uint64_t)base * milli + 500u) / 1000u);
}

#endif
