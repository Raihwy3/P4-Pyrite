/* The in-game Config's SUPPORT page (docs/platform/diagnostics.md): a crash report to attach to a GitHub issue, and the update check. A desktop player run
 * only (Android's launcher has both: P4Launcher.java). One root row, SUPPORT, that reads NEW when a crash report is waiting or a newer release exists, and a
 * page behind it. Nothing opens by itself, and nothing here is modal: the player chooses when to look. */
#include "support_page.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "../diag/p4report.h"
#include "../diag/p4update.h"
#include "p4cfg.h"
#include "p4pc/build_id.h"
#include "p4pc/hostpath.h"
#include "p4pc/os.h"
#include "p4pc/settings.h"
#include "p4pc/settings_pages.h"

#define PAGE_KEY "support"

enum { ROW_CRASH, ROW_SAVE, ROW_SAVES, ROW_WHERE, ROW_OPEN, ROW_DISMISS, ROW_UPDATE, ROW_UPDATE_OPEN, ROW_UPDATE_CHECK, ROW_UPDATE_ON, ROW_COUNT };

static const char *const kKeys[ROW_COUNT] = {"crash", "report.save", "report.saves", "report.where", "report.open", "report.dismiss",
                                              "update", "update.open", "update.check", "update.on"};

static struct {
    char dir[1100];
    char version[32];
    P4SupportOpener opener;
    void *opener_user;
    int registered;
    int pending;           /* a crash report is waiting (p4report_pending) */
    int include_saves;     /* this session only; saves are never in a report unless the player turns this on */
    char saved[128];       /* the last report's file name (ASCII), empty before one */
    char failure[128];     /* why the last save failed */
    P4UpdateInfo update;
    uint64_t revision;
    unsigned fingerprint;
    uint64_t pending_ns; /* when the crash notice was last looked up: the root row's formatter may run every frame */
} S;

/* ---- opening something (the player's click; a test supplies its own) ---- */

static int default_opener(const char *what, int is_folder, void *user)
{
    char url[2600];
    size_t o = 0;

    (void)user;
    if (is_folder) {
        /* a file: URL, the path percent-encoded; the folder is made first so the file manager has something to show */
        static const char hex[] = "0123456789ABCDEF";
        const unsigned char *p = (const unsigned char *)what;

        (void)p4_host_mkdir(what);
        o = (size_t)snprintf(url, sizeof url, "file://%s", what[0] == '/' ? "" : "/");
        for (; *p != '\0' && o + 4 < sizeof url; p++) {
            if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || strchr("-._~/:", *p) != NULL) {
                url[o++] = (char)*p;
            } else if (*p == '\\') {
                url[o++] = '/';
            } else {
                url[o++] = '%';
                url[o++] = hex[*p >> 4];
                url[o++] = hex[*p & 15];
            }
        }
        url[o] = '\0';
        what = url;
    }
    return SDL_OpenURL(what) ? 0 : -1;
}

/* ---- state ---- */

static unsigned fingerprint(void)
{
    return (unsigned)S.pending | (unsigned)(S.saved[0] != '\0') << 1 | (unsigned)S.update.state << 2 | (unsigned)S.update.checking << 4 |
           (unsigned)S.update.enabled << 5 | (unsigned)S.update.failed << 6 | (unsigned)S.include_saves << 7 | (unsigned)(S.failure[0] != '\0') << 8;
}

/* The crash notice is looked up on disk (a stat of two files and a listing of the profile folder) at most once a second unless `force` is set (the page opens, or the
 * player did something): the Config's root row asks for its value while it is drawn. The update state is memory only and always current. */
static void refresh_state(int force)
{
    unsigned now;
    const uint64_t t = p4_os_now_ns();

    if (force || S.pending_ns == 0 || t - S.pending_ns >= 1000000000ull) {
        S.pending = p4report_pending(S.dir);
        S.pending_ns = t;
    }
    p4update_get(&S.update);
    now = fingerprint();
    if (now != S.fingerprint) {
        S.fingerprint = now;
        S.revision++;
    }
}

static void refresh(void)
{
    refresh_state(1);
}

static const char *dir_setting(const char *env, const char *key, const char *fallback, char *out, size_t cap)
{
    const char *v = p4_host_getenv(env);

    if (v == NULL || v[0] == '\0') {
        v = p4cfg_get(key);
    }
    if (v != NULL && v[0] != '\0') {
        snprintf(out, cap, "%s", v);
    } else {
        snprintf(out, cap, "%s/%s", S.dir, fallback);
    }
    return out;
}

/* ---- rows ---- */

static int count(void *userdata, uint64_t *revision)
{
    (void)userdata;
    refresh_state(0);
    *revision = S.revision;
    return ROW_COUNT;
}

static int find(void *userdata, const char *key)
{
    (void)userdata;
    for (int i = 0; i < ROW_COUNT; i++) {
        if (strcmp(kKeys[i], key) == 0) {
            return i;
        }
    }
    return -1;
}

static int row(void *userdata, int index, P4SettingsPageRow *out)
{
    static char value[P4_SETTINGS_PAGE_VALUE_MAX];

    (void)userdata;
    if (index < 0 || index >= ROW_COUNT) {
        return -1;
    }
    memset(out, 0, sizeof *out);
    out->key = kKeys[index];
    value[0] = '\0';
    out->value = value;
    switch (index) {
    case ROW_CRASH:
        out->kind = P4_SETTINGS_PAGE_INFO;
        out->label = "Last run";
        snprintf(value, sizeof value, "%s", S.pending ? "Ended unexpectedly" : "No crash found");
        out->help = "When the game did not end by itself, the report holds what a GitHub issue needs.";
        break;
    case ROW_SAVE:
        out->kind = P4_SETTINGS_PAGE_ACTION;
        out->label = "Save crash report";
        out->help = "Saves one zip: the logs, your settings without any path, the mod list, the version and your graphics card and driver. "
                    "Never the disc image. Nothing is sent anywhere: attach the zip to an issue at github.com/Raikaru/Izanagi/issues.";
        break;
    case ROW_SAVES:
        out->kind = P4_SETTINGS_PAGE_TOGGLE;
        out->label = "Include my saves";
        out->checked = S.include_saves;
        out->help = "Off by default. Turn it on only if asked, to put your memory card files in the zip.";
        break;
    case ROW_WHERE:
        out->kind = P4_SETTINGS_PAGE_INFO;
        out->label = "Report folder";
        snprintf(value, sizeof value, "%s", S.saved[0] != '\0' ? S.saved : S.failure[0] != '\0' ? S.failure : "crash-reports");
        out->help = "Reports are saved in the crash-reports folder inside your Persona4 settings folder. Open report folder shows it.";
        break;
    case ROW_OPEN:
        out->kind = P4_SETTINGS_PAGE_ACTION;
        out->label = "Open report folder";
        out->help = "Opens the folder in your file manager.";
        break;
    case ROW_DISMISS:
        out->kind = P4_SETTINGS_PAGE_ACTION;
        out->label = "Dismiss crash notice";
        out->flags = S.pending ? 0 : P4_SETTINGS_PAGE_DISABLED;
        out->help = "Hides the NEW mark until the next crash.";
        break;
    case ROW_UPDATE:
        out->kind = P4_SETTINGS_PAGE_INFO;
        out->label = "Updates";
        if (!S.update.enabled) {
            snprintf(value, sizeof value, "Check is off");
        } else if (S.update.checking) {
            snprintf(value, sizeof value, "Checking");
        } else if (S.update.state == P4UPDATE_AVAILABLE) {
            snprintf(value, sizeof value, "%s is available", S.update.latest);
        } else if (S.update.state == P4UPDATE_CURRENT) {
            snprintf(value, sizeof value, "Up to date");
        } else {
            snprintf(value, sizeof value, "%s", S.update.failed ? "Could not check" : "Not checked yet");
        }
        out->help = "The game looks once a day for a newer release on GitHub. One request; nothing about you is sent.";
        break;
    case ROW_UPDATE_OPEN:
        out->kind = P4_SETTINGS_PAGE_ACTION;
        out->label = "Open release page";
        out->flags = S.update.state == P4UPDATE_AVAILABLE ? 0 : P4_SETTINGS_PAGE_DISABLED;
        out->help = "Opens the release in your browser: github.com/Raikaru/Izanagi/releases";
        break;
    case ROW_UPDATE_CHECK:
        out->kind = P4_SETTINGS_PAGE_ACTION;
        out->label = "Check for updates now";
        out->flags = S.update.checking ? P4_SETTINGS_PAGE_DISABLED : 0;
        out->help = "Asks GitHub now. Works only with a network connection.";
        break;
    case ROW_UPDATE_ON:
        out->kind = P4_SETTINGS_PAGE_TOGGLE;
        out->label = "Check for updates";
        out->checked = S.update.enabled;
        out->help = "On: at most one request a day to api.github.com, with no identifier of you or your machine. Off: the game never connects.";
        break;
    default:
        return -1;
    }
    return 0;
}

/* ---- actions ---- */

static void open_folder(void)
{
    char folder[1200];

    if (p4report_folder(S.dir, folder, sizeof folder) != 0 || S.opener(folder, 1, S.opener_user) != 0) {
        p4_settings_message("Could not open it. Look in the crash-reports folder in your Persona4 settings folder.");
    }
}

static void save_report(void)
{
    P4ReportOptions o;
    char zip[1300], err[128], mods[1100], packs[1100], saves[1100];
    const char *slash;

    memset(&o, 0, sizeof o);
    o.profile_dir = S.dir;
    o.mods_dir = dir_setting("P4PC_MOD_DIR", "mods.directory", "mods", mods, sizeof mods);
    o.packs_dir = dir_setting("P4PC_PACK_DIR", "packs.directory", "packs", packs, sizeof packs);
    o.save_dir = dir_setting("P4PC_SAVE_DIR", "game.save_dir", "save", saves, sizeof saves);
    o.include_saves = S.include_saves;
    o.version = S.version;
    o.build = p4_build_id();
    S.failure[0] = '\0';
    if (p4report_create(&o, zip, sizeof zip, err, sizeof err) != 0) {
        snprintf(S.failure, sizeof S.failure, "%s", "Not saved");
        p4_settings_message(err[0] != '\0' ? err : "Could not save the report.");
        fprintf(stderr, "p4support: crash report not saved: %s\n", err);
        refresh();
        return;
    }
    slash = strrchr(zip, '/');
    snprintf(S.saved, sizeof S.saved, "%.*s", (int)sizeof S.saved - 1, slash != NULL ? slash + 1 : zip);
    for (char *c = S.saved; *c != '\0'; c++) {
        if ((unsigned char)*c < 0x20 || (unsigned char)*c > 0x7e) {
            *c = '?'; /* the file name is ours (digits and letters); a player's name never reaches it */
        }
    }
    (void)p4report_ack(S.dir);
    fprintf(stderr, "p4support: crash report saved as %s in the crash-reports folder\n", S.saved);
    p4_settings_message("Report saved. Attach the zip to a GitHub issue.");
    refresh();
}

static int adjust(void *userdata, const char *key, int direction)
{
    const int i = find(NULL, key);

    (void)userdata;
    (void)direction;
    switch (i) {
    case ROW_SAVE:
        save_report();
        break;
    case ROW_SAVES:
        S.include_saves = !S.include_saves;
        p4_settings_message(S.include_saves ? "Saves will be in the next report." : "Saves are not in reports.");
        break;
    case ROW_OPEN:
        open_folder();
        break;
    case ROW_DISMISS:
        if (S.pending) {
            if (p4report_ack(S.dir) != 0) {
                p4_settings_message("Could not remember that. The mark stays.");
                return -1;
            }
            p4_settings_message("Crash notice dismissed.");
        }
        break;
    case ROW_UPDATE_OPEN:
        if (S.update.state == P4UPDATE_AVAILABLE && S.opener(S.update.url, 0, S.opener_user) != 0) {
            p4_settings_message("Could not open the browser. See github.com/Raikaru/Izanagi/releases");
        }
        break;
    case ROW_UPDATE_CHECK:
        p4_settings_message(p4update_check_now() == 0 ? "Checking for a newer release." : "Cannot check now.");
        break;
    case ROW_UPDATE_ON: {
        const int on = !p4update_enabled();

        if (p4update_set_enabled(on) != 0) {
            p4_settings_message("Could not save the setting.");
            return -1;
        }
        if (on) {
            (void)p4update_check_now();
        }
        p4_settings_message(on ? "Update check on." : "Update check off. The game will not connect.");
        break;
    }
    default:
        return -1;
    }
    refresh();
    return 0;
}

static int opened(void *userdata)
{
    (void)userdata;
    refresh();
    return 0;
}

/* ---- the root row ---- */

static void root_format(char *value, size_t capacity, void *unused)
{
    (void)unused;
    refresh_state(0);
    if (capacity > 0) {
        snprintf(value, capacity, "%s", S.pending || S.update.state == P4UPDATE_AVAILABLE ? "NEW" : "OPEN");
    }
}

static void root_adjust(int direction, void *unused)
{
    (void)unused;
    if (direction == 0 && p4_settings_page_open(PAGE_KEY) != 0) {
        p4_settings_message("Cannot open SUPPORT.");
    }
}

int p4support_register(const P4SupportConfig *config)
{
    static const P4SettingsPage page = {.key = PAGE_KEY, .title = "SUPPORT", .count = count, .row = row, .find = find, .adjust = adjust, .opened = opened};
    static const P4SettingsEntry entry = {.label = "SUPPORT", .format = root_format, .adjust = root_adjust, .flags = P4_SETTINGS_ACTION,
                                          .description = "Crash report and update check."};

    if (config == NULL || config->dir == NULL || config->dir[0] == '\0') {
        return -1;
    }
    if (S.registered) {
        return 0;
    }
    memset(&S, 0, sizeof S);
    snprintf(S.dir, sizeof S.dir, "%s", config->dir);
    snprintf(S.version, sizeof S.version, "%s", config->version != NULL ? config->version : "");
    S.opener = config->opener != NULL ? config->opener : default_opener;
    S.opener_user = config->opener_user;
    if (p4_settings_page_register(&page) != 0) {
        return -1;
    }
    if (p4_settings_register(&entry) != 0) {
        p4_settings_page_unregister(PAGE_KEY);
        return -1;
    }
    S.registered = 1;
    refresh();
    if (S.pending) {
        fprintf(stderr, "p4support: the last run ended unexpectedly; Config > SUPPORT saves a crash report for a GitHub issue\n");
    }
    if (S.update.state == P4UPDATE_AVAILABLE) {
        fprintf(stderr, "p4support: %s is available: %s\n", S.update.latest, S.update.url);
    }
    return 0;
}

void p4support_unregister_for_test(void)
{
    if (S.registered) {
        p4_settings_page_unregister(PAGE_KEY);
    }
    memset(&S, 0, sizeof S);
}

void p4support_init(void)
{
#ifndef __ANDROID__
    const char *ini = p4cfg_path();
    char dir[1100], *slash;
    P4SupportConfig config;

    if (!p4cfg_player_run() || ini == NULL) {
        return;
    }
    snprintf(dir, sizeof dir, "%s", ini);
    slash = strrchr(dir, '/');
    if (slash == NULL) {
        slash = strrchr(dir, '\\');
    }
    if (slash == NULL) {
        return;
    }
    *slash = '\0';
    memset(&config, 0, sizeof config);
    config.dir = dir;
    config.version = p4_build_version();
    p4update_init(dir, config.version);
    (void)p4support_register(&config);
#endif
}
