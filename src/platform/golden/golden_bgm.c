#include "golden_bgm.h"
#include "golden_ps2_packs.h"
#include "p4pc/golden_audio.h"
#include "../config/p4cfg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int refuse(char *reason, size_t capacity, const char *text)
{
    if (reason && capacity) snprintf(reason, capacity, "%s", text);
    return -1;
}

/* ---- track -> cue (bgm-content-fingerprint-golden-vs-ps2.md, golden-bgm-content-map.json) ------------------------------------------------------------------
 * 0 = no claimed cue (the track stays silent). Claimed: the PS2 tracks whose audio CONTENT was confirmed against a Golden music wave (a spectral fingerprint, not a length
 * match): 46 of the 47 confirmed tracks. Track 93 (confirmed, but it is the part of cue 20 that starts 95.6 s in) is left silent: the route cannot start a cue part way.
 * The same-number tracks map to the cue of their number (a re-cut PS2 loop length is the same music); 54 -> cue 20 (the PS2 track is the first 169 s of it), 55 -> cue 16 (a
 * duplicate of 16), 86 -> cue 14. The probable (38, 41, 43, 44), partial and unmatched tracks stay silent. */
static const uint8_t track_cue[116] = {
    [1] = 1, [2] = 2, [3] = 3, [4] = 4, [5] = 5, [7] = 7, [8] = 8, [9] = 9, [10] = 10, [11] = 11, [12] = 12, [13] = 13, [14] = 14, [15] = 15, [16] = 16, [17] = 17, [18] = 18, [19] = 19, [20] = 20, [21] = 21, [22] = 22, [23] = 23, [24] = 24, [25] = 25, [26] = 26, [27] = 27, [28] = 28, [29] = 29, [30] = 30, [31] = 31, [32] = 32, [33] = 33, [34] = 34, [35] = 35, [36] = 36, [37] = 37, [39] = 39, [40] = 40, [42] = 42, [45] = 45, [46] = 46, [47] = 47, [48] = 48, [54] = 20, [55] = 16, [86] = 14};
unsigned p4_golden_bgm_cue_for_track(unsigned track)
{
    return track < sizeof track_cue ? track_cue[track] : 0;
}

/* ---- one wave ------------------------------------------------------------------------------------------------------------------------------------ */

int p4_golden_bgm_wave_to_adx(const uint8_t *hca, size_t hca_size, uint16_t subkey, uint32_t rate, unsigned channels, uint32_t samples,
                              int loop, uint32_t loop_start, uint32_t loop_end, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    P4GoldenHcaInfo info;
    P4GoldenHca *decoder = NULL;
    P4GoldenAdxEnc *encoder = NULL;
    int16_t *chunk = NULL;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (p4_golden_hca_info(hca, hca_size, &info)) return refuse(reason, capacity, "invalid HCA header or extent");
    if (info.rate != rate || info.channels != channels || info.frames < samples || !samples)
        return refuse(reason, capacity, "HCA format does not match the cue waveform metadata");
    if (loop && !loop_end && info.has_loop) { loop_start = info.loop_start; loop_end = info.loop_end; }
    loop = loop && loop_end > loop_start && loop_end <= samples;
    uint64_t key = 0;
    if (info.cipher == 56 && p4cfg_hca_key(&key) < 0) return refuse(reason, capacity, "invalid private HCA key setting");
    int result = p4_golden_hca_open(&decoder, hca, hca_size, key, subkey, reason, capacity);
    *(volatile uint64_t *)&key = 0;
    if (result) return -1;
    encoder = p4_golden_adx_enc_begin(samples, rate, channels, loop, loop_start, loop_end, reason, capacity);
    chunk = malloc(4096u * channels * sizeof *chunk);
    if (!encoder || !chunk) {
        if (encoder) p4_golden_adx_enc_abort(encoder);
        free(chunk);
        p4_golden_hca_close(decoder);
        return encoder ? refuse(reason, capacity, "out of memory") : -1;
    }
    for (uint32_t done = 0; done < samples; ) {
        uint32_t want = samples - done < 4096u ? samples - done : 4096u;
        int n = p4_golden_hca_pull(decoder, chunk, want);
        if (n <= 0 || p4_golden_adx_enc_push(encoder, chunk, (uint32_t)n)) {
            p4_golden_adx_enc_abort(encoder);
            free(chunk);
            p4_golden_hca_close(decoder);
            return refuse(reason, capacity, "HCA packet decode failed");
        }
        done += (uint32_t)n;
    }
    free(chunk);
    p4_golden_hca_close(decoder);
    return p4_golden_adx_enc_end(encoder, out, out_size);
}

/* ---- cue sheet + stream bank ---------------------------------------------------------------------------------------------------------------------- */

static uint64_t le(const uint8_t *p, unsigned width)
{
    uint64_t v = 0;
    for (unsigned i = 0; i < width; ++i) v |= (uint64_t)p[i] << (8 * i);
    return v;
}
/* AFS2 stream bank (golden_awb.c's rules): the wave bytes of `wave_id`, read by range so the 298 MB bank is never held. */
static int bank_wave(const P4GoldenBgmSource *source, uint32_t wave_id, uint8_t **bytes, size_t *size, uint16_t *subkey, char *reason, size_t capacity)
{
    uint8_t head[16];
    *bytes = NULL;
    if (!source->read_bank || source->bank_size < 16 || source->read_bank(source->user, 0, head, 16) || memcmp(head, "AFS2", 4))
        return refuse(reason, capacity, "stream bank is missing or is not an AFS2 bank");
    unsigned ow = head[5], iw = (unsigned)le(head + 6, 2);
    uint32_t count = (uint32_t)le(head + 8, 4), align = (uint32_t)le(head + 12, 2);
    if ((head[4] != 1 && head[4] != 2) || (ow != 2 && ow != 4 && ow != 8) || (iw != 2 && iw != 4) || !align || count > (1u << 20))
        return refuse(reason, capacity, "stream bank framing is not supported");
    size_t table = 16 + (size_t)count * iw + ((size_t)count + 1) * ow;
    uint8_t *header = malloc(table);
    if (!header) return refuse(reason, capacity, "out of memory");
    if (table > source->bank_size || source->read_bank(source->user, 0, header, table)) {
        free(header);
        return refuse(reason, capacity, "stream bank header is truncated");
    }
    *subkey = (uint16_t)le(head + 14, 2);
    for (uint32_t i = 0; i < count; ++i) {
        if (le(header + 16 + (size_t)i * iw, iw) != wave_id) continue;
        uint64_t start = le(header + 16 + (size_t)count * iw + (size_t)i * ow, ow);
        uint64_t end = le(header + 16 + (size_t)count * iw + ((size_t)i + 1) * ow, ow);
        free(header);
        start += (align - start % align) % align;
        if (start < table || start > end || end > source->bank_size || end - start > (256u << 20))
            return refuse(reason, capacity, "stream bank wave extent is invalid");
        *bytes = malloc((size_t)(end - start));
        if (!*bytes) return refuse(reason, capacity, "out of memory");
        if (source->read_bank(source->user, start, *bytes, (size_t)(end - start))) {
            free(*bytes);
            *bytes = NULL;
            return refuse(reason, capacity, "stream bank wave could not be read");
        }
        *size = (size_t)(end - start);
        return 0;
    }
    free(header);
    return refuse(reason, capacity, "the cue's wave is not in the stream bank");
}

int p4_golden_bgm_cue_to_adx(const P4GoldenBgmSource *source, unsigned cue_id, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    P4GoldenAcb acb;
    P4GoldenCue cue;
    P4GoldenCueWave wave;
    uint8_t *sheet = NULL, *payload = NULL;
    size_t sheet_size = 0, payload_size = 0;
    uint16_t subkey = 0;
    int result = -1;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!source || !source->read_cue_sheet || !out || !out_size) return refuse(reason, capacity, "no source");
    if (source->read_cue_sheet(source->user, &sheet, &sheet_size) || !sheet) return refuse(reason, capacity, "the BGM cue sheet could not be read");
    if (p4_golden_acb_open(&acb, sheet, sheet_size)) {
        free(sheet);
        return refuse(reason, capacity, "the BGM cue sheet is malformed");
    }
    if (p4_golden_acb_cue(&acb, cue_id, &cue)) { refuse(reason, capacity, "the cue is not in the BGM cue sheet"); goto done; }
    if (p4_golden_acb_resolve(&acb, &cue, &wave, 1) != 1) { refuse(reason, capacity, "the cue is not a single-wave cue"); goto done; }
    if (wave.streaming) {
        if (bank_wave(source, wave.id, &payload, &payload_size, &subkey, reason, capacity)) goto done;
    } else {
        const P4GoldenWave *w = p4_golden_awb_find(&acb.memory, wave.id);
        if (!w) { refuse(reason, capacity, "the cue's wave is not in the cue sheet's own bank"); goto done; }
        payload = malloc(w->payload.size ? w->payload.size : 1);
        if (!payload) { refuse(reason, capacity, "out of memory"); goto done; }
        memcpy(payload, w->payload.bytes, w->payload.size);
        payload_size = w->payload.size;
        subkey = acb.memory.subkey;
    }
    result = p4_golden_bgm_wave_to_adx(payload, payload_size, subkey, wave.rate, wave.channels, wave.samples, wave.loop, wave.loop_start, wave.loop_end,
                                       out, out_size, reason, capacity);
done:
    free(payload);
    p4_golden_acb_close(&acb);
    free(sheet);
    return result;
}

int p4_golden_bgm_track_to_adx(const P4GoldenBgmSource *source, unsigned track, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    unsigned cue = track >= 116 ? track : p4_golden_bgm_cue_for_track(track);   /* 116 and above: a cue id (1000 + n for SOUND/EVENT/EVE_nnn.ADX, n for ENV/ENV_nnn.ADX) */
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!cue) return 1;
    return p4_golden_bgm_cue_to_adx(source, cue, out, out_size, reason, capacity);
}
