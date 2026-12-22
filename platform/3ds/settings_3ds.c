#include "p4pc/gmem.h"
#include "p4pc/settings_native.h"
#include "citro3d_p4.h"
#include "touch_ui.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

extern int p4_3ds_take_config_press(void);
extern int p4_3ds_dialogue_smoothing_enabled(void);
extern int p4_3ds_dialogue_smoothing_set(int enabled);
extern int p4_3ds_free_camera_enabled(void);
extern int p4_3ds_free_camera_toggle(void);
extern int32_t cmpConfigCreate(void *parent, int32_t mode);
extern int32_t cmpConfigIsStepDone(void *task);
extern int32_t kwlnTaskIsLinked(void *task);
extern uint8_t kwlnTaskDestroyWithHierarchy(void *task);
extern int32_t nLineSelectSet(int32_t value);
extern void nLineSetActive(int32_t active);
extern unsigned char *resourceFindByName(char *name);
extern unsigned char *sdkSpriteNewNode(uint32_t pack, uint32_t image);
extern void sdkSpriteFreeNode(void *node);
extern int frFontExDrawText(float x, float y, float scale, int color, signed char palette,
                           int id, const char *text, int flags, int unused);
extern uint32_t frFontExCreateText(float x, float y, float depth, int color, signed char palette,
                                  int id, const char *text, int flags, int32_t *width);
extern void frFontExFreeText(int32_t unused, uint32_t font);
extern uint32_t frFontListRelease(uint32_t font);

enum { GRAPHICS_DISPLAY, GRAPHICS_MOVIE };
enum { GRAPHICS = 2, CONTROLS, UI, GAMEPLAY, STEREO };
enum { DIALOGUE_SMOOTHING, FREE_CAMERA, VIOLET_TITLE, PYRITE_UI, TOGGLE_COUNT };

typedef struct {
    int kind, index;
    const char *label, *help, *value;
} Row;

typedef struct {
    const char *title;
    int count;
    Row rows[P4_SETTINGS_NATIVE_VISIBLE];
} Page;

static const Page pages[] = {
    [P4_SETTINGS_NATIVE_ROOT] = {NULL, 6, {
        {P4_SETTINGS_NATIVE_CHOICE, GRAPHICS, "GRAPHICS", "Adjust rendering options.", "OPEN"},
        {P4_SETTINGS_NATIVE_CHOICE, CONTROLS, "CONTROLS", "Adjust camera and controls.", "OPEN"},
        {P4_SETTINGS_NATIVE_CHOICE, UI, "UI", "Adjust dialogue and menus.", "OPEN"},
        {P4_SETTINGS_NATIVE_CHOICE, GAMEPLAY, "GAMEPLAY", "Adjust game options.", "OPEN"},
        {P4_SETTINGS_NATIVE_CHOICE, STEREO, "STEREO 3D", "Adjust 3D depth.\nUses native resolution.", "OPEN"},
        {P4_SETTINGS_NATIVE_CONFIRM, 6},
    }},
    [GRAPHICS] = {"GRAPHICS", 3, {
        {P4_SETTINGS_NATIVE_TOGGLE, DIALOGUE_SMOOTHING, "SMOOTHING", "Smooth dialogue edges\nand portraits."},
        {P4_SETTINGS_NATIVE_VALUE, GRAPHICS_DISPLAY, "DISPLAY MODE"},
        {P4_SETTINGS_NATIVE_VALUE, GRAPHICS_MOVIE, "MOVIE RATIO",
         "16:9 shows full width.\n5:3 crops the sides."},
    }},
    [CONTROLS] = {"CONTROLS", 4, {
        {P4_SETTINGS_NATIVE_RETAIL, 5},
        {P4_SETTINGS_NATIVE_TOGGLE, FREE_CAMERA, "FREE CAMERA", "Rotate the field camera\nin supported areas."},
        {P4_SETTINGS_NATIVE_RETAIL, 0},
        {P4_SETTINGS_NATIVE_INFO, 0, "CONFIG KEY", "Open Config while walking.", "SELECT"},
    }},
    [UI] = {"UI", 4, {
        {P4_SETTINGS_NATIVE_RETAIL, 2},
        {P4_SETTINGS_NATIVE_RETAIL, 3},
        {P4_SETTINGS_NATIVE_TOGGLE, VIOLET_TITLE, "VIOLET TITLE", "Use the violet star menu.\nTurn off for the original."},
        {P4_SETTINGS_NATIVE_TOGGLE, PYRITE_UI, "PYRITE UI", "Use Pyrite HUD and text\nboxes. Off uses PS2 style."},
    }},
    [GAMEPLAY] = {"GAMEPLAY", 2, {
        {P4_SETTINGS_NATIVE_RETAIL, 1},
        {P4_SETTINGS_NATIVE_RETAIL, 4},
    }},
    [STEREO] = {"STEREO 3D", 5, {
        {P4_SETTINGS_NATIVE_VALUE, P4_STEREO_STRENGTH, "STRENGTH", "Adjust depth at full slider."},
        {P4_SETTINGS_NATIVE_VALUE, P4_STEREO_AUTO, "AUTO FOCUS", "Focus on the player\nduring field movement."},
        {P4_SETTINGS_NATIVE_VALUE, P4_STEREO_CONVERGENCE, "CONVERGENCE", "Set the distance that\nappears at screen depth."},
        {P4_SETTINGS_NATIVE_VALUE, P4_STEREO_POPOUT, "POP-OUT", "Limit how far near objects\ncan appear from the screen."},
        {P4_SETTINGS_NATIVE_VALUE, P4_STEREO_HUD, "HUD DEPTH", "Move the HUD in depth.\n50% is at screen level."},
    }},
};

static const struct { int mode; const char *value, *help; } display_modes[] = {
    {P4_DISPLAY_NATIVE, "400x240", "Native resolution.\n3D follows the slider."},
    {P4_DISPLAY_WIDE, "800x240", "Wide 2D mode."},
    {P4_DISPLAY_SSAA, "SSAA", "Render at 800x480.\nDownsample to 400x240."},
};

static int display_index(int mode)
{
    if (mode == P4_DISPLAY_WIDE) return 1;
    return mode == P4_DISPLAY_SSAA ? 2 : 0;
}

typedef struct {
    uint32_t font_key[7];
    int32_t scale;
    char text[64];
} TextFit;

typedef struct {
    P4SettingsNativeState state;
    uint16_t timers[TOGGLE_COUNT];
    int32_t measured_width;
    P4DisplayMode display_mode;
    TextFit label_fit[P4_SETTINGS_NATIVE_VISIBLE], value_fit[P4_SETTINGS_NATIVE_VISIBLE];
    TextFit help_fit[2];
} Config;

static uint32_t storage_address, owner, launch_parent;
static int root_cursor, feedback = -1;

static Config *config(void)
{
    return P4_GPTR(Config, storage_address);
}

int p4_settings_native_field_request(uint32_t task, int allowed)
{
    launch_parent = 0;
    const int pressed = p4_3ds_take_config_press();
    if (!allowed || owner) return 0;
    if (!touch_ui_field_config(task) && !pressed) return 0;
    launch_parent = task;
    return 1;
}

int32_t p4_3ds_field_config_create(void *parent)
{
    if (!launch_parent || P4_H2G(parent) != launch_parent) return 0;
    launch_parent = 0;
    return cmpConfigCreate(parent, 1);
}

int32_t p4_3ds_field_config_close(uint32_t task)
{
    void *child = P4_G2H(task);
    if (kwlnTaskIsLinked(child) == 1) {
        if (!cmpConfigIsStepDone(child)) return 0;
        kwlnTaskDestroyWithHierarchy(child);
    }
    nLineSelectSet(0);
    nLineSetActive(0);
    return 1;
}

static int read_toggle(int index)
{
    if (index == PYRITE_UI) return p4_3ds_pyrite_ui();
    if (index == VIOLET_TITLE) return p4_3ds_violet_title();
    return index == DIALOGUE_SMOOTHING ? p4_3ds_dialogue_smoothing_enabled()
                                      : p4_3ds_free_camera_enabled();
}

static void refresh_rows(Config *menu)
{
    P4SettingsNativeState *state = &menu->state;
    const Page *page = pages + state->view;
    state->count = page->count;
    state->title = page->title != NULL;
    for (int i = 0; i < P4_SETTINGS_NATIVE_VISIBLE; ++i) {
        P4SettingsNativeRow *row = state->rows + i;
        const Row *entry = page->rows + i;
        *row = (P4SettingsNativeRow){.kind = i < page->count ? entry->kind : P4_SETTINGS_NATIVE_EMPTY,
                                    .index = entry->index};
        if (row->kind == P4_SETTINGS_NATIVE_RETAIL || row->kind == P4_SETTINGS_NATIVE_CONFIRM) {
            const uint32_t index = (uint32_t)row->index;
            row->label = P4_G32(0x0064D230u + index * 4);
            row->help = P4_G32(0x0064D380u + index * 4);
            if (row->kind == P4_SETTINGS_NATIVE_RETAIL) {
                row->timer = owner + 0x3Au + index * 2;
                row->boolean = P4_G32(owner + 0x48u + index * 4) != 0;
            }
        } else if (row->kind == P4_SETTINGS_NATIVE_TOGGLE) {
            row->timer = P4_H2G(&menu->timers[row->index]);
            row->boolean = read_toggle(row->index);
        } else if (row->kind == P4_SETTINGS_NATIVE_INFO) {
            row->flags = P4_SETTINGS_NATIVE_ROW_INFO_VALUE;
        }
    }
}

void p4_settings_native_begin(uint32_t work, int mode)
{
    (void)mode;
    if (owner) return;
    if (!storage_address) storage_address = p4_gport_alloc(sizeof(Config), 16);
    if (!storage_address) return;
    owner = work;
    Config *menu = config();
    memset(menu, 0, sizeof *menu);
    menu->state.touchRow = menu->state.jump = -1;
    menu->display_mode = p4_3ds_display_mode();
    unsigned char *pack = resourceFindByName(P4_GPTR(char, 0x005e5830u));
    if (pack) {
        for (unsigned i = 0; i < 2; ++i) {
            unsigned char *node = sdkSpriteNewNode(P4_H2G(pack), 0x28);
            if (node) menu->state.choiceArrows[i] = P4_H2G(node);
        }
    }
    for (int i = 0; i < TOGGLE_COUNT; ++i) menu->timers[i] = 5;
    root_cursor = 0;
    feedback = -1;
    refresh_rows(menu);
}

void p4_settings_native_end(uint32_t work)
{
    if (!owner || work != owner) return;
    for (unsigned i = 0; i < 2; ++i) {
        const uint32_t node = config()->state.choiceArrows[i];
        if (node) sdkSpriteFreeNode(P4_G2H(node));
    }
    if (p4_3ds_display_set(config()->display_mode))
        fprintf(stderr, "[P4PyriteCTR] could not save display mode\n");
    if (p4_3ds_stereo_save())
        fprintf(stderr, "[P4PyriteCTR] could not save stereo settings\n");
    owner = 0;
}

int p4_settings_native_active(void)
{
    return owner != 0;
}

static void draw_touch_page(uint32_t work);

uint32_t p4_settings_native_state(uint32_t work, int refresh)
{
    if (!owner || work != owner) return 0;
    if (refresh) {
        refresh_rows(config());
        draw_touch_page(work);
    }
    return storage_address;
}

void p4_settings_native_view(uint32_t work, int view, int cursor)
{
    if (!owner || work != owner) return;
    Config *menu = config();
    if (view == P4_SETTINGS_NATIVE_BACK) view = P4_SETTINGS_NATIVE_ROOT;
    if (view < 0 || view > STEREO || pages[view].count == 0) return;
    if (menu->state.view == P4_SETTINGS_NATIVE_ROOT) root_cursor = cursor;
    menu->state.view = view;
    menu->state.cursor = view == P4_SETTINGS_NATIVE_ROOT ? root_cursor : 0;
    menu->state.navigation = 0;
    refresh_rows(menu);
}

void p4_settings_native_activate(int slot, int direction)
{
    if (!owner) return;
    Config *menu = config();
    P4SettingsNativeState *state = &menu->state;
    if (slot < 0 || slot >= state->count) return;
    const P4SettingsNativeRow *row = state->rows + slot;
    if (row->kind == P4_SETTINGS_NATIVE_CHOICE) {
        state->nextView = row->index;
        state->navigation = P4_SETTINGS_NATIVE_SWITCH;
        feedback = 1;
    } else if (row->kind == P4_SETTINGS_NATIVE_VALUE) {
        if (state->view == GRAPHICS && row->index == GRAPHICS_MOVIE) {
            feedback = p4_3ds_movie_fill_set(!p4_3ds_movie_fill()) == 0 ? 1 : 8;
        } else if (state->view == GRAPHICS) {
            const int count = sizeof display_modes / sizeof display_modes[0];
            const int next = (display_index(menu->display_mode) + (direction < 0 ? -1 : 1) + count) % count;
            menu->display_mode = display_modes[next].mode;
            feedback = 1;
        } else {
            const int result = p4_3ds_stereo_adjust(row->index, direction);
            feedback = result < 0 ? 8 : result == 0 ? 1 : -1;
        }
    } else if (row->kind == P4_SETTINGS_NATIVE_TOGGLE) {
        const int before = read_toggle(row->index);
        const int after = direction ? direction < 0 : !before;
        if (before == after) return;
        const int result = row->index == PYRITE_UI ? p4_3ds_pyrite_ui_set(after) :
            row->index == VIOLET_TITLE ? p4_3ds_violet_title_set(after) :
            row->index == DIALOGUE_SMOOTHING
            ? p4_3ds_dialogue_smoothing_set(after) : p4_3ds_free_camera_toggle();
        feedback = result == 0 ? 1 : 8;
        if (result == 0) {
            menu->timers[row->index] = 0;
            refresh_rows(menu);
        }
    }
}

int p4_settings_native_feedback(void)
{
    const int sound = feedback;
    feedback = -1;
    return sound;
}

static void draw_text(float x, float y, uint32_t color, const char *text, int palette, int align)
{
    if (text) frFontExDrawText(x, y, 0.0f, (int)color, palette, 1, text, align, 0);
}

static void draw_fitted(float x, float y, uint32_t color, const char *text, int palette,
                        int align, int width, TextFit *fit)
{
    if (!text || !text[0]) return;
    /* Use the same slot-1 font scale and cache inputs as desktop native Config. */
    const uint32_t key[] = {P4_G32(0x007645a0u), P4_G32(0x007645a8u), P4_G8(0x00763809u),
        P4_G32(0x0088166cu), P4_G32(0x00881654u), P4_G32(0x00881660u), P4_G32(0x00881658u)};
    const int32_t original = (int32_t)key[0];
    uint32_t font = 0;
    if (strcmp(fit->text, text) || memcmp(fit->font_key, key, sizeof key)) {
        int32_t *measured = &config()->measured_width;
        font = frFontExCreateText(x, y, 0.0f, (int)color, palette, 1, text, align, measured);
        if (!font) return;
        fit->scale = original;
        if (*measured > width) {
            frFontListRelease(font);
            font = 0;
            const int32_t base = original > 0 ? original : 128;
            const int32_t scaled = (int32_t)((int64_t)base * width / *measured);
            fit->scale = scaled > 0 ? scaled : 1;
        }
        snprintf(fit->text, sizeof fit->text, "%s", text);
        memcpy(fit->font_key, key, sizeof key);
    }
    if (!font) {
        P4_G32(0x007645a0u) = (uint32_t)fit->scale;
        font = frFontExCreateText(x, y, 0.0f, (int)color, palette, 1, text, align, NULL);
        P4_G32(0x007645a0u) = (uint32_t)original;
    }
    if (font) frFontExFreeText(0, font);
}

void p4_settings_native_draw_title(float x, float y, uint32_t color)
{
    draw_text(x, y, color, pages[config()->state.view].title, 8, 1);
}

void p4_settings_native_draw_label(float x, float y, uint32_t color, int row)
{
    Config *menu = config();
    const P4SettingsNativeRow *entry = &menu->state.rows[row];
    const char *label = entry->kind == P4_SETTINGS_NATIVE_RETAIL || entry->kind == P4_SETTINGS_NATIVE_CONFIRM
        ? P4_GPTR(char, entry->label) : pages[menu->state.view].rows[row].label;
    draw_fitted(x - 8.0f, y, color, label, 8, 2, 192, &menu->label_fit[row]);
}

static const char *row_value(int row, char percent[8])
{
    const Config *menu = config();
    const int view = menu->state.view;
    const Row *entry = &pages[view].rows[row];
    const char *value = entry->value;
    if (entry->kind == P4_SETTINGS_NATIVE_VALUE) {
        if (view == GRAPHICS && entry->index == GRAPHICS_MOVIE) {
            value = p4_3ds_movie_fill() ? "5:3" : "16:9";
        } else if (view == GRAPHICS) {
            value = display_modes[display_index(menu->display_mode)].value;
        } else {
            const int setting = p4_3ds_stereo_option(entry->index);
            if (entry->index == P4_STEREO_AUTO) value = setting ? "ON" : "OFF";
            else {
                snprintf(percent, 8, "%u%%", (unsigned)setting);
                value = percent;
            }
        }
    }
    return value;
}

void p4_settings_native_draw_value(float x, float y, uint32_t color, int row)
{
    char percent[8];
    draw_fitted(x, y, color, row_value(row, percent), 8, 8, 96, &config()->value_fit[row]);
}

void p4_settings_native_draw_help(float x, float y, uint32_t color, int row)
{
    const Config *menu = config();
    const int view = menu->state.view;
    const Row *entry = &pages[view].rows[row];
    const char *help = entry->help;
    if (view == GRAPHICS && entry->kind == P4_SETTINGS_NATIVE_VALUE && entry->index == GRAPHICS_DISPLAY) {
        if (menu->display_mode != p4_3ds_display_mode())
            help = "Applies when Config closes.";
        else
            help = menu->display_mode == citro3d_p4_display_actual()
                ? display_modes[display_index(menu->display_mode)].help : "Display mode unavailable.";

    }
    if (!help) return;
    const char *split = strchr(help, '\n');
    if (!split) {
        draw_fitted(x, y, color, help, 6, 2, 360, &config()->help_fit[0]);
        return;
    }
    /* The retail help font right-aligns a single line at a time. */
    char first[64];
    const size_t width = split - help;
    if (width >= sizeof first) return;
    memcpy(first, help, width);
    first[width] = '\0';
    draw_fitted(x, y - 9.0f, color, first, 6, 2, 360, &config()->help_fit[0]);
    draw_fitted(x, y + 9.0f, color, split + 1, 6, 2, 360, &config()->help_fit[1]);
}

/* Snapshot on the game's draw pass, after it applies inputs. This keeps the
 * two LCDs in sync even when a page animates and skips the input phase. */
static void draw_touch_page(uint32_t work)
{
    Config *menu = config();
    P4SettingsNativeState *state = &menu->state;
    const Page *page = pages + state->view;
    TouchPanel panel = {.owner=work, .mode=TOUCH_CONFIG, .page=state->view,
                        .selected=(int)P4_G32(work + 0x30), .count=state->count};
    snprintf(panel.title, sizeof panel.title, "%s", page->title ? page->title : "Config");
    for (int i = 0; i < state->count; ++i) {
        const P4SettingsNativeRow *row = &state->rows[i];
        TouchRow *out = &panel.rows[i];
        const char *label = row->label ? P4_GPTR(char, row->label) : page->rows[i].label;
        snprintf(out->label, sizeof out->label, "%s", label ? label : "");
        if (row->kind == P4_SETTINGS_NATIVE_RETAIL || row->kind == P4_SETTINGS_NATIVE_TOGGLE) {
            out->kind = TOUCH_SWITCH;
            int on = row->kind == P4_SETTINGS_NATIVE_RETAIL
                ? P4_G32(work + 0x48 + row->index * 4) != 0 : read_toggle(row->index);
            if (row->kind == P4_SETTINGS_NATIVE_RETAIL && row->index == 2 && !P4_G32(work + 0x4C))
                out->kind = TOUCH_INFO;
            strcpy(out->value, on ? "ON" : "OFF");
        } else if (row->kind == P4_SETTINGS_NATIVE_VALUE || row->kind == P4_SETTINGS_NATIVE_INFO) {
            char percent[8];
            out->kind = row->kind == P4_SETTINGS_NATIVE_INFO ? TOUCH_INFO : TOUCH_VALUE;
            snprintf(out->value, sizeof out->value, "%s", row_value(i, percent));
        } else if (row->kind == P4_SETTINGS_NATIVE_CONFIRM) out->kind = TOUCH_DONE;
    }
    touch_ui_panel(&panel);
}

/* Only the interactive phase consumes releases, using the game's own
 * option setters, dependencies, sounds and save path. */
void p4_3ds_config_touch(uint32_t work)
{
    if (!owner || owner != work) return;
    P4SettingsNativeState *state = &config()->state;
    /* A button press after a touchscreen choice must toggle normally. */
    state->direction = 0;
    if (state->navigation) return;
    int direction = 0, activate = 0;
    int row = touch_ui_config_hit(work, state->view, &direction, &activate);
    if (row == TOUCH_BACK) state->back = 1;
    if (row < 0 || row >= state->count) return;
    state->touchRow = row;
    state->direction = direction;
    state->activate = activate;
}
