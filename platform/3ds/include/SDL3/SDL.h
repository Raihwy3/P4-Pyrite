/* Minimal SDL3 compatibility shim for Nintendo 3DS (libctru).
 * Provides real libctru-backed threading, mutexes, condvars, semaphores, atomics, and ticks
 * so Izanagi's platform modules compile unmodified for ARMv6K 3DS. */
#ifndef P4_3DS_SDL3_SDL_H
#define P4_3DS_SDL3_SDL_H

#include <3ds.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#define SDLCALL

typedef int8_t   Sint8;
typedef uint8_t  Uint8;
typedef int16_t  Sint16;
typedef uint16_t Uint16;
typedef int32_t  Sint32;
typedef uint32_t Uint32;
typedef int64_t  Sint64;
typedef uint64_t Uint64;

/* ---- Time ---- */
static inline Uint64 SDL_GetTicksNS(void)
{
    u64 ticks = svcGetSystemTick();
    u64 sec = ticks / SYSCLOCK_ARM11;
    u64 rem = ticks % SYSCLOCK_ARM11;
    return sec * 1000000000ull + (rem * 1000000000ull) / SYSCLOCK_ARM11;
}

static inline Uint64 SDL_GetTicks(void)
{
    return SDL_GetTicksNS() / 1000000ull;
}

static inline void SDL_Delay(Uint32 ms)
{
    svcSleepThread((s64)ms * 1000000ll);
}

static inline void SDL_DelayNS(Uint64 ns)
{
    svcSleepThread((s64)ns);
}

/* ---- Mutex / Condition / Semaphore ---- */
typedef struct SDL_Mutex {
    RecursiveLock lock;
} SDL_Mutex;

static inline SDL_Mutex *SDL_CreateMutex(void)
{
    SDL_Mutex *m = (SDL_Mutex *)calloc(1, sizeof *m);
    if (m) RecursiveLock_Init(&m->lock);
    return m;
}
static inline void SDL_DestroyMutex(SDL_Mutex *m) { free(m); }
static inline void SDL_LockMutex(SDL_Mutex *m) { if (m) RecursiveLock_Lock(&m->lock); }
static inline bool SDL_TryLockMutex(SDL_Mutex *m) { return m ? (RecursiveLock_TryLock(&m->lock) == 0) : false; }
static inline void SDL_UnlockMutex(SDL_Mutex *m) { if (m) RecursiveLock_Unlock(&m->lock); }

typedef struct SDL_Condition {
    LightLock ll;
    CondVar cv;
} SDL_Condition;

static inline SDL_Condition *SDL_CreateCondition(void)
{
    SDL_Condition *c = (SDL_Condition *)calloc(1, sizeof *c);
    if (c) {
        LightLock_Init(&c->ll);
        CondVar_Init(&c->cv);
    }
    return c;
}
static inline void SDL_DestroyCondition(SDL_Condition *c) { free(c); }
static inline void SDL_SignalCondition(SDL_Condition *c)
{
    if (!c) return;
    LightLock_Lock(&c->ll);
    CondVar_Signal(&c->cv);
    LightLock_Unlock(&c->ll);
}
static inline void SDL_BroadcastCondition(SDL_Condition *c)
{
    if (!c) return;
    LightLock_Lock(&c->ll);
    CondVar_Broadcast(&c->cv);
    LightLock_Unlock(&c->ll);
}
static inline void SDL_WaitCondition(SDL_Condition *c, SDL_Mutex *m)
{
    if (!c || !m) return;
    LightLock_Lock(&c->ll);
    RecursiveLock_Unlock(&m->lock);
    CondVar_Wait(&c->cv, &c->ll);
    LightLock_Unlock(&c->ll);
    RecursiveLock_Lock(&m->lock);
}
static inline bool SDL_WaitConditionTimeout(SDL_Condition *c, SDL_Mutex *m, Sint32 ms)
{
    if (!c || !m) return false;
    LightLock_Lock(&c->ll);
    RecursiveLock_Unlock(&m->lock);
    int r = CondVar_WaitTimeout(&c->cv, &c->ll, (s64)ms * 1000000ll);
    LightLock_Unlock(&c->ll);
    RecursiveLock_Lock(&m->lock);
    return r == 0;
}

typedef struct SDL_Semaphore {
    LightSemaphore sem;
} SDL_Semaphore;

static inline SDL_Semaphore *SDL_CreateSemaphore(Uint32 initial)
{
    SDL_Semaphore *s = (SDL_Semaphore *)calloc(1, sizeof *s);
    if (s) LightSemaphore_Init(&s->sem, (s16)initial, 32767);
    return s;
}
static inline void SDL_DestroySemaphore(SDL_Semaphore *s) { free(s); }
static inline void SDL_SignalSemaphore(SDL_Semaphore *s) { if (s) LightSemaphore_Release(&s->sem, 1); }
static inline void SDL_WaitSemaphore(SDL_Semaphore *s) { if (s) LightSemaphore_Acquire(&s->sem, 1); }
static inline bool SDL_WaitSemaphoreTimeout(SDL_Semaphore *s, Sint32 ms)
{
    if (!s) return false;
    u64 end = SDL_GetTicks() + (u64)(ms > 0 ? ms : 0);
    while (LightSemaphore_TryAcquire(&s->sem, 1) != 0) {
        if (SDL_GetTicks() >= end) return false;
        svcSleepThread(500000ll);
    }
    return true;
}

/* ---- Threads ---- */
typedef int (SDLCALL *SDL_ThreadFunction)(void *data);

typedef struct SDL_Thread {
    Thread handle;
    SDL_ThreadFunction fn;
    void *data;
    int status;
} SDL_Thread;

static inline void p4_3ds_thread_trampoline(void *arg)
{
    SDL_Thread *t = (SDL_Thread *)arg;
    t->status = t->fn(t->data);
}

static inline SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data)
{
    (void)name;
    SDL_Thread *t = (SDL_Thread *)calloc(1, sizeof *t);
    if (!t) return NULL;
    t->fn = fn;
    t->data = data;
    s32 prio = 0x30;
    svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
    /* Give worker threads higher priority (lower number on 3DS) so they preempt cooperative main thread when signaled. */
    t->handle = threadCreate(p4_3ds_thread_trampoline, t, 64 * 1024, prio > 0x18 ? prio - 1 : prio, -2, false);
    if (!t->handle) {
        free(t);
        return NULL;
    }
    return t;
}

static inline void SDL_WaitThread(SDL_Thread *t, int *status)
{
    if (!t) return;
    threadJoin(t->handle, U64_MAX);
    threadFree(t->handle);
    if (status) *status = t->status;
    free(t);
}

static inline void SDL_DetachThread(SDL_Thread *t)
{
    if (!t) return;
    threadDetach(t->handle);
    free(t);
}

static inline Uint64 SDL_GetPerformanceCounter(void) { return svcGetSystemTick(); }
static inline Uint64 SDL_GetPerformanceFrequency(void) { return SYSCLOCK_ARM11; }
static inline const char *SDL_getenv(const char *name) { return getenv(name); }
static inline int SDL_strcasecmp(const char *a, const char *b) { return strcasecmp(a, b); }
static inline int SDL_strncasecmp(const char *a, const char *b, size_t n) { return strncasecmp(a, b, n); }
#define SDL_zero(x) memset(&(x), 0, sizeof(x))

typedef enum SDL_ThreadPriority {
    SDL_THREAD_PRIORITY_LOW,
    SDL_THREAD_PRIORITY_NORMAL,
    SDL_THREAD_PRIORITY_HIGH,
    SDL_THREAD_PRIORITY_TIME_CRITICAL
} SDL_ThreadPriority;

static inline bool SDL_SetCurrentThreadPriority(SDL_ThreadPriority p) { (void)p; return true; }

/* ---- Atomics ---- */
typedef struct SDL_AtomicInt { _Atomic int value; } SDL_AtomicInt;
static inline int SDL_GetAtomicInt(SDL_AtomicInt *a) { return atomic_load(&a->value); }
static inline int SDL_SetAtomicInt(SDL_AtomicInt *a, int v) { return atomic_exchange(&a->value, v); }
static inline int SDL_AddAtomicInt(SDL_AtomicInt *a, int v) { return atomic_fetch_add(&a->value, v); }

/* ---- Minimal stubs for UI / Window / Events / Gamepad ---- */
typedef struct SDL_Window SDL_Window;
typedef struct SDL_Gamepad SDL_Gamepad;
typedef void *SDL_GLContext;
typedef Uint64 SDL_WindowFlags;
typedef Sint32 SDL_Scancode;
typedef Uint32 SDL_Keycode;

enum {
    SDL_SCANCODE_UNKNOWN = 0,
    SDL_SCANCODE_K = 14,
    SDL_SCANCODE_COUNT = 512
};

typedef enum SDL_EventType {
    SDL_EVENT_QUIT = 0x100,
    SDL_EVENT_WILL_ENTER_BACKGROUND = 0x103,
    SDL_EVENT_DID_ENTER_BACKGROUND = 0x104,
    SDL_EVENT_WILL_ENTER_FOREGROUND = 0x105,
    SDL_EVENT_DID_ENTER_FOREGROUND = 0x106,
    SDL_EVENT_KEY_DOWN = 0x300,
    SDL_EVENT_KEY_UP = 0x301,
    SDL_EVENT_MOUSE_MOTION = 0x400,
    SDL_EVENT_MOUSE_BUTTON_DOWN = 0x401,
    SDL_EVENT_MOUSE_BUTTON_UP = 0x402,
    SDL_EVENT_MOUSE_WHEEL = 0x403,
    SDL_EVENT_GAMEPAD_BUTTON_DOWN = 0x651,
    SDL_EVENT_GAMEPAD_BUTTON_UP = 0x652,
    SDL_EVENT_FINGER_DOWN = 0x700,
    SDL_EVENT_FINGER_UP = 0x701,
    SDL_EVENT_FINGER_MOTION = 0x702,
    SDL_EVENT_RENDER_DEVICE_RESET = 0x2001
} SDL_EventType;

typedef struct SDL_KeyboardEvent {
    Uint32 type;
    Uint32 which;
    Uint32 windowID;
    SDL_Scancode scancode;
    SDL_Keycode key;
    Uint16 mod;
    bool down;
    bool repeat;
} SDL_KeyboardEvent;

typedef struct SDL_MouseMotionEvent {
    Uint32 type;
    Uint32 which;
    Uint32 windowID;
    float x, y;
    float xrel, yrel;
} SDL_MouseMotionEvent;

typedef struct SDL_MouseButtonEvent {
    Uint32 type;
    Uint32 which;
    Uint32 windowID;
    Uint8 button;
    bool down;
    Uint8 clicks;
    float x, y;
} SDL_MouseButtonEvent;

typedef struct SDL_MouseWheelEvent {
    Uint32 type;
    Uint32 which;
    Uint32 windowID;
    float x, y;
} SDL_MouseWheelEvent;

typedef struct SDL_TouchFingerEvent {
    Uint32 type;
    Uint64 touchID;
    Uint64 fingerID;
    Uint32 windowID;
    float x, y, dx, dy, pressure;
} SDL_TouchFingerEvent;

typedef struct SDL_GamepadButtonEvent {
    Uint32 type;
    Uint32 which;
    Uint8 button;
    bool down;
} SDL_GamepadButtonEvent;

typedef union SDL_Event {
    Uint32 type;
    SDL_KeyboardEvent key;
    SDL_MouseMotionEvent motion;
    SDL_MouseButtonEvent button;
    SDL_MouseWheelEvent wheel;
    SDL_TouchFingerEvent tfinger;
    SDL_GamepadButtonEvent gbutton;
    Uint8 padding[128];
} SDL_Event;

#define SDL_BUTTON_LEFT 1
#define SDL_TOUCH_MOUSEID ((Uint32)-1)
#define SDL_WINDOW_FULLSCREEN 0x1ull
static inline bool SDL_CursorVisible(void) { return false; }
static inline bool SDL_HideCursor(void) { return true; }
static inline bool SDL_ShowCursor(void) { return true; }
static inline SDL_WindowFlags SDL_GetWindowFlags(SDL_Window *w) { (void)w; return SDL_WINDOW_FULLSCREEN; }
static inline bool SDL_RenamePath(const char *oldpath, const char *newpath) { return rename(oldpath, newpath) == 0; }
static inline bool SDL_RemovePath(const char *path) { return remove(path) == 0; }

static inline bool SDL_PushEvent(SDL_Event *e) { (void)e; return false; }
static inline Uint32 SDL_GetWindowID(SDL_Window *w) { (void)w; return 1; }
static inline bool SDL_GetWindowSize(SDL_Window *w, int *pw, int *ph)
{
    (void)w;
    if (pw) *pw = 400;
    if (ph) *ph = 240;
    return true;
}
static inline bool SDL_GetWindowSizeInPixels(SDL_Window *w, int *pw, int *ph)
{
    return SDL_GetWindowSize(w, pw, ph);
}
static inline bool SDL_GL_MakeCurrent(SDL_Window *w, SDL_GLContext c) { (void)w; (void)c; return true; }
static inline bool SDL_GL_SwapWindow(SDL_Window *w) { (void)w; return true; }
static inline bool SDL_GL_SetSwapInterval(int i) { (void)i; return true; }
static inline bool SDL_GL_GetSwapInterval(int *i) { if (i) *i = 1; return true; }
static inline void *SDL_GL_GetProcAddress(const char *name) { (void)name; return NULL; }
static inline SDL_GLContext SDL_GL_GetCurrentContext(void) { return NULL; }

/* ---- Filesystem / IO / Platform info ---- */
typedef FILE SDL_IOStream;
static inline SDL_IOStream *SDL_IOFromFile(const char *path, const char *mode) { return fopen(path, mode); }
static inline size_t SDL_WriteIO(SDL_IOStream *s, const void *ptr, size_t size) { return s ? fwrite(ptr, 1, size, s) : 0; }
static inline bool SDL_FlushIO(SDL_IOStream *s) { return s ? (fflush(s) == 0) : false; }
static inline bool SDL_CloseIO(SDL_IOStream *s) { return s ? (fclose(s) == 0) : false; }
static inline void *SDL_LoadFile(const char *path, size_t *datasize)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) { fclose(f); return NULL; }
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    buf[n] = '\0';
    if (datasize) *datasize = n;
    return buf;
}
static inline char *SDL_strdup(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

typedef enum SDL_PathType { SDL_PATHTYPE_NONE, SDL_PATHTYPE_FILE, SDL_PATHTYPE_DIRECTORY, SDL_PATHTYPE_OTHER } SDL_PathType;
typedef struct SDL_PathInfo {
    SDL_PathType type;
    Uint64 size;
    Sint64 create_time;
    Sint64 modify_time;
    Sint64 access_time;
} SDL_PathInfo;

static inline bool SDL_GetPathInfo(const char *path, SDL_PathInfo *info)
{
    struct stat st;
    if (!path || stat(path, &st) != 0) return false;
    if (info) {
        memset(info, 0, sizeof *info);
        info->type = S_ISDIR(st.st_mode) ? SDL_PATHTYPE_DIRECTORY : SDL_PATHTYPE_FILE;
        info->size = (Uint64)st.st_size;
        info->modify_time = (Sint64)st.st_mtime * 1000000000ll;
    }
    return true;
}

typedef struct SDL_Environment SDL_Environment;
static inline SDL_Environment *SDL_GetEnvironment(void) { return NULL; }
static inline char **SDL_GetEnvironmentVariables(SDL_Environment *e) { (void)e; return NULL; }
static inline const char *SDL_GetPlatform(void) { return "Nintendo 3DS"; }
static inline int SDL_GetNumLogicalCPUCores(void) { return 4; }
static inline int SDL_GetSystemRAM(void) { return 256; }
static inline const char *SDL_GetCurrentVideoDriver(void) { return "3ds"; }
static inline const char *SDL_GetCurrentAudioDriver(void) { return "ndsp"; }

typedef Uint32 SDL_DisplayID;
typedef struct SDL_DisplayMode {
    SDL_DisplayID displayID;
    Uint32 format;
    int w, h;
    float pixel_density;
    float refresh_rate;
} SDL_DisplayMode;
static inline SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window *w) { (void)w; return 1; }
static inline const SDL_DisplayMode *SDL_GetCurrentDisplayMode(SDL_DisplayID id)
{
    static const SDL_DisplayMode m = { 1, 0, 400, 240, 1.0f, 60.0f };
    (void)id;
    return &m;
}
static inline const char *SDL_GetDisplayName(SDL_DisplayID id) { (void)id; return "3DS Top LCD"; }

#define SDL_MESSAGEBOX_ERROR 0x10u
#define SDL_MESSAGEBOX_WARNING 0x20u
#define SDL_MESSAGEBOX_INFORMATION 0x40u

static inline const char *SDL_GetError(void) { return "3ds-stub"; }
static inline bool SDL_ShowSimpleMessageBox(Uint32 flags, const char *title, const char *msg, SDL_Window *w)
{
    (void)flags; (void)title; (void)msg; (void)w;
    return false;
}
static inline const char *SDL_GetScancodeName(SDL_Scancode sc) { (void)sc; return ""; }
static inline SDL_Scancode SDL_GetScancodeFromName(const char *n) { (void)n; return SDL_SCANCODE_UNKNOWN; }
static inline bool SDL_SetClipboardText(const char *t) { (void)t; return false; }
static inline char *SDL_GetPrefPath(const char *org, const char *app)
{
    (void)org; (void)app;
    char *s = (char *)malloc(32);
    if (s) strcpy(s, "sdmc:/3ds/P4PyriteCTR/");
    return s;
}
static inline void SDL_free(void *p) { free(p); }
static inline char *SDL_GetBasePath(void)
{
    char *s = (char *)malloc(32);
    if (s) strcpy(s, "sdmc:/3ds/P4PyriteCTR/");
    return s;
}

#endif /* P4_3DS_SDL3_SDL_H */
