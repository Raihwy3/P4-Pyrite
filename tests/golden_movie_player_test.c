/* Actual MWPLY Golden seam over an original three-frame USM in the host VFS. */
#include "guest_test.h"
#include "mwply.h"
#include "mpeg2_dec.h"
#include "p4pc/os.h"
#include "vfs.h"
#include <stdio.h>
#include <string.h>
void *func_00509268(const void *prm);
int32_t func_0050d4d0(void *h);
void func_005097e8(void *h);
void p4pc_movie_start(void *h,const char *path,int32_t loop);
void p4pc_mwply_get_cur_frm(void *h,void *frame);
void p4pc_mwply_init(void *prm);
void p4pc_mwply_release_lp(void *h);
static int failures;
static void check(int ok,const char *why)
{ if (!ok) { fprintf(stderr,"golden movie seam: %s\n",why); ++failures; } }
static uint32_t word(const uint8_t *p,unsigned offset)
{ uint32_t value; memcpy(&value,p+offset,4); return value; }
int main(int argc,char **argv)
{
    if (argc!=2 || vfs_mount(NULL,argv[1])) return 1;
    p4_os_setenv("P4PC_MOVIE_CLOCK","tick",1);
    p4pc_mwply_init(NULL);
    int32_t prm[12]={1,5000000,640,368,2,1,0,0,17,2,0,0};
    void *h=func_00509268(prm);
    if (!h) return 1;
    p4pc_movie_start(h,"sfd/SYNTH.sfd",0);
    check(func_0050d4d0(h)==1,"prepare");
    check(p4pc_movie_audio_current()==NULL,"audio cannot run before first picture");
    void *first_token=NULL;
    uint8_t frame[0x90]; unsigned frames=0;
    for (unsigned call=1;call<30;++call) {
        p4pc_mwply_get_cur_frm(h,frame);
        if (word(frame,0)) {
            check(call>=20,"preparation phase");
            check(word(frame,12)==640 && word(frame,16)==368,"guest copy fits fixed PS2 allocation");
            const P4Mpeg2Frame *picture=p4mpeg2_resolve_stamp(P4_G2H(word(frame,0)));
            check(picture && picture->width==16 && picture->height==16,"native frame retained behind guest stamp");
            check(word(frame,36)==frames++,"frame sequence");
        }
        if (func_0050d4d0(h)==3) break;
        if (func_0050d4d0(h)==4) { check(0,"decoder error"); break; }
    }
    check(frames==3 && func_0050d4d0(h)==3,"all pictures and EOF");
    int16_t pcm[4096*2];
    first_token=p4pc_movie_audio_current();
    check(first_token!=NULL && first_token!=h,"opaque Golden audio instance token");
    check(p4pc_movie_audio_pull(first_token,pcm,4096)==3904,"HCA trimmed to stream metadata");
    check(p4pc_movie_audio_pull(first_token,pcm,4096)==0,"audio EOF");
    p4pc_movie_start(h,"sfd/SYNTH.sfd",1);
    check(p4pc_movie_audio_current()==NULL,"restart remains quiet through preparation");
    frames=0;
    for (unsigned call=0;call<30;++call) {
        p4pc_mwply_get_cur_frm(h,frame);
        if (word(frame,0)) ++frames;
    }
    check(frames>3 && func_0050d4d0(h)==2,"loop playback");
    check(p4pc_movie_audio_current()!=first_token,"restart gets a fresh audio identity");
    int32_t rate=0, channels=0;
    check(p4pc_movie_audio_format(first_token,&rate,&channels)==0,"stale callback cannot query replacement");
    check(p4pc_movie_audio_pull(first_token,pcm,4096)==0,"stale callback cannot decode replacement");
    p4pc_movie_audio_played(first_token,UINT64_MAX); /* must not advance replacement's clock */
    p4pc_mwply_release_lp(h);
    for (unsigned call=0;call<10 && func_0050d4d0(h)!=3;++call) p4pc_mwply_get_cur_frm(h,frame);
    check(func_0050d4d0(h)==3,"release loop");
    p4pc_movie_start(h,"sfd/SYNTH.sfd",0);
    func_005097e8(h); /* Game task's skip/destroy path, before EOF. */
    check(p4pc_movie_audio_current()==NULL,"skip releases decoder and audio identity");
    check(p4pc_movie_audio_pull(first_token,pcm,4096)==0,"no samples after skip");
    void *again=func_00509268(prm);
    check(again!=NULL,"slot reusable after skip");
    if (again) func_005097e8(again);
    return failures ? 1 : 0;
}
