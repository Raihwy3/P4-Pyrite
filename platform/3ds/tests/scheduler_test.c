/* Execute the mirrored game's real scheduler init and script-copy state.
 * Task/CDVD callbacks supply a completed monthly read; allocation bounds and
 * a neighbouring request sentinel catch the original zero-size stub failure. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "p4pc/guest.h"
#include "iso9660.h"
#include "disc_3ds.h"

uint8_t *p4_guest_base;
static size_t allocated;
static int released;
static long long cvm, script_offset, script_size;
enum { BUFFER=0x1000000, FILE_DATA=0x1100000, REQUEST=0x1200000, WORK=0x1201000 };
static void put32(uint32_t address, uint32_t value) {
    memcpy(p4_guest_base+address,&value,4);
}
static uint32_t get32(uint32_t address) {
    uint32_t value; memcpy(&value,p4_guest_base+address,4); return value;
}
void *p4_g2h_slow(uint32_t address) { assert(!address); return NULL; }
uint32_t p4_h2g_slow(const void *p) { assert(!p); return 0; }
static void *allocate(size_t count,size_t size,uint32_t hint) {
    assert(count==1 && hint==0x40000);
    allocated=count*size;
    assert(allocated==0x20000);
    memset(p4_guest_base+BUFFER,0xcc,allocated);
    memset(p4_guest_base+BUFFER+allocated,0xa7,0x364);
    return p4_guest_base+BUFFER;
}
void *p4_fn_g2h_sig(uint32_t address,uint32_t signature) {
    (void)signature; assert(address==1); return (void *)allocate;
}
void chkmemAllocSiteTag(void *file,int line) {(void)file;(void)line;}
void kAssertFail(const void *file,uint32_t line) {
    (void)file; fprintf(stderr,"scheduler guest assertion at line %u\n",line); abort();
}
void *func_0043f9c8(void *dst,int value,uint32_t n) {
    if(dst==p4_guest_base+BUFFER) assert(n<=allocated);
    return memset(dst,value,n);
}
void *func_0043f810(void *dst,const void *src,uint32_t n) {
    if(dst==p4_guest_base+BUFFER) assert(n<=allocated);
    return memcpy(dst,src,n);
}
uint32_t kwlnTaskGetWork(void *task) {(void)task;return WORK;}
int16_t datGetDateIndex(void) {return 1;}
uint8_t datGetTimeSlot(void) {return 0;}
void calSplitDayOfYear(int date,int *month,int *day) {(void)date;*month=4;*day=1;}
uint32_t H_Cdvd_IsFileLoaded(void *request) {assert(request==p4_guest_base+REQUEST);return 1;}
uint32_t H_Cdvd_Destroy(void *request) {assert(request==p4_guest_base+REQUEST);released++;return 1;}
/* Other scheduler states are deliberately outside this completed-read fixture. */
void *H_Cdvd_AcquireDirectory(void *path,int flags) {(void)path;(void)flags;abort();}
int p4pf_printf(const void *fmt,...) {(void)fmt;abort();}
int p4pf_sprintf(void *dst,const void *fmt,...) {(void)dst;(void)fmt;abort();}
int scrFindPrcdIdxByName(int header,void *name) {(void)header;(void)name;abort();}
int scrStartProcedureIndex(int priority,void *header,int index) {(void)priority;(void)header;(void)index;abort();}
int kwlnTaskIsLinked(void *task) {(void)task;abort();}
void cmmTickReverseProgress(void) {abort();}
void sequenceRequest(int id,void *parameters,int size,int delay) {(void)id;(void)parameters;(void)size;(void)delay;abort();}
int func_0042ba20(void) {return 0;}
void func_0042ba70(void) {}
void kwlnTaskDumpAll(void) {abort();}
char *kwlnTaskGetCurrent(void) {abort();}
void func_00440b68(void *format,...) {(void)format;abort();}
void kAssertFailMsg(const void *file,int line,const void *format,...) {
    (void)format;kAssertFail(file,(uint32_t)line);
}
extern void cldSchedulerInit(void);
extern int cldSchedulerTaskUpdate(void *task);
extern unsigned p4_golden_pool_bytes(void);
extern void initEntryTable(void *buffer,int size);
extern void *poolAlloc(int size);
extern void poolFree(uint32_t address);
static void root(void *ctx,const char *name,long long offset,long long size) {
    (void)ctx;(void)size;if(!strcmp(name,"DATA.CVM"))cvm=offset;
}
static void monthly(void *ctx,const char *name,long long offset,long long size) {
    (void)ctx;if(!strcmp(name,"SCHEDULER/SCHEDULER_04.BF")){script_offset=offset;script_size=size;}
}
int main(int argc,char **argv) {
    p4_guest_base=calloc(1,P4_GUEST_SIZE);assert(p4_guest_base);
    put32(0x008873f4,1);
    cldSchedulerInit();
    assert(get32(0x0076457c)==BUFFER && allocated==0x20000);
    if(argc==2) {
        iso_set_pread(p4_3ds_disc_read);
        FILE *disc=p4_3ds_disc_open(argv[1]);assert(disc);
        assert(!iso_walk(disc,0,root,NULL)&&cvm);
        assert(!iso_walk(disc,cvm+0x1800,monthly,NULL)&&script_size>0);
        assert(script_size<=(long long)allocated);
        assert(!iso_read_at(disc,script_offset,p4_guest_base+FILE_DATA,(size_t)script_size));
        p4_3ds_disc_close();
    } else {
        script_size=allocated;
        for(size_t i=0;i<allocated;i++)p4_guest_base[FILE_DATA+i]=(uint8_t)(i*17+3);
    }
    put32(0x00764578,REQUEST);
    put32(REQUEST+0x110,FILE_DATA);put32(REQUEST+0x118,(uint32_t)script_size);
    put32(WORK,1);
    assert(cldSchedulerTaskUpdate(p4_guest_base+WORK)==0);
    assert(!get32(WORK)&&!get32(0x00764578)&&released==1);
    assert(!memcmp(p4_guest_base+BUFFER,p4_guest_base+FILE_DATA,(size_t)script_size));
    for(size_t i=(size_t)script_size;i<allocated;i++)assert(!p4_guest_base[BUFFER+i]);
    for(size_t i=0;i<0x364;i++)assert(p4_guest_base[BUFFER+allocated+i]==0xa7);
    printf("Real scheduler init/copy passed: %lld script bytes, %zu-byte buffer, adjacent request intact\n",script_size,allocated);
    /* The kernel's separate script/message pool needs its retail extent too.
     * Exercise actual allocation, overlap avoidance, release and reuse. */
    const uint32_t pool=0x1400000;
    const unsigned pool_size=p4_golden_pool_bytes();
    assert(pool_size==0x62000);
    memset(p4_guest_base+pool+pool_size,0xa7,0x364);
    initEntryTable(p4_guest_base+pool,(int)pool_size);
    const int sizes[]={0x20000,0x130,0x10000,0x8000,4096};
    unsigned char *blocks[5];
    for(unsigned k=0;k<5;k++) {
        blocks[k]=poolAlloc(sizes[k]);
        assert(blocks[k]>=p4_guest_base+pool+500*8);
        assert(blocks[k]+sizes[k]<p4_guest_base+pool+pool_size);
        for(unsigned j=0;j<k;j++)
            assert(blocks[k]+sizes[k]<=blocks[j]||blocks[j]+sizes[j]<=blocks[k]);
        memset(blocks[k],(int)k+1,(size_t)sizes[k]);
    }
    poolFree(P4_H2G(blocks[1]));
    unsigned char *reused=poolAlloc(sizes[1]);assert(reused==blocks[1]);
    memset(reused,2,(size_t)sizes[1]);
    for(unsigned k=0;k<5;k++) {
        for(int i=0;i<sizes[k];i++)assert(blocks[k][i]==k+1);
        poolFree(P4_H2G(blocks[k]));
    }
    for(size_t i=0;i<0x364;i++)assert(p4_guest_base[pool+pool_size+i]==0xa7);
    puts("Real script/message pool allocator passed: retail capacity, disjoint allocations, release/reuse, adjacent request intact");
    free(p4_guest_base);return 0;
}
