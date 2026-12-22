#ifndef P4_TOUCH_UI_H
#define P4_TOUCH_UI_H
#include <stdint.h>

enum { TOUCH_NONE, TOUCH_FIELD, TOUCH_FORECAST, TOUCH_BATTLE, TOUCH_LIST, TOUCH_LOG, TOUCH_REPLIES, TOUCH_CAMP, TOUCH_SYSTEM, TOUCH_CONFIG };
enum { TOUCH_LINK, TOUCH_SWITCH, TOUCH_VALUE, TOUCH_INFO, TOUCH_DONE, TOUCH_KEY };
enum { TOUCH_BACK = -2, TOUCH_MISS = -1 };

typedef struct {
    char label[32], value[16];
    int kind;
} TouchRow;

typedef struct {
    uint32_t owner;
    int mode, page, selected, count;
    char title[20];
    TouchRow rows[8];
} TouchPanel;

/* The game publishes only interactive pages. The LCD commits one snapshot
 * at presentation. Capture, highlighting and release all use that snapshot. */
void touch_ui_input(int down, int held, unsigned x, unsigned y);
int touch_ui_panel(const TouchPanel *panel);
int touch_ui_config_hit(uint32_t work, int view, int *direction, int *activate);
int touch_ui_commit(int hidden);
int touch_ui_full_frame(void);
void touch_ui_render(uint8_t *bgr);
void p4_3ds_battle_show(uint32_t owner, int cursor, uint32_t enabled);
int p4_3ds_battle_command(uint32_t owner);
int p4_3ds_battle_list(uint32_t owner, int selected, int count);
void p4_3ds_dialogue_panel(int frame, int closing, void *back, void *front);
void p4_3ds_dialogue_window(int handle);
int touch_ui_log_active(void);
int touch_ui_log_tap(const void *window);
int touch_ui_reply_phase(int handle, int phase);
void touch_ui_dialogue_gradient(uint8_t *bgr);
int touch_ui_reply_tap(const void *window);
void touch_ui_log_ready(int handle);
int touch_ui_field_config(uint32_t task);
/* The final native slot owns both the Quest log and System. */
void p4_3ds_camp_begin(uint32_t owner);
int p4_3ds_camp_cursor(int physical, int count);
int p4_3ds_camp_select(int logical, int count);
void p4_3ds_camp_enter_system(uint32_t system);
int p4_3ds_camp_touch(uint32_t owner, int selected, int count, const uint32_t *ids, int ready);
int p4_3ds_camp_draw(const int32_t *ids, int count, int selection, int mode, int frame, int alpha);
int p4_3ds_hud_date(int month, int day, int weekday, int holiday, int offset, int opacity);
int p4_3ds_hud_period(int sprite, int progress, int opacity);
int p4_3ds_title_move(int current, int pressed);
int p4_3ds_pyrite_ui(void);
int p4_3ds_pyrite_ui_set(int enabled);
int p4_3ds_violet_title(void);
int p4_3ds_violet_title_set(int enabled);
void p4_3ds_title_stars(int frame, int selection);
unsigned touch_ui_title_color(int reveal);
void touch_ui_title_render(uint8_t *dst, int selection, int cursor, int prompt, int white,
                           int reveal, int pulse);
int touch_ui_title_hit(int prompt, unsigned x, unsigned y);
#endif
