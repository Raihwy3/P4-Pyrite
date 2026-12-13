/* The update check (docs/platform/diagnostics.md, "Privacy"): is a newer release of Izanagi on GitHub?
 *
 * One HTTPS GET of https://api.github.com/repos/Raikaru/Izanagi/releases/latest, at most once a day (a failed attempt, such as being offline, is tried again
 * after three hours), on a background thread the game never waits for, cancelled when the game exits. The request carries no identifier of the player, the
 * machine or the settings (a fixed User-Agent, the GitHub API's accept header); the answer's tag is compared with this build's release version
 * (p4_build_version) and the result is cached in p4pc.update beside the settings, so a run that does not ask still knows. No telemetry. Off with
 * `[updates] check = 0` (the in-game Config row, P4PC_UPDATE_CHECK=0). Offline, or with no curl (Linux, macOS), it is silent: no message, no dialog.
 * The Config page "SUPPORT" (src/platform/config/support_page.c) shows "vX.Y.Z is available" with the release address. Android does the same in the
 * launcher (UpdateCheck.java), because the app has no desktop shell; there is no store to update it.
 *
 * Only a player run starts it (src/platform/config/support_page.c decides); tests and gates never connect. */
#ifndef P4PC_DIAG_P4UPDATE_H
#define P4PC_DIAG_P4UPDATE_H

#include <stddef.h>
#include <stdint.h>

#define P4UPDATE_API_URL "https://api.github.com/repos/Raikaru/Izanagi/releases/latest"
#define P4UPDATE_PAGE_URL "https://github.com/Raikaru/Izanagi/releases/tag/"
#define P4UPDATE_CACHE "p4pc.update"
#define P4UPDATE_INTERVAL 86400 /* seconds between two answered checks */
#define P4UPDATE_RETRY 10800    /* seconds before a failed attempt is made again */
#define P4UPDATE_BODY_CAP (256 * 1024)

enum { P4UPDATE_UNKNOWN = 0, P4UPDATE_CURRENT = 1, P4UPDATE_AVAILABLE = 2 };

typedef struct P4UpdateInfo {
    int enabled;     /* the setting: [updates] check */
    int state;       /* P4UPDATE_*: from the cached answer and this build's version; UNKNOWN when the check is off or there is no answer yet */
    int checking;    /* a request is running now */
    int failed;      /* the last attempt got no answer (offline, no curl, GitHub down) */
    char latest[32]; /* "v0.1.6" when state is AVAILABLE or CURRENT */
    char url[200];   /* the release page for `latest` */
    int64_t checked; /* seconds since the epoch of the last attempt, 0 for never */
} P4UpdateInfo;

/* ---- the pure parts (the test drives them) ---- */

/* "v0.1.6", "0.1.6", "v0.1.6-rc1", "v0.2": the numbers into v[3] (a missing patch is 0). 0, or -1 when it is not a version. */
int p4update_parse_version(const char *text, int v[3]);
/* <0, 0, >0 as a is older than, equal to, newer than b. */
int p4update_compare(const int a[3], const int b[3]);
/* A GitHub release object (the whole JSON text, which may be cut off after the tag): its tag_name into `tag`. Only top-level keys count (the author's
 * address is not the release's). 0 for a release a player may be offered, 1 for a draft or prerelease, -1 when there is no usable tag. */
int p4update_parse_release(const char *json, size_t len, char *tag, size_t tag_cap);
/* 1 when a new request is due: never asked, or the last attempt (answered: a day, failed: three hours) is old enough; a stamp in the future is due. */
int p4update_due(int64_t checked, int answered, int64_t now);

typedef struct P4UpdateCache {
    int64_t checked;
    int answered;
    char latest[32];
} P4UpdateCache;
int p4update_cache_read(const char *dir, P4UpdateCache *cache);
int p4update_cache_write(const char *dir, const P4UpdateCache *cache);

/* ---- the check ---- */

/* The transport: GET `url` into body (at most cap-1 bytes) and set *len; 0 for an HTTP 200 answer, -1 for any failure, -2 when p4update_cancelled() turned true.
 * The default is WinHTTP on Windows and the system's curl elsewhere (src/platform/diag/p4update_net.c). */
typedef int (*P4UpdateFetch)(const char *url, char *body, size_t cap, size_t *len);
int p4update_net_fetch(const char *url, char *body, size_t cap, size_t *len);
/* Test seams: another transport (NULL restores the default), and the clock (NULL restores time()). */
void p4update_set_fetch(P4UpdateFetch fetch);
void p4update_set_clock(int64_t (*now)(void));

/* True once p4update_cancel was called for the running request; a transport polls it. */
int p4update_cancelled(void);

/* Records the profile folder and this build's version ("v0.1.5", or NULL/"" when unknown: then nothing is checked), reads the cache and, when the setting is on and
 * a request is due, starts one on a background thread. Installs the exit handler that cancels it. */
void p4update_init(const char *dir, const char *version);
/* Asks now, whatever the clock says (the "Check now" action). 0 when a request started, -1 when one is already running or the version is unknown. */
int p4update_check_now(void);
/* Stops a running request: a curl child is killed, a WinHTTP read ends within its poll. Waits up to ~300 ms for the thread; never blocks longer. */
void p4update_cancel(void);
/* Waits up to `ms` for a running request to finish (a test, or a short wait at exit). Returns 1 when none is running. */
int p4update_wait(unsigned ms);
void p4update_get(P4UpdateInfo *info);
/* The [updates] check setting (default on), and writing it. */
int p4update_enabled(void);
int p4update_set_enabled(int on);

#endif
