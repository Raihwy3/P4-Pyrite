/* Decode a real disc movie through the production demuxer and decoders.
 * The fixture VFS exposes only the located SFD extent, without extracting assets. */
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "iso9660.h"
#include "disc_3ds.h"
#include "sfd_demux.h"
#include "mpeg2_dec.h"
#include "adx_dec.h"
static FILE *disc;
static long long cvm, start, length, cursor;
static void root(void *ctx,const char *name,long long off,long long size) {
    (void)ctx;(void)size;if(!strcmp(name,"DATA.CVM")) cvm=off;
}
static void movie(void *ctx,const char *name,long long off,long long size) {
    (void)ctx;if(!strcmp(name,"SFD/P4CT019.SFD")) {start=off;length=size;}
}
int vfs_open(const char *path,int writable) {(void)path;assert(!writable);cursor=0;return 1;}
int vfs_close(int fd) {(void)fd;return 0;}
int vfs_read(int fd,void *dst,int n) {
    (void)fd;assert(n>=0);if(n>length-cursor)n=(int)(length-cursor);
    if(iso_read_at(disc,start+cursor,dst,(size_t)n))return -1;cursor+=n;return n;
}
long long vfs_seek(int fd,long long off,int whence) {
    (void)fd;long long pos=off+(whence==SEEK_CUR?cursor:whence==SEEK_END?length:0);
    if(pos<0||pos>length)return -1;return cursor=pos;
}
#ifdef P4_TEST_LOWRES
#define FRAME_W 320
#define FRAME_H 224
#else
#define FRAME_W 640
#define FRAME_H 448
#endif
int main(int argc,char **argv) {
    assert(argc==3);iso_set_pread(p4_3ds_disc_read);disc=p4_3ds_disc_open(argv[1]);assert(disc);
    assert(!iso_walk(disc,0,root,NULL)&&cvm);
    assert(!iso_walk(disc,cvm+0x1800,movie,NULL)&&length);
    SfdDemux *dm=sfd_demux_open("SFD/P4CT019.SFD");assert(dm);
    P4Mpeg2 *dec=p4mpeg2_open();P4Adx *adx=p4adx_open();assert(dec&&adx);
    unsigned pictures=0;int64_t audio=0,declared=0;double energy=0,luma=0;int peak=0;
    int16_t pcm[4096*2];SfdPacket pk;P4Mpeg2Frame pic;
    while(sfd_demux_next(dm,&pk)) {
        if(pk.stream_id==SFD_STREAM_VIDEO0) {
            assert(!p4mpeg2_feed(dec,pk.data,pk.size,pk.has_pts?pk.pts:INT64_MIN));
            while(p4mpeg2_receive(dec,&pic)) {
                assert(pic.width==FRAME_W&&pic.height==FRAME_H);
                if(pictures==240) {
                    P4Mpeg2Frame held;assert(!p4mpeg2_frame_hold(&pic,&held));
                    unsigned char *rgba=malloc(FRAME_W*FRAME_H*4);assert(rgba);
                    assert(!p4mpeg2_frame_to_rgba_ipu(&held,rgba,FRAME_W*4));
                    FILE *out=fopen(argv[2],"wb");assert(out);fprintf(out,"P6\n%d %d\n255\n",FRAME_W,FRAME_H);
                    for(int i=0;i<FRAME_W*FRAME_H;i++){assert(rgba[i*4+3]==255);fwrite(rgba+i*4,1,3,out);}
                    fclose(out);free(rgba);p4mpeg2_frame_release(&held);
                    for(int y=0;y<pic.height;y++)for(int x=0;x<pic.width;x++)luma+=pic.plane[0][y*pic.stride[0]+x];
                }
                pictures++;
            }
        } else if(pk.stream_id==0xC0) {
            if(!declared) {assert(pk.size>=16);declared=(int64_t)pk.data[12]<<24|pk.data[13]<<16|pk.data[14]<<8|pk.data[15];}
            /* Split packets further to exercise partial ADX headers/blocks. */
            for(int off=0;off<pk.size;) {int n=pk.size-off;if(n>137)n=137;assert(!p4adx_feed(adx,pk.data+off,n));off+=n;}
            assert(p4adx_channels(adx)==2&&p4adx_sample_rate(adx)==48000);
            int got;while((got=p4adx_pull(adx,pcm,4096))>0) {
                audio+=got;for(int i=0;i<got*2;i++){int v=abs(pcm[i]);if(v>peak)peak=v;energy+=(double)pcm[i]*pcm[i];}
            }
        }
    }
    assert(!p4mpeg2_flush(dec));while(p4mpeg2_receive(dec,&pic))pictures++;
    int num,den;p4mpeg2_frame_rate(dec,&num,&den);
    assert(!sfd_demux_failed(dm)&&pictures==480&&num==30000&&den==1001);
    assert(luma/(FRAME_W*FRAME_H)>20&&audio>=declared&&audio-declared<32&&peak>100);
    assert(p4adx_total(adx)==audio&&p4adx_available(adx)==0);
    printf("Real SFD: %u frames, %d/%d fps; %lld stereo samples at 48 kHz, peak %d RMS %.1f; middle-frame luma %.1f\n",pictures,num,den,(long long)audio,peak,sqrt(energy/(audio*2)),luma/(FRAME_W*FRAME_H));
    p4mpeg2_close(dec);p4adx_close(adx);sfd_demux_close(dm);p4_3ds_disc_close();fclose(disc);return 0;
}
