/* Clean-room DSP laws: docs/golden_mode/specs/re/acb-sequence-playback.md. */
#include "p4pc/golden_dsp.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#pragma STDC FP_CONTRACT OFF

static float bits(uint32_t u) { float f; memcpy(&f, &u, sizeof f); return f; }
static float bound(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static float befloat(const uint8_t *p)
{
    return bits((uint32_t)p[0]<<24 | (uint32_t)p[1]<<16 | (uint32_t)p[2]<<8 | p[3]);
}
void p4_golden_rng_seed(P4GoldenRng *r, uint32_t s)
{
    r->x = 0x6c078965u * (s ^ (s >> 30));
    r->y = 0x6c078965u * (r->x ^ (r->x >> 30)) + 1;
    r->z = 0x6c078965u * (r->y ^ (r->y >> 30)) + 2;
    r->w = 0x6c078965u * (r->z ^ (r->z >> 30)) + 3;
}
uint32_t p4_golden_rng_next(P4GoldenRng *r)
{
    uint32_t t = r->x ^ (r->x << 11);
    uint32_t v = r->w ^ (r->w >> 19) ^ t ^ (t >> 8);
    r->x = r->y; r->y = r->z; r->z = r->w; r->w = v;
    return v;
}
int p4_golden_rng_range(void *state, uint32_t upper, uint32_t *value)
{
    if (!state || !value || upper == UINT32_MAX) return -1;
    *value = p4_golden_rng_next(state) % (upper + 1);
    return 0;
}
void p4_golden_rng_player(P4GoldenRng player[2], P4GoldenRng global[2], unsigned worker)
{
    uint32_t seed;
    for (unsigned i = 0; i < 2; ++i) {
        p4_golden_rng_range(&global[!!worker], INT32_MAX, &seed);
        p4_golden_rng_seed(&player[i], seed);
    }
}

typedef struct Complex { double r, i; } Complex;
static Complex mul(Complex a, Complex b) { return (Complex){a.r*b.r-a.i*b.i, a.r*b.i+a.i*b.r}; }
static Complex divc(Complex a, Complex b)
{
    double d = b.r*b.r + b.i*b.i;
    return (Complex){(a.r*b.r+a.i*b.i)/d, (a.i*b.r-a.r*b.i)/d};
}
void p4_golden_bandpass(P4GoldenBiquad *f, float lower, float upper, unsigned rate)
{
    double fs = rate, lo = fmax(lower, 10), hi = fmin(upper, fs*0.5-100);
    if (lo > hi-1) {
        f->a[0] = f->a[1] = f->b[0] = f->b[1] = f->b[2] = 0;
        return;
    }
    const double pi = 3.14159265358979323846, tau = 6.28318530717958647692;
    double t = (1.0/fs)*pi;
    double qlo = (1/t)*tan(t*lo), qhi = (1/t)*tan(t*hi);
    double d = qhi*tau-qlo*tau, c = ((qlo*tau)*qhi)*tau;
    double root = sqrt(c), delta = d*d + (root*root)*(-4);
    Complex poles[2];
    if (delta > 0) {
        poles[0] = (Complex){(-d+sqrt(delta))/2,0};
        poles[1] = (Complex){(-d-sqrt(delta))/2,0};
    } else {
        poles[0] = (Complex){-d/2,sqrt(-delta)/2};
        poles[1] = (Complex){-d/2,-sqrt(-delta)/2};
    }
    Complex gain = {d,0}, mapped[2];
    for (unsigned i = 0; i < 2; ++i) {
        Complex denominator = {2-poles[i].r/fs,-poles[i].i/fs};
        mapped[i] = divc((Complex){2+poles[i].r/fs,poles[i].i/fs},denominator);
        gain = mul(gain,divc((Complex){1/fs,0},denominator));
    }
    gain = mul(gain,(Complex){2/(1/fs),0});
    float a0 = 1;
    f->a[0] = (float)(-mapped[0].r-mapped[1].r)/a0;
    f->a[1] = (float)mul(mapped[0],mapped[1]).r/a0;
    f->b[0] = (float)gain.r/a0; f->b[1] = 0; f->b[2] = (float)-gain.r/a0;
}
void p4_golden_lowpass(P4GoldenBiquad *f, float cutoff, float q, unsigned rate)
{
    q = bound(q,0,10); if (q < .001f) q = .001f;
    cutoff = bound(cutoff,10,rate*.5f-100);
    float w = (cutoff*bits(0x40c90fdb))/rate;
    float s = sinf(w), c = cosf(w), alpha = s/(q+q), a0 = 1+alpha;
    f->a[0] = (-2*c)/a0; f->a[1] = (1-alpha)/a0;
    f->b[0] = ((1-c)*.5f)/a0; f->b[1] = (1-c)/a0; f->b[2] = f->b[0];
}
float p4_golden_filter_sample(P4GoldenBiquad *f, float x)
{
    float y = f->b[0]*x + f->b[1]*f->x[0] + f->b[2]*f->x[1]
            - f->a[0]*f->y[0] - f->a[1]*f->y[1];
    f->x[1] = f->x[0]; f->x[0] = x; f->y[1] = f->y[0]; f->y[0] = y;
    return y;
}
int p4_golden_filter_drained(const P4GoldenBiquad *f)
{
    return fabsf(f->x[0]) <= 0x1p-15f && fabsf(f->x[1]) <= 0x1p-15f &&
           fabsf(f->y[0]) <= 0x1p-15f && fabsf(f->y[1]) <= 0x1p-15f;
}
void p4_golden_filter_flush(P4GoldenBiquad *f)
{
    for (unsigned i = 0; i < 2; ++i) if (fabsf(f->y[i]) < 1e-24f) f->y[i] = 0;
}
float p4_golden_filter_cutoff(float k)
{
    if (k <= 0x1p-16f) return 24;
    if (k >= 1-0x1p-16f) return 24000;
    return bound(exp2f((k*2.1735804080963135f+1)*4.5849624f),24,24000);
}
float p4_golden_aisac_value(const P4GoldenAisacGraph *g, float t)
{
    unsigned i = 0;
    while (i+1 < g->points && t > befloat(g->controls+4*i)) ++i;
    float divisor = g->type == 1 ? 10000.0f : 10.0f;
    int16_t n = (int16_t)((unsigned)g->destinations[2*i]<<8 | g->destinations[2*i+1]);
    float y = n/divisor;
    if (!i || t >= befloat(g->controls+4*i)) return y;
    int16_t prev = (int16_t)((unsigned)g->destinations[2*i-2]<<8 | g->destinations[2*i-1]);
    float a = prev/divisor;
    float dy = y-a, dx = befloat(g->controls+4*i)-befloat(g->controls+4*i-4);
    float dt = t-befloat(g->controls+4*i-4);
    return a + dt*(dy/dx);
}
static float sinapprox(float x)
{
    float z = x*x;
    return x*(1-z/6*(1-z/20*(1-z/42*(1-z/72))));
}
static float cosapprox(float x)
{
    float z = x*x;
    return 1-z/2*(1-z/12*(1-z/30*(1-z/56)));
}
void p4_golden_pan_matrix(const P4GoldenDspParams *p, unsigned channels, float angle, float gain, float m[4])
{
    memset(m,0,4*sizeof *m);
    float distance = bound(fabsf(p->distance),0,1);
    if (p->distance < 0) angle += 180;
    if (gain < 0) gain = 0;
    for (unsigned ch = 0; ch < channels; ++ch) {
        float a = angle + (channels == 2 ? (ch ? 30 : -30) : 0);
        a = fmodf(a,360); if (a <= -180) a += 360; if (a > 180) a -= 360;
        float theta;
        unsigned low, high;
        if (a >= -30 && a <= 30) { theta = (a+30)/60; low = 0; high = 1; }
        else { if (a < -30) a += 360; theta = (a-30)/300; low = 1; high = 0; }
        theta *= bits(0x3fc90fdb);
        float base = (1-distance)*sqrtf(.5f);
        m[ch*2+low] = (base+cosapprox(theta)*distance)*p->pan_volume*gain;
        m[ch*2+high] = (base+sinapprox(theta)*distance)*p->pan_volume*gain;
        float center = p->center*gain*(channels == 1 ? bits(0x3f353bef) : bits(0x3f004dce));
        m[ch*2] += center; m[ch*2+1] += center;
    }
}
float p4_golden_envelope(const P4GoldenDspParams *p, uint64_t frame)
{
    uint64_t delay = (uint64_t)(p->delay*48), attack = (uint64_t)(p->attack*48);
    uint64_t hold = (uint64_t)(p->hold*48), decay = (uint64_t)(p->decay*48);
    if (frame < delay) return 0;
    frame -= delay;
    if (frame < attack) return (float)frame/(float)attack;
    frame -= attack;
    if (frame < hold) return 1;
    frame -= hold;
    if (frame < decay) return 1+(p->sustain-1)*((float)frame/(float)decay);
    return p->sustain;
}
float p4_golden_release_gain(float captured, float ms, uint32_t frame)
{
    uint32_t n = (uint32_t)(fmaxf(ms,5)*48);
    return frame >= n ? 0 : captured*(1-(float)frame/n);
}
static float dot(const float a[3], const float b[3]) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
int p4_golden_spatial(const P4GoldenDspParams *p, const P4GoldenSpatialInput *s, P4GoldenSpatialOutput *o)
{
    if (s->radius < 0 || s->interior < 0) return -1;
    float rv[3], rp[3];
    for (unsigned i=0;i<3;++i) {
        rv[i] = s->source[i]-(s->listener[i]+(s->focus[i]-s->listener[i])*s->volume_focus);
        rp[i] = s->source[i]-(s->listener[i]+(s->focus[i]-s->listener[i])*s->direction_focus);
    }
    float dv = sqrtf(dot(rv,rv))*s->distance_factor, dp = sqrtf(dot(rp,rp))*s->distance_factor;
    float cone = 1, norm = sqrtf(dot(rp,rp)*dot(s->source_forward,s->source_forward));
    if (s->attenuation && norm && p->inner < bits(0x40490fd9)) {
        float c = -dot(rp,s->source_forward)/norm, ci=cosapprox(p->inner), co=cosapprox(p->outer);
        if (c <= co) cone = s->outside;
        else if (c < ci) cone = s->outside+(1-s->outside)*fminf((p->outer-acosf(c))/(p->outer-p->inner),1);
    }
    float u = dv <= p->min_distance ? 0 : dv >= p->max_distance ? 1 :
              (dv-p->min_distance)/(p->max_distance-p->min_distance);
    float attenuation = 1;
    if (s->attenuation && s->curve_mode == 2) {
        if (dv >= p->max_distance) attenuation = 0;
        else if (dv > p->min_distance) attenuation = expf(u*bits(0xc0adf854)+2.7182817f)/15.154263f;
    }
    o->gain = p->spatial_gain*cone*attenuation; o->normalized_distance=u;
    o->spread = dp <= s->radius ? 0 : dp <= s->radius+s->interior ? (dp-s->radius)/s->interior : 1;
    float cross[3] = {s->up[1]*s->forward[2]-s->up[2]*s->forward[1],
                      s->up[2]*s->forward[0]-s->up[0]*s->forward[2],
                      s->up[0]*s->forward[1]-s->up[1]*s->forward[0]};
    float h=dot(rp,s->forward), q=dot(rp,cross);
    o->angle = atan2f(q,h)*360/bits(0x40c90fdb); if (s->handed) o->angle = -o->angle;
    o->elevation = atan2f(dot(rp,s->up),sqrtf(h*h+q*q))*360/bits(0x40c90fdb);
    o->doppler=1;
    if (dv && s->velocity_unit && p->doppler) {
        float c=340*s->velocity_unit, den=c+dot(rv,s->source_velocity)/dv, num=c+dot(rv,s->listener_velocity)/dv;
        if (den>0 && num>0) o->doppler=powf(num/den,p->doppler);
    }
    o->priority=s->distance_priority ? (int)(u*(-255)) : 0;
    return 0;
}

typedef struct Ring { float *data; unsigned length, write, read; } Ring;
struct P4GoldenReverb {
    unsigned rate, tail, ended;
    Ring pre, ap[5], comb[9];
    P4GoldenBiquad damping[9];
    float feedback[9];
};
static const uint32_t scales[9]={0x3f8315f0,0x3f24e67c,0x3f334a1f,0x3f4895e7,0x3f69f7f1,0x3f953752,0x3fb2db9c,0x3fa39af5,0x3f8bdcf4};
static const uint32_t aptimes[5]={0x40f9999a,0x3fa7ae14,0x40d0f5c3,0x411851ec,0x40700000};
static const uint32_t cutoffs[9]={0x3f40bae4,0x3f836827,0x3f5b02ec,0x3faf3589,0x3f7e0da1,0x3f908c2b,0x3f6c8846,0x3f497d91,0x3f94ed82};
static const uint32_t tapsl[9]={0x3fcccccd,0xbfa66666,0x3f800000,0xbf44ec4f,0x3f200000,0x3fb33333,0x3f36db6e,0x3fe66666,0x3f0e38e4};
static const uint32_t tapsr[9]={0x3f200000,0x3f44ec4f,0x3f800000,0x3fa66666,0x3fcccccd,0x3f36db6e,0x3fb33333,0x3f0e38e4,0x3fe66666};
static unsigned prime(unsigned n)
{
    for (;;++n) {
        if (n<2) continue;
        unsigned d;
        for (d=2;d<=n/d;++d) if (n%d==0) break;
        if (d>n/d) return n;
    }
}
static int ring_create(Ring *r, unsigned capacity, unsigned delay)
{
    r->length=(capacity+256+15)&~15u;
    r->data=calloc(r->length,sizeof *r->data);
    if (!r->data) return -1;
    r->write=capacity/2;
    if (delay<16) delay=16; if (delay>capacity) delay=capacity;
    r->read=(r->write+r->length-delay)%r->length;
    return 0;
}
static float ring_step(Ring *r, float input)
{
    float v=r->data[r->read]; r->data[r->write]=input;
    if (++r->read==r->length) r->read=0;
    if (++r->write==r->length) r->write=0;
    return v;
}
P4GoldenReverb *p4_golden_reverb_create(unsigned rate)
{
    if (rate<1000) return NULL;
    P4GoldenReverb *r=calloc(1,sizeof *r); if (!r) return NULL;
    r->rate=rate; r->tail=(unsigned)(3500.0f*rate/1000);
    if (ring_create(&r->pre,rate,(unsigned)(20.0f*rate/1000))) goto bad;
    for (unsigned i=0;i<5;++i) {
        unsigned delay=(unsigned)(bits(aptimes[i])*rate/1000);
        if (ring_create(&r->ap[i],delay<16?16:delay,delay)) goto bad;
    }
    for (unsigned i=0;i<9;++i) {
        unsigned capacity=prime((unsigned)((50.0f/334*1000)*bits(scales[i])*rate/1000));
        unsigned delay=prime((unsigned)((10.0f/334*1000)*bits(scales[i])*rate/1000));
        if (ring_create(&r->comb[i],capacity,delay)) goto bad;
        r->feedback[i]=bound((float)pow(.001,(double)((float)delay/rate*1000)/2000),-.99f,.99f);
        p4_golden_bandpass(&r->damping[i],0,8000*bits(cutoffs[i]),rate);
    }
    return r;
bad:
    p4_golden_reverb_destroy(r); return NULL;
}
void p4_golden_reverb_destroy(P4GoldenReverb *r)
{
    if (!r) return;
    free(r->pre.data);
    for (unsigned i=0;i<5;++i) free(r->ap[i].data);
    for (unsigned i=0;i<9;++i) free(r->comb[i].data);
    free(r);
}
void p4_golden_reverb_reset(P4GoldenReverb *r)
{
    memset(r->pre.data,0,r->pre.length*sizeof(float));
    for (unsigned i=0;i<5;++i) memset(r->ap[i].data,0,r->ap[i].length*sizeof(float));
    for (unsigned i=0;i<9;++i) {
        memset(r->comb[i].data,0,r->comb[i].length*sizeof(float));
        memset(r->damping[i].x,0,sizeof r->damping[i].x); memset(r->damping[i].y,0,sizeof r->damping[i].y);
    }
    r->ended=0;
}
int p4_golden_reverb_process(P4GoldenReverb *r, const float *in, float *out, unsigned n, int ended)
{
    if (!r || n>P4_GOLDEN_DSP_CHUNK) return -1;
    memset(out,0,n*2*sizeof *out);
    if (ended) { if (r->ended>r->tail) return 1; r->ended+=n; }
    else { if (r->ended>r->tail) p4_golden_reverb_reset(r); r->ended=0; }
    float g=bits(0x3f1e353f);
    for (unsigned j=0;j<n;++j) {
        float x=ended ? 0 : (in[j*2]+in[j*2+1])*bits(0x3da1907f);
        if (!j) x+=0x1p-20f;
        /* The scratch[1] subtraction precedes and is overwritten by the ring copy. */
        x=ring_step(&r->pre,x);
        for (unsigned i=0;i<5;++i) {
            float d=r->ap[i].data[r->ap[i].read];
            ring_step(&r->ap[i],x+g*d); x=(1-g*g)*d-g*x;
        }
        float l=0, rr=0;
        for (unsigned i=0;i<9;++i) {
            float d=r->comb[i].data[r->comb[i].read];
            float z=p4_golden_filter_sample(&r->damping[i],d);
            ring_step(&r->comb[i],x+r->feedback[i]*z);
            if (!i) { l=d*bits(tapsl[i]); rr=d*bits(tapsr[i]); }
            else { l+=d*bits(tapsl[i]); rr+=d*bits(tapsr[i]); }
        }
        out[j*2]=l; out[j*2+1]=rr;
    }
    for (unsigned i=0;i<9;++i) p4_golden_filter_flush(&r->damping[i]);
    return 0;
}
