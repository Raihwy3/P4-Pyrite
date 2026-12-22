/* Nintendo 3DS (libctru) input backend replacing src/platform/pad/pad_sdl.c. */
#include <3ds.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pad_sdl.h"
#include "touch_ui.h"

void (*p4pc_pad_read_hook)(uint64_t now, uint64_t pump_ns, int pumped);

static uint16_t s_inject_bits;
static unsigned s_inject_frames;

int p4pc_pad_sdl_init(void)
{
    return 0;
}

struct SDL_Window *p4pc_pad_sdl_window(void)
{
    return NULL;
}

int p4pc_pad_sdl_take_device_reset(void) { return 0; }
int p4pc_pad_sdl_take_foreground(void) { return 0; }

void p4pc_pad_settings_fence(void) {}
void p4pc_pad_reload_bindings(void) {}
void p4_settings_pump(void) {}

void p4pc_pad_autopress_set_clock(uint32_t (*frames)(void)) { (void)frames; }
void p4pc_pad_autopress_set_origin(unsigned flipAtT, double T) { (void)flipAtT; (void)T; }
int p4pc_pad_autopress_parse(const char *spec, P4PadAutoPress *out, int max)
{
    (void)spec; (void)out; (void)max;
    return 0;
}
void p4pc_pad_autopress_apply(const P4PadAutoPress *list, int count, double now, P4PadSnapshot *out)
{
    (void)list; (void)count; (void)now; (void)out;
}

void p4pc_pad_inject(unsigned bits, unsigned frames)
{
    s_inject_bits = (uint16_t)bits;
    s_inject_frames = frames;
}

int p4pc_pad_walk_status(void) { return -2; }
void p4pc_pad_set_battle_turn_hook(int (*hook)(unsigned n, char *line, size_t size)) { (void)hook; }
void p4pc_pad_set_skill_active(int (*active)(uint32_t id)) { (void)active; }
void p4pc_pad_set_passive_granted(int (*granted)(uint32_t enemy, uint32_t skill)) { (void)granted; }
void p4pc_pad_trace_packet(const uint8_t *packet) { (void)packet; }
void p4pc_pad_keys_to_snapshot(const bool *keys, int numkeys, P4PadSnapshot *out)
{
    (void)keys; (void)numkeys; (void)out;
}
int p4pc_pad_virtual_press(unsigned bits, unsigned frames)
{
    p4pc_pad_inject(bits, frames);
    return 0;
}
int p4pc_pad_virtual_stick(int x, int y, unsigned frames)
{
    (void)x; (void)y; (void)frames;
    return 0;
}
void p4pc_pad_touch_stick(float x, float y) { (void)x; (void)y; }
int p4pc_pad_touch_stick_apply(P4PadSnapshot *out, int dead, int menu)
{
    (void)out; (void)dead; (void)menu;
    return 0;
}

static uint8_t clamp_axis(int v)
{
    if (v < 0) return 0;
    if (v > 255) return 255;
    return (uint8_t)v;
}

void p4pc_pad_stick(int x, int y, int dead, uint8_t *ox, uint8_t *oy)
{
    if (abs(x) < dead) x = 0;
    if (abs(y) < dead) y = 0;
    if (ox) *ox = clamp_axis(128 + (x * 127) / 32768);
    if (oy) *oy = clamp_axis(128 + (y * 127) / 32768);
}

static touchPosition touch_point;
static int touch_pending;
static int config_pressed;

int p4_3ds_take_config_press(void)
{
    const int pressed = config_pressed;
    config_pressed = 0;
    return pressed;
}

int p4_3ds_touch_point(unsigned *x, unsigned *y)
{
    if (!touch_pending) return 0;
    *x = touch_point.px;
    *y = touch_point.py;
    return 1;
}

void p4_3ds_touch_consume(void)
{
    touch_pending = 0;
}

static void set_bit(P4PadSnapshot *out, uint16_t bit, int press_idx)
{
    out->buttons |= bit;
    if (press_idx >= 0 && press_idx < P4PC_PRESS_COUNT) {
        out->pressure[press_idx] = 0xFF;
    }
}

void p4pc_pad_sdl_read(P4PadSnapshot *out)
{
    static unsigned s_reads;
    static int verbose = -1;
    if (verbose < 0) {
        const char *env = getenv("P4PC_3DS_TRACE_VERBOSE");
        verbose = env && env[0] == '1';
    }
    s_reads++;
    if (verbose && (s_reads == 1 || (s_reads % 60) == 0)) {
        fprintf(stderr, "[P4PyriteCTR] pad_read #%u\n", s_reads);
    }
    memset(out, 0, sizeof *out);
    out->lx = 0x80;
    out->ly = 0x80;
    out->rx = 0x80;
    out->ry = 0x80;

    if (!aptMainLoop()) {
        exit(0);
    }

    hidScanInput();
    const u32 pressed = hidKeysDown();
    touch_pending = (pressed & KEY_TOUCH) != 0;
    config_pressed = (pressed & KEY_SELECT) != 0;
    const int touching = (hidKeysHeld() & KEY_TOUCH) != 0;
    if (touching)
        hidTouchRead(&touch_point);
    touch_ui_input(touch_pending, touching, touch_point.px, touch_point.py);
    irrstScanInput();
    u32 held = hidKeysHeld() | irrstKeysHeld();

    /* Nintendo face layout -> DualShock 2 (US Persona 4: Cross=Confirm, Circle=Cancel):
     * A -> Cross (confirm), B -> Circle (cancel), X -> Triangle, Y -> Square. */
    extern int p4_3ds_title_touch(int prompt);
    if (p4_3ds_title_touch(1) >= 0)
        held |= KEY_A;
    if (held & KEY_A)      set_bit(out, P4PC_PAD_CROSS,    P4PC_PRESS_CROSS);
    if (held & KEY_B)      set_bit(out, P4PC_PAD_CIRCLE,   P4PC_PRESS_CIRCLE);
    if (held & KEY_X)      set_bit(out, P4PC_PAD_TRIANGLE, P4PC_PRESS_TRIANGLE);
    if (held & KEY_Y)      set_bit(out, P4PC_PAD_SQUARE,   P4PC_PRESS_SQUARE);
    if (held & KEY_L)      set_bit(out, P4PC_PAD_L1,       P4PC_PRESS_L1);
    if (held & KEY_R)      set_bit(out, P4PC_PAD_R1,       P4PC_PRESS_R1);
    if (held & KEY_ZL)     set_bit(out, P4PC_PAD_L2,       P4PC_PRESS_L2);
    if (held & KEY_ZR)     set_bit(out, P4PC_PAD_R2,       P4PC_PRESS_R2);
    if (held & KEY_DUP)    set_bit(out, P4PC_PAD_UP,       P4PC_PRESS_UP);
    if (held & KEY_DDOWN)  set_bit(out, P4PC_PAD_DOWN,     P4PC_PRESS_DOWN);
    if (held & KEY_DLEFT)  set_bit(out, P4PC_PAD_LEFT,     P4PC_PRESS_LEFT);
    if (held & KEY_DRIGHT) set_bit(out, P4PC_PAD_RIGHT,    P4PC_PRESS_RIGHT);
    if (held & KEY_START)  set_bit(out, P4PC_PAD_START,    -1);
    if (held & KEY_SELECT) set_bit(out, P4PC_PAD_SELECT,   -1);

    /* Circle Pad -> Left Stick (3DS Y is positive up; PS2 Y is positive down). */
    circlePosition cp = {0, 0};
    hidCircleRead(&cp);
    if (abs(cp.dx) > 12 || abs(cp.dy) > 12) {
        out->lx = clamp_axis(128 + (cp.dx * 127) / 156);
        out->ly = clamp_axis(128 - (cp.dy * 127) / 156);
    }

    /* New 3DS C-Stick -> Right Stick. */
    circlePosition cs = {0, 0};
    irrstCstickRead(&cs);
    if (abs(cs.dx) > 12 || abs(cs.dy) > 12) {
        out->rx = clamp_axis(128 + (cs.dx * 127) / 156);
        out->ry = clamp_axis(128 - (cs.dy * 127) / 156);
    }

    if (s_inject_frames > 0) {
        out->buttons |= s_inject_bits;
        s_inject_frames--;
    }
}


