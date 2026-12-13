#ifndef P4PC_MOD_SAVE_TRANSPORT_H
#define P4PC_MOD_SAVE_TRANSPORT_H
#include "save_transaction.h"
#include <stdint.h>
/* Native-only callbacks; an absent confirmation callback REFUSES, never
 * silently acknowledges missing mods. Scripted fidelity paths never use this. */
typedef int (*P4SaveConfirmFn)(const char *warning);
typedef void (*P4SaveErrorFn)(const char *operation,const char *reason);
void p4_mod_save_transport_ui(P4SaveConfirmFn,P4SaveErrorFn);
void p4_mod_save_transport_error(const char *operation,const char *reason);
/* Install before the first save. A nonzero result refuses publication and
 * requires every live save to use a stage, never the direct TX_LOCKED route. */
int p4_mod_save_transport_fence(int (*tainted)(void));
int p4_mod_save_transport_requires_stage(const char *card,const char *slot);
/* Capture at the actual full-image write submission, before the task yields.
 * The complete retail image is borrowed for this call only. */
int p4_mod_save_transport_begin(const char *card,unsigned slot,const void *image,size_t size,char *error,size_t cap);
void p4_mod_save_transport_abort(void);
int p4_mod_save_transport_saving(void);
/* A live save that already wrote a retail file. A live save with nothing written (begin ran, the player declined the
 * overwrite prompt, the guest never wrote) is abandoned: only its begin-time lock/stage is left. */
int p4_mod_save_transport_in_flight(void);
/*0=not this intent,+1=routed,-1=refused. All names are canonical card-relative
 * slot/file components, not guessed host paths. NULL file means slot directory. */
int p4_mod_save_transport_route(const char *card,const char *slot,const char *file,char *out,size_t capacity);
int p4_mod_save_transport_written(const char *card,const char *slot,const char *file,
    uint32_t offset,uint32_t size,char *error,size_t cap);
/* Called while the MC adapter holds the SAME root lock as the retail read.
 * Stages every extension before the read can report success. No GP mutation. */
int p4_mod_save_transport_loaded(const P4SaveTransaction *,const void *image,size_t size,char *error,size_t cap);
void p4_mod_save_transport_load_abort(void);
/* A complete native image that did not come from a card (the battle simulator's
 * ENTRY) is staged untagged: no sidecar, so providers see no saved blocks. The
 * native restore then proves and commits it exactly like a card load. */
int p4_mod_save_transport_loaded_untagged(const void *image,size_t size,const char *label,char *error,size_t cap);
int p4_mod_save_transport_restore(int32_t version,const void *payload,size_t size,char *error,size_t cap);
void p4_mod_save_transport_restore_commit(void);
int p4_mod_save_transport_reset(char *error,size_t cap);
void p4_mod_save_transport_reset_commit(void);
#endif
