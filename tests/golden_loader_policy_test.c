/* Loader control flow with synthetic dependencies; never starts the game. */
#include <stddef.h>
int p4_test_guest_arena_factory(void *(*factory)(size_t,size_t));
#define p4_guest_arena_factory p4_test_guest_arena_factory
#ifndef P4PC_PLAYER_DISC
#define P4PC_PLAYER_DISC 1
#include "../src/platform/config/p4iso.h" /* loader.c includes it only on desktops; the forced disc path needs its declarations on Android too */
#endif
#ifdef __ANDROID__
/* loader.c includes p4iso.h only where a player disc picker exists; the test defines P4PC_PLAYER_DISC itself and stubs both entry points below. */
void p4iso_player_log(void);
int p4iso_prepare(char *out, size_t cap);
#endif
#define main p4pc_loader_test_entry
#include "../src/loader.c"
#undef main
#ifdef __ANDROID__
#define p4pc_loader_test_entry p4pc_main   /* loader.c names its entry p4pc_main on Android (the process main is SDL's) */
#endif
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); return 1; } } while (0)

static P4GameMode mode;
#ifdef P4_GUEST64
int p4_test_guest_arena_factory(void *(*factory)(size_t,size_t)) { return factory ? 0 : -1; }
void *p4_c03_guard_reserve(size_t reserve,size_t commit) { (void)reserve;(void)commit;return NULL; }
void p4_c03_guard_shutdown(void) {}
int p4_c03_guard_install_cleanup(void) { return 0; }
int p4_c03_guard_install_report(void) { return 0; }
int p4_c03_guard_start(void) { return 0; }
int p4_c03_guard_tainted(void) { return 0; }
uintptr_t p4_c03_guard_origin(void) { return 0; }
uintptr_t p4_c03_guard_address(void) { return 0; }
int p4_mod_save_transport_fence(int (*tainted)(void)) { return tainted ? 0 : -1; }
#endif
static int fail_init, fail_publish, ready, started, fallback, retired, loaded, golden_requested, vfs_called, vfs_fail;
static int fail_disc, fail_voice, fail_compose, forbidden, voice_loads, composed, provider_called, finished, picker;
static uint32_t composed_word;
int vfs_source_forbid_disc(void) { ++forbidden; return fail_disc; }
int p4_golden_voice_load(char *reason, size_t capacity)
{
    ++voice_loads;
    if (fail_voice) snprintf(reason, capacity, "synthetic Voice refusal");
    return fail_voice;
}
int p4_os_restart_init(int argc, char **argv) { (void)argc; (void)argv; return 0; }
__attribute__((weak)) void p4_os_crash_build_set(const char *id) { (void)id; } /* the 64-bit and Windows mirrors link the real os file, which defines it */
const char *p4_build_id(void) { return "test"; }
int p4save_import_cli(int argc, char **argv) { (void)argc; (void)argv; return -1; }
int p4_battle_sim_cli(int argc, char **argv, const char **path) { (void)argc; (void)argv; (void)path; return 0; }
int p4_battle_sim_mod_cohort(void) { return 0; }
P4GameMode p4_game_mode(void) { return mode; }
const char *p4_game_mode_reason(void) { return "invalid"; }
int p4_golden_mode_sources_register(void) { return 0; }
int p4_golden_cpk_vfs_start(void) { ++vfs_called; return vfs_fail; }
void p4_golden_cpk_vfs_set_bf_presence(P4GoldenVfsBfPresent present, void *context) { (void)present; (void)context; }
void p4_golden_cpk_vfs_set_bgm_builder(P4GoldenVfsBgmBuilder builder) { (void)builder; }
void p4_golden_cpk_vfs_set_heap_probe(uint32_t (*probe)(uint32_t *capacity)) { (void)probe; }
uint32_t p4pc_heap_break_used(uint32_t *capacity) { if (capacity) *capacity = 0; return 0; }
int p4pc_heap_overflow_enable(size_t bytes) { (void)bytes; return 0; }
int p4_golden_bgm_track_to_adx(const P4GoldenBgmSource *source, unsigned track, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{ (void)source; (void)track; (void)out; (void)out_size; (void)reason; (void)capacity; return 1; }
int p4_golden_vm_native_bf_present(void *context, const char *key, unsigned group, unsigned index)
{ (void)context; (void)key; (void)group; (void)index; return 0; }
int p4_golden_watchdog_start(void) { return 0; }
int p4_golden_diag_ps2_active(void) { return 0; }
void p4iso_player_log(void) { }
void p4diag_startup(const char *executable) { (void)executable; }
void p4lat_install(void) { }
int p4iso_prepare(char *out, size_t cap) { (void)out; (void)cap; ++picker; return -1; }
int p4_mod_native_failure_init(void) { return fail_init; }
int p4_mod_witness_validate(void) { return 0; }
int p4_mod_witness_enabled(void) { return 0; }
int p4_mod_native_startup_refused(const char *why) { (void)why; ++fallback; return 1; }
void p4pc_trap_configure(void) { }
uint32_t p4pc_load_image(const char *path) { (void)path; ++loaded; return 0; }
int p4_golden_composed_image(void *arena, uint32_t base, size_t size, char *reason, size_t capacity)
{
    ++provider_called;
    if (!arena || base != 0x100000 || size != sizeof(uint32_t)) return -1;
    if (fail_compose) {
        snprintf(reason, capacity, "synthetic source is unsupplied");
        return -1;
    }
    *(uint32_t *)arena = 0xc043574e;
    return 0;
}
int p4pc_load_composed_image(p4pc_image_compose_t compose)
{
    uint32_t word = 0;
    char reason[80];
    ++composed;
    if (compose != p4_golden_composed_image || compose(&word, 0x100000, sizeof word, reason, sizeof reason))
        return -1;
    composed_word = word;
    return 0;
}
size_t p4pc_apply_patches(void) { return 0; }
void p4_mod_save_native_init(void) { }
int p4_mod_game_bindings_init(void) { return 0; }
int p4_package_boot_install(void) { return 0; }
int p4_mods_init(void) { return 0; }
int p4_packs_init(void) { return 0; }
int p4_package_registry_publish(void) { return fail_publish; }
void p4_package_registry_retire(void) { ++retired; }
int p4_game_tables_boot_golden_ready(void) { return ready; }
int p4_golden_composed_finish(char *reason, size_t capacity)
{
    ++finished;
    if (p4_game_tables_boot_golden_ready()) return 0;
    snprintf(reason, capacity, "synthetic binder is unsealed");
    return -1;
}
void p4_game_tables_boot_require_golden(void) { ++golden_requested; }
void p4_package_boot_admission_complete(void) { }
int p4_content_init(void) { return 0; }
int p4_content_finish(void) { return 0; }
void p4save_import_settings_init(void) { }
void p4support_init(void) { }
void p4pc_start(int argc, char **argv) { (void)argc; (void)argv; ++started; }
static int run(void) { char *args[] = {"test", "synthetic.elf", NULL}; return p4pc_loader_test_entry(2, args); }
static int run_no_path(void) { char *args[] = {"test", NULL}; return p4pc_loader_test_entry(1, args); }
static void reset(void)
{
    fail_init = fail_publish = ready = started = fallback = retired = loaded = golden_requested = vfs_called = vfs_fail = 0;
    fail_disc = fail_voice = fail_compose = forbidden = voice_loads = composed = provider_called = finished = picker = 0;
    composed_word = 0;
}
int main(void)
{
    reset(); mode = P4_GAME_MODE_INVALID;
    CHECK(run() == 1 && !loaded && !composed && !forbidden && !started);
#ifdef P4_GUEST64
    reset(); mode = P4_GAME_MODE_GOLDEN; fail_disc = 1;
    CHECK(run() == 1 && forbidden == 1 && !voice_loads && !loaded && !composed && !fallback && !started);
    reset(); mode = P4_GAME_MODE_GOLDEN; fail_voice = 1;
    CHECK(run() == 1 && forbidden == 1 && voice_loads == 1 && !loaded && !composed && !fallback && !started);
    reset(); mode = P4_GAME_MODE_GOLDEN; fail_init = 1;
    CHECK(run() == 1 && golden_requested == 1 && !loaded && !composed && !fallback && !started);
    reset(); mode = P4_GAME_MODE_GOLDEN; fail_compose = 1;
    CHECK(run() == 1 && provider_called == 1 && !loaded && !finished && !retired && !fallback && !started);
    reset(); mode = P4_GAME_MODE_GOLDEN; fail_publish = 1;
    CHECK(run() == 1 && retired == 1 && composed == 1 && !loaded && !finished && !fallback && !started);
    reset(); mode = P4_GAME_MODE_GOLDEN;
    CHECK(run() == 1 && retired == 1 && finished == 1 && composed == 1 && !loaded && !fallback && !started);
    reset(); mode = P4_GAME_MODE_GOLDEN; ready = 1;
    CHECK(run() == 0 && golden_requested == 1 && vfs_called == 1 && started == 1 && !fallback && !loaded);
    CHECK(forbidden == 1 && voice_loads == 1 && composed == 1 && provider_called == 1 && finished == 1);
    CHECK(composed_word == 0xc043574e);
    reset(); mode = P4_GAME_MODE_GOLDEN; ready = 1; vfs_fail = 1;
    CHECK(run() == 1 && vfs_called == 1 && !started);
    reset(); mode = P4_GAME_MODE_GOLDEN; ready = 1;
    CHECK(run_no_path() == 0 && started == 1 && !picker && !loaded && composed == 1 && vfs_called == 1);
#else
    reset(); mode = P4_GAME_MODE_GOLDEN;
    CHECK(run() == 1 && !loaded && !composed && !started);
#endif
    reset(); mode = P4_GAME_MODE_PS2; fail_init = 1;
    CHECK(run() == 0 && !golden_requested && !vfs_called && fallback == 1 && started == 1 && loaded == 1);
    CHECK(!forbidden && !voice_loads && !composed && !finished);
    reset(); mode = P4_GAME_MODE_PS2; fail_publish = 1;
    CHECK(run() == 0 && retired == 1 && fallback == 1 && started == 1 && loaded == 1);
    CHECK(!forbidden && !voice_loads && !composed && !finished);
    reset(); mode = P4_GAME_MODE_PS2;
    CHECK(run_no_path() == 1 && picker == 1 && !loaded && !composed);
    puts("golden_loader_policy: ok"); return 0;
}
