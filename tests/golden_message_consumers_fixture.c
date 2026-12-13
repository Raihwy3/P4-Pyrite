#include "p4pc/game_items.h"
#include "p4pc/game_items_native.h"
#include "p4pc/game_skills_native.h"
#include "p4pc/game_text_native.h"
#include "p4pc/golden_message_native.h"
#include "p4pc/game_mode.h"
#include "p4pc/guest.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <setjmp.h>
#include <string.h>
typedef int32_t s32;
typedef uint32_t u32;
typedef int16_t s16;
typedef float f32;
static P4GameMode mode;
static unsigned count=608,draws,skill_streams,item_streams,queued,bank_indices;
static unsigned direct_item_draws,direct_item_pairs;
static jmp_buf escape;
static char reason[256];
static int32_t selected;
static uint32_t expected;
s32 D_0063F2C8[1]={7};
s32 D_0063F2C0[1]={7},D_0063F2B0[8],D_0063F2F0[6],D_0063F310[9];
uint8_t *p4_guest_base;
P4GameMode p4_game_mode(void) { return mode; }
uint32_t p4_h2g_slow(const void *p) { (void)p; abort(); }
int p4_guest_asset_buffer_contains(const void *p,size_t n) { (void)p; (void)n; abort(); }
_Noreturn void p4_package_boot_runtime_failed(const char *message)
{ snprintf(reason,sizeof reason,"%s",message); longjmp(escape,1); }
s32 itfMesWindowRecordCount(s32 handle) { assert(handle==7); return (s32)count; }
s32 itfMesWindowDrawEntry(float x,float y,float depth,s32 color,s32 font,s32 effect,s32 flags,s32 handle,s32 id)
{
    assert(x==10 && y==20 && depth==19 && color==123 && font==1 && effect==8 && flags==1 && handle==7);
    ++draws; selected=id; return 0;
}
uint32_t p4_game_skill_description(uint32_t id) { assert(id==expected); ++skill_streams; return 99; }
static _Noreturn void source_refuse(uint32_t id,const char *kind,int error)
{ (void)id; (void)kind; (void)error; abort(); }
void p4_game_tables_text_draw(uint32_t stream,float x,float y,float depth,uint32_t color,uint32_t style,uint32_t effect,uint32_t flags,uint32_t multiline)
{
    assert((stream==99 || stream==88) && x==10 && y==20 && depth==19 && color==123 && style==1 && effect==8 && flags==1 && multiline==1);
    if(stream==88) ++direct_item_draws; else ++draws;
}
uint32_t p4_game_tables_items_native_description(uint32_t id) { assert(id==expected); ++item_streams; return 88; }
int64_t datItemBankOffset(int16_t id) { assert((uint16_t)id==expected); ++bank_indices; return id+3; }
void fclMesWindowDraw(int32_t index,int32_t color,int32_t font,int32_t effect,int32_t table,int32_t list,float x,float y,float depth)
{ assert(index==(int32_t)expected+3 && color==123 && font==1 && effect==8 && table==4 && list==2 && x==10 && y==20 && depth==19); ++queued; }
void p4_game_tables_text_queue(uint32_t stream,float x,float y,float depth,uint32_t color,uint32_t style,uint32_t effect,uint32_t flags,uint32_t multiline,uint32_t queue)
{ assert(stream==88 && x==10 && y==20 && depth==19 && color==123 && style==1 && effect==8 && flags==1 && multiline==1 && queue==0x00793ee0); ++queued; }
void p4_game_tables_text_draw_pair(uint32_t stream,float x,float y,float depth,uint32_t color,uint32_t style,uint32_t effect,uint32_t flags,uint32_t multiline,int32_t bank,int32_t record)
{ assert(stream==88 && x==10 && y==20 && depth==19 && color==123 && style==1 && effect==8 && flags==1 && multiline==1 && bank==7 && record==3); ++direct_item_pairs; }
int32_t datItemCount(int16_t id) { (void)id; assert(mode==P4_GAME_MODE_PS2); return 0; }
uint32_t datEntryGetFlags(int16_t id) { (void)id; assert(mode==P4_GAME_MODE_PS2); return 0; }
uint32_t datEntryGetKind(int16_t id) { (void)id; assert(mode==P4_GAME_MODE_PS2); return 0; }
int32_t itfMesWindowDrawPair(float x,float y,float depth,int32_t color,int32_t font,int32_t effect,int32_t flags,int32_t bank,int32_t record,int32_t second_bank,int32_t second_record)
{ (void)x; (void)y; (void)depth; (void)color; (void)font; (void)effect; (void)flags; (void)bank; (void)record; (void)second_bank; (void)second_record; abort(); }
/*@@CONSUMERS@@*/
int main(void)
{
    mode=P4_GAME_MODE_PS2;
    itfMesWindowDrawDefaultEntry(10,20,19,123,1,8,608);
    assert(draws==1 && selected==608);
    expected=576;
    assert(p4_game_skill_draw_description(expected,10,20,19,123,1,8,1)==1 && skill_streams==1 && draws==2);
    expected=2000;
    p4_game_tables_items_queue_description((int16_t)expected,123,1,8,4,2,10,20,19);
    assert(queued==1 && item_streams==1 && !bank_indices);
    mode=P4_GAME_MODE_GOLDEN;
    for(uint32_t id=0;id<624;++id) {
        unsigned before=draws;
        uint32_t raw=id<440?id:id<576?id+32:id<608?id-136:id;
        assert(!p4_game_skill_draw_description(id,10,20,19,123,1,8,1));
        itfMesWindowDrawDefaultEntry(10,20,19,123,1,8,(int32_t)id);
        assert(draws==before+(raw<608));
        if(raw<608) assert(selected==(int32_t)raw);
    }
    assert(skill_streams==1);
    unsigned before=draws; count=0;
    itfMesWindowDrawDefaultEntry(10,20,19,123,1,8,0); assert(draws==before);
    expected=10; p4_game_tables_items_queue_description((int16_t)expected,123,1,8,4,2,10,20,19);
    expected=2000; p4_game_tables_items_queue_description((int16_t)expected,123,1,8,4,2,10,20,19);
    assert(queued==3 && item_streams==1 && bank_indices==2);
    mode=P4_GAME_MODE_PS2; count=608; expected=2000;
    fclMesWindowDrawItemEntry(10,20,19,123,1,8,1,0,2000);
    fclMesWindowDrawItemEntry(10,20,19,123,1,8,1,1,(3<<16)|2000);
    fclMesWindowDrawItemCategory(19,2000,10,20,123,1,8);
    assert(direct_item_draws==2 && direct_item_pairs==1 && item_streams==4);
    mode=P4_GAME_MODE_GOLDEN;
    for(int id_index=0;id_index<2;++id_index) {
        int id=id_index?2000:10;
        for(int kind=0;kind<9;++kind) {
            if(!setjmp(escape)) { fclMesWindowDrawItemEntry(10,20,19,123,1,8,1,kind,id); assert(!"unbound item bank admitted"); }
            assert(strstr(reason,"pending:BMD-Q0-native-window") && strstr(reason,"fclMesWindowDrawItemEntry:bank-unbound"));
        }
        if(!setjmp(escape)) { fclMesWindowDrawItemCategory(19,(int16_t)id,10,20,123,1,8); assert(!"unbound category bank admitted"); }
        assert(strstr(reason,"pending:BMD-Q0-native-window") && strstr(reason,"fclMesWindowDrawItemCategory:bank-unbound"));
    }
    assert(direct_item_draws==2 && direct_item_pairs==1 && item_streams==4 && bank_indices==2 && queued==3);
    puts("golden_message_consumers: passed"); return 0;
}
