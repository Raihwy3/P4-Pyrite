/* Crash reports (src/platform/diag/p4report.c): which crash is pending and how it is acknowledged, the redaction and the settings filter, and the zip itself: its
 * entries, their CRCs, what is in it and, above all, what is not (the disc image, saves unless asked, a path, the private key). No game, no window. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <utime.h>
#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

#include "../src/platform/diag/p4report.h"
#include "p4pc/hostpath.h"
#include "p4pc/os.h"

static int failures;

#define CHECK(c)                                                         \
    do {                                                                 \
        if (!(c)) {                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
            failures++;                                                  \
        }                                                                \
    } while (0)

static char root[300];

static void path_of(char *out, size_t cap, const char *rel)
{
    snprintf(out, cap, "%s/%s", root, rel);
}

static void make_dir(const char *rel)
{
    char p[600];

    path_of(p, sizeof p, rel);
    p4_host_mkdir(p);
}

static void write_file(const char *rel, const void *data, size_t n)
{
    char p[600];
    FILE *f;

    path_of(p, sizeof p, rel);
    f = p4_host_fopen(p, "wb");
    CHECK(f != NULL);
    if (f != NULL) {
        fwrite(data, 1, n, f);
        fclose(f);
    }
}

static void write_text(const char *rel, const char *text)
{
    write_file(rel, text, strlen(text));
}

static void set_mtime(const char *rel, time_t t)
{
    char p[600];
    struct utimbuf times = {t, t};

    path_of(p, sizeof p, rel);
    CHECK(utime(p, &times) == 0);
}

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

/* ---- a reader for the zips this module writes (stored entries) ---- */

typedef struct {
    char name[200];
    uint32_t crc, size;
    const unsigned char *data;
} Item;

static unsigned char *zip_bytes;
static size_t zip_len;
static Item items[700];
static int item_count;

static unsigned rd16(const unsigned char *p) { return p[0] | p[1] << 8; }
static uint32_t rd32(const unsigned char *p) { return rd16(p) | (uint32_t)rd16(p + 2) << 16; }

static int load_zip(const char *path)
{
    FILE *f = p4_host_fopen(path, "rb");
    size_t at, central, n;

    free(zip_bytes);
    zip_bytes = NULL;
    item_count = 0;
    if (f == NULL) {
        return -1;
    }
    fseek(f, 0, SEEK_END);
    zip_len = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    zip_bytes = malloc(zip_len);
    if (zip_bytes == NULL || fread(zip_bytes, 1, zip_len, f) != zip_len) {
        fclose(f);
        return -1;
    }
    fclose(f);
    if (zip_len < 22 || rd32(zip_bytes + zip_len - 22) != 0x06054b50u) {
        return -1;
    }
    n = rd16(zip_bytes + zip_len - 22 + 10);
    central = rd32(zip_bytes + zip_len - 22 + 16);
    at = central;
    for (size_t i = 0; i < n && item_count < 700; i++) {
        const unsigned char *h = zip_bytes + at;
        unsigned name_len = rd16(h + 28);
        size_t local = rd32(h + 42);
        Item *it = &items[item_count++];

        if (at + 46 + name_len > zip_len || rd32(h) != 0x02014b50u || name_len >= sizeof it->name || rd16(h + 10) != 0) {
            return -1;
        }
        memcpy(it->name, h + 46, name_len);
        it->name[name_len] = '\0';
        it->crc = rd32(h + 16);
        it->size = rd32(h + 24);
        if (rd32(zip_bytes + local) != 0x04034b50u || rd32(zip_bytes + local + 14) != it->crc || rd32(zip_bytes + local + 22) != it->size) {
            return -1;
        }
        it->data = zip_bytes + local + 30 + rd16(zip_bytes + local + 26) + rd16(zip_bytes + local + 28);
        at += 46 + name_len;
    }
    return 0;
}

static const Item *find_item(const char *name)
{
    for (int i = 0; i < item_count; i++) {
        if (strcmp(items[i].name, name) == 0) {
            return &items[i];
        }
    }
    return NULL;
}

static int item_has(const Item *it, const char *needle)
{
    size_t n = strlen(needle);

    for (uint32_t i = 0; it != NULL && i + n <= it->size; i++) {
        if (memcmp(it->data + i, needle, n) == 0) {
            return 1;
        }
    }
    return 0;
}

static int any_item_has(const char *needle)
{
    for (int i = 0; i < item_count; i++) {
        if (item_has(&items[i], needle)) {
            return 1;
        }
    }
    return 0;
}

static void check_crcs(void)
{
    for (int i = 0; i < item_count; i++) {
        CHECK(p4report_crc32(0, items[i].data, items[i].size) == items[i].crc);
    }
}

int main(void)
{
    char zip[600], zip2[600], err[200], buf[4096], saves[600], mods[600], packs[600], p[600];
    P4ReportOptions o;
    const time_t base = 1700000000;
    char *big;

    snprintf(root, sizeof root, "p4report_test_%d", (int)getpid());
    remove_tree(root);
    p4_host_mkdir(root);

    /* the CRC the zip format uses */
    CHECK(p4report_crc32(0, "123456789", 9) == 0xcbf43926u);
    CHECK(p4report_crc32(p4report_crc32(0, "1234", 4), "56789", 5) == 0xcbf43926u);

    /* redaction: the home folder (either slash), and the user name as a word */
    p4report_redact_identity("/home/alice", "alice");
    {
        const char *in = "load /home/alice/.local/share/p4pc/x.ini for alice; alicex and malice stay; (alice) too\n";
        p4report_redact(in, strlen(in), buf, sizeof buf);
        buf[p4report_redact(in, strlen(in), buf, sizeof buf)] = '\0';
        CHECK(strstr(buf, "load ~/.local/share/p4pc/x.ini for <user>;") != NULL);
        CHECK(strstr(buf, "alicex and malice stay; (<user>) too") != NULL);
        CHECK(strstr(buf, "/home/alice") == NULL);
    }
    p4report_redact_identity("C:\\Users\\Zoe Q", "Zoe Q");
    {
        const char *in = "C:/Users/Zoe Q/AppData\\Roaming and C:\\Users\\Zoe Q\\x\n";
        buf[p4report_redact(in, strlen(in), buf, sizeof buf)] = '\0';
        CHECK(strcmp(buf, "~/AppData\\Roaming and ~\\x\n") == 0);
    }
    p4report_redact_identity("/", "ab"); /* a root home and a two-letter name are too short to be told from the text */
    {
        const char *in = "/usr/lib ab\n";
        buf[p4report_redact(in, strlen(in), buf, sizeof buf)] = '\0';
        CHECK(strcmp(buf, in) == 0);
    }
    p4report_redact_identity("/home/alice", "alice");

    /* the settings filter: paths and the private key go, the rest stays byte for byte */
    {
        const char *ini =
            "# disc: iso = /x\n[game]\niso = /games/Persona 4.iso\nmode = ps2\n[golden]\ninstall = D:\\Steam\\P4G\nhca_key = 0x1234ABCD\n"
            "[video]\r\nresolution = scale:2\r\n[mods]\ndirectory = /home/alice/mods\nenabled = a,b\n[x]\nsecret_token = s3\nplain\n";
        size_t n = p4report_filter_settings(ini, strlen(ini), buf, sizeof buf);

        buf[n] = '\0';
        CHECK(strstr(buf, "# disc: iso = /x\n") != NULL);
        CHECK(strstr(buf, "iso = (not exported)\n") != NULL && strstr(buf, "install = (not exported)\n") != NULL);
        CHECK(strstr(buf, "hca_key = (not exported)\n") != NULL && strstr(buf, "directory = (not exported)\n") != NULL);
        CHECK(strstr(buf, "secret_token = (not exported)\n") != NULL);
        CHECK(strstr(buf, "mode = ps2\n") != NULL && strstr(buf, "resolution = scale:2") != NULL && strstr(buf, "enabled = a,b\n") != NULL);
        CHECK(strstr(buf, "/games") == NULL && strstr(buf, "Steam") == NULL && strstr(buf, "1234ABCD") == NULL && strstr(buf, "/home/alice") == NULL);
        CHECK(strstr(buf, "plain") != NULL);
    }

    /* pending and acknowledged */
    CHECK(p4report_crash_stamp(root) == 0 && !p4report_pending(root));
    CHECK(!p4report_pending(NULL));
    write_text("p4pc.log", "p4pc: build abc\n");
    CHECK(!p4report_pending(root)); /* a log of a run that is going, or ended, is not a crash */
    write_text("p4pc.unclean.log", "p4pc: build abc\np4diag: build: x\n");
    set_mtime("p4pc.unclean.log", base);
    CHECK(p4report_crash_stamp(root) == base && p4report_pending(root));
    CHECK(p4report_ack(root) == 0 && !p4report_pending(root));
    CHECK(p4report_ack(root) == 0 && !p4report_pending(root)); /* twice is fine */
    set_mtime("p4pc.unclean.log", base + 100); /* the next crash */
    CHECK(p4report_pending(root));
    CHECK(p4report_ack(root) == 0 && !p4report_pending(root));
    write_text("p4pc-crash.log", "p4pc: CRASH signal 11\n");
    set_mtime("p4pc-crash.log", base + 200);
    CHECK(p4report_pending(root));
    CHECK(p4report_ack(root) == 0);
    write_text("minidump.dmp", "MDMP");
    set_mtime("minidump.dmp", base + 300);
    CHECK(p4report_pending(root) && p4report_crash_stamp(root) == base + 300);
    CHECK(p4report_ack(root) == 0 && !p4report_pending(root));
    write_text("p4pc.report.ack", "garbage"); /* a damaged marker: pending again, not a crash of the game */
    CHECK(p4report_pending(root));
    CHECK(p4report_ack(root) == 0 && !p4report_pending(root));
    {
        /* an empty crash log is not a crash (the file is created at startup) */
        char q[600];

        snprintf(q, sizeof q, "%s/q", root);
        p4_host_mkdir(q);
        snprintf(q, sizeof q, "%s/q/p4pc-crash.log", root);
        {
            FILE *f = p4_host_fopen(q, "wb");

            if (f != NULL) {
                fclose(f);
            }
        }
        snprintf(q, sizeof q, "%s/q", root);
        CHECK(p4report_crash_stamp(q) == 0);
    }

    /* a report */
    make_dir("modsdir");
    make_dir("modsdir/cool-mod");
    make_dir("modsdir/other-mod");
    make_dir("packsdir");
    make_dir("savedir");
    make_dir("savedir/card0");
    make_dir("savedir/card0/BASLUS-21782");
    path_of(mods, sizeof mods, "modsdir");
    path_of(packs, sizeof packs, "packsdir");
    path_of(saves, sizeof saves, "savedir");
    write_text("savedir/card0/BASLUS-21782/data.bin", "SAVEDATA-SECRET");
    write_text("Persona4.iso", "DISC-IMAGE-BYTES");
    write_text("p4pc.ini",
               "[game]\niso = /home/alice/Games/Persona 4.iso\n[golden]\nhca_key = 0xDEADBEEF\n[video]\nresolution = scale:2\n[mods]\nenabled = cool-mod\n");
    write_text("p4pc.prev.log", "previous run\n");
    write_text("p4pc.unclean.log",
               "p4pc: build 0123456789ab\np4diag: build: v0.1.5 | commit 0123\np4diag: os: Linux 6.1 x86_64\np4diag: cpu: Test CPU, 8 logical cores\n"
               "p4gl: GL 4.6 renderer \"NVIDIA GeForce RTX 4080\" vendor NVIDIA Corporation driver 555.1\np4diag: perf t=10s fps=30\n"
               "p4diag: settings: video fullscreen=0\nopened /home/alice/Games/Persona 4.iso as alice\nCRASH here\n");
    set_mtime("p4pc.unclean.log", base + 400);
    write_text("p4pc-crash.log", "p4pc: CRASH SIGSEGV at /home/alice/p4pc/p4pc\n");
    set_mtime("p4pc-crash.log", base + 450);
    big = malloc(3u << 20);
    memset(big, 'x', (3u << 20) - 1);
    big[(3u << 20) - 1] = '\n';
    memcpy(big + (3u << 20) - 40, "THE END OF THE BIG LOG\n", 23);
    write_file("p4pc.log", big, 3u << 20);
    free(big);

    CHECK(p4report_pending(root) && p4report_ack(root) == 0 && !p4report_pending(root));
    memset(&o, 0, sizeof o);
    o.profile_dir = root;
    o.mods_dir = mods;
    o.packs_dir = packs;
    o.save_dir = saves;
    o.version = "v0.1.5";
    o.build = "0123456789ab";
    o.now = base + 500;
    CHECK(p4report_create(&o, zip, sizeof zip, err, sizeof err) == 0);
    CHECK(strstr(zip, "crash-reports/p4pc-report-") != NULL && strstr(zip, ".zip") != NULL);
    CHECK(load_zip(zip) == 0);
    check_crcs();
    CHECK(item_count >= 6 && strcmp(items[0].name, "report.txt") == 0);
    {
        const Item *r = find_item("report.txt");

        CHECK(item_has(r, "version: v0.1.5") && item_has(r, "build: 0123456789ab"));
        CHECK(item_has(r, "https://github.com/Raikaru/Izanagi/issues"));
        CHECK(item_has(r, "p4diag: os: Linux 6.1 x86_64") && item_has(r, "p4diag: cpu: Test CPU"));
        CHECK(item_has(r, "NVIDIA GeForce RTX 4080") && item_has(r, "driver 555.1"));
        CHECK(!item_has(r, "perf t=10s") && !item_has(r, "CRASH here")); /* the facts, not the run */
        CHECK(item_has(r, "Saves: not included"));
    }
    CHECK(find_item("p4pc.log") != NULL && find_item("p4pc.prev.log") != NULL && find_item("p4pc.unclean.log") != NULL && find_item("p4pc-crash.log") != NULL);
    CHECK(item_has(find_item("p4pc.log"), "[the first ") && item_has(find_item("p4pc.log"), "THE END OF THE BIG LOG"));
    CHECK(find_item("p4pc.log")->size < (2u << 20) + 200 && find_item("p4pc.log")->size > (2u << 20) - 200);
    CHECK(item_has(find_item("p4pc.unclean.log"), "opened ~/Games/Persona 4.iso as <user>"));
    CHECK(item_has(find_item("p4pc-crash.log"), "CRASH SIGSEGV at ~/p4pc/p4pc"));
    {
        const Item *ini = find_item("p4pc.ini");

        CHECK(ini != NULL && item_has(ini, "resolution = scale:2") && item_has(ini, "enabled = cool-mod") && item_has(ini, "iso = (not exported)"));
        CHECK(item_has(ini, "hca_key = (not exported)"));
    }
    CHECK(item_has(find_item("mods.txt"), "  cool-mod\n") && item_has(find_item("mods.txt"), "  other-mod\n") && item_has(find_item("mods.txt"), "packs folder:\n  (none)"));
    CHECK(!any_item_has("DEADBEEF") && !any_item_has("/home/alice") && !any_item_has("DISC-IMAGE-BYTES") && !any_item_has("SAVEDATA-SECRET"));
    CHECK(find_item("Persona4.iso") == NULL && find_item("dumps/minidump.dmp") != NULL);
    for (int i = 0; i < item_count; i++) {
        CHECK(strstr(items[i].name, "saves/") != items[i].name && strstr(items[i].name, "..") == NULL && items[i].name[0] != '/');
    }
    CHECK(p4report_pending(root) == 0); /* creating does not acknowledge */
    set_mtime("p4pc.unclean.log", base + 900);
    CHECK(p4report_pending(root) == 1);

    /* the same second again: a second file, never an overwrite; and a report with the saves, because the player asked */
    o.include_saves = 1;
    CHECK(p4report_create(&o, zip2, sizeof zip2, err, sizeof err) == 0 && strcmp(zip, zip2) != 0);
    CHECK(load_zip(zip2) == 0);
    check_crcs();
    CHECK(find_item("saves/card0/BASLUS-21782/data.bin") != NULL && item_has(find_item("saves/card0/BASLUS-21782/data.bin"), "SAVEDATA-SECRET"));
    CHECK(item_has(find_item("report.txt"), "Saves: INCLUDED"));
    CHECK(!any_item_has("DISC-IMAGE-BYTES"));
    CHECK(load_zip(zip) == 0 && find_item("saves/card0/BASLUS-21782/data.bin") == NULL); /* the first one is untouched */
    path_of(p, sizeof p, "crash-reports");
    {
        char part[700];

        snprintf(part, sizeof part, "%s.part", zip);
        CHECK(p4_host_stat(part, &(P4HostStat){0}) != 0); /* no half-written file is left */
    }

    /* no logs at all: still a report with the facts that exist */
    {
        char empty[600];

        snprintf(empty, sizeof empty, "%s/emptyprofile", root);
        p4_host_mkdir(empty);
        memset(&o, 0, sizeof o);
        o.profile_dir = empty;
        o.now = base + 1000;
        CHECK(p4report_create(&o, zip, sizeof zip, err, sizeof err) == 0);
        CHECK(load_zip(zip) == 0 && find_item("report.txt") != NULL && find_item("mods.txt") != NULL && find_item("p4pc.log") == NULL);
        CHECK(item_has(find_item("report.txt"), "version: unknown") && item_has(find_item("report.txt"), "(no log header found)"));
    }

    /* a profile folder that is not there: an error in words, no crash, no file */
    memset(&o, 0, sizeof o);
    path_of(p, sizeof p, "no/such/folder");
    o.profile_dir = p;
    CHECK(p4report_create(&o, zip, sizeof zip, err, sizeof err) == -1 && err[0] != '\0');
    CHECK(p4report_create(NULL, zip, sizeof zip, err, sizeof err) == -1);
    o.profile_dir = NULL;
    CHECK(p4report_create(&o, zip, sizeof zip, err, sizeof err) == -1);

    free(zip_bytes);
    if (getenv("P4REPORT_TEST_KEEP") == NULL) { /* a developer can look at the zips with another unzipper */
        remove_tree(root);
    }
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("p4report_test: ok\n");
    return 0;
}
