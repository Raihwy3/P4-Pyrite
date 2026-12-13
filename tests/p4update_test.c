/* The update check (src/platform/diag/p4update.c): version parsing and comparison, the GitHub release JSON, the once-a-day schedule and its cache, the opt-out, and
 * the background request with a fake transport: an answer, a failure, being offline, a cancel. Nothing here connects to anything. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

#include <SDL3/SDL.h>

#include "../src/platform/config/p4cfg.h"
#include "../src/platform/diag/p4update.h"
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

static const char kRelease[] =
    "{\"url\":\"https://api.github.com/repos/Raikaru/Izanagi/releases/1\",\"html_url\":\"https://github.com/Raikaru/Izanagi/releases/tag/v0.1.6\","
    "\"id\":1,\"author\":{\"login\":\"x\",\"html_url\":\"https://github.com/x\",\"tag_name\":\"v9.9.9\"},\"node_id\":\"RE_1\",\"tag_name\":\"v0.1.6\","
    "\"target_commitish\":\"main\",\"name\":\"Izanagi v0.1.6\",\"draft\":false,\"prerelease\":false,\"assets\":[{\"name\":\"a.zip\",\"tag_name\":\"v8.8.8\"}],"
    "\"body\":\"Notes with \\\"quotes\\\" and a tag_name: v7.7.7 inside text\"}";

static int parse(const char *json, char *tag)
{
    return p4update_parse_release(json, strlen(json), tag, 32);
}

/* ---- the fake transport and clock ---- */

static int fetch_calls, fetch_result;
static const char *fetch_body;
static int fetch_block;
static int64_t fake_now;

static int fake_fetch(const char *url, char *body, size_t cap, size_t *len)
{
    fetch_calls++;
    *len = 0;
    CHECK(strcmp(url, P4UPDATE_API_URL) == 0);
    if (fetch_block) { /* a request that never answers: ends only by the cancel */
        while (!p4update_cancelled()) {
            SDL_Delay(2);
        }
        return -2;
    }
    if (fetch_result == 0 && fetch_body != NULL) {
        snprintf(body, cap, "%s", fetch_body);
        *len = strlen(body);
    }
    return fetch_result;
}

static int64_t clock_now(void)
{
    return fake_now;
}

static char root[300];

static void dir_for(const char *name, char *out, size_t cap)
{
    snprintf(out, cap, "%s/%s", root, name);
    p4_host_mkdir(out);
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

static void use_settings(const char *text)
{
    char path[600];
    FILE *f;

    snprintf(path, sizeof path, "%s/p4pc.ini", root);
    f = p4_host_fopen(path, "wb");
    CHECK(f != NULL);
    if (f != NULL) {
        fputs(text, f);
        fclose(f);
    }
    p4_os_setenv("P4PC_CONFIG", path, 1);
    p4cfg_clear();
    p4cfg_load();
}

int main(void)
{
    int v[3], w[3];
    char tag[32], dir[600];
    P4UpdateCache cache;
    P4UpdateInfo info;

    snprintf(root, sizeof root, "p4update_test_%d", (int)getpid());
    remove_tree(root);
    p4_host_mkdir(root);

    /* versions */
    CHECK(p4update_parse_version("v0.1.6", v) == 0 && v[0] == 0 && v[1] == 1 && v[2] == 6);
    CHECK(p4update_parse_version("0.1.6", v) == 0 && v[2] == 6);
    CHECK(p4update_parse_version("V12.34.56-rc1", v) == 0 && v[0] == 12 && v[1] == 34 && v[2] == 56);
    CHECK(p4update_parse_version("v0.2", v) == 0 && v[0] == 0 && v[1] == 2 && v[2] == 0);
    CHECK(p4update_parse_version("v1", v) != 0 && p4update_parse_version("", v) != 0 && p4update_parse_version(NULL, v) != 0);
    CHECK(p4update_parse_version("v1.2.3.4", v) != 0 && p4update_parse_version("vx.1.2", v) != 0 && p4update_parse_version("v1..2", v) != 0);
    CHECK(p4update_parse_version("v1.2.3x", v) != 0 && p4update_parse_version("v1.2.", v) != 0 && p4update_parse_version("v99999999.1.1", v) != 0);
    p4update_parse_version("v0.1.9", v);
    p4update_parse_version("v0.1.10", w);
    CHECK(p4update_compare(v, w) < 0 && p4update_compare(w, v) > 0 && p4update_compare(v, v) == 0);
    p4update_parse_version("v0.2.0", v);
    CHECK(p4update_compare(v, w) > 0);
    p4update_parse_version("v1.0.0", v);
    CHECK(p4update_compare(v, w) > 0);

    /* the release JSON */
    CHECK(parse(kRelease, tag) == 0 && strcmp(tag, "v0.1.6") == 0); /* the top-level key, not the author's or the asset's */
    CHECK(parse("{\"tag_name\":\"v0.1.7\",\"draft\":true,\"prerelease\":false}", tag) == 1 && strcmp(tag, "v0.1.7") == 0);
    CHECK(parse("{\"tag_name\":\"v0.1.7\",\"draft\":false,\"prerelease\":true}", tag) == 1);
    CHECK(parse("{ \"tag_name\" : \"v0.1.8\" , \"name\" : \"x\" }", tag) == 0 && strcmp(tag, "v0.1.8") == 0);
    CHECK(p4update_parse_release(kRelease, 190, tag, 32) == 0 || p4update_parse_release(kRelease, 190, tag, 32) == -1); /* cut off early: no crash */
    {
        const char *cut = strstr(kRelease, "\"target_commitish\"");

        CHECK(p4update_parse_release(kRelease, (size_t)(cut - kRelease), tag, 32) == 0 && strcmp(tag, "v0.1.6") == 0); /* cut after the tag: the tag is enough */
    }
    CHECK(parse("{\"tag_name\":\"nightly\"}", tag) == -1 && parse("{\"name\":\"x\"}", tag) == -1 && parse("[]", tag) == -1 && parse("", tag) == -1);
    CHECK(parse("{\"tag_name\":\"v0.1.6\\\"><script>\"}", tag) == -1 && parse("{\"tag_name\":\"v0.1.6 \"}", tag) == -1);
    CHECK(parse("{\"tag_name\":\"v0.1.6", tag) == -1 && parse("{\"message\":\"Not Found\",\"documentation_url\":\"x\"}", tag) == -1);
    CHECK(parse("{\"a\":{\"tag_name\":\"v5.0.0\"}}", tag) == -1 && parse("{\"a\":[\"tag_name\",\"v5.0.0\"]}", tag) == -1);
    CHECK(parse("{\"tag_name\":\"v0.1.12345678901234567890123456789012345\"}", tag) == -1);

    /* the schedule: a day after an answer, three hours after a failure, a stamp in the future is due */
    CHECK(p4update_due(0, 1, 1000000) == 1);
    CHECK(p4update_due(1000000, 1, 1000000 + 3600) == 0 && p4update_due(1000000, 1, 1000000 + 86399) == 0 && p4update_due(1000000, 1, 1000000 + 86400) == 1);
    CHECK(p4update_due(1000000, 0, 1000000 + 3600) == 0 && p4update_due(1000000, 0, 1000000 + 10800) == 1);
    CHECK(p4update_due(2000000, 1, 1000000) == 1);

    /* the cache */
    dir_for("cache", dir, sizeof dir);
    CHECK(p4update_cache_read(dir, &cache) != 0 && cache.checked == 0 && !cache.answered && cache.latest[0] == '\0');
    cache.checked = 1234567890;
    cache.answered = 1;
    snprintf(cache.latest, sizeof cache.latest, "v0.1.6");
    CHECK(p4update_cache_write(dir, &cache) == 0);
    memset(&cache, 0, sizeof cache);
    CHECK(p4update_cache_read(dir, &cache) == 0 && cache.checked == 1234567890 && cache.answered == 1 && strcmp(cache.latest, "v0.1.6") == 0);
    {
        char p[700];
        FILE *f;

        snprintf(p, sizeof p, "%s/%s", dir, P4UPDATE_CACHE);
        f = p4_host_fopen(p, "wb");
        fputs("checked=5\nok=1\nlatest=<script>\nlatest2=v9.9.9\n", f); /* a bad version is not kept */
        fclose(f);
        CHECK(p4update_cache_read(dir, &cache) == 0 && cache.checked == 5 && cache.latest[0] == '\0');
    }

    /* the check, with a fake transport and clock */
    p4update_set_fetch(fake_fetch);
    p4update_set_clock(clock_now);
    use_settings("[video]\nresolution = scale:1\n"); /* no [updates]: the default is on */
    CHECK(p4update_enabled() == 1);
    dir_for("run1", dir, sizeof dir);
    fake_now = 2000000000;
    fetch_calls = 0;
    fetch_result = 0;
    fetch_body = kRelease;
    p4update_init(dir, "v0.1.5");
    CHECK(p4update_wait(5000) == 1);
    p4update_get(&info);
    CHECK(fetch_calls == 1 && info.enabled && info.state == P4UPDATE_AVAILABLE && strcmp(info.latest, "v0.1.6") == 0 && !info.checking && !info.failed);
    CHECK(strcmp(info.url, "https://github.com/Raikaru/Izanagi/releases/tag/v0.1.6") == 0 && info.checked == fake_now);

    /* the next start within the day: no request, and the answer is still known (works offline) */
    fake_now += 3600;
    fetch_result = -1;
    p4update_init(dir, "v0.1.5");
    CHECK(p4update_wait(1000) == 1 && fetch_calls == 1);
    p4update_get(&info);
    CHECK(info.state == P4UPDATE_AVAILABLE && strcmp(info.latest, "v0.1.6") == 0 && !info.failed);

    /* a day later: asked again; offline: no answer, silently, the earlier answer stays, and it is not asked again for three hours */
    fake_now += 86400;
    p4update_init(dir, "v0.1.5");
    CHECK(p4update_wait(5000) == 1 && fetch_calls == 2);
    p4update_get(&info);
    CHECK(info.failed && info.state == P4UPDATE_AVAILABLE && info.checked == fake_now);
    fake_now += 3600;
    p4update_init(dir, "v0.1.5");
    CHECK(p4update_wait(1000) == 1 && fetch_calls == 2);
    fake_now += 7200;
    fetch_result = 0;
    fetch_body = "{\"tag_name\":\"v0.1.7\",\"draft\":false,\"prerelease\":false}";
    p4update_init(dir, "v0.1.5");
    CHECK(p4update_wait(5000) == 1 && fetch_calls == 3);
    p4update_get(&info);
    CHECK(!info.failed && info.state == P4UPDATE_AVAILABLE && strcmp(info.latest, "v0.1.7") == 0);

    /* a newer build than the release, or the same one, is not told about an update */
    p4update_init(dir, "v0.1.7");
    p4update_get(&info);
    CHECK(info.state == P4UPDATE_CURRENT && strcmp(info.latest, "v0.1.7") == 0);
    p4update_init(dir, "v0.2.0");
    p4update_get(&info);
    CHECK(info.state == P4UPDATE_CURRENT);

    /* a prerelease or a draft is never offered; the answer counts as an answer */
    dir_for("run2", dir, sizeof dir);
    fake_now += 86400 * 3;
    fetch_calls = 0;
    fetch_body = "{\"tag_name\":\"v0.3.0\",\"draft\":false,\"prerelease\":true}";
    p4update_init(dir, "v0.1.5");
    CHECK(p4update_wait(5000) == 1 && fetch_calls == 1);
    p4update_get(&info);
    CHECK(info.state == P4UPDATE_UNKNOWN && !info.failed && info.checked == fake_now);
    /* an error body (rate limit, not found) is no answer */
    dir_for("run3", dir, sizeof dir);
    fetch_calls = 0;
    fetch_body = "{\"message\":\"API rate limit exceeded\"}";
    p4update_init(dir, "v0.1.5");
    CHECK(p4update_wait(5000) == 1 && fetch_calls == 1);
    p4update_get(&info);
    CHECK(info.state == P4UPDATE_UNKNOWN && info.failed);

    /* an unknown build version never asks; Check now refuses */
    dir_for("run4", dir, sizeof dir);
    fetch_calls = 0;
    fetch_body = kRelease;
    p4update_init(dir, "");
    CHECK(p4update_wait(1000) == 1 && fetch_calls == 0 && p4update_check_now() == -1);
    p4update_init(dir, "not-a-version");
    CHECK(p4update_wait(1000) == 1 && fetch_calls == 0);
    p4update_get(&info);
    CHECK(info.state == P4UPDATE_UNKNOWN);

    /* the opt-out: no request at start, no verdict shown, and the setting round-trips through the file */
    use_settings("[updates]\ncheck = 0\n");
    CHECK(p4update_enabled() == 0);
    dir_for("run5", dir, sizeof dir);
    fetch_calls = 0;
    p4update_init(dir, "v0.1.5");
    CHECK(p4update_wait(1000) == 1 && fetch_calls == 0);
    p4update_get(&info);
    CHECK(!info.enabled && info.state == P4UPDATE_UNKNOWN);
    CHECK(p4update_check_now() == 0); /* the player asked: an explicit request is allowed */
    CHECK(p4update_wait(5000) == 1 && fetch_calls == 1);
    p4update_get(&info);
    CHECK(info.state == P4UPDATE_UNKNOWN); /* still off: nothing is shown */
    CHECK(p4update_set_enabled(1) == 0 && p4update_enabled() == 1);
    p4update_get(&info);
    CHECK(info.enabled && info.state == P4UPDATE_AVAILABLE);
    CHECK(p4update_set_enabled(0) == 0 && p4update_enabled() == 0);
    p4cfg_clear();
    p4cfg_load();
    CHECK(p4update_enabled() == 0); /* it was written to the file */
    p4_os_setenv("P4PC_UPDATE_CHECK", "1", 1);
    p4cfg_clear();
    p4cfg_load();
    CHECK(p4update_enabled() == 1); /* the environment wins */
    p4_os_setenv("P4PC_UPDATE_CHECK", "0", 1);
    CHECK(p4update_enabled() == 0);
    p4_os_setenv("P4PC_UPDATE_CHECK", "", 1);
    use_settings("");

    /* a cancel: the request ends at once, writes nothing, and the next start asks again */
    dir_for("run6", dir, sizeof dir);
    fetch_calls = 0;
    fetch_block = 1;
    fake_now += 86400 * 3;
    p4update_init(dir, "v0.1.5");
    CHECK(p4update_wait(0) == 0); /* running */
    p4update_get(&info);
    CHECK(info.checking);
    CHECK(p4update_check_now() == -1); /* one at a time */
    p4update_cancel();
    CHECK(p4update_wait(2000) == 1);
    p4update_get(&info);
    CHECK(!info.checking && info.checked == 0 && info.state == P4UPDATE_UNKNOWN);
    {
        char p[700];

        snprintf(p, sizeof p, "%s/%s", dir, P4UPDATE_CACHE);
        CHECK(p4_host_stat(p, &(P4HostStat){0}) != 0);
    }
    fetch_block = 0;
    fetch_body = kRelease;
    p4update_init(dir, "v0.1.5");
    CHECK(p4update_wait(5000) == 1 && fetch_calls == 2);
    p4update_get(&info);
    CHECK(info.state == P4UPDATE_AVAILABLE);

    p4update_set_fetch(NULL);
    p4update_set_clock(NULL);
    if (getenv("P4UPDATE_TEST_KEEP") == NULL) {
        remove_tree(root);
    }
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("p4update_test: ok\n");
    return 0;
}
