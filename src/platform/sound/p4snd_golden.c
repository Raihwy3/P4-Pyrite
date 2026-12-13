/* Golden cue -> existing stream voice. PS2 mixer and ADX producers are untouched. */
#include "p4snd.h"
#include "p4pc/golden_audio.h"
#include "p4pc/game_mode.h"
#include "../config/p4cfg.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdatomic.h>
#include <string.h>
#pragma STDC FP_CONTRACT OFF

typedef struct P4SndGoldenLayer {
    P4GoldenHca *decoder;
    P4GoldenAdx *adx;
    P4SndVoice *voice;
    uint32_t channels, position;
    uint32_t frames, loop_start, loop_end;
    int eof, loop;
    P4GoldenDspParams dsp;
    P4GoldenBiquad filter[2];
    int16_t *ring;
    _Atomic uint32_t write, read;
    uint32_t read_local, start, output_frames;
    double fraction, step;
    float old_matrix[3][4];
    int filter_enabled;
} P4SndGoldenLayer;
struct P4SndGoldenCue {
    uint32_t count;
    _Atomic int failed;
    uint64_t origin, frames;
    uint32_t category_mask;
    unsigned acf_profile;
    unsigned legacy_dry_loop;
    struct P4SndGoldenCue *next;
    P4SndVoice *dsp_voice;
    P4GoldenReverb *reverb;
    P4GoldenBiquad bus_bandpass[2], bus_lowpass[2];
    int bus_bandpass_drained, bus_lowpass_drained;
    uint64_t dsp_clock;
    float *pending; /* optional native chunk, stored after the layer array */
    uint32_t pending_read, pending_count;
    unsigned bus_mask;
    float bus_matrix[4];
    int tail_effects;
    _Atomic int dsp_done;
    _Atomic uint64_t dsp_output_frames;
    int generated_done;
    P4SndGoldenLayer layers[];
};
/* Start/update/destroy are producer-thread serialized, including category
 * admission. Mixer callbacks touch only their own voice/ring state. */
static P4SndGoldenCue *category_cues;
static int refuse(char *reason, uint32_t capacity, const char *text)
{
    if (reason && capacity) snprintf(reason, capacity, "%s", text);
    return -1;
}
static const char *admit_categories(const P4GoldenAcb *acb, uint32_t mask)
{
    if (!mask) return NULL;
    uint32_t count2 = 0, count8 = 0, count9 = 0;
    for (const P4SndGoldenCue *q = category_cues; q; q = q->next) {
        if (q->failed || p4snd_golden_cue_done(q)) continue;
        if ((mask | q->category_mask) & ~((1u << 2) | (1u << 8) | (1u << 9)))
            return "pending:A3-category-contention: live category arbitration is OPEN";
        if (q->acf_profile != acb->dry_acf_profile)
            return "A3: registered ACF replacement while categories are active is not approved";
        if (((mask & (1u << 8)) && (q->category_mask & (1u << 9))) ||
            ((mask & (1u << 9)) && (q->category_mask & (1u << 8))))
            return "A3: competing same-group category arbitration is not approved";
        count2 += !!(q->category_mask & (1u << 2));
        count8 += !!(q->category_mask & (1u << 8));
        count9 += !!(q->category_mask & (1u << 9));
    }
    if (((mask & (1u << 2)) && count2 >= 4) ||
        ((mask & (1u << 8)) && count8 >= 1) ||
        ((mask & (1u << 9)) && count9 >= 2))
        return "A3: category instance capacity is exhausted; stealing is not approved";
    return NULL;
}
static uint64_t play_layers(P4SndGoldenCue *p, int on)
{
    if (p->dsp_voice) return p4snd_voices_play(&p->dsp_voice, 1, on);
    P4SndVoice *voices[P4_GOLDEN_CUE_MAX_WAVES];
    for (uint32_t i = 0; i < p->count; ++i) voices[i] = p->layers[i].voice;
    return p4snd_voices_play(voices, p->count, on);
}
static int voice_filter_live(const P4SndGoldenLayer *l)
{
    if (!l->filter_enabled) return 0;
    for (unsigned c = 0; c < l->channels; ++c)
        if (!p4_golden_filter_drained(&l->filter[c])) return 1;
    return 0;
}
static void pan_bus_frame(const float matrix[4], float *left, float *right)
{
    float l=*left, r=*right;
    *left=l*matrix[0]+r*matrix[2];
    *right=l*matrix[1]+r*matrix[3];
}

static void render_dsp_block(P4SndGoldenCue *p, float host_gain)
{
    float wet_buses[2][P4_GOLDEN_DSP_CHUNK * 2] = {{0}};
    float *buses[3] = {p->pending, wet_buses[0], wet_buses[1]};
    memset(p->pending,0,P4_GOLDEN_DSP_CHUNK*2*sizeof *p->pending);
    unsigned n = P4_GOLDEN_DSP_CHUNK;
    if (!p->tail_effects) {
        if (p->dsp_clock >= p->frames) {
            p->generated_done=1; p->pending_read=p->pending_count=0; return;
        }
        if (p->frames-p->dsp_clock < n) n=(unsigned)(p->frames-p->dsp_clock);
    }
    int voices_live = 0, bus_live[3] = {0};
    for (uint32_t k = 0; k < p->count; ++k) {
        P4SndGoldenLayer *l = &p->layers[k];
        uint64_t end = (uint64_t)l->start + l->output_frames;
        if (p->dsp_clock + n <= l->start) continue;
        if (p->dsp_clock >= end && !voice_filter_live(l)) continue;
        voices_live = 1;
        for (unsigned b=0;b<3;++b) if (l->dsp.sends[b]) bus_live[b] = 1;
        unsigned begin = p->dsp_clock < l->start ? (unsigned)(l->start - p->dsp_clock) : 0;
        unsigned render_end=n;
        if (!l->filter_enabled && end-p->dsp_clock < render_end)
            render_end=(unsigned)(end-p->dsp_clock);
        unsigned length = render_end - begin;
        float gain = 1, angle = 0;
        for (unsigned s = l->dsp.source_count; s-- > 0;) {
            const P4GoldenDspSource *source = &l->dsp.sources[s];
            gain *= source->gain; angle += source->angle;
            for (unsigned g = source->graph_first; g < source->graph_first+source->graph_count; ++g) {
                const P4GoldenAisacGraph *graph = &l->dsp.graphs[g];
                double clock = ((double)(p->dsp_clock+n)-(double)graph->origin)/48.0;
                float value = p4_golden_aisac_value(graph,(float)(clock*l->dsp.clock));
                if (graph->type == 1) gain *= value; else angle += value;
            }
        }
        gain = gain <= 0x1p-16f ? 0 : gain;
        gain *= host_gain;
        uint64_t elapsed = p->dsp_clock + render_end - l->start;
        gain *= p4_golden_envelope(&l->dsp,elapsed);
        float matrix[4], current[3][4], delta[3][4];
        p4_golden_pan_matrix(&l->dsp,l->channels,angle,gain,matrix);
        for (unsigned b = 0; b < 3; ++b) for (unsigned c = 0; c < 4; ++c) {
            current[b][c] = l->old_matrix[b][c];
            float target = matrix[c] * l->dsp.sends[b];
            delta[b][c] = (target-current[b][c])/length;
            l->old_matrix[b][c] = target;
        }
        uint32_t rd = l->read_local, wr = atomic_load_explicit(&l->write,memory_order_acquire);
        for (unsigned j = begin; j < render_end; ++j) {
            float source[2] = {0,0};
            if (p->dsp_clock+j < end) {
                uint32_t avail = wr-rd;
                if (!avail) { atomic_store(&p->failed,1); return; }
                for (unsigned c=0;c<l->channels;++c) {
                    float a=l->ring[(rd%8192)*l->channels+c];
                    float b=avail>1 ? l->ring[((rd+1)%8192)*l->channels+c] : a;
                    source[c]=(a+(b-a)*(float)l->fraction)*(1.0f/32768);
                }
                l->fraction+=l->step;
                while (l->fraction>=1) { l->fraction-=1; if (rd != wr) ++rd; }
            }
            for (unsigned c=0;c<l->channels;++c) {
                float x=l->filter_enabled ? p4_golden_filter_sample(&l->filter[c],source[c]) : source[c];
                for (unsigned b=0;b<3;++b) {
                    buses[b][2*j]+=x*current[b][2*c];
                    buses[b][2*j+1]+=x*current[b][2*c+1];
                }
            }
            for (unsigned b=0;b<3;++b) for (unsigned c=0;c<4;++c) current[b][c]+=delta[b][c];
        }
        if (p->dsp_clock+render_end >= end) { rd=wr; l->fraction=0; }
        l->read_local=rd; atomic_store_explicit(&l->read,rd,memory_order_release);
        for (unsigned c=0;c<l->channels;++c) p4_golden_filter_flush(&l->filter[c]);
    }
    int reverb_done=1, bandpass_done=1, lowpass_done=1;
    if (p->reverb) {
        float wet[P4_GOLDEN_DSP_CHUNK*2];
        reverb_done=p4_golden_reverb_process(p->reverb,buses[1],wet,n,!bus_live[1]);
        for (unsigned j=0;j<n;++j) {
            pan_bus_frame(p->bus_matrix,&wet[2*j],&wet[2*j+1]);
            buses[0][2*j]+=wet[2*j]; buses[0][2*j+1]+=wet[2*j+1];
        }
    }
    if (p->bus_mask & 4) {
        if (bus_live[2] && p->bus_bandpass_drained) for (unsigned c=0;c<2;++c) {
            memset(p->bus_bandpass[c].x,0,sizeof p->bus_bandpass[c].x);
            memset(p->bus_bandpass[c].y,0,sizeof p->bus_bandpass[c].y);
        }
        for (unsigned c=0;c<2;++c)
            bandpass_done &= !bus_live[2] && p4_golden_filter_drained(&p->bus_bandpass[c]);
        if (!bandpass_done && p->bus_lowpass_drained) for (unsigned c=0;c<2;++c) {
            memset(p->bus_lowpass[c].x,0,sizeof p->bus_lowpass[c].x);
            memset(p->bus_lowpass[c].y,0,sizeof p->bus_lowpass[c].y);
        }
        for (unsigned c=0;c<2;++c)
            lowpass_done &= bandpass_done && p4_golden_filter_drained(&p->bus_lowpass[c]);
        for (unsigned j=0;j<n;++j) {
            float wet[2]={0,0};
            for (unsigned c=0;c<2;++c) {
                float x=bandpass_done ? 0 : p4_golden_filter_sample(&p->bus_bandpass[c],buses[2][2*j+c]);
                if (!lowpass_done) wet[c]=p4_golden_filter_sample(&p->bus_lowpass[c],x);
            }
            pan_bus_frame(p->bus_matrix,&wet[0],&wet[1]);
            buses[0][2*j]+=wet[0]; buses[0][2*j+1]+=wet[1];
        }
        for (unsigned c=0;c<2;++c) {
            p4_golden_filter_flush(&p->bus_bandpass[c]); p4_golden_filter_flush(&p->bus_lowpass[c]);
        }
        p->bus_bandpass_drained=bandpass_done; p->bus_lowpass_drained=lowpass_done;
    }
    for (unsigned j=0;j<n;++j)
        pan_bus_frame(p->bus_matrix,&buses[0][2*j],&buses[0][2*j+1]);
    p->generated_done = p->dsp_clock >= p->frames && !voices_live && reverb_done && bandpass_done && lowpass_done;
    p->pending_read=0; p->pending_count=p->generated_done ? 0 : n;
    p->dsp_clock+=n;
}
static void render_dsp(void *context, float *out, uint32_t frames, float host_gain)
{
    P4SndGoldenCue *p=context;
    while (frames && !atomic_load(&p->failed)) {
        if (p->pending_read == p->pending_count) {
            if (p->generated_done) { atomic_store_explicit(&p->dsp_done,1,memory_order_release); return; }
            render_dsp_block(p,host_gain);
            if (atomic_load(&p->failed)) return;
            if (!p->pending_count) continue;
        }
        unsigned n=p->pending_count-p->pending_read; if (n>frames) n=frames;
        for (unsigned i=0;i<n*2;++i) out[i]+=p->pending[p->pending_read*2+i];
        atomic_fetch_add_explicit(&p->dsp_output_frames,n,memory_order_release);
        p->pending_read+=n; out+=n*2; frames-=n;
        if (!p->tail_effects && p->dsp_clock>=p->frames && p->pending_read==p->pending_count) {
            p->generated_done=1; atomic_store_explicit(&p->dsp_done,1,memory_order_release); return;
        }
    }
}
int p4snd_golden_cue_start_planned(P4SndGoldenCue **out, const P4GoldenAcb *acb,
                                   const P4GoldenAwb *stream_bank, const P4GoldenCuePlan *plan,
                                   int category, int loop, char *reason, uint32_t capacity)
{
    /* First branch: no key access, parse, allocation, registration or device on PS2. */
    if (p4_game_mode() != P4_GAME_MODE_GOLDEN) {
        if (out) *out = NULL;
        return refuse(reason, capacity, "Golden cue playback requires Golden mode");
    }
    if (!out) return -1;
    *out = NULL;
    if (!acb || !plan || plan->count > P4_GOLDEN_CUE_MAX_WAVES ||
        category < P4SND_CAT_MUSIC || category > P4SND_CAT_VOICE)
        return refuse(reason, capacity, "invalid prepared Golden cue");
    if (loop && plan->count > 1) return refuse(reason, capacity, P4_GOLDEN_LOOP_REFUSAL ": multi-wave loop override is not specified");
    const char *admission = admit_categories(acb, plan->category_mask);
    if (admission) return refuse(reason, capacity, admission);
    int dsp = 0;
    unsigned bus_mask=0;
    for (uint32_t i=0;i<plan->count;++i) {
        dsp |= plan->dsp[i].enabled;
        for (unsigned b=0;b<3;++b) if (plan->dsp[i].sends[b]) bus_mask |= 1u<<b;
    }
    if (dsp) {
        if (loop) return refuse(reason,capacity,"pending:A5-loop-stop: DSP waveform loop stop/release is OPEN");
        for (uint32_t i=0;i<plan->count;++i) if (plan->waves[i].loop)
            return refuse(reason,capacity,"pending:A5-loop-stop: authored DSP waveform loop lifetime is OPEN");
        for (const P4SndGoldenCue *q=category_cues;q;q=q->next)
            if (q->dsp_voice && !q->failed && !p4snd_golden_cue_done(q))
                return refuse(reason,capacity,"pending:A1-shared-dsp: concurrent registered DSP state arbitration is OPEN");
    }
    P4SndGoldenCue *p = calloc(1, sizeof *p + plan->count * sizeof *p->layers +
        (dsp ? P4_GOLDEN_DSP_CHUNK * 2 * sizeof(float) : 0));
    if (!p) return refuse(reason, capacity, "Golden audio allocation failed");
    p->count = plan->count;
    p->frames = plan->frames;
    p->category_mask = plan->category_mask;
    p->acf_profile = acb->dry_acf_profile;
    p->legacy_dry_loop=plan->legacy_dry_loop;
    if (dsp) {
        p->pending = (float *)(p->layers + plan->count);
        static const P4GoldenDspParams bus_pan={.distance=1,.pan_volume=1};
        p4_golden_pan_matrix(&bus_pan,2,0,1,p->bus_matrix);
        p->bus_mask=bus_mask;
        p->tail_effects=(bus_mask & 6)!=0;
        if (p->bus_mask & 2) {
            p->reverb=p4_golden_reverb_create(P4SND_RATE);
            if (!p->reverb) { p4snd_golden_cue_destroy(p); return refuse(reason,capacity,"Golden Reverb allocation failed"); }
        }
        if (p->bus_mask & 4) {
            p4_golden_bandpass(&p->bus_bandpass[0],24,24000,P4SND_RATE);
            p4_golden_lowpass(&p->bus_lowpass[0],24000,1,P4SND_RATE);
            p->bus_bandpass[1]=p->bus_bandpass[0];
            p->bus_lowpass[1]=p->bus_lowpass[0];
        }
        p->dsp_voice=p4snd_source_create(render_dsp,p);
        if (!p->dsp_voice) { p4snd_golden_cue_destroy(p); return refuse(reason,capacity,"Golden DSP voice allocation failed"); }
        p4snd_voice_set_category(p->dsp_voice,category);
    }
    for (uint32_t i = 0; i < plan->count; ++i) {
        const P4GoldenCueWave *w = &plan->waves[i];
        P4SndGoldenLayer *layer = &p->layers[i];
        const P4GoldenAwb *bank = w->streaming ? stream_bank : &acb->memory;
        const P4GoldenWave *wave = bank ? p4_golden_awb_find(bank, w->id) : NULL;
        P4GoldenHcaInfo info;
        const char *failure = NULL;
        if (!wave) failure = "Golden cue wave bank entry is missing";
        else if (p4_golden_hca_info(wave->payload.bytes, wave->payload.size, &info) ||
                 info.rate != w->rate || info.channels != w->channels || info.frames < w->samples)
            failure = "HCA format does not match cue waveform metadata";
        if (failure) {
            p4snd_golden_cue_destroy(p);
            return refuse(reason, capacity, failure);
        }
        layer->channels = info.channels;
        layer->frames = w->samples;
        layer->loop_start = w->loop_end ? w->loop_start : info.loop_start;
        layer->loop_end = w->loop_end ? w->loop_end : (info.has_loop ? info.loop_end : 0);
        layer->loop = loop && w->loop;
        if (layer->loop && (layer->loop_start >= layer->loop_end || layer->loop_end > w->samples)) {
            p4snd_golden_cue_destroy(p);
            return refuse(reason, capacity, "Golden cue loop metadata is missing or out of range");
        }
        uint64_t key = 0;
        if (info.cipher == 56 && p4cfg_hca_key(&key) < 0) {
            p4snd_golden_cue_destroy(p);
            return refuse(reason, capacity, "invalid private HCA key setting");
        }
        int result = p4_golden_hca_open(&layer->decoder, wave->payload.bytes, wave->payload.size, key, bank->subkey, reason, capacity);
        *(volatile uint64_t *)&key = 0;
        if (result) { p4snd_golden_cue_destroy(p); return result; }
        if (dsp) {
            layer->dsp=plan->dsp[i]; layer->start=plan->starts[i];
            layer->output_frames=(uint32_t)(((uint64_t)w->samples*P4SND_RATE+w->rate-1)/w->rate);
            layer->step=(double)w->rate/P4SND_RATE;
            layer->ring=calloc(8192*info.channels,sizeof *layer->ring);
            if (!layer->ring) { p4snd_golden_cue_destroy(p); return refuse(reason,capacity,"Golden DSP ring allocation failed"); }
            float lo=p4_golden_filter_cutoff(layer->dsp.lower), hi=p4_golden_filter_cutoff(layer->dsp.upper);
            layer->filter_enabled=lo!=24 || hi!=24000;
            p->tail_effects |= layer->filter_enabled;
            if (layer->filter_enabled) {
                p4_golden_bandpass(&layer->filter[0],lo,hi,P4SND_RATE);
                if (info.channels==2) layer->filter[1]=layer->filter[0];
            }
            continue;
        }
        layer->voice = p4snd_stream_create((int)info.channels, 8192);
        if (!layer->voice) {
            p4snd_golden_cue_destroy(p);
            return refuse(reason, capacity, "Golden audio voice allocation failed");
        }
        p4snd_voice_set_category(layer->voice, category);
        p4snd_voice_set_rate(layer->voice, info.rate);
        p4snd_voice_set_gain(layer->voice, 0, plan->gains[i], info.channels == 1 ? plan->gains[i] : 0);
        if (info.channels == 2) p4snd_voice_set_gain(layer->voice, 1, 0, plan->gains[i]);
        p4snd_stream_set_delay(layer->voice, plan->starts[i]);
    }
    if (p4snd_golden_cue_update(p)) {
        p4snd_golden_cue_destroy(p);
        return refuse(reason, capacity, "HCA packet decode failed");
    }
    if (!p->count && p->frames) p4snd_open(); /* timed event program, no invented waveform */
    p->origin = play_layers(p, 1);
    if (p->category_mask || p->dsp_voice) { p->next = category_cues; category_cues = p; }
    *out = p;
    return 0;
}
int p4snd_golden_cue_start(P4SndGoldenCue **out, const P4GoldenAcb *acb,
                           const P4GoldenAwb *stream_bank, uint32_t cue_id,
                           int category, int loop, char *reason, uint32_t capacity)
{
    if (out) *out = NULL;
    if (p4_game_mode() != P4_GAME_MODE_GOLDEN)
        return refuse(reason, capacity, "Golden cue playback requires Golden mode");
    P4GoldenCue cue;
    P4GoldenCuePlan plan;
    if (!out || !acb || p4_golden_acb_cue(acb,cue_id,&cue))
        return refuse(reason,capacity,"invalid or absent Golden cue");
    if (p4_golden_acb_plan(acb,&cue,stream_bank,&plan,reason,capacity)) return -1;
    return p4snd_golden_cue_start_planned(out,acb,stream_bank,&plan,category,loop,reason,capacity);
}

int p4snd_golden_awb_voice_start(P4SndGoldenCue **out, const P4GoldenAwb *bank,
                                 uint32_t wave_id, char *reason, uint32_t capacity)
{
    if (p4_game_mode() != P4_GAME_MODE_GOLDEN) {
        if (out) *out = NULL;
        return refuse(reason, capacity, "Golden voice playback requires Golden mode");
    }
    if (!out) return -1;
    *out = NULL;
    const P4GoldenWave *wave = bank ? p4_golden_awb_find(bank, wave_id) : NULL;
    if (!wave) return refuse(reason, capacity, "Golden voice bank entry is missing");
    P4SndGoldenCue *p = calloc(1, sizeof *p + sizeof *p->layers);
    if (!p) return refuse(reason, capacity, "Golden audio allocation failed");
    p->count = 1;
    P4SndGoldenLayer *layer = &p->layers[0];
    if (p4_golden_adx_open(&layer->adx, wave->payload.bytes, wave->payload.size)) {
        p4snd_golden_cue_destroy(p);
        return refuse(reason, capacity, "invalid or unsupported Golden ADX voice");
    }
    const P4GoldenAdxInfo *info = p4_golden_adx_format(layer->adx);
    layer->channels = info->channels;
    layer->frames = info->frames;
    layer->voice = p4snd_stream_create((int)info->channels, 8192);
    if (!layer->voice) { p4snd_golden_cue_destroy(p); return refuse(reason, capacity, "Golden audio voice allocation failed"); }
    p4snd_voice_set_category(layer->voice, P4SND_CAT_VOICE);
    p4snd_voice_set_rate(layer->voice, info->rate);
    p4snd_voice_set_gain(layer->voice, 0, 1, info->channels == 1 ? 1 : 0);
    if (info->channels == 2) p4snd_voice_set_gain(layer->voice, 1, 0, 1);
    if (p4snd_golden_cue_update(p)) {
        p4snd_golden_cue_destroy(p);
        return refuse(reason, capacity, "Golden ADX packet decode failed");
    }
    play_layers(p, 1);
    *out = p;
    return 0;
}
static uint32_t layer_room(const P4SndGoldenLayer *l)
{
    if (!l->ring) return p4snd_stream_room(l->voice);
    return 8192-(atomic_load_explicit(&l->write,memory_order_relaxed)-
                 atomic_load_explicit(&l->read,memory_order_acquire));
}
static int update_layer(P4SndGoldenLayer *layer, int16_t *interleaved, int16_t *channel)
{
    while (!layer->eof && layer_room(layer)) {
        uint32_t n = layer_room(layer);
        uint32_t end = layer->loop ? layer->loop_end : layer->frames;
        if (n > 1024) n = 1024;
        if (n > end - layer->position) n = end - layer->position;
        if (!n) {
            if (!layer->loop) { layer->eof = 1; break; }
            if (p4_golden_hca_seek(layer->decoder, layer->loop_start)) return -1;
            layer->position = layer->loop_start;
            continue;
        }
        int got = layer->decoder ? p4_golden_hca_pull(layer->decoder, interleaved, n) :
                                   p4_golden_adx_pull(layer->adx, interleaved, n);
        if (got <= 0) return -1;
        if (layer->ring) {
            uint32_t wr=atomic_load_explicit(&layer->write,memory_order_relaxed);
            for (int i=0;i<got;++i) for (unsigned c=0;c<layer->channels;++c)
                layer->ring[((wr+(uint32_t)i)%8192)*layer->channels+c]=interleaved[i*layer->channels+c];
            atomic_store_explicit(&layer->write,wr+(uint32_t)got,memory_order_release);
        } else {
            for (uint32_t c = 0; c < layer->channels; ++c) {
                for (int i = 0; i < got; ++i) channel[i] = interleaved[(size_t)i * layer->channels + c];
                p4snd_stream_write(layer->voice, (int)c, 0, channel, (uint32_t)got);
            }
            p4snd_stream_commit(layer->voice, (uint32_t)got);
        }
        layer->position += (uint32_t)got;
    }
    return 0;
}
int p4snd_golden_cue_update(P4SndGoldenCue *p)
{
    if (!p || p->failed) return -1;
    if (!p->count) return 0;
    int16_t interleaved[1024 * 2], channel[1024];
    for (uint32_t i = 0; i < p->count; ++i) {
        if (update_layer(&p->layers[i], interleaved, channel)) {
            p->failed = 1;
            /* A corrupt layer must not leave a partially playing cue behind. */
            play_layers(p, 0);
            for (uint32_t j = 0; j < p->count; ++j)
                if (p->layers[j].voice) p4snd_stream_flush(p->layers[j].voice);
            return -1;
        }
    }
    return 0;
}
int p4snd_golden_cue_done(const P4SndGoldenCue *p)
{
    if (!p || p->failed) return 0;
    if (p->dsp_voice) return atomic_load_explicit(&p->dsp_done,memory_order_acquire);
    if (p->frames && p4snd_frames_snapshot() - p->origin < p->frames) return 0;
    for (uint32_t i = 0; i < p->count; ++i)
        if (!p->layers[i].eof || p4snd_stream_data(p->layers[i].voice) ||
            p4snd_stream_delay(p->layers[i].voice)) return 0;
    return 1;
}
uint64_t p4snd_golden_cue_output_frames(const P4SndGoldenCue *p)
{
    if (!p) return 0;
    return p->dsp_voice ? atomic_load_explicit(&p->dsp_output_frames,memory_order_acquire) : p->frames;
}
const char *p4snd_golden_cue_fallback(const P4SndGoldenCue *p, const char **refusal_id)
{
    int fallback=p && p->legacy_dry_loop;
    if (refusal_id) *refusal_id=fallback ? P4_GOLDEN_LOOP_REFUSAL : NULL;
    return fallback ? P4_GOLDEN_LEGACY_DRY_LOOP_FALLBACK : NULL;
}
void p4snd_golden_cue_destroy(P4SndGoldenCue *p)
{
    if (!p) return;
    P4SndGoldenCue **link = &category_cues;
    while (*link && *link != p) link = &(*link)->next;
    if (*link) *link = p->next;
    p4snd_voice_destroy(p->dsp_voice);
    p4_golden_reverb_destroy(p->reverb);
    for (uint32_t i = 0; i < p->count; ++i) {
        p4snd_voice_destroy(p->layers[i].voice);
        p4_golden_hca_close(p->layers[i].decoder);
        p4_golden_adx_close(p->layers[i].adx);
        free(p->layers[i].ring);
    }
    free(p);
}
