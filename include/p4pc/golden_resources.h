/* Cohort-4 Golden-domain producers. No PS2 index/sector or host guest pointer. */
#ifndef P4PC_GOLDEN_RESOURCES_H
#define P4PC_GOLDEN_RESOURCES_H
#include "p4pc/golden_source.h"
#include "p4pc/os.h"

typedef enum P4GoldenResourceClass {
    P4_GR_EVENT_POLYMOVIE, P4_GR_EVENT_SCRIPT, P4_GR_FIELD_SCRIPT,
    P4_GR_FIELD_GRMD, P4_GR_BATTLE_BOSS, P4_GR_SKILL_EFFECTS, P4_GR_MINIMAP,
    P4_GR_STAFF, P4_GR_EFFECTS, P4_GR_FACILITY, P4_GR_MODEL_FIELD,
    P4_GR_MODEL_NPC, P4_GR_BATTLE_ROOT, P4_GR_AUDIO_BGM, P4_GR_AUDIO_ENV,
    P4_GR_AUDIO_EVENT, P4_GR_AUDIO_BATTLE, P4_GR_AUDIO_COMMON, P4_GR_CLASS_COUNT
} P4GoldenResourceClass;
/* Captured by value at creation; the owning task supplies Golden selectors.
 * kind: PM1/2/3=1/2/3, PAK=4; GRMD dobj=0/context=1;
 * minimap SPR/TMX/map bank=0/1/2; effects EFFPACK/Z0/GENERAL=0/1/2.
 * Script operation/matching_record gate is explicit. Facility paths are full
 * names within an explicitly qualified ARC, never a global basename search. */
typedef struct P4GoldenResourceIdentity {
    P4GoldenResourceClass resource_class;
    uint32_t id, subscene, variant, kind, flags, work_flags;
    int32_t group, channel, cue;
    uint32_t operation, matching_record, dispatch_argument;
    int16_t letter;
    uint32_t family, sequence, voice;
    unsigned npc_variant_ready;
    char logical_name[256], parent_arc[256];
} P4GoldenResourceIdentity;
typedef struct P4GoldenResourceRoute {
    char chain[768]; /* full logical chain; nested members separated by :: */
    char companion[768]; /* external AWB, empty for embedded banks/non-audio */
    uint32_t bank, cue, channel;
    int audio;
} P4GoldenResourceRoute;
const char *p4_golden_resource_class_name(P4GoldenResourceClass resource_class);
/* 0 request produced; 1 actual disabled/gated branch; -1 invalid/unqualified.
 * No missing-asset alias, clamping, PS2 roster cap, or cue-name parsing. */
int p4_golden_resource_route(const P4GoldenResourceIdentity *identity,
    P4GoldenResourceRoute *route, char *reason, size_t capacity);

typedef struct P4GoldenResources {
    P4GoldenCpk archives[2]; /* English then base, exact-member composition */
    P4OSFileIdentity revisions[2];
    size_t live_requests;
} P4GoldenResources;
typedef struct P4GoldenResourceRequest P4GoldenResourceRequest;
int p4_golden_resources_open(P4GoldenResources *resources, const char *directory,
    char *reason, size_t capacity);
/* Refuses while any pending/ready request owns source bytes. */
int p4_golden_resources_close(P4GoldenResources *resources);
/* A successful submission is PENDING even though the host read is immediate.
 * Completion publishes only through the unhooked scheduler frame boundary.
 * This byte-source API does not attest AMD/ACB/SPR consumer compatibility. */
int p4_golden_resource_submit(P4GoldenResources *resources,
    const P4GoldenResourceIdentity *identity, P4GoldenResourceRequest **request,
    char *reason, size_t capacity);
/* 0 pending, 1 ready, -1 failed. No partial bytes are exposed before READY. */
int p4_golden_resource_poll(const P4GoldenResourceRequest *request);
const uint8_t *p4_golden_resource_bytes(const P4GoldenResourceRequest *request, size_t *size);
const uint8_t *p4_golden_resource_companion(const P4GoldenResourceRequest *request, size_t *size);
const P4GoldenResourceIdentity *p4_golden_resource_identity(const P4GoldenResourceRequest *request);
const P4GoldenResourceRoute *p4_golden_resource_resolved(const P4GoldenResourceRequest *request);
int p4_golden_resource_retain(P4GoldenResourceRequest *request);
void p4_golden_resource_release(P4GoldenResourceRequest *request);

typedef struct P4GoldenNpcSelectors {
    uint32_t f0, f1, context;
    unsigned has_f0, has_f1, has_context;
} P4GoldenNpcSelectors;
uint32_t p4_golden_npc_flags(int16_t day_argument, int16_t current_day, uint8_t calendar_byte);
int p4_golden_npc_field_context(uint16_t group, uint16_t field);
int p4_golden_npc_variant(const uint8_t *definition, size_t size, uint16_t id,
    const P4GoldenNpcSelectors *selectors, uint32_t *variant);
/* 0 submits exact cue, 1 submits nothing, -1 invalid output. */
int p4_golden_boss_end_cue(uint16_t boss_id, uint32_t *cue);

/* Native SYSTEM/Voice replacement in the player's existing INI lifecycle.
 * Missing setting hydrates the specified zero default; malformed values refuse.
 * A successful setter persists before publishing state. Pending identities keep
 * the raw Voice snapshot their owning task captured at request creation. */
int p4_golden_voice_load(char *reason, size_t capacity);
uint32_t p4_golden_voice_get(void);
int p4_golden_voice_set(uint32_t value);

/* Raw persisted Voice state is not text locale. Partner selection requires
 * actual bank readiness and actual CueId membership, never AWB row indices. */
typedef struct P4GoldenAudioBankState { unsigned ready, awb_only, cue_present; } P4GoldenAudioBankState;
uint32_t p4_golden_audio_partner(uint32_t bank, uint32_t voice,
    P4GoldenAudioBankState base, P4GoldenAudioBankState alternate);
#endif
