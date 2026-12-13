#include "p4pc/golden_resources.h"
#include "p4pc/game_mode.h"
#include "../src/platform/config/p4cfg.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static P4GameMode mode=P4_GAME_MODE_PS2;
P4GameMode p4_game_mode(void) { return mode; }
int main(int argc,char **argv)
{
    if (argc!=2) return 2;
    char why[128];
    assert(!p4_os_setenv("P4PC_CONFIG",argv[1],1));
    p4cfg_clear();
    assert(!p4_golden_voice_load(why,sizeof why)&&p4_golden_voice_get()==0);
    assert(p4_golden_voice_set(17)==-1);
    mode=P4_GAME_MODE_GOLDEN;
    assert(!p4_golden_voice_load(why,sizeof why)&&p4_golden_voice_get()==UINT32_MAX);
    for (unsigned n=0;n<4;++n) assert(p4_golden_voice_get()==UINT32_MAX);
    P4GoldenResourceIdentity pending={0};pending.voice=p4_golden_voice_get();
    assert(!p4_golden_voice_set(17));
    assert(p4_golden_voice_get()==17&&pending.voice==UINT32_MAX);
    assert(!strcmp(p4cfg_get("system.voice"),"17"));
    assert(!strcmp(p4cfg_get("system.textlocale"),"en"));
    p4cfg_clear(); /* rehydrate from the actual atomically written file */
    assert(!p4_golden_voice_load(why,sizeof why)&&p4_golden_voice_get()==17);
    p4cfg_parse_text("[system]\nVoice=4294967296\n");
    assert(p4_golden_voice_load(why,sizeof why)==-1&&p4_golden_voice_get()==17);
    p4cfg_parse_text("[system]\nVoice=garbage\n");
    assert(p4_golden_voice_load(why,sizeof why)==-1&&p4_golden_voice_get()==17);
    p4cfg_parse_text("[system]\nTextLocale=en\n");
    assert(!p4_golden_voice_load(why,sizeof why)&&p4_golden_voice_get()==0);
    p4cfg_parse_text("[system]\nVoice=7\n");
    assert(!p4_golden_voice_load(why,sizeof why)&&p4_golden_voice_get()==7);
    assert(!p4_os_setenv("P4PC_CONFIG","none",1));p4cfg_clear();
    assert(p4_golden_voice_set(0)==-1&&p4_golden_voice_get()==7);
    mode=P4_GAME_MODE_PS2;
    assert(!p4_golden_voice_load(why,sizeof why)&&p4_golden_voice_get()==0);
    assert(p4_golden_voice_set(0)==-1);
    puts("Golden SYSTEM/Voice: raw u32 hydration/persistence, no locale coupling, pending snapshot retained, PS2 no-op");
    return 0;
}
