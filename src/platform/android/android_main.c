/* Android entry: SDL's activity (org.libsdl.app.SDLActivity, subclassed by org.p4pc.game.P4Activity) loads libmain.so and calls SDL_main on its
 * own thread. The game runs on a thread of this process with a 16 MB stack (the Java thread's is 1 MB, the Linux build's main stack 8 MB), and this
 * thread waits for it. Android discards stderr, so the game's stderr goes through a pipe to logcat (tag "p4pc") and, when P4PC_LOG_FILE names a
 * file, to that file instead (P4PC_LOGCAT=1 for both): the run scripts read boot.log from the app's files directory.
 *
 * The Java side (android/app/src/main/java/org/p4pc/game) sets the environment before this runs: P4PC_ISO and P4PC_ELF as `fd:N` descriptors from the
 * document picker (src/platform/os p4_os_fopen_rb), P4PC_SAVE_DIR in the app's storage, and any P4PC_* test variables from the launch intent. */
#define _FILE_OFFSET_BITS 64
#include <dirent.h>
#include <jni.h>
#include <stdint.h>
#include <time.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/resource.h>
#include <unistd.h>

#include <android/log.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_system.h>

#include "iso9660.h"
#include "p4pc/dt.h"
#include "p4pc/guest.h"
#include "p4pc/mods.h"
#include "p4pc/os.h"
#include "p4pc/settings.h"
#include "../pad/pad_sdl.h"
#include "../config/p4cfg.h"
#include "../config/p4iso.h"
#include "../diag/p4diag.h"

/* Java's UI thread queues writes; p4cfg is owned by the game thread. */
static pthread_mutex_t pad_layout_mutex = PTHREAD_MUTEX_INITIALIZER;
static char pad_layout_pending[600];
static int pad_layout_dirty;

JNIEXPORT void JNICALL Java_org_p4pc_game_P4Activity_nativeSavePadLayout(JNIEnv *env, jclass cls, jstring value)
{
    (void)cls;
    const char *text = (*env)->GetStringUTFChars(env, value, NULL);
    if (!text) return;
    pthread_mutex_lock(&pad_layout_mutex);
    snprintf(pad_layout_pending, sizeof pad_layout_pending, "%s", text);
    pad_layout_dirty = 1;
    pthread_mutex_unlock(&pad_layout_mutex);
    (*env)->ReleaseStringUTFChars(env, value, text);
}

void p4_android_pad_layout_pump(void)
{
    static int loaded;
    char pending[600];
    int dirty;
    pthread_mutex_lock(&pad_layout_mutex);
    dirty = pad_layout_dirty;
    if (dirty) {
        memcpy(pending, pad_layout_pending, sizeof pending);
        pad_layout_dirty = 0;
    }
    pthread_mutex_unlock(&pad_layout_mutex);
    if (dirty && p4cfg_set_str("input.touch_layout", pending) != 0)
        fputs("p4pc: cannot save touch layout\n", stderr);
    if (loaded) return;
    JNIEnv *env = SDL_GetAndroidJNIEnv();
    if (!env || (*env)->PushLocalFrame(env, 4) < 0) return;
    jobject activity = SDL_GetAndroidActivity();
    jclass cls = activity ? (*env)->GetObjectClass(env, activity) : NULL;
    jmethodID method = cls ? (*env)->GetMethodID(env, cls, "loadPadLayout", "(Ljava/lang/String;)V") : NULL;
    const char *text = p4cfg_str("input.touch_layout", "");
    jstring value = method ? (*env)->NewStringUTF(env, text) : NULL;
    if (value) {
        (*env)->CallVoidMethod(env, activity, method, value);
        if (!(*env)->ExceptionCheck(env)) loaded = 1;
    }
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    (*env)->PopLocalFrame(env, NULL);
}

void p4_android_edit_pad_layout(void)
{
    JNIEnv *env = SDL_GetAndroidJNIEnv();
    if (!env || (*env)->PushLocalFrame(env, 3) < 0) return;
    jobject activity = SDL_GetAndroidActivity();
    jclass cls = activity ? (*env)->GetObjectClass(env, activity) : NULL;
    jmethodID method = cls ? (*env)->GetMethodID(env, cls, "editPadLayout", "()V") : NULL;
    if (method) (*env)->CallVoidMethod(env, activity, method);
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    (*env)->PopLocalFrame(env, NULL);
}

int p4pc_main(int argc, char **argv);
int p4pc_viewer_main(int argc, char **argv); /* src/viewer/p4pc_viewer.c, built into libmain for the scene gates */

JNIEXPORT void JNICALL Java_org_p4pc_game_P4Activity_nativeSetEnv(JNIEnv *env, jclass cls, jstring name, jstring value) {
    const char *n = (*env)->GetStringUTFChars(env, name, NULL);
    const char *v = (*env)->GetStringUTFChars(env, value, NULL);

    (void)cls;
    if (n != NULL && v != NULL) {
        setenv(n, v, 1);
    }
    if (n != NULL) (*env)->ReleaseStringUTFChars(env, name, n);
    if (v != NULL) (*env)->ReleaseStringUTFChars(env, value, v);
}
/* ---- mod import (org.p4pc.game.ModInstaller): the launcher asks the game's own package parser before anything is installed. Text crosses as
 * printable ASCII with TAB/LF only as separators, so a manifest cannot produce an invalid modified-UTF-8 string or break the line format. */
static void mod_text(char *out, size_t capacity, const char *text)
{
    size_t n = 0;
    for (; text && text[n] && n + 1 < capacity; ++n)
        out[n] = (unsigned char)text[n] < 32 || (unsigned char)text[n] > 126 ? '?' : text[n];
    out[n] = 0;
}

JNIEXPORT jstring JNICALL Java_org_p4pc_game_ModInstaller_nativeCheck(JNIEnv *env, jclass cls, jstring directory)
{
    (void)cls;
    const char *path = (*env)->GetStringUTFChars(env, directory, NULL);
    if (!path) return NULL;
    P4PackageInfo info;
    char reason[512], text[512], id[64], name[128], version[64], out[1024];
    memset(&info, 0, sizeof info);
    if (p4_mods_check_directory(path, &info, reason, sizeof reason)) {
        mod_text(text, sizeof text, reason[0] ? reason : "the game refused it");
        mod_text(id, sizeof id, info.id); /* empty when the manifest itself did not parse */
        mod_text(name, sizeof name, info.name);
        mod_text(version, sizeof version, info.version);
        snprintf(out, sizeof out, "ERR\t%s\t%s\t%s\t%s", text, id, name, version);
    } else {
        mod_text(id, sizeof id, info.id);
        mod_text(name, sizeof name, info.name);
        mod_text(version, sizeof version, info.version);
        snprintf(out, sizeof out, "OK\t%s\t%s\t%s", id, name, version);
    }
    (*env)->ReleaseStringUTFChars(env, directory, path);
    return (*env)->NewStringUTF(env, out);
}

typedef struct ModList { char *text; size_t size, capacity; } ModList;
static int mod_list_row(const P4PackageInstallation *entry, void *user)
{
    ModList *list = user;
    char folder[256], id[64], name[128], version[64], reason[600], shadows[200], row[1400];
    mod_text(folder, sizeof folder, entry->folder);
    mod_text(id, sizeof id, entry->info ? entry->info->id : "");
    mod_text(name, sizeof name, entry->info ? entry->info->name : "");
    mod_text(version, sizeof version, entry->info ? entry->info->version : "");
    if (!entry->diagnostic) reason[0] = 0;
    else if (entry->line) {
        char text[400];
        mod_text(text, sizeof text, entry->diagnostic);
        snprintf(reason, sizeof reason, "mod.ini line %u: %s", entry->line, text);
    } else {
        char text[400];
        mod_text(text, sizeof text, entry->diagnostic);
        snprintf(reason, sizeof reason, "mod.ini: %s", text);
    }
    mod_text(shadows, sizeof shadows, entry->shadows);
    int n = snprintf(row, sizeof row, "%c\t%s\t%s\t%s\t%s\t%d\t%s\t%s\n", entry->bundled ? 'B' : 'P', folder, id, name, version,
                     entry->info != NULL, reason, shadows);
    if (n < 0 || (size_t)n >= sizeof row) return -1;
    if (list->size + (size_t)n + 1 > list->capacity) {
        size_t capacity = list->capacity ? list->capacity * 2 : 4096;
        while (capacity < list->size + (size_t)n + 1) capacity *= 2;
        char *text = realloc(list->text, capacity);
        if (!text) return -1;
        list->text = text;
        list->capacity = capacity;
    }
    memcpy(list->text + list->size, row, (size_t)n + 1);
    list->size += (size_t)n;
    return 0;
}

/* Every package folder of the player root ("" when there is none) and of the shipped root: kind P/B, folder, id, name, version, valid 1/0,
 * reason, shadow note; one line each. */
JNIEXPORT jstring JNICALL Java_org_p4pc_game_ModInstaller_nativeList(JNIEnv *env, jclass cls, jstring root, jstring bundled)
{
    (void)cls;
    const char *player = (*env)->GetStringUTFChars(env, root, NULL);
    const char *shipped = (*env)->GetStringUTFChars(env, bundled, NULL);
    ModList list = {0};
    int status = player && shipped ? p4_mods_installations_scan_bundled(player[0] ? player : NULL, shipped[0] ? shipped : NULL,
                                                                          mod_list_row, &list) : -1;
    if (player) (*env)->ReleaseStringUTFChars(env, root, player);
    if (shipped) (*env)->ReleaseStringUTFChars(env, bundled, shipped);
    jstring result = status == 0 ? (*env)->NewStringUTF(env, list.text ? list.text : "") : NULL;
    free(list.text);
    return result;
}

JNIEXPORT void JNICALL Java_org_p4pc_game_P4Activity_nativeHardwareKeyboardChanged(
    JNIEnv *env, jclass cls, jboolean connected)
{
    (void)env;
    (void)cls;
    p4_settings_android_keyboard_presence(connected != JNI_FALSE);
}
/* The touch pad's analog stick: PadOverlay's thumb offset, read by pad_sdl.c on the game thread. */
JNIEXPORT void JNICALL Java_org_p4pc_game_P4Activity_nativeTouchStick(JNIEnv *env, jclass cls, jfloat x, jfloat y)
{
    (void)env;
    (void)cls;
    p4pc_pad_touch_stick(x, y);
}
void p4_settings_android_keyboard_watch(int enabled)
{
    static int watching;
    static jmethodID track;
    enabled = enabled != 0;
    if (watching == enabled) return;
    const char *input = getenv("P4PC_INPUT");
    if (input && (!strcmp(input, "script") || !strcmp(input, "virtual"))) return;
    JNIEnv *env = SDL_GetAndroidJNIEnv();
    if (!env) goto failed;
    if ((*env)->PushLocalFrame(env, 4) < 0) goto exception;
    jobject activity = SDL_GetAndroidActivity();
    if (!activity) goto pop_failed;
    if (!track) {
        jclass cls = (*env)->GetObjectClass(env, activity);
        if (!cls) goto pop_failed;
        track = (*env)->GetMethodID(env, cls, "trackHardwareKeyboard", "(Z)V");
        if (!track) goto pop_failed;
    }
    (*env)->CallVoidMethod(env, activity, track, enabled ? JNI_TRUE : JNI_FALSE);
    if ((*env)->ExceptionCheck(env)) goto pop_failed;
    (*env)->PopLocalFrame(env, NULL);
    watching = enabled;
    return;
pop_failed:
    (*env)->PopLocalFrame(env, NULL);
exception:
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
    }
failed:
    fputs("p4pc settings: cannot track Android hardware keyboards\n", stderr);
    exit(1);
}

int p4_android_prepare_restart(void)
{
    JNIEnv *env = SDL_GetAndroidJNIEnv();
    if (!env) return -1;
    if ((*env)->PushLocalFrame(env, 4) < 0) goto failed;
    jobject activity = SDL_GetAndroidActivity();
    if (!activity) goto pop_failed;
    jclass cls = (*env)->GetObjectClass(env, activity);
    if (!cls) goto pop_failed;
    jmethodID method = (*env)->GetMethodID(env, cls, "prepareRestart", "()Z");
    if (!method) goto pop_failed;
    jboolean accepted = (*env)->CallBooleanMethod(env, activity, method);
    if ((*env)->ExceptionCheck(env) || !accepted) goto pop_failed;
    (*env)->PopLocalFrame(env, NULL);
    return 0;
pop_failed:
    (*env)->PopLocalFrame(env, NULL);
failed:
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
    }
    fputs("p4pc restart: Android helper handoff failed\n", stderr);
    return -1;
}

/* Every exit() of the process, the game's own (a gate's reference compare exits 0 or 1; the window close exits 0) included: libmain is linked with
 * -Wl,--wrap=exit, so the status reaches the log, where tools/android_prog.py reads it (a process has no other way to report it to adb). */
extern void __real_exit(int status) __attribute__((noreturn));

__attribute__((noreturn)) void __wrap_exit(int status) {
    p4diag_shutdown(); /* the summary and the clean-exit line: the logger thread has only a moment after the status line */
    fprintf(stderr, "p4pc: exited with status %d\n", status);
    fflush(NULL);
    usleep(300000); /* the logger thread copies the pipe: give it the last lines */
    __real_exit(status);
}

static int sLogPipe[2] = {-1, -1};

static void *log_thread(void *arg) {
    char buf[8192], line[1024];
    size_t n = 0;
    ssize_t got;
    FILE *file = NULL;
    const char *path = getenv("P4PC_LOG_FILE");
    const char *lc = getenv("P4PC_LOGCAT");
    /* logcat is the log of a hand run; a test run (P4PC_LOG_FILE set) reads boot.log, and a game that prints thousands of lines a second must not
     * wait for logcat's daemon (it was most of a gate's time) */
    const int logcat = path == NULL || path[0] == '\0' || (lc != NULL && lc[0] != '\0' && lc[0] != '0');

    (void)arg;
    if (path != NULL && path[0] != '\0') {
        /* A player's boot.log keeps the previous run as boot.prev.log (boot.unclean.log when that run did not end by itself): the launcher exports them. */
        if (p4cfg_player_run()) (void)p4iso_rotate_log(path);
        file = fopen(path, "w");
    }
    while ((got = read(sLogPipe[0], buf, sizeof buf)) > 0) {
        if (file != NULL) {
            fwrite(buf, 1, (size_t)got, file);
            fflush(file);
        }
        for (ssize_t i = 0; logcat && i < got; i++) {
            if (buf[i] == '\n' || n == sizeof line - 1) {
                line[n] = '\0';
                __android_log_write(ANDROID_LOG_INFO, "p4pc", line);
                n = 0;
                if (buf[i] == '\n') continue;
            }
            line[n++] = buf[i];
        }
    }
    return NULL;
}

/* The game executable is on the disc (SLUS_217.82 at the root): copy it to the app's files directory so the loader can read it as a file. */
typedef struct {
    long long offset;
    long long size;
} ElfLoc;

static void find_elf(void *ctx, const char *path, long long offset, long long size) {
    if (strcmp(path, "SLUS_217.82") == 0) {
        ElfLoc *loc = ctx;
        loc->offset = offset;
        loc->size = size;
    }
}

static int extract_elf_copy(const char *iso, const char *dest) {
    FILE *in = p4_os_fopen_rb(iso);
    FILE *out;
    ElfLoc loc = {-1, 0};
    char buf[65536];

    if (in == NULL) return -1;
    if (iso_walk(in, 0, find_elf, &loc) != 0 || loc.offset < 0 || loc.size <= 0 || loc.size > (64 << 20) ||
        fseeko(in, (off_t)loc.offset, SEEK_SET) != 0) {
        fclose(in);
        return -1;
    }
    out = fopen(dest, "wb");
    if (out == NULL) {
        fclose(in);
        return -1;
    }
    for (long long left = loc.size; left > 0;) {
        const size_t want = left < (long long)sizeof buf ? (size_t)left : sizeof buf;
        const size_t got = fread(buf, 1, want, in);

        if (got == 0 || fwrite(buf, 1, got, out) != got) {
            fclose(in);
            fclose(out);
            return -1;
        }
        left -= (long long)got;
    }
    fclose(in);
    return fclose(out);
}

/* The copy above is skipped when the app's cached SLUS_217.82 came from this very disc image: `<dest>.id` holds the identity of the copy it made (the
 * image's size and modification time, its primary volume descriptor, the executable's place on the disc and a hash of 18 sampled blocks of it), and a start
 * that finds the same identity and a cached file of the recorded size reuses the file. Anything else (another disc image, an image edited in place, a
 * damaged or missing copy, P4PC_ELF_CACHE=0) copies again and rewrites the identity. */
#define ELF_ID_SAMPLES 16
#define ELF_ID_BLOCK 4096

static uint64_t elf_fnv(uint64_t h, const unsigned char *p, size_t n) {
    for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 0x100000001b3ull;
    return h;
}

/* The identity line of the disc image `in` whose executable is at `offset` (size bytes), or -1 when the image cannot be read. */
static int elf_identity(FILE *in, long long offset, long long size, char *out, size_t cap) {
    unsigned char block[ELF_ID_BLOCK];
    uint64_t pvd = 0xcbf29ce484222325ull, samples = 0xcbf29ce484222325ull;
    struct stat st;

    if (fstat(fileno(in), &st) != 0) return -1;
    if (iso_read_at(in, 16 * 2048LL, block, 2048) != 0) return -1;
    pvd = elf_fnv(pvd, block, 2048);
    for (int i = 0; i <= ELF_ID_SAMPLES + 1; i++) { /* the first block, 16 spread over the file, the last block */
        long long at = i == 0 ? 0 : i == ELF_ID_SAMPLES + 1 ? size - ELF_ID_BLOCK : size / (ELF_ID_SAMPLES + 1) * i;
        size_t n = ELF_ID_BLOCK;

        if (size < ELF_ID_BLOCK) {
            at = 0;
            n = (size_t)size;
        } else if (at > size - ELF_ID_BLOCK) {
            at = size - ELF_ID_BLOCK;
        }
        if (iso_read_at(in, offset + at, block, n) != 0) return -1;
        samples = elf_fnv(samples, block, n);
    }
    snprintf(out, cap, "P4ELF1 size=%lld mtime=%lld.%09ld disc=%016llx at=%lld len=%lld samples=%016llx\n", (long long)st.st_size, (long long)st.st_mtim.tv_sec,
             (long)st.st_mtim.tv_nsec, (unsigned long long)pvd, offset, size, (unsigned long long)samples);
    return 0;
}

/* The recorded executable place of an identity line: "at=<offset> len=<size>". */
static int elf_identity_place(const char *id, long long *offset, long long *size) {
    const char *at = strstr(id, " at="), *len = strstr(id, " len=");

    if (at == NULL || len == NULL) return -1;
    *offset = strtoll(at + 4, NULL, 10);
    *size = strtoll(len + 5, NULL, 10);
    return *offset > 0 && *size > 0 && *size <= (64 << 20) ? 0 : -1;
}

static long long file_size_of(const char *path) {
    struct stat st;

    return stat(path, &st) == 0 ? (long long)st.st_size : -1;
}

static int extract_elf(const char *iso, const char *dest) {
    char idpath[1100], saved[512], now[512];
    const char *mode = getenv("P4PC_ELF_CACHE");
    const int use = mode == NULL || strcmp(mode, "0") != 0;
    const uint64_t t0 = p4_os_now_ns();
    FILE *in = use ? p4_os_fopen_rb(iso) : NULL;
    long long offset = 0, size = 0;
    int rc;

    snprintf(idpath, sizeof idpath, "%s.id", dest);
    if (in != NULL) {
        FILE *f = fopen(idpath, "rb");
        size_t n = 0;

        if (f != NULL) {
            n = fread(saved, 1, sizeof saved - 1, f);
            fclose(f);
        }
        saved[n] = '\0';
        if (n > 0 && elf_identity_place(saved, &offset, &size) == 0 && file_size_of(dest) == size &&
            elf_identity(in, offset, size, now, sizeof now) == 0 && strcmp(now, saved) == 0) {
            fclose(in);
            fprintf(stderr, "p4pc: SLUS_217.82 cached, same disc image (%llu us)\n", (unsigned long long)((p4_os_now_ns() - t0) / 1000u));
            return 0;
        }
    }
    remove(idpath); /* a half-written copy must not pass for the disc's */
    rc = extract_elf_copy(iso, dest);
    if (in != NULL && rc == 0) {
        ElfLoc loc = {-1, 0};

        if (iso_walk(in, 0, find_elf, &loc) == 0 && loc.offset > 0 && loc.size > 0 && file_size_of(dest) == loc.size &&
            elf_identity(in, loc.offset, loc.size, now, sizeof now) == 0) {
            char tmp[1120];
            FILE *f;

            snprintf(tmp, sizeof tmp, "%s.tmp", idpath);
            f = fopen(tmp, "wb");
            if (f != NULL) {
                const int ok = fputs(now, f) >= 0;

                if (fclose(f) != 0 || !ok || rename(tmp, idpath) != 0) remove(tmp);
            }
        }
    }
    if (in != NULL) fclose(in);
    fprintf(stderr, "p4pc: SLUS_217.82 %s (%llu us)\n", rc == 0 ? "copied from the disc image" : "copy failed", (unsigned long long)((p4_os_now_ns() - t0) / 1000u));
    return rc;
}

#ifdef P4_GUEST64
/* The arena is this thread's stack (main below): its top holds bionic's thread block and the native frames of p4pc_main (the game itself runs on the
 * arena's guest stacks), and its bottom the region ART protects when it attaches the thread (SDL_GetAndroidJNIEnv, before this runs). Both are taken out of
 * the arena's allocator, so no game stack is placed on them: one block at the bottom, one at the top, the middle allocated and freed to push the top one up. */
static void reserve_native_stack(void) {
    const size_t low = 64u << 10, top = 512u << 10, page = 4096u;
    const size_t mid = P4_GUEST_STACKS_SIZE - (low + page) - 2 * page - (top + page);

    if (p4_guest_stack_alloc(low) == NULL) return;
    void *middle = p4_guest_stack_alloc(mid);

    (void)p4_guest_stack_alloc(top);
    p4_guest_stack_free(middle);
}
#else
static void reserve_native_stack(void) {}
#endif

/* ---- scheduling, display rate and thermal state (docs/platform/performance.md, "Android scheduling") ----
 * Four things a phone offers an app that wants a steady 30 fps, each guarded at run time by the symbol or the permission being there and each with a switch:
 *  - the game thread's priority (P4PC_GAME_NICE=<nice>|normal; default -4): the render thread asks for a high priority already, and the game thread is the
 *    one that decides whether a frame takes two ticks or three;
 *  - the frame-rate hint (P4PC_FRAME_RATE_HINT=0 turns it off, a number sets the rate; default 30): the window's content is 30 frames per second, so a 90/120 Hz panel
 *    may run at 30, 60 or 120 Hz of its own choosing rather than stay at its top rate; only a hint, and only where the change is seamless (API 30/31, ANativeWindow);
 *  - the performance hint session (ADPF, opt-in: P4PC_ADPF=1, P4PC_ADPF_TARGET_MS=<ms of work per flip>, default 25; API 33, APerformanceHint): the game and
 *    render threads report how long each flip's work took, and the system picks the CPU frequency and cluster for that instead of reacting after the fact. Off by
 *    default because its effect is the device's policy and the only phone to try it on (Galaxy S20+, "HAL Support: false") refuses sessions;
 *  - the thermal status (AThermal, API 30): logged when it changes, and, only when P4PC_THERMAL_DYNRES=1 and video.dynamic is on, it lowers the dynamic
 *    resolution's GPU budget (p4gl_dynres_thermal).
 * All of them are driven from the game thread's flip (p4pc_flip_observer); nothing here touches the game's state, so a run is the same whatever they do. */
#include <dirent.h>
#include <time.h>
#include <dlfcn.h>
#include <sys/syscall.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_video.h>
#include "p4pc/pace.h"
#include "p4pc/clock_hold.h"

typedef struct PerfHintManager PerfHintManager;
typedef struct PerfHintSession PerfHintSession;
typedef struct PerfThermalManager PerfThermalManager;
static PerfHintManager *(*pfHintManager)(void);
static PerfHintSession *(*pfHintCreate)(PerfHintManager *, const int32_t *, size_t, int64_t);
static int (*pfHintReport)(PerfHintSession *, int64_t);
static void (*pfHintClose)(PerfHintSession *);
static PerfThermalManager *(*pfThermalAcquire)(void);
static int (*pfThermalStatus)(PerfThermalManager *);
static float (*pfThermalHeadroom)(PerfThermalManager *, int);
static int (*pfFrameRate)(void *, float, signed char);
static int (*pfFrameRateStrategy)(void *, float, signed char, signed char);

static int perf_env_off(const char *name) {
    const char *e = getenv(name);

    return e != NULL && (e[0] == '0' || strcmp(e, "off") == 0 || strcmp(e, "normal") == 0);
}

static void perf_game_priority(void) {
    const char *e = getenv("P4PC_GAME_NICE");
    int nice = -4;

    if (getenv("P4PC_SETTINGS_TEST") != NULL) return; /* that run lowered the thread's priority on purpose, above */
    if (perf_env_off("P4PC_GAME_NICE")) {
        fputs("p4pc android: game thread priority left at normal (P4PC_GAME_NICE)\n", stderr);
        return;
    }
    if (e != NULL && e[0] != '\0') nice = atoi(e);
    if (nice < -20 || nice > 0) nice = -4;
    if (setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), nice) == 0)
        fprintf(stderr, "p4pc android: game thread nice %d (was 0, now %d)\n", nice, getpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid)));
    else
        perror("p4pc android: cannot raise the game thread's priority");
}

/* The thread id of the thread named `name` (the comm, at most 15 characters), or 0. */
static int32_t perf_find_thread(const char *name) {
    DIR *d = opendir("/proc/self/task");
    struct dirent *de;
    int32_t found = 0;

    if (d == NULL) return 0;
    while (found == 0 && (de = readdir(d)) != NULL) {
        char path[64], comm[32];
        FILE *f;

        if (de->d_name[0] < '0' || de->d_name[0] > '9') continue;
        snprintf(path, sizeof path, "/proc/self/task/%s/comm", de->d_name);
        f = fopen(path, "r");
        if (f == NULL) continue;
        if (fgets(comm, sizeof comm, f) != NULL) {
            comm[strcspn(comm, "\n")] = '\0';
            if (strcmp(comm, name) == 0) found = atoi(de->d_name);
        }
        fclose(f);
    }
    closedir(d);
    return found;
}

static void *perf_window(void) {
    SDL_Window *window = p4pc_pad_sdl_window();

    return window != NULL ? SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, NULL) : NULL;
}

/* Asks for the frame rate of the content on the window's current surface (a resumed app has a new one). */
static void perf_frame_rate(void) {
    static void *applied;
    static float appliedRate;
    const char *e = getenv("P4PC_FRAME_RATE_HINT");
    float rate = 30.0f;
    void *window;
    int rc = -1;

    if (perf_env_off("P4PC_FRAME_RATE_HINT") || (pfFrameRate == NULL && pfFrameRateStrategy == NULL)) return;
    if (e != NULL && atof(e) >= 1.0) rate = (float)atof(e);
    else if (p4_dt_active) rate = (float)p4dt_rate(); /* the delta-time mode (include/p4pc/dt.h) updates at its rate while it is on, the PS2's 30 otherwise */
    window = perf_window();
    if (window == NULL || (window == applied && rate == appliedRate)) return;
    appliedRate = rate;
    if (pfFrameRateStrategy != NULL)
        rc = pfFrameRateStrategy(window, rate, 1 /* FIXED_SOURCE */, 0 /* only if seamless */);
    else
        rc = pfFrameRate(window, rate, 1);
    applied = window;
    fprintf(stderr, "p4pc android: frame rate hint %.0f Hz on the surface -> %d\n", (double)rate, rc);
}

static PerfHintSession *sHintSession;
static int32_t sHintRender;
static int sHintFailed;

static void perf_hint_session(void) {
    static PerfHintManager *manager;
    const char *e = getenv("P4PC_ADPF_TARGET_MS");
    double ms = e != NULL && atof(e) >= 1.0 ? atof(e) : 25.0;
    int32_t tids[2];
    size_t n = 0;
    const int32_t render = perf_find_thread("p4gl render");

    if (sHintFailed || pfHintCreate == NULL || getenv("P4PC_ADPF") == NULL || getenv("P4PC_ADPF")[0] != '1') return;
    if (sHintSession != NULL && render == sHintRender) return;
    if (sHintSession != NULL) {
        pfHintClose(sHintSession); /* the render thread was replaced with the GL context */
        sHintSession = NULL;
    }
    if (manager == NULL) manager = pfHintManager();
    if (manager == NULL) {
        sHintFailed = 1;
        return;
    }
    tids[n++] = (int32_t)syscall(SYS_gettid);
    if (render != 0) tids[n++] = render; /* a run without a render thread (or before it starts) hints the game thread alone, and the session is made again when the render thread appears or is replaced */
    sHintSession = pfHintCreate(manager, tids, n, (int64_t)(ms * 1e6));
    sHintRender = render;
    fprintf(stderr, "p4pc android: performance hint session %s (threads %d%s, target %.1f ms of work per flip)\n", sHintSession != NULL ? "created" : "refused",
            (int)tids[0], render != 0 ? " + render" : " only", ms);
    if (sHintSession == NULL) sHintFailed = 1;
}

static int sThermalStatus; /* the last thermal status read (AThermal scale; 0 until the first read): the clock hold stands down from "moderate" up */

static void perf_thermal(void) {
    static PerfThermalManager *manager;
    static int status = -1, failed;
    int now;

    if (failed || pfThermalAcquire == NULL) return;
    if (manager == NULL) {
        manager = pfThermalAcquire();
        if (manager == NULL) {
            failed = 1;
            return;
        }
    }
    now = pfThermalStatus(manager);
    sThermalStatus = now > 0 ? now : 0;
    if (now == status) return;
    status = now;
    if (pfThermalHeadroom != NULL)
        fprintf(stderr, "p4pc android: thermal status %d (headroom in 10 s: %.2f)\n", now, (double)pfThermalHeadroom(manager, 10));
    else
        fprintf(stderr, "p4pc android: thermal status %d\n", now);
    if (getenv("P4PC_THERMAL_DYNRES") != NULL && getenv("P4PC_THERMAL_DYNRES")[0] == '1') {
        p4gl_dynres_thermal((unsigned)(now < 0 ? 0 : now));
        fputs("p4pc android: dynamic resolution budget follows the thermal status (P4PC_THERMAL_DYNRES)\n", stderr);
    }
}

/* How long after the process was started the game first flipped (a cold start's end): the process's start time is field 22 of /proc/self/stat, in clock ticks since boot. */
static void perf_first_flip(void) {
    FILE *f = fopen("/proc/self/stat", "r");
    char line[1024], *p;
    struct timespec ts;
    long long start_ticks = 0;

    if (f == NULL) return;
    p = fgets(line, sizeof line, f) != NULL ? strrchr(line, ')') : NULL;
    fclose(f);
    if (p == NULL) return;
    for (int field = 3; field <= 22 && p != NULL; field++) {
        p = strchr(p + 1, ' ');
    }
    if (p != NULL) start_ticks = atoll(p + 1);
    clock_gettime(CLOCK_BOOTTIME, &ts);
    fprintf(stderr, "p4pc android: first flip %.0f ms after the process started\n",
            (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec * 1e-6 - (double)start_ticks * 1e3 / (double)sysconf(_SC_CLK_TCK));
}

/* ---- the clock hold (include/p4pc/clock_hold.h; P4PC_CLOCK_HOLD=0 off, 1 always, default: while the flips are close to the tick) and where the threads run ----
 * Every 15 flips the cores of the game and render threads and the clock of those cores are sampled, and every 300 flips (ten seconds at 30 fps) one line says
 * what they were: the evidence for a phone that is slow until it is touched (public issue #14) is whether the thread sat on a slow core at a low clock. */
static P4ClockHold sHold;
static int sHoldMode = -1; /* 0 off, 1 always, 2 automatic */

static int perf_read_int(const char *path) {
    FILE *f = fopen(path, "r");
    int v = -1;

    if (f == NULL) return -1;
    if (fscanf(f, "%d", &v) != 1) v = -1;
    fclose(f);
    return v;
}

static int perf_cpu_mhz(int cpu, const char *file) {
    char path[96];
    int khz;

    if (cpu < 0 || cpu > 31) return -1;
    snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%d/cpufreq/%s", cpu, file);
    khz = perf_read_int(path);
    return khz > 0 ? khz / 1000 : -1;
}

/* The core a thread last ran on: field 39 of its stat (after the ")" the state is field 3). */
static int perf_thread_cpu(int32_t tid) {
    char path[64], text[640], *p;
    FILE *f;
    size_t n;
    int field;

    snprintf(path, sizeof path, "/proc/self/task/%d/stat", (int)tid);
    f = fopen(path, "r");
    if (f == NULL) return -1;
    n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    text[n] = '\0';
    p = strrchr(text, ')');
    if (p == NULL) return -1;
    for (field = 3, p++; field < 39 && *p != '\0'; p++)
        if (*p == ' ') field++;
    return field == 39 && *p >= '0' && *p <= '9' ? atoi(p) : -1;
}

typedef struct {
    unsigned hits[32], samples;
    long mhz_sum;
    int mhz_min, mhz_n;
} PerfCpuWindow;

static void perf_cpu_add(PerfCpuWindow *w, int cpu) {
    int mhz;

    if (cpu < 0 || cpu > 31) return;
    w->hits[cpu]++;
    w->samples++;
    mhz = perf_cpu_mhz(cpu, "scaling_cur_freq");
    if (mhz > 0) {
        w->mhz_sum += mhz;
        if (w->mhz_n == 0 || mhz < w->mhz_min) w->mhz_min = mhz;
        w->mhz_n++;
    }
}

static void perf_cpu_text(const PerfCpuWindow *w, char *out, size_t cap) {
    int best = 0;

    if (w->samples == 0) {
        snprintf(out, cap, "unknown");
        return;
    }
    for (int i = 1; i < 32; i++)
        if (w->hits[i] > w->hits[best]) best = i;
    snprintf(out, cap, "cpu%d %u%% at %d MHz mean (%d lowest, max %d)", best, w->hits[best] * 100u / w->samples, w->mhz_n ? (int)(w->mhz_sum / w->mhz_n) : -1,
             w->mhz_n ? w->mhz_min : -1, perf_cpu_mhz(best, "cpuinfo_max_freq"));
}

static void perf_clock_hold_and_cores(unsigned flip, uint64_t work_ns) {
    static PerfCpuWindow game, render;
    static int32_t renderTid;
    int hold;

    if (sHoldMode < 0) {
        const char *e = getenv("P4PC_CLOCK_HOLD");

        sHoldMode = e == NULL || e[0] == '\0' ? 2 : e[0] == '0' ? 0 : e[0] == '1' ? 1 : 2;
        fprintf(stderr, "p4pc android: clock hold %s (P4PC_CLOCK_HOLD)\n", sHoldMode == 0 ? "off" : sHoldMode == 1 ? "always" : "when the flips are close to the tick");
    }
    hold = sHoldMode == 1 ? 1 : sHoldMode == 2 ? p4_clock_hold_flip(&sHold, flip, work_ns) : 0;
    if (sThermalStatus >= 2 && sHoldMode != 1) hold = 0; /* a phone that is already warm is not made warmer */
    if (hold != p4pc_clock_hold) {
        p4pc_clock_hold = hold;
        fprintf(stderr, "p4pc android: clock hold %s at flip %u (the last flip's work %.1f ms)\n", hold ? "on" : "off", flip, (double)work_ns * 1e-6);
    }
    if (flip % 15u == 7u) {
        if (renderTid == 0) renderTid = perf_find_thread("p4gl render"); /* a run without a render thread looks again each time: a scan of the thread list twice a second */
        perf_cpu_add(&game, perf_thread_cpu((int32_t)syscall(SYS_gettid)));
        if (renderTid != 0) perf_cpu_add(&render, perf_thread_cpu(renderTid));
    }
    if (flip % 300u == 7u && game.samples != 0) {
        char g[120], r[120];

        perf_cpu_text(&game, g, sizeof g);
        perf_cpu_text(&render, r, sizeof r);
        fprintf(stderr, "p4pc android: cores flip %u: game %s; render %s; clock hold %d\n", flip, g, r, hold);
        memset(&game, 0, sizeof game);
        memset(&render, 0, sizeof render);
        renderTid = 0;
    }
}

static void perf_flip(unsigned flip, uint64_t work_ns) {
    static int first = 1;

    if (first) {
        first = 0;
        perf_first_flip();
    }
    if (sHintSession != NULL) pfHintReport(sHintSession, (int64_t)work_ns);
    perf_clock_hold_and_cores(flip, work_ns);
    if (flip % 60u == 30u) perf_frame_rate();
    if (flip % 300u == 150u) perf_hint_session();
    if (flip % 120u == 60u) perf_thermal();
}

static void perf_init(void) {
    void *lib = dlopen("libandroid.so", RTLD_NOW);

    if (lib != NULL) {
        pfHintManager = (PerfHintManager * (*)(void)) dlsym(lib, "APerformanceHint_getManager");
        pfHintCreate = (PerfHintSession * (*)(PerfHintManager *, const int32_t *, size_t, int64_t)) dlsym(lib, "APerformanceHint_createSession");
        pfHintReport = (int (*)(PerfHintSession *, int64_t))dlsym(lib, "APerformanceHint_reportActualWorkDuration");
        pfHintClose = (void (*)(PerfHintSession *))dlsym(lib, "APerformanceHint_closeSession");
        if (pfHintManager == NULL || pfHintReport == NULL || pfHintClose == NULL) pfHintCreate = NULL;
        pfThermalAcquire = (PerfThermalManager * (*)(void)) dlsym(lib, "AThermal_acquireManager");
        pfThermalStatus = (int (*)(PerfThermalManager *))dlsym(lib, "AThermal_getCurrentThermalStatus");
        pfThermalHeadroom = (float (*)(PerfThermalManager *, int))dlsym(lib, "AThermal_getThermalHeadroom");
        if (pfThermalStatus == NULL) pfThermalAcquire = NULL;
        pfFrameRate = (int (*)(void *, float, signed char))dlsym(lib, "ANativeWindow_setFrameRate");
        pfFrameRateStrategy = (int (*)(void *, float, signed char, signed char))dlsym(lib, "ANativeWindow_setFrameRateWithChangeStrategy");
    }
    fprintf(stderr, "p4pc android: platform hooks: performance hint %d, thermal %d, frame rate %d\n", pfHintCreate != NULL, pfThermalAcquire != NULL,
            pfFrameRate != NULL || pfFrameRateStrategy != NULL);
    perf_game_priority();
    p4pc_flip_observer = perf_flip;
}

static void *game_thread(void *arg) {
    char *argv[2] = {(char *)"p4pc", NULL};
    int argc = 1;
    const char *elf = getenv("P4PC_ELF");
    const char *iso = getenv("P4PC_ISO");
    const char *log = getenv("P4PC_LOG_FILE");
    char dest[1024];
    int *rc = arg;
    p4_os_init(); /* Per-thread alternate signal stack, before extraction/JNI work. */
    perf_init();

    /* The real-game settings witness replaced its standalone entry, which set
     * its own nice level. Android SELinux forbids adb/run-as renicing this
     * process, so lower the owned worker before JNI/game initialization. */
    const char *input = getenv("P4PC_INPUT");
    if (getenv("P4PC_SETTINGS_TEST") != NULL && input && !strcmp(input, "script")) {
        if (setpriority(PRIO_PROCESS, 0, 15) != 0 || getpriority(PRIO_PROCESS, 0) != 15) {
            perror("p4pc: cannot lower automated settings worker priority");
            *rc = 1;
            return NULL;
        }
        fputs("p4pc: automated settings worker nice 15\n", stderr);
    }

    /* Attach this thread to the JVM now, on its own stack. The 64-bit game runs on stacks in guest memory (the kernel model's threads), and ART's
     * first attach of a thread checks the stack pointer against the thread's own stack bounds (a native thread's SDL calls attach it lazily:
     * "Check failed: FindStackTop() > stack_end" and an abort). An attached thread is found by its TLS slot, whatever stack it runs on. */
    (void)SDL_GetAndroidJNIEnv();
    reserve_native_stack();
    if ((elf == NULL || elf[0] == '\0') && iso != NULL && log != NULL) {
        char *slash;

        snprintf(dest, sizeof dest, "%s", log);
        slash = strrchr(dest, '/');
        if (slash != NULL && (size_t)(slash - dest) + 14 < sizeof dest) {
            strcpy(slash + 1, "SLUS_217.82");
            if (extract_elf(iso, dest) == 0) {
                elf = dest;
            } else {
                fprintf(stderr, "p4pc: cannot read SLUS_217.82 from the disc image\n");
            }
        }
    }
    if (elf != NULL && elf[0] != '\0') {
        argv[1] = (char *)elf;
        argc = 2;
    }

    if (getenv("P4PC_PROGRAM") != NULL && strcmp(getenv("P4PC_PROGRAM"), "viewer") == 0) {
        /* P4PC_ARGS: the viewer's arguments after the executable ("title /sdcard/.../title.png"), space separated */
        static char words[1024];
        char *vargv[16] = {(char *)"p4pc_viewer", NULL};
        int n = 1;

        if (argc > 1) vargv[n++] = argv[1];
        snprintf(words, sizeof words, "%s", getenv("P4PC_ARGS") != NULL ? getenv("P4PC_ARGS") : "");
        for (char *w = strtok(words, " "); w != NULL && n < 15; w = strtok(NULL, " ")) {
            vargv[n++] = w;
        }
        *rc = p4pc_viewer_main(n, vargv);
        return NULL;
    }
    *rc = p4pc_main(argc, argv);
    return NULL;
}

/* P4PC_CPU_MASK=<hex>: a measurement switch that makes a phone behave like one with fewer or slower cores. Every thread of the process (the game,
 * the render thread, the audio threads, ART's and the driver's) is kept on the CPUs of the mask: a thread created by a pinned one inherits it, and
 * a watcher re-applies it to every thread of /proc/self/task every 200 ms for the ones the system or a library starts by other means. Without root
 * this is the only way to do it: an adb shell or run-as taskset is refused by SELinux. 0xf is the four little cores of a Snapdragon 865 (cpu0-3).
 * Unset or 0: nothing runs. */
static void *cpu_pin_thread(void *arg) {
    unsigned long long mask = (unsigned long long)(uintptr_t)arg;
    uint64_t set[16] = {0}; /* the kernel's CPU bit set, 1024 CPUs; the syscall because the NDK's sched.h hides cpu_set_t from a strict C mode */
    int first = 1;

    set[0] = mask;
    for (;;) {
        DIR *dir = opendir("/proc/self/task");
        int threads = 0, refused = 0;

        if (dir != NULL) {
            struct dirent *entry;

            while ((entry = readdir(dir)) != NULL) {
                int tid = atoi(entry->d_name);

                if (tid <= 0) continue;
                threads++;
                if (syscall(__NR_sched_setaffinity, tid, sizeof set, set) != 0) refused++;
            }
            closedir(dir);
        }
        if (first) {
            fprintf(stderr, "p4pc: P4PC_CPU_MASK=0x%llx: %d threads, %d refused\n", mask, threads, refused);
            first = 0;
        }
        nanosleep(&(struct timespec){0, 200 * 1000 * 1000}, NULL);
    }
    return NULL;
}

static void start_cpu_pin(void) {
    const char *text = getenv("P4PC_CPU_MASK");
    unsigned long long mask = text != NULL ? strtoull(text, NULL, 16) : 0;
    pthread_t watcher;

    if (mask == 0) return;
    if (pthread_create(&watcher, NULL, cpu_pin_thread, (void *)(uintptr_t)mask) == 0) pthread_detach(watcher);
}

int main(int argc, char **argv) {
    pthread_attr_t attr;
    pthread_t logger, game;
    int rc = 1;

    (void)argc;
    (void)argv;
    /* SDL reapplies its orientation policy when a paused surface returns. Keep
     * that policy consistent with P4Activity's landscape manifest declaration. */
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    if (pipe(sLogPipe) == 0) {
        dup2(sLogPipe[1], 2);
        dup2(sLogPipe[1], 1);
        setvbuf(stderr, NULL, _IOLBF, 0);
        pthread_create(&logger, NULL, log_thread, NULL);
    }
    start_cpu_pin();
#ifdef P4_GUEST64
    /* The 64-bit model keeps the game's stacks in guest memory (the stack arena of the guest block), so the thread that runs the game is created
     * on that arena: ART judges every Java call and every JNI reference of a thread by the stack bounds the thread was attached with (a call
     * from a stack outside them fails with a StackOverflowError, and a reference to a string on it is "an invalid JNI transition frame
     * reference"), and SDL's Android calls are Java calls made from the game's stacks. docs/android.md, "The 64-bit build". */
    if (p4_guest_init() != 0) {
        __android_log_write(ANDROID_LOG_ERROR, "p4pc", "cannot reserve the guest block");
        return 1;
    }
    pthread_attr_init(&attr);
    if (pthread_attr_setstack(&attr, p4_guest_base + P4_GUEST_STACKS, P4_GUEST_STACKS_SIZE) != 0) {
        __android_log_write(ANDROID_LOG_ERROR, "p4pc", "cannot use the stack arena as a stack");
        return 1;
    }
#else
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 16u << 20);
#endif
    if (pthread_create(&game, &attr, game_thread, &rc) != 0) {
        __android_log_write(ANDROID_LOG_ERROR, "p4pc", "cannot start the game thread");
        return 1;
    }
    pthread_join(game, NULL);
    fflush(NULL);
    /* the game's end is the process's: leave through exit so the logger drains and the activity finishes */
    exit(rc);
}
