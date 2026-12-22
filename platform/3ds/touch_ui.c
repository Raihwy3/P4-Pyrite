/* Native lower LCD. No game pointers are retained between frames. */
#include "touch_ui.h"
#include "p4pc/gmem.h"
#include "../../src/platform/files/vfs.h"
#include "citro3d_p4.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct { int x, y, w, h; } Rect;
typedef struct { int row, direction; } Hit;
typedef struct { uint16_t offset; uint8_t width; } Glyph;
#include "touch_font.h"

static TouchPanel visible, pending;
static Hit capture = {TOUCH_MISS}, released = {TOUCH_MISS};
static int highlighted = TOUCH_MISS;

static int update_dashboard(void);
static int calendar_day_hit(unsigned x,unsigned y);
static int8_t cal_preview;
static int log_commit(int hidden);
static void log_input(int down,int held,unsigned x,unsigned y);
static int field_command = -1, camp_command = -1, field_timeout;

static int contains(Rect r, unsigned x, unsigned y)
{
    return x - r.x < (unsigned)r.w && y - r.y < (unsigned)r.h;
}

static Rect row_rect(const TouchPanel *page, int row)
{
    if (page->mode == TOUCH_FIELD) {
        if (!page->page) return row==0 ? (Rect){0,55,320,121} : (Rect){0,180,320,60};
        return row==0 ? (Rect){0,41,320,149} : (Rect){0,191,214,49};
    }
    if (page->mode == TOUCH_CAMP) {
        if (row == TOUCH_BACK) return (Rect){204, 194, 116, 42};
        const int pitch = page->count == 8 ? 29 : 32;
        return (Rect){4, (240 - page->count * pitch)/2 + pitch * row, 178, pitch};
    }
    if (row == TOUCH_BACK) return (Rect){215, 3, 100, 37};
    if (page->mode == TOUCH_BATTLE)
        return (Rect){(row/4)*160,38+(row%4)*49,160,49};
    if (page->mode == TOUCH_LIST)
        return (Rect){(row/2)*160,38+(row%2)*97,160,97};
    int pitch = page->count >= 6 ? 32 : page->count == 5 ? 38 : page->count == 4 ? 46 : 54;
    return (Rect){10, 43 + (194 - pitch * page->count) / 2 + pitch * row, 300, pitch - 3};
}

static Hit hit_test(const TouchPanel *page, unsigned x, unsigned y)
{
    if (page->mode==TOUCH_REPLIES || page->mode==TOUCH_LOG) return (Hit){TOUCH_MISS,0};
    if (page->mode==TOUCH_FIELD && page->page && !page->count) return (Hit){TOUCH_MISS,0};
    if (page->mode==TOUCH_FIELD && !page->page) {
        if (contains(row_rect(page,1),x,y)) return (Hit){1,0};
        int day = calendar_day_hit(x,y);
        return day>=0 ? (Hit){2,day} : (Hit){TOUCH_MISS,0};
    }
    if (page->mode == TOUCH_LIST && x<320 && y<240) {
        int dx=(int)x-160, dy=(int)y-135;
        if (dx*dx+dy*dy<=49*49) return (Hit){TOUCH_MISS,0};
    }
    if (page->mode >= TOUCH_CAMP && contains(row_rect(page, TOUCH_BACK), x, y))
        return (Hit){TOUCH_BACK, 0};
    for (int i = 0; i < page->count; ++i) {
        Rect r = row_rect(page, i);
        if (!contains(r, x, y)) continue;
        int direction = 0;
        if (page->mode == TOUCH_CONFIG && page->rows[i].kind == TOUCH_SWITCH &&
            x >= (unsigned)(r.x+r.w-103)) {
            direction = x < (unsigned)(r.x+r.w-52) ? -1 : 1;
        } else if (page->mode == TOUCH_CONFIG && page->rows[i].kind == TOUCH_VALUE) {
            if (x >= (unsigned)(r.x + r.w - 39)) direction = 1;
            else if (x >= (unsigned)(r.x + r.w - 145) && x < (unsigned)(r.x + r.w - 106)) direction = -1;
        }
        return (Hit){i, direction};
    }
    return (Hit){TOUCH_MISS, 0};
}

/* Each label's center also sets its touch area. Keep retail action numbers. */
static const Rect title_rows[] = {
    {169, 47, 150, 58}, {  1, 47, 150, 58}, {85, 151, 150, 58}
};

int touch_ui_title_hit(int prompt, unsigned x, unsigned y)
{
    if (x >= 320 || y >= 240) return -1;
    if (prompt) return 0;
    for (int row = 0; row < 3; ++row)
        if (contains(title_rows[row], x, y)) return row;
    return -1;
}

void touch_ui_input(int down, int held, unsigned x, unsigned y)
{
    log_input(down,held,x,y);
    released = (Hit){TOUCH_MISS, 0};
    if (down) capture = hit_test(&visible, x, y);
    if (held && capture.row != TOUCH_MISS) {
        Hit at = hit_test(&visible, x, y);
        if (at.row != capture.row || at.direction != capture.direction)
            capture.row = TOUCH_MISS; /* Sliding off cancels, even across a page transition. */
    }
    if (!held) {
        released = capture;
        capture.row = TOUCH_MISS;
    }
}

static int same_page(const TouchPanel *a, const TouchPanel *b)
{
    return a->owner == b->owner && a->mode == b->mode &&
           a->page == b->page && a->count == b->count;
}

static int consume(int mode, uint32_t owner, int row)
{
    if (visible.mode != mode || visible.owner != owner || released.row != row) return 0;
    released.row = TOUCH_MISS;
    return 1;
}

int touch_ui_panel(const TouchPanel *page)
{
    if (!page->owner || page->count < 1 || page->count > 8) return TOUCH_MISS;
    pending = *page;
    if (page->mode == TOUCH_CONFIG || !same_page(&visible, page)) return TOUCH_MISS;
    int row = released.row;
    if (row == TOUCH_MISS) return row;
    released.row = TOUCH_MISS;
    if (row >= 0) pending.selected = row;
    return row;
}

int touch_ui_config_hit(uint32_t work, int view, int *direction, int *activate)
{
    if (visible.mode != TOUCH_CONFIG || visible.owner != work || visible.page != view)
        return TOUCH_MISS;
    int row = released.row;
    released.row = TOUCH_MISS;
    if (row < 0) return row;
    *direction = released.direction;
    int kind = visible.rows[row].kind;
    *activate = kind != TOUCH_INFO && (kind != TOUCH_VALUE || *direction != 0);
    return row;
}

int touch_ui_commit(int hidden)
{
    int changed=log_commit(hidden);
    if (hidden) pending = (TouchPanel){0};
    if (pending.mode==TOUCH_FIELD) changed |= update_dashboard();
    if (hidden || (field_timeout && !--field_timeout)) field_command=-1;
    if (visible.mode==TOUCH_FIELD && !visible.page && released.row==2) {
        cal_preview = (int8_t)released.direction;
        changed = 1;
    }
    if (!same_page(&pending, &visible)) capture.row = TOUCH_MISS;
    released.row = TOUCH_MISS;
    int dirty = highlighted != capture.row || memcmp(&pending, &visible, sizeof visible);
    highlighted = capture.row;
    visible = pending;
    pending = (TouchPanel){0};
    return dirty || changed;
}

int touch_ui_field_config(uint32_t task)
{
    pending = (TouchPanel){.owner=task,.mode=TOUCH_FIELD,.count=2,.selected=-1};
    return 0; /* SELECT is still handled by the field dispatcher. */
}

int p4_3ds_menu_requested(uint32_t task)
{
    if (visible.count!=2 || !visible.page) return 0;
    if (consume(TOUCH_FIELD,task,0)) field_command=4; /* Status */
    else if (consume(TOUCH_FIELD,task,1)) field_command=3; /* Persona */
    else return 0;
    field_timeout=30;
    return 1;
}

int p4_3ds_forecast_requested(uint32_t task)
{
    /* Forecast shares START eligibility even when camp is locked. */
    if (!visible.page && consume(TOUCH_FIELD,task,1)) return 1;
    if (!pending.mode)
        pending = (TouchPanel){.owner=task,.mode=TOUCH_FIELD,.selected=-1};
    return 0;
}

int p4_3ds_forecast_touch(uint32_t task)
{
    TouchPanel page = {.owner=task, .mode=TOUCH_FORECAST, .count=1, .selected=-1,
                       .rows={{"CLOSE","B / START",TOUCH_KEY}}};
    return touch_ui_panel(&page) == 0;
}

enum { CAMP_SYSTEM = 6, CAMP_QUEST = 7 };
static const char *const command_names[] = {
    "Skill", "Item", "Equip", "Persona", "Status", "S.Link", "System", "Quest"
};
static uint32_t camp_owner, quest_request;
static int quest_focus;

void p4_3ds_camp_begin(uint32_t owner)
{
    camp_owner = owner;
    camp_command = field_command;
    field_command = -1;
    quest_request = 0;
    quest_focus = 0;
}

int p4_3ds_camp_cursor(int physical, int count)
{
    return physical == count-1 && !quest_focus ? count : physical;
}

int p4_3ds_camp_select(int logical, int count)
{
    quest_focus = logical == count-1;
    if (pending.mode == TOUCH_CAMP && pending.owner == camp_owner)
        pending.selected = logical;
    return logical == count ? count-1 : logical;
}

void p4_3ds_camp_enter_system(uint32_t system)
{
    quest_request = quest_focus ? system : 0;
}

static int command_id(const uint32_t *ids, int count, int logical)
{
    if (logical == count) return CAMP_SYSTEM;
    if (logical == count-1) return CAMP_QUEST;
    return ids[logical];
}

int p4_3ds_camp_touch(uint32_t owner, int selected, int count, const uint32_t *ids, int ready)
{
    TouchPanel page = {.owner=owner, .mode=TOUCH_CAMP, .count=count+1, .selected=selected};
    if (!ids || count < 1 || count > 7 || ids[count-1] != CAMP_SYSTEM) return TOUCH_MISS;
    quest_request = 0;
    for (int i = 0; i <= count; ++i) {
        int id = command_id(ids,count,i);
        if ((unsigned)id > CAMP_QUEST) return TOUCH_MISS;
        strcpy(page.rows[i].label, command_names[id]);
        page.rows[i].kind = id;
        page.page = page.page * 8 + id;
    }
    int hit = touch_ui_panel(&page);
    if (ready && owner==camp_owner && camp_command>=0) {
        for(int i=0;i<count-1;i++)
            if(ids[i]==(uint32_t)camp_command && hit==TOUCH_MISS) hit=i;
        camp_command=-1;
    }
    if (!ready) pending.selected = selected;
    return ready ? hit : TOUCH_MISS;
}

int p4_3ds_system_touch(uint32_t owner, int selected)
{
    /* This callback runs only after the actual System task has settled.
     * Activate its own Quest command once, preserving its normal Back path. */
    if (quest_request && quest_request == owner) {
        quest_request = 0;
        return 0;
    }
    TouchPanel page = {.owner=owner, .mode=TOUCH_SYSTEM, .title="System", .count=3, .selected=selected,
                       .rows={{"Quest"},{"Config"},{"Title"}}};
    return touch_ui_panel(&page);
}

/* The framebuffer is column-major, bottom to top, BGR8. All painting is
 * event-driven. In particular there is no per-frame texture upload. */
typedef uint8_t *Canvas;
enum { INK=0x1B1811, BROWN=0x423C2B, GOLD=0xFFEB41, ORANGE=0xFFA107, PAPER=0xFFFDF5 };

static inline void dot(Canvas dst, int x, int y, unsigned rgb, int alpha)
{
    if ((unsigned)x >= 320 || (unsigned)y >= 240 || alpha <= 0) return;
    uint8_t *p = dst + (x * 240 + 239 - y) * 3;
    if (alpha >= 255) {
        p[0] = rgb; p[1] = rgb >> 8; p[2] = rgb >> 16;
    } else for (int i=0; i<3; ++i)
        p[i] = (p[i] * (255-alpha) + ((rgb >> (8*i)) & 255) * alpha + 127) / 255;
}

static void box(Canvas dst, Rect r, int radius, unsigned color)
{
    for (int x = 0; x < r.w; ++x) {
        int dx = radius - (x < r.w/2 ? x : r.w-1-x);
        for (int y = 0; y < r.h; ++y) {
            int dy = radius - (y < r.h/2 ? y : r.h-1-y);
            int alpha = 255;
            if (dx > 0 && dy > 0) {
                int d = radius * radius - dx*(dx-1) - dy*(dy-1);
                alpha = 128 + d * 128 / radius;
            }
            dot(dst, r.x+x, r.y+y, color, alpha);
        }
    }
}

static void ring(Canvas dst, int cx, int cy, int r, int thickness, unsigned color)
{
    int inner = r - thickness;
    for (int x = -r; x <= r; ++x)
        for (int y = -r; y <= r; ++y) {
            int d = x*x + y*y;
            int edge = r*r - d;
            if (inner > 0 && d < (r*r + inner*inner)/2) edge = d - inner*inner;
            dot(dst, cx+x, cy+y, color, 128 + edge*128/r);
        }
}

static void arrow(Canvas dst, int x, int y, int dir, int radius, unsigned color)
{
    for (int i=-radius; i<=radius; ++i) {
        int off = radius/2 - (i < 0 ? -i : i);
        for (int j=-2; j<=2; ++j) dot(dst,x+dir*(off+j),y+i,color,j==-2||j==2 ? 110 : 255);
    }
}

static int text_width(const char *s, int size)
{
    const Glyph *font = size == 24 ? glyphs24 : glyphs18;
    int w = 0;
    for (; *s; ++s) {
        unsigned i = (uint8_t)*s - 32u;
        w += i > 0 && i < 95 ? font[i].width + 1 : size/3;
    }
    return w;
}

static void label(Canvas dst, int x, int cy, int width, int size, int center,
                  unsigned color, const char *s)
{
    int w = text_width(s, size);
    if (!w) return;
    if (w > width && size == 24) { size = 18; w = text_width(s, size); }
    int out = w > width ? width : w;
    if (center) x += (width - out) / 2;
    int start = x, offset = 0;
    int top = cy - (size == 24 ? 13 : 10);
    for (; *s; ++s) {
        unsigned i = (uint8_t)*s - 32u;
        if (!i || i >= 95) { offset += size/3; continue; }
        Glyph g = (size == 24 ? glyphs24 : glyphs18)[i];
        const uint8_t *pixels = (size == 24 ? pixels24 : pixels18) + g.offset;
        int left = offset * out / w, right = (offset+g.width) * out / w;
        for (int col=left; col<right; ++col) {
            int src = (col-left) * g.width / (right-left);
            for (int j=0; j<size; ++j)
                dot(dst, start + col, top+j, color, pixels[j*g.width + src]);
        }
        offset += g.width + 1;
    }
}

static void gear(Canvas dst, int x, int y, unsigned color)
{
    ring(dst,x,y,14,8,color);
    static const int8_t offsets[] = {0,10,14,10,0,-10,-14,-10};
    for (int i=0; i<8; ++i)
        box(dst,(Rect){x+offsets[i]-3,y+offsets[(i+2)%8]-3,7,7},2,color);
}

/* A sloping edge with one pixel of coverage at each end. */
static void strip(Canvas dst, int x, int w, int y, int h, int rise, unsigned color)
{
    for (int i=0; i<w; ++i) {
        int start = (y+32)*256 - i*rise*256/w;
        int top = start/256 - 32, frac = start%256;
        dot(dst,x+i,top,color,255-frac);
        for (int j=1; j<h; ++j) dot(dst,x+i,top+j,color,255);
        dot(dst,x+i,top+h,color,frac);
    }
}

static void camp_word(Canvas dst, int index, int x, int center);

/* Hand-set display lettering is shared by the field shortcuts and the
 * Config headings. Values and option names still come from the game. */
enum LcdType {
    LCD_CONFIG, LCD_GRAPHICS, LCD_CONTROLS, LCD_UI, LCD_GAMEPLAY, LCD_STEREO,
    LCD_SYSTEM, LCD_SHORTCUTS, LCD_WEATHER, LCD_BACK, LCD_B
};

static void display_word(Canvas dst, enum LcdType id, int cx, int cy, int rise, unsigned color)
{
    const uint16_t *r = lcd_rects[id];
    int w=r[1], h=r[2];
    for (int i=0;i<w;++i) {
        int lift=rise*(i-w/2)*256/w;
        int y=cy-h/2-(lift>>8), f=lift&255;
        const uint8_t *p=lcd_coverage+r[0]+i;
        int prev=0;
        for (int j=0;j<=h;++j) {
            int v=j==h ? 0 : p[j*w];
            dot(dst,cx-w/2+i,y+j-1,color,(prev*(256-f)+v*f+128)>>8);
            prev=v;
        }
    }
}

void p4_3ds_battle_show(uint32_t owner, int cursor, uint32_t enabled)
{
    if (!owner || (unsigned)cursor>=8) return;
    pending = (TouchPanel){.owner=owner, .mode=TOUCH_BATTLE, .count=8,
                           .selected=cursor, .page=(int)(enabled&255)};
}

int p4_3ds_battle_command(uint32_t owner)
{
    int row = released.row;
    if (visible.mode!=TOUCH_BATTLE || visible.owner!=owner || (unsigned)row>=8)
        return TOUCH_MISS;
    released.row=TOUCH_MISS;
    return (visible.page & (1<<row)) ? row : TOUCH_MISS;
}

int p4_3ds_battle_list(uint32_t owner, int selected, int count)
{
    /* Read the active list only. The original code owns scrolling and confirmation. */
    static const int action[] = {5,6,2,1};
    TouchPanel page = {.owner=owner,.mode=TOUCH_LIST,.count=4,.page=count,.selected=-1};
    snprintf(page.title,sizeof page.title,"%d / %d",count>0 ? selected+1 : 0,count);
    int hit=touch_ui_panel(&page);
    if ((unsigned)hit>=4 || (count<=0 && hit!=3)) return 0;
    return action[hit];
}

static void battle_tilted_pill(Canvas b, float cx, float cy, float hw, float hh,
                               float r, float slope, unsigned color)
{
    int x0 = (int)(cx - hw - hh*0.25f - 2), x1 = (int)(cx + hw + hh*0.25f + 2);
    int y0 = (int)(cy - hh - hw*0.25f - 2), y1 = (int)(cy + hh + hw*0.25f + 2);
    float inv = 1.f / sqrtf(1.f + slope*slope), cs = inv, sn = slope*inv;
    for (int y = y0; y <= y1; y++) {
        float dy = (float)y - cy;
        for (int x = x0; x <= x1; x++) {
            float dx = (float)x - cx;
            float u = dx*cs + dy*sn, v = -dx*sn + dy*cs;
            float qx = (u < 0 ? -u : u) - (hw - r), qy = (v < 0 ? -v : v) - (hh - r);
            float ax = qx > 0 ? qx : 0, ay = qy > 0 ? qy : 0;
            float inside = qx > qy ? qx : qy;
            float dist = sqrtf(ax*ax + ay*ay) + (inside < 0 ? inside : 0) - r;
            int alpha = (int)(128.f - dist * 255.f);
            if (alpha > 0) dot(b, x, y, color, alpha > 255 ? 255 : alpha);
        }
    }
}

static void battle(Canvas dst)
{
    enum {
        BG=0x1c1a16, PILL=0x222021, BYELLOW=0xffee2e, BORANGE=0xef9b17, LOCKED=0x8c8760,
        PYRITE_YELLOW=0xFFEB35, PYRITE_ORANGE=0xff8e12, PYRITE_AMBER=0xffac20,
        PYRITE_RIM=0x5d5036, PYRITE_LOCKED=0xb6ac96
    };
    const int wheel = visible.mode == TOUCH_BATTLE;
    const int pyrite = p4_3ds_pyrite_ui();
    static const char *const names[] = {
        "Analysis","Tactics","Guard","Attack","Skill","Persona","Item","Escape",
        "Previous","Next","Confirm","Back"
    };

    if (pyrite) {
        /* Pyrite UI dialogue-box colour style: keep the warm golden-brown
         * dialogue gradient as the main surface, framed with the dialogue
         * box's PANEL_YELLOW (0xFFEB35) and amber-orange (0xff8e12) accents. */
        touch_ui_dialogue_gradient(dst);
        ring(dst, 160, 134, 152, 3, PYRITE_ORANGE);
        ring(dst, 160, 134, 149, 2, PYRITE_YELLOW);
        ring(dst, 160, 134, 146, 1, PYRITE_RIM);
    } else {
        /* Classic Persona 4 yellow command disc on a clean dark battle backdrop. */
        box(dst, (Rect){0, 0, 320, 240}, 0, BG);
        ring(dst, 160, 134, 154, 4, BORANGE);
        ring(dst, 160, 134, 150, 150, PILL);
        ring(dst, 160, 134, 145, 145, BYELLOW);
        ring(dst, 160, 134, 139, 1, BORANGE);
    }

    /* Top header matching the Save Point / Calendar / Dialogue accent sheets. */
    battle_tilted_pill(dst, 146.f, 17.5f, 142.f, 9.5f, 4.5f, 0.024f, pyrite ? PYRITE_YELLOW : BYELLOW);
    battle_tilted_pill(dst, 160.f, 18.0f, 142.f, 9.5f, 4.5f, 0.012f, pyrite ? PYRITE_ORANGE : BORANGE);
    box(dst, (Rect){12, 7, 296, 21}, 5, PILL);
    label(dst, 12, 17, 296, 18, 1, pyrite ? PYRITE_YELLOW : BYELLOW, wheel ? "COMMAND" : "SELECTION");

    if (!wheel) {
        ring(dst, 160, 135, 48, 3, pyrite ? PYRITE_ORANGE : BORANGE);
        if (pyrite) ring(dst, 160, 135, 45, 2, PYRITE_YELLOW);
        ring(dst, 160, 135, 42, 42, PILL);
        label(dst, 124, 135, 72, 18, 1, pyrite ? PYRITE_YELLOW : BYELLOW, visible.title);
    }

    const int focus = highlighted >= 0 ? highlighted : visible.selected;
    for (int i = 0; i < visible.count; ++i) {
        Rect r = row_rect(&visible, i);
        int x = r.x + r.w / 2, y = r.y + r.h / 2;
        int enabled = wheel ? (visible.page & (1 << i)) : (visible.page > 0 || i == 3);
        int id = (wheel ? 36 : 44) + i;
        if (i == focus) {
            int pw = wheel ? 132 : 122, ph = 32;
            int px = x - pw / 2, py = y - ph / 2;
            if (pyrite) {
                battle_tilted_pill(dst, (float)x + 1.5f, (float)y + 1.5f,
                                   pw * 0.5f, ph * 0.5f - 0.5f, ph * 0.5f - 1.f, 0.05f, PYRITE_ORANGE);
                box(dst, (Rect){px, py, pw, ph}, ph / 2, enabled ? PYRITE_YELLOW : PILL);
                if (wheel) arrow(dst, px + 14, y, 1, 5, enabled ? INK : PYRITE_LOCKED);
                label(dst, px + (wheel ? 20 : 8), y, pw - (wheel ? 28 : 16), 24, 1,
                      enabled ? INK : PYRITE_LOCKED, names[id - 36]);
            } else {
                battle_tilted_pill(dst, (float)x + 1.5f, (float)y + 1.5f,
                                   pw * 0.5f, ph * 0.5f - 0.5f, ph * 0.5f - 1.f, 0.05f, BORANGE);
                box(dst, (Rect){px, py, pw, ph}, ph / 2, PILL);
                if (wheel) arrow(dst, px + 14, y, 1, 5, enabled ? BYELLOW : LOCKED);
                label(dst, px + (wheel ? 20 : 8), y, pw - (wheel ? 28 : 16), 24, 1,
                      enabled ? BYELLOW : LOCKED, names[id - 36]);
            }
        } else if (enabled) {
            if (pyrite) {
                /* Subtle dark shadow + crisp PAPER text on the warm golden-brown face. */
                label(dst, r.x + 16, y + 1, r.w - 30, 24, 1, PYRITE_RIM, names[id - 36]);
                label(dst, r.x + 15, y, r.w - 30, 24, 1, PAPER, names[id - 36]);
            } else {
                camp_word(dst, id, x - camp_rects[id][2] / 2, y);
            }
        } else {
            label(dst, r.x + 15, y, r.w - 30, 24, 1, pyrite ? PYRITE_LOCKED : LOCKED, names[id - 36]);
        }
    }
}

/* Message layers use the game's order tables. The portrait renders between
 * the two tilted sheets and the opaque text area. Coordinates below are
 * native top LCD pixels, converted to the game's 640 by 448 projection. */
extern void PrimQueueBatchAlpha(void *, void *, float, int, int, int, int16_t, int16_t,
                                float, float, float, void *);

typedef struct {
    float xy[42][2];
    uint8_t rgba[42][4];
} MessageStrip;

static void message_vertex(MessageStrip *strip, int i, float x, float y, unsigned rgb)
{
    strip->xy[i][0] = x * (640.f/400.f);
    strip->xy[i][1] = y * (448.f/240.f);
    strip->rgba[i][0] = rgb >> 16;
    strip->rgba[i][1] = rgb >> 8;
    strip->rgba[i][2] = rgb;
    strip->rgba[i][3] = 255;
}

enum { PANEL_YELLOW=0xFFEB35 };
static const unsigned accent_tint[] = {0xffac20,0xffac20,0xff8e12,0xff7108,0xff7108};
static const struct { float x,inset; unsigned rim,centre; } panel_stops[] = {
        {5.5f,2,0x645538,0x695a3b}, {6,.6f,0x645538,0x695a3b},
        {7.5f,0,0x645538,0x695a3b}, {82,0,0x736344,0x7f6d4a},
        {162,0,0x83714e,0x97815a}, {240,0,0x7f6d4b,0x8e7954},
        {320,0,0x706041,0x796846}, {390,0,0x5d5036,0x63563b},
        {391.5f,.6f,0x5d5036,0x63563b}, {392,2,0x5d5036,0x63563b}
    };

static void message_sheet(void *queue, int yellow, float spread, float slide)
{
    /* Swing the sheets out from behind the text. A rounded 10-point strip
     * also takes the existing dialogue smoothing path on the GPU. */
    MessageStrip strip;
    const float left = yellow ? 28.f : 13.f;
    float width = yellow ? 372.f : 383.f;
    float slope = (yellow ? .076f : .059f)*spread;
    float height = 54.f;
    float top = 178.f + slide - (yellow ? 25.f : 20.f)*spread;
    const float columns[] = {0, 1.7f, width*.52f, width-1.7f, width};

    for (int i=0;i<5;++i) {
        float x = columns[i];
        float inset = i==0 || i==4 ? 1.7f : 0;
        for (int side=0;side<2;++side) {
            float y = side ? height-inset : inset;
            message_vertex(&strip,2*i+side,left+x-y*slope,top+y+x*slope,
                           yellow ? PANEL_YELLOW : accent_tint[i]);
        }
    }
    PrimQueueBatchAlpha(strip.rgba,strip.xy,0,10,4,2,0,0,0,1,1,queue);
}

static void message_face(void *queue, float slide, float tilt)
{
    /* Top, centre and bottom samples give the brown panel its warm centre.
     * Two strips share the middle edge, with rounded corners at both ends. */
    MessageStrip strip;
    int n=0;
    for (int half=0;half<2;++half) {
        /* Repeat the seam endpoints to join both runs without a diagonal. */
        if (half) n+=2;
        for (unsigned i=0;i<sizeof panel_stops/sizeof panel_stops[0];++i) {
            float x=panel_stops[i].x, dy=slide+(392-x)*tilt;
            for (int side=0;side<2;++side) {
                int row=half+side;
                float y=row==0 ? 178+panel_stops[i].inset : row==1 ? 205.5f : 233-panel_stops[i].inset;
                message_vertex(&strip,n++,x,y+dy,row==1 ? panel_stops[i].centre : panel_stops[i].rim);
            }
        }
    }
    int seam=n/2;
    for (int i=seam-1;i<=seam;++i) {
        int src=i==seam ? i+1 : i-1;
        memcpy(strip.xy[i],strip.xy[src],sizeof strip.xy[i]);
        memcpy(strip.rgba[i],strip.rgba[src],sizeof strip.rgba[i]);
    }
    PrimQueueBatchAlpha(strip.rgba,strip.xy,0,n,4,1,0,0,0,1,1,queue);
}

static float panel_ease(float t)
{
    if (t<=0) return 0;
    if (t>=1) return 1;
    return t*t*(3-2*t);
}

void p4_3ds_dialogue_panel(int frame, int closing, void *back, void *front)
{
    /* Follow the 13-frame message open and 11-frame dismissal clocks.
     * The back sheet leads on entry and retracts last on the way out. */
    float travel = closing ? panel_ease((frame-6)/5.f) : 1-panel_ease(frame/10.f);
    float yellow = closing ? 1-panel_ease((frame-3)/4.f) : panel_ease((frame-6)/6.f);
    float orange = closing ? 1-panel_ease((frame-2)/4.f) : panel_ease((frame-7)/6.f);
    float slide = travel*66;
    if (yellow>0) message_sheet(back,1,yellow,slide);
    if (orange>0) message_sheet(back,0,orange,slide);
    message_face(front,slide,travel*.072f);
}

static unsigned mix_rgb(unsigned start, unsigned end, unsigned amount)
{
    unsigned out = 0;
    for (unsigned shift=0; shift<24; shift+=8) {
        unsigned a = (start>>shift)&255, b = (end>>shift)&255;
        out |= ((a*(255-amount) + b*amount + 127)/255)<<shift;
    }
    return out;
}

#include "lcd_dashboard.inc"
#include "lcd_dialogue.inc"

/* Screen positions are independent of the retail command numbers. */
int p4_3ds_title_move(int current, int pressed)
{
    if (pressed & 0x8000) return 1;
    if (pressed & 0x2000) return 0;
    if (pressed & 0x4000) return (current+2)%3;
    if (pressed & 0x1000) return (current+1)%3;
    return current;
}

enum { VIOLET=0x291174, SKY_BLUE=0x78DEFF, TITLE_YELLOW=0xFFEE2A };

unsigned touch_ui_title_color(int reveal)
{
    return mix_rgb(TITLE_YELLOW,VIOLET,reveal);
}

static void glint(Canvas dst, int x, int y, int radius, unsigned color, int alpha)
{
    for (int i=0; i<2*radius; ++i) {
        int u = hud_rects[26][0] + (2*i+1)*16/radius;
        for (int j=0; j<2*radius; ++j) {
            int v = hud_rects[26][1] + (2*j+1)*16/radius;
            dot(dst,x+i-radius,y+j-radius,color,hud_rgba[(v*256+u)*4+3]*alpha/255);
        }
    }
}

void touch_ui_title_render(uint8_t *dst, int selection, int cursor, int prompt, int white,
                           int reveal, int pulse)
{
    if (selection < 0) {
        if (prompt <= 0) return;
        int opacity = prompt*(255-white)/255;
        unsigned bg = mix_rgb(TITLE_YELLOW,0xffffff,white);
        glint(dst,30,120,14,0xffffff,opacity);
        glint(dst,290,120,14,0xffffff,opacity);
        label(dst,10,120,300,24,1,mix_rgb(bg,0x24183C,opacity),"PRESS ANY BUTTON");
        return;
    }
    static const char *const names[] = {"LOAD GAME","NEW GAME","CONFIG"};
    const unsigned bg = touch_ui_title_color(reveal);
    glint(dst,19,207,24,0x9056ff,reveal);
    glint(dst,48,184,6,PAPER,reveal);
    glint(dst,286,31,16,0x9056ff,reveal);
    glint(dst,260,16,5,PAPER,reveal);
    glint(dst,24,27,6,GOLD,reveal);
    glint(dst,300,173,8,GOLD,reveal);
    for (int i=0; i<3; ++i) {
        Rect r = title_rows[i];
        int cy = r.y+r.h/2 + (255-reveal)/14;
        int active = i==selection;
        unsigned color = mix_rgb(bg,active ? GOLD : SKY_BLUE,reveal);
        label(dst,r.x+6,cy,r.w-12,24,1,mix_rgb(bg,active ? PAPER : SKY_BLUE,reveal),names[i]);
        int w = active ? 98 : 44;
        box(dst,(Rect){r.x+(r.w-w)/2,cy+16,w,2},1,color);
    }
    int x = cursor<=55 ? 189-cursor*58/55 : 131+(cursor-55)*29/55;
    int y = cursor<=55 ? 112 : 112+(cursor-55)*29/55;
    glint(dst,x,y,17+pulse,GOLD,reveal);
}

static const P4C3dDrawState lcd_blend = {
    .blend=1, .src=GL_SRC_ALPHA, .dst=GL_ONE_MINUS_SRC_ALPHA, .blendEquation=GL_FUNC_ADD
};

static void lcd_vertex(P4Sky2Vertex *v, float x, float y, unsigned rgb, int opacity)
{
    v->x = x*(640.f/400.f)-.5f;
    v->y = y*(448.f/240.f)-.5f;
    v->r = (rgb>>16)&255;
    v->g = (rgb>>8)&255;
    v->b = rgb&255;
    v->a = opacity;
}

/* A zero sheet hands the label back to the original calendar. */
static GLuint field_sheet(void)
{
    return p4_3ds_pyrite_ui() ? citro3d_p4_hud_atlas(hud_rgba) : 0;
}

static void hud_word(GLuint sheet, int index, int x, int y, int h, int opacity, unsigned rgb)
{
    const uint8_t *r = hud_rects[index];
    P4Sky2Vertex q[4] = {0};
    for (int i=0; i<4; ++i) {
        int a=i&1, b=i>>1;
        lcd_vertex(&q[i],x+a*r[2],y+b*h,rgb,opacity);
        q[i].u = (r[0]+a*r[2])/256.f;
        q[i].v = (r[1]+b*r[3])/128.f;
    }
    citro3d_p4_im2d_draw(GL_TRIANGLE_STRIP,q,4,NULL,0,sheet,&lcd_blend);
}

int p4_3ds_hud_date(int month, int day, int weekday, int holiday, int offset, int opacity)
{
    if (month<1 || month>12 || day<1 || day>31 || (unsigned)weekday>6) return 0;
    GLuint sheet = field_sheet();
    if (!sheet) return 0;
    if (opacity<=0) return 1;
    int x = 282 + (offset*5+4)/8;
    hud_word(sheet,25,x,9,8,opacity,0xFFFFFF);
    int digits[] = {month/10,month%10,10,day/10,day%10};
    for (int i=0; i<5; ++i)
        hud_word(sheet,digits[i],x+13+i*8,9,8,opacity,0xFFFFFF);
    unsigned color = holiday ? 0xFFAC99 : weekday==6 ? 0x99BCFF : 0xFFFFFF;
    hud_word(sheet,11+weekday,x+56,9,8,opacity,color);
    return 1;
}

int p4_3ds_hud_period(int sprite, int progress, int opacity)
{
    /* The event variants of After School and Daytime share the same words. */
    int id = sprite-20;
    if (id==7) id=4;
    if (id==8) id=6;
    if ((unsigned)id>6) return 0;
    GLuint sheet = field_sheet();
    if (!sheet) return 0;
    if (progress<=0 || opacity<=0) return 1;
    int h = (17*progress+4095)/4096;
    int right = (sprite==27 || sprite==28) ? 383 : 371;
    hud_word(sheet,18+id,right-hud_rects[18+id][2],16+(17-h)/2,h,opacity,0xFFFFFF);
    return 1;
}

static void title_star(GLuint sheet, int mask, int x, int y, int radius,
                       unsigned rgb, int alpha)
{
    P4Sky2Vertex q[4] = {0};
    const uint8_t *r = hud_rects[mask];
    for (int i=0; i<4; ++i) {
        int a=i&1, b=i>>1;
        lcd_vertex(q+i,x+(2*a-1)*radius,y+(2*b-1)*radius,rgb,alpha);
        q[i].u = (r[0]+a*r[2])/256.f;
        q[i].v = (r[1]+b*r[3])/128.f;
    }
    citro3d_p4_im2d_draw(GL_TRIANGLE_STRIP,q,4,NULL,0,sheet,&lcd_blend);
}

void p4_3ds_title_stars(int frame, int selection)
{
    int reveal = frame>=10 ? 255 : frame>0 ? frame*255/10 : 0;
    static P4Sky2Vertex backdrop[6];
    for (int i=0; i<6; ++i) {
        unsigned c = i<2 ? 0x5221BA : i<4 ? 0x18104B : VIOLET;
        lcd_vertex(backdrop+i,(i/2)*200,(i&1)*240,mix_rgb(TITLE_YELLOW,c,reveal),255);
    }
    citro3d_p4_im2d_draw(GL_TRIANGLE_STRIP,backdrop,6,NULL,0,0,&lcd_blend);
    static const int stars[][3] = {
        {50,48,20},{349,178,26},{237,25,8},{319,58,7},{21,168,10},
        {89,210,6},{292,218,10},{149,40,5},{384,117,6},{71,27,5}
    };
    GLuint sheet = citro3d_p4_hud_atlas(hud_rgba);
    for (unsigned i=0; sheet && i<sizeof stars/sizeof stars[0]; ++i) {
        int phase = abs((frame+17*(int)i)%80 - 40);
        int x=stars[i][0], y=stars[i][1], r=stars[i][2]*(80+phase)/100;
        if (i<2) title_star(sheet,27,x,y,2*r,0xBD49FF,reveal);
        title_star(sheet,26,x,y,r,i==(unsigned)selection ? GOLD : PAPER,
                   reveal*(60+phase)/100);
    }
}

/* Native 400x240 label placement over the game's animated nLine backdrop.
 * A single atlas holds the small, expanded and help variants. */
static void camp_quad(GLuint sheet, int index, float x, float y, float scale, unsigned alpha)
{
    const uint8_t *rect = camp_rects[index];
    P4Sky2Vertex q[4] = {0};
    for (int i=0; i<4; ++i) {
        float u = i & 1, v = i >> 1;
        /* Compensate for the half-texel bias applied by emit_vtx. */
        q[i].x = (x + u * rect[2] * scale) * (640.f/400.f) - .5f;
        q[i].y = (y + (v*rect[3] - rect[3]/2) * scale) * (448.f/240.f) - .5f;
        q[i].u = (rect[0] + u*rect[2]) / 256.f;
        q[i].v = (rect[1] + v*rect[3]) / 256.f;
        q[i].r = q[i].g = q[i].b = 255;
        q[i].a = alpha;
    }
    citro3d_p4_im2d_draw(GL_TRIANGLE_STRIP,q,4,NULL,0,sheet,&lcd_blend);
}

int p4_3ds_camp_draw(const int32_t *ids, int count, int selection, int mode, int frame, int alpha)
{
    if (!ids || count < 1 || count > 7 || ids[count-1] != CAMP_SYSTEM ||
        selection < 0 || selection >= count) return 0;
    for (int i=0; i<count; ++i)
        if ((unsigned)ids[i] > CAMP_SYSTEM) return 0;
    GLuint sheet = citro3d_p4_camp_atlas(camp_coverage);
    if (!sheet) return 0; /* Retain the game's own labels under memory pressure. */
    int cursor = p4_3ds_camp_cursor(selection,count);
    if (pending.mode == TOUCH_CAMP && pending.owner == camp_owner) {
        pending.selected = cursor;
        if (same_page(&pending,&visible) && capture.row >= 0 && capture.row <= count) cursor = capture.row;
    }
    if (mode == 3 && !alpha) return 1;
    const int pitch = count == 7 ? 17 : 19;
    const uint32_t *commands = (const uint32_t *)ids;
    for (int i=0; i<=count; ++i) {
        int selected = i == cursor;
        int id = command_id(commands,count,i);
        int y = 28 + i*pitch + (i > cursor ? 20 : selected ? 10 : 0);
        /* Use the existing entry/exit clock. Stagger the labels after the
         * sweep has exposed their part of the background. */
        int opacity = mode == 3 ? alpha : 255;
        if (mode == 0) {
            int age = frame - 4 - i;
            if (age <= 0) continue;
            if (age < 4) opacity = age*64;
        }
        float scale = 1.f;
        if (mode == 2 && selected && frame < 4)
            scale = frame < 2 ? .88f : 1.04f;
        camp_quad(sheet,id + (selected ? 8 : 0),
                  (selected ? 104 : 113) + (255-opacity)*.09f,y,scale,opacity);
    }
    if (mode != 0 || frame >= 11)
        camp_quad(sheet,16 + command_id(commands,count,cursor),110,188,1.f,
                  mode == 3 ? alpha : 255);
    return 1;
}

static void camp_word(Canvas dst, int index, int x, int center)
{
    const uint8_t *r = camp_rects[index];
    for (int j=0; j<r[3]; ++j)
        for (int i=0; i<r[2]; ++i) {
            unsigned v = camp_coverage[((index >= 24 ? 256 : 0)+r[1]+j)*256 + r[0]+i];
            unsigned ink = v < 128 ? 255 : 255 - ((v-128)*210+63)/127;
            dot(dst,x+i,center-r[3]/2+j,ink*0x10101u,v < 128 ? 2*v : 255);
        }
}

/* Draw the lower LCD's command symbols from simple strokes at native size. */
static void stroke(Canvas dst, int x, int y, int dx, int dy, int radius, unsigned color)
{
    int n = abs(dx) + abs(dy);
    if (!n) return;
    for (int i=0; i<=n; ++i) ring(dst,x+dx*i/n,y+dy*i/n,radius,radius,color);
}

static void command_symbol(Canvas dst, int id, int x, int y)
{
    const unsigned fg = GOLD, bg = 0x292929;
    switch (id) {
    case 0: /* Skill */
        for (int i=0; i<=21; ++i) {
            int left = -2 - i/2, right = i < 17 ? 13 - i*3/4 : 9;
            box(dst,(Rect){x+left,y-19+i,right-left,1},0,fg);
            box(dst,(Rect){x-right,y+19-i,right-left,1},0,fg);
        }
        break;
    case 1: /* Item */
        box(dst,(Rect){x-8,y-15,16,16},3,fg);
        box(dst,(Rect){x-5,y-12,10,9},2,bg);
        box(dst,(Rect){x-19,y-8,38,24},5,fg);
        box(dst,(Rect){x-19,y,38,3},0,bg);
        box(dst,(Rect){x-4,y-2,8,7},1,fg);
        break;
    case 2: /* Equip */
        box(dst,(Rect){x-12,y-15,24,33},3,fg);
        stroke(dst,x-10,y-10,-9,6,5,fg);
        stroke(dst,x+10,y-10,9,6,5,fg);
        ring(dst,x,y-16,6,6,bg);
        box(dst,(Rect){x+3,y-3,6,5},1,bg);
        break;
    case 3: /* Persona */
        box(dst,(Rect){x-15,y-16,25,36},3,fg);
        box(dst,(Rect){x-12,y-18,24,35},2,bg);
        box(dst,(Rect){x-9,y-20,25,34},3,fg);
        box(dst,(Rect){x-6,y-17,19,28},1,bg);
        for (int i=-10;i<=10;i++) {
            int d = abs(i);
            int half = d < 3 ? 7-2*d : (10-d)/3;
            box(dst,(Rect){x+3-half,y-3+i,2*half+1,1},0,fg);
        }
        break;
    case 4: /* Status */
        for (int i=0;i<3;++i)
            box(dst,(Rect){x-16+i*12,y+3-i*10,8,12+i*10},2,fg);
        break;
    case 5: /* Social Links */
        ring(dst,x-7,y+4,11,5,fg);
        ring(dst,x+7,y-4,11,5,fg);
        break;
    case CAMP_QUEST:
        box(dst,(Rect){x-13,y-16,26,34},3,fg);
        box(dst,(Rect){x-7,y-19,14,7},2,bg);
        stroke(dst,x-7,y+1,5,5,2,bg);
        stroke(dst,x-2,y+6,10,-11,2,bg);
        break;
    case CAMP_SYSTEM: gear(dst,x,y,fg); break;
    }
}

static void camp_menu(Canvas dst)
{
    const unsigned ink = 0x292929;
    const int active = highlighted >= 0 ? highlighted : visible.selected;
    static const unsigned tint[] = {
        0xF34822,0xFDF8E0,0xD4EE00,0x72BB15,0x008C4D,0xFCFFA0,
        0xFFAD13,0xF5781B,0xFFFFFF,0x65EBFF,0xD1EE00,0x007B4B
    };
    static const int width[] = {5,3,6,3,2,7,17,5,3,6,6,3};
    int left = 64;
    for (unsigned i=0; i<sizeof width/sizeof *width; ++i) {
        box(dst,(Rect){left,0,width[i],240},0,tint[i]);
        left += width[i];
    }
    for (int i=0; i<visible.count; ++i) {
        Rect r = row_rect(&visible,i);
        int cy = r.y + r.h/2;
        if (i == active) {
            box(dst,(Rect){-13,cy-11,49,23},11,ink);
            arrow(dst,20,cy,1,6,GOLD);
            camp_word(dst,visible.rows[i].kind+8,39,cy);
        } else {
            camp_word(dst,visible.rows[i].kind+24,49,cy);
        }
    }
    if (active >= 0 && active < visible.count) {
        int id = visible.rows[active].kind;
        int cx = 245, cy = 91;
        ring(dst,cx,cy,60,2,0xFFBC13);
        ring(dst,cx,cy,52,5,PAPER);
        ring(dst,cx,cy,46,46,ORANGE);
        ring(dst,cx,cy,41,41,ink);
        command_symbol(dst,id,cx,cy);
        camp_word(dst,id+16,cx-camp_rects[id+16][2]/2,168);
    }
    box(dst,(Rect){204,198,135,34},17,highlighted == TOUCH_BACK ? PAPER : ink);
    unsigned back = highlighted == TOUCH_BACK ? ink : GOLD;
    arrow(dst,220,215,-1,6,back);
    label(dst,234,215,72,18,1,back,"Back");
}

static void menu(Canvas dst)
{
    /* Match the Config graph and paired row colours in cmpConfigDraw. */
    enum { CHARCOAL=0x2D2D2D, LEMON=0xFFFF81, PURPLE=0x553ADC };
    static const int levels[]={6,9,13,11,7,5,8,13,10,14,9};
    box(dst,(Rect){0,0,320,240},0,0xFFE319);
    for (int x=0;x<11;++x)
        for (int j=0;j<levels[x];++j)
            box(dst,(Rect){2+x*29,230-j*14,26,11},2,
                j==levels[x]-1 ? 0xFFFFAC : 0xFFF04B);

    static const char *const headings[]={"Config","GRAPHICS","CONTROLS","UI","GAMEPLAY","STEREO 3D"};
    int type=visible.mode==TOUCH_SYSTEM ? LCD_SYSTEM : LCD_CONFIG;
    for (int i=0;i<LCD_SYSTEM && visible.mode==TOUCH_CONFIG;++i)
        if (!strcmp(visible.title,headings[i])) type=i;
    if (visible.mode==TOUCH_FORECAST) type=LCD_WEATHER;
    int cx=14+lcd_rects[type][1]/2;
    display_word(dst,type,cx+2,23,3,PAPER);
    display_word(dst,type,cx,21,3,PURPLE);
    if (visible.mode==TOUCH_CONFIG || visible.mode==TOUCH_SYSTEM) {
        int back=highlighted==TOUCH_BACK;
        strip(dst,224,96,10,28,5,back ? PAPER : CHARCOAL);
        ring(dst,230,24,14,14,back ? PAPER : CHARCOAL);
        ring(dst,230,24,11,11,back ? CHARCOAL : GOLD);
        display_word(dst,LCD_B,230,24,0,back ? PAPER : CHARCOAL);
        display_word(dst,LCD_BACK,278,21,2,back ? CHARCOAL : PAPER);
    }
    for (int i=0; i<visible.count; ++i) {
        const TouchRow *row = visible.rows+i;
        Rect r=row_rect(&visible,i);
        int pressed=highlighted==i;
        int chosen=highlighted>=0 ? pressed : i==visible.selected;
        int cy=r.y+r.h/2, end=r.x+r.w;
        int info=row->kind==TOUCH_INFO;
        int link=row->kind==TOUCH_LINK || row->kind==TOUCH_DONE;
        int value=row->kind==TOUCH_VALUE;
        int split=end-(link ? 56 : value ? 145 : 103);
        unsigned fg=chosen ? PAPER : info ? 0x827B63 : 0x514934;
        unsigned bg=pressed ? 0xDE6103 : chosen ? CHARCOAL : LEMON;
        int h=r.h<32 ? r.h : 32;
        box(dst,(Rect){r.x,cy-h/2,r.w,h},h/2,bg);
        box(dst,(Rect){split,cy-h/2,end-split,h},h/2,CHARCOAL);
        if (chosen) {
            strip(dst,0,13,cy-5,11,1,ORANGE);
            arrow(dst,r.x+10,cy,1,5,GOLD);
        }
        if (link) {
            if (row->kind==TOUCH_DONE) {
                ring(dst,end-27,cy,9,2,PAPER);
                ring(dst,end-27,cy,4,4,GOLD);
            } else {
                arrow(dst,end-31,cy,1,5,ORANGE);
                arrow(dst,end-24,cy,1,5,chosen ? PAPER : GOLD);
            }
        } else if (value) {
            arrow(dst,end-126,cy,-1,6,GOLD);
            arrow(dst,end-19,cy,1,6,GOLD);
            label(dst,end-109,cy,74,18,1,PAPER,row->value);
        } else if (row->kind==TOUCH_SWITCH) {
            int on=!strcmp(row->value,"ON");
            int left=split+(on ? 3 : 51);
            box(dst,(Rect){left,cy-11,49,22},11,chosen ? PAPER : 0xFBA200);
            label(dst,split+3,cy,49,18,1,on ? CHARCOAL : 0xC6C1AE,"ON");
            label(dst,split+51,cy,49,18,1,on ? 0xC6C1AE : CHARCOAL,"OFF");
        } else {
            label(dst,split+4,cy,end-split-8,18,1,GOLD,row->value);
        }
        label(dst,r.x+23,cy,split-r.x-26,visible.mode==TOUCH_SYSTEM ? 24 : 18,0,fg,row->label);
    }
}

int touch_ui_full_frame(void)
{
    return visible.mode==TOUCH_LOG || visible.mode==TOUCH_REPLIES || visible.mode==TOUCH_FIELD;
}

void touch_ui_render(uint8_t *bgr)
{
    switch (visible.mode) {
    case TOUCH_BATTLE:
    case TOUCH_LIST: battle(bgr); break;
    case TOUCH_CAMP: camp_menu(bgr); break;
    case TOUCH_FIELD: field_dashboard(bgr); break;
    case TOUCH_LOG:
    case TOUCH_REPLIES: log_render(bgr); break;
    case TOUCH_FORECAST:
    case TOUCH_SYSTEM:
    case TOUCH_CONFIG: menu(bgr); break;
    }
}
