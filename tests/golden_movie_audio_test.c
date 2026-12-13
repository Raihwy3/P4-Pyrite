/* Synthetic player driving the actual Golden movie mixer hook: skip and epochs. */
#include "mwply.h"
#include "p4snd.h"
#include <stdint.h>
#include <stdio.h>
static int active, value=1000;
static uintptr_t generation=1;
void *p4pc_movie_audio_current(void) { return active ? (void *)generation : NULL; }
int32_t p4pc_movie_audio_format(void *h,int32_t *rate,int32_t *channels)
{ if (!h || !active) return 0; *rate=48000; *channels=2; return 1; }
int32_t p4pc_movie_audio_pull(void *h,int16_t *out,int32_t frames)
{
    if (!h || !active) return 0;
    for (int32_t i=0;i<frames*2;++i) out[i]=(int16_t)value;
    return frames;
}
void p4pc_movie_audio_played(void *h,uint64_t frames) { (void)h; (void)frames; }
static int check_block(const float *block,int sign)
{
    double energy=0;
    for (unsigned i=0;i<480*2;++i) {
        energy+=(double)block[i]*block[i];
        if ((sign==0 && block[i]!=0) || (sign>0 && block[i]<0) || (sign<0 && block[i]>0)) return -1;
    }
    return sign && energy<=0 ? -1 : 0;
}
int main(void)
{
    float block[480*2];
    p4snd_use_offline();
    active=1; p4snd_render(block,480);
    if (check_block(block,1)) return 1;
    active=0; p4snd_render(block,480);
    if (check_block(block,0)) { fputs("Golden skip retained queued PCM\n",stderr); return 1; }
    active=1; ++generation; value=-2000; p4snd_render(block,480);
    if (check_block(block,-1)) return 1;
    /* Same guest handle, new movie, without an intervening audio tick. */
    ++generation; value=3000; p4snd_render(block,480);
    if (check_block(block,1)) { fputs("Golden handle reuse retained previous movie\n",stderr); return 1; }
    active=0; p4snd_render(block,480);
    return check_block(block,0) ? 1 : 0;
}
