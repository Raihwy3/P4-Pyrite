#ifndef P4PC_GOLDEN_BF_FIELD_H
#define P4PC_GOLDEN_BF_FIELD_H
/* Golden-only BF commands for the PS2 script interpreter (scrOpCallCommand, VA 0x29AD40).
 * Scalar-only boundary: the interpreter override includes this header and nothing else of the Golden layer.
 * The PS2 command tables (D_00748530) have four groups and cannot hold the Golden-only IDs, so in Golden mode
 * an ID that the PS2 table does not implement is looked up here. Never rewrites the PS2 tables. */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 1 when `command` (group << 12 | index) is a Golden-only command implemented by this table. Pure: no mode check,
 * used by the load-time script scan so the gate and the dispatcher share one authority. */
int p4_golden_bf_field_registered(unsigned group, unsigned index);

/* Golden mode only: when `command` is registered, runs its handler (the current script is already set by the
 * interpreter), stores the handler's result (0 = yield, as for every PS2 command) in *result and its argument count
 * in *params, and returns 1. Returns 0 for any other command or outside Golden mode; the caller then uses the PS2
 * path unchanged. */
int p4_golden_bf_field_call(uint32_t command, uint32_t *result, int32_t *params);

/* State other Golden code can read: bit 16 of the flag-block dword +0x28C (the "another world" transition, BF 16385/16387)
 * and the last argument of BF 146 (the save-header location code, -1 before any). */
int p4_golden_bf_field_another_world(void);
int32_t p4_golden_bf_field_stamp_location(void);

/* 1 in Golden mode, 0 otherwise (PS2 mode never leaves the retail path). */
int p4_golden_bf_field_active(void);

/* Called when Golden mode executes a command that neither the PS2 table nor this table implements (a script that
 * the load gate let through for diagnostics). Logs the named refusal and stops the session; never returns, never
 * skips the command. */
/* Diagnostic trace of every script command reached (env P4PC_GOLDEN_BF_TRACE=1, Golden mode only); heap_bytes = the bytes the game allocator (chkmem) holds. */
void p4_golden_bf_trace(uint32_t command, const char *script, int32_t pc, int32_t heap_bytes, int32_t heap_break);
/* Size of the monthly schedule script buffer: the retail size, 0x30000 in Golden mode (Golden schedulers reach 165,188 bytes). */
int p4_golden_scheduler_script_size(int retail);
_Noreturn void p4_golden_bf_field_missing(uint32_t command, const char *script, int32_t pc);

#ifdef __cplusplus
}
#endif
#endif
