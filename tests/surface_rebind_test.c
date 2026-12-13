/* The surface health state (src/render/p4gl_surface.h): the resume event and the new window surface arrive in either order, and the context must end up bound
 * to the new surface in both, and when the surface comes much later, and when a swap fails with no event at all.
 *
 * The second half models SDL's make-current as it is (SDL_GL_MakeCurrent returns at once when the thread already has that window and context current, whatever surface the
 * context is bound to) with surfaces that have identities: a context bound to a surface that was destroyed and replaced presents nothing. A bind without the release in
 * front of it (v0.1.5: the black picture on a Realme 9 Pro that never came back, "bound to the window's new surface" and a failed swap, in a loop) never recovers by itself, and
 * the rebuild of the context that the health state asks for after a few such binds does; a bind with the release recovers at once; a surface that cannot be drawn to at all
 * is rebuilt with a back-off, not on every frame; and repeated unlucky orders of destroy, create, resume and swap always end in a picture. */
#include <stdio.h>
#include <string.h>

#include "p4gl_surface.h"

static int bad;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            printf("surface_rebind_test: line %d: %s\n", __LINE__, #cond); \
            bad = 1; \
        } \
    } while (0)

/* A fake window system: `surface` says whether a make-current finds one; a swap presents only with a bound surface. */
typedef struct {
    P4GlSurfaceHealth h;
    int surfaceExists; /* the system's current window surface */
    int bound;         /* what the context is bound to (the surface it was bound to is dead once surfaceExists goes 0 and back) */
    int contextOk;
} Fake;

static void destroy_surface(Fake *f) { f->surfaceExists = 0; f->bound = 0; }
static void create_surface(Fake *f) { f->surfaceExists = 1; /* the context is not bound to it yet */ }

/* One frame on the render thread, as p4gl_rt.c's swap does it. */
static int frame(Fake *f)
{
    int presented;

    if (p4gl_surface_wanted(&f->h)) {
        f->bound = f->surfaceExists;
        (void)p4gl_surface_bound(&f->h, f->contextOk, f->bound);
    }
    presented = f->bound;
    p4gl_surface_swapped(&f->h, presented);
    return presented;
}

static void healthy(Fake *f)
{
    f->surfaceExists = f->bound = f->contextOk = 1;
    f->h = (P4GlSurfaceHealth){0};
}

static int fake_checks(void);
static void real_checks(void);

int main(void)
{
    fake_checks();
    real_checks();
    if (!bad) puts("surface_rebind_test: ok");
    return bad;
}

static int fake_checks(void)
{
    Fake f;
    int i, shown;

    /* a healthy run never wants a bind */
    healthy(&f);
    for (i = 0; i < 10; i++) CHECK(frame(&f));
    CHECK(!p4gl_surface_wanted(&f.h) && f.h.rebinds == 0);

    /* the surface is back before the resume event: the failed swap wanted the bind, the event only repeats it */
    healthy(&f);
    destroy_surface(&f);
    CHECK(!frame(&f));
    CHECK(p4gl_surface_wanted(&f.h));
    create_surface(&f);
    p4gl_surface_resumed(&f.h);
    CHECK(frame(&f));
    CHECK(!p4gl_surface_wanted(&f.h) && f.h.rebinds == 1);

    /* the resume event arrives first, the surface 40 frames later (the black-picture case: the old code bound once, to nothing, and never again) */
    healthy(&f);
    destroy_surface(&f);
    p4gl_surface_resumed(&f.h);
    shown = 0;
    for (i = 0; i < 40; i++) shown += frame(&f);
    CHECK(shown == 0 && p4gl_surface_wanted(&f.h) && f.h.waits >= 40);
    create_surface(&f);
    CHECK(frame(&f));
    CHECK(!p4gl_surface_wanted(&f.h) && f.h.rebinds == 1 && f.h.waits == 0 && f.h.failedSwaps == 0);
    for (i = 0; i < 5; i++) CHECK(frame(&f));

    /* the surface was replaced under a context that was bound to the old one and no event came: the next swap fails, and the bind follows it */
    healthy(&f);
    destroy_surface(&f);
    create_surface(&f);
    CHECK(!frame(&f));
    CHECK(frame(&f));

    /* a context that does not survive is told apart from a surface that is not there yet */
    healthy(&f);
    destroy_surface(&f);
    p4gl_surface_resumed(&f.h);
    CHECK(p4gl_surface_bound(&f.h, 1, 0) == P4GL_SURFACE_WAIT);
    CHECK(p4gl_surface_bound(&f.h, 0, 0) == P4GL_SURFACE_CONTEXT_FAILED);
    CHECK(p4gl_surface_wanted(&f.h));
    CHECK(p4gl_surface_bound(&f.h, 1, 1) == P4GL_SURFACE_BOUND && !p4gl_surface_wanted(&f.h));

    return 0;
}

/* ---- the window system as it really behaves */

typedef struct {
    P4GlSurfaceHealth h;
    int surface;       /* identity of the window's current surface, 0 = none */
    int nextId;
    int bound;         /* identity of the surface the context is bound to (a destroyed one stays bound until released), 0 = none */
    int sdlCurrent;    /* SDL's belief: this thread has the window and context current */
    int contextOk;
    int usable;        /* surfaces can be drawn to at all (the driver's side) */
    unsigned rebuilt;  /* context rebuilds done */
} Real;

static void real_new(Real *r)
{
    memset(r, 0, sizeof *r);
    r->surface = r->bound = r->nextId = 1;
    r->sdlCurrent = r->contextOk = r->usable = 1;
}
static void real_destroy(Real *r) { r->surface = 0; /* the context keeps what it was bound to */ }
static void real_create(Real *r) { r->surface = ++r->nextId; }
static void real_release(Real *r) { r->bound = 0; r->sdlCurrent = 0; }
static int real_make_current(Real *r)
{
    if (r->sdlCurrent) {
        return 1; /* SDL_GL_MakeCurrent: already current, touches nothing */
    }
    r->bound = r->surface; /* the window's present surface, or none */
    r->sdlCurrent = 1;
    return r->contextOk;
}
/* a presented swap needs the context bound to the window's present surface, and a driver that takes it */
static int real_swap(Real *r) { return r->usable && r->bound != 0 && r->bound == r->surface; }
static void real_rebuild(Real *r)
{
    r->rebuilt++;
    r->bound = r->surface; /* a new context is made on the window's present surface */
    r->sdlCurrent = 1;
}

/* One frame of p4gl_rt.c's do_swap (and surface_bind), with or without the release before the make-current. */
static int real_frame(Real *r, int release)
{
    int presented;

    if (p4gl_surface_wanted(&r->h)) {
        int made;

        if (release) real_release(r);
        made = real_make_current(r);
        (void)p4gl_surface_bound(&r->h, made, made && r->bound != 0);
    }
    presented = real_swap(r);
    p4gl_surface_swapped(&r->h, presented);
    if (!presented && p4gl_surface_rebuild_wanted(&r->h)) real_rebuild(r);
    return presented;
}

static int run_frames(Real *r, int release, int frames)
{
    int shown = 0;

    for (int i = 0; i < frames; i++) shown += real_frame(r, release);
    return shown;
}

static void real_checks(void)
{
    Real r;
    int shown;

    /* the surface is replaced under the bound context (the app was left and came back), the resume event follows: with the release the picture is back at once */
    real_new(&r);
    real_destroy(&r);
    real_create(&r);
    p4gl_surface_resumed(&r.h);
    shown = run_frames(&r, 1, 10);
    CHECK(shown == 10 && r.rebuilt == 0 && r.h.rebinds == 1);

    /* the same without the release (v0.1.5): a make-current that SDL answers from its cache binds nothing new; every swap fails until the context is rebuilt */
    real_new(&r);
    real_destroy(&r);
    real_create(&r);
    p4gl_surface_resumed(&r.h);
    shown = run_frames(&r, 0, 4);
    CHECK(shown == 0 && r.rebuilt == 0 && r.h.bindsSincePresent >= 3);
    shown = run_frames(&r, 0, 40);
    CHECK(shown > 0 && r.rebuilt == 1); /* the rebuild brought the picture back */
    CHECK(r.h.rebuilds == 0 && r.h.bindsSincePresent == 0); /* and the count starts again */

    /* the surface goes first, the resume event and the new surface 40 frames later: the picture waits, then is back at once */
    real_new(&r);
    real_destroy(&r);
    p4gl_surface_resumed(&r.h);
    shown = run_frames(&r, 1, 40);
    CHECK(shown == 0 && r.rebuilt == 0);
    real_create(&r);
    shown = run_frames(&r, 1, 6);
    CHECK(shown == 6 && r.rebuilt == 0 && r.h.waits == 0);

    /* destroyed and replaced twice with the swaps in between */
    real_new(&r);
    for (int round = 0; round < 3; round++) {
        real_destroy(&r);
        shown = run_frames(&r, 1, 3);
        CHECK(shown == 0);
        real_create(&r);
        shown = run_frames(&r, 1, 3);
        CHECK(shown == 3 || shown == 2); /* the first swap on the replaced surface may fail (no event came), the bind that follows it fixes it */
    }
    CHECK(r.rebuilt == 0);

    /* a surface that cannot be drawn to at all: rebuilds come with a back-off, not on every frame */
    real_new(&r);
    r.usable = 0;
    shown = run_frames(&r, 1, 300);
    CHECK(shown == 0);
    CHECK(r.rebuilt >= 1 && r.rebuilt <= 8); /* 30, 60, 120, 240 binds apart: 300 frames */
    r.usable = 1;
    shown = run_frames(&r, 1, 200);
    CHECK(shown > 0 && r.rebuilt <= 9);
    CHECK(real_swap(&r));

    /* a context that does not survive the release is not a surface problem */
    real_new(&r);
    real_destroy(&r);
    real_create(&r);
    p4gl_surface_resumed(&r.h);
    r.contextOk = 0;
    CHECK(p4gl_surface_bound(&r.h, 0, 0) == P4GL_SURFACE_CONTEXT_FAILED);
}
