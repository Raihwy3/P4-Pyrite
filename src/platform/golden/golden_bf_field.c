/* Golden-only BF commands for the PS2 script interpreter. See include/p4pc/golden_bf_field.h and
 * the design in docs/golden_mode/README.md (gated refusals). Each entry is a command whose behaviour is specified in
 * docs/golden_mode/specs/re/bf-*.md and tested in tests/golden_bf_field_test.c. A command without a spec stays
 * out of the table: the load-time scan then refuses the scripts that call it, by name. */
#include "p4pc/golden_bf_field.h"
#include "p4pc/game_mode.h"
#include "p4pc/package_boot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct BfFieldCommand {
    uint32_t id;
    int32_t params;
    uint32_t (*run)(void);
    const char *name;
} BfFieldCommand;

/* The interpreter's own accessors (decomp scrTraceCode.c); the host layer links them by name. */
extern int32_t scrGetParamInt(int32_t index);
extern void scrSetReturnInt(int32_t value);

/* 144..147: the day schedule's save stamps (docs/golden_mode/specs/re/bf-scheduler-save-commands-i386.md). Retail starts a task that
 * shows a two-choice save prompt, runs the memory-card save, and 145/147 wait for it. Stage (a) has no Golden save UI: a stamp
 * completes at once as "gave up" (the prompt's second answer), so 144/146 start and return 1 and 145/147 continue. The BF-visible
 * contract (start never blocks, wait continues once the stamp is over, a wait without a stamp continues) is kept; the 2020 build's
 * forever-yield for a wait without a start is the documented hazard and is not reproduced. The skipped save is the labelled
 * deviation (README, Gated refusals): the player is not offered the save the script asks for. */
static void stamp_note(const char *name)
{
    static unsigned seen;
    if (seen++ < 8) fprintf(stderr, "Golden BF %s: save stamp skipped, completes as 'gave up' (stage (a) deviation: no Golden save UI yet)%c", name, 10);
}
static int32_t stamp2_location = -1;
static uint32_t cmd_stamp_start(void) { stamp_note("144 GameStamp"); return 1; }
static uint32_t cmd_stamp_wait(void) { stamp_note("145/147 stamp wait"); return 1; }
static uint32_t cmd_stamp2_start(void)
{
    /* The argument is the location code written into the save header (-1: derived from the date), not a slot; no save is
     * written while the stamp is skipped, so it is only kept for the later save slice. */
    stamp2_location = scrGetParamInt(0);
    stamp_note("146 GameStamp2");
    return 1;
}

/* 4147 (bf-scheduler-save-commands-i386.md section 4): per-actor visibility refresh of the party members on the field map's
 * actor list. The Golden field map and its actor list are not part of the PS2 guest, so no actor can carry the bit: the
 * command does what the contract says for an empty list (nothing, returns 1, never yields). */
static uint32_t cmd_party_visibility(void)
{
    static int noted;
    if (!noted++) fprintf(stderr, "Golden BF 4147 party visibility: no Golden field actors to update%c", 10);
    return 1;
}

/* 16385..16387 (bf-facility-another-world-i386.md section 1): the "another world" transition. The 2020 build runs two tasks
 * that set/clear bit 16 of the flag-block dword +0x28C and drive a screen fade. Stage (a) has no fade object: each task runs
 * to completion inside its command. 16385 starts (sets the bit), 16386 is the ABSENT query (BF result 1 when no task exists:
 * always, as the task is over before the next command), 16387 starts the end task and waits for it (clears the bit). The
 * flag bit is a native Golden state (nothing in the PS2 guest reads it). The missing fade is a labelled stage (a) deviation. */
static int another_world_bit;
static void world_note(const char *name)
{
    static unsigned seen;
    if (seen++ < 8) fprintf(stderr, "Golden BF %s: transition task completes at once, no screen fade (stage (a) deviation)%c", name, 10);
}
static uint32_t cmd_world_start(void) { another_world_bit = 1; world_note("16385 cldAnotherWorld"); return 1; }
static uint32_t cmd_world_absent(void) { scrSetReturnInt(1); return 1; }
static uint32_t cmd_world_end(void) { another_world_bit = 0; world_note("16387 cldAnotherWorldEnd"); return 1; }
int p4_golden_bf_field_another_world(void) { return another_world_bit; }
int32_t p4_golden_bf_field_stamp_location(void) { return stamp2_location; }

/* The ten Golden-only commands of field.bf (docs/golden_mode/specs/re/bf-field-golden-only-commands-table.md): the PS2 guest holds none of the objects they act
 * on (common ids above 120 and field ids above 50 are Golden-only features), and each exact handler has an "object absent" branch, so each entry is that branch:
 * it consumes its arguments, returns 1 (continue) and, where the handler reports, sets the BF result for the empty world. None yields: a yield that waits for an
 * object that never exists would hang the script. The labelled deviations (nothing happens where Golden would act) are logged on first use. */
static void absent_note(const char *name, const char *what)
{
    static unsigned seen;
    if (seen++ < 16) fprintf(stderr, "Golden BF %s: %s (stage (a) deviation: no Golden field world yet)%c", name, what, 10);
}
static uint32_t cmd_absent_nothing(void) { return 1; }                                   /* 4168, 156: the object is absent, continue */
static uint32_t cmd_result_zero(void) { scrSetReturnInt(0); return 1; }                  /* 4150, 4151, 4155: floor task / flag state absent */
static uint32_t cmd_snapshot_restore(void) { absent_note("4149 play data snapshot restore", "no snapshot exists, nothing is restored"); return 1; }
static uint32_t cmd_costume_talk(void) { absent_note("4167 party costume talk", "arguments consumed, no task is created"); return 1; }
static uint32_t cmd_scene_swap(void) { absent_note("154/155 scene state swap", "no scene state is swapped"); return 1; }
static uint32_t cmd_day_advance(void) { absent_note("141 schedule day advance", "no field map or scheduler task, the day does not advance through this path"); return 1; }

/* The scheduler / dungeon.bf / event-script commands of docs/golden_mode/specs/re/bf-scheduler-golden-only-commands-table.md (stage-A table, section 6). The world
 * they act on (trophy block, floor task, field map, task list, ending fade objects) is not part of the PS2 guest, so each entry is the exact handler's "absent" branch
 * or the labelled skip; none yields (a yield that waits for a task that is never created would hang the script). */
static void sched_note(const char *name, const char *what)
{
    static unsigned seen;
    if (seen++ < 16) fprintf(stderr, "Golden BF %s: %s (stage (a) deviation)%c", name, what, 10);
}
static uint32_t cmd_trophy_counter(void) { sched_note("150 trophy counter", "no trophy block, no counter advances, no unlock is shown"); return 1; }
static uint32_t cmd_mode_init(void) { sched_note("151 mode_init", "the difficulty screen is skipped, NORMAL is chosen (no preset flag set)"); return 1; }
static uint32_t cmd_end_fade(void) { sched_note("164/188 ending fade", "no fade task, the end-of-calendar day structure is not rewritten"); return 1; }
static uint32_t cmd_skill_add_popup(void) { sched_note("132 skill add popup", "no cmp_skill_add_proc task, no popup"); return 1; }
static uint32_t cmd_field_map_absent(void) { return 1; }                                 /* 4163: no field map, nothing to reset */
/* The first-days field/common commands of docs/golden_mode/specs/re/bf-first-days-golden-only-commands.md (field scripts of fields 6..12, the NPC conversations, Junes): the
 * object each handler works on (shop/book/calendar views, entity turn controller, album, costume tables) is not part of the PS2 guest, so each entry is the handler's
 * "absent" answer: arguments consumed, continue, and where the script reads a result the answer the absent object gives. Nothing yields. */
static void first_note(const char *name, const char *what)
{
    static unsigned seen;
    if (seen++ < 24) fprintf(stderr, "Golden BF %s: %s (stage (a) deviation)%c", name, what, 10);
}
static uint32_t cmd_unit_action(void) { first_note("140 unit action", "no unit action is started"); return 1; }
static uint32_t cmd_view_absent(void) { first_note("125/128/130/4158 view or selection task", "the view is not shown, the script continues"); return 1; }
static uint32_t cmd_wait_absent(void) { return 1; }                                        /* 126, 127, 4159: no task of that name exists */
static uint32_t cmd_entity_turn(void) { first_note("4160/4161 entity turn", "no turn is started, nothing to wait for"); return 1; }
static uint32_t cmd_entity_flag(void) { return 1; }                                        /* 4156, 4164, 4165, 189, 190, 191: consumed */
static uint32_t cmd_costume_state(void) { scrSetReturnInt(2); return 1; }                  /* 138: the actor is not in its costume list */
/* 12356 / 12357 (event spawn-or-wait handlers 0x56AA30 / 0x56AB90 of the 2020 build: 12356 starts an event child (evtEvent/evtEdit), 12357 the community show sequence
 * (cmmShowSequence); bf-handler-catalogue-i386.md). The task they spawn or wait for is not part of the PS2 guest, so each entry is the "no task" branch: its arguments
 * are consumed (1 and 4) and it continues, never waiting. Called by the opening event scripts (e102_001a: two calls of each). */
static uint32_t cmd_event_child(void) { sched_note("12356 event child spawn-or-wait", "no child event is started, the script continues"); return 1; }
static uint32_t cmd_community_sequence(void) { sched_note("12357 community show sequence", "no sequence is shown, the script continues"); return 1; }
static uint32_t cmd_camp_entry(void) { sched_note("12363 camp new entry", "the camp menu entry 0x20 is not unlocked"); return 1; }
/* 12355 / 12360: the exact ten-dword array of the 2020 build (0xDC6DE0): the setter ignores an index of 10 or more (unsigned compare), the getter answers
 * 0xFFFFFFFF for a signed index of 10 or more; a negative index reads the dword before the array in the 2020 build, which is another variable there: 0 here. */
static uint32_t ten_dwords[10];
static uint32_t cmd_array_set(void)
{
    uint32_t index = (uint32_t)scrGetParamInt(0);
    int32_t value = scrGetParamInt(1);
    if (index < 10u) ten_dwords[index] = (uint32_t)value;
    return 1;
}
static uint32_t cmd_array_get(void)
{
    int32_t index = scrGetParamInt(0);
    scrSetReturnInt(index >= 10 ? -1 : index < 0 ? 0 : (int32_t)ten_dwords[index]);
    return 1;
}

/* Sorted by id; the table is the single authority for "implemented". */
static const BfFieldCommand commands[] = {
#ifdef P4_GOLDEN_BF_FIELD_TEST_COMMANDS
    P4_GOLDEN_BF_FIELD_TEST_COMMANDS /* tests/golden_bf_field_test.c only */
#endif
    {125u, 0, cmd_view_absent, "cmp_calendar spawn-or-wait (125)"},
    {126u, 0, cmd_wait_absent, "fcl_trade wait (126)"},
    {127u, 0, cmd_wait_absent, "fcl_costume wait (127)"},
    {128u, 1, cmd_view_absent, "fcl_book_store spawn-or-wait (128)"},
    {130u, 0, cmd_view_absent, "cmp_book spawn-or-wait (130)"},
    {138u, 0, cmd_costume_state, "costume state of the actor (138)"},
    {140u, 2, cmd_unit_action, "unit action (140)"},
    {176u, 0, cmd_result_zero, "controller block bit query (176)"},
    {189u, 0, cmd_entity_flag, "album (189, no 2020 handler)"},
    {190u, 0, cmd_entity_flag, "album (190, no 2020 handler)"},
    {191u, 2, cmd_entity_flag, "album bgm play (191, no 2020 handler)"},
    {132u, 2, cmd_skill_add_popup, "cmp_skill_add_proc popup (132)"},
    {141u, 0, cmd_day_advance, "141 schedule gate (no field map)"},
    {144u, 0, cmd_stamp_start, "GameStamp start"},
    {145u, 0, cmd_stamp_wait, "GameStamp wait"},
    {146u, 1, cmd_stamp2_start, "GameStamp2 start(location)"},
    {147u, 0, cmd_stamp_wait, "GameStamp2 wait"},
    {150u, 2, cmd_trophy_counter, "trophy counter update (150)"},
    {151u, 0, cmd_mode_init, "mode_init difficulty screen (151)"},
    {154u, 0, cmd_scene_swap, "scene state swap (154)"},
    {155u, 0, cmd_scene_swap, "scene state swap (155)"},
    {156u, 0, cmd_absent_nothing, "cash server task (156, absent)"},
    {164u, 0, cmd_end_fade, "CLD_TRUE_END_FADE (164)"},
    {188u, 0, cmd_end_fade, "CLD_BALENTAIN_TO_BYEBYE (188)"},
    {0x1033u, 0, cmd_party_visibility, "party visibility refresh"},
    {4149u, 0, cmd_snapshot_restore, "play data snapshot restore"},
    {4150u, 0, cmd_result_zero, "floor slot query (4150)"},
    {4151u, 0, cmd_result_zero, "floor slot query (4151)"},
    {4152u, 0, cmd_result_zero, "floor query (4152)"},
    {4153u, 0, cmd_result_zero, "floor query (4153)"},
    {4154u, 0, cmd_result_zero, "floor query (4154)"},
    {4155u, 0, cmd_result_zero, "floor task state (4155)"},
    {4156u, 0, cmd_entity_flag, "party animation records reset (4156)"},
    {4158u, 0, cmd_view_absent, "RoomRack Setting start (4158)"},
    {4159u, 0, cmd_wait_absent, "RoomRack Setting wait (4159)"},
    {4160u, 2, cmd_entity_turn, "entity turn toward/away from the player (4160)"},
    {4161u, 1, cmd_entity_turn, "entity turn wait (4161)"},
    {4162u, 0, cmd_result_zero, "floor query (4162)"},
    {4163u, 1, cmd_field_map_absent, "floor-side animation reset (4163)"},
    {4164u, 2, cmd_entity_flag, "entity controller flag (4164)"},
    {4165u, 1, cmd_entity_flag, "entity action pick (4165)"},
    {4167u, 4, cmd_costume_talk, "party costume talk (4 arguments)"},
    {4168u, 0, cmd_absent_nothing, "party costume talk absent (4168)"},
    {4175u, 0, cmd_result_zero, "field task object query (4175)"},
    {12355u, 2, cmd_array_set, "ten-dword array set (12355)"},
    {12360u, 1, cmd_array_get, "ten-dword array get (12360)"},
    {12356u, 1, cmd_event_child, "event child spawn-or-wait (12356)"},
    {12357u, 4, cmd_community_sequence, "community show sequence (12357)"},
    {12363u, 0, cmd_camp_entry, "camp new entry (12363)"},
    {12364u, 3, cmd_result_zero, "album flag query (12364, no 2020 handler)"},
    {0x4001u, 0, cmd_world_start, "cldAnotherWorld start"},
    {0x4002u, 0, cmd_world_absent, "cldAnotherWorld absent?"},
    {0x4003u, 0, cmd_world_end, "cldAnotherWorldEnd start+wait"},
    {0xFFFFFFFFu, 0, NULL, "end"},
};

static const BfFieldCommand *find(uint32_t command)
{
    for (size_t i = 0; commands[i].run; ++i)
        if (commands[i].id == command) return &commands[i];
    return NULL;
}

int p4_golden_bf_field_registered(unsigned group, unsigned index)
{
    return group < 0x100u && index < 0x1000u && find((group << 12) | index) != NULL;
}

/* cldSchedulerInit allocates the monthly schedule script buffer with the PS2's size (0x20000: its largest SCHEDULER_nn.BF is 109,456 bytes); Golden's are up to 165,188 bytes
 * (scheduler_02.bf), so the file read overran the block and corrupted the heap (found with P4PC_HEAP_CHECK=1). Golden mode allocates 0x30000. */
int p4_golden_scheduler_script_size(int retail)
{
    return p4_game_mode() == P4_GAME_MODE_GOLDEN ? 0x30000 : retail;
}

int p4_golden_bf_field_active(void)
{
    return p4_game_mode() == P4_GAME_MODE_GOLDEN;
}

int p4_golden_bf_field_call(uint32_t command, uint32_t *result, int32_t *params)
{
    const BfFieldCommand *entry;
    if (p4_game_mode() != P4_GAME_MODE_GOLDEN || !result || !params) return 0;
    entry = find(command);
    if (!entry) return 0;
    *params = entry->params;
    *result = entry->run();
    return 1;
}

/* P4PC_GOLDEN_BF_TRACE=1 (Golden mode, diagnostic): one stderr line per script command reached, repeated visits to the same (script, word) are not repeated
 * (a yielding command is retried every frame). Names the script and command a stalled event is waiting in. */
extern void p4pc_heap_report_tick(const char *tag) __attribute__((weak));   /* kernel_heap.c; absent in the unit tests */
void p4_golden_bf_trace(uint32_t command, const char *script, int32_t pc, int32_t heap_bytes, int32_t heap_break)
{
    static int enabled = -1;
    static char last_script[32];
    static int32_t last_pc = -1;
    static uint32_t last_command;
    if (enabled < 0) { const char *e = getenv("P4PC_GOLDEN_BF_TRACE"); enabled = e && *e && *e != '0' && p4_game_mode() == P4_GAME_MODE_GOLDEN; }
    if (!enabled || !script) return;
    if (pc == last_pc && command == last_command && !strncmp(script, last_script, sizeof last_script - 1)) return;
    last_pc = pc; last_command = command;
    snprintf(last_script, sizeof last_script, "%s", script);
    fprintf(stderr, "Golden BF trace: %.24s word %d command %u (group %u index %u) heap %d KiB break %d KiB%c", script, (int)pc, (unsigned)command, (unsigned)(command >> 12), (unsigned)(command & 0xfffu), (int)(heap_bytes / 1024), (int)(heap_break / 1024), 10);
    if (p4pc_heap_report_tick) p4pc_heap_report_tick(script);
}
_Noreturn void p4_golden_bf_field_missing(uint32_t command, const char *script, int32_t pc)
{
    static char reason[200];
    snprintf(reason, sizeof reason, "Golden BF command %u (group %u index %u) is not implemented: script %.24s at word %d",
             (unsigned)command, (unsigned)(command >> 12), (unsigned)(command & 0xfffu), script ? script : "?", (int)pc);
    fprintf(stderr, "p4pc: Golden gate: stopped: %s\n", reason);
    p4_package_boot_runtime_failed(reason);
}
