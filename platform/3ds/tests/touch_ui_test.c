/* Exercise the native LCD layout, gesture ownership and Config bridge with
 * a guest RAM block. No console, emulator or game data is needed. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "p4pc/gmem.h"
#include "../touch_ui.c"
#include "../settings_3ds.c"
#include "../movie_aspect.h"

uint8_t *p4_guest_base;
void *p4_g2h_slow(uint32_t address) { if (!address) return NULL; abort(); }
uint32_t p4_h2g_slow(const void *p) { (void)p; abort(); }
int p4_3ds_take_config_press(void) { return 0; }
int p4_3ds_dialogue_smoothing_enabled(void) { return 1; }
int p4_3ds_free_camera_enabled(void) { return 0; }
static int movie_fill;
int p4_3ds_movie_fill(void) { return movie_fill; }
int p4_3ds_movie_fill_set(int value) { movie_fill=value; return 0; }
static int violet, stars, pyrite = 1;
int p4_3ds_pyrite_ui(void) { return pyrite; }
int p4_3ds_pyrite_ui_set(int value) { pyrite=value; return 0; }
int p4_3ds_violet_title(void) { return violet; }
int p4_3ds_violet_title_set(int value) { violet=value; return 0; }
int p4_3ds_free_camera_toggle(void) { abort(); }
int p4_3ds_dialogue_smoothing_set(int value) { abort(); }
int p4_3ds_stereo_adjust(P4StereoOption option, int direction) { abort(); }
int p4_3ds_stereo_option(P4StereoOption option) { return option == P4_STEREO_AUTO ? 1 : 100; }

static void tap(int x, int y)
{
    touch_ui_input(1,1,x,y);
    touch_ui_input(0,0,x,y);
}

static void paint(void)
{
    static uint8_t lcd[320 * 240 * 3];
    memset(lcd, 0, sizeof lcd);
    touch_ui_render(lcd);
    assert(memcmp(lcd, (uint8_t[320 * 240 * 3]){0}, sizeof lcd));
}

static void field_test(void)
{
    assert(p4_3ds_title_move(1,0x2000)==0);
    assert(p4_3ds_title_move(0,0x8000)==1);
    assert(p4_3ds_title_move(0,0x4000)==2);
    assert(p4_3ds_title_move(2,0x1000)==0);
    assert(touch_ui_title_hit(1,0,239) == 0);
    assert(touch_ui_title_hit(0,76,76) == 1);
    assert(touch_ui_title_hit(0,244,76) == 0);
    assert(touch_ui_title_hit(0,160,180) == 2);
    assert(touch_ui_title_hit(0,320,120) == -1);
    assert(touch_ui_title_hit(0,160,119) == -1);
    assert(touch_ui_title_hit(0,160,91) == -1);
}

static FILE *asset;
int vfs_open(const char *path,int writable)
{
    if(!getenv("LCD_TEST_DATA")) return -1;
    char name[512];
    snprintf(name,sizeof name,"%s/%s",getenv("LCD_TEST_DATA"),path);
    asset=fopen(name,"rb");
    assert(asset && !writable);
    return 1;
}
int vfs_read(int fd,void *dst,int n){return fread(dst,1,n,asset);}
long long vfs_seek(int fd,long long off,int whence){
    return fseek(asset,off,whence)?-1:ftell(asset);
}
int vfs_close(int fd){return fclose(asset);}
int16_t datCategoryRank(int16_t id){
    static const int16_t ranks[]={3,4,5,2,3};
    assert((unsigned)id<5);
    return ranks[id];
}
static void snapshot(const char *name)
{
    if(!getenv("LCD_TEST_DATA")) return;
    uint8_t lcd[320*240*3]={0};
    touch_ui_render(lcd);
    FILE *f=fopen(name,"wb");
    assert(f);
    fprintf(f,"P6\n320 240\n255\n");
    for(int y=0;y<240;y++)for(int x=0;x<320;x++)for(int c=2;c>=0;c--)
        fputc(lcd[(x*240+239-y)*3+c],f);
    fclose(f);
}
static int dungeon_field, test_field=6;
int citro3d_p4_current_field(void){return test_field;}
int FldMap_IsCurrentInEitherBand(void){return dungeon_field;}
int calGetMonthLength(int month){return month==4?30:31;}
int calGetWeekdayOfDay(int day){return (day+5)%7;}
int calHasDayEntry(int day){return calGetWeekdayOfDay(day)==0;}
int calGetPackedDayEntry(int day,int reference){
    static const int outlook[]={0x21,0x22,0x11,0x11,0x11,0};
    assert(day>reference && day<=reference+6);
    return outlook[day-reference-1];
}
static void dashboard_test(void)
{
    p4_guest_base=calloc(1,P4_GUEST_SIZE);
    assert(p4_guest_base);
    P4_G16(0x797b7a)=10;
    P4_G8(0x797b7c)=5;
    strcpy(P4_GPTR(char,0x7973b2),"Yu");
    strcpy(P4_GPTR(char,0x7973a0),"Narukami");
    P4_G8(0x7973ca)=23;
    P4_G32(0x76428c)=30*(18*3600+42*60+9);
    P4_G32(0x79b68c)=24680;
    P4_G32(0x8814ac)=0x70000;
    P4_G32(0x76453c)=0x40000;
    strcpy(P4_GPTR(char,0x40000+21),"Fool");
    P4_G8(0x60000+14+2)=1;
    P4_G32(0x764530)=0x50000;
    P4_G32(0x7644c4)=0x60000;
    P4_G16(0x797f8c)=1;
    P4_G16(0x797f8e)=1;
    P4_G8(0x797f90)=19;
    strcpy(P4_GPTR(char,0x50011),"Izanagi");
    assert(!p4_3ds_forecast_requested(42));
    assert(!p4_settings_native_field_request(42,0));
    assert(touch_ui_commit(0));
    assert(visible.mode==TOUCH_FIELD && visible.count==0);
    paint();
    assert(!dashboard.persona[0] && !dashboard.level && !dashboard.arcana_name[0]);
    assert(!strcmp(dashboard.name,"Yu Narukami"));
    assert(dashboard.month==4 && dashboard.day==11 && dashboard.weekday==1);
    assert(dashboard.forecast[0]==0x21 && dashboard.forecast[5]==0);
    snapshot("daily.ppm");
    /* Tap day 13 (Wed, row 2 col 3) to preview its forecast without opening menu. */
    tap(160,115);
    assert(!p4_3ds_forecast_requested(42));
    assert(!p4_3ds_menu_requested(42));
    assert(touch_ui_commit(0) && cal_preview==1);
    tap(281,220);
    assert(!p4_3ds_forecast_requested(99));
    assert(p4_3ds_forecast_requested(42));
    assert(!p4_3ds_menu_requested(42));
    touch_ui_field_config(42);
    touch_ui_commit(0);
    tap(80,224);
    assert(!p4_3ds_menu_requested(42));
    assert(p4_3ds_forecast_requested(42));
    pyrite=0;
    P4_G16(0x797b7a)=30;
    assert(!p4_3ds_forecast_requested(42));
    assert(touch_ui_commit(0) && dashboard.month==5 && dashboard.day==1);
    snapshot("daily-classic.ppm");
    pyrite=1;
    const int tv_fields[]={20,23,30,40,48,60};
    for(unsigned i=0;i<sizeof tv_fields/sizeof *tv_fields;i++){
        test_field=tv_fields[i];
        dungeon_field=test_field==60;
        pyrite=i&1;
        touch_ui_field_config(42);
        touch_ui_commit(0);
        assert(visible.page && !visible.count && touch_ui_full_frame());
        static uint8_t lcd[320*240*3];
        memset(lcd,0,sizeof lcd);
        touch_ui_render(lcd);
        for(unsigned j=0;j<sizeof lcd;j+=3)
            assert(lcd[j]==0x2b && lcd[j+1]==0x3c && lcd[j+2]==0x42);
        tap(100,100);
        assert(!p4_3ds_menu_requested(42));
        tap(100,220);
        assert(!p4_3ds_menu_requested(42) && !p4_3ds_forecast_requested(42));
        assert(!touch_ui_commit(0));
    }
    test_field=6;
    dungeon_field=0;
    touch_ui_field_config(42);
    assert(touch_ui_commit(0) && !visible.page && dashboard.month);
    touch_ui_commit(1);
    assert(!p4_3ds_forecast_touch(123));
    touch_ui_commit(0);
    paint();
    tap(200,120);
    assert(p4_3ds_forecast_touch(123));
    touch_ui_commit(1);
}
/* Synthesize the game's linked glyph runs, including changing glyph alpha. */
static void fake_run(uint32_t run,const char *s,int y)
{
    P4_G32(run+8)=y*8;
    P4_G32(run+28)=run+80;
    for(uint32_t g=run+80;*s;g+=44,s++){
        P4_G16(g)=*s==' '?0x83f6:*s;
        P4_G8(g+16)=255;
        P4_G32(g+40)=s[1]?g+44:0;
    }
}
static void log_test(void)
{
    uint32_t w=0x10000;
    void *win=P4_G2H(w);
    P4_G32(0x881808)=w;
    P4_G32(w+0x14)=0x11000;
    P4_G32(w+0x20)=0x12000;
    fake_run(0x12000,"> This is...?",0);
    char decoded[32];
    assert(lcd_text(0x12000,decoded,sizeof decoded,1)==13);
    assert(!strcmp(decoded,"> This is...?"));
    fake_run(0x11000,"Dojima",0);
    fake_run(0x12000,"Looks like I'll be home late again tonight.",0);
    P4_G8(0x12000+80+42*44+16)=0;
    p4_3ds_dialogue_window(0);
    touch_ui_commit(0);
    assert(visible.mode==TOUCH_LOG && !strchr(history[newest].text,'.'));
    P4_G8(0x12000+80+42*44+16)=255;
    p4_3ds_dialogue_window(0);
    assert(!touch_ui_commit(0) && entries==1);
    assert(!strcmp(history[newest].text,"Looks like I'll be home late again tonight."));
    fake_run(0x11000,"Nanako",0);
    fake_run(0x12000,"Okay. I'll save you some.",0);
    p4_3ds_dialogue_window(0);
    touch_ui_commit(0);
    fake_run(0x12000,"Big bro, what do you want for dinner?",0);
    P4_G16(w+0x2c)++;
    p4_3ds_dialogue_window(0);
    touch_ui_log_ready(0);
    touch_ui_commit(0);
    assert(entries==3 && log_ready);
    for(int i=1;i<=5;i++){
        p4_3ds_dialogue_window(0);
        touch_ui_log_ready(0);
        assert(touch_ui_commit(0)==(i<5));
        paint();
    }
    paint();
    /* At the left edge, the exposed sheets match the upper LCD. */
    static uint8_t lcd[320*240*3];
    touch_ui_render(lcd);
    assert(lcd[(239-4)*3+1]==((PANEL_YELLOW>>8)&255));
    assert(lcd[(239-5)*3+1]==((accent_tint[1]>>8)&255));
    assert(lcd[(239-24)*3+2]==255 && lcd[(239-25)*3+2]<255);
    static uint8_t idle[sizeof lcd];
    touch_ui_dialogue_gradient(idle);
    assert(!memcmp(idle,lcd,200*3));
    assert(idle[(160*240+120)*3+2]>idle[120*3+2]);
    snapshot("talk.ppm");
    tap(35,180);
    assert(touch_ui_log_tap(win)==1 && touch_ui_log_tap(win)==0);
    pyrite=0;
    p4_3ds_dialogue_window(0);
    touch_ui_log_ready(0);
    assert(touch_ui_commit(0) && !log_theme);
    touch_ui_render(lcd);
    for(int x=0;x<320;x++){
        const uint8_t *top=lcd+(x*240+239)*3;
        assert(top[0]==(ORANGE&255) && top[1]==((ORANGE>>8)&255) && top[2]==(ORANGE>>16));
    }
    snapshot("classic.ppm");
    pyrite=1;
    P4_G32(w+0x40)=0x16000;
    fake_run(0x16000,"Let's make curry.",0);
    fake_run(0x17000,"How about omelets?",30);
    fake_run(0x18000,"You pick.",60);
    P4_G32(0x16000+40)=0x17000;
    P4_G32(0x17000+40)=0x18000;
    p4_3ds_dialogue_window(0);
    P4_G16(w+0x4e)=2;
    assert(!touch_ui_reply_phase(0,11)); /* Mismatched text stays on GPU. */
    P4_G16(w+0x4e)=3;
    P4_G16(w+0x4a)=0xffff;
    for(int frame=0;frame<6;frame++){
        assert(touch_ui_reply_phase(0,11));
        touch_ui_commit(0);
        assert(visible.mode==TOUCH_REPLIES && visible.selected==0);
        tap(60,119);
        assert(touch_ui_reply_tap(win)==-1);
    }
    touch_ui_input(1,1,60,119);
    assert(touch_ui_reply_phase(0,12));
    touch_ui_commit(0);
    touch_ui_input(0,0,60,119);
    assert(touch_ui_reply_tap(win)==-1);
    P4_G16(w+0x4a)=1;
    assert(touch_ui_reply_phase(0,12));
    touch_ui_commit(0);
    assert(visible.mode==TOUCH_REPLIES);
    assert(!strcmp(answers[1],"How about omelets?"));
    paint();
    snapshot("replies.ppm");
    for(int i=0;i<3;i++){
        tap(60,119+45*i);
        assert(touch_ui_reply_tap(win)==i && touch_ui_reply_tap(win)==-1);
    }
    P4_G32(w+0x40)=0;
    assert(touch_ui_reply_phase(0,13));
    touch_ui_commit(0);
    assert(visible.mode==TOUCH_REPLIES && visible.selected==1);
    tap(60,119);
    assert(touch_ui_reply_tap(win)==-1);
    /* Advancing the message index while the old glyph list is still present
     * must not duplicate the previous line in history. */
    int before_entries=entries;
    P4_G16(w+0x2c)++;
    p4_3ds_dialogue_window(0);
    touch_ui_log_ready(0);
    touch_ui_commit(0);
    assert(entries==before_entries);
    for(int i=0;i<30;i++){
        char buf[32];
        snprintf(buf,sizeof buf,"History line %d",i);
        fake_run(0x12000,buf,0);
        P4_G16(w+0x2c)++;
        p4_3ds_dialogue_window(0);
        touch_ui_log_ready(0);
        touch_ui_commit(0);
    }
    paint();
    assert(entries==HISTORY && scroll_max>0);
    touch_ui_input(1,1,40,30);
    touch_ui_input(0,1,40,116);
    touch_ui_input(0,0,40,116);
    assert(!touch_ui_log_tap(win) && scroll_y>0);
    tap(55,130);
    assert(!touch_ui_log_tap(win) && !scroll_y);
    fake_run(0x12000,"This is a longer line that should wrap without clipping, even if it runs all the way to the sixth line. Please remember this when you go into town tomorrow. We should probably check the weather, too.",0);
    P4_G16(w+0x2c)++;
    p4_3ds_dialogue_window(0);
    touch_ui_commit(0);
    paint();
    snapshot("long.ppm");
    assert(!touch_ui_log_tap(win));
    fake_run(0x11000,"?",0);
    fake_run(0x12000,">",0);
    P4_G16(w+0x2c)++;
    p4_3ds_dialogue_window(0);
    touch_ui_commit(0);
    int narration=newest;
    fake_run(0x12000,"> Nanako is at a loss...",0);
    p4_3ds_dialogue_window(0);
    touch_ui_commit(0);
    assert(newest==narration && !history[newest].speaker[0]);
    assert(!strcmp(history[newest].text,"> Nanako is at a loss..."));
    fake_run(0x11000,"???",0);
    fake_run(0x12000,"Who are you?",0);
    P4_G16(w+0x2c)++;
    p4_3ds_dialogue_window(0);
    touch_ui_commit(0);
    assert(!strcmp(history[newest].speaker,"???"));
    P4_G32(0x12000+40)=0x12000;
    char malformed[300];
    assert(!lcd_text(0x12000,malformed,sizeof malformed,0));
    touch_ui_commit(1);
    assert(!visible.mode && touch_ui_log_tap(win)<0);
    touch_ui_field_config(42);
    touch_ui_commit(0);
    assert(!entries && visible.mode==TOUCH_FIELD);
    free(p4_guest_base);
    p4_guest_base=NULL;
}
static GLuint sheet = 42;
static int draws, enlarged, help, hud_draws;
GLuint citro3d_p4_hud_atlas(const uint8_t *coverage)
{
    assert(coverage == hud_rgba);
    return sheet ? 43 : 0;
}
GLuint citro3d_p4_camp_atlas(const uint8_t *coverage)
{
    assert(coverage == camp_coverage);
    return sheet;
}
void citro3d_p4_im2d_draw(GLenum mode, const P4Sky2Vertex *v, int32_t n,
                          const uint16_t *idx, int32_t ni, GLuint tex, const P4C3dDrawState *s)
{
    if (!tex || (tex==43 && v[0].u*256>=126 && v[0].v*128>=56)) {
        assert(n==(tex ? 4 : 6) && s->blend);
        ++stars;
        return;
    }
    if (tex==43) {
        assert(n==4 && v[0].x>0 && v[0].y>=-.5f && v[3].y<102);
        assert(v[0].u>=0 && v[0].v>=0 && v[3].u<=1 && v[3].v<=1);
        assert(v[0].a>0 && v[0].a<=255);
        assert(s->dst==GL_ONE_MINUS_SRC_ALPHA);
        ++hud_draws;
        return;
    }
    assert(tex == 42 && n == 4 && !idx && !ni && mode == GL_TRIANGLE_STRIP);
    assert(s->blend && s->src == GL_SRC_ALPHA && s->dst == GL_ONE_MINUS_SRC_ALPHA);
    assert(v[0].x > 0 && v[0].y > 0 && v[3].x < 640 && v[3].y < 448);
    assert(v[0].a > 0 && v[0].a <= 255);
    int id;
    for (id = 0; id < 24; ++id) {
        const uint8_t *r = camp_rects[id];
        if (v[0].u*256 != r[0] || v[0].v*256 != r[1]) continue;
        assert(v[3].u*256 == r[0]+r[2] && v[3].v*256 == r[1]+r[3]);
        assert(v[3].u <= 1 && v[3].v <= 1);
        break;
    }
    assert(id < 24);
    if (id >= 16) help = id - 16;
    else if (id >= 8) { assert(enlarged == -1); enlarged = id - 8; }
    ++draws;
}

static void title_hud_test(void)
{
    static uint8_t lcd[320*240*3];
    for (int i=-1; i<3; ++i) {
        box(lcd,(Rect){0,0,320,240},0,GOLD);
        touch_ui_title_render(lcd,i,i*55,255,0,255,2);
        if (i<0) continue;
        stars=0;
        p4_3ds_title_stars(15,i);
        assert(stars==13);
        for (int j=0; j<3; ++j) {
            Rect r=title_rows[j];
            int x=r.x+r.w/2, y=r.y+r.h/2+16;
            assert(touch_ui_title_hit(0,x,y)==j);
            assert(lcd[3*(x*240+239-y)]==((i==j ? GOLD : SKY_BLUE)&255));
        }
    }
    for (int i=0;i<7;++i) {
        hud_draws = 0;
        assert(p4_3ds_hud_date(12,31,i,i==0,0,255));
        assert(hud_draws==7);
    }
    assert(!p4_3ds_hud_date(13,1,1,0,0,255));
    hud_draws=0;
    for (int i=20;i<=28;++i) {
        assert(p4_3ds_hud_period(i,0,255) && p4_3ds_hud_period(i,4096,255));
    }
    assert(hud_draws==9 && !p4_3ds_hud_period(29,4096,255));
    hud_draws=0;
    pyrite=0;
    assert(!p4_3ds_hud_date(4,11,1,0,0,255));
    assert(!p4_3ds_hud_period(20,4096,255));
    assert(hud_draws==0);
    pyrite=1;
    sheet=0;
    assert(!p4_3ds_hud_date(4,11,1,0,0,255));
    assert(!p4_3ds_hud_period(20,4096,255));
    sheet=42;
}

static int layer_count, back_queue, front_queue;
static float face_y, name_y;
void PrimQueueBatchAlpha(void *colors,void *positions,float depth,int n,int type,int mode,
                         int16_t px,int16_t py,float rotation,float sx,float sy,void *queue)
{
    float (*points)[2]=positions;
    uint8_t (*rgba)[4]=colors;
    assert(type==4 && sx==1 && sy==1 && !px && !py && !rotation && !depth);
    for (int i=0;i<n;++i) {
        assert(points[i][0]>=0 && points[i][0]<=640);
        assert(points[i][1]>0 && points[i][1]<640);
        assert(rgba[i][3]==255);
    }
    if (queue==&back_queue) {
        assert(n==10 && mode==2 && layer_count<2);
        assert(points[8][1]>points[0][1]);
        if (layer_count==1) {
            assert(rgba[0][1]>rgba[8][1]);
            name_y=points[2][1];
        }
    } else {
        assert(queue==&front_queue && n==42 && mode==1);
        assert(!memcmp(points[19],points[20],sizeof points[0]));
        assert(!memcmp(points[21],points[22],sizeof points[0]));
        assert(rgba[9][0]>rgba[0][0] && rgba[9][0]>rgba[8][0]);
        face_y=points[4][1];
    }
    ++layer_count;
}

static void dialogue_test(void)
{
    for (int closing=0; closing<=1; ++closing) {
        float previous=closing ? 0 : 640;
        for (int i=1;i<=(closing ? 11 : 13);++i) {
            layer_count=0;
            p4_3ds_dialogue_panel(i,closing,&back_queue,&front_queue);
            assert(layer_count>=1 && layer_count<=3);
            assert(closing ? face_y>=previous : face_y<=previous);
            previous=face_y;
        }
        if (closing) assert(layer_count==1 && face_y>=448);
        else assert(layer_count==3 && name_y<302 && face_y>328 && face_y<339);
    }
}

static void battle_test(void)
{
    const int codes[] = {5,6,2,1};
    for (int i=0;i<8;i++) {
        p4_3ds_battle_show(73,i,255);
        touch_ui_commit(0);
        paint();
        int x=80+160*(i/4), y=62+49*(i%4);
        tap(x,y);
        assert(p4_3ds_battle_command(72)==TOUCH_MISS);
        assert(p4_3ds_battle_command(73)==i);
        assert(p4_3ds_battle_command(73)==TOUCH_MISS);
        p4_3ds_battle_show(73,i,255^(1<<i));
        touch_ui_commit(0);
        tap(x,y);
        assert(p4_3ds_battle_command(73)==TOUCH_MISS);
    }
    touch_ui_input(1,1,80,62);
    p4_3ds_battle_list(74,1,5);
    touch_ui_commit(0);
    touch_ui_input(0,0,80,62);
    assert(!p4_3ds_battle_list(74,1,5));
    paint();
    tap(160,134);
    assert(!p4_3ds_battle_list(74,1,5));
    for (int i=0;i<4;i++) {
        tap(80+160*(i/2),86+97*(i%2));
        assert(p4_3ds_battle_list(74,1,5)==codes[i]);
        assert(!p4_3ds_battle_list(74,1,5));
    }
    touch_ui_commit(1);
    tap(80,86);
    assert(!p4_3ds_battle_list(74,1,5));
    touch_ui_commit(1);
}

static void camp_test(void)
{
    uint32_t ids[] = {0,1,2,3,4,5,6};
    for (int count = 7; count >= 6; --count) {
        ids[count-1] = 6;
        p4_3ds_camp_begin(1);
        assert(p4_3ds_camp_touch(1,0,count,ids,0) == TOUCH_MISS);
        touch_ui_commit(0);
        assert(visible.count == count+1);
        assert(!strcmp(visible.rows[count-1].label,"Quest"));
        assert(!strcmp(visible.rows[count].label,"System"));
        for (int i=0; i<=count; ++i) {
            Rect r = row_rect(&visible,i);
            const int command = i == count ? 6 : i == count-1 ? 7 : i;
            assert(r.y >= 0 && r.y+r.h <= 240);
            assert(hit_test(&visible,r.x,r.y).row == i);
            assert(hit_test(&visible,r.x+r.w-1,r.y+r.h-1).row == i);
            touch_ui_input(1,1,r.x+60,r.y+8);
            assert(p4_3ds_camp_touch(1,0,count,ids,1) == TOUCH_MISS);
            draws=0; help=enlarged=-1;
            assert(p4_3ds_camp_draw((int32_t *)ids,count,0,1,42,255));
            assert(draws == count+2 && enlarged == command && help == command);
            touch_ui_commit(0);
            assert(highlighted == i);
            paint();
            touch_ui_input(0,0,r.x+60,r.y+8);
            assert(p4_3ds_camp_touch(1,0,count,ids,1) == i);
            int physical = p4_3ds_camp_select(i,count);
            assert(physical == (i == count ? i-1 : i));
            assert(p4_3ds_camp_cursor(physical,count) == i);
            draws=0; help=enlarged=-1;
            assert(p4_3ds_camp_draw((int32_t *)ids,count,physical,2,1,255));
            assert(draws == count+2 && enlarged == command && help == command);
            touch_ui_commit(0);
            assert(visible.selected == i);
            paint();
        }
        tap(315,210);
        assert(p4_3ds_camp_touch(1,count,count,ids,1) == TOUCH_BACK);
        tap(80,100);
        assert(p4_3ds_camp_touch(1,count,count,ids,0) == TOUCH_MISS);
        draws=0;
        assert(p4_3ds_camp_draw((int32_t *)ids,count,0,0,1,255) && !draws);
        assert(p4_3ds_camp_draw((int32_t *)ids,count,0,3,5,0) && !draws);
        sheet=0;
        assert(!p4_3ds_camp_draw((int32_t *)ids,count,0,1,20,255));
        sheet=42;
        p4_3ds_camp_select(count,count);
        p4_3ds_camp_enter_system(2);
        assert(p4_3ds_system_touch(2,0) == TOUCH_MISS);
        p4_3ds_camp_select(count-1,count);
        p4_3ds_camp_enter_system(2);
        assert(p4_3ds_system_touch(3,0) == TOUCH_MISS);
        assert(p4_3ds_system_touch(2,0) == 0);
        assert(p4_3ds_system_touch(2,0) == TOUCH_MISS);
        tap(80,100); /* cannot carry across a change in the unlocked commands */
    }
    touch_ui_input(1,1,100,60);
    p4_3ds_system_touch(1,0);
    touch_ui_commit(0);
    touch_ui_input(0,0,100,60);
    assert(p4_3ds_system_touch(1,0) == TOUCH_MISS);
    tap(120,140);
    assert(p4_3ds_system_touch(1,0) == 1);
    tap(282,20);
    assert(p4_3ds_system_touch(1,0) == TOUCH_BACK);
    paint();
}

static void config_test(void)
{
    p4_guest_base = calloc(1,0x680000);
    assert(p4_guest_base);
    storage_address = 0x30000;
    owner = 0x24000;
    for (int i=0;i<7;++i) {
        P4_G32(0x64D230u+4u*i)=0x50000+i*32;
        strcpy(P4_GPTR(char,0x50000+i*32), i == 6 ? "CONFIRM" : "CAMERA REVERSE");
    }
    for (int page = 0; page <= STEREO; ++page) {
        if (page == P4_SETTINGS_NATIVE_CONTROL_LIST) continue;
        p4_settings_native_view(owner,page,0);
        p4_settings_native_state(owner, 1);
        touch_ui_commit(0);
        assert(visible.count == pages[page].count && visible.page == page);
        paint();
        P4SettingsNativeState *s = &config()->state;
        for (int i=0; i<s->count; ++i) {
            Rect r = row_rect(&visible,i);
            for (int dir=-1; dir<=1; ++dir) {
                int value = visible.rows[i].kind == TOUCH_VALUE;
                int toggle = visible.rows[i].kind == TOUCH_SWITCH;
                tap(dir < 0 ? (toggle ? 231 : 184) : dir > 0 ? 290 : 90, r.y + r.h/2);
                p4_3ds_config_touch(owner);
                assert(s->touchRow == i && s->direction == (value || toggle ? dir : 0));
                assert(s->activate == (visible.rows[i].kind != TOUCH_INFO && (!value || dir)));
                s->touchRow = -1;
            }
        }
        if (page==GRAPHICS) {
            assert(visible.count==3 && !strcmp(visible.rows[2].value,"16:9"));
            P4DisplayMode initial=config()->display_mode;
            for(int direction=1;direction>=-1;direction-=2){
                Rect movie=row_rect(&visible,2);
                tap(direction>0 ? 290 : 184,movie.y+movie.h/2);
                p4_3ds_config_touch(owner);
                assert(s->activate && s->touchRow==2 && s->direction==direction);
                p4_settings_native_activate(2,s->direction);
                p4_settings_native_state(owner,1);
                assert(touch_ui_commit(0));
                assert(!strcmp(visible.rows[2].value,direction>0?"5:3":"16:9"));
                assert(config()->display_mode==initial);
                s->touchRow=-1;
            }
        }
        if (page==UI) {
            assert(pyrite && s->rows[3].index==PYRITE_UI && s->rows[3].boolean);
            Rect ui = row_rect(&visible,3);
            tap(281,ui.y+ui.h/2);
            p4_3ds_config_touch(owner);
            assert(s->touchRow==3 && s->activate && s->direction==1);
            p4_settings_native_activate(3,s->direction);
            assert(!pyrite && !s->rows[3].boolean);
            s->touchRow=-1;
            s->activate=0;
            p4_3ds_config_touch(owner);
            assert(s->direction==0 && s->touchRow==-1);
            p4_settings_native_activate(3,s->direction);
            assert(pyrite && s->rows[3].boolean);
            assert(!violet && s->rows[2].index==VIOLET_TITLE);
            p4_settings_native_activate(2,0);
            assert(violet && s->rows[2].boolean);
            p4_settings_native_activate(2,0);
            assert(!violet && !s->rows[2].boolean);
        }
        tap(255,17);
        p4_3ds_config_touch(owner);
        assert(s->back);
        s->back = 0;
    }
    free(p4_guest_base);
}

static void movie_test(void)
{
    assert(p4_3ds_movie_source("DATA/SFD/P4CT004.SFD",0)==MOVIE_FULL_448);
    assert(p4_3ds_movie_source("DATA/SFD/P4CT004.SFD",1)==MOVIE_PADDED_448);
    assert(p4_3ds_movie_source("P3CTOP.SFD",0)==MOVIE_PADDED_368);
    P4Sky2Vertex src[4]={{0}},dst[4];
    for(int i=0;i<4;i++){
        src[i].x=i&2?640:0;
        src[i].y=i&1?448:0;
        src[i].u=i&2?641.f/1024:0;
        src[i].v=i&1?449.f/512:0;
        src[i].a=73;
    }
    for(int layout=MOVIE_PADDED_448;layout<=MOVIE_FULL_448;layout++){
        for(int fill=0;fill<=1;fill++){
            p4_3ds_movie_quad(dst,src,fill,layout);
            assert(dst[0].u*1024==(fill?20:0) && dst[3].u*1024==(fill?620:640));
            assert(dst[0].x==0 && dst[3].x==640 && dst[3].a==73);
            assert(src[3].v*512==449 && src[3].u*1024==641);
            int lines=layout==MOVIE_PADDED_368?368:448;
            assert((dst[0].v+dst[3].v)*512==lines);
            float picture=layout==MOVIE_FULL_448?448:360;
            float pixels=(dst[3].y-dst[0].y)*240/448*picture/((dst[3].v-dst[0].v)*512);
            assert(pixels==(fill?240:225));
        }
    }
}

int main(void)
{
    movie_test();
    title_hud_test();
    field_test();
    dashboard_test();
    log_test();
    dialogue_test();
    battle_test();
    camp_test();
    config_test();
    puts("Title, HUD, LCD ownership, hit regions, gestures, dialogue, field, battle commands and lists, Camp, System and all Config pages passed.");
}
