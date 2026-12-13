/* See p4update.h and docs/platform/diagnostics.md. */
#include "p4update.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <SDL3/SDL.h>

#include "../config/p4cfg.h"
#include "p4pc/hostpath.h"
#include "p4pc/os.h"

/* ---- versions ---- */

int p4update_parse_version(const char *text, int v[3])
{
    const char *p = text;
    int n = 0;

    if (text == NULL) {
        return -1;
    }
    if (*p == 'v' || *p == 'V') {
        p++;
    }
    v[0] = v[1] = v[2] = 0;
    while (n < 3) {
        long value = 0;
        int digits = 0;

        while (isdigit((unsigned char)*p) && digits < 7) {
            value = value * 10 + (*p++ - '0');
            digits++;
        }
        if (digits == 0 || digits >= 7) {
            return -1;
        }
        v[n++] = (int)value;
        if (*p == '.' && n < 3) {
            p++;
            continue;
        }
        break;
    }
    if (n < 2 || (*p != '\0' && *p != '-' && *p != '+' && !(n == 3 && *p == '.') && !isspace((unsigned char)*p))) {
        return -1;
    }
    if (*p == '.') {
        return -1; /* four numbers: not a release of ours */
    }
    return 0;
}

int p4update_compare(const int a[3], const int b[3])
{
    for (int i = 0; i < 3; i++) {
        if (a[i] != b[i]) {
            return a[i] < b[i] ? -1 : 1;
        }
    }
    return 0;
}

/* ---- the release JSON ---- */

static const char *skip_space(const char *p, const char *end)
{
    while (p < end && isspace((unsigned char)*p)) {
        p++;
    }
    return p;
}

/* A JSON string starting at the quote at *pp: its text (escapes other than \" and \\ are kept as they are) into out; *pp moves past the closing quote. 0, or -1 when cut off. */
static int read_string(const char **pp, const char *end, char *out, size_t cap)
{
    const char *p = *pp + 1;
    size_t o = 0;

    while (p < end && *p != '"') {
        char c = *p++;

        if (c == '\\' && p < end) {
            c = *p++;
            if (c != '"' && c != '\\' && o + 1 < cap) {
                out[o++] = '\\';
            }
        }
        if (o + 1 < cap) {
            out[o++] = c;
        } else if (out != NULL && cap > 0) {
            o = cap - 1; /* too long: keep scanning, the text is not a tag */
            out[0] = '\0';
        }
    }
    if (p >= end) {
        return -1;
    }
    if (cap > 0) {
        out[o < cap ? o : cap - 1] = '\0';
    }
    *pp = p + 1;
    return 0;
}

int p4update_parse_release(const char *json, size_t len, char *tag, size_t tag_cap)
{
    const char *p = json, *end = json + len;
    int depth = 0, have_tag = 0, draft = 0, pre = 0;
    char text[96], found[96];

    if (json == NULL || tag == NULL || tag_cap == 0) {
        return -1;
    }
    tag[0] = '\0';
    found[0] = '\0';
    p = skip_space(p, end);
    if (p >= end || *p != '{') {
        return -1;
    }
    while (p < end) {
        const char c = *p;

        if (c == '{' || c == '[') {
            depth++;
            p++;
        } else if (c == '}' || c == ']') {
            depth--;
            p++;
        } else if (c == '"') {
            const char *q = p;
            int key_at_top = depth == 1;

            if (read_string(&q, end, text, sizeof text) != 0) {
                break;
            }
            q = skip_space(q, end);
            if (key_at_top && q < end && *q == ':') {
                q = skip_space(q + 1, end);
                if (strcmp(text, "tag_name") == 0 && q < end && *q == '"') {
                    if (read_string(&q, end, found, sizeof found) == 0) {
                        have_tag = 1;
                    }
                } else if ((strcmp(text, "draft") == 0 || strcmp(text, "prerelease") == 0) && end - q >= 4) {
                    const int on = strncmp(q, "true", 4) == 0;

                    if (strcmp(text, "draft") == 0) {
                        draft = on;
                    } else {
                        pre = on;
                    }
                }
            }
            p = q > p ? q : p + 1;
        } else {
            p++;
        }
    }
    if (have_tag) {
        int v[3];
        size_t n = strlen(found);

        if (n == 0 || n >= tag_cap || n >= 32 || p4update_parse_version(found, v) != 0) {
            return -1;
        }
        for (size_t i = 0; i < n; i++) {
            if (!isalnum((unsigned char)found[i]) && found[i] != '.' && found[i] != '-' && found[i] != '+' && found[i] != '_') {
                return -1; /* the tag ends up in an address and in the UI: only a plain version is accepted */
            }
        }
        memcpy(tag, found, n + 1);
    }
    if (!have_tag || tag[0] == '\0') {
        return -1;
    }
    return draft || pre ? 1 : 0;
}

/* ---- the cache ---- */

int p4update_due(int64_t checked, int answered, int64_t now)
{
    if (checked <= 0 || checked > now) {
        return 1;
    }
    return now - checked >= (answered ? P4UPDATE_INTERVAL : P4UPDATE_RETRY);
}

static int cache_path(const char *dir, const char *suffix, char *out, size_t cap)
{
    int n = snprintf(out, cap, "%s/%s%s", dir, P4UPDATE_CACHE, suffix);

    return n > 0 && (size_t)n < cap ? 0 : -1;
}

int p4update_cache_read(const char *dir, P4UpdateCache *cache)
{
    char path[1200], line[128];
    FILE *f;

    memset(cache, 0, sizeof *cache);
    if (dir == NULL || cache_path(dir, "", path, sizeof path) != 0 || (f = p4_host_fopen(path, "rb")) == NULL) {
        return -1;
    }
    while (fgets(line, sizeof line, f) != NULL) {
        size_t n = strlen(line);
        int v[3];

        while (n > 0 && isspace((unsigned char)line[n - 1])) {
            line[--n] = '\0';
        }
        if (strncmp(line, "checked=", 8) == 0) {
            cache->checked = (int64_t)strtoll(line + 8, NULL, 10);
        } else if (strncmp(line, "ok=", 3) == 0) {
            cache->answered = line[3] == '1';
        } else if (strncmp(line, "latest=", 7) == 0 && n - 7 < sizeof cache->latest && p4update_parse_version(line + 7, v) == 0) {
            memcpy(cache->latest, line + 7, n - 7 + 1);
        }
    }
    fclose(f);
    return 0;
}

int p4update_cache_write(const char *dir, const P4UpdateCache *cache)
{
    char path[1200], part[1210];
    FILE *f;
    int ok;

    if (dir == NULL || cache_path(dir, "", path, sizeof path) != 0 || cache_path(dir, ".tmp", part, sizeof part) != 0 || (f = p4_host_fopen(part, "wb")) == NULL) {
        return -1;
    }
    ok = fprintf(f, "checked=%lld\nok=%d\nlatest=%s\n", (long long)cache->checked, cache->answered ? 1 : 0, cache->latest) > 0;
    ok = fclose(f) == 0 && ok;
    if (!ok || p4_os_replace_file(part, path) != 0) {
        p4_host_remove(part);
        return -1;
    }
    return 0;
}

/* ---- the running check ---- */

static struct {
    SDL_Mutex *lock;
    char dir[1100];
    char version[32];
    int version_ok, ver[3];
    P4UpdateCache cache;
    int checking, failed;
    SDL_AtomicInt cancel;
    P4UpdateFetch fetch;
    int64_t (*clock)(void);
    int exit_hooked;
} U;

void p4update_set_fetch(P4UpdateFetch fetch)
{
    U.fetch = fetch;
}

void p4update_set_clock(int64_t (*now)(void))
{
    U.clock = now;
}

static int64_t now_seconds(void)
{
    return U.clock != NULL ? U.clock() : (int64_t)time(NULL);
}

int p4update_cancelled(void)
{
    return SDL_GetAtomicInt(&U.cancel) != 0;
}

int p4update_enabled(void)
{
    return p4cfg_int("updates.check", 1) != 0;
}

int p4update_set_enabled(int on)
{
    return p4cfg_set_str("updates.check", on ? "1" : "0");
}

static void lock(void)
{
    if (U.lock == NULL) {
        U.lock = SDL_CreateMutex();
    }
    if (U.lock != NULL) {
        SDL_LockMutex(U.lock);
    }
}

static void unlock(void)
{
    if (U.lock != NULL) {
        SDL_UnlockMutex(U.lock);
    }
}

static int worker(void *unused)
{
    char *body = malloc(P4UPDATE_BODY_CAP);
    size_t len = 0;
    int rc = -1;
    char tag[32];
    P4UpdateCache next;
    int release = -1;

    (void)unused;
    if (body != NULL) {
        P4UpdateFetch fetch = U.fetch != NULL ? U.fetch : p4update_net_fetch;

        body[0] = '\0';
        rc = fetch(P4UPDATE_API_URL, body, P4UPDATE_BODY_CAP, &len);
        if (rc == 0) {
            release = p4update_parse_release(body, len < P4UPDATE_BODY_CAP ? len : P4UPDATE_BODY_CAP - 1, tag, sizeof tag);
        }
    }
    free(body);
    lock();
    if (p4update_cancelled() || rc == -2) {
        U.checking = 0; /* the player left: no verdict, the cache is untouched and the next start asks again */
        unlock();
        return 0;
    }
    next = U.cache;
    next.checked = now_seconds();
    if (rc == 0 && release >= 0) {
        next.answered = 1;
        if (release == 0) {
            snprintf(next.latest, sizeof next.latest, "%s", tag);
        }
        U.failed = 0;
    } else {
        next.answered = 0;
        U.failed = 1;
    }
    U.cache = next;
    (void)p4update_cache_write(U.dir, &next);
    U.checking = 0;
    unlock();
    return 0;
}

static int start_locked(void)
{
    SDL_Thread *thread;

    if (U.checking || !U.version_ok || U.dir[0] == '\0') {
        return -1;
    }
    SDL_SetAtomicInt(&U.cancel, 0);
    U.checking = 1;
    thread = SDL_CreateThread(worker, "p4update", NULL);
    if (thread == NULL) {
        U.checking = 0;
        U.failed = 1;
        return -1;
    }
    SDL_DetachThread(thread);
    return 0;
}

void p4update_get(P4UpdateInfo *info)
{
    int v[3];

    memset(info, 0, sizeof *info);
    info->enabled = p4update_enabled();
    lock();
    info->checking = U.checking;
    info->failed = U.failed;
    info->checked = U.cache.checked;
    if (info->enabled && U.version_ok && U.cache.latest[0] != '\0' && p4update_parse_version(U.cache.latest, v) == 0) {
        info->state = p4update_compare(v, U.ver) > 0 ? P4UPDATE_AVAILABLE : P4UPDATE_CURRENT;
        snprintf(info->latest, sizeof info->latest, "%s", U.cache.latest);
        snprintf(info->url, sizeof info->url, "%s%s", P4UPDATE_PAGE_URL, U.cache.latest);
    }
    unlock();
}

int p4update_check_now(void)
{
    int rc;

    lock();
    rc = start_locked();
    unlock();
    return rc;
}

int p4update_wait(unsigned ms)
{
    for (unsigned waited = 0;; waited += 5) {
        int busy;

        lock();
        busy = U.checking;
        unlock();
        if (!busy) {
            return 1;
        }
        if (waited >= ms) {
            return 0;
        }
        SDL_Delay(5);
    }
}

void p4update_cancel(void)
{
    SDL_SetAtomicInt(&U.cancel, 1);
    (void)p4update_wait(300);
}

static void at_exit(void)
{
    p4update_cancel();
}

void p4update_init(const char *dir, const char *version)
{
    P4UpdateCache cache;
    int due;

    lock();
    snprintf(U.dir, sizeof U.dir, "%s", dir != NULL ? dir : "");
    snprintf(U.version, sizeof U.version, "%s", version != NULL ? version : "");
    U.version_ok = version != NULL && p4update_parse_version(version, U.ver) == 0;
    (void)p4update_cache_read(U.dir, &cache);
    U.cache = cache;
    U.failed = 0;
    due = p4update_enabled() && U.version_ok && U.dir[0] != '\0' && p4update_due(cache.checked, cache.answered, now_seconds());
    if (due) {
        (void)start_locked();
    }
    if (!U.exit_hooked && U.version_ok) {
        U.exit_hooked = 1;
        atexit(at_exit);
    }
    unlock();
}
