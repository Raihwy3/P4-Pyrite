/* Synthetic renderer recorder: production selectors, logical/physical geometry,
 * resource ownership, opacity/depth and strict PS2 isolation. No game payload. */
#include "p4pc/golden_icons_native.h"
#include "p4pc/golden_atlas.h"
#include "p4pc/mod_resources_boot.h"
#include "../src/platform/golden/golden_icons.h"
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

static P4GameMode mode;
static unsigned queries, draws, pins, releases, flag_reads;
static uint32_t flags;
static int fail_draw, bad_owner;
static P4ResourceImage image;
static float expected_scale_y=1.0f;
static int badge, special, expected_sprite;
static unsigned special_reads;
static char resource_generation;
static jmp_buf refused;
static const char *reason;
P4GameMode p4_game_mode(void) { return mode; }
uint32_t datEntryGetFlags(int16_t id) { assert(id == 2000); ++flag_reads; return flags; }
int32_t datGetFlag(int32_t id) { assert(id==0x815); ++special_reads; return special; }
_Noreturn void p4_package_boot_runtime_failed(const char *text) { reason=text; longjmp(refused,1); }
const P4Resources *p4_resources_images_runtime(void) { ++queries; return (const P4Resources *)&resource_generation; }
const P4ResourceImage *p4_resources_find(const P4Resources *r, const char *key)
{
    assert(r == (const P4Resources *)&resource_generation);
    assert(!strcmp(key,image.key));
    strcpy(image.owner,bad_owner ? "other" : "p4pc.golden");
    return &image;
}
int p4_resources_pin(uint32_t token) { assert(token==42); ++pins; return 0; }
int p4_resources_release(uint32_t token) { assert(token==42); ++releases; return 0; }
int p4_resources_draw(uint32_t token,float x,float y,float depth,uint32_t rgba,float sx,float sy)
{
    assert(token==42 && depth==19.0f);
    if(badge) {
        assert(x==29.0f && y==6.0f && rgba==0x80ffffff && sx==0.5f && sy==0.5f);
    } else {
        assert(x==7.0f && y==20.0f+5.0f*expected_scale_y && rgba==0x80402010);
        assert(sx==0.5f && sy==0.25f*expected_scale_y);
    }
    ++draws;
    return fail_draw ? P4_RESOURCE_RENDER_ERROR : P4_RESOURCE_OK;
}
int p4_golden_icons_layout(int sprite,P4GoldenIconLayout *out)
{
    if(badge) {
        assert(sprite==expected_sprite);
        *out=(P4GoldenIconLayout){204,60,0,0,102,30};
    } else {
        assert(sprite==p4_golden_item_sprite(flags));
        *out=(P4GoldenIconLayout){64,64,-3,5,32,16};
    }
    return 0;
}
int p4_golden_icons_item_ref(uint32_t value,P4ResourceRef *out)
{
    assert(value==flags); memset(out,0,sizeof *out); strcpy(out->owner,"p4pc.golden");
    snprintf(out->key,sizeof out->key,"p4pc.golden:sprite-%03x",(unsigned)p4_golden_item_sprite(value));
    out->revision=1; return 0;
}
int p4_golden_icons_arcana_ref(unsigned arcana,int state,P4ResourceRef *out)
{
    assert(state==(arcana==25 && special));
    memset(out,0,sizeof *out); strcpy(out->owner,"p4pc.golden");
    snprintf(out->key,sizeof out->key,"p4pc.golden:sprite-%03x",(unsigned)p4_golden_arcana_sprite(arcana,state));
    out->revision=1; return 0;
}
int main(void)
{
    assert(!p4_golden_icon_native_item(UINT32_MAX,0,0,0,0,1.0f));
    assert(!p4_golden_icon_native_arcana(UINT32_MAX,0,0,0,0));
    assert(!special_reads);
    assert(!queries && !draws && !flag_reads);
    mode=P4_GAME_MODE_GOLDEN;
    flags=0;
    assert(p4_golden_icon_native_item(2000,10,20,19,0x80402010,1.0f)==1);
    assert(!queries && !draws && flag_reads==1);
    image.token=42; image.revision=1; image.width=image.height=64;
    static const uint32_t masks[]={0x81,0x102,0x204,0x408,0x810,0x1020,0x2040,0x4000,0x8000,
        0x10000,0x20000,0x40000,0x80000,0x100000,0x400000,0x800000,0x1000000,0x2000000,
        0x200000,0x4000000,0x8000000,0x10000000,0x104,0x600000};
    for(unsigned i=0;i<sizeof masks/sizeof *masks;++i) {
        flags=masks[i];
        snprintf(image.key,sizeof image.key,"p4pc.golden:sprite-%03x",(unsigned)p4_golden_item_sprite(flags));
        assert(p4_golden_icon_native_item(2000,10,20,19,0x80402010,expected_scale_y)==1);
        expected_scale_y=expected_scale_y==1.0f ? 0.5f : 1.0f;
    }
    assert(draws==24 && pins==24 && releases==24);
    bad_owner=1;
    if(!setjmp(refused)) { p4_golden_icon_native_item(2000,10,20,19,0x80402010,1.0f); assert(0); }
    assert(!strcmp(reason,"icons.resource-unavailable") && pins==24);
    bad_owner=0; fail_draw=1;
    if(!setjmp(refused)) { p4_golden_icon_native_item(2000,10,20,19,0x80402010,1.0f); assert(0); }
    assert(!strcmp(reason,"icons.draw-failed") && pins==25 && releases==25);
    fail_draw=0; badge=1; image.width=204; image.height=60;
    for(unsigned arcana=1;arcana<=27;++arcana) for(special=0;special<=1;++special) {
        expected_sprite=p4_golden_arcana_sprite(arcana,special);
        snprintf(image.key,sizeof image.key,"p4pc.golden:sprite-%03x",(unsigned)expected_sprite);
        assert(p4_golden_icon_native_arcana(arcana,80,6,19,128)==1);
    }
    assert(special_reads==2 && draws==79 && pins==79 && releases==79);
    puts("golden_icons_native: passed"); return 0;
}
