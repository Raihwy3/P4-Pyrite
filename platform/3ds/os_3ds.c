/* Nintendo 3DS (libctru / devkitARM) implementation of include/p4pc/os.h. */
#include <3ds.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "p4pc/os.h"
#include "disc_3ds.h"
extern uint64_t p4_3ds_sleep_ticks;

static int s_frame_phase;
static uint64_t s_frame_phase_start;
static uint64_t s_frame_phase_ticks[2];

static uint64_t s_hitch_stat_ticks, s_hitch_adxf_ticks;
static uint64_t s_hitch_iso_lock_ticks, s_hitch_iso_read_ticks, s_hitch_present_ticks;
static unsigned s_hitch_stat_calls, s_hitch_adxf_bytes, s_hitch_iso_bytes;

void p4_3ds_hitch_add_stat(uint64_t ticks)
{
    if (threadGetCurrent() != NULL) return;
    s_hitch_stat_ticks += ticks;
    ++s_hitch_stat_calls;
}

void p4_3ds_hitch_add_adxf(uint64_t ticks, unsigned bytes)
{
    if (threadGetCurrent() != NULL) return;
    s_hitch_adxf_ticks += ticks;
    s_hitch_adxf_bytes += bytes;
}

void p4_3ds_hitch_add_iso(uint64_t lock_ticks, uint64_t read_ticks, unsigned bytes)
{
    if (threadGetCurrent() != NULL) return;
    s_hitch_iso_lock_ticks += lock_ticks;
    s_hitch_iso_read_ticks += read_ticks;
    s_hitch_iso_bytes += bytes;
}

void p4_3ds_hitch_add_present(uint64_t ticks)
{
    s_hitch_present_ticks += ticks;
}

void p4_3ds_frame_io_times(double ms[5], unsigned counts[3])
{
    const double scale = 1000.0 / SYSCLOCK_ARM11;
    ms[0] = s_hitch_stat_ticks * scale;
    ms[1] = s_hitch_adxf_ticks * scale;
    ms[2] = s_hitch_iso_lock_ticks * scale;
    ms[3] = s_hitch_iso_read_ticks * scale;
    ms[4] = s_hitch_present_ticks * scale;
    counts[0] = s_hitch_stat_calls;
    counts[1] = s_hitch_adxf_bytes;
    counts[2] = s_hitch_iso_bytes;
    s_hitch_stat_ticks = s_hitch_adxf_ticks = 0;
    s_hitch_iso_lock_ticks = s_hitch_iso_read_ticks = s_hitch_present_ticks = 0;
    s_hitch_stat_calls = s_hitch_adxf_bytes = s_hitch_iso_bytes = 0;
}

void p4_3ds_frame_phase(int phase)
{
    const uint64_t now = svcGetSystemTick();
    if (s_frame_phase)
        s_frame_phase_ticks[s_frame_phase - 1] += now - s_frame_phase_start;
    s_frame_phase = phase;
    s_frame_phase_start = now;
}

void p4_3ds_frame_phase_times(double ms[2])
{
    for (unsigned i = 0; i < 2; ++i) {
        ms[i] = s_frame_phase_ticks[i] * (1000.0 / SYSCLOCK_ARM11);
        s_frame_phase_ticks[i] = 0;
    }
}

void (*p4_os_fault_note)(uintptr_t addr);

static char g_crash_build[96];
static char g_crash_note[256];

void p4_os_init(void)
{
}

void p4_os_crash_build_set(const char *id)
{
    if (!id) {
        g_crash_build[0] = '\0';
        return;
    }
    snprintf(g_crash_build, sizeof g_crash_build, "%s", id);
}

void p4_os_crash_note_set(const char *text)
{
    if (!text) {
        g_crash_note[0] = '\0';
        return;
    }
    snprintf(g_crash_note, sizeof g_crash_note, "%s", text);
}

int p4_os_restart_self(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return -1;
}

int p4_os_setenv(const char *name, const char *value, int overwrite)
{
    return setenv(name, value, overwrite);
}

void p4_os_headless_env(void)
{
}

int p4_os_is_dir_nofollow(const char *path)
{
    struct stat st;
    if (!path || stat(path, &st) != 0) return 0;
    return S_ISDIR(st.st_mode) ? 1 : 0;
}

int p4_os_is_file_nofollow(const char *path)
{
    struct stat st;
    if (!path || stat(path, &st) != 0) return 0;
    return S_ISREG(st.st_mode) ? 1 : 0;
}

int p4_os_file_identity(FILE *stream, P4OSFileIdentity *out)
{
    struct stat st;
    int fd;
    if (!stream || !out) return -1;
    fd = fileno(stream);
    if (fd < 0 || fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) return -1;
    memset(out, 0, sizeof *out);
    out->size = (uint64_t)st.st_size;
    p4_3ds_disc_size(stream, &out->size);
    out->tokens[0] = (uint64_t)st.st_dev;
    out->tokens[1] = (uint64_t)st.st_ino;
    out->tokens[2] = (uint64_t)st.st_mtime;
    return 0;
}

uint64_t p4_os_now_ns(void)
{
    /* 3DS system tick runs at SYSCLOCK_ARM11 (268,111,856 Hz). */
    u64 ticks = svcGetSystemTick();
    u64 sec = ticks / SYSCLOCK_ARM11;
    u64 rem = ticks % SYSCLOCK_ARM11;
    return sec * 1000000000ull + (rem * 1000000000ull) / SYSCLOCK_ARM11;
}

int p4_os_thread_cpu_ns(uint64_t *out)
{
    if (!out) return -1;
    /* System ticks include sleeps and other threads; no CPU-time source. */
    return -1;
}

int p4_os_thread_cpu_resolution_ns(uint64_t *out)
{
    if (!out) return -1;
    return -1;
}

int p4_os_virtual_clock(void)
{
    const char *vc = getenv("P4PC_VIRTUAL_CLOCK");
    const char *tb = getenv("P4PC_TURBO");
    if (vc && strcmp(vc, "1") == 0) return 1;
    if (tb && (strcmp(tb, "1") == 0 || strcmp(tb, "2") == 0)) return 1;
    return 0;
}

void p4_os_sleep_ns(uint64_t ns)
{
    static unsigned s_slp;
    if (++s_slp <= 10 || ns > 50000000ull) {
        fprintf(stderr, "[P4PyriteCTR] sleep_ns #%u ns=%llu\n", s_slp, (unsigned long long)ns);
    }
    uint64_t started = svcGetSystemTick();
    svcSleepThread((s64)ns);
    p4_3ds_sleep_ticks += svcGetSystemTick() - started;
}

void p4_os_usleep(unsigned us)
{
    svcSleepThread((s64)us * 1000ll);
}

int p4_os_map_fixed(uint32_t addr, size_t size, const char **why)
{
    (void)addr;
    (void)size;
    if (why) *why = "3DS uses relocatable guest memory (P4_GUEST_RELOC)";
    return -1;
}

void *p4_os_map_anywhere(size_t size)
{
    void *p = memalign(4096, size);
    if (p) memset(p, 0, size);
    return p;
}

void *p4_os_reserve_anywhere(size_t reserve, size_t commit)
{
    size_t sz = commit ? commit : reserve;
    return p4_os_map_anywhere(sz);
}

void *p4_os_reserve_aligned(size_t reserve, size_t commit, size_t align)
{
    (void)align;
    return p4_os_reserve_anywhere(reserve, commit);
}

int p4_os_image_range(uintptr_t *lo, uintptr_t *hi)
{
    extern char __start__[];
    extern char __end__[];
    if (!lo || !hi) return -1;
    *lo = (uintptr_t)__start__;
    *hi = (uintptr_t)__end__;
    return (*hi > *lo) ? 0 : -1;
}

int p4_os_crash_marker_open(const char *path) { (void)path; return -1; }
int p4_os_crash_marker_set(const char *bytes, size_t length) { (void)bytes; (void)length; return -1; }
void p4_os_crash_marker_write(void) {}
void p4_os_crash_marker_close(void) {}

int p4_os_sync_file(FILE *stream)
{
    if (!stream) return -1;
    if (fflush(stream) != 0) return -1;
    int fd = fileno(stream);
    if (fd >= 0) fsync(fd);
    return 0;
}

int p4_os_pread(FILE *stream, void *dst, size_t n, long long offset)
{
    return p4_3ds_disc_read(stream, dst, n, offset);
}

void p4_os_disc_bind(FILE *stream)
{
    p4_3ds_disc_bind(stream);
}

/* ---- ARMv6K hard-float coroutines ------------------------------------------------------------ */

struct p4_coro {
    void *sp;
};

extern void p4_coro_swap(void **save_sp, void *load_sp);
__asm__(".text\n"
        ".align 2\n"
        ".globl p4_coro_swap\n"
        ".type p4_coro_swap, %function\n"
        "p4_coro_swap:\n"
        "\tpush {r4-r11, r12, lr}\n"
        "\tvpush {d8-d15}\n"
        "\tstr sp, [r0]\n"
        "\tmov sp, r1\n"
        "\tvpop {d8-d15}\n"
        "\tpop {r4-r11, r12, pc}\n"
        ".size p4_coro_swap, .-p4_coro_swap\n");

p4_coro *p4_coro_adopt(void)
{
    return (p4_coro *)calloc(1, sizeof(p4_coro));
}

p4_coro *p4_coro_create(void *stack, size_t stack_size, void (*entry)(void))
{
    static unsigned s_coros;
    fprintf(stderr, "[P4PyriteCTR] coro_create #%u stack=%p size=%u entry=%p\n",
            ++s_coros, stack, (unsigned)stack_size, (void *)entry);
    p4_coro *c = (p4_coro *)calloc(1, sizeof *c);
    if (!c) return NULL;
    uintptr_t top = ((uintptr_t)stack + stack_size) & ~(uintptr_t)7u;
    /* Frame layout: 64 bytes for d8-d15, then 40 bytes for {r4-r11, r12, lr}. Total 104 bytes. */
    uint32_t *frame = (uint32_t *)(top - 104);
    memset(frame, 0, 104);
    frame[25] = (uint32_t)(uintptr_t)entry;
    c->sp = frame;
    return c;
}

void p4_coro_switch(p4_coro *from, p4_coro *to)
{
    static unsigned s_sw;
    s_sw++;
    if (s_sw <= 30 || (s_sw % 200) == 0) {
        fprintf(stderr, "[P4PyriteCTR] t=%llu coro_switch #%u %p->%p\n",
                (unsigned long long)(p4_os_now_ns() / 1000000ull), s_sw, (void *)from, (void *)to);
    }
    p4_coro_swap(&from->sp, to->sp);
}

void p4_coro_destroy(p4_coro *c)
{
    free(c);
}

/* ---- Profiler / pages / filesystem ----------------------------------------------------------- */

int p4_os_profile_start(int hz, void (*cb)(uintptr_t, uintptr_t, uintptr_t, uintptr_t))
{
    (void)hz;
    (void)cb;
    return -1;
}

int p4_os_code_readable(uintptr_t addr)
{
    uintptr_t lo = 0, hi = 0;
    if (p4_os_image_range(&lo, &hi) != 0) return 0;
    return (addr >= lo + 8 && addr <= hi) ? 1 : 0;
}

void p4_os_list_modules(void (*cb)(uintptr_t, uintptr_t, const char *))
{
    uintptr_t lo = 0, hi = 0;
    if (cb && p4_os_image_range(&lo, &hi) == 0) cb(lo, hi - lo, "P4PyriteCTR");
}

int p4_os_protect_pages(void *addr, size_t size, int access)
{
    (void)addr;
    (void)size;
    (void)access;
    return 0;
}

int p4_os_extended_path(char *path, size_t capacity)
{
    (void)path;
    (void)capacity;
    return 0;
}

int p4_os_resolved_path(const char *path, char *out, size_t capacity)
{
    struct stat st;
    if (!path || !out || capacity == 0) return -1;
    if (stat(path, &st) != 0) return -1;
    if (strlen(path) + 1 > capacity) {
        errno = ENAMETOOLONG;
        return -1;
    }
    if (out != path) strcpy(out, path);
    return 0;
}

int p4_os_mkdir(const char *path)
{
    return mkdir(path, 0777);
}

FILE *p4_os_fopen_utf8(const char *path, const char *mode)
{
    return fopen(path, mode);
}

int p4_os_mkdir_utf8(const char *path)
{
    return mkdir(path, 0777);
}

int p4_os_remove_utf8(const char *path)
{
    return remove(path);
}

int p4_os_list_dir(const char *path, void (*visit)(const char *name, void *user), void *user)
{
    DIR *d = opendir(path);
    struct dirent *e;
    if (!d) return -1;
    while ((e = readdir(d)) != NULL) {
        if (visit) visit(e->d_name, user);
    }
    closedir(d);
    return 0;
}

int p4_3ds_list_dir_typed(const char *path, void (*visit)(const char *name, int is_dir, void *user), void *user)
{
    DIR *d = opendir(path);
    struct dirent *e;
    if (!d) return -1;
    while ((e = readdir(d)) != NULL) {
        if (!visit) continue;
        int is_dir = -1;
        if (e->d_type == DT_DIR) is_dir = 1;
        else if (e->d_type == DT_REG) is_dir = 0;
        visit(e->d_name, is_dir, user);
    }
    closedir(d);
    return 0;
}

int p4_os_list_dir_utf8(const char *path, void (*visit)(const char *name, void *user), void *user)
{
    return p4_os_list_dir(path, visit, user);
}

int p4_os_directory_lock(const char *path, uintptr_t token[2])
{
    (void)path;
    if (token) { token[0] = 1; token[1] = 0; }
    return 0;
}

void p4_os_directory_unlock(uintptr_t token[2])
{
    if (token) { token[0] = 0; token[1] = 0; }
}

int p4_os_rmdir(const char *path)
{
    return rmdir(path);
}

int p4_os_rename(const char *from, const char *to)
{
    return rename(from, to);
}

int p4_os_replace_file(const char *from, const char *to)
{
    remove(to);
    return rename(from, to);
}

int p4_os_replace_file_durable(const char *from, const char *to)
{
    return p4_os_replace_file(from, to);
}

FILE *p4_os_fopen_rb(const char *path)
{
    if (!path) {
        errno = EINVAL;
        return NULL;
    }
    return p4_3ds_disc_open(path);
}


