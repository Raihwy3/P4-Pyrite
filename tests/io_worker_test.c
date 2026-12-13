/* p4_os_pread (positioned reads that leave the stream alone) and the disc I/O thread (src/platform/files/io_worker.c): the bytes are the ones fseek+fread give,
 * a read past the end fails, jobs complete in order, and a job that is freed unwaited is waited for. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "io_worker.h"
#include "p4pc/os.h"

#define SIZE (1 << 20)

static uint32_t rng = 12345u;
static uint32_t next(void)
{
    rng = rng * 1664525u + 1013904223u;
    return rng >> 8;
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "io_worker_test.bin";
    uint8_t *ref = malloc(SIZE), *got = malloc(SIZE);
    FILE *fp;
    P4IoJob *jobs[24];
    long long off[24];
    size_t len[24];

    assert(ref != NULL && got != NULL);
    for (size_t i = 0; i < SIZE; i++) {
        ref[i] = (uint8_t)next();
    }
    fp = fopen(path, "wb");
    assert(fp != NULL && fwrite(ref, 1, SIZE, fp) == SIZE);
    fclose(fp);
    fp = fopen(path, "rb");
    assert(fp != NULL);

    assert(p4_os_pread(NULL, got, 4, 0) == -2);
    assert(p4_os_pread(fp, got, 0, 0) == 0);
    /* the stream's position and buffer are not used: read through stdio between positioned reads */
    assert(fseek(fp, 100, SEEK_SET) == 0 && fgetc(fp) == ref[100]);
    size_t seen = 101;
    for (int t = 0; t < 200; t++) {
        const long long o = (long long)(next() % SIZE);
        const size_t n = 1 + next() % 5000;

        if (o + (long long)n > SIZE) {
            assert(p4_os_pread(fp, got, n, o) == -1);
            continue;
        }
        assert(p4_os_pread(fp, got, n, o) == 0 && memcmp(got, ref + o, n) == 0);
        assert(fgetc(fp) == ref[seen++]);
    }
    assert(p4_os_pread(fp, got, SIZE, 0) == 0 && memcmp(got, ref, SIZE) == 0);
    assert(p4_os_pread(fp, got, 1, SIZE) == -1);

    assert(p4_io_available(fp));
    assert(!p4_io_available(NULL));
    for (int i = 0; i < 24; i++) {
        len[i] = 1 + next() % 60000;
        off[i] = (long long)(next() % (SIZE - 60000));
        jobs[i] = p4_io_submit(fp, off[i], len[i]);
        assert(jobs[i] != NULL);
    }
    for (int i = 0; i < 24; i++) {
        if (i == 7 || i == 8) {
            p4_io_free(jobs[i]); /* freed before it was waited for */
            continue;
        }
        memset(got, 0, len[i]);
        assert(p4_io_finish(jobs[i], got) == 0);
        assert(memcmp(got, ref + off[i], len[i]) == 0);
    }
    {
        P4IoJob *past = p4_io_submit(fp, SIZE - 10, 100);
        unsigned long long queued, ready, waitNs;

        memset(got, 0x5A, 100);
        assert(past != NULL && p4_io_finish(past, got) == -1 && got[0] == 0x5A); /* nothing copied on a failed read */
        p4_io_counters(&queued, &ready, &waitNs);
        assert(queued == 25);
        (void)ready; (void)waitNs;
    }
    fclose(fp);
    remove(path);
    free(ref);
    free(got);
    printf("io_worker_test: ok\n");
    return 0;
}
