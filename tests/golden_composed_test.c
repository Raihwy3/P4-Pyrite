#include "p4pc/golden_composed.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int supplies(const P4GoldenComposedObject *o, void *context, const unsigned char **bytes)
{
    *bytes = NULL;
    return *(const int *)context && o->address==0x0052da04u && o->size==8 ? 0 : -1;
}

int main(void)
{
    const uint32_t base = 0x0052da00u;
    const unsigned char data[] = {1,2,3,4};
    const unsigned char pointers[] = {0x20,0xda,0x52,0, 0x80,0,0x10,0};
    P4GoldenComposedObject rows[] = {
        {"synthetic-data",base,4,P4_COMPOSED_BYTES,data,1,"source:C"},
        {"synthetic-pointers",base+4,8,P4_COMPOSED_BYTES,pointers,1,"source:symbols"},
        {"synthetic-bss",base+16,8,P4_COMPOSED_ZERO,NULL,1,"source:zero"}
    };
    unsigned char arena[64], before[64];
    char reason[256];
    memset(arena,0xa5,sizeof arena);
    assert(!p4_golden_composed_build(rows,3,arena,base,sizeof arena,NULL,NULL,reason,sizeof reason));
    assert(!memcmp(arena,data,4) && !memcmp(arena+4,pointers,8));
    for (size_t i=12;i<sizeof arena;++i) assert(arena[i]==0);
    memcpy(before,arena,sizeof arena);
    rows[1].kind=P4_COMPOSED_MISSING; rows[1].bytes=NULL; rows[1].status="pending:M6b:synthetic-pointers";
    assert(p4_golden_composed_build(rows,3,arena,base,sizeof arena,NULL,NULL,reason,sizeof reason)==-1);
    assert(strstr(reason,"1 code-referenced") && !memcmp(before,arena,sizeof arena));
    int available=1;
    assert(!p4_golden_composed_build(rows,3,arena,base,sizeof arena,supplies,&available,reason,sizeof reason));
    for (size_t i=4;i<12;++i) assert(arena[i]==0); /* reserved, not yet consumer-visible */
    available=0;
    assert(p4_golden_composed_validate(rows,3,base,sizeof arena,supplies,&available,reason,sizeof reason)==-1);
    memcpy(arena+4,pointers,8); available=1; /* the owning binder's write */
    assert(!p4_golden_composed_validate(rows,3,base,sizeof arena,supplies,&available,reason,sizeof reason));
    rows[1].kind=P4_COMPOSED_BYTES; rows[1].bytes=pointers;
    rows[1].address=base+2;
    assert(p4_golden_composed_build(rows,3,arena,base,sizeof arena,NULL,NULL,reason,sizeof reason)==-1);
    assert(!memcmp(before,arena,sizeof arena));
    rows[1].address=base+4; rows[2].size=65;
    assert(p4_golden_composed_build(rows,3,arena,base,sizeof arena,NULL,NULL,reason,sizeof reason)==-1);
    assert(!memcmp(before,arena,sizeof arena));
    assert(p4_golden_composed_validate(NULL,0,base,sizeof arena,NULL,NULL,reason,sizeof reason)==-1);
    puts("synthetic golden_composed: data/symbol words/zero RAM; refusal atomic");
    return 0;
}
