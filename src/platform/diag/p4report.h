/* Crash reports (docs/platform/diagnostics.md): after a run that did not end by itself, the player can save one zip with everything a bug report needs.
 *
 * A run that ends without the clean-exit line leaves p4pc.unclean.log (src/platform/config/p4iso.c); a native crash also leaves p4pc-crash.log (Linux, macOS)
 * and, where a dump was written, a *.dmp. The newest of those is the "crash stamp"; the notice is pending until the player saves a report or dismisses it
 * (the acknowledged stamp is kept in p4pc.report.ack beside the settings). Nothing is sent anywhere and no window opens: the in-game Config offers it
 * (src/platform/config/support_page.c) and the zip goes to <profile>/crash-reports/. The zip holds report.txt (version, build, system, graphics card and
 * driver, as the log's own header says), the logs (the end of each, redacted of the user's folder and name), the settings without the lines that name a
 * path or hold a private key, the mod list, and any dump. Never the disc image; the saves only when the caller asks (include_saves).
 *
 * The same content as Android's "Export logs" (android/app/src/main/java/org/p4pc/game/LogExport.java). No SDL, no game memory: a unit test drives it. */
#ifndef P4PC_DIAG_P4REPORT_H
#define P4PC_DIAG_P4REPORT_H

#include <stddef.h>
#include <stdint.h>

#define P4REPORT_FOLDER "crash-reports"
#define P4REPORT_ACK "p4pc.report.ack"
#define P4REPORT_LOG_TAIL (2u << 20) /* a log longer than this is cut to its end */

typedef struct P4ReportOptions {
    const char *profile_dir;          /* the folder of p4pc.ini and the logs (required) */
    const char *mods_dir, *packs_dir; /* listed by name when set */
    const char *save_dir;             /* the memory card folder: read only when include_saves is set */
    int include_saves;                /* 0 by default: saves are the player's own and are never in a report unless they ask */
    const char *version;              /* the release the build is at ("v0.1.5"), or NULL */
    const char *build;                /* the build id, or NULL */
    int64_t now;                      /* the report's time (seconds since the epoch), 0 for the clock */
    size_t log_tail;                  /* 0: P4REPORT_LOG_TAIL */
} P4ReportOptions;

/* The newest modification time (seconds) of the crash artifacts in `dir`, 0 when there are none. */
int64_t p4report_crash_stamp(const char *dir);
/* 1 when there is a crash newer than the one acknowledged (saved or dismissed). */
int p4report_pending(const char *dir);
/* Marks the current crash as handled. 0, or -1 when the marker could not be written (the notice then stays). */
int p4report_ack(const char *dir);
/* <dir>/crash-reports into `out`. 0, or -1 when it does not fit. */
int p4report_folder(const char *dir, char *out, size_t cap);

/* Writes the zip (never overwriting an earlier one) and returns 0 with its path in `zip_path`; -1 with a short reason in `error`. Does not acknowledge. */
int p4report_create(const P4ReportOptions *options, char *zip_path, size_t cap, char *error, size_t error_cap);

/* ---- the parts the test drives ---- */

/* Replaces the home folder and user name that redaction looks for (NULL: read the environment). */
void p4report_redact_identity(const char *home, const char *user);
/* Copies `in` (n bytes) into `out` with the home folder as "~" and the user name as "<user>". Returns the length written; out must hold 2*n+16 bytes. */
size_t p4report_redact(const char *in, size_t n, char *out, size_t cap);
/* The settings text without the value of a key that holds a path (the disc image, a folder) or the private Golden key: "key = (not exported)". Same rule as
 * LogBundle.filterSettings. Returns the length written; out must hold n+64*lines bytes (cap is checked). */
size_t p4report_filter_settings(const char *in, size_t n, char *out, size_t cap);
/* The CRC-32 a zip entry carries. */
uint32_t p4report_crc32(uint32_t crc, const void *data, size_t n);

#endif
