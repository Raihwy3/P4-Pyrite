/* Owner-local qualification and original synthetic fixtures. No bundled media. */
#include "p4pc/golden_movie.h"
#include "p4pc/golden_audio.h"
#include "p4pc/game_mode.h"
#include "mpeg2_dec.h"
#include "p4png.h"
#include <libswscale/swscale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

static int file_read(void *context, uint64_t offset, void *out, size_t size)
{
    FILE *f=context;
    if (offset>LONG_MAX || fseek(f,(long)offset,SEEK_SET)) return -1;
    return fread(out,1,size,f)==size ? 0 : -1;
}
static void info_json(const P4UsmInfo *i)
{
    printf("{\"chunks\":%llu,\"video_packets\":%llu,\"width\":%u,\"height\":%u,\"display_width\":%u,\"display_height\":%u,\"frames\":%u,\"fps_n\":%u,\"fps_d\":%u,\"audio\":[",
           (unsigned long long)i->chunks,(unsigned long long)i->video_packets,i->width,i->height,
           i->display_width,i->display_height,i->frames,i->fps_n,i->fps_d);
    int comma=0;
    for (unsigned c=0;c<P4_USM_AUDIO_TRACKS;++c) {
        const P4UsmAudioInfo *a=&i->audio[c];
        if (!a->present) continue;
        printf("%s{\"channel\":%u,\"codec\":%u,\"rate\":%u,\"channels\":%u,\"samples\":%u,\"bytes\":%llu,\"packets\":%llu}",
               comma++ ? "," : "",c,a->codec,a->rate,a->channels,a->samples,
               (unsigned long long)a->bytes,(unsigned long long)a->packets);
    }
    printf("]}");
}
static void put32(uint8_t *p, uint32_t v)
{ for (unsigned c=0;c<4;++c) p[c]=(uint8_t)(v>>(8*c)); }
static int wav(P4GoldenMovie *m, const P4UsmAudioInfo *a, const char *path)
{
    if ((uint64_t)a->samples*a->channels*2>UINT32_MAX-36) return -1;
    FILE *f=fopen(path,"wb");
    if (!f) return -1;
    uint8_t h[44]={0};
    memcpy(h,"RIFF",4); put32(h+4,36+a->samples*a->channels*2); memcpy(h+8,"WAVEfmt ",8);
    put32(h+16,16); h[20]=1; h[22]=(uint8_t)a->channels; put32(h+24,a->rate);
    put32(h+28,a->rate*a->channels*2); h[32]=(uint8_t)(a->channels*2); h[34]=16;
    memcpy(h+36,"data",4); put32(h+40,a->samples*a->channels*2);
    int ok=fwrite(h,1,sizeof h,f)==sizeof h;
    uint32_t count=0; double squares=0;
    int16_t pcm[2048*2]; int rc;
    while (ok && (rc=p4_golden_movie_audio(m,pcm,2048))>0) {
        for (unsigned j=0;j<(unsigned)rc*a->channels;++j) squares+=(double)pcm[j]*pcm[j];
        count+=(uint32_t)rc;
        ok=fwrite(pcm,a->channels*2,(size_t)rc,f)==(size_t)rc;
    }
    ok=ok && rc==0 && count==a->samples;
    if (fclose(f)) ok=0;
    if (!ok) return -1;
    printf("{\"audio_frames\":%u,\"duration\":%.9f,\"rms\":%.9f}\n",count,(double)count/a->rate,
           count ? sqrt(squares/((double)count*a->channels)) : 0);
    return 0;
}
static int forbidden_read(void *context, uint64_t offset, void *out, size_t size)
{ (void)offset; (void)out; (void)size; ++*(int *)context; return -1; }
int main(int argc, char **argv)
{
    if (argc==2 && !strcmp(argv[1],"--isolation")) {
        int reads=0; P4GoldenMovie *m=NULL;
        int rc=p4_golden_movie_open(&m,forbidden_read,&reads,100,0,0);
        return p4_game_mode()!=P4_GAME_MODE_PS2 || rc!=-1 || reads || m;
    }
    if (argc<3) return 2;
    FILE *f=fopen(argv[2],"rb");
    if (!f || fseek(f,0,SEEK_END)) return 2;
    long length=ftell(f);
    if (length<0) { fclose(f); return 2; }
    if (!strcmp(argv[1],"--parse") || !strcmp(argv[1],"--audit")) {
        P4Usm *d=NULL;
        int rc=p4_usm_open(&d,file_read,f,(uint64_t)length);
        if (!rc && !strcmp(argv[1],"--audit")) {
            const P4UsmInfo *i=p4_usm_info(d);
            unsigned headers=0, keyed=0;
            for (unsigned c=0;c<P4_USM_AUDIO_TRACKS && !rc;++c) {
                if (!i->audio[c].present) continue;
                uint8_t *bytes=NULL; size_t size=0; P4GoldenHcaInfo h;
                rc=p4_usm_audio(d,c,&bytes,&size);
                if (!rc) rc=p4_golden_hca_info(bytes,size,&h);
                if (!rc && (h.rate!=i->audio[c].rate || h.channels!=i->audio[c].channels ||
                            h.frames<i->audio[c].samples)) rc=-1;
                if (!rc) { ++headers; if (h.cipher) ++keyed; }
                free(bytes);
            }
            if (!rc) {
                printf("{\"hca_headers\":%u,\"nonzero_cipher\":%u,\"info\":",headers,keyed);
                info_json(i); puts("}");
            }
        } else if (!rc) { info_json(p4_usm_info(d)); puts(""); }
        p4_usm_close(d); fclose(f); return rc ? 1 : 0;
    }
    if (strcmp(argv[1],"--decode") || argc<5) { fclose(f); return 2; }
    unsigned track=(unsigned)strtoul(argv[4],NULL,10);
    P4GoldenMovie *m=NULL;
    if (p4_golden_movie_open(&m,file_read,f,(uint64_t)length,track,0)) { fclose(f); return 1; }
    const P4UsmInfo *i=p4_golden_movie_info(m);
    info_json(i); puts("");
    uint8_t *rgba=malloc((size_t)i->display_width*i->display_height*4);
    struct SwsContext *colour=NULL;
    P4Mpeg2Frame frame;
    uint32_t count=0; int rc=-1, matrix=-1, range=-1, ok=rgba!=NULL;
    while (ok && (rc=p4_golden_movie_next(m,&frame))>0) {
        matrix=frame.colorspace; range=frame.color_range;
        if (count==0 || count==i->frames/3 || count==i->frames*2/3) {
            char path[2048]; snprintf(path,sizeof path,"%s-%u.png",argv[3],count);
            if (p4_golden_movie_rgba(&colour,&frame,rgba,frame.width,frame.height) ||
                p4png_write_rgba(path,(uint32_t)frame.width,(uint32_t)frame.height,rgba)) { ok=0; break; }
        }
        ++count;
    }
    ok=ok && rc==0 && count==i->frames;
    printf("{\"decoded_frames\":%u,\"matrix\":%d,\"range\":%d}\n",count,matrix,range);
    if (ok && i->audio[track].present) {
        char path[2048]; snprintf(path,sizeof path,"%s.wav",argv[3]);
        if (wav(m,&i->audio[track],path)) ok=0;
    }
    sws_freeContext(colour); free(rgba);
    p4_golden_movie_close(m); fclose(f);
    return ok ? 0 : 1;
}
