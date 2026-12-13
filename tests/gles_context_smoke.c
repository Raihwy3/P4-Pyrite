/* The renderer's GL context on this machine, with no game data: the port's own API choice and attributes (src/render/p4gl_api.h: OpenGL ES 3.0
 * by default; on macOS through ANGLE from the app bundle or beside the executable, Metal unless ANGLE_DEFAULT_PLATFORM says otherwise), a
 * hidden window, the context through the renderer's window-system calls (p4gl_win.h), the renderer's loader (p4gl_gl_load) and shader header
 * (p4gl_gl_compile_shader), then a clear and one triangle drawn into an RGBA8 framebuffer object, read back and checked at two pixels.
 * Prints the context's GL strings and writes the 64x64 picture to argv[1] as a PNG. A default ES request that fails falls back to desktop
 * OpenGL 3.3 core like p4gl_context_open does.
 *
 * Exit 77 (ctest skip) when the machine gives no context. P4PC_REQUIRE_GLES=1 turns that and a desktop fallback into a failure (a CI host
 * that must have the ES path); P4PC_REQUIRE_GL_RENDERER=<text> fails when GL_RENDERER does not contain <text> (for example ANGLE's "Metal"). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "gles_context_evidence.h"
#include "p4gl_api.h"
#include "p4gl_gl.h"
#include "p4gl_rt.h"
#include "p4gl_win.h"
#include "p4png.h"

#ifndef GL_SHADING_LANGUAGE_VERSION
#define GL_SHADING_LANGUAGE_VERSION 0x8B8C
#endif

enum { kSize = 64 };

static int sRequire;

static int unavailable(const char *what)
{
    printf("gles_context_smoke: %s: %s\n", what, SDL_GetError());
    return sRequire ? 1 : 77;
}


static const char kVertex[] =
    "layout(location = 0) in vec2 aPos;\n"
    "layout(location = 1) in vec3 aColor;\n"
    "out vec3 vColor;\n"
    "void main() { vColor = aColor; gl_Position = vec4(aPos, 0.0, 1.0); }\n";
static const char kFragment[] =
    "in vec3 vColor;\n"
    "out vec4 fragColor;\n"
    "void main() { fragColor = vec4(vColor, 1.0); }\n";

static int near(const unsigned char *px, int r, int g, int b)
{
    return abs(px[0] - r) <= 2 && abs(px[1] - g) <= 2 && abs(px[2] - b) <= 2 && px[3] == 255;
}

/* The window framebuffer's sRGB encoding (src/render/p4gl_gl.c, probe_window_srgb): on a machine whose driver can give a window an sRGB-capable
 * format and encode writes to it, the picture the present blit stores must be the one the game drew. This is the washed-out look of AMD's WGL
 * (black 25 stored as 88). The stage makes such a window, switches the encoding on, and checks the renderer's three answers: p4gl_gl_load
 * switches it off, a forced decoding blit stores texels as they are (nearest and bilinear), and nothing else changes. A driver that gives no such
 * window or does not encode on request leaves the stage skipped, which is not a failure. */
#define SRGB_ENABLE 0x8DB9u

/* The window's encoding is switched on through the driver's own glEnable, not the renderer's state cache, which would remember a setting the
 * renderer itself never makes. */
static void srgb_encoding_on(void)
{
    static void (P4GL_APIENTRY *rawEnable)(GLenum cap);

    if (rawEnable == NULL) {
        rawEnable = (void (P4GL_APIENTRY *)(GLenum))p4gl_win_proc("glEnable");
    }
    if (rawEnable != NULL) {
        rawEnable(SRGB_ENABLE);
    }
}

static int window_red(int value)
{
    unsigned char px[4] = {0, 0, 0, 0};

    p4gl_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    p4gl_glColorMask(1, 1, 1, 1);
    p4gl_glClearColor((float)value / 255.0f, (float)value / 255.0f, (float)value / 255.0f, 1.0f);
    p4gl_glClear(GL_COLOR_BUFFER_BIT);
    p4gl_glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    return px[0];
}

static int close_to(int got, int want, int slack)
{
    return abs(got - want) <= slack;
}

static int srgb_window_stage(int fallbackDesktop)
{
    enum { kSrc = 4, kOut = 8 };
    SDL_Window *window;
    SDL_GLContext ctx;
    int capable = 0, bad = 0, stored;
    GLuint tex = 0;
    unsigned char texels[kSrc * kSrc * 4], out[kOut * kOut * 4];
    static const int kValues[kSrc] = {0, 25, 128, 255};

    if (fallbackDesktop) {
        SDL_GL_ResetAttributes();
        p4gl_api_set_attributes_desktop();
    } else {
        p4gl_api_set_attributes();
    }
    SDL_GL_SetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, 1);
    window = p4gl_api_create_window("gles_context_smoke srgb", kSize, kSize, P4GL_WIN_FLAG | SDL_WINDOW_HIDDEN);
    if (window == NULL) {
        printf("gles_context_smoke: window sRGB stage skipped: no window (%s)\n", SDL_GetError());
        return 0;
    }
    ctx = p4gl_win_create_context(window);
    if (ctx == NULL || !p4gl_win_make_current(window, ctx) || p4gl_gl_load() != 0) {
        printf("gles_context_smoke: window sRGB stage skipped: no context\n");
        if (ctx != NULL) p4gl_win_destroy_context(ctx);
        SDL_DestroyWindow(window);
        return 0;
    }
    SDL_GL_GetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, &capable);
    p4gl_glGetError();
    srgb_encoding_on();
    stored = p4gl_glGetError() == GL_NO_ERROR ? window_red(25) : -1;
    if (!capable || !close_to(stored, 88, 4)) {
        printf("gles_context_smoke: window sRGB stage skipped: this window does not encode (sRGB capable %d, 25/255 stored as %d)\n", capable, stored);
        p4gl_win_destroy_context(ctx);
        SDL_DestroyWindow(window);
        return 0;
    }
    printf("gles_context_smoke: window sRGB stage: the window encodes (25/255 stored as %d)\n", stored);

    /* 1. the renderer's load of a context (also its recovery after a loss) finds the encoding and switches it off */
    if (p4gl_gl_load() != 0) {
        printf("gles_context_smoke: FAIL: p4gl_gl_load again\n");
        return 1;
    }
    stored = window_red(25);
    printf("gles_context_smoke: after p4gl_gl_load 25/255 is stored as %d, window decodes: %d\n", stored, p4gl_gl_window_srgb());
    if (!close_to(stored, 25, 1) || p4gl_gl_window_srgb()) {
        printf("gles_context_smoke: FAIL: the window still stores 25/255 as %d (decode pass %d): the picture would be washed out\n", stored, p4gl_gl_window_srgb());
        bad = 1;
    }

    /* 2. a window that keeps encoding: the decoding blit stores the frame as it is */
    SDL_setenv_unsafe("P4PC_WINDOW_SRGB", "decode", 1);
    if (p4gl_gl_load() != 0) {
        printf("gles_context_smoke: FAIL: p4gl_gl_load with the decoding blit forced\n");
        return 1;
    }
    SDL_unsetenv_unsafe("P4PC_WINDOW_SRGB");
    srgb_encoding_on();
    if (!p4gl_gl_window_srgb()) {
        printf("gles_context_smoke: FAIL: the forced decoding blit is not on\n");
        bad = 1;
    }
    for (int y = 0; y < kSrc; y++) {
        for (int x = 0; x < kSrc; x++) {
            unsigned char *t = texels + (y * kSrc + x) * 4;

            t[0] = (unsigned char)kValues[x];
            t[1] = (unsigned char)kValues[y];
            t[2] = (unsigned char)((kValues[x] + kValues[y]) / 2);
            t[3] = 255;
        }
    }
    p4gl_glGenTextures(1, &tex);
    p4gl_glBindTexture(GL_TEXTURE_2D, tex);
    p4gl_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p4gl_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p4gl_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kSrc, kSrc, 0, GL_RGBA, GL_UNSIGNED_BYTE, texels);
    for (int linear = 0; linear < 2; linear++) {
        int worst = 0;

        p4gl_glBindFramebuffer(GL_FRAMEBUFFER, 0);
        p4gl_glColorMask(1, 1, 1, 1);
        p4gl_glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        p4gl_glClear(GL_COLOR_BUFFER_BIT);
        /* nearest: 1:1 (4x4 into 4x4); linear: 4x4 stretched to 8x8, each output pixel the mean of its four source texels as a blit filters */
        if (!p4gl_gl_present_decoded(tex, kSrc, kSrc, 0, 0, linear ? kOut : kSrc, linear ? kOut : kSrc, linear)) {
            printf("gles_context_smoke: FAIL: the decoding blit did not run\n");
            bad = 1;
            break;
        }
        p4gl_glReadPixels(0, 0, linear ? kOut : kSrc, linear ? kOut : kSrc, GL_RGBA, GL_UNSIGNED_BYTE, out);
        for (int y = 0; y < (linear ? kOut : kSrc); y++) {
            for (int x = 0; x < (linear ? kOut : kSrc); x++) {
                for (int c = 0; c < 3; c++) {
                    float want;
                    int got = out[(y * (linear ? kOut : kSrc) + x) * 4 + c];

                    if (linear) {
                        const float sx = ((float)x + 0.5f) / 2.0f - 0.5f, sy = ((float)y + 0.5f) / 2.0f - 0.5f;
                        int x0 = (int)(sx < 0.0f ? -1.0f : sx), y0 = (int)(sy < 0.0f ? -1.0f : sy);
                        const float fx = sx - (float)x0, fy = sy - (float)y0;
                        int xs[2] = {x0 < 0 ? 0 : x0, x0 + 1 > kSrc - 1 ? kSrc - 1 : x0 + 1};
                        int ys[2] = {y0 < 0 ? 0 : y0, y0 + 1 > kSrc - 1 ? kSrc - 1 : y0 + 1};
                        float v[2][2];

                        for (int j = 0; j < 2; j++) {
                            for (int i = 0; i < 2; i++) v[j][i] = (float)texels[(ys[j] * kSrc + xs[i]) * 4 + c];
                        }
                        want = (v[0][0] * (1.0f - fx) + v[0][1] * fx) * (1.0f - fy) + (v[1][0] * (1.0f - fx) + v[1][1] * fx) * fy;
                    } else {
                        want = (float)texels[(y * kSrc + x) * 4 + c];
                    }
                    if (abs(got - (int)(want + 0.5f)) > worst) worst = abs(got - (int)(want + 0.5f));
                }
            }
        }
        printf("gles_context_smoke: decoding blit (%s), largest difference from the frame's texels %d\n", linear ? "bilinear" : "nearest", worst);
        if (worst > (linear ? 2 : 1)) {
            printf("gles_context_smoke: FAIL: the decoding blit does not store the frame as it is\n");
            bad = 1;
        }
    }
    p4gl_glDeleteTextures(1, &tex);
    p4gl_win_destroy_context(ctx);
    SDL_DestroyWindow(window);
    return bad;
}

/* One triangle and a clear drawn into an RGBA8 framebuffer object, read back into `pixels` and checked at two pixels. Returns 0, 1 when a check failed
 * (the run goes on) or -1 when the stage cannot go on. `label` prefixes the pixel line and the failures. */
static int draw_triangle(const char *label, unsigned char *pixels)
{
    GLuint tex = 0, fbo = 0, vao = 0, vbo = 0, vs, fs, program;
    GLint linked = GL_FALSE;
    int bad = 0;
    static const GLfloat triangle[] = {
        -1.0f, -1.0f, 1.0f, 0.5f, 0.0f,
        1.0f, -1.0f, 1.0f, 0.5f, 0.0f,
        -1.0f, 1.0f, 1.0f, 0.5f, 0.0f,
    };

    p4gl_glGenTextures(1, &tex);
    p4gl_glBindTexture(GL_TEXTURE_2D, tex);
    p4gl_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p4gl_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p4gl_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kSize, kSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    p4gl_glGenFramebuffers(1, &fbo);
    p4gl_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    p4gl_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    if (p4gl_glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        printf("gles_context_smoke: FAIL: the RGBA8 framebuffer is incomplete\n");
        return -1;
    }
    vs = p4gl_gl_compile_shader(GL_VERTEX_SHADER, kVertex, "smoke vertex");
    fs = p4gl_gl_compile_shader(GL_FRAGMENT_SHADER, kFragment, "smoke fragment");
    program = p4gl_glCreateProgram();
    if (vs == 0 || fs == 0) {
        printf("gles_context_smoke: FAIL: shader compile\n");
        return -1;
    }
    p4gl_glAttachShader(program, vs);
    p4gl_glAttachShader(program, fs);
    p4gl_glLinkProgram(program);
    p4gl_glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        printf("gles_context_smoke: FAIL: program link\n");
        return -1;
    }
    p4gl_glGenVertexArrays(1, &vao);
    p4gl_glBindVertexArray(vao);
    p4gl_glGenBuffers(1, &vbo);
    p4gl_glBindBuffer(GL_ARRAY_BUFFER, vbo);
    p4gl_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof triangle, triangle, GL_STATIC_DRAW);
    p4gl_glEnableVertexAttribArray(0);
    p4gl_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (const void *)0);
    p4gl_glEnableVertexAttribArray(1);
    p4gl_glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (const void *)(2 * sizeof(GLfloat)));

    p4gl_glViewport(0, 0, kSize, kSize);
    p4gl_glClearColor(0.1f, 0.2f, 0.3f, 1.0f);
    p4gl_glClear(GL_COLOR_BUFFER_BIT);
    p4gl_glUseProgram(program);
    p4gl_glDrawArrays(GL_TRIANGLES, 0, 3);
    p4gl_glReadPixels(0, 0, kSize, kSize, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    if (p4gl_glGetError() != GL_NO_ERROR) {
        printf("gles_context_smoke: FAIL: a GL error after the draw\n");
        bad = 1;
    }
    /* (8, 8) is inside the lower-left triangle, (56, 56) outside it: the triangle's colour and the clear colour */
    {
        const unsigned char *in = pixels + (8 * kSize + 8) * 4, *out = pixels + (56 * kSize + 56) * 4;

        printf("gles_context_smoke: %spixel (8,8) = %u %u %u %u, pixel (56,56) = %u %u %u %u\n", label, in[0], in[1], in[2], in[3], out[0], out[1],
               out[2], out[3]);
        if (!near(in, 255, 128, 0) || !near(out, 26, 51, 77)) {
            printf("gles_context_smoke: FAIL: %sexpected 255 128 0 255 inside the triangle and 26 51 77 255 outside\n", label);
            bad = 1;
        }
    }
    /* the resources go, so that the picture can be drawn again (after the render thread starts, after a context replacement) */
    p4gl_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    p4gl_glBindVertexArray(0); /* (the vertex array object stays: the table has no delete for it, and the context is destroyed after) */
    p4gl_glUseProgram(0);
    p4gl_glDeleteBuffers(1, &vbo);
    p4gl_glDeleteProgram(program);
    p4gl_glDeleteShader(vs);
    p4gl_glDeleteShader(fs);
    p4gl_glDeleteFramebuffers(1, &fbo);
    p4gl_glDeleteTextures(1, &tex);
    return bad;
}

/* The render thread (src/render/p4gl_rt.c, docs/platform/render_thread.md) on this machine's context, run when P4PC_RENDER_THREAD=1 (the test
 * gles_context_smoke_rt): the context goes to the render thread, the picture is drawn through it, thirty frames (P4PC_SMOKE_RT_FRAMES) are swapped by it
 * with the frame fence in between and a texture and a buffer uploaded in each (the present of the game: p4gl_rt_swap, p4gl_rt_frame_end), and the context is replaced as after a loss (p4gl_context.c
 * context_recover: stop without taking the context back, destroy, create, load, start) and drawn on again. The calls that answer (glReadPixels, the
 * shader and framebuffer queries) wait for the thread, so a wrong thread, a context that cannot be made current there or a swap that fails shows. */
static int render_thread_stage(SDL_Window *window, P4GlContext *ctx)
{
    static unsigned char pixels[kSize * kSize * 4], texels[16 * 16 * 4];
    static float verts[256];
    unsigned long long before[6], after[6], framesBefore;
    int bad = 0, r, i, kFrames = 30;
    GLuint upTex = 0, upBuf = 0;
    const char *frames = getenv("P4PC_SMOKE_RT_FRAMES");

    if (!p4gl_rt_wanted()) {
        return 0;
    }
    if (!p4gl_rt_start(window, *ctx)) {
        printf("gles_context_smoke: FAIL: the render thread did not start\n");
        return 1;
    }
    printf("gles_context_smoke: render thread running on the context\n");
    r = draw_triangle("render thread: ", pixels);
    if (r < 0) {
        p4gl_rt_stop(1);
        return 1;
    }
    bad |= r;
    if (frames != NULL && atoi(frames) > 0) {
        kFrames = atoi(frames);
    }
    p4gl_glGenTextures(1, &upTex);
    p4gl_glBindTexture(GL_TEXTURE_2D, upTex);
    p4gl_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 16, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    p4gl_glGenBuffers(1, &upBuf);
    p4gl_rt_counters(before);
    framesBefore = p4gl_rt_frames_done();
    for (i = 0; i < kFrames; i++) {
        memset(texels, i & 255, sizeof texels);   /* owned copies: the buffers change under the thread's feet, as the game's do */
        verts[0] = (float)i;
        p4gl_glBindTexture(GL_TEXTURE_2D, upTex);
        p4gl_glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 16, 16, GL_RGBA, GL_UNSIGNED_BYTE, texels);
        p4gl_glBindBuffer(GL_ARRAY_BUFFER, upBuf);
        p4gl_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof verts, verts, GL_STREAM_DRAW);
        p4gl_glBindFramebuffer(GL_FRAMEBUFFER, 0);
        p4gl_glViewport(0, 0, kSize, kSize);
        p4gl_glClearColor((float)i / (float)kFrames, 0.25f, 0.5f, 1.0f);
        p4gl_glClear(GL_COLOR_BUFFER_BIT);
        p4gl_rt_swap(window);
        p4gl_rt_frame_end();
        if (p4gl_rt_context_lost()) {
            printf("gles_context_smoke: FAIL: the render thread reports the context lost at swap %d\n", i);
            bad = 1;
            break;
        }
    }
    p4gl_rt_drain();
    p4gl_rt_counters(after);
    p4gl_glDeleteBuffers(1, &upBuf);
    p4gl_glDeleteTextures(1, &upTex);
    printf("gles_context_smoke: render thread: %llu swaps, %llu frames, %llu records, %llu round trips\n", after[4] - before[4],
           p4gl_rt_frames_done() - framesBefore, after[0] - before[0], after[1] - before[1]);
    if (!bad && (after[4] - before[4] != (unsigned long long)kFrames || p4gl_rt_frames_done() - framesBefore < (unsigned long long)kFrames)) {
        printf("gles_context_smoke: FAIL: %d frames were presented and the render thread swapped %llu and finished %llu\n", kFrames,
               after[4] - before[4], p4gl_rt_frames_done() - framesBefore);
        bad = 1;
    }
    r = draw_triangle("render thread, after the swaps: ", pixels);
    if (r < 0) {
        p4gl_rt_stop(1);
        return 1;
    }
    bad |= r;

    /* the context is replaced (what the game does after EGL_CONTEXT_LOST or an Android resume) */
    p4gl_rt_stop(0);
    p4gl_win_make_current(window, NULL);
    p4gl_win_destroy_context(*ctx);
    *ctx = p4gl_win_create_context(window);
    if (*ctx == NULL || !p4gl_win_make_current(window, *ctx) || p4gl_gl_load() != 0) {
        printf("gles_context_smoke: FAIL: no usable context after the replacement: %s\n", p4gl_win_error());
        *ctx = NULL;
        return 1;
    }
    p4gl_gl_context_reset();
    if (!p4gl_rt_start(window, *ctx)) {
        printf("gles_context_smoke: FAIL: the render thread did not start on the new context\n");
        return 1;
    }
    r = draw_triangle("render thread, new context: ", pixels);
    if (r < 0) {
        p4gl_rt_stop(1);
        return 1;
    }
    bad |= r;
    p4gl_rt_stop(1);
    if (!bad) {
        printf("gles_context_smoke: render thread stage OK\n");
    }
    return bad;
}

int main(int argc, char **argv)
{
    const char *require = getenv("P4PC_REQUIRE_GLES");
    const char *wantRenderer = getenv("P4PC_REQUIRE_GL_RENDERER");
    SDL_Window *window;
    P4GlContext ctx;
    int fallback = 0, bad = 0;
    static unsigned char pixels[kSize * kSize * 4], flipped[kSize * kSize * 4];

    sRequire = require != NULL && require[0] == '1';
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return unavailable("SDL_Init failed");
    }
    printf("gles_context_smoke: SDL video driver %s\n", SDL_GetCurrentVideoDriver());
    p4gl_api_set_attributes();
    window = p4gl_api_create_window("gles_context_smoke", kSize, kSize, P4GL_WIN_FLAG | SDL_WINDOW_HIDDEN);
    if (window == NULL) {
        return unavailable("no window");
    }
    p4gl_api_set_attributes();      /* again, as p4gl_context_open does: the window may be the desktop fallback's (p4gl_api_create_window) */
    ctx = p4gl_win_create_context(window);
    if (ctx == NULL && p4gl_api_wants_es() && !p4gl_api_explicit()) {
        printf("gles_context_smoke: OpenGL ES 3.0 context failed (%s); trying desktop OpenGL 3.3 core like the game\n", p4gl_win_error());
        SDL_GL_ResetAttributes();
        p4gl_api_set_attributes_desktop();
        ctx = p4gl_win_create_context(window);
        fallback = 1;
    }
    if (ctx == NULL || !p4gl_win_make_current(window, ctx)) {
        printf("gles_context_smoke: no GL context: %s\n", p4gl_win_error());
        return sRequire ? 1 : 77;
    }
    if (p4gl_gl_load() != 0) {
        printf("gles_context_smoke: GL entry points missing\n");
        return sRequire ? 1 : 77;
    }
    printf("gles_context_smoke: GL_VENDOR   %s\n", (const char *)p4gl_glGetString(GL_VENDOR));
    printf("gles_context_smoke: GL_RENDERER %s\n", (const char *)p4gl_glGetString(GL_RENDERER));
    printf("gles_context_smoke: GL_VERSION  %s\n", (const char *)p4gl_glGetString(GL_VERSION));
    printf("gles_context_smoke: GLSL       %s\n", (const char *)p4gl_glGetString(GL_SHADING_LANGUAGE_VERSION));
    printf("gles_context_smoke: %s context%s\n", p4gl_gl_is_es() ? "OpenGL ES" : "desktop OpenGL", fallback ? " (fallback)" : "");
    if (sRequire && (fallback || !p4gl_gl_is_es())) {
        printf("gles_context_smoke: FAIL: P4PC_REQUIRE_GLES=1 and the context is not OpenGL ES\n");
        bad = 1;
    }
    if (wantRenderer != NULL && wantRenderer[0] != '\0' &&
        strstr((const char *)p4gl_glGetString(GL_RENDERER), wantRenderer) == NULL) {
        printf("gles_context_smoke: FAIL: GL_RENDERER does not contain \"%s\"\n", wantRenderer);
        bad = 1;
    }

    {
        const int drawn = draw_triangle("", pixels);

        if (drawn < 0) {
            return 1;
        }
        bad |= drawn;
    }
    if (argc > 1) {
        for (int y = 0; y < kSize; y++) {
            memcpy(flipped + (size_t)y * kSize * 4, pixels + (size_t)(kSize - 1 - y) * kSize * 4, kSize * 4);
        }
        if (p4png_write_rgba(argv[1], kSize, kSize, flipped) != 0) {
            printf("gles_context_smoke: could not write %s\n", argv[1]);
            bad = 1;
        } else {
            printf("gles_context_smoke: wrote %s\n", argv[1]);
        }
    }
    if (!bad && render_thread_stage(window, &ctx)) bad = 1;
    if (ctx == NULL) {
        return 1;
    }
    if (!bad) p4pc_write_renderer_evidence((const char *)p4gl_glGetString(GL_RENDERER), p4gl_gl_is_es(), fallback);
    p4gl_win_destroy_context(ctx);
    SDL_DestroyWindow(window);
    if (!bad && srgb_window_stage(fallback)) bad = 1;
    SDL_Quit();
    if (!bad) {
        printf("gles_context_smoke: OK\n");
    }
    return bad;
}
