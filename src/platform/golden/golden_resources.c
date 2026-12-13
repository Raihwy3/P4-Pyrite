/* Exact English/base CPK composition, bounded nested packs, frame publication. */
#include "p4pc/golden_resources.h"
#include "p4pc/content_digest.h"
#include "p4pc/frame_alarm_seam.h"
#include "p4pc/platform.h"
#include "p4pc/game_mode.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct P4GoldenResourceRequest {
    P4GoldenResources *owner;
    P4GoldenResourceIdentity identity;
    P4GoldenResourceRoute route;
    uint8_t *storage[2];
    const uint8_t *bytes[2];
    size_t size[2];
    unsigned references;
    int32_t alarm;
    int state;
};
static int fail(char *reason, size_t capacity, const char *message)
{
    if (reason && capacity) snprintf(reason, capacity, "%s", message);
    return -1;
}
static int unchanged(P4GoldenResources *s, unsigned index)
{
    P4OSFileIdentity now;
    return !p4_os_file_identity(s->archives[index].file, &now) && now.size == s->revisions[index].size &&
        !memcmp(now.tokens, s->revisions[index].tokens, sizeof now.tokens);
}
int p4_golden_resources_open(P4GoldenResources *s, const char *directory, char *reason, size_t capacity)
{
    static const char *const names[] = {"data_e.cpk", "data.cpk"};
    if (p4_game_mode() != P4_GAME_MODE_GOLDEN)
        return fail(reason, capacity, "Golden resource sources are dormant in PS2 mode");
    if (!s || !directory || !*directory || s->archives[0].file || s->archives[1].file || s->live_requests)
        return fail(reason, capacity, "invalid/already opened Golden resource source");
    for (unsigned n = 0; n < 2; ++n) {
        char path[1200];
        int length = snprintf(path, sizeof path, "%s/%s", directory, names[n]);
        if (length < 0 || (size_t)length >= sizeof path ||
            p4_golden_cpk_open(s->archives + n, path, reason, capacity) ||
            p4_os_file_identity(s->archives[n].file, s->revisions + n)) {
            p4_golden_resources_close(s);
            return fail(reason, capacity, "cannot open Golden resource CPKs");
        }
    }
    if (reason && capacity) reason[0] = 0;
    return 0;
}
int p4_golden_resources_close(P4GoldenResources *s)
{
    if (!s || s->live_requests) return -1;
    for (unsigned n = 0; n < 2; ++n) p4_golden_cpk_close(s->archives + n);
    memset(s, 0, sizeof *s);
    return 0;
}
static unsigned char lower(unsigned char c)
{ return c >= 'A' && c <= 'Z' ? (unsigned char)(c + ('a' - 'A')) : c; }
static int equal_name(const uint8_t *a, const char *b)
{
    size_t n = 0;
    while (a[n] && b[n]) {
        if (lower(a[n]) != lower((unsigned char)b[n])) return 0;
        ++n;
    }
    return a[n] == 0 && b[n] == 0;
}
/* The legacy bin_find stops at its first match. Resource admission validates
 * the whole named pack so a valid first child cannot hide a truncated tail. */
static int bin_member(const uint8_t *bin, size_t size, const char *name,
    const uint8_t **payload, size_t *payload_size)
{
    size_t offset = 0, found_size = 0;
    const uint8_t *found = NULL;
    while (offset < size && bin[offset]) {
        if (size - offset < 256) return -1;
        size_t n = 0;
        while (n < 252 && bin[offset + n]) {
            if (bin[offset + n] < 0x20 || bin[offset + n] > 0x7e) return -1;
            ++n;
        }
        if (!n || n == 252) return -1;
        for (size_t j = n; j < 252; ++j) if (bin[offset + j]) return -1;
        const uint8_t *length = bin + offset + 252;
        uint32_t count = length[0] | (uint32_t)length[1] << 8 |
            (uint32_t)length[2] << 16 | (uint32_t)length[3] << 24;
        if (count > size - offset - 256) return -1;
        if (equal_name(bin + offset, name)) {
            if (found) return -1;
            found = bin + offset + 256; found_size = count;
        }
        offset += 256u + count;
        size_t padding = (64u - (offset & 63u)) & 63u;
        if (padding > size - offset) return -1;
        offset += padding;
    }
    for (; offset < size; ++offset) if (bin[offset]) return -1;
    if (!found) return 1;
    *payload = found; *payload_size = found_size;
    return 0;
}
static int bin_parent(const char *name)
{
    size_t n = strlen(name);
    return n >= 4 && name[n - 4] == '.' && lower((unsigned char)name[n - 3]) == 'b' &&
        lower((unsigned char)name[n - 2]) == 'i' && lower((unsigned char)name[n - 1]) == 'n';
}
/* Success=0, exact member absent=1, malformed/revised/error=-1. A missing
 * nested English member may use the same full chain in base. Corrupt English
 * data never causes a fallback to unrelated bytes, names, or the base pack. */
static int read_chain(P4GoldenResources *s, unsigned archive, const char *chain,
    uint8_t **storage, const uint8_t **bytes, size_t *size, char *reason, size_t capacity)
{
    char key[768];
    if (strlen(chain) >= sizeof key || !unchanged(s, archive)) return -1;
    strcpy(key, chain);
    char *member = strstr(key, "::");
    if (member) { *member = 0; member += 2; }
    P4GoldenCpkEntry entry;
    int found = p4_golden_cpk_find(s->archives + archive, key, &entry);
    if (found) return found;
    if (p4_golden_cpk_read(s->archives + archive, &entry, storage, size, reason, capacity) ||
        !unchanged(s, archive)) { free(*storage); *storage = NULL; return -1; }
    *bytes = *storage;
    const char *parent = key;
    for (unsigned depth = 0; member; ++depth) {
        if (depth == 8 || !*member) goto malformed;
        char *next = strstr(member, "::");
        if (next) { *next = 0; next += 2; }
        const uint8_t *child;
        size_t child_size;
        int found_member = bin_parent(parent) ? bin_member(*bytes, *size, member, &child, &child_size) :
            p4_golden_pak2_find(*bytes, *size, member, &child, &child_size);
        if (found_member) {
            free(*storage); *storage = NULL; *bytes = NULL; *size = 0;
            return found_member;
        }
        *bytes = child; *size = child_size;
        if (child_size >= 8 && !memcmp(child, "CRILAYLA", 8)) {
            size_t plain_size = p4_golden_crilayla_size(child, child_size);
            uint8_t *plain = plain_size ? malloc(plain_size) : NULL;
            if (!plain || p4_golden_crilayla(child, child_size, plain, plain_size)) {
                free(plain); goto malformed;
            }
            free(*storage); *storage = plain; *bytes = plain; *size = plain_size;
        }
        parent = member;
        member = next;
    }
    return 0;
malformed:
    free(*storage); *storage = NULL; *bytes = NULL; *size = 0;
    return -1;
}
static uint32_t complete(int32_t alarm, void *arg)
{
    P4GoldenResourceRequest *r = arg;
    if (r->alarm == alarm) { r->alarm = 0; r->state = r->state < 0 ? -1 : 1; }
    return 0;
}
int p4_golden_resource_submit(P4GoldenResources *s, const P4GoldenResourceIdentity *identity,
    P4GoldenResourceRequest **out, char *reason, size_t capacity)
{
    if (!out) return -1;
    *out = NULL;
    if (p4_game_mode() != P4_GAME_MODE_GOLDEN || !s || !s->archives[0].file || !s->archives[1].file)
        return fail(reason, capacity, "Golden resource source is unavailable");
    P4GoldenResourceRoute route;
    int produced = p4_golden_resource_route(identity, &route, reason, capacity);
    if (produced) return produced;
    P4GoldenResourceRequest *r = calloc(1, sizeof *r);
    if (!r) return fail(reason, capacity, "cannot allocate Golden resource request");
    r->owner = s; r->identity = *identity; r->route = route; r->references = 1;
    const char *chains[] = {route.chain, route.companion};
    for (unsigned n = 0; n < 2 && *chains[n]; ++n) {
        unsigned archive = 0;
        int read = read_chain(s, 0, chains[n], r->storage + n, r->bytes + n, r->size + n, reason, capacity);
        if (read == 1) {
            archive = 1;
            read = read_chain(s, 1, chains[n], r->storage + n, r->bytes + n, r->size + n, reason, capacity);
        }
        if (read) {
            fprintf(stderr, "golden-resource-route:%s refused %s (missing/incompatible source)\n",
                p4_golden_resource_class_name(identity->resource_class), chains[n]);
            r->state = -1;
            break;
        }
        char hash[65];
        p4_content_digest(r->bytes[n], r->size[n], hash);
        fprintf(stderr, "golden-resource-route:%s %s::%s size=%zu sha256=%s\n",
            p4_golden_resource_class_name(identity->resource_class), archive ? "data.cpk" : "data_e.cpk",
            chains[n], r->size[n], hash);
    }
    r->alarm = p4pc_set_frame_boundary_alarm(complete, r);
    if (r->alarm < 0) {
        free(r->storage[0]); free(r->storage[1]); free(r);
        return fail(reason, capacity, "cannot schedule Golden resource publication");
    }
    ++s->live_requests;
    *out = r;
    return 0;
}
int p4_golden_resource_poll(const P4GoldenResourceRequest *r)
{ return !r ? -1 : r->alarm ? 0 : r->state; }
const uint8_t *p4_golden_resource_bytes(const P4GoldenResourceRequest *r, size_t *size)
{
    if (size) *size = r && p4_golden_resource_poll(r) == 1 ? r->size[0] : 0;
    return r && p4_golden_resource_poll(r) == 1 ? r->bytes[0] : NULL;
}
const uint8_t *p4_golden_resource_companion(const P4GoldenResourceRequest *r, size_t *size)
{
    if (size) *size = r && p4_golden_resource_poll(r) == 1 ? r->size[1] : 0;
    return r && p4_golden_resource_poll(r) == 1 ? r->bytes[1] : NULL;
}
const P4GoldenResourceIdentity *p4_golden_resource_identity(const P4GoldenResourceRequest *r)
{ return r ? &r->identity : NULL; }
const P4GoldenResourceRoute *p4_golden_resource_resolved(const P4GoldenResourceRequest *r)
{ return r ? &r->route : NULL; }
int p4_golden_resource_retain(P4GoldenResourceRequest *r)
{
    if (!r || r->references == UINT_MAX) return -1;
    ++r->references;
    return 0;
}
void p4_golden_resource_release(P4GoldenResourceRequest *r)
{
    if (!r || --r->references) return;
    if (r->alarm) p4pc_cancel_alarm(r->alarm);
    --r->owner->live_requests;
    free(r->storage[0]); free(r->storage[1]); free(r);
}
