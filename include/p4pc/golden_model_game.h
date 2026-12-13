/* Golden model loader integration. No serialized host ownership or PS2 fallback. */
#ifndef P4PC_GOLDEN_MODEL_GAME_H
#define P4PC_GOLDEN_MODEL_GAME_H
#include <stddef.h>
#include <stdint.h>
/* A producer captures these inputs before requesting a model. Absent inputs
 * are not zero/default selectors; M11m owns their live costume/calendar state. */
typedef struct P4GoldenModelSelectors {
    unsigned character_ready;
    uint16_t costume;
    unsigned hero_special;
    uint32_t npc_f0, npc_f1, npc_context;
    unsigned npc_has_f0, npc_has_f1, npc_has_context;
} P4GoldenModelSelectors;
int p4_golden_game_models_active(void);
int p4_golden_game_model_name(uint32_t type, uint16_t id,
    const P4GoldenModelSelectors *selectors, const uint8_t *npc_definition,
    size_t npc_size, int packed, char *out, size_t capacity, char *error, size_t error_capacity);
/* Translated registered name/path callbacks use the real Golden namespace.
 * Errors terminate admission rather than exposing an old/default filename. */
int p4_golden_game_model_path(uint32_t type, uint16_t id, int packed, char *out);
void p4_golden_game_model_begin(void *model, const char *path);
int p4_golden_game_model_poll(void *model);
void p4_golden_game_model_copy(void *source, void *destination);
void p4_golden_game_model_release(void *model);
void p4_golden_game_model_memory_refuse(void);
/* Memory pair {guest pointer, size} (mdlCreateModelObjectFromMemory): admitted only when the bytes are identical to a qualified
 * Golden source file served to the PS2 loader as is (the field base model, field/base.AMD); anything else refuses as U12. */
void p4_golden_game_model_memory(void *model, const void *pair);
/* Title models of the stage-A title archive (qualified memory pair, type 9 id 0xFF01): their node lookups report "no such node" and their motion requests are
 * no-ops instead of the U09/U08 refusals (labelled stage-A deviation: the title shows no characters). 0 for every other model. */
int p4_golden_game_model_inert(void *model);
/* The motion request seam for such models: 0 for every other model; 1 for an inert title model, which also starts the reaction clip (Golden's one motion, 0.667 s) when the
 * PS2 title asks for animation id 2 and holds its last frame; every other request is a no-op. */
int p4_golden_game_model_inert_motion(void *model, int animation);
/* Stage A: 1 (and a bounded log) for any other model this module owns: the motion request does nothing / the node lookup answers "not found" instead of the
 * U08/U09 refusals. 0 for a model that is not owned (the PS2 code runs). */
int p4_golden_game_model_motion_noop(void *model, int animation);
int p4_golden_game_model_node_missing(void *model);
/* Golden mode replaces the PS2 field environment state resolver (FldEnvResolveState) with Golden's own (implemented in golden_ps2_packs.c; the hook is
 * config/mirror_fixes.txt). kind/state are the u16 field major id and base state, cond the weather condition, period the time slot, winter = date in
 * January 1 .. February 29, band_state = the step record state when the room is in a band (-1 = not). */
int32_t p4_golden_env_state(int32_t kind, int32_t state, int32_t cond, int32_t period, int flag_8a, int winter, int flag_f12, int32_t band_state);
/* Field scenery (specs field-env-cmr-p01-pm-golden-vs-ps2.md section 4): the empty P01 stand-in leaves the PS2 field resource without a scenery clump; in Golden mode
 * FldResource_PollLoads asks for Golden's own field model (field/pack/fNNN_MMM.arc::fNNN_MMM.AMD, served as FIELD/MODEL/Fnnn_mmm.AMD) and installs the native clump in the
 * resource's main scenery slot. `resource` is the host pointer of the PS2 FldResource (majorId at +4, minorId at +6). Returns the clump or NULL (no Golden model: the field
 * stays without scenery; the reason is logged). */
void *p4_golden_game_field_scenery(void *resource);
/* The collision clump (hNNN_MMM.AMD) the scenery install loaded next to the scenery, or NULL (none for this field): the hook stores it in the resource's main slot (+8), the slot the
 * PS2 dungeon parts keep their hit volume in. Owned and destroyed with the scenery. */
void *p4_golden_game_field_hit(const void *resource);
/* The guest address of that clump (0 = none): what the hook stores in the resource slot. */
uint32_t p4_golden_game_field_hit_slot(const void *resource);
/* Door objects (P3FieldPos ..._door, ..._door_atari): 1 when the field model object at guest address `model` was created for such an object of that kind (1 door, 2 hit), the answer the PS2's
 * per4DungeonDoor / per4DungeonDoorCollis clump user data gives (mirror_fixes.txt, FldStepRefreshBandResVisibility). */
int p4_golden_game_door_model(int32_t model, int kind);
/* Nonzero while `resource` owns a native scenery clump. */
int p4_golden_game_field_scenery_owned(const void *resource);
/* Golden field objects (the P3FieldPos bones of the field model): FldResource_RequestEntryLoads is replaced for a resource whose scenery is the native Golden model:
 * returns 1 after filling the resource's entry table (models, placement frames), 0 when the resource is not one (the PS2 code runs). */
int p4_golden_game_field_objects(void *resource);
/* FldResource_FindFrameForId for such a resource: the guest address of the object frame with that Resid (0 = none); *flags_out = 1 for a collision object. */
uint32_t p4_golden_game_field_frame_for_id(const void *resource, int32_t entry_id, int32_t *flags_out);
/* Destroys the native clump of `resource` (the caller has freed the draw buckets first) and clears the main scenery slot (+8). */
void p4_golden_game_field_scenery_release(void *resource);
#endif
