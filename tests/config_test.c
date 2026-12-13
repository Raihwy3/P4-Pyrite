/* The settings (src/platform/config/p4cfg.c): the INI parser, the environment's precedence over the file, the video policy that keeps the renderer gates
 * exact by default, and the first-run template. SDL is linked only for SDL_GetPrefPath (never called here: the tests name their text). */
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../src/platform/config/p4cfg.h"
#include "p4pc/os.h"

static int failures;

/* A phone's window is the whole screen: the video settings come out fullscreen there (p4cfg.c readVideo), not on the desktop. */
#ifdef __ANDROID__
#define PHONE_FULLSCREEN 1
#else
#define PHONE_FULLSCREEN 0
#endif

#define CHECK(c)                                                         \
    do {                                                                 \
        if (!(c)) {                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
            failures++;                                                  \
        }                                                                \
    } while (0)

static void unsetAll(void)
{
    static const char *const names[] = {"P4PC_FULLSCREEN", "P4PC_WINDOW_W", "P4PC_WINDOW_H", "P4PC_VSYNC", "P4PC_RESOLUTION", "P4PC_PRESENT_FIT", "P4PC_PRESENT", "P4PC_VOLUME",
                                        "P4PC_STICK_DEADZONE", "P4PC_ASPECT", "P4PC_MOVIE_FIT", "P4PC_DYNRES", "P4PC_FEEDBACK"};
    size_t i;

    for (i = 0; i < sizeof names / sizeof names[0]; i++) {
        p4_os_setenv(names[i], "", 1); /* an empty variable is no setting */
    }
    p4_os_setenv("P4PC_CUTSCENE_FOV", "", 1);
}

int main(void)
{
    const P4CfgVideo *v;

    unsetAll();
    /* A test run (an unattended run asks SDL for the dummy audio driver): the original size, whatever else the environment says. */
    p4_os_setenv("SDL_AUDIODRIVER", "dummy", 1);

    /* Parser: sections, comments, spaces, case of keys, a later duplicate wins. */
    p4cfg_parse_text("# a comment\n[Video]\n Resolution = scale:3 \n; another\nfit=integer\n[audio]\nvolume = 40.5\nlatency = Safe\n[input]\nkb.cross = Z, Space\nbad line\n");
    CHECK(strcmp(p4cfg_str("video.resolution", ""), "scale:3") == 0);
    CHECK(p4cfg_video()->scale == 3);
    CHECK(strcmp(p4cfg_str("video.fit", ""), "integer") == 0);
    CHECK(p4cfg_float("audio.volume", 100.0) > 40.4 && p4cfg_float("audio.volume", 100.0) < 40.6);
    CHECK(strcmp(p4cfg_str("input.kb.cross", ""), "Z, Space") == 0);
    CHECK(strcmp(p4cfg_str("audio.latency", ""), "Safe") == 0); /* the mixer reads the word without regard to case (mixer_latency) */
    CHECK(p4cfg_get("video.width") == NULL);
    CHECK(p4cfg_int("video.width", 7) == 7);
    CHECK(p4cfg_int("audio.volume", 7) == 40);
    p4cfg_parse_text("[video]\nresolution = scale:2\nresolution = scale:4\nwidth = abc\n");
    CHECK(strcmp(p4cfg_str("video.resolution", ""), "scale:4") == 0);
    CHECK(p4cfg_int("video.width", 640) == 640); /* malformed: the default */

    /* Private audio setting: only the dedicated numeric API exposes it. */
    uint64_t key;
    p4cfg_parse_text("[golden]\nhca_key =\n");
    CHECK(p4cfg_hca_key(&key) == 0 && key == 0);
    p4cfg_parse_text("[GOLDEN]\nHCA_KEY = 0x123456789abcdef0\n");
    CHECK(p4cfg_hca_key(&key) == 1 && key == UINT64_C(0x123456789abcdef0));
    CHECK(!strcmp(p4cfg_get("golden.hca_key"), "[redacted]"));
    CHECK(p4cfg_int("golden.hca_key", -1) == -1);
    p4cfg_parse_text("[golden]\nhca_key = not-a-key\n");
    CHECK(p4cfg_hca_key(&key) == -1 && key == 0);
    p4cfg_parse_text("[golden]\nhca_key = 12345678901234567\n");
    CHECK(p4cfg_hca_key(&key) == -1 && key == 0);
    p4cfg_parse_text("[golden]\nhca_key = 0000000000000000\n");
    CHECK(p4cfg_hca_key(&key) == 0 && key == 0);
    p4cfg_parse_text("[video]\nresolution = scale:4\n");

    /* The environment overrides the file. */
    p4_os_setenv("P4PC_RESOLUTION", "1920x1080", 1);
    CHECK(strcmp(p4cfg_str("video.resolution", ""), "1920x1080") == 0);
    p4_os_setenv("P4PC_RESOLUTION", "", 1);
    CHECK(strcmp(p4cfg_str("video.resolution", ""), "scale:4") == 0);
    p4cfg_parse_text("[video]\nresolution = scale:1 ; keep inline\nfit = 4:3 # keep fit\n"
        "[input]\nkb.cross = K, Space ; keep binding\n"
        "[future]\npath = C:/cards/a#b;v\nmarker = #literal\n");
    CHECK(!strcmp(p4cfg_str("video.resolution", ""), "scale:1"));
    CHECK(!strcmp(p4cfg_str("video.fit", ""), "4:3"));
    CHECK(!strcmp(p4cfg_str("input.kb.cross", ""), "K, Space"));
    CHECK(!strcmp(p4cfg_str("future.path", ""), "C:/cards/a#b;v"));
    CHECK(!strcmp(p4cfg_str("future.marker", ""), "#literal"));

    /* A mod that no longer ships (the PS2-mode Golden overlay, p4pc.golden) is dropped from the saved mod lists; the rest of each list is kept as written. */
    p4cfg_parse_text("[mods]\nenabled = p4pc.qol, p4pc.golden ,p4pc.hardmode\nload_order = p4pc.golden,p4pc.hardmode,p4pc.qol\n");
    CHECK(!strcmp(p4cfg_str("mods.enabled", ""), "p4pc.qol,p4pc.hardmode"));
    CHECK(!strcmp(p4cfg_str("mods.load_order", ""), "p4pc.hardmode,p4pc.qol"));
    p4cfg_parse_text("[mods]\nenabled = p4pc.golden\nload_order=p4pc.golden\n");
    CHECK(!strcmp(p4cfg_get("mods.enabled"), "") && !strcmp(p4cfg_get("mods.load_order"), ""));
    p4cfg_parse_text("[mods]\nenabled = p4pc.golden, p4pc.golden2 , p4pc.goldenx\n");
    CHECK(!strcmp(p4cfg_str("mods.enabled", ""), "p4pc.golden2,p4pc.goldenx")); /* only the exact id */
    p4cfg_parse_text("[mods]\nenabled = p4pc.qol , p4pc.hardmode\n");
    CHECK(!strcmp(p4cfg_str("mods.enabled", ""), "p4pc.qol , p4pc.hardmode")); /* an untouched list is not rewritten */
    p4cfg_parse_text("[video]\nresolution = scale:4\n");
    CHECK(p4cfg_get("mods.enabled") == NULL);

    /* Defaults: no file, no environment: the 640x448 window drawn into directly at scale 1 (what the gates measure). */
    p4cfg_clear();
    p4cfg_parse_text("");
    v = p4cfg_video();
#if !defined(__ANDROID__)
    CHECK(!v->blit && v->scale == 1 && !!v->fullscreen == PHONE_FULLSCREEN && v->width == 640 && v->height == 448);
#endif
    CHECK(v->vsync == 2);
    CHECK(v->aspect == P4CFG_ASPECT_4_3);
    CHECK(v->resolution == P4CFG_RESOLUTION_SCALE);
    {
        P4CfgVideo candidate;
        p4cfg_parse_text("[video]\nresolution = scale:1\n");
        p4cfg_video_preview_resolution("1920x1080", &candidate);
        CHECK(candidate.resolution == P4CFG_RESOLUTION_EXPLICIT && candidate.blit);
        CHECK(candidate.renderWidth == 1920 && candidate.renderHeight == 1080);
        CHECK(!strcmp(p4cfg_str("video.resolution", ""), "scale:1"));
        v = p4cfg_video();
        CHECK(v->resolution == P4CFG_RESOLUTION_SCALE && v->scale == 1);
        p4cfg_video_preview_resolution("native", &candidate);
        CHECK(candidate.resolution == P4CFG_RESOLUTION_NATIVE && candidate.blit);
        CHECK(p4cfg_video() == v && v->resolution == P4CFG_RESOLUTION_SCALE);
        p4_os_setenv("P4PC_RESOLUTION", "scale:4", 1);
        p4cfg_video_preview_resolution("native", &candidate);
        CHECK(candidate.resolution == P4CFG_RESOLUTION_SCALE && candidate.scale == 4);
        p4_os_setenv("P4PC_RESOLUTION", "", 1);
        CHECK(v->scale == 1 && !strcmp(p4cfg_str("video.resolution", ""), "scale:1"));
    }

    p4cfg_clear();
    p4cfg_parse_text("[video]\nresolution = native\npresent = direct\n");
    CHECK(p4cfg_video()->resolution == P4CFG_RESOLUTION_NATIVE && p4cfg_video()->blit);
    {
        static const char *const sizes[] = {"1366x768", "1920x1080", "2560x1440", "3840x2160", "1x1"};
        static const int widths[] = {1366, 1920, 2560, 3840, 1};
        static const int heights[] = {768, 1080, 1440, 2160, 1};
        for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
            char text[128];
            snprintf(text, sizeof text, "[video]\nresolution=%s\n", sizes[i]);
            p4cfg_clear();
            p4cfg_parse_text(text);
            v = p4cfg_video();
            CHECK(v->resolution == P4CFG_RESOLUTION_EXPLICIT && v->blit);
            CHECK(v->renderWidth == widths[i] && v->renderHeight == heights[i]);
        }
    }
    {
        static const char *const invalid[] = {"0x1080", "-1x720", "1920x0", "1920x1080junk",
            "999999999999999999999x720", "16385x720", "nativejunk", "scale:0", "scale:9",
            "scale:2junk", "scale:02", "native#bad", "1920x1080;bad"};
        for (unsigned i = 0; i < sizeof invalid / sizeof invalid[0]; i++) {
            char text[128];
            snprintf(text, sizeof text, "[video]\nresolution=%s\n", invalid[i]);
            p4cfg_clear();
            p4cfg_parse_text(text);
            CHECK(p4cfg_video()->resolution == P4CFG_RESOLUTION_SCALE && p4cfg_video()->scale == 1);
        }
    }
    {
        /* native:N: native storage, at most N times the original */
        static const char *const good[] = {"native:1", "native:2", "native:8 ; keep inline"};
        static const int caps[] = {1, 2, 8};
        static const char *const bad[] = {"native:", "native:0", "native:9", "native:12", "native:2x", "native:2#x", "native:-1", "native:two"};
        for (unsigned i = 0; i < sizeof good / sizeof good[0]; i++) {
            char text[128];
            snprintf(text, sizeof text, "[video]\nresolution=%s\n", good[i]);
            p4cfg_clear();
            p4cfg_parse_text(text);
            v = p4cfg_video();
            CHECK(v->resolution == P4CFG_RESOLUTION_NATIVE && v->nativeCap == caps[i] && v->blit);
        }
        for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
            char text[128];
            snprintf(text, sizeof text, "[video]\nresolution=%s\n", bad[i]);
            p4cfg_clear();
            p4cfg_parse_text(text);
            CHECK(p4cfg_video()->resolution == P4CFG_RESOLUTION_SCALE && p4cfg_video()->scale == 1 && p4cfg_video()->nativeCap == 0);
        }
        p4cfg_clear();
        p4cfg_parse_text("[video]\nresolution = native\n");
        CHECK(p4cfg_video()->resolution == P4CFG_RESOLUTION_NATIVE && p4cfg_video()->nativeCap == 0);
    }
    {
        static const char *const modes[] = {"native ; keep inline", "1920x1080 # keep inline", "scale:2 ; keep inline"};
        static const int kinds[] = {P4CFG_RESOLUTION_NATIVE, P4CFG_RESOLUTION_EXPLICIT, P4CFG_RESOLUTION_SCALE};
        for (unsigned i = 0; i < 3; i++) {
            char text[128];
            p4cfg_clear();
            snprintf(text, sizeof text, "[video]\nresolution=%s\n", modes[i]);
            p4cfg_parse_text(text);
            v = p4cfg_video();
            CHECK(v->resolution == kinds[i] && v->blit);
            if (i == 1) CHECK(v->renderWidth == 1920 && v->renderHeight == 1080);
            if (i == 2) CHECK(v->scale == 2);
        }
    }
    CHECK(v->movieFit == P4CFG_MOVIE_BARS);

    /* Aspect is a camera/layout request, independent of fit. It needs the
     * offscreen target even at the old window size; malformed values stay retail. */
    p4cfg_clear();
    p4cfg_parse_text("[video]\naspect = 16:9\npresent = direct\n");
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_16_9 && p4cfg_video()->blit);
    p4cfg_clear();
    p4cfg_parse_text("[video]\naspect = auto\nfit = integer\n");
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_AUTO && p4cfg_video()->blit);
    CHECK(p4cfg_video()->fit == P4CFG_FIT_INTEGER);
    p4cfg_clear();
    p4cfg_parse_text("[video]\naspect = invalid\n");
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_4_3);
    /* Any N:M is a fixed aspect; 4:3 and 16:9 spelled another way are those modes; unknown or out-of-range values stay 4:3. */
    p4cfg_clear();
    p4cfg_parse_text("[video]\naspect = 21:9\npresent = direct\n");
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_FIXED && p4cfg_video()->blit);
    CHECK(fabsf(p4cfg_video()->aspectRatio - 21.0f / 9.0f) < 1e-5f);
    p4cfg_clear();
    p4cfg_parse_text("[video]\naspect = 16:10\n");
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_FIXED && fabsf(p4cfg_video()->aspectRatio - 1.6f) < 1e-5f);
    p4cfg_clear();
    p4cfg_parse_text("[video]\naspect = 2.39:1\n");
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_FIXED && fabsf(p4cfg_video()->aspectRatio - 2.39f) < 1e-5f);
    p4cfg_clear();
    p4cfg_parse_text("[video]\naspect = 32:18\n");
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_16_9 && p4cfg_video()->aspectRatio == 0.0f);
    p4cfg_clear();
    p4cfg_parse_text("[video]\naspect = 12:9\n");
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_4_3 && p4cfg_video()->aspectRatio == 0.0f);
    {
        static const char *const bad[] = {"21:", ":9", "0:9", "21:0", "-21:9", "21:9x", "21/9", "100:1", "1:100", "21 : 9", "21:9:1", "nan:1", "wide"};
        for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
            char text[64];
            snprintf(text, sizeof text, "[video]\naspect = %s\n", bad[i]);
            p4cfg_clear();
            p4cfg_parse_text(text);
            CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_4_3 && p4cfg_video()->aspectRatio == 0.0f);
        }
    }
    p4_os_setenv("P4PC_ASPECT", "21:9", 1);
    p4cfg_clear();
    p4cfg_parse_text("[video]\naspect = 4:3\n");
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_FIXED && fabsf(p4cfg_video()->aspectRatio - 21.0f / 9.0f) < 1e-5f);
    unsetAll();
    p4_os_setenv("P4PC_ASPECT", "16:9", 1);
    p4cfg_clear();
    p4cfg_parse_text("[video]\naspect = 4:3\n");
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_16_9);
    unsetAll();

    /* Movie policy is independent of camera aspect and defaults to bars.
     * The shorter, retail-letterboxed movie uses the same three choices. */
    p4cfg_clear();
    p4cfg_parse_text("[video]\nmovie_fit = zoom\n");
    CHECK(p4cfg_video()->movieFit == P4CFG_MOVIE_ZOOM);
    CHECK(p4cfg_video()->aspect == P4CFG_ASPECT_4_3);
    {
        const P4CfgVideo *live = p4cfg_video();
        P4CfgVideo candidate;
        p4cfg_video_preview_resolution("native", &candidate);
        CHECK(candidate.movieFit == P4CFG_MOVIE_ZOOM);
        CHECK(p4cfg_video() == live && live->movieFit == P4CFG_MOVIE_ZOOM);
    }
    p4cfg_clear();
    p4cfg_parse_text("[video]\nmovie_fit = stretch\n");
    CHECK(p4cfg_video()->movieFit == P4CFG_MOVIE_STRETCH);
    p4_os_setenv("P4PC_MOVIE_FIT", "bars", 1);
    p4cfg_clear();
    p4cfg_parse_text("[video]\nmovie_fit = stretch\n");
    CHECK(p4cfg_video()->movieFit == P4CFG_MOVIE_BARS);
    p4_os_setenv("P4PC_MOVIE_FIT", "zoom", 1);
    p4cfg_clear();
    CHECK(p4cfg_video()->movieFit == P4CFG_MOVIE_ZOOM);
    p4_os_setenv("P4PC_MOVIE_FIT", "stretch", 1);
    p4cfg_clear();
    CHECK(p4cfg_video()->movieFit == P4CFG_MOVIE_STRETCH);
    unsetAll();
    p4cfg_clear();
    p4cfg_parse_text("[video]\nmovie_fit = invalid\n");
    CHECK(p4cfg_video()->movieFit == P4CFG_MOVIE_BARS);

    /* Event-scene camera: matched (PCSX2 widescreen look) unless the file or P4PC_CUTSCENE_FOV says wide. */
    p4cfg_clear();
    CHECK(p4cfg_video()->cutsceneFov == 1);
    p4cfg_clear();
    p4cfg_parse_text("[video]\ncutscene_fov = wide\n");
    CHECK(p4cfg_video()->cutsceneFov == 0);
    p4_os_setenv("P4PC_CUTSCENE_FOV", "matched", 1);
    p4cfg_clear();
    p4cfg_parse_text("[video]\ncutscene_fov = wide\n");
    CHECK(p4cfg_video()->cutsceneFov == 1);
    unsetAll();
    p4cfg_clear();
    p4cfg_parse_text("[video]\ncutscene_fov = bogus\n");
    CHECK(p4cfg_video()->cutsceneFov == 1);

    /* A request that needs the offscreen picture selects it; direct is overridden with a message. */
    p4cfg_clear();
    p4cfg_parse_text("[video]\nresolution = scale:3\nfit = 4:3\n");
    v = p4cfg_video();
    CHECK(v->blit && v->scale == 3 && v->fit == P4CFG_FIT_4_3);
    p4cfg_clear();
    p4cfg_parse_text("[video]\npresent = direct\nresolution = scale:2\n");
    CHECK(p4cfg_video()->blit && p4cfg_video()->scale == 2);
    p4cfg_clear();
    p4cfg_parse_text("[video]\nwidth = 1280\nheight = 960\nfullscreen = 1\nvsync = off\nresolution = scale:8\n");
    v = p4cfg_video();
    CHECK(v->blit && v->width == 1280 && v->height == 960 && v->fullscreen && v->vsync == 0 && v->scale == 8);
    /* Direct at the plain size ignores the window knobs. */
    p4cfg_clear();
    p4cfg_parse_text("[video]\npresent = blit\nfit = integer\n");
    v = p4cfg_video();
    CHECK(v->blit && v->fit == P4CFG_FIT_INTEGER && v->scale == 1);

    /* Environment: P4PC_PRESENT=blit as the Android runs and the tools always spelled it. */
    p4cfg_clear();
    p4cfg_parse_text("");
    p4_os_setenv("P4PC_PRESENT", "blit", 1);
    p4_os_setenv("P4PC_PRESENT_FIT", "4:3", 1);
    v = p4cfg_video();
    CHECK(v->blit && v->fit == P4CFG_FIT_4_3 && v->scale == 1);
    unsetAll();

    /* The first-run file parses to the player's defaults, and is a blit setup. */
    p4cfg_clear();
    p4cfg_parse_text(p4cfg_template());
    CHECK(p4cfg_int("video.width", 0) == 1280 && p4cfg_int("video.height", 0) == 960);
    CHECK(strcmp(p4cfg_str("input.pad.cross", ""), "south") == 0);
    CHECK(strcmp(p4cfg_str("input.kb.up", ""), "Up, W") == 0);
    v = p4cfg_video();
    CHECK(v->blit && v->fit == P4CFG_FIT_4_3 && v->scale == 1 && !!v->fullscreen == PHONE_FULLSCREEN);
    CHECK(v->aspect == P4CFG_ASPECT_4_3);
    CHECK(v->movieFit == P4CFG_MOVIE_BARS);
    CHECK(!v->dynamic);
    CHECK(v->feedbackNative);
    p4cfg_clear();
    p4cfg_parse_text("[video]\nfeedback = full\n");
    CHECK(!p4cfg_video()->feedbackNative);
    p4cfg_clear();
    p4cfg_parse_text("[video]\nfeedback = native\n");
    CHECK(p4cfg_video()->feedbackNative);
    p4_os_setenv("P4PC_FEEDBACK", "full", 1);
    p4cfg_clear();
    p4cfg_parse_text("[video]\nfeedback = native\n");
    CHECK(!p4cfg_video()->feedbackNative);
    p4_os_setenv("P4PC_FEEDBACK", "", 1);
    p4cfg_clear();
    v = p4cfg_video();

    /* video.dynamic: only with scale:2..8; off by default, off at 1x, native and WxH, and P4PC_DYNRES overrides the file. */
    {
        static const struct { const char *text; int expect; } kDyn[] = {
            {"[video]\nresolution = scale:3\ndynamic = on\n", 1}, {"[video]\nresolution = scale:2\ndynamic = 1\n", 1},
            {"[video]\nresolution = scale:3\ndynamic = off\n", 0}, {"[video]\nresolution = scale:3\n", 0},
            {"[video]\nresolution = scale:3\ndynamic = maybe\n", 0}, {"[video]\nresolution = scale:1\ndynamic = on\n", 0},
            {"[video]\nresolution = native\ndynamic = on\n", 0}, {"[video]\nresolution = 1920x1080\ndynamic = on\n", 0},
            {"[video]\ndynamic = on\n", 0}};
        for (unsigned i = 0; i < sizeof kDyn / sizeof kDyn[0]; i++) {
            p4cfg_clear();
            p4cfg_parse_text(kDyn[i].text);
            CHECK(p4cfg_video()->dynamic == kDyn[i].expect);
        }
        p4_os_setenv("P4PC_DYNRES", "on", 1);
        p4cfg_clear();
        p4cfg_parse_text("[video]\nresolution = scale:4\ndynamic = off\n");
        CHECK(p4cfg_video()->dynamic == 1 && p4cfg_video()->scale == 4);
        p4_os_setenv("P4PC_DYNRES", "", 1);
        unsetAll();
    }

    {
        unsigned w = 1440, h = 1080;
        p4cfg_cap_native(0, 640, &w, &h);
        CHECK(w == 1440 && h == 1080);                                     /* no cap */
        p4cfg_cap_native(2, 640, &w, &h);
        CHECK(w == 1280 && h == 896);                                      /* a 1080p phone: 4:3 fitted 1440x1080 is above 2x */
        w = 1066; h = 800;
        p4cfg_cap_native(2, 640, &w, &h);
        CHECK(w == 1066 && h == 800);                                      /* a 1280x800 handheld: below the cap, native */
        w = 2880; h = 2160;
        p4cfg_cap_native(3, 640, &w, &h);
        CHECK(w == 1920 && h == 1344);                                     /* a 4K screen's 4:3 picture: 3x */
        w = 3840; h = 2160;
        p4cfg_cap_native(3, 853, &w, &h);
        CHECK(w == 2559 && h == 1344);                                     /* 16:9 view: 853 wide at 1x */
        w = 1600; h = 900;
        p4cfg_cap_native(3, 640, &w, &h);
        CHECK(w == 1600 && h == 900);
    }

    /* The default of a run that names no resolution: only a player's run gets one (a test or harness run keeps the original size, the gates' baseline). */
    CHECK(p4cfg_default_resolution(0, 0) == NULL && p4cfg_default_resolution(0, 1) == NULL);
    CHECK(strcmp(p4cfg_default_resolution(1, 0), "native:" P4CFG_DESKTOP_RESOLUTION_CAP_STR) == 0);
    CHECK(strcmp(p4cfg_default_resolution(1, 1), "native:" P4CFG_PHONE_RESOLUTION_CAP_STR) == 0);
    p4cfg_clear();
    p4cfg_parse_text("");
    CHECK(p4cfg_video()->resolution == P4CFG_RESOLUTION_SCALE && p4cfg_video()->scale == 1 && p4cfg_video()->nativeCap == 0); /* the test run above */
    p4_os_setenv("SDL_AUDIODRIVER", "", 1);
    p4_os_setenv("SDL_VIDEODRIVER", "", 1);
    if (p4cfg_player_run()) { /* (an environment with a test switch set cannot make this run a player's: skip rather than fail) */
        const P4CfgVideo *p;
        p4cfg_clear();
        p4cfg_parse_text("");
        p = p4cfg_video();
        CHECK(p->resolution == P4CFG_RESOLUTION_NATIVE && p->blit);
#ifdef __ANDROID__
        CHECK(p->nativeCap == atoi(P4CFG_PHONE_RESOLUTION_CAP_STR));
#else
        CHECK(p->nativeCap == atoi(P4CFG_DESKTOP_RESOLUTION_CAP_STR));
#endif
        p4cfg_clear(); /* an empty entry is none; the first-run file leaves the key out */
        p4cfg_parse_text("[video]\nresolution =\n");
        CHECK(p4cfg_video()->resolution == P4CFG_RESOLUTION_NATIVE);
        p4cfg_clear();
        p4cfg_parse_text(p4cfg_template());
        CHECK(p4cfg_get("video.resolution") == NULL && p4cfg_video()->resolution == P4CFG_RESOLUTION_NATIVE);
        p4cfg_clear(); /* a user's setting always wins, scale:1 included */
        p4cfg_parse_text("[video]\nresolution = scale:1\n");
        CHECK(p4cfg_video()->resolution == P4CFG_RESOLUTION_SCALE && p4cfg_video()->scale == 1);
        p4cfg_clear();
        p4cfg_parse_text("[video]\nresolution = scale:3\n");
        CHECK(p4cfg_video()->resolution == P4CFG_RESOLUTION_SCALE && p4cfg_video()->scale == 3);
        p4_os_setenv("P4PC_RESOLUTION", "scale:1", 1);
        p4cfg_clear();
        p4cfg_parse_text("");
        CHECK(p4cfg_video()->resolution == P4CFG_RESOLUTION_SCALE && p4cfg_video()->scale == 1);
        unsetAll();
    } else {
        fprintf(stderr, "config_test: skipped the player-run defaults (a test switch is set in this environment)\n");
    }
    p4_os_setenv("SDL_AUDIODRIVER", "dummy", 1);

    if (failures == 0) {
        printf("config_test: ok\n");
    }
    return failures != 0;
}
