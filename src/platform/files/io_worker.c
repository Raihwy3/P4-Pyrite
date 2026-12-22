/* See io_worker.h. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* As in src/render/p4gl_rt.c: with NULL SDL creates the thread itself on Windows (the CRT guard reads _beginthreadex as a callback of the wrong shape). */
#define SDL_BeginThreadFunction NULL
#define SDL_EndThreadFunction NULL
#include <SDL3/SDL.h>

#include "io_worker.h"
#include "p4pc/os.h"
#ifdef __3DS__
#include "vfs.h"
#include "iso9660.h"
#endif

struct P4IoJob {
    FILE *fp;
    long long offset;
    size_t n;
    uint8_t *data;
    int result;
    int done; /* guarded by the mutex */
#ifdef __3DS__
    int from_vfs, fd, budgeted, discarded, playback;
    size_t transferred;
#endif
    struct P4IoJob *next;
};

static SDL_Mutex *sMutex;
static SDL_Condition *sCond;
static P4IoJob *sHead, *sTail;
static int sState; /* 0: not started, 1: running, -1: cannot start */
static int sEnabled = -1;
static unsigned long long sQueued, sReady, sWaitNs;
static void queue_job(P4IoJob *job, int priority);
#ifdef __3DS__
static Thread sNativeThread;
static size_t sVfsBytes;
static int sStop;
static void release_job(P4IoJob *job);
#endif

static __attribute__((noinline)) int SDLCALL io_main(void *unused)
{
    (void)unused;
    SDL_LockMutex(sMutex);
    for (;;) {
#ifdef __3DS__
        if (sStop) {
            SDL_UnlockMutex(sMutex);
            return 0;
        }
#endif
        P4IoJob *job = sHead;

        if (job == NULL) {
            SDL_WaitCondition(sCond, sMutex);
            continue;
        }
        sHead = job->next;
        if (sHead == NULL) {
            sTail = NULL;
        }
#ifdef __3DS__
        if (job->discarded) {
            release_job(job);
            continue;
        }
#endif
        SDL_UnlockMutex(sMutex);
#ifdef __3DS__
        /* Bound how long one bulk load holds the mounted disc lock and let
         * queued voice and music reads run before the remainder. */
        size_t bytes = job->n - job->transferred;
        if (!job->playback && bytes > 64u * 1024u) bytes = 64u * 1024u;
        const long long offset = job->offset + (long long)job->transferred;
        uint8_t *destination = job->data + job->transferred;
        if (job->from_vfs) {
            job->result = vfs_seek(job->fd, offset, SEEK_SET) == offset &&
                          vfs_read(job->fd, destination, (int)bytes) == (int)bytes ? 0 : -1;
        } else {
            job->result = iso_read_at(job->fp, offset, destination, bytes);
        }
#else
        job->result = p4_os_pread(job->fp, job->data, job->n, job->offset) == 0 ? 0 : -1;
#endif
        SDL_LockMutex(sMutex);
#ifdef __3DS__
        if (job->discarded) {
            release_job(job);
            continue;
        }
        if (!job->result) {
            job->transferred += bytes;
            if (job->transferred < job->n) {
                /* Resume ahead of later bulk requests, after playback. */
                queue_job(job, 1);
                continue;
            }
        }
#endif
        job->done = 1;
        SDL_BroadcastCondition(sCond);
    }
    return 0;
}

#ifdef __3DS__
static void native_io_main(void *unused)
{
    io_main(unused);
}

static void stop_native_io(void)
{
    SDL_LockMutex(sMutex);
    sStop = 1;
    SDL_SignalCondition(sCond);
    SDL_UnlockMutex(sMutex);
    threadJoin(sNativeThread, U64_MAX);
    threadFree(sNativeThread);
    while (sHead) {
        P4IoJob *job = sHead;
        sHead = job->next;
        free(job->data);
        free(job);
    }
}
#endif

static __attribute__((noinline)) int start(void)
{
    if (sState != 0) {
        return sState > 0;
    }
    sMutex = SDL_CreateMutex();
    sCond = SDL_CreateCondition();
    if (!sMutex || !sCond) {
        sState = -1;
        return 0;
    }
#ifdef __3DS__
    s32 priority = 0x30;
    svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
    Thread thread = threadCreate(native_io_main, NULL, 64 * 1024, priority, 2, false);
    if (!thread) thread = threadCreate(native_io_main, NULL, 64 * 1024, priority, -2, false);
    if (thread) {
        sNativeThread = thread;
        atexit(stop_native_io);
    }
#else
    SDL_Thread *thread = SDL_CreateThread(io_main, "p4 disc io", NULL);
    if (thread) SDL_DetachThread(thread);
#endif
    if (!thread) {
        sState = -1;
        return 0;
    }
    sState = 1;
    return 1;
}

static int io_enabled(void)
{
    if (sEnabled < 0) {
        const char *e = SDL_getenv("P4PC_IO_WORKER");

        sEnabled = !(e != NULL && e[0] == '0');
    }
    return sEnabled;
}

__attribute__((noinline)) int p4_io_available(FILE *fp)
{
    return io_enabled() && fp != NULL && p4_os_pread(fp, NULL, 0, 0) == 0;
}

static P4IoJob *allocate_job(long long offset, size_t n)
{
    P4IoJob *job;

    if (n == 0 || !start()) {
        return NULL;
    }
    job = calloc(1, sizeof *job);
    if (job == NULL) {
        return NULL;
    }
    job->data = malloc(n);
    if (job->data == NULL) {
        free(job);
        return NULL;
    }
    job->offset = offset;
    job->n = n;
    return job;
}

/* The caller holds sMutex. */
static void queue_job(P4IoJob *job, int priority)
{
    job->next = NULL;
    if (priority && sHead != NULL) {
        P4IoJob **next = &sHead;
#ifdef __3DS__
        /* Insert after queued playback without interrupting its FIFO order. */
        while (*next && (*next)->playback)
            next = &(*next)->next;
#endif
        job->next = *next;
        *next = job;
        if (!job->next) sTail = job;
    } else {
        if (sTail) sTail->next = job;
        else sHead = job;
        sTail = job;
    }
}

static P4IoJob *enqueue_job(P4IoJob *job, int priority)
{
    SDL_LockMutex(sMutex);
#ifdef __3DS__
    job->playback = priority;
#endif
    queue_job(job, priority);
    sQueued++;
    SDL_SignalCondition(sCond);
    SDL_UnlockMutex(sMutex);
    return job;
}

__attribute__((noinline)) P4IoJob *p4_io_submit(FILE *fp, long long offset, size_t n)
{
    P4IoJob *job = allocate_job(offset, n);
    if (!job) return NULL;
    job->fp = fp;
    return enqueue_job(job, 0);
}

#ifdef __3DS__
static P4IoJob *allocate_budgeted_job(long long offset, size_t n)
{
    /* A large request keeps its original path rather than reserving a second
     * large buffer alongside the guest destination. */
    if (!io_enabled() || n > 4u * 1024u * 1024u || !start()) return NULL;
    SDL_LockMutex(sMutex);
    if (sVfsBytes + n > 8u * 1024u * 1024u) {
        SDL_UnlockMutex(sMutex);
        return NULL;
    }
    sVfsBytes += n;
    SDL_UnlockMutex(sMutex);
    P4IoJob *job = allocate_job(offset, n);
    if (!job) {
        SDL_LockMutex(sMutex);
        sVfsBytes -= n;
        SDL_UnlockMutex(sMutex);
        return NULL;
    }
    job->budgeted = 1;
    return job;
}

P4IoJob *p4_io_submit_vfs(int fd, long long offset, size_t n, int playback)
{
    P4IoJob *job = allocate_budgeted_job(offset, n);
    if (!job) return NULL;
    job->from_vfs = 1;
    job->fd = fd;
    return enqueue_job(job, playback);
}

P4IoJob *p4_io_submit_stream(FILE *fp, long long offset, size_t n)
{
    P4IoJob *job = allocate_budgeted_job(offset, n);
    if (!job) return NULL;
    job->fp = fp;
    return enqueue_job(job, 1);
}

static void discard_stream_job(P4IoJob *job)
{
    SDL_LockMutex(sMutex);
    if (job->done) release_job(job);
    else job->discarded = 1;
    SDL_UnlockMutex(sMutex);
}

static int cancel_queued_job(P4IoJob *job)
{
    SDL_LockMutex(sMutex);
    P4IoJob *previous = NULL;
    P4IoJob *next = sHead;
    while (next && next != job) {
        previous = next;
        next = next->next;
    }
    const int queued = next != NULL;
    if (queued) {
        if (previous) previous->next = job->next;
        else sHead = job->next;
        if (sTail == job) sTail = previous;
        release_job(job);
    }
    SDL_UnlockMutex(sMutex);
    return queued;
}

int p4_io_try_finish(P4IoJob *job, void *dst)
{
    SDL_LockMutex(sMutex);
    const int done = job->done;
    SDL_UnlockMutex(sMutex);
    return done ? p4_io_finish(job, dst) : 1;
}
#endif

static __attribute__((noinline)) int wait_job(P4IoJob *job, int count)
{
    SDL_LockMutex(sMutex);
    if (job->done) {
        sReady += count;
    } else {
        const Uint64 t0 = SDL_GetTicksNS();

        while (!job->done) {
            SDL_WaitCondition(sCond, sMutex);
        }
        sWaitNs += count ? SDL_GetTicksNS() - t0 : 0;
    }
    SDL_UnlockMutex(sMutex);
    return job->result;
}

static void release_job(P4IoJob *job)
{
#ifdef __3DS__
    if (job->budgeted) sVfsBytes -= job->n;
#endif
    free(job->data);
    free(job);
}

static void free_job(P4IoJob *job)
{
#ifdef __3DS__
    SDL_LockMutex(sMutex);
#endif
    release_job(job);
#ifdef __3DS__
    SDL_UnlockMutex(sMutex);
#endif
}

__attribute__((noinline)) int p4_io_finish(P4IoJob *job, void *dst)
{
    const int result = wait_job(job, 1);

    if (result == 0) {
        memcpy(dst, job->data, job->n);
    }
    free_job(job);
    return result;
}

__attribute__((noinline)) void p4_io_free(P4IoJob *job)
{
    if (job == NULL) {
        return;
    }
#ifdef __3DS__
    if (job->budgeted && !job->from_vfs) {
        discard_stream_job(job);
        return;
    }
    if (job->from_vfs && cancel_queued_job(job)) return;
#endif
    (void)wait_job(job, 0);
    free_job(job);
}

__attribute__((noinline)) void p4_io_counters(unsigned long long *queued, unsigned long long *ready, unsigned long long *waitNs)
{
    *queued = sQueued;
    *ready = sReady;
    *waitNs = sWaitNs;
}
