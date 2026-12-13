/* Committed cohort-4 contracts, not PS2 directory/file-index translation. */
#include "p4pc/golden_resources.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const char *const class_names[P4_GR_CLASS_COUNT] = {
    "event-polymovie", "event-script", "field-script", "field-grmd", "battle-boss",
    "skill-effects", "minimap", "staff", "effects", "facility", "model-field",
    "model-npc", "battle-root", "audio-bgm", "audio-env", "audio-event",
    "audio-battle", "audio-common"
};
const char *p4_golden_resource_class_name(P4GoldenResourceClass c)
{ return (unsigned)c < P4_GR_CLASS_COUNT ? class_names[c] : NULL; }
static int fail(char *reason, size_t capacity, const char *message)
{
    if (reason && capacity) snprintf(reason, capacity, "%s", message);
    return -1;
}
static int format(P4GoldenResourceRoute *r, const char *pattern, ...)
{
    va_list args;
    va_start(args, pattern);
    int n = vsnprintf(r->chain, sizeof r->chain, pattern, args);
    va_end(args);
    return n < 0 || (size_t)n >= sizeof r->chain ? -1 : 0;
}
static int logical(const char *name, size_t capacity)
{
    size_t n = 0, segment = 0;
    if (!name || !*name || *name == '/') return 0;
    while (n < capacity && name[n]) {
        unsigned char c = (unsigned char)name[n];
        if (c < 0x20 || c > 0x7e || c == ':' || c == '\\') return 0;
        if (c == '/') {
            if (!segment || (segment == 1 && name[n - 1] == '.') ||
                (segment == 2 && name[n - 2] == '.' && name[n - 1] == '.')) return 0;
            segment = 0;
        } else ++segment;
        ++n;
    }
    return n < capacity && segment && !(segment == 1 && name[n - 1] == '.') &&
        !(segment == 2 && name[n - 2] == '.' && name[n - 1] == '.');
}
uint32_t p4_golden_audio_partner(uint32_t bank, uint32_t voice,
    P4GoldenAudioBankState base, P4GoldenAudioBankState alternate)
{
    static const uint32_t from[] = {13,14,15,16,0}, to[] = {17,18,19,20,21};
    if (!voice || !base.ready || !alternate.ready) return bank;
    for (size_t i = 0; i < sizeof from / sizeof from[0]; ++i)
        if (bank == from[i]) return alternate.awb_only || alternate.cue_present ? to[i] : bank;
    return bank;
}
int p4_golden_resource_route(const P4GoldenResourceIdentity *i,
    P4GoldenResourceRoute *r, char *reason, size_t capacity)
{
    int result = -1;
    if (!i || !r || !p4_golden_resource_class_name(i->resource_class))
        return fail(reason, capacity, "invalid Golden resource producer");
    memset(r, 0, sizeof *r);
    switch (i->resource_class) {
    case P4_GR_EVENT_POLYMOVIE:
        if (i->kind >= 1 && i->kind <= 4) {
            static const char *const suffix[] = {"PM1", "PM2", "PM3", "PAK"};
            result = format(r, "event/e%03u/E%03u_%03u.%s", (i->id / 10u) * 10u,
                i->id, i->subscene, suffix[i->kind - 1]);
        }
        break;
    case P4_GR_EVENT_SCRIPT:
        if (i->operation != 2 || !i->matching_record) return 1;
        if (i->letter >= -33 && i->letter <= 61) result = format(r, "event_data/script/E%03u_%03u%c.bf",
            i->id, i->subscene, (int)('A' + i->letter));
        break;
    case P4_GR_FIELD_SCRIPT:
        if (i->id >= 131u) return 1;
        result = format(r, "field/script/comu%02u.bf", i->id);
        break;
    case P4_GR_FIELD_GRMD:
        if (i->kind == 0) result = format(r, "field/grmd/dobj%03u.AMD", i->id);
        else if (i->kind == 1 && i->group < 0) result = format(r, "field/grmd/fobj%03u.AMD", i->id);
        else if (i->kind == 1) result = format(r, "field/rmd/m%03u_%03u.AMD", (unsigned)i->group, i->id);
        break;
    case P4_GR_BATTLE_BOSS:
        result = format(r, "battle/boss/e%03X.bin", (unsigned)i->id);
        break;
    case P4_GR_SKILL_EFFECTS:
        if (i->flags & 1u) return 1;
        if (i->id <= 0xffffu)
            result = format(r, "skill/%03X.%s", (unsigned)i->id, i->work_flags & 1u ? "ACB" : "pac");
        break;
    case P4_GR_MINIMAP:
        if (i->kind == 0) result = format(r, "init_free.bin::smap/i_mini_map01x2.spr");
        else if (i->kind == 1) result = format(r, "init_free.bin::smap/symbol/smap_p.tmx");
        else if (i->kind == 2) result = format(r, "field/fld_smap.bin");
        break;
    case P4_GR_STAFF:
        result = format(r, "oped/p4gstaff.bin");
        break;
    case P4_GR_EFFECTS:
        if (i->kind == 0) result = format(r, "init_free.bin::system/effect/effpack.bin");
        else if (i->kind == 1) result = format(r, "init_free.bin::battle/effect/z0.tmx");
        else if (i->kind == 2 && i->id < 22u)
            result = format(r, "init_free.bin::system/effect/effpack.bin::GENERAL_%02u.tmx", i->id);
        break;
    case P4_GR_FACILITY:
        if (logical(i->logical_name, sizeof i->logical_name) && logical(i->parent_arc, sizeof i->parent_arc) &&
            !strncmp(i->logical_name, "facility/", 9) && !strncmp(i->parent_arc, "facility/", 9)) {
            const char *base = strrchr(i->logical_name, '/');
            result = format(r, "%s::%s", i->parent_arc, base + 1);
        }
        break;
    case P4_GR_MODEL_FIELD:
        if (i->id <= 0xffffu) result = format(r, "model/field/fc_%02u_%02u.AMD", i->id >> 8, i->id & 255u);
        break;
    case P4_GR_MODEL_NPC:
        if (i->npc_variant_ready && i->id <= 0xffffu && i->variant <= 6u)
            result = format(r, "model/%s/n%u_%u.AMD", i->id < 0xc50u ? "npc" : "npc2", i->id, i->variant);
        break;
    case P4_GR_BATTLE_ROOT:
        return fail(reason, capacity, "battle-root is a resource union, not a loadable root directory");
    case P4_GR_AUDIO_BGM:
    case P4_GR_AUDIO_ENV:
    case P4_GR_AUDIO_EVENT:
    case P4_GR_AUDIO_BATTLE:
        /* The producer supplies its real channel/cue. Voice-bank normalization
         * runs against actual readiness/CueTable presence through partner(). */
        if (i->channel < 0 || i->channel >= 16 || (i->variant != 0 && i->variant != 21)) break;
        if (i->resource_class == P4_GR_AUDIO_EVENT && i->kind == 1) {
            if (logical(i->logical_name, sizeof i->logical_name)) result = format(r, "%s", i->logical_name);
            r->bank = 1;
        } else {
            if (i->resource_class == P4_GR_AUDIO_BATTLE && i->kind == 1) {
                if (i->id > 0xffffu) break;
                int selected = p4_golden_boss_end_cue((uint16_t)i->id, &r->cue);
                if (selected) return selected;
                r->channel = 2;
            } else {
                r->cue = (uint32_t)i->cue;
                if (i->resource_class == P4_GR_AUDIO_EVENT || i->resource_class == P4_GR_AUDIO_BATTLE) r->cue += 1000u;
                r->channel = (uint32_t)i->channel;
            }
            r->bank = i->variant;
            result = format(r, "sound/adx2/%s/snd00_bgm.acb", r->bank == 21 ? "bgm_en" : "bgm");
            snprintf(r->companion, sizeof r->companion, "sound/adx2/%s/snd00_bgm.awb", r->bank == 21 ? "bgm_en" : "bgm");
        }
        if (i->resource_class == P4_GR_AUDIO_EVENT && i->kind == 1) r->channel = (uint32_t)i->channel;
        r->audio = 1;
        break;
    case P4_GR_AUDIO_COMMON:
        if (i->family > 1) return 1;
        r->audio = 1; r->bank = 4; r->channel = 4;
        r->cue = (i->family ? 20000u : 10000u) + 100u * i->sequence + i->id;
        result = format(r, "sound/adx2/comse/snd04_comse.acb");
        break;
    default: break;
    }
    if (result) return fail(reason, capacity, "invalid or unspecified Golden resource producer identity");
    if (reason && capacity) reason[0] = 0;
    return 0;
}
