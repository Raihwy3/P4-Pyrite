/* Split ISO access for FAT32 SD cards. No game files are embedded in the build. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <sys/types.h>
#include <string.h>
#include <sys/stat.h>
#include "disc_3ds.h"

#define PART_BYTES (1024ull * 1024 * 1024)
#define MAX_PARTS 8
static char s_path[1200];
static struct stat s_identity;
static FILE *s_parts[MAX_PARTS];
static uint64_t s_sizes[MAX_PARTS], s_size;
static int s_count;
static FILE *s_mounted;
static uint64_t s_mounted_size;
static int s_mounted_split;

enum { READ_AHEAD_SIZE = 64 * 1024, READ_AHEAD_WINDOWS = 4 };
static struct {
    uint64_t offset, used;
    size_t bytes;
    unsigned char data[READ_AHEAD_SIZE];
} s_cache[READ_AHEAD_WINDOWS];
static uint64_t s_cache_clock;

void p4_3ds_disc_bind(FILE *stream)
{
    s_mounted = NULL;
    for (unsigned i = 0; i < READ_AHEAD_WINDOWS; ++i) {
        s_cache[i].bytes = 0;
        s_cache[i].used = 0;
    }
    s_cache_clock = 0;
    if (!stream) return;

    uint64_t size;
    const int split = p4_3ds_disc_size(stream, &size) == 0;
    if (!split) {
        struct stat st;
        if (fstat(fileno(stream), &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 0)
            return;
        size = (uint64_t)st.st_size;
    }
    s_mounted_split = split;
    s_mounted_size = size;
    s_mounted = stream;
}

void p4_3ds_disc_close(void)
{
    p4_3ds_disc_bind(NULL);
    /* The first stream belongs to the VFS; only the additional parts are ours. */
    for (int i = 1; i < s_count; ++i) if (s_parts[i]) fclose(s_parts[i]);
    memset(s_parts, 0, sizeof s_parts); memset(s_sizes, 0, sizeof s_sizes);
    s_path[0] = 0; memset(&s_identity, 0, sizeof s_identity);
    s_count = 0; s_size = 0;
}

/* A FILE address is not an identity: fclose lets stdio reuse it for the ELF
 * or settings file. The raw first-part size also distinguishes files on fsdev
 * implementations whose inode number is zero. */
static int is_first_part(FILE *stream)
{
    struct stat st;
    return s_count && stream && fstat(fileno(stream), &st) == 0 && S_ISREG(st.st_mode) &&
        st.st_dev == s_identity.st_dev && st.st_ino == s_identity.st_ino &&
        st.st_size == s_identity.st_size && st.st_mtime == s_identity.st_mtime;
}

FILE *p4_3ds_disc_open(const char *path)
{
    FILE *whole = fopen(path, "rb");
    if (whole) return whole;
    size_t len = strlen(path);
    if (len < 4 || strcmp(path + len - 4, ".iso") != 0) return NULL;
    char part[1200];
    if (s_count) {
        if (strcmp(path, s_path)) { errno = EBUSY; return NULL; }
        if (snprintf(part, sizeof part, "%s.0", path) >= (int)sizeof part) return NULL;
        FILE *fp = fopen(part, "rb");
        if (fp && !is_first_part(fp)) { fclose(fp); errno = EIO; return NULL; }
        return fp;
    }
    if (len >= sizeof s_path) { errno = ENAMETOOLONG; return NULL; }
    for (int i = 0; i <= MAX_PARTS; ++i) {
        if (snprintf(part, sizeof part, "%s.%d", path, i) >= (int)sizeof part) goto fail;
        struct stat st;
        if (stat(part, &st) != 0) {
            if (errno != ENOENT || i == 0) goto fail;
            break;
        }
        if (i == MAX_PARTS || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
            (uint64_t)st.st_size > PART_BYTES || (i && s_sizes[i-1] != PART_BYTES)) {
            errno = EINVAL; goto fail;
        }
        FILE *fp = fopen(part, "rb");
        if (!fp) goto fail;
        s_parts[i] = fp; s_sizes[i] = (uint64_t)st.st_size;
        s_size += s_sizes[i]; s_count++;
    }
    FILE *first = s_parts[0];
    if (!first || fstat(fileno(first), &s_identity) != 0) goto fail;
    strcpy(s_path, path);
    /* The caller owns every first-part stream, including short-lived probes.
     * Only the other part handles are retained until shutdown. */
    s_parts[0] = NULL;
    return first;
fail:
    if (s_count && s_parts[0]) fclose(s_parts[0]);
    p4_3ds_disc_close();
    return NULL;
}

int p4_3ds_disc_size(FILE *stream, uint64_t *size)
{
    if (stream && stream == s_mounted && s_mounted_split) {
        *size = s_mounted_size;
        return 0;
    }
    if (!is_first_part(stream)) return -1;
    *size = s_size; return 0;
}

static int read_parts(FILE *stream, void *dst, size_t count, uint64_t pos, int split)
{
    unsigned char *out = dst;
    while (count) {
        unsigned part = split ? (unsigned)(pos / PART_BYTES) : 0;
        uint64_t within = split ? pos % PART_BYTES : pos;
        size_t n = count;
        if (split && n > s_sizes[part] - within) n = (size_t)(s_sizes[part] - within);
        FILE *fp = part ? s_parts[part] : stream;
        clearerr(fp);
        while (fseeko(fp, (off_t)within, SEEK_SET) != 0) {
            if (errno != EINTR) return -1;
            clearerr(fp);
        }
        size_t got = 0;
        while (got < n) {
            errno = 0;
            got += fread(out + got, 1, n - got, fp);
            if (got == n) break;
            if (!ferror(fp) || errno != EINTR) {
                if (!errno) errno = EIO;
                return -1;
            }
            clearerr(fp);
        }
        out += n; pos += n; count -= n;
    }
    return 0;
}

int p4_3ds_disc_read(FILE *stream, void *dst, size_t count, long long offset)
{
    const int mounted = stream && stream == s_mounted;
    if (!mounted && !is_first_part(stream)) return -2;
    const uint64_t size = mounted ? s_mounted_size : s_size;
    const int split = mounted ? s_mounted_split : 1;
    if (offset < 0 || (uint64_t)offset > size || count > size - (uint64_t)offset) {
        errno = EIO;
        return -1;
    }
    if (!count) return 0;

    const uint64_t pos = (uint64_t)offset;
    /* iso_read_at serializes the cache and these shared streams. Limit
     * speculative reads to small requests and preserve the direct bulk path. */
    if (mounted && count <= READ_AHEAD_SIZE / 4) {
        unsigned oldest = 0;
        int sequential = 0;
        for (unsigned i = 0; i < READ_AHEAD_WINDOWS; ++i) {
            if (s_cache[i].bytes && pos >= s_cache[i].offset &&
                pos - s_cache[i].offset < s_cache[i].bytes &&
                count <= s_cache[i].bytes - (size_t)(pos - s_cache[i].offset)) {
                memcpy(dst, s_cache[i].data + (size_t)(pos - s_cache[i].offset), count);
                s_cache[i].used = ++s_cache_clock;
                return 0;
            }
            if (s_cache[i].bytes && pos == s_cache[i].offset + s_cache[i].bytes)
                sequential = 1;
            if (s_cache[i].used < s_cache[oldest].used) oldest = i;
        }
        size_t window = sequential ? READ_AHEAD_SIZE : count;
        if (window > size - pos) window = (size_t)(size - pos);
        s_cache[oldest].bytes = 0;
        s_cache[oldest].used = 0;
        if (read_parts(stream, s_cache[oldest].data, window, pos, split) == 0) {
            memcpy(dst, s_cache[oldest].data, count);
            s_cache[oldest].offset = pos;
            s_cache[oldest].bytes = window;
            s_cache[oldest].used = ++s_cache_clock;
            return 0;
        }
        if (window == count) return -1;
    }
    return read_parts(stream, dst, count, pos, split);
}
