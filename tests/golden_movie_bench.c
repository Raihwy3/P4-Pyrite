/* golden_movie_bench: Golden's USM movie decode as the movie player drives it, with numbers (a developer tool, not a test).
 *
 *   golden_movie_bench MOVIE.usm [--convert] [--seconds N] [--loops N] [--no-pace]
 *
 * The harness plays the movie like src/movie/mwply.c does without an audio clock: one update per 1001/30000 s, the frame due is floor(clock * fps),
 * a frame behind it is dropped, then the due one is delivered. --convert adds what the upload does with each delivered picture on the game thread
 * (p4_golden_movie_rgba, libswscale, to the 640x448 raster). It prints the decoder in use (hardware, or libavcodec and why), pictures delivered and
 * dropped, the time per p4_golden_movie_next and per conversion, updates that ran past their tick, and CPU: this process, and every core of the
 * machine (/proc/stat). P4PC_MOVIE_HWDECODE=off|auto selects the decoder; P4PC_CPU_MASK=<hex> pins the process to those cores (4xA55 of an S20+: 0f).
 * Run it with P4PC_CONFIG=none P4PC_MODE=golden. */
#define _GNU_SOURCE
#include "p4pc/golden_movie.h"
#include "p4pc/game_mode.h"
#include "mpeg2_dec.h"
#include <libswscale/swscale.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef __linux__
#include <sched.h>
#endif

static double now_ms(int clock) {
    struct timespec t;
    clock_gettime(clock == 0 ? CLOCK_MONOTONIC : CLOCK_PROCESS_CPUTIME_ID, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec * 1e-6;
}
static int file_read(void *context, uint64_t offset, void *out, size_t size) {
    FILE *f = context;
    if (offset > LONG_MAX || fseek(f, (long)offset, SEEK_SET)) return -1;
    return fread(out, 1, size, f) == size ? 0 : -1;
}
#ifdef __linux__
static void cpu_stat(double *busy, double *total) {
    FILE *f = fopen("/proc/stat", "r");
    unsigned long long v[8] = {0};
    char line[256];
    *busy = *total = 0;
    if (!f) return;
    if (fgets(line, sizeof line, f) &&
        sscanf(line, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]) >= 4) {
        for (int i = 0; i < 8; ++i) *total += (double)v[i];
        *busy = *total - (double)(v[3] + v[4]);
    }
    fclose(f);
}
#else
static void cpu_stat(double *busy, double *total) { *busy = *total = 0; }
#endif

typedef struct { double sum, max; long n; } Stat;
static void add(Stat *s, double v) { s->sum += v; if (v > s->max) s->max = v; ++s->n; }

int main(int argc, char **argv) {
    const char *path = NULL;
    int convert = 0, pace = 1, loops = 1;
    double seconds = 1e9;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--convert")) convert = 1;
        else if (!strcmp(argv[i], "--no-pace")) pace = 0;
        else if (!strcmp(argv[i], "--seconds") && i + 1 < argc) seconds = atof(argv[++i]);
        else if (!strcmp(argv[i], "--loops") && i + 1 < argc) loops = atoi(argv[++i]);
        else if (argv[i][0] != '-' && !path) path = argv[i];
        else { fprintf(stderr, "usage: golden_movie_bench MOVIE.usm [--convert] [--seconds N] [--loops N] [--no-pace]\n"); return 2; }
    }
    if (!path) return 2;
#ifdef __linux__
    if (getenv("P4PC_CPU_MASK") && getenv("P4PC_CPU_MASK")[0]) {
        cpu_set_t set;
        unsigned long mask = strtoul(getenv("P4PC_CPU_MASK"), NULL, 16);
        CPU_ZERO(&set);
        for (int c = 0; c < 64; ++c) if (mask >> c & 1) CPU_SET(c, &set);
        if (sched_setaffinity(0, sizeof set, &set)) perror("sched_setaffinity");
    }
#endif
    FILE *f = fopen(path, "rb");
    if (!f || fseek(f, 0, SEEK_END)) { fprintf(stderr, "cannot read %s\n", path); return 2; }
    long length = ftell(f);
    uint8_t *rgba = malloc(640 * 448 * 4);
    struct SwsContext *colour = NULL;
    Stat next_ms = {0}, conv_ms = {0};
    long delivered = 0, dropped = 0, late = 0, updates = 0, hw_frames = 0, sw_frames = 0, fell_back = 0;
    double busy0, total0, busy1, total1, wall0, cpu0, work_total = 0;
    char decoder[96] = "", note[160] = "";

    if (p4_game_mode() != P4_GAME_MODE_GOLDEN) fprintf(stderr, "warning: P4PC_MODE is not golden (the open will fail)\n");
    cpu_stat(&busy0, &total0);
    wall0 = now_ms(0); cpu0 = now_ms(1);
    for (int l = 0; l < loops; ++l) {
        P4GoldenMovie *m = NULL;
        double open0 = now_ms(0);
        if (p4_golden_movie_open(&m, file_read, f, (uint64_t)length, 0, 0)) { fprintf(stderr, "open failed\n"); return 1; }
        const P4UsmInfo *info = p4_golden_movie_info(m);
        double fps = (double)info->fps_n / info->fps_d, tick = 1001.0 / 30000.0 * 1e3, start = 0;
        long last = -1;
        printf("open %.1f ms: %ux%u (display %ux%u) %u frames %.3f fps\n", now_ms(0) - open0, info->width, info->height, info->display_width, info->display_height, info->frames, fps);
        P4Mpeg2Frame pending; int have_pending = 0;
        long pending_idx = -1, next_idx = 0;
        double t0 = now_ms(0), update_at = t0;
        for (;; ) {
            double t = now_ms(0);
            if (pace && t < update_at) {
                struct timespec ts;
                double d = update_at - t;
                ts.tv_sec = (time_t)(d / 1e3); ts.tv_nsec = (long)((d - ts.tv_sec * 1e3) * 1e6);
                nanosleep(&ts, NULL);
            }
            double u0 = now_ms(0);
            if (pace && u0 > update_at + tick) ++late;
            update_at += tick;
            ++updates;
            long want;
            if (last < 0) want = 0;
            else {
                long target = (long)((u0 - start) / 1e3 * fps);
                want = target > last ? target : -1;
            }
            if (!pace) want = last + 1;
            if (want >= 0) {
                int got = 0;
                for (;;) {
                    if (!have_pending) {
                        double a = now_ms(0);
                        int rc = p4_golden_movie_next(m, &pending);
                        double d = now_ms(0) - a;
                        if (rc < 0) { fprintf(stderr, "decode error at picture %ld\n", next_idx); return 1; }
                        if (rc == 0) { want = -2; break; }
                        add(&next_ms, d);
                        pending_idx = next_idx++;
                        have_pending = 1;
                    }
                    if (pending_idx < want) { have_pending = 0; ++dropped; continue; }
                    got = 1; break;
                }
                if (want == -2) break;
                if (got) {
                    if (last < 0) start = now_ms(0);
                    if (convert) {
                        double a = now_ms(0);
                        if (p4_golden_movie_rgba(&colour, &pending, rgba, 640, 448)) { fprintf(stderr, "convert failed\n"); return 1; }
                        add(&conv_ms, now_ms(0) - a);
                    }
                    last = pending_idx; ++delivered; have_pending = 0;
                }
            }
            work_total += now_ms(0) - u0;
            if (now_ms(0) - t0 > seconds * 1e3) break;
        }
        P4GoldenMovieHw hw;
        p4_golden_movie_hw_status(m, &hw);
        hw_frames += hw.hw_frames; sw_frames += hw.sw_frames; fell_back += hw.fell_back;
        snprintf(decoder, sizeof decoder, "%s", hw.decoder); snprintf(note, sizeof note, "%s", hw.note);
        p4_golden_movie_close(m);
    }
    double wall = now_ms(0) - wall0, cpu = now_ms(1) - cpu0;
    cpu_stat(&busy1, &total1);
    printf("decoder: %s%s%s\n", decoder[0] ? decoder : "libavcodec", note[0] ? " -- " : "", note);
    printf("RESULT delivered=%ld dropped=%ld late_updates=%ld updates=%ld hw_frames=%ld sw_frames=%ld fell_back=%ld\n", delivered, dropped, late, updates, hw_frames, sw_frames, fell_back);
    printf("RESULT next_ms avg=%.2f max=%.2f n=%ld  convert_ms avg=%.2f max=%.2f\n", next_ms.n ? next_ms.sum / next_ms.n : 0, next_ms.max, next_ms.n,
           conv_ms.n ? conv_ms.sum / conv_ms.n : 0, conv_ms.max);
    printf("RESULT game_thread_busy_pct=%.1f process_cpu_pct_of_one_core=%.1f system_cpu_pct_of_all_cores=%.1f wall_s=%.1f\n", 100.0 * work_total / wall, 100.0 * cpu / wall,
           total1 > total0 ? 100.0 * (busy1 - busy0) / (total1 - total0) : 0.0, wall / 1e3);
    sws_freeContext(colour); free(rgba); fclose(f);
    return 0;
}
