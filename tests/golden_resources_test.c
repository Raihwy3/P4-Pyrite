#include "p4pc/golden_resources.h"
#include "p4pc/game_mode.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static P4GameMode mode=P4_GAME_MODE_GOLDEN;
P4GameMode p4_game_mode(void) { return mode; }
static struct { uint32_t (*fn)(int32_t,void *);void *arg; } alarms[32];
int32_t p4pc_set_frame_boundary_alarm(uint32_t (*fn)(int32_t,void *),void *arg)
{
    for (unsigned n=1;n<32;++n) if (!alarms[n].fn) { alarms[n].fn=fn;alarms[n].arg=arg;return (int32_t)n; }
    return -1;
}
int32_t p4pc_cancel_alarm(int32_t n)
{
    if (n<=0||n>=32||!alarms[n].fn) return -1;
    alarms[n].fn=NULL;alarms[n].arg=NULL;return 0;
}
static void frame(void)
{
    for (int32_t n=1;n<32;++n) if (alarms[n].fn) {
        uint32_t (*fn)(int32_t,void *)=alarms[n].fn;void *arg=alarms[n].arg;
        alarms[n].fn=NULL;alarms[n].arg=NULL;fn(n,arg);
    }
}
static void bytes(P4GoldenResourceRequest *r,const char *expected)
{
    size_t n=99;const uint8_t *p=p4_golden_resource_bytes(r,&n);
    assert(p&&n==strlen(expected)&&!memcmp(p,expected,n));
}
int main(int argc,char **argv)
{
    if (argc!=2) return 2;
    P4GoldenResources sources={0};char why[256];
    mode=P4_GAME_MODE_PS2;
    assert(p4_golden_resources_open(&sources,argv[1],why,sizeof why)==-1);
    assert(!sources.archives[0].file&&!sources.archives[1].file);
    mode=P4_GAME_MODE_GOLDEN;
    assert(!p4_golden_resources_open(&sources,argv[1],why,sizeof why));
    P4GoldenResourceIdentity i={0};P4GoldenResourceRequest *a=NULL,*b=NULL;
    i.resource_class=P4_GR_MODEL_FIELD;i.id=0x100;
    assert(!p4_golden_resource_submit(&sources,&i,&a,why,sizeof why));
    assert(p4_golden_resource_poll(a)==0&&!p4_golden_resource_bytes(a,NULL));
    i.id=0x101;
    assert(!p4_golden_resource_submit(&sources,&i,&b,why,sizeof why));
    assert(p4_golden_resource_identity(a)->id==0x100);
    assert(p4_golden_resources_close(&sources)==-1);
    frame();bytes(a,"english-model");bytes(b,"base-model");
    assert(!p4_golden_resource_retain(a));p4_golden_resource_release(a);bytes(a,"english-model");
    p4_golden_resource_release(a);p4_golden_resource_release(b);
    i.resource_class=P4_GR_MINIMAP;i.kind=0;
    assert(!p4_golden_resource_submit(&sources,&i,&a,why,sizeof why));
    frame();bytes(a,"base-startup-sprite");p4_golden_resource_release(a);
    i.resource_class=P4_GR_FACILITY;strcpy(i.logical_name,"facility/same.spr");strcpy(i.parent_arc,"facility/cmbroot.arc");
    assert(!p4_golden_resource_submit(&sources,&i,&a,why,sizeof why));
    strcpy(i.parent_arc,"facility/cmbpslist.arc");
    assert(!p4_golden_resource_submit(&sources,&i,&b,why,sizeof why));
    frame();bytes(a,"root-sprite");bytes(b,"child-sprite");
    p4_golden_resource_release(a);p4_golden_resource_release(b);
    i.resource_class=P4_GR_EVENT_POLYMOVIE;i.id=826;i.subscene=21;i.kind=1;
    assert(!p4_golden_resource_submit(&sources,&i,&a,why,sizeof why));
    assert(p4_golden_resource_poll(a)==0);frame();assert(p4_golden_resource_poll(a)==-1);
    assert(!p4_golden_resource_bytes(a,NULL));p4_golden_resource_release(a);
    i.resource_class=P4_GR_EFFECTS;i.kind=1; /* malformed English pack cannot become a base read */
    assert(!p4_golden_resource_submit(&sources,&i,&a,why,sizeof why));
    frame();assert(p4_golden_resource_poll(a)==-1);p4_golden_resource_release(a);
    i.resource_class=P4_GR_MODEL_FIELD;i.id=0x100;
    assert(!p4_golden_resource_submit(&sources,&i,&a,why,sizeof why));
    p4_golden_resource_release(a);frame(); /* cancellation owns no stale completion */
    assert(sources.live_requests==0&&!p4_golden_resources_close(&sources));
    puts("Golden CPK resource routes: overlay/full parent identity, pending snapshots, frame publication, release, missing refusal");
    return 0;
}
