/* Exercise the actual queue, PCM conversion, fallback and lifetime code. */
#include <assert.h>
#include "../audio_ndsp_3ds.c"
static int rendered,wanted,render_limit;
void p4snd_diag_poll(P4SndDiag *out) { *out = (P4SndDiag){0}; }
void p4snd_render(float *pcm,int frames) {
    assert(frames==wanted);rendered++;
    for(int i=0;i<frames;i++){pcm[i*2]=2;pcm[i*2+1]=-2;}
    if(rendered==render_limit)atomic_store(&s_audio_run,0);
}
int main(void) {
    wanted=1024;render_limit=6;mock_completed_per_wait=3;
    p4_3ds_audio_start();assert(s_audio_started&&s_opendsp);
    assert(mock_opendsp_starts==1&&mock_ndsp_starts==0);
    assert(mock_core==2&&mock_thread_attempts==1);
    mock_thread_main(NULL);
    assert(rendered==6&&mock_queued==6&&mock_flush==6&&mock_rate==48000);
    assert(mock_waits==1&&s_audio_submitted==6&&s_audio_empty==1&&!mock_ndsp_callback);
    for (unsigned i=0;i<3;i++) assert(mock_wave_order[i]==mock_wave_order[i+3]);
    assert(mock_stereo==NDSP_OUTPUT_STEREO&&mock_reset==2);
    p4_3ds_audio_stop();assert(mock_opendsp_stops==1&&mock_ndsp_stops==0);
    p4_3ds_audio_stop();assert(mock_opendsp_stops==1);
    mock_opendsp_result=-1;mock_fail_pcm=1;mock_fail_core2=1;rendered=0;wanted=480;render_limit=1;
    p4_3ds_audio_start();assert(s_ndsp_ok&&!s_opendsp&&mock_ndsp_starts==1&&mock_stock_component==1);
    assert(mock_core==1);mock_thread_main(NULL);assert(rendered==1);
    p4_3ds_audio_stop();assert(mock_ndsp_stops==1);
    mock_ndsp_result=-1;rendered=0;mock_fail_core1=1;
    p4_3ds_audio_start();assert(!s_ndsp_ok&&mock_core==-2);mock_thread_main(NULL);assert(rendered==1);
    p4_3ds_audio_stop();assert(mock_ndsp_stops==1);
    mock_opendsp_result=0;mock_fail_thread=1;
    p4_3ds_audio_start();assert(!s_audio_started&&!s_audio_run);
    assert(mock_opendsp_stops==2);
    return 0;
}
