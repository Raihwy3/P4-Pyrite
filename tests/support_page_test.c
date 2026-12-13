/* The Config SUPPORT page (src/platform/config/support_page.c): the crash notice, saving a report, opening its folder, the update line and the opt-out, driven
 * through the provider callbacks exactly as the native Config calls them (count, row, find, adjust), with the real report writer and update check and a fake
 * transport. The native drawing is the game's own and is not exercised here. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utime.h>
#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

#include "../src/platform/config/p4cfg.h"
#include "../src/platform/config/support_page.h"
#include "../src/platform/diag/p4report.h"
#include "../src/platform/diag/p4update.h"
#include "p4pc/hostpath.h"
#include "p4pc/os.h"
#include "p4pc/settings.h"
#include "p4pc/settings_pages.h"

static int failures;

#define CHECK(c)                                                         \
    do {                                                                 \
        if (!(c)) {                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
            failures++;                                                  \
        }                                                                \
    } while (0)

/* ---- the Config's registry, as a stand-in ---- */

static P4SettingsPage page;
static P4SettingsEntry entry;
static int page_registered, entry_registered, opened_pages;
static char opened_key[64], message[256];

int p4_settings_page_register(const P4SettingsPage *p)
{
    page = *p;
    page_registered++;
    return 0;
}
int p4_settings_page_unregister(const char *key)
{
    (void)key;
    page_registered--;
    return 0;
}
int p4_settings_register(const P4SettingsEntry *e)
{
    entry = *e;
    entry_registered++;
    return 0;
}
int p4_settings_page_open(const char *key)
{
    snprintf(opened_key, sizeof opened_key, "%s", key);
    opened_pages++;
    return 0;
}
void p4_settings_message(const char *m)
{
    snprintf(message, sizeof message, "%s", m);
}

const char *p4_build_id(void) { return "0123456789ab"; }
const char *p4_build_version(void) { return "v0.1.5"; }

/* ---- the fake transport, clock and opener ---- */

static int fetch_calls;
static const char *fetch_body = "{\"tag_name\":\"v0.1.6\",\"draft\":false,\"prerelease\":false}";
static int fetch_result;
static int64_t fake_now = 2000000000;

static int fake_fetch(const char *url, char *body, size_t cap, size_t *len)
{
    (void)url;
    fetch_calls++;
    *len = 0;
    if (fetch_result == 0) {
        snprintf(body, cap, "%s", fetch_body);
        *len = strlen(body);
    }
    return fetch_result;
}
static int64_t clock_now(void)
{
    return fake_now;
}

static char opened_what[1300];
static int opened_folder, opener_calls, opener_result;
static int opener(const char *what, int is_folder, void *user)
{
    (void)user;
    snprintf(opened_what, sizeof opened_what, "%s", what);
    opened_folder = is_folder;
    opener_calls++;
    return opener_result;
}

/* ---- helpers ---- */

static char root[300];

static void remove_tree(const char *dir);
static void rm_visit(const char *name, void *user)
{
    char p[900];
    P4HostStat st;

    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        return;
    }
    snprintf(p, sizeof p, "%s/%s", (const char *)user, name);
    if (p4_host_stat(p, &st) == 0 && st.is_dir) {
        remove_tree(p);
    } else {
        p4_host_remove(p);
    }
}
static void remove_tree(const char *dir)
{
    p4_os_list_dir(dir, rm_visit, (void *)dir);
    p4_os_rmdir(dir);
}

static void write_text(const char *dir, const char *name, const char *text)
{
    char p[700];
    FILE *f;

    snprintf(p, sizeof p, "%s/%s", dir, name);
    f = p4_host_fopen(p, "wb");
    CHECK(f != NULL);
    if (f != NULL) {
        fputs(text, f);
        fclose(f);
    }
}

static void touch(const char *dir, const char *name, time_t t)
{
    char p[700];
    struct utimbuf times = {t, t};

    snprintf(p, sizeof p, "%s/%s", dir, name);
    CHECK(utime(p, &times) == 0);
}

static int contains_file(const char *path, const char *needle)
{
    FILE *f = p4_host_fopen(path, "rb");
    char *data;
    long n;
    int found;

    if (f == NULL) {
        return 0;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = calloc((size_t)n + 1, 1);
    found = data != NULL && fread(data, 1, (size_t)n, f) == (size_t)n;
    if (found) {
        found = 0;
        for (long i = 0; i + (long)strlen(needle) <= n; i++) {
            if (memcmp(data + i, needle, strlen(needle)) == 0) {
                found = 1;
                break;
            }
        }
    }
    free(data);
    fclose(f);
    return found;
}

/* The game's raw font takes printable ASCII; these labels also stay away from the characters its fonts may not carry. */
static int text_ok(const char *s, size_t max)
{
    if (s == NULL || strlen(s) >= max) {
        return 0;
    }
    for (; *s != '\0'; s++) {
        const unsigned char c = (unsigned char)*s;

        if (!((c >= 0x20 && c < 0x7f && strchr("\\%\"<>@~^`|{}[]#&", c) == NULL) || c == '\n')) {
            return 0;
        }
    }
    return 1;
}

static P4SettingsPageRow get(int index)
{
    P4SettingsPageRow r;

    memset(&r, 0, sizeof r);
    CHECK(page.row(NULL, index, &r) == 0);
    return r;
}

static int row_index(const char *key)
{
    return page.find(NULL, key);
}

static P4SettingsPageRow by_key(const char *key)
{
    return get(row_index(key));
}

static void validate_all_rows(void)
{
    uint64_t revision;
    const int n = page.count(NULL, &revision);

    CHECK(n == 10);
    for (int i = 0; i < n; i++) {
        P4SettingsPageRow r = get(i);

        CHECK(r.key != NULL && r.key[0] != '\0' && strlen(r.key) < P4_SETTINGS_PAGE_KEY_MAX && page.find(NULL, r.key) == i);
        CHECK(text_ok(r.label, P4_SETTINGS_PAGE_LABEL_MAX) && r.label[0] != '\0' && strchr(r.label, '\n') == NULL);
        CHECK(text_ok(r.value, P4_SETTINGS_PAGE_VALUE_MAX) && strchr(r.value, '\n') == NULL);
        CHECK(text_ok(r.help, P4_SETTINGS_PAGE_HELP_MAX));
        CHECK(r.kind == P4_SETTINGS_PAGE_INFO || r.kind == P4_SETTINGS_PAGE_ACTION || r.kind == P4_SETTINGS_PAGE_TOGGLE);
    }
    {
        P4SettingsPageRow out;

        CHECK(page.row(NULL, -1, &out) != 0 && page.row(NULL, n, &out) != 0);
    }
}

static void root_value(char *out, size_t cap)
{
    entry.format(out, cap, entry.userdata);
}

int main(void)
{
    char profile[400], ini[500], zip_dir[500], value[64], saves[500];
    P4SupportConfig config;
    P4SettingsPageRow r;
    uint64_t rev1, rev2;
    const time_t base = 1700000000;

    snprintf(root, sizeof root, "support_test_%d", (int)getpid());
    remove_tree(root);
    p4_host_mkdir(root);
    snprintf(profile, sizeof profile, "%s/Persona4", root);
    p4_host_mkdir(profile);
    snprintf(zip_dir, sizeof zip_dir, "%s/crash-reports", profile);
    snprintf(saves, sizeof saves, "%s/save", profile);
    p4_host_mkdir(saves);
    snprintf(ini, sizeof ini, "%s/p4pc.ini", profile);
    write_text(profile, "p4pc.ini", "[game]\niso = /x/y.iso\n[updates]\ncheck = 1\n");
    p4_os_setenv("P4PC_CONFIG", ini, 1);
    p4_os_setenv("P4PC_SAVE_DIR", saves, 1);
    p4cfg_clear();
    p4cfg_load();
    write_text(saves, "card0.bin", "SAVEDATA-MARKER");
    write_text(profile, "p4pc.unclean.log", "p4pc: build abc\np4diag: build: v0.1.5\np4gl: GL 4.6 renderer \"Test GPU\" driver 1\ncrash\n");
    touch(profile, "p4pc.unclean.log", base);

    p4update_set_fetch(fake_fetch);
    p4update_set_clock(clock_now);
    p4update_init(profile, "v0.1.5");
    CHECK(p4update_wait(5000) == 1 && fetch_calls == 1);

    memset(&config, 0, sizeof config);
    config.dir = profile;
    config.version = "v0.1.5";
    config.opener = opener;
    CHECK(p4support_register(&config) == 0);
    CHECK(page_registered == 1 && entry_registered == 1 && strcmp(page.key, "support") == 0 && strcmp(page.title, "SUPPORT") == 0);
    CHECK(strcmp(entry.label, "SUPPORT") == 0 && (entry.flags & P4_SETTINGS_ACTION) && entry.format != NULL && entry.adjust != NULL);
    CHECK(p4support_register(&config) == 0 && page_registered == 1 && entry_registered == 1); /* once */
    {
        P4SupportConfig bad = {0};

        CHECK(p4support_register(&bad) == -1);
    }

    /* a crash and a newer release are both waiting: the root row says NEW, and the page opens only when the player chooses it */
    root_value(value, sizeof value);
    CHECK(strcmp(value, "NEW") == 0);
    entry.adjust(1, entry.userdata); /* a value change is not an activation */
    CHECK(opened_pages == 0);
    entry.adjust(0, entry.userdata);
    CHECK(opened_pages == 1 && strcmp(opened_key, "support") == 0);
    CHECK(page.opened != NULL && page.opened(NULL) == 0);
    validate_all_rows();
    CHECK(strcmp(by_key("crash").value, "Ended unexpectedly") == 0);
    CHECK(!(by_key("report.dismiss").flags & P4_SETTINGS_PAGE_DISABLED));
    CHECK(by_key("report.saves").kind == P4_SETTINGS_PAGE_TOGGLE && by_key("report.saves").checked == 0); /* saves are off by default */
    CHECK(strcmp(by_key("update").value, "v0.1.6 is available") == 0);
    CHECK(!(by_key("update.open").flags & P4_SETTINGS_PAGE_DISABLED) && by_key("update.on").checked == 1);
    CHECK(strcmp(by_key("report.where").value, "crash-reports") == 0);
    CHECK(page.count(NULL, &rev1) == 10);

    /* save the report: a zip in the folder, the notice acknowledged, the row names the file, the revision moved */
    CHECK(page.adjust(NULL, "report.save", 0) == 0);
    CHECK(strstr(message, "Report saved") != NULL);
    {
        char name[200], path[700];

        r = by_key("report.where");
        snprintf(name, sizeof name, "%s", r.value);
        CHECK(strncmp(name, "p4pc-report-", 12) == 0 && strstr(name, ".zip") != NULL && text_ok(name, 128));
        snprintf(path, sizeof path, "%s/%s", zip_dir, name);
        CHECK(contains_file(path, "Test GPU") && contains_file(path, "version: v0.1.5"));
        CHECK(!contains_file(path, "SAVEDATA-MARKER") && !contains_file(path, "/x/y.iso"));
    }
    CHECK(!p4report_pending(profile) && strcmp(by_key("crash").value, "No crash found") == 0 && (by_key("report.dismiss").flags & P4_SETTINGS_PAGE_DISABLED));
    page.count(NULL, &rev2);
    CHECK(rev2 != rev1);
    root_value(value, sizeof value);
    CHECK(strcmp(value, "NEW") == 0); /* the release is still waiting */

    /* saves only when the player turns them on */
    CHECK(page.adjust(NULL, "report.saves", 0) == 0 && by_key("report.saves").checked == 1 && strstr(message, "Saves will be") != NULL);
    {
        char name[200], path[700];

        fake_now += 5; /* a new second: a new file name */
        CHECK(page.adjust(NULL, "report.save", 0) == 0);
        snprintf(name, sizeof name, "%s", by_key("report.where").value);
        snprintf(path, sizeof path, "%s/%s", zip_dir, name);
        CHECK(contains_file(path, "SAVEDATA-MARKER"));
    }
    CHECK(page.adjust(NULL, "report.saves", 0) == 0 && by_key("report.saves").checked == 0);

    /* open the folder: a path of the crash-reports folder; a failing opener is said in words */
    CHECK(page.adjust(NULL, "report.open", 0) == 0 && opener_calls == 1 && opened_folder == 1);
    CHECK(strlen(opened_what) > 13 && strcmp(opened_what + strlen(opened_what) - 13, "crash-reports") == 0);
    opener_result = -1;
    message[0] = '\0';
    page.adjust(NULL, "report.open", 0);
    CHECK(strstr(message, "Could not open") != NULL);
    opener_result = 0;

    /* the release page, only when there is one */
    opener_calls = 0;
    CHECK(page.adjust(NULL, "update.open", 0) == 0 && opener_calls == 1 && opened_folder == 0);
    CHECK(strcmp(opened_what, "https://github.com/Raikaru/Izanagi/releases/tag/v0.1.6") == 0);

    /* a new crash: pending again, and dismissed without a report */
    write_text(profile, "p4pc.unclean.log", "p4pc: build abc\ncrash again\n");
    touch(profile, "p4pc.unclean.log", base + 99999);
    CHECK(p4report_pending(profile));
    page.opened(NULL);
    CHECK(strcmp(by_key("crash").value, "Ended unexpectedly") == 0);
    CHECK(page.adjust(NULL, "report.dismiss", 0) == 0 && !p4report_pending(profile) && strstr(message, "dismissed") != NULL);
    CHECK(page.adjust(NULL, "report.dismiss", 0) == 0); /* nothing pending: harmless */

    /* the update opt-out: the line says so, nothing is offered, the setting is in the file, and turning it on asks again */
    fetch_calls = 0;
    page.count(NULL, &rev1);
    CHECK(page.adjust(NULL, "update.on", 0) == 0 && strstr(message, "off") != NULL);
    CHECK(strcmp(by_key("update").value, "Check is off") == 0 && (by_key("update.open").flags & P4_SETTINGS_PAGE_DISABLED) && by_key("update.on").checked == 0);
    root_value(value, sizeof value);
    CHECK(strcmp(value, "OPEN") == 0);
    CHECK(contains_file(ini, "check = 0"));
    CHECK(page.adjust(NULL, "update.on", 0) == 0 && by_key("update.on").checked == 1);
    CHECK(p4update_wait(5000) == 1 && fetch_calls == 1);
    page.count(NULL, &rev2); /* the Config asks for the count again when something may have changed: the revision says it did */
    CHECK(rev2 != rev1 && strcmp(by_key("update").value, "v0.1.6 is available") == 0);

    /* Check now; and an unknown row is refused */
    fake_now += 86400;
    fetch_body = "{\"tag_name\":\"v0.1.5\",\"draft\":false,\"prerelease\":false}";
    CHECK(page.adjust(NULL, "update.check", 0) == 0 && p4update_wait(5000) == 1 && fetch_calls == 2);
    page.count(NULL, &rev2);
    CHECK(strcmp(by_key("update").value, "Up to date") == 0 && (by_key("update.open").flags & P4_SETTINGS_PAGE_DISABLED));
    CHECK(page.adjust(NULL, "nonsense", 0) == -1 && page.find(NULL, "nonsense") == -1);
    validate_all_rows();

    p4update_set_fetch(NULL);
    p4update_set_clock(NULL);
    if (getenv("SUPPORT_TEST_KEEP") == NULL) {
        remove_tree(root);
    }
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("support_page_test: ok\n");
    return 0;
}
