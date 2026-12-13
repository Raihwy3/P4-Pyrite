#include "p4pc/game_items_native.h"
#include "p4pc/golden_icons_native.h"
#include "p4pc/game_mode.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
typedef int32_t s32;
typedef uint32_t u32;
typedef int16_t s16;
typedef uint16_t u16;
typedef uint8_t u8;
typedef int64_t s64;
typedef struct PersonaRenderRecord { u16 category, id; u8 level; } PersonaRenderRecord;
typedef float f32;
typedef struct Vec2f { float x, y; } Vec2f;
static P4GameMode mode;
static uint32_t flags, expected_item;
static unsigned golden, retail, authored, used;
static void *active_ui;
static unsigned badge_native, badge_retail, level_digits, persona_icons, width_reads;
static int testing_badge;
static uint8_t arcana=24;
static char assertion_file;
#define D_005E4868 (&assertion_file)
void kAssertFail(const void *file,int line) { (void)file; (void)line; abort(); }
uint8_t datPersonaGetArcana(uint16_t id) { assert(id==77); return arcana; }
float sdkSpriteEntryWidth(int resource,int sprite)
{ assert(resource==101 && sprite==0x20+arcana); ++width_reads; return 100; }
int p4_golden_icon_native_arcana(uint32_t value,float x,float y,float depth,uint32_t opacity)
{ assert(value==arcana && x==80 && y==6 && depth==19 && opacity==128); ++badge_native; return 1; }
void shdPersonaDrawLevelDigits(s64 pos,float depth,s32 color,u8 level,s32 resource)
{ (void)pos; assert(depth==19 && (u32)color==0x80ffffff && level==9 && resource==303); ++level_digits; }
P4GameMode p4_game_mode(void) { return mode; }
uint32_t datEntryGetFlags(int16_t item) { assert((uint16_t)item==expected_item); return flags; }
_Noreturn void p4_game_tables_items_native_refuse(int result) { (void)result; abort(); }
int32_t p4_game_tables_items_native_icon_anchor(uint32_t id)
{ assert(mode==P4_GAME_MODE_PS2); return id==2001 ? 10 : -1; }
static void use_item(uint32_t item) { assert(item==expected_item); ++used; }
uint32_t p4_game_tables_items_ui_item(const void *ui,uint32_t item)
{ assert(ui==active_ui && item==expected_item); return 7; }
static void draw_resource_icon(uint32_t token,float x,float y,float depth,uint32_t rgba,float sy)
{ assert(token==7 && x==10 && y==20 && depth==19 && rgba==0xef402010 && sy==1); ++authored; }
int p4_golden_icon_native_item(uint32_t item,float x,float y,float depth,uint32_t rgba,float sy)
{ assert(item==expected_item && x==10 && y==20 && depth==19 && rgba==0xef402010 && sy==1); ++golden; return 1; }
void sdkSpriteDrawOnceTinted(s32 parent,s32 resource,s32 sprite,float x,float y,
    uint8_t subtract,uint8_t red,uint8_t green,uint8_t blue,float depth,s32 states)
{
    if(testing_badge) {
        assert(parent==0 && depth==19 && states==0 && subtract==127);
        assert(red==255 && green==255 && blue==255);
        if(sprite==0x2a) { assert(resource==303 && x==53 && y==43); ++persona_icons; }
        else { assert(resource==101 && sprite==0x20+arcana && x==30 && y==6); ++badge_retail; }
        return;
    }
    assert(parent==0 && resource==101 && sprite==0x14 && x==10 && y==20 && subtract==239);
    assert(red==16 && green==32 && blue==64 && depth==19 && states==0); ++retail;
}
/*@@CONSUMERS@@*/
int main(void)
{
    Vec2f pos={10,20}; expected_item=10; flags=0x81;
    datEntryDrawFlagIcon(pos,19,0x10402010,10,101,202);
    assert(retail==1 && !golden && !authored);
    expected_item=2000;
    datEntryDrawFlagIcon(pos,19,0x10402010,2000,101,202);
    assert(retail==1 && !golden && authored==1 && used==1);
    expected_item=10;
    datEntryDrawFlagIcon(pos,19,0x10402010,2001,101,202);
    assert(retail==2 && !golden && authored==1 && used==1);
    expected_item=2000;
    mode=P4_GAME_MODE_GOLDEN;
    datEntryDrawFlagIcon(pos,19,0x10402010,2000,101,202);
    expected_item=10;
    datEntryDrawFlagIcon(pos,19,0x10402010,10,101,202);
    p4_game_tables_items_native_draw_icon(10,10,20,19,0xef402010,1);
    assert(golden==3 && retail==2 && authored==1 && used==1);
    testing_badge=1; mode=P4_GAME_MODE_PS2;
    PersonaRenderRecord record={0,77,9}; s32 resources[3]={101,202,303};
    shdPersonaDrawArcanaBadge(0,19,128,(u8 *)&record,resources);
    assert(width_reads==1 && badge_retail==1 && !badge_native && persona_icons==1 && level_digits==1);
    mode=P4_GAME_MODE_GOLDEN;
    shdPersonaDrawArcanaBadge(0,19,128,(u8 *)&record,resources);
    assert(width_reads==1 && badge_retail==1 && badge_native==1 && persona_icons==2 && level_digits==2);
    puts("golden_icons_consumer: passed"); return 0;
}
