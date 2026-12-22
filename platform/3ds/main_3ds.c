/* Nintendo 3DS entry point for P4PyriteCTR. */
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "citro3d_p4.h"
#include "disc_3ds.h"
#include "touch_ui.h"
#include "vfs.h"
#include "p4pc/guest.h"
#include "p4pc/image.h"
#include "p4pc/os.h"
#include "p4pc/settings_native.h"

extern void p4_3ds_audio_stop(void);
extern void p4gl_context_close(void);
extern int p4pc_main(int argc, char **argv);

/* Keep scene textures and meshes resident in GPU-visible RAM. The remaining
 * application RAM backs the 64 MiB guest block, decoder and other host allocations. */
u32 __ctru_linear_heap_size = 28 * 1024 * 1024;

static char free_camera_path[96];
static int free_camera;
static char dialogue_smoothing_path[96];
static int dialogue_smoothing = 1;
static char stereo_path[96];
static const struct { int low, high, step; } stereo_range[P4_STEREO_COUNT] = {
    [P4_STEREO_STRENGTH] = {25, 200, 25},
    [P4_STEREO_AUTO] = {0, 1, 1},
    [P4_STEREO_CONVERGENCE] = {25, 200, 25},
    [P4_STEREO_POPOUT] = {0, 200, 25},
    [P4_STEREO_HUD] = {0, 100, 10},
};
static int stereo_options[P4_STEREO_COUNT] = {100, 1, 100, 100, 50};
static int stereo_dirty;
static char display_mode_path[96];
static char movie_aspect_path[96];
static int movie_fill;
#if defined(P4_3DS_SSAA) && P4_3DS_SSAA
static P4DisplayMode display_mode = P4_DISPLAY_SSAA;
#else
static P4DisplayMode display_mode = P4_DISPLAY_NATIVE;
#endif
static char error_log_buffer[64 * 1024];
static char output_log_buffer[64 * 1024];

void p4_3ds_trace_station_event(int stage)
{
    static int previous = -1;
    if (stage < 8 || stage > 14 || previous == stage) return;
    previous = stage;
    fprintf(stderr, "[P4PyriteCTR] station event stage %d\n", stage);
    fflush(stderr);
}

void p4_3ds_scene_load_checkpoint(int phase, int field, int room)
{
    static const char *const stages[] = {"opening", "queued", "ready"};
    if (phase < 0 || phase >= (int)(sizeof stages / sizeof *stages)) return;
    /* Record the opening before releasing the previous room's GPU data. */
    fprintf(stderr, "[P4PyriteCTR] scene %s (field %d room %d)\n",
            stages[phase], field, room);
    fflush(stderr);
    fflush(stdout);
    if (phase == 0) {
        citro3d_p4_field_ready(0);
        citro3d_p4_set_field(field, room);
    } else if (phase == 2) {
        citro3d_p4_field_ready(1);
    }
}

int p4_3ds_free_camera_enabled(void)
{
    return free_camera;
}

static int write_config(const char *path, const char *text)
{
    char temp[112];
    if (snprintf(temp, sizeof temp, "%s.tmp", path) >= (int)sizeof temp) return -1;
    FILE *file = fopen(temp, "wb");
    if (!file) return -1;
    const int written = fputs(text, file);
    if (fclose(file) != 0 || written == EOF || p4_os_replace_file(temp, path)) {
        remove(temp);
        return -1;
    }
    return 0;
}

static int write_setting(const char *path, unsigned value)
{
    const char text[] = {(char)('0' + value), '\0'};
    return write_config(path, text);
}

int p4_3ds_free_camera_toggle(void)
{
    const int enabled = !free_camera;
    if (write_setting(free_camera_path, enabled)) return -1;
    free_camera = enabled;
    return 0;
}

int p4_3ds_dialogue_smoothing_enabled(void)
{
    return dialogue_smoothing;
}

int p4_3ds_dialogue_smoothing_set(int enabled)
{
    if (dialogue_smoothing == enabled) return 0;
    if (write_setting(dialogue_smoothing_path, enabled)) return -1;
    dialogue_smoothing = enabled;
    extern void p4_3ds_refresh_portraits(void);
    p4_3ds_refresh_portraits();
    return 0;
}

int p4_3ds_movie_fill(void)
{
    return movie_fill;
}

int p4_3ds_movie_fill_set(int fill)
{
    if (write_setting(movie_aspect_path, !!fill)) return -1;
    movie_fill = !!fill;
    return 0;
}

int p4_3ds_display_mode(void)
{
    return display_mode;
}

int p4_3ds_display_set(P4DisplayMode mode)
{
    if (mode != P4_DISPLAY_NATIVE && mode != P4_DISPLAY_WIDE && mode != P4_DISPLAY_SSAA) return -1;
    if (mode == display_mode) return 0;
    if (write_setting(display_mode_path, mode)) return -1;
    display_mode = mode;
    return 0;
}

int p4_3ds_stereo_option(P4StereoOption option)
{
    return stereo_options[option];
}

int p4_3ds_stereo_adjust(P4StereoOption option, int direction)
{
    const int old = stereo_options[option];
    const int step = direction < 0 ? -stereo_range[option].step : stereo_range[option].step;
    const int value = option == P4_STEREO_AUTO ? !old : old + step;
    if (value < stereo_range[option].low || value > stereo_range[option].high) return 1;
    stereo_options[option] = value;
    stereo_dirty = 1;
    return 0;
}

int p4_3ds_stereo_save(void)
{
    if (!stereo_dirty) return 0;
    char text[48];
    snprintf(text, sizeof text, "%d %d %d %d %d\n", stereo_options[0], stereo_options[1],
             stereo_options[2], stereo_options[3], stereo_options[4]);
    if (write_config(stereo_path, text)) return -1;
    stereo_dirty = 0;
    return 0;
}

static char pyrite_ui_path[96];
static int pyrite_ui = 1;

int p4_3ds_pyrite_ui(void)
{
    return pyrite_ui;
}

int p4_3ds_pyrite_ui_set(int enabled)
{
    if (write_setting(pyrite_ui_path, enabled)) return -1;
    pyrite_ui = enabled;
    return 0;
}

static char violet_title_path[96];
static int violet_title;

int p4_3ds_violet_title(void)
{
    return violet_title;
}

int p4_3ds_violet_title_set(int enabled)
{
    if (write_setting(violet_title_path, enabled)) return -1;
    violet_title = enabled;
    return 0;
}

enum { TITLE_TEXTURE_WIDTH = 256, TITLE_TEXTURE_HEIGHT = 128, TITLE_PALETTE_BYTES = 1024 };

typedef struct {
    unsigned atlas, left, top, right, bottom;
} BottomTitleSprite;

static u8 title_atlases[2][TITLE_PALETTE_BYTES + TITLE_TEXTURE_WIDTH * TITLE_TEXTURE_HEIGHT];
static BottomTitleSprite title_sprites[5];
static int title_selection = -1;
static int title_cursor;
static int title_white;
static int title_prompt;
static int title_seen;
static int visible_title_buttons;
static int visible_title_prompt;

int p4_3ds_title_touch(int prompt)
{
    extern int p4_3ds_touch_point(unsigned *x, unsigned *y);
    extern void p4_3ds_touch_consume(void);
    unsigned x, y;

    if (!(prompt ? visible_title_prompt : visible_title_buttons) ||
        !p4_3ds_touch_point(&x, &y))
        return -1;

    if (violet_title) {
        const int hit = touch_ui_title_hit(prompt, x, y);
        if (hit >= 0) p4_3ds_touch_consume();
        return hit;
    }
    for (unsigned row = 0; row < (prompt ? 1u : 3u); ++row) {
        const BottomTitleSprite *sprite = &title_sprites[prompt ? 4 : row];
        const unsigned width = sprite->right - sprite->left;
        const unsigned height = sprite->bottom - sprite->top;
        const unsigned left = (320 - width) / 2;
        const unsigned top = (prompt ? 120 : 65 + row * 55) - height / 2;
        if (x >= left && x < left + width && y >= top && y < top + height) {
            p4_3ds_touch_consume();
            return row;
        }
    }
    return -1;
}

static u32 read_le32(const u8 *bytes)
{
    return (u32)bytes[0] | ((u32)bytes[1] << 8) | ((u32)bytes[2] << 16) | ((u32)bytes[3] << 24);
}

static int title_read(int fd, u32 offset, void *data, unsigned size)
{
    return vfs_seek(fd, offset, SEEK_SET) == offset && vfs_read(fd, data, size) == (int)size;
}

static const u8 *title_texel(unsigned atlas, unsigned x, unsigned y)
{
    const u8 *texture = title_atlases[atlas];
    const unsigned index = texture[TITLE_PALETTE_BYTES + y * TITLE_TEXTURE_WIDTH + x];
    const unsigned clut = (index & 0xE7u) | ((index & 8u) << 1) | ((index & 16u) >> 1);
    return texture + 4u * clut;
}

static int title_load_sprites(int fd)
{
    enum { MEMBER_BASE = 256, SPR_TABLE = 0x24, RASTER_COUNT = 8 };
    u8 pack[MEMBER_BASE], header[SPR_TABLE + (RASTER_COUNT + 8) * 8];
    if (!title_read(fd, 0, pack, sizeof pack) || memcmp(pack, "p4_tittle01.spr", 16) != 0 ||
        !title_read(fd, MEMBER_BASE, header, sizeof header) ||
        memcmp(header + 8, "SPR0", 4) != 0 || header[0x14] != RASTER_COUNT || header[0x16] < 8)
        return 0;
    const u32 size = read_le32(pack + 252);
    for (unsigned atlas = 0; atlas < 2; ++atlas) {
        const u32 offset = read_le32(header + SPR_TABLE + atlas * 16);
        u8 tmx[64];
        if (offset > size || size - offset < sizeof tmx + sizeof title_atlases[atlas] ||
            !title_read(fd, MEMBER_BASE + offset, tmx, sizeof tmx) ||
            memcmp(tmx + 8, "TMX0", 4) != 0 || tmx[0x10] != 1 || tmx[0x16] != 0x13 ||
            read_le32(tmx + 0x12) != (TITLE_TEXTURE_HEIGHT << 16 | TITLE_TEXTURE_WIDTH) ||
            !title_read(fd, MEMBER_BASE + offset + sizeof tmx, title_atlases[atlas], sizeof title_atlases[atlas]))
            return 0;
    }
    for (unsigned i = 0; i < 5; ++i) {
        const u32 offset = read_le32(header + SPR_TABLE + (RASTER_COUNT + i + 3) * 8);
        u8 sprite[0x64];
        if (offset > size || size - offset < sizeof sprite ||
            !title_read(fd, MEMBER_BASE + offset, sprite, sizeof sprite))
            return 0;
        const unsigned atlas = i == 4 ? 1 : 0;
        const unsigned left = read_le32(sprite + 0x54), top = read_le32(sprite + 0x58);
        const unsigned right = read_le32(sprite + 0x5C), bottom = read_le32(sprite + 0x60);
        if (read_le32(sprite + 0x14) != atlas * 2 || left >= right || top >= bottom ||
            right > TITLE_TEXTURE_WIDTH || bottom > TITLE_TEXTURE_HEIGHT)
            return 0;
        BottomTitleSprite bounds = {atlas, right, bottom, left, top};
        for (unsigned y = top; y < bottom; ++y) {
            for (unsigned x = left; x < right; ++x) {
                if (!title_texel(atlas, x, y)[3]) continue;
                if (x < bounds.left) bounds.left = x;
                if (y < bounds.top) bounds.top = y;
                if (x >= bounds.right) bounds.right = x + 1;
                if (y >= bounds.bottom) bounds.bottom = y + 1;
            }
        }
        if (bounds.left >= bounds.right || bounds.top >= bounds.bottom) return 0;
        title_sprites[i] = bounds;
    }
    return 1;
}

int p4_3ds_bottom_title(int selection, int white, int prompt, int cursor)
{
    static int loaded;
    title_seen = 1;
    if (!violet_title && (selection >= 0 || prompt > 0) && loaded == 0) {
        const int fd = vfs_open("title/title.bin", 0);
        loaded = -1;
        if (fd >= 0) {
            loaded = title_load_sprites(fd) ? 1 : -1;
            vfs_close(fd);
        }
        if (loaded < 0) fprintf(stderr, "[P4PyriteCTR] title sprites unavailable for bottom screen\n");
    }
    const int ready = violet_title || loaded == 1;
    title_selection = ready ? selection : -1;
    title_cursor = cursor < 0 ? 0 : cursor > 110 ? 110 : cursor;
    title_white = white;
    title_prompt = ready ? prompt : 0;
    return ready;
}

static void bottom_title_sprite(u8 *bottom, unsigned pitch, unsigned columns, unsigned center,
                                unsigned id, unsigned opacity)
{
    const BottomTitleSprite *sprite = &title_sprites[id];
    const unsigned x0 = (columns - (sprite->right - sprite->left)) / 2;
    const unsigned y0 = center - (sprite->bottom - sprite->top) / 2;
    for (unsigned y = sprite->top; y < sprite->bottom; ++y) {
        for (unsigned x = sprite->left; x < sprite->right; ++x) {
            const u8 *rgba = title_texel(sprite->atlas, x, y);
            const unsigned alpha = (rgba[3] < 128 ? rgba[3] * 2u : 255u) * opacity / 255u;
            if (!alpha) continue;
            const unsigned dx = x0 + x - sprite->left, dy = y0 + y - sprite->top;
            u8 *pixel = bottom + 3u * (dx * pitch + pitch - 1u - dy);
            for (unsigned channel = 0; channel < 3; ++channel)
                pixel[channel] = (u8)((rgba[2 - channel] * alpha + pixel[channel] * (255u - alpha) + 127u) / 255u);
        }
    }
}

u32 p4_3ds_bottom_game_color(void)
{
    /* cmpMainTaskCreate publishes this work pointer, and its destroy callback clears it. */
    const int menu = title_seen || p4_settings_native_active() || !p4pc_image_loaded() ||
                     (p4_guest_base && read_le32(P4_G2H(0x007642DCu)) != 0);
    return menu ? 0xFFEB41 : 0x423C2B;
}

void p4_3ds_bottom_set_movie(int active, int rendered)
{
    static int last_active = -1, last_selection = -1, last_white, last_prompt, last_cursor, last_pulse;
    static u32 last_fill;
    static int last_gradient;
    const int selection = active ? -1 : title_selection;
    const int white = active ? 0 : title_white;
    const int prompt = active ? 0 : title_prompt;
    const int cursor = selection < 0 ? 0 : title_cursor;
    static int title_age, phase;
    if (!violet_title || selection < 0 || rendered) title_age = phase = 0;
    else {
        if (title_age < 10) ++title_age;
        phase = (phase+1)%30;
    }
    const int reveal = title_age*255/10;
    const int pulse = (phase<15 ? phase : 30-phase)/4;
    const u32 fill = active ? 0 : title_seen && violet_title ?
        touch_ui_title_color(reveal) : p4_3ds_bottom_game_color();
    visible_title_buttons = !rendered && selection >= 0 && selection < 3;
    visible_title_prompt = !rendered && !visible_title_buttons && prompt * (255 - white) / 255 > 0;
    const int page_changed = touch_ui_commit(active || rendered || visible_title_buttons || visible_title_prompt);
    const int gradient = !active && !title_seen && !white && pyrite_ui &&
                         fill == 0x423C2B && !touch_ui_full_frame();
    /* Each title draw renews its content for the current frame. */
    title_seen = title_white = title_prompt = 0;
    title_selection = -1;
    if (rendered) {
        last_active = -1;
        return;
    }
    if (!page_changed && active == last_active && selection == last_selection && white == last_white &&
        prompt == last_prompt && fill == last_fill && gradient == last_gradient &&
        last_cursor == cursor && last_pulse == pulse)
        return;

    citro3d_p4_wait_bottom_transfer();
    u16 width, height;
    u8 *bottom = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, &width, &height);
    const size_t pixels = (size_t)width * height;
    const unsigned b = fill & 255u, g = (fill >> 8) & 255u, r = fill >> 16;
    const unsigned blue = b + (255 - b) * white / 255;
    const unsigned green = g + (255 - g) * white / 255;
    const unsigned red = r + (255 - r) * white / 255;
    const int draw_gradient = gradient && width == 240 && height == 320;
    if (draw_gradient) touch_ui_dialogue_gradient(bottom);
    const size_t clear_pixels = (touch_ui_full_frame() || draw_gradient) ? 0 : pixels;
    for (size_t pixel = 0; pixel < clear_pixels; ++pixel) {
        bottom[3 * pixel] = blue;
        bottom[3 * pixel + 1] = green;
        bottom[3 * pixel + 2] = red;
    }
    if (width == 240 && height == 320) {
        if (violet_title && (visible_title_buttons || visible_title_prompt)) {
            touch_ui_title_render(bottom,selection,cursor,prompt,white,reveal,pulse);
        } else if (visible_title_buttons) {
            bottom_title_sprite(bottom, width, height, width / 2 - 55 + cursor, 3, 255);
            for (unsigned row = 0; row < 3; ++row)
                bottom_title_sprite(bottom, width, height, width / 2 - 55 + row * 55, row, 255);
        } else if (visible_title_prompt) {
            bottom_title_sprite(bottom, width, height, width / 2, 4, prompt * (255 - white) / 255);
        } else {
            touch_ui_render(bottom);
        }
    }
    last_cursor = cursor;
    last_pulse = pulse;
    GSPGPU_FlushDataCache(bottom, pixels * 3);
    gfxScreenSwapBuffers(GFX_BOTTOM, false);
    last_active = active;
    last_selection = selection;
    last_white = white;
    last_prompt = prompt;
    last_fill = fill;
    last_gradient = gradient;
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    /* Enable New 3DS 804 MHz CPU clock and 2 MB L2 cache. */
    osSetSpeedupEnable(true);

    gfxInitDefault();
    bool new_model = false;
    APT_CheckNew3DS(&new_model);
    if (!new_model) {
        consoleInit(GFX_BOTTOM, NULL);
        printf("P4PyriteCTR requires a New 3DS.\nPress START to exit.\n");
        while (aptMainLoop()) { hidScanInput(); if (hidKeysDown() & KEY_START) break; gspWaitForVBlank(); }
        gfxExit(); return 1;
    }
    irrstInit();
    atexit(p4_3ds_audio_stop);
    atexit(p4_3ds_disc_close);

    gfxSetDoubleBuffering(GFX_BOTTOM, true);
    p4_3ds_bottom_set_movie(0, 0);

    const char *app_dir = "sdmc:/3ds/P4PyriteCTR";
    struct stat elf_stat;
    if (stat("sdmc:/3ds/P4PyriteCTR/SLUS_217.82", &elf_stat) != 0 &&
        stat("sdmc:/3ds/P4BrassCTR/SLUS_217.82", &elf_stat) == 0) {
        app_dir = "sdmc:/3ds/P4BrassCTR";
    }
    mkdir("sdmc:/3ds", 0777);
    mkdir(app_dir, 0777);
    char path[96];
    snprintf(free_camera_path, sizeof free_camera_path, "%s/free-camera.cfg", app_dir);
    FILE *camera_config = fopen(free_camera_path, "rb");
    if (camera_config) {
        free_camera = fgetc(camera_config) == '1';
        fclose(camera_config);
    }
    snprintf(pyrite_ui_path, sizeof pyrite_ui_path, "%s/pyrite-ui.cfg", app_dir);
    FILE *ui_config = fopen(pyrite_ui_path, "rb");
    if (ui_config) {
        pyrite_ui = fgetc(ui_config) != '0';
        fclose(ui_config);
    }
    snprintf(violet_title_path, sizeof violet_title_path, "%s/violet-title.cfg", app_dir);
    FILE *title_config = fopen(violet_title_path, "rb");
    if (title_config) {
        violet_title = fgetc(title_config) == '1';
        fclose(title_config);
    }
    snprintf(dialogue_smoothing_path, sizeof dialogue_smoothing_path, "%s/dialogue-smoothing.cfg", app_dir);
    FILE *smoothing_config = fopen(dialogue_smoothing_path, "rb");
    if (smoothing_config) {
        dialogue_smoothing = fgetc(smoothing_config) != '0';
        fclose(smoothing_config);
    }
    snprintf(movie_aspect_path, sizeof movie_aspect_path, "%s/movie-aspect.cfg", app_dir);
    FILE *movie_config = fopen(movie_aspect_path, "rb");
    if (movie_config) {
        movie_fill = fgetc(movie_config) == '1';
        fclose(movie_config);
    }
    snprintf(display_mode_path, sizeof display_mode_path, "%s/display-mode.cfg", app_dir);
    FILE *display_config = fopen(display_mode_path, "rb");
    if (display_config) {
        const int mode = fgetc(display_config) - '0';
        if (mode == P4_DISPLAY_NATIVE || mode == P4_DISPLAY_WIDE || mode == P4_DISPLAY_SSAA)
            display_mode = (P4DisplayMode)mode;
        else if (mode == 2 || mode == 4) display_mode = P4_DISPLAY_NATIVE;
        fclose(display_config);
    }

    snprintf(stereo_path, sizeof stereo_path, "%s/stereo.cfg", app_dir);
    FILE *stereo_config = fopen(stereo_path, "rb");
    if (stereo_config) {
        char text[48];
        int values[P4_STEREO_COUNT];
        if (fgets(text, sizeof text, stereo_config) &&
            sscanf(text, "%d %d %d %d %d", &values[0], &values[1], &values[2], &values[3], &values[4])
            == P4_STEREO_COUNT) {
            for (int i = 0; i < P4_STEREO_COUNT; ++i) {
                if (values[i] >= stereo_range[i].low && values[i] <= stereo_range[i].high)
                    stereo_options[i] = values[i];
            }
        }
        fclose(stereo_config);
    }

    /* Batch SD writes so diagnostics don't stall every frame that logs. */
    snprintf(path, sizeof path, "%s/p4pyrite.log", app_dir);
    FILE *logf = freopen(path, "w", stderr);
    if (logf) {
        setvbuf(stderr, error_log_buffer, _IOFBF, sizeof error_log_buffer);
    }
    snprintf(path, sizeof path, "%s/p4pyrite_out.log", app_dir);
    FILE *outf = freopen(path, "w", stdout);
    if (outf) {
        setvbuf(stdout, output_log_buffer, _IOFBF, sizeof output_log_buffer);
    }

    printf("P4PyriteCTR - Persona 4 New 3DS Port\n");
    fprintf(stderr, "[P4PyriteCTR] boot start (build %s %s, New 3DS 804MHz + L2, heap=%u MiB linear=%u MiB)\n",
            __DATE__, __TIME__,
            (unsigned)(envGetHeapSize() >> 20), (unsigned)(envGetLinearHeapSize() >> 20));
    fprintf(stderr, "[P4PyriteCTR] settings display=%d pyrite_ui=%d violet=%d smooth=%d freecam=%d movie_fill=%d stereo=%d/%d/%d/%d/%d\n",
            display_mode, pyrite_ui, violet_title, dialogue_smoothing, free_camera, movie_fill,
            stereo_options[0], stereo_options[1], stereo_options[2], stereo_options[3], stereo_options[4]);
    hidScanInput();
    const u32 launch_keys = hidKeysHeld();
    if (launch_keys & KEY_L) {
        setenv("P4PC_3DS_INDEXED_CLIP", "0", 1);
        setenv("P4PC_3DS_FAST_CLIP", "0", 1);
        setenv("P4PC_3DS_STATIC_MESH", "0", 1);
        setenv("P4PC_3DS_FRAME_BANDWIDTH", "0", 1);
        setenv("P4PC_3DS_VRAM_TEXTURES", "0", 1);
    } else if (launch_keys & KEY_R) {
        setenv("P4PC_3DS_INDEXED_CLIP", "1", 1);
        fprintf(stderr, "[P4PyriteCTR] R held at launch: testing indexed draws in loaded fields\n");
    }

    snprintf(path, sizeof path, "%s/save", app_dir);
    mkdir(path, 0777);
    setenv("P4PC_SAVE_DIR", path, 0);
    snprintf(path, sizeof path, "%s/SLUS-21782.iso", app_dir);
    setenv("P4PC_ISO", path, 0);
    snprintf(path, sizeof path, "%s/override", app_dir);
    setenv("P4PC_LEGACY_OVERRIDE_DIR", path, 0);
    snprintf(path, sizeof path, "%s/mods", app_dir);
    setenv("P4PC_OVERRIDE_DIR", path, 0);
    setenv("P4PC_HEADLESS", "0", 0);
    /* Unknown retail calls must remain visible failures during bring-up. */
    setenv("P4PC_TRAP_CONTINUE", "0", 1);
    /* Heap checking remains opt-in; the dedicated diagnostic build enables it. */

    char elf_path[96];
    snprintf(elf_path, sizeof elf_path, "%s/SLUS_217.82", app_dir);
    printf("ELF: %s\nISO: %s\n", elf_path, getenv("P4PC_ISO"));
    fprintf(stderr, "[P4PyriteCTR] ELF=%s ISO=%s\n", elf_path, getenv("P4PC_ISO"));
    fflush(stderr);

    char *game_argv[] = { "P4PyriteCTR", elf_path, NULL };
    int rc;
    if (stat(elf_path, &elf_stat) != 0) {
        fprintf(stderr, "[P4PyriteCTR] Missing %s; run prepare_sd.py on your USA ISO\n", elf_path);
        rc = 1;
    } else {
        rc = p4pc_main(2, game_argv);
    }
    p4_3ds_audio_stop();
    p4gl_context_close();
    p4_3ds_bottom_set_movie(0, 0);

    fprintf(stderr, "[P4PyriteCTR] p4pc_main exited with %d\n", rc);
    fflush(stderr);
    fflush(stdout);
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gspWaitForVBlank();
    }

    irrstExit();
    gfxExit();
    return rc;
}
