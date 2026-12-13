#include "p4pc/golden_message_native.h"
#include "p4pc/game_mode.h"
#include "p4pc/guest.h"
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

static uint8_t arena[512];
uint8_t *p4_guest_base=arena;
static P4GameMode mode;
static jmp_buf escape;
static char reason[256];
static unsigned reads;
P4GameMode p4_game_mode(void) { return mode; }
uint32_t p4_h2g_slow(const void *p) { (void)p; assert(!"unexpected guest conversion"); return 0; }
int p4_guest_asset_buffer_contains(const void *p,size_t size)
{
    ++reads;
    uintptr_t start=(uintptr_t)p,base=(uintptr_t)arena;
    return start>=base && start-base<=sizeof arena && size<=sizeof arena-(start-base);
}
_Noreturn void p4_package_boot_runtime_failed(const char *message)
{
    snprintf(reason,sizeof reason,"%s",message); longjmp(escape,1);
}
static void w16(uint8_t *p,uint16_t value) { p[0]=(uint8_t)value; p[1]=(uint8_t)(value>>8); }
static void w32(uint8_t *p,uint32_t value) { w16(p,(uint16_t)value); w16(p+2,(uint16_t)(value>>16)); }
static uint8_t *record(unsigned kind,unsigned count)
{
    memset(arena,0,sizeof arena);
    uint8_t *b=arena+32;
    b[0]=7; memcpy(b+8,"MSG1",4); w32(b+4,256); w32(b+24,1); w16(b+30,2);
    w32(b+32,kind); w32(b+36,32); memcpy(b+64,"native witness",14);
    if(kind) { w16(b+90,(uint16_t)count); w32(b+96,72); w32(b+100,2); b[104]='A'; }
    else { w16(b+88,(uint16_t)count); w16(b+90,65535); w32(b+92,68); w32(b+96,2); b[100]='A'; }
    return b;
}
static void expect(const void *b,int32_t id,const char *error)
{
    reason[0]=0;
    if(!setjmp(escape)) { (void)p4_golden_message_native_require(b,id,"witness"); assert(!"expected refusal"); }
    assert(strstr(reason,error)); assert(strstr(reason,"consumer=witness"));
    char message[40]; snprintf(message,sizeof message,"message=%u",(uint32_t)id);
    assert(strstr(reason,message));
}
int main(void)
{
    mode=P4_GAME_MODE_PS2;
    assert(!p4_golden_message_native_require((void *)(uintptr_t)1,-1,"PS2"));
    p4_golden_font_native_require("PS2");
    p4_golden_message_native_unbound_require("PS2");
    assert(p4_golden_skill_help_index(608,0)==608 && !reads);
    assert(!p4_golden_message_native_row_require((void *)(uintptr_t)1,(void *)(uintptr_t)2,"PS2") && !reads);
    mode=P4_GAME_MODE_GOLDEN;
    uint8_t *b=record(0,0); assert(!p4_golden_message_native_require(b,0,"empty"));
    assert(!p4_golden_message_native_row_require(b,b+64,"empty-row"));
    if(!setjmp(escape)) { p4_golden_message_native_row_require(b,b+65,"foreign-row"); assert(!"unowned dialog admitted"); }
    assert(strstr(reason,"message.dialog-owner"));
    b=record(0,1);
    /* Stage A: a valid dialog is admitted to the PS2 window engine (1 = draw), a selection too, with or without controls. */
    assert(p4_golden_message_native_row_require(b,b+64,"owned-row")==1);
    assert(p4_golden_message_native_require(record(0,1),0,"witness")==1);
    assert(p4_golden_message_native_require(record(1,1),0,"witness")==1);
    b=record(1,1); b[104]=0xf1; b[105]=0x21; w32(b+100,3);
    assert(p4_golden_message_native_require(b,0,"witness")==1); /* a page stop has a PS2 handler */
    b=record(0,1); b[100]=0xf1; b[101]=0x10; w32(b+96,3);
    expect(b,0,"pending:BMD-F110:ps2-dispatch-assert"); /* a selector above its group's count asserts in the PS2 dispatcher: refused by name */
    b=record(0,1); b[100]=0xf5; b[101]=0xc1; memset(b+102,0xf6,8); b[110]='A'; w32(b+96,12);
    assert(p4_golden_message_native_require(b,0,"witness")==1); /* F5 C1 (group 6) is neutral: admitted, skipped at dispatch */
    b=record(0,1); b[100]=0xf2; b[101]=1; b[102]=6; b[103]=0xf6; b[104]='A'; w32(b+96,6);
    expect(b,0,"pending:BMD-F201:operand-domain"); /* palette 5 is outside 0..3 */
    b=record(0,1); b[100]=0xf1; b[101]=0x25; b[102]='A'; w32(b+96,4);
    expect(b,0,"pending:BMD-F125:copy-line"); /* no LF within 0x80 bytes */
    b=record(0,1); b[100]=0xf1; b[101]=0x25; b[102]='A'; b[103]=10; b[104]='B'; w32(b+96,6);
    assert(p4_golden_message_native_require(b,0,"witness")==1);
    b=record(0,1); b[100]=0x80; b[101]=0x41; w32(b+96,4);
    expect(b,0,"pending:BMD-glyph-"); /* a pair whose glyph index is 504 or above cannot be drawn by the adapter font */
    b=record(0,1); b[100]=0xf2; b[101]=5; b[102]=0; b[103]=0xf6; b[104]='A'; w32(b+96,6);
    assert(p4_golden_message_native_require(b,0,"witness")==1);
    /* The control table of the PS2 interpreter (0x63BA00): populated slots only. */
    assert(p4_golden_text_control_has_ps2_handler(0xf121) && p4_golden_text_control_has_ps2_handler(0xf141));
    assert(p4_golden_text_control_has_ps2_handler(0xf204) && p4_golden_text_control_has_ps2_handler(0xf561) && p4_golden_text_control_has_ps2_handler(0xf689));
    assert(p4_golden_text_control_has_ps2_handler(0xf5a7) && p4_golden_text_control_has_ps2_handler(0xf5ad) && !p4_golden_text_control_has_ps2_handler(0xf5ae)); /* group 5 ends at slot 13 */
    assert(!p4_golden_text_control_has_ps2_handler(0xf208) && !p4_golden_text_control_has_ps2_handler(0xf10a) && !p4_golden_text_control_has_ps2_handler(0xf1c1) &&
           !p4_golden_text_control_has_ps2_handler(0xf5c1) && !p4_golden_text_control_has_ps2_handler(0xf420) && !p4_golden_text_control_has_ps2_handler(0xf63c) &&
           !p4_golden_text_control_has_ps2_handler(0xf0f1) && !p4_golden_text_control_has_ps2_handler(0xf562) && !p4_golden_text_control_has_ps2_handler(0xf41f));
    static const uint8_t kind5[2]={6,0xff}, kind1[2]={2,0xff};
    mode=P4_GAME_MODE_PS2; assert(!p4_golden_text_control_skipped(0xf5c1,kind5));
    mode=P4_GAME_MODE_GOLDEN; assert(p4_golden_text_control_skipped(0xf5c1,kind5) && !p4_golden_text_control_skipped(0xf121,kind5));
    assert(p4_golden_text_control_skipped(0xf561,kind5) && !p4_golden_text_control_skipped(0xf561,kind1) && p4_golden_text_control_skipped(0xf388,kind1) && p4_golden_text_control_skipped(0xf10a,kind1));
    expect(NULL,0,"message.header-span");
    expect(arena+sizeof arena-16,0,"message.header-span");
    b=record(0,1); w32(b+4,P4_GUEST_SIZE); expect(b,0,"message.declared-span");
    expect(record(0,1),1,"message.dialog-index");
    expect(record(0,1),-1,"message.dialog-index");
    for(uint32_t id=0;id<624;++id) {
        uint32_t raw=id<440?id:id<576?id+32:id<608?id-136:id;
        assert(p4_golden_skill_help_index(id,624)==(int32_t)raw);
        assert(p4_golden_skill_help_index(id,608)==(raw<608?(int32_t)raw:-1));
    }
    assert(p4_golden_skill_help_index(607,472)==471);
    assert(p4_golden_skill_help_index(440,472)==-1);
    assert(p4_golden_skill_help_index(0,0)==-1);
    if(!setjmp(escape)) { p4_golden_skill_help_index(624,608); assert(!"invalid skill accepted"); }
    assert(strstr(reason,"message.skill-index"));
    if(!setjmp(escape)) { p4_golden_font_native_require("raw-name"); assert(!"PS2 glyph cache admitted"); }
    assert(strstr(reason,"pending:BMD-T0-native-font-binding") && strstr(reason,"consumer=raw-name"));
    if(!setjmp(escape)) { p4_golden_message_native_unbound_require("unbound-item"); assert(!"unbound bank admitted"); }
    assert(strstr(reason,"pending:BMD-Q0-native-window") && strstr(reason,"consumer=unbound-item"));
    puts("golden_message_native: passed"); return 0;
}
