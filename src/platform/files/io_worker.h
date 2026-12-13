/* A thread that reads a disc extent into host memory while the game thread goes on (sceCdRead's disc reads: a read of a content:// disc image on Android
 * is a FUSE round trip, tens of milliseconds on a cold one, and the game thread used to wait for it inside the call).
 *
 * The thread only reads the file into a staging buffer of its own. The bytes reach guest memory when the game thread asks (p4_io_wait, at the read's frame
 * boundary completion), so guest memory never changes asynchronously and the guest-visible timing is the one the synchronous read had. */
#ifndef P4PC_PLATFORM_FILES_IO_WORKER_H
#define P4PC_PLATFORM_FILES_IO_WORKER_H

#include <stdio.h>

typedef struct P4IoJob P4IoJob;

/* 1 when reads of this stream can run on the thread (a stream with a file descriptor that takes positioned reads) and P4PC_IO_WORKER is not 0. */
int p4_io_available(FILE *fp);
/* Queues the read of `n` bytes at `offset`. NULL when it cannot be queued (no memory, no thread): the caller reads synchronously. */
P4IoJob *p4_io_submit(FILE *fp, long long offset, size_t n);
/* Waits until the job has run, copies its `n` bytes to `dst` and frees it. 0, or -1 when the read failed (nothing copied; the job is freed either way). */
int p4_io_finish(P4IoJob *job, void *dst);
#ifdef __3DS__
/* The caller keeps this VFS descriptor open and exclusive until completion or cancellation. */
P4IoJob *p4_io_submit_vfs(int fd, long long offset, size_t n, int playback);
/* An immutable mounted-disc extent outlives the job, including after cancellation. */
P4IoJob *p4_io_submit_stream(FILE *fp, long long offset, size_t n);
/* 1 while pending, 0 on success, -1 on error. Consumes the job when complete. */
int p4_io_try_finish(P4IoJob *job, void *dst);
#endif
/* Cancels without copying. Jobs borrowing a caller-owned descriptor wait before releasing it. */
void p4_io_free(P4IoJob *job);
/* Jobs queued, finished before they were waited for, and nanoseconds the game thread waited, since the start (diagnostics). */
void p4_io_counters(unsigned long long *queued, unsigned long long *ready, unsigned long long *waitNs);

#endif
