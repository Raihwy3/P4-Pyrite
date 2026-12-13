/* Synthetic behavioral witnesses of the committed equations, no retail input. */
#include "p4pc/golden_dsp.h"
#undef NDEBUG
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void rng_test(void)
{
    P4GoldenRng r;
    p4_golden_rng_seed(&r,1);
    assert(r.x==1812433253u && r.y==2570827893u && r.z==2844292597u && r.w==1471723894u);
    uint32_t x=r.x,y=r.y,z=r.z,w=r.w;
    for (unsigned i=0;i<100;++i) {
        uint32_t t=x^(x<<11), expected=w^(w>>19)^t^(t>>8);
        assert(p4_golden_rng_next(&r)==expected);
        x=y;y=z;z=w;w=expected;
    }
    P4GoldenRng global[2], player[2], reference;
    p4_golden_rng_seed(&global[0],42); p4_golden_rng_seed(&global[1],123);
    reference=global[1];
    uint32_t a=p4_golden_rng_next(&reference)%2147483648u;
    uint32_t b=p4_golden_rng_next(&reference)%2147483648u;
    p4_golden_rng_player(player,global,1);
    p4_golden_rng_seed(&r,a); assert(!memcmp(&r,&player[0],sizeof r));
    p4_golden_rng_seed(&r,b); assert(!memcmp(&r,&player[1],sizeof r));
    assert(global[0].x==0x6c078965u*42);
    assert(!memcmp(&reference,&global[1],sizeof reference));
}
static void filters_test(void)
{
    P4GoldenBiquad f={0};
    p4_golden_bandpass(&f,700,3100,48000);
    double lo=2*48000*tan(3.14159265358979323846*700/48000);
    double hi=2*48000*tan(3.14159265358979323846*3100/48000);
    double d=hi-lo,c=lo*hi,k=96000,a0=k*k+d*k+c;
    assert(fabs(f.a[0]-2*(c-k*k)/a0)<2e-7);
    assert(fabs(f.a[1]-(k*k-d*k+c)/a0)<2e-7);
    assert(fabs(f.b[0]-d*k/a0)<2e-7);
    double x1=0,x2=0,y1=0,y2=0;
    for (unsigned i=0;i<4096;++i) {
        float x=i?0:1;
        double expected=d*k/a0*x-d*k/a0*x2-2*(c-k*k)/a0*y1-(k*k-d*k+c)/a0*y2;
        float got=p4_golden_filter_sample(&f,x);
        assert(isfinite(got) && fabs(got-expected)<3e-6);
        x2=x1;x1=x;y2=y1;y1=expected;
    }
    assert(p4_golden_filter_drained(&f));
    p4_golden_bandpass(&f,4000,1000,48000);
    assert(p4_golden_filter_sample(&f,1)==0);
    memset(&f,0,sizeof f); p4_golden_lowpass(&f,24000,1,48000);
    assert(f.b[0]>0 && f.b[0]<1); /* plugin0 is active, unlike voice0 */
    assert(p4_golden_filter_cutoff(0)==24 && p4_golden_filter_cutoff(1)==24000);
}
static void envelope_pan_test(void)
{
    P4GoldenDspParams p={.distance=1,.pan_volume=1,.sustain=1};
    assert(p4_golden_envelope(&p,0)==1);
    p.attack=10;p.hold=10;p.decay=20;p.sustain=.25f;
    assert(p4_golden_envelope(&p,0)==0);
    assert(p4_golden_envelope(&p,240)==.5f);
    assert(p4_golden_envelope(&p,480)==1);
    assert(fabsf(p4_golden_envelope(&p,1440)-.625f)<1e-6f);
    assert(p4_golden_envelope(&p,1920)==.25f);
    assert(p4_golden_release_gain(.8f,0,0)==.8f);
    assert(fabsf(p4_golden_release_gain(.8f,0,120)-.4f)<1e-6f);
    assert(p4_golden_release_gain(.8f,0,240)==0);
    float m[4];p4_golden_pan_matrix(&p,1,0,1,m);
    assert(fabsf(m[0]-.70710678f)<1e-6f && fabsf(m[1]-.70710678f)<1e-6f);
    p4_golden_pan_matrix(&p,2,0,1,m);
    assert(fabsf(m[0]-1)<3e-5f && fabsf(m[1])<3e-5f && fabsf(m[2])<3e-5f && fabsf(m[3]-1)<3e-5f);
    p4_golden_pan_matrix(&p,1,-30,1,m);assert(m[0]==1 && m[1]==0);
}
static void aisac_test(void)
{
    const uint8_t controls[]={0x43,0xa7,0,0,0x44,0x65,0x80,0}; /*334,918 ms*/
    const uint8_t destinations[]={0x27,0x10,0,0};
    P4GoldenAisacGraph g={.controls=controls,.destinations=destinations,.points=2,.type=1};
    assert(p4_golden_aisac_value(&g,0)==1);
    assert(p4_golden_aisac_value(&g,334)==1);
    assert(fabsf(p4_golden_aisac_value(&g,626)-.5f)<1e-6f);
    assert(p4_golden_aisac_value(&g,918)==0);
    assert(p4_golden_aisac_value(&g,1000)==0);
    const uint8_t angle[]={0xff,0x4c};g.destinations=angle;g.points=1;g.type=15;
    assert(p4_golden_aisac_value(&g,0)==-18);
    const uint8_t step_controls[]={0x41,0x20,0,0,0x41,0x20,0,0};
    const uint8_t step_values[]={0x09,0xc4,0x1d,0x4c};
    g.controls=step_controls;g.destinations=step_values;g.points=2;g.type=1;
    assert(p4_golden_aisac_value(&g,10)==.25f);
    assert(p4_golden_aisac_value(&g,10.1f)==.75f);
}
static void spatial_test(void)
{
    P4GoldenDspParams p={.spatial_gain=1,.inner=3.1415927f,.outer=3.1415927f,.max_distance=500};
    P4GoldenSpatialInput i={.source={0,0,250},.forward={0,0,1},.up={0,1,0},.source_forward={0,0,-1},
        .distance_factor=1,.attenuation=1,.curve_mode=2};
    P4GoldenSpatialOutput o;
    assert(!p4_golden_spatial(&p,&i,&o));
    assert(o.normalized_distance==.5f && o.spread==1 && o.angle==0 && o.doppler==1);
    assert(o.gain>0 && o.gain<1);
    i.source[2]=500;assert(!p4_golden_spatial(&p,&i,&o));assert(o.gain==0);
    i.radius=-1;assert(p4_golden_spatial(&p,&i,&o)==-1);
}
static void reverb_test(void)
{
    P4GoldenReverb *r=p4_golden_reverb_create(48000);assert(r);
    float input[512]={0},output[512]; input[0]=input[1]=1;
    assert(p4_golden_reverb_process(r,input,output,256,0)==0);
    for (unsigned i=0;i<512;++i) assert(output[i]==0); /*pre+comb, not an immediate dry term*/
    unsigned ended_frames=0, first=0; double energy=0;
    for (;;) {
        int done=p4_golden_reverb_process(r,input,output,256,1);
        if (done) break;
        for (unsigned i=0;i<512;++i) {
            assert(isfinite(output[i]));energy+=(double)output[i]*output[i];
            if (!first && fabsf(output[i])>1e-5f) first=256+ended_frames+i/2;
        }
        ended_frames+=256;
    }
    assert(ended_frames==168192 && energy>0 && first>960 && first<2500);
    p4_golden_reverb_reset(r);
    assert(!p4_golden_reverb_process(r,input,output,256,0));
    for (unsigned i=0;i<512;++i) assert(output[i]==0);
    p4_golden_reverb_destroy(r);
    printf("reverb: processed ended frames=%u first wet frame=%u energy=%.9g\n",ended_frames,first,energy);
}
static void little(FILE *f, uint32_t v, unsigned bytes)
{
    for (unsigned i=0;i<bytes;++i) assert(fputc((int)((v>>(i*8))&255),f)!=EOF);
}
static FILE *witness_wav(const char *prefix, const char *name, unsigned frames)
{
    char path[1024];
    int length=snprintf(path,sizeof path,"%s-%s.wav",prefix,name);
    assert(length>0 && (size_t)length<sizeof path);
    FILE *f=fopen(path,"wb");assert(f);
    assert(fwrite("RIFF",1,4,f)==4);little(f,36+frames*4,4);
    assert(fwrite("WAVEfmt ",1,8,f)==8);little(f,16,4);little(f,1,2);little(f,2,2);
    little(f,48000,4);little(f,192000,4);little(f,4,2);little(f,16,2);
    assert(fwrite("data",1,4,f)==4);little(f,frames*4,4);
    return f;
}
static void witness_samples(FILE *f, const float *samples, unsigned frames)
{
    for (unsigned i=0;i<frames*2;++i) {
        assert(isfinite(samples[i]) && fabsf(samples[i])<1);
        int sample=(int)lrintf(samples[i]*32767);
        little(f,(uint16_t)sample,2);
    }
}
static void export_pcm(const char *prefix)
{
    const unsigned live=4096, tail=168192;
    FILE *before=witness_wav(prefix,"input",live);
    FILE *voice=witness_wav(prefix,"voice-filter",live);
    FILE *bus2=witness_wav(prefix,"BUS2",live);
    FILE *wet=witness_wav(prefix,"Reverb",live+tail);
    P4GoldenBiquad vf[2]={{0}},bp[2]={{0}},lp[2]={{0}};
    for (unsigned c=0;c<2;++c) {
        p4_golden_bandpass(&vf[c],700,3100,48000);
        p4_golden_bandpass(&bp[c],24,24000,48000);
        p4_golden_lowpass(&lp[c],24000,1,48000);
    }
    P4GoldenReverb *r=p4_golden_reverb_create(48000);assert(r);
    float input[512], filtered[512], routed[512], reverb[512];
    for (unsigned pos=0;pos<live+tail;pos+=256) {
        for (unsigned i=0;i<256;++i) {
            unsigned frame=pos+i;
            float x=frame<live ? .12f*(float)sin(6.283185307179586*1000*frame/48000)+
                                 .08f*(float)sin(6.283185307179586*8000*frame/48000)+
                                 .08f*(float)sin(6.283185307179586*23950*frame/48000) : 0;
            for (unsigned c=0;c<2;++c) {
                input[2*i+c]=x;
                if (pos<live) {
                    filtered[2*i+c]=p4_golden_filter_sample(&vf[c],x);
                    routed[2*i+c]=p4_golden_filter_sample(&lp[c],p4_golden_filter_sample(&bp[c],x));
                }
            }
        }
        if (pos<live) {
            witness_samples(before,input,256);witness_samples(voice,filtered,256);
            witness_samples(bus2,routed,256);
        }
        assert(p4_golden_reverb_process(r,input,reverb,256,pos>=live)==0);
        witness_samples(wet,reverb,256);
    }
    assert(p4_golden_reverb_process(r,input,reverb,256,1)==1);
    p4_golden_reverb_destroy(r);
    assert(!fclose(before) && !fclose(voice) && !fclose(bus2) && !fclose(wet));
    printf("Exported original synthetic DSP PCM witnesses: %s-*.wav\n",prefix);
}

int main(int argc, char **argv)
{
    rng_test();filters_test();envelope_pan_test();aisac_test();spatial_test();reverb_test();
    if (argc==2) export_pcm(argv[1]); else assert(argc==1);
    puts("Golden DSP: RNG, coefficients, impulse, pan, envelope, AISAC, spatial, Reverb tail passed");
    return 0;
}
