/* Read-only Golden archive source; no game bytes are distributed with the port. */
#define _POSIX_C_SOURCE 200809L
#include "golden_cpk_vfs.h"
#include "golden_bf_scan.h"
#include "golden_gate.h"
#include "golden_effpack.h"
#include "golden_cmm_pack.h"
#include "golden_ps2_packs.h"
#include "golden_bustup.h"
#include "golden_bgm.h"
#include "p4pc/golden_audio.h"
#include "p4pc/golden_source.h"
#include "p4pc/content_digest.h"
#include "p4pc/os.h"
#include "../files/vfs.h"
#include "../config/p4cfg.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ARCHIVES 4
#define CACHE_SLOTS 8
#define CACHE_BYTES (64u << 20)
#define KEY_CAP 1024

typedef struct Archive { P4GoldenCpk cpk; P4OSFileIdentity identity; const char *name; } Archive;
typedef struct Cached {
    Archive *archive;
    P4GoldenCpkEntry entry;
    unsigned char *bytes;
    size_t size, refs;
    unsigned long long age;
} Cached;
typedef struct GoldenVfs { Archive archives[ARCHIVES]; Cached cache[CACHE_SLOTS]; size_t cache_bytes; unsigned long long clock; } GoldenVfs;
typedef struct OpenFile {
    Archive *archive;
    P4GoldenCpkEntry entry;
    Cached *cache;
    unsigned char *owned;
    const unsigned char *data;
    size_t size;
} OpenFile;
static GoldenVfs source;
static P4GoldenVfsBfPresent bf_present;
static void *bf_context;
static P4GoldenVfsBgmBuilder bgm_builder;
void p4_golden_cpk_vfs_set_bgm_builder(P4GoldenVfsBgmBuilder builder) { bgm_builder = builder; }
static uint32_t (*heap_probe)(uint32_t *capacity);
void p4_golden_cpk_vfs_set_heap_probe(uint32_t (*probe)(uint32_t *capacity)) { heap_probe = probe; }
void p4_golden_cpk_vfs_set_bf_presence(P4GoldenVfsBfPresent present, void *context)
{
    bf_present = present; bf_context = context;
}

static int same_file(Archive *archive)
{
    P4OSFileIdentity now;
    return !p4_os_file_identity(archive->cpk.file, &now) && now.size == archive->identity.size &&
           !memcmp(now.tokens, archive->identity.tokens, sizeof now.tokens);
}
static int read_raw(Archive *archive, uint64_t offset, void *bytes, size_t size)
{
    if (!same_file(archive) || offset > archive->identity.size || size > archive->identity.size - offset)
        return -1;
#if defined(_WIN32)
    if (offset > INT64_MAX || _fseeki64(archive->cpk.file, (__int64)offset, SEEK_SET)) return -1;
#else
    if (offset > INT64_MAX || fseeko(archive->cpk.file, (off_t)offset, SEEK_SET)) return -1;
#endif
    if (size && fread(bytes, 1, size, archive->cpk.file) != size) return -1;
    return same_file(archive) ? 0 : -1;
}
static void evict(Cached *item)
{
    source.cache_bytes -= item->size;
    free(item->bytes);
    memset(item, 0, sizeof *item);
}
static Cached *cache_get(Archive *archive, const P4GoldenCpkEntry *entry)
{
    for (size_t i = 0; i < CACHE_SLOTS; ++i) {
        Cached *item = &source.cache[i];
        if (item->bytes && item->archive == archive && item->entry.offset == entry->offset &&
            item->entry.size == entry->size && item->entry.extract == entry->extract) {
            item->refs++; item->age = ++source.clock; return item;
        }
    }
    return NULL;
}
static Cached *cache_put(Archive *archive, const P4GoldenCpkEntry *entry, unsigned char *bytes, size_t size)
{
    if (size > CACHE_BYTES) return NULL;
    while (1) {
        Cached *empty = NULL, *oldest = NULL;
        for (size_t i = 0; i < CACHE_SLOTS; ++i) {
            Cached *item = &source.cache[i];
            if (!item->bytes) empty = item;
            else if (!item->refs && (!oldest || item->age < oldest->age)) oldest = item;
        }
        if (empty && size <= CACHE_BYTES - source.cache_bytes) {
            *empty = (Cached){archive, *entry, bytes, size, 1, ++source.clock};
            source.cache_bytes += size;
            return empty;
        }
        if (!oldest) return NULL;
        evict(oldest);
    }
}
static int load(Archive *archive, const P4GoldenCpkEntry *entry, OpenFile *file)
{
    char reason[160];
    size_t size;
    unsigned char *bytes;
    if (!same_file(archive) || entry->offset > archive->identity.size ||
        entry->size > archive->identity.size - entry->offset) return -1;
    file->archive = archive; file->entry = *entry; file->size = entry->extract;
    if (entry->size == entry->extract) return 0;
    file->cache = cache_get(archive, entry);
    if (file->cache) { file->data = file->cache->bytes; return 0; }
    if (p4_golden_cpk_read(&archive->cpk, entry, &bytes, &size, reason, sizeof reason)) return -1;
    if (!same_file(archive)) { free(bytes); return -1; }
    file->cache = cache_put(archive, entry, bytes, size);
    if (!file->cache) file->owned = bytes;
    file->data = bytes;
    return 0;
}
static void release_file(void *user, void *handle)
{
    OpenFile *file = handle; (void)user;
    if (file->cache) --file->cache->refs;
    free(file->owned); free(file);
}
static int read_file(void *user, void *handle, size_t offset, void *bytes, size_t size)
{
    OpenFile *file = handle; (void)user;
    if (offset > file->size || size > file->size - offset || !same_file(file->archive)) return -1;
    if (file->data) { if (size) memcpy(bytes, file->data + offset, size); return 0; }
    return read_raw(file->archive, file->entry.offset + offset, bytes, size);
}
static int digest_file(OpenFile *file, char hex[65])
{
    /* The caller can be a guest coroutine (a 64 KiB stack: a 64 KiB local array here overflowed it into the guard page when a sound task opened a file),
     * so the read buffer is on the heap, with a small stack buffer as the fallback. */
    unsigned char small[1024], *buffer = malloc(65536);
    size_t capacity = buffer ? 65536 : sizeof small;
    P4ContentDigest digest;
    int result = 0;
    if (!buffer) buffer = small;
    p4_content_digest_begin(&digest);
    for (size_t offset = 0; offset < file->size;) {
        size_t size = file->size - offset;
        if (size > capacity) size = capacity;
        if (read_file(NULL, file, offset, buffer, size)) { result = -1; break; }
        p4_content_digest_update(&digest, buffer, size); offset += size;
    }
    if (buffer != small) free(buffer);
    if (result) return -1;
    p4_content_digest_end(&digest, hex);
    return 0;
}
static const char *strip_label(const char *path)
{
    static const char *const labels[] = {"DATA/", "BTL/", "BGM/", "ENV/", "ZZZZZ/"};
    for (size_t i = 0; i < sizeof labels / sizeof labels[0]; ++i) {
        size_t n = strlen(labels[i]);
        if (!strncmp(path, labels[i], n)) return path + n;
    }
    return path;
}
static int find(Archive *archive, const char *key, P4GoldenCpkEntry *entry, size_t *prefix)
{
    char path[KEY_CAP];
    size_t n = strlen(key);
    if (n >= sizeof path) return -1;
    memcpy(path, key, n + 1);
    for (;;) {
        int result = p4_golden_cpk_find(&archive->cpk, path, entry);
        if (result <= 0) { *prefix = strlen(path); return result; }
        char *slash = strrchr(path, '/');
        if (!slash) return 1;
        *slash = '\0';
    }
}
static int nested(OpenFile *file, const char *path)
{
    if (!file->data) {
        if (file->size > SIZE_MAX - 1) return -1;
        file->owned = malloc(file->size ? file->size : 1);
        if (!file->owned || read_raw(file->archive, file->entry.offset, file->owned, file->size)) return -1;
        file->data = file->owned;
    }
    while (*path) {
        const uint8_t *child = NULL;
        size_t child_size = 0, consumed;
        char candidate[KEY_CAP];
        if (strlen(path) >= sizeof candidate) return -1;
        strcpy(candidate, path);
        for (;;) {
            int a = p4_golden_bin_find(file->data, file->size, candidate, &child, &child_size);
            int b = a == 0 ? 1 : p4_golden_pak2_find(file->data, file->size, candidate, &child, &child_size);
            if (a == 0 || b == 0) break;
            char *slash = strrchr(candidate, '/');
            if (!slash) return -1;
            *slash = '\0';
        }
        consumed = strlen(candidate);
        file->data = child; file->size = child_size;
        if (child_size >= 8 && !memcmp(child, "CRILAYLA", 8)) {
            size_t plain_size = p4_golden_crilayla_size(child, child_size);
            unsigned char *plain = plain_size ? malloc(plain_size) : NULL;
            if (!plain || p4_golden_crilayla(child, child_size, plain, plain_size)) { free(plain); return -1; }
            free(file->owned); file->owned = plain;
            if (file->cache) { --file->cache->refs; file->cache = NULL; }
            file->data = plain; file->size = plain_size;
        }
        path += consumed;
        if (*path == '/') ++path;
    }
    return 0;
}
/* Gated refusals (G-D1). Residual asset families have no native Golden reader yet; the PS2 readers would
 * misparse Golden bytes, so the request is refused by name. A debug build may name families to pass through
 * (P4PC_GOLDEN_FAMILY_PASS=SPR,ENV): a labelled diagnostic deviation, never available in release builds. */
static const char *const residual_families[] = {"SPR", "ENV", "FBN", "HBN", "MAP", "FLD", "CMR", "PM1", "PM2", "PM3", "PLG", "CTB"};
static int extension_is(const char *key, const char *ext)
{
    const char *name = strrchr(key, '/'), *dot;
    name = name ? name + 1 : key;
    dot = strrchr(name, '.');
    if (!dot) return 0;
    for (++dot; *dot && *ext; ++dot, ++ext) {
        char c = *dot >= 'a' && *dot <= 'z' ? (char)(*dot - 'a' + 'A') : *dot;
        if (c != *ext) return 0;
    }
    return !*dot && !*ext;
}
static int family_passes(const char *family)
{
#ifndef NDEBUG
    const char *list = getenv("P4PC_GOLDEN_FAMILY_PASS");
    size_t n = strlen(family);
    for (; list && *list; ) {
        const char *end = strchr(list, ',');
        size_t len = end ? (size_t)(end - list) : strlen(list);
        if (len == n && !strncmp(list, family, n)) return 1;
        list = end ? end + 1 : list + len;
    }
#else
    (void)family;
#endif
    return 0;
}
/* Debug builds only: let a script with unimplemented Golden-only commands load; the interpreter stops by name when
 * (and only when) it executes one (p4_golden_bf_field_missing). Release builds keep the whole-script refusal. */
static int bf_runtime_gate(void)
{
#ifndef NDEBUG
    const char *setting = getenv("P4PC_GOLDEN_BF_RUNTIME_GATE");
    return setting && *setting && strcmp(setting, "0");
#else
    return 0;
#endif
}
typedef struct BfProbe { const char *key; } BfProbe;
static int bf_provider_present(void *context, unsigned group, unsigned index)
{
    const BfProbe *probe = context;
    return bf_present && bf_present(bf_context, probe->key, group, index);
}
/* Returns 1 when the opened object must be refused, with the reason logged once per key. */
static int gate_refuses(OpenFile *file, const char *key)
{
    for (size_t i = 0; i < sizeof residual_families / sizeof residual_families[0]; ++i) {
        if (!extension_is(key, residual_families[i])) continue;
        if (family_passes(residual_families[i])) {
            p4_golden_gate_log("labelled diagnostic family pass-through", key, "P4PC_GOLDEN_FAMILY_PASS, debug build only");
            return 0;
        }
        p4_golden_gate_log(P4_GOLDEN_GATE_ASSET, key, "no native Golden reader for this family yet");
        return 1;
    }
    if (extension_is(key, "BF")) {
        unsigned char *copy = NULL;
        const unsigned char *bytes = file->data;
        P4GoldenBfScan scan;
        char detail[160];
        int result;
        if (!bytes) {
            if (file->size > (16u << 20) || !(copy = malloc(file->size ? file->size : 1)) ||
                read_file(NULL, file, 0, copy, file->size)) {
                free(copy);
                p4_golden_gate_log(P4_GOLDEN_GATE_BF, key, "script bytes could not be read for the compatibility scan");
                return 1;
            }
            bytes = copy;
        }
        BfProbe probe = {key};
        result = p4_golden_bf_scan(bytes, file->size, bf_provider_present, &probe, &scan);
        free(copy);
        if (result) {
            p4_golden_gate_log(P4_GOLDEN_GATE_FEATURE, key, "malformed or non-FLW0 script framing");
            return 1;
        }
        if (scan.missing_commands) {
            snprintf(detail, sizeof detail, "%u of %u command calls are not implemented; first command %d at word %u",
                     (unsigned)scan.missing_commands, (unsigned)scan.commands, (int)scan.first_missing_command,
                     (unsigned)scan.first_missing_pc);
            if (bf_runtime_gate()) {
                p4_golden_gate_log("labelled diagnostic: script loaded with unimplemented BF commands, stops by name at the first one executed (P4PC_GOLDEN_BF_RUNTIME_GATE, debug build only)", key, detail);
            } else {
                p4_golden_gate_log(P4_GOLDEN_GATE_BF, key, detail);
                return 1;
            }
        }
        if (scan.bad_opcodes) {
            snprintf(detail, sizeof detail, "%u instructions use a non-PS2 opcode; first opcode %u",
                     (unsigned)scan.bad_opcodes, (unsigned)scan.first_bad_opcode);
            p4_golden_gate_log(P4_GOLDEN_GATE_FEATURE, key, detail);
            return 1;
        }
    }
    return 0;
}
/* The PS2 engine mounts each volume from "<volume>.CVM" and asks whether that image is on the disc. Golden has no
 * images: the volumes are the label directories this VFS lists, so the image names answer as an empty file. */
static int volume_image(const char *key)
{
    static const char *const names[] = {"DATA.CVM", "BTL.CVM", "BGM.CVM", "ENV.CVM"};
    for (size_t i = 0; i < sizeof names / sizeof names[0]; ++i) {
        const char *a = key, *b = names[i];
        while (*a && *b && (*a >= 'a' && *a <= 'z' ? *a - 32 : *a) == *b) { ++a; ++b; }
        if (!*a && !*b) return 1;
    }
    return 0;
}
/* sdkDbprt (the PS2 debug text grid) loads FONT/SIZE12/F11_001.TMX at boot and waits for it. Golden ships no such
 * atlas (its debug font is a proportional 512x512 bitmap font in sysdat, another layout). The grid is a developer
 * facility that retail never draws, so Golden mode answers with a transparent 256x256 4-bit TMX0 of the layout the
 * grid reads: the debug text stays invisible instead of the boot waiting for a file that cannot exist. Generated
 * from the TMX0 structure, no PS2 bytes. Recorded as a deviation in docs/golden_mode/golden-deviations.md. */
static int upper_equals(const char *key, const char *want)
{
    for (; *key && *want; ++key, ++want)
        if ((*key >= 'a' && *key <= 'z' ? *key - 32 : *key) != *want) return 0;
    return !*key && !*want;
}
#define DEBUG_ATLAS_NAME "FONT/SIZE12/F11_001.TMX"
#define DEBUG_ATLAS_SIZE 0x8080u
/* Fully transparent 256x256 4-bit TMX0 (palette of 16 transparent entries, zero pixels), 32,896 bytes like the PS2 files:
 * the sdkDbprt debug atlas, and CORSOL_08.TMX, the PS2 battle advantage panel raster (Golden draws that panel from untextured
 * geometry and its common sprites; corsol-08-advantage-panel-golden-vs-ps2.md: stage-A placeholder, draws nothing). */
static const char *transparent_tmx(const char *key)
{
    static const char *const names[] = {DEBUG_ATLAS_NAME, "BATTLE/PANEL/CORSOL_08.TMX"};
    for (size_t i = 0; i < sizeof names / sizeof names[0]; ++i)
        if (upper_equals(key, names[i])) return names[i];
    return NULL;
}
static void debug_atlas_bytes(unsigned char *bytes)
{
    memset(bytes, 0, DEBUG_ATLAS_SIZE);
    bytes[0] = 2;                            /* TMX file id */
    bytes[4] = DEBUG_ATLAS_SIZE & 0xFF; bytes[5] = DEBUG_ATLAS_SIZE >> 8;
    memcpy(bytes + 8, "TMX0", 4);
    bytes[0x10] = 1;                         /* one palette */
    bytes[0x11] = 0;                         /* RGBA32 palette, every entry alpha 0 */
    bytes[0x13] = 1; bytes[0x15] = 1;        /* width 256, height 256 */
    bytes[0x16] = 0x14;                      /* 4-bit indexed */
    bytes[0x1B] = 0xFF;
}
/* The effect directory (VOL \EFFECT\): both resource roles are served from Golden's startup pack init_free.bin
 * (docs/golden_mode/specs/re/l1-directory-resource-routes.md, 'effects'). EFFPACK.BIN is rebuilt into the PS2 archive container
 * the effect init reads (golden_effpack.c, effect-pack-golden-vs-ps2.md); Z0.TMX is the same texture byte for byte. */
typedef enum { ROUTE_NONE = 0, ROUTE_EFFPACK, ROUTE_AS_IS, ROUTE_CMM, ROUTE_ICON, ROUTE_FNT, ROUTE_DATMSG, ROUTE_PANEL, ROUTE_PANEL_OP,
                ROUTE_PSMODEL, ROUTE_ITEMTBL, ROUTE_COMMUNITY, ROUTE_FISHING, ROUTE_FILTER, ROUTE_BTLEFF,
                ROUTE_TITLE, ROUTE_FLD_SMAP, ROUTE_FLD_EFFECT, ROUTE_LMAP, ROUTE_COMUTBL, ROUTE_ENEMY, ROUTE_DUNGEON, ROUTE_SPR_PASS, ROUTE_FIELD_P00, ROUTE_FIELD_P01, ROUTE_PM, ROUTE_MAP_PASS, ROUTE_TRAEST, ROUTE_PAC, ROUTE_SKILL_SE } Route;
/* True when an archive of the install holds `key` (the pack names of the field route). */
static int arc_exists(const char *key)
{
    for (size_t i = 0; i < ARCHIVES; ++i) {
        P4GoldenCpkEntry entry;
        size_t prefix = 0;
        if (source.archives[i].cpk.file && !find(&source.archives[i], key, &entry, &prefix) && !key[prefix]) return 1;
    }
    return 0;
}
/* The Golden pack that holds the members of the PS2 pack FNNN_MMM (golden_arc_for_ps2_p00 of the field-route reference): the exact id; the dungeon floors 40..49, which Golden merged into
 * one pack per floor with minor 000 (the union of the PS2 minors, same member names); a minor Golden dropped (f067_003) falls back to the nearest lower minor of its major
 * (majors 60 and up). When nothing exists the exact name is returned and the open is refused by name. */
static void field_arc_for_ps2(unsigned major, unsigned minor, char *out, size_t capacity)
{
    snprintf(out, capacity, "field/pack/fd%03u_%03u.arc", major, minor);
    if (arc_exists(out)) return;
    if (major >= 40 && major <= 49) {
        char merged[64];
        snprintf(merged, sizeof merged, "field/pack/fd%03u_000.arc", major);
        if (arc_exists(merged)) snprintf(out, capacity, "%s", merged);
        return;
    }
    if (major >= 60)
        for (int m = (int)minor - 1; m >= 0; --m) {
            char lower[64];
            snprintf(lower, sizeof lower, "field/pack/fd%03u_%03d.arc", major, m);
            if (arc_exists(lower)) { snprintf(out, capacity, "%s", lower); return; }
        }
}
static unsigned route_major, route_minor;
static int route_pm_kind;
static char route_name[64];
static Route effect_route(const char *key, const char **golden)
{
    if (upper_equals(key, "EFFECT/EFFPACK.BIN")) { *golden = "init_free.bin/system/effect/effpack.bin"; return ROUTE_EFFPACK; }
    if (upper_equals(key, "EFFECT/Z0.TMX")) { *golden = "init_free.bin/battle/effect/z0.tmx"; return ROUTE_AS_IS; }
    /* BTL:BATTLE/EFFECT/SHADOW_S.BED: the PS2 only keeps the pointer at boot (shadow-s-bed-golden-vs-ps2.md); the effect itself is
     * re-authored in Golden and needs effpack slots 0/6/8/9/21. */
    if (upper_equals(key, "BATTLE/EFFECT/SHADOW_S.BED")) { *golden = "init_free.bin/battle/effect/SHADOW_S.BED"; return ROUTE_AS_IS; }
    /* EVENT/CMM.BIN: the community tables, rebuilt as a PS2 archive of the first 28 members with four adapted tables. */
    if (upper_equals(key, "EVENT/CMM.BIN")) { *golden = "init.bin/event/cmm.bin"; return ROUTE_CMM; }
    /* The other boot-time files of the PS2 init chain that Golden keeps as members of init.bin (specs: event-icon-bin, npc-def-dat,
     * font0-fnt, init-bin-members, btlpanel-bin). EVENT/NPC_DEF.DAT and FIELD/F_ICON01..03.EPL are served as is. */
    if (upper_equals(key, "EVENT/ICON.BIN")) { *golden = "init.bin/event/icon.bin"; return ROUTE_ICON; }
    /* The field transition effect (escape, and the field-to-battle start: FldRc_CreateTransitionTask): Golden's own file is another effect set (kind 5 first part, 20 parts, 52,224 bytes against the PS2's 58,496), so
     * the transition task gets the empty effect of the PS2 shape; its 50-frame timing, fade and sound still run. */
    if (upper_equals(key, "FIELD/TRAEST.EPL")) { *golden = "field/traest.epl"; return ROUTE_TRAEST; }
    if (upper_equals(key, "EVENT/NPC_DEF.DAT")) { *golden = "init.bin/event/npc_def.dat"; return ROUTE_AS_IS; }
    if (upper_equals(key, "FONT/FONT0.FNT")) { *golden = "init.bin/system/font/font0.fnt"; return ROUTE_FNT; }
    if (upper_equals(key, "HELP/DATMSG.PAK")) { *golden = "init.bin/init/datMsg.pak"; return ROUTE_DATMSG; }
    if (upper_equals(key, "FIELD/F_ICON01.EPL")) { *golden = "init.bin/field/F_ICON01.EPL"; return ROUTE_AS_IS; }
    if (upper_equals(key, "FIELD/F_ICON02.EPL")) { *golden = "init.bin/field/F_ICON02.EPL"; return ROUTE_AS_IS; }
    if (upper_equals(key, "FIELD/F_ICON03.EPL")) { *golden = "init.bin/field/F_ICON03.EPL"; return ROUTE_AS_IS; }
    if (upper_equals(key, "BATTLE/PANEL/BTLPANEL.BIN")) { *golden = "battle/panel/btlpanel.bin"; return ROUTE_PANEL; }
    if (upper_equals(key, "BATTLE/PANEL/BTLPNLOP.BIN")) { *golden = "battle/panel/btlpnlop.bin"; return ROUTE_PANEL_OP; }
    /* The second wave (specs ps-model-bin, itemtbl-bin, community-bin, fishing-bin, filter-fld, boot-chain name table). */
    if (upper_equals(key, "FACILITY/PS_MODEL.BIN")) { *golden = "facility/cmbroot.arc/ps_model.bin"; return ROUTE_PSMODEL; }
    if (upper_equals(key, "INIT/ITEMTBL.BIN")) { *golden = "init_free.bin/init/itemtbl.bin"; return ROUTE_ITEMTBL; }
    if (upper_equals(key, "EVENT_DATA/COMMUNITY.BIN")) { *golden = "event_data/community.bin"; return ROUTE_COMMUNITY; }
    if (upper_equals(key, "EVENT/FISHING.BIN")) { *golden = "event/fishing.bin"; return ROUTE_FISHING; }
    if (upper_equals(key, "BATTLE/EFFECT/BTLEFF.BIN")) { *golden = "battle/btleff.bin"; return ROUTE_BTLEFF; }
    /* FIELD/BASE.RMD: the field base model the field data task builds from memory (k_fldData); Golden's own field/base.AMD is served
     * as is and the memory-pair seam (golden_model_game.c) recognizes the identical bytes and builds the native model. */
    if (upper_equals(key, "FIELD/BASE.RMD")) { *golden = "init_free.bin/field/base.AMD"; return ROUTE_AS_IS; }
    /* The third wave (fld-data-task, title-bin, minimap-spr, boot-chain-survey-b10 specs). */
    if (upper_equals(key, "TITLE/TITLE.BIN")) { *golden = "title/title.bin"; return ROUTE_TITLE; }
    if (upper_equals(key, "FIELD/FLD_SMAP.BIN")) { *golden = "init_free.bin/field/fld_smap.bin"; return ROUTE_FLD_SMAP; }
    if (upper_equals(key, "FIELD/FLD_EFFECT.BIN")) { *golden = "field/fld_effect.bin"; return ROUTE_FLD_EFFECT; }
    if (upper_equals(key, "FIELD/TABLE/COMUTBL.BIN")) { *golden = "init_free.bin/field/table/comutbl.bin"; return ROUTE_COMUTBL; }
    if (upper_equals(key, "FIELD/TABLE/ENEMY.BIN")) { *golden = "init_free.bin/field/table/enemy.bin"; return ROUTE_ENEMY; }
    if (upper_equals(key, "FIELD/TABLE/DUNGEON.BIN")) { *golden = "init_free.bin/field/table/dungeon.bin"; return ROUTE_DUNGEON; }
    if (upper_equals(key, "MODEL/FIELD/KASA_TOUMEI.RMD")) { *golden = "model/field/kasa_toumei.amd"; return ROUTE_AS_IS; }   /* the transparent umbrella: the same asset, Golden's model format */
    if (upper_equals(key, "SMAP/FLD_MAP_01.SPR")) { *golden = "init_free.bin/smap/fld_map_01.spr"; return ROUTE_SPR_PASS; }
    {
        /* FLD_LMAPk.BIN <- l_map_0(k-1).arc, measured by art similarity (boot-chain-survey-b10) */
        static const struct { const char *ps2, *golden; } lmaps[] = {
            {"FIELD/FLD_LMAP2.BIN", "field/lmap_spr/l_map_01.arc"}, {"FIELD/FLD_LMAP3.BIN", "field/lmap_spr/l_map_02.arc"},
            {"FIELD/FLD_LMAP4.BIN", "field/lmap_spr/l_map_03.arc"}, {"FIELD/FLD_LMAP5.BIN", "field/lmap_spr/l_map_04.arc"},
            {"FIELD/FLD_LMAP6.BIN", "field/lmap_spr/l_map_05.arc"}, {"FIELD/FLD_LMAP7.BIN", "field/lmap_spr/l_map_06.arc"}};
        for (size_t k = 0; k < sizeof lmaps / sizeof lmaps[0]; ++k)
            if (upper_equals(key, lmaps[k].ps2)) { *golden = lmaps[k].golden; return ROUTE_LMAP; }
    }
    /* The field and support scripts are init_free.bin members (the field script family; BF compatibility scan applies as for every script). */
    if (upper_equals(key, "FIELD/SCRIPT/FIELD.BF")) { *golden = "init_free.bin/field/script/field.bf"; return ROUTE_AS_IS; }
    if (upper_equals(key, "FIELD/SCRIPT/SUPPORT.BF")) { *golden = "init_free.bin/field/script/support.bf"; return ROUTE_AS_IS; }
    if (upper_equals(key, "FIELD/FILTER.FLD")) { *golden = "init_free.bin/field/FILTER.FLD"; return ROUTE_FILTER; }
    /* The PS2 movie table names movies Golden does not have (movies-golden-vs-ps2.md): the PS2's second opening P4CTOP2 plays Golden's only other opening P4CTOP3, and the
     * staff roll P4SR plays Golden's P4CT042; the English variants follow. Same-name movies (P4CTOP1, P4CT0nn) need no route: the movie player asks by name. */
    static const struct { const char *ps2, *golden; } movie_alias[] = {
        {"MOVIE/P4CTOP2.USM", "data/movie/P4CTOP3.usm"}, {"MOVIE/P4CTOP2_E.USM", "data/movie/P4CTOP3_E.usm"},
        {"MOVIE/P4SR.USM", "data/movie/P4CT042.usm"}, {"MOVIE/P4SR_E.USM", "data/movie/P4CT042_E.usm"}};
    for (size_t i = 0; i < sizeof movie_alias / sizeof movie_alias[0]; ++i)
        if (upper_equals(key, movie_alias[i].ps2) || (!strncmp(key, "DATA/", 5) && upper_equals(key + 5, movie_alias[i].ps2)) || (!strncmp(key, "data/", 5) && upper_equals(key + 5, movie_alias[i].ps2))) {
            *golden = movie_alias[i].golden; return ROUTE_AS_IS;
        }
    {
        /* The eight Golden title characters (title/title.bin fc00N_title01.AMD == tc0N.RMD): never requested by the PS2, named so the model-memory seam can prove that the title
         * archive's member memory is that file (golden_model_game.c qualified sources). */
        static char title_key[64];
        if (strlen(key) == 20 && !strncmp(key, "TITLE/MODEL/TC0", 15) && key[15] >= '1' && key[15] <= '8' && upper_equals(key + 16, ".RMD")) {
            snprintf(title_key, sizeof title_key, "title/title.bin/fc00%c_title01.AMD", key[15]);
            *golden = title_key; return ROUTE_AS_IS;
        }
    }
    /* The field route (field-env-cmr-p01-pm-golden-vs-ps2.md): FIELD/PACK/Fnnn_mmm.P00 <- fdNNN_MMM.arc (ENV/CMR converted, the rest by name), .P01 = the empty scenery stand-in
     * (offered for every field Golden has a pack for), the EVENT PM1, PM2 and PM3 files as they are after the safe-as-is check. */
    {
        static char field_key[64];
        unsigned a = 0, b = 0, route_arc = 0;
        char tail[8] = {0};
        size_t n = strlen(key);
        /* A fixed room's saved board (band B majors 60..69, FIELD/MAP/Fnnn_mmm.MAP, 6,656 bytes): Golden ships the same files byte for byte (dungeon-floors-golden-vs-ps2.md section 8). */
        if (n == 22 && !strncmp(key, "FIELD/MAP/F", 11) && sscanf(key + 11, "%3u_%3u.%3s", &a, &b, tail) == 3 && upper_equals(tail, "MAP") && a >= 60 && a <= 69) {
            snprintf(field_key, sizeof field_key, "field/map/f%03u_%03u.map", a, b);
            *golden = field_key;
            return ROUTE_MAP_PASS;
        }
        if (n == 23 && !strncmp(key, "FIELD/PACK/F", 12) && sscanf(key + 12, "%3u_%3u.%3s", &a, &b, tail) == 3 && (!strcmp(tail, "P00") || !strcmp(tail, "P01"))) {
            field_arc_for_ps2(a, b, field_key, sizeof field_key);
            route_major = a; route_minor = b;
            *golden = field_key;
            return tail[2] == '0' ? ROUTE_FIELD_P00 : ROUTE_FIELD_P01;
        }
        /* Golden's own field model: FIELD/MODEL/Fnnn_mmm.AMD (never requested by the PS2) = field/pack/fNNN_MMM.arc::fNNN_MMM.AMD, read by the native scenery route. */
        if (n == 24 && !strncmp(key, "FIELD/MODEL/F", 13) && sscanf(key + 13, "%3u_%3u", &a, &b) == 2 && key[16] == '_' && upper_equals(key + 20, ".AMD")) {
            snprintf(field_key, sizeof field_key, "field/pack/f%03u_%03u.arc/f%03u_%03u.AMD", a, b, a, b);
            *golden = field_key;
            return ROUTE_AS_IS;
        }
        /* Golden's field collision volume: FIELD/MODEL/Hnnn_mmm.AMD = field/pack/fNNN_MMM.arc::hNNN_MMM.AMD (the atari_NN parts; absent in some packs). */
        if (n == 24 && !strncmp(key, "FIELD/MODEL/H", 13) && sscanf(key + 13, "%3u_%3u", &a, &b) == 2 && key[16] == '_' && upper_equals(key + 20, ".AMD")) {
            snprintf(field_key, sizeof field_key, "field/pack/f%03u_%03u.arc/h%03u_%03u.AMD", a, b, a, b);
            *golden = field_key;
            return ROUTE_AS_IS;
        }
        /* A field object model (field-object-metadata-golden-vs-ps2.md): FIELD/OBJ/Fnnn_mmm/Mxxx_iii.AMD = field/pack/fNNN_MMM_rmd.arc::mXXX_III.AMD (the archive of rmd_arc_for, the model
         * number of the field model's file name), and the shared grmd objects FIELD/GRMD/FOBJiii.RMD|AMD = field/grmd/fobjIII.AMD (script-created models, BF 0x100D). */
        {
            unsigned c = 0, d = 0;
            char up[48];
            const char *k = key;
            size_t kn = n;
            if (n > 5 && (key[0] | 32) == 'd' && (key[1] | 32) == 'a' && (key[2] | 32) == 't' && (key[3] | 32) == 'a' && key[4] == '/') { k += 5; kn -= 5; }
            if (kn < sizeof up) {
                for (size_t q = 0; q <= kn; ++q) up[q] = k[q] >= 'a' && k[q] <= 'z' ? (char)(k[q] - 32) : k[q];
                if (kn == 31 && !strncmp(up, "FIELD/OBJ/F", 11) && sscanf(up + 11, "%3u_%3u/M%3u_%3u", &a, &b, &c, &d) == 4 && up[14] == '_' && up[18] == '/' && up[19] == 'M' &&
                    up[23] == '_' && !strcmp(up + 27, ".AMD")) {
                    snprintf(field_key, sizeof field_key, "field/pack/f%03u_%03u_rmd.arc/m%03u_%03u.AMD", a, b, c, d);
                    *golden = field_key;
                    return ROUTE_AS_IS;
                }
                if (kn == 22 && !strncmp(up, "FIELD/GRMD/FOBJ", 15) && sscanf(up + 15, "%3u", &a) == 1 && up[18] == '.' && (!strcmp(up + 18, ".RMD") || !strcmp(up + 18, ".AMD"))) {
                    snprintf(field_key, sizeof field_key, "field/grmd/fobj%03u.AMD", a);
                    *golden = field_key;
                    return ROUTE_AS_IS;
                }
                /* A dungeon's backdrop dome (dobjNNN: the sky/far scenery object of floor NNN, FIELD/GRMD/DOBJnnn.RMD) = field/grmd/dobjNNN.AMD */
                if (kn == 22 && !strncmp(up, "FIELD/GRMD/DOBJ", 15) && sscanf(up + 15, "%3u", &a) == 1 && up[18] == '.' && (!strcmp(up + 18, ".RMD") || !strcmp(up + 18, ".AMD"))) {
                    snprintf(field_key, sizeof field_key, "field/grmd/dobj%03u.AMD", a);
                    *golden = field_key;
                    return ROUTE_AS_IS;
                }
            }
        }
        if (n == 26 && !strncmp(key, "FIELD/MODEL/F", 13) && sscanf(key + 13, "%3u_%3u_%1u", &a, &b, &route_arc) == 3 && key[16] == '_' && key[20] == '_' && route_arc < 3 &&
            a >= 40 && a <= 49 && upper_equals(key + 22, ".AMD")) {
            snprintf(field_key, sizeof field_key, "field/pack/f%03u_%03u.arc/f%03u_%03u.AMD", a, route_arc, a, b);
            *golden = field_key;
            return ROUTE_AS_IS;
        }
        /* A dungeon part's hit volume: FIELD/MODEL/Hnnn_ppp_k.AMD = field/pack/fNNN_00k.arc::hNNN_PPP.AMD (the part's arc k of the floor's three) */
        if (n == 26 && !strncmp(key, "FIELD/MODEL/H", 13) && sscanf(key + 13, "%3u_%3u_%1u", &a, &b, &route_arc) == 3 && key[16] == '_' && key[20] == '_' && route_arc < 3 &&
            a >= 40 && a <= 49 && upper_equals(key + 22, ".AMD")) {
            snprintf(field_key, sizeof field_key, "field/pack/f%03u_%03u.arc/h%03u_%03u.AMD", a, route_arc, a, b);
            *golden = field_key;
            return ROUTE_AS_IS;
        }
        if (n > 8 && n < sizeof field_key - 1 && !strncmp(key, "EVENT/", 6) && n > 4 && key[n - 4] == '.' && key[n - 3] == 'P' && key[n - 2] == 'M' && key[n - 1] >= '1' && key[n - 1] <= '3') {
            memcpy(field_key, key, n + 1);
            route_pm_kind = key[n - 1] - '0';
            snprintf(route_name, sizeof route_name, "%s", key);
            *golden = field_key;
            return ROUTE_PM;
        }
    }
    {
        /* BTL:SKILL/<hhh>.BED (a battle skill's effect bank, hhh = the skill id in hex): Golden keeps it as the member <HHH>.BED of the pack skill/<hhh>.pac (PAK v2 {<HHH>.BED, <HHH>.acb}); served as it is
         * (same extension and role: the PS2 effect code takes it as the bank it parses). */
        static char skill_key[64];
        if (strlen(key) == 12 && !strncmp(key, "SKILL/", 6) && upper_equals(key + 9, ".SE")) {
            /* the skill's sound bank: Golden's sound is an ACB cue sheet the PS2 bank loader cannot read; the PS2 shape with nothing in it (three bank headers of size 0), silent (labelled stage-A deviation) */
            snprintf(skill_key, sizeof skill_key, "skill/%c%c%c.pac/%c%c%c.BED", key[6] >= 'A' && key[6] <= 'F' ? key[6] + 32 : key[6], key[7] >= 'A' && key[7] <= 'F' ? key[7] + 32 : key[7], key[8] >= 'A' && key[8] <= 'F' ? key[8] + 32 : key[8], key[6] >= 'a' && key[6] <= 'f' ? key[6] - 32 : key[6], key[7] >= 'a' && key[7] <= 'f' ? key[7] - 32 : key[7], key[8] >= 'a' && key[8] <= 'f' ? key[8] - 32 : key[8]);
            *golden = skill_key; return ROUTE_SKILL_SE;
        }
        if (strlen(key) == 13 && !strncmp(key, "SKILL/", 6) && upper_equals(key + 9, ".BED")) {
            int hex = 1;
            for (int i = 6; i < 9; ++i) if (!((key[i] >= '0' && key[i] <= '9') || (key[i] >= 'A' && key[i] <= 'F') || (key[i] >= 'a' && key[i] <= 'f'))) hex = 0;
            if (hex) {
                char lower[4] = {key[6], key[7], key[8], 0}, upper[4];
                for (int i = 0; i < 3; ++i) { upper[i] = (char)(lower[i] >= 'a' && lower[i] <= 'f' ? lower[i] - 32 : lower[i]); lower[i] = (char)(lower[i] >= 'A' && lower[i] <= 'F' ? lower[i] + 32 : lower[i]); }
                upper[3] = 0;
                snprintf(skill_key, sizeof skill_key, "skill/%s.pac/%s.BED", lower, upper);
                *golden = skill_key; return ROUTE_AS_IS;
            }
        }
    }
    {
        /* MODEL/PACK/<NAME>.PAC (the battle player bcNNN, the enemies emNNN, the packed event models): Golden's model/pack/<name>.pac is a PAK v2 {sound, AMD}; the PS2 reads the file as a kind-1 archive
         * {model, sound} (H_Cdvd_GetArchiveEntry), so it is rebuilt in that container (golden_ps2_packs.c p4_golden_pac_to_ps2). Case-insensitive: the model-memory seam asks by its lower-case Golden name. */
        static char pac_key[64];
        const size_t pn = strlen(key);
        if (pn > 15 && pn < 40 && upper_equals(key + pn - 4, ".PAC") && !strchr(key + 11, '/')) {
            char head[12];
            for (size_t i = 0; i < 11; ++i) head[i] = (char)(key[i] >= 'a' && key[i] <= 'z' ? key[i] - 32 : key[i]);
            head[11] = 0;
            if (!strcmp(head, "MODEL/PACK/")) {
                snprintf(pac_key, sizeof pac_key, "model/pack/");
                size_t at = strlen(pac_key);
                for (size_t i = 11; key[i]; ++i) pac_key[at++] = (char)(key[i] >= 'A' && key[i] <= 'Z' ? key[i] + 32 : key[i]);
                pac_key[at] = 0;
                *golden = pac_key; return ROUTE_PAC;
            }
        }
    }
    /* Same name, same container form, same size or any-size TMX: served as is. */
    static const struct { const char *ps2, *golden; } as_is[] = {
        {"FIELD/FLDMP_M0.TMX", "init_free.bin/field/fldmp_m0.tmx"}, {"FIELD/FLDMP_M1.TMX", "init_free.bin/field/fldmp_m1.tmx"},
        {"FIELD/FLDMP_M2.TMX", "init_free.bin/field/fldmp_m2.tmx"}, {"FIELD/FLDMP_M3.TMX", "init_free.bin/field/fldmp_m3.tmx"},
        {"FIELD/FLDEFF_RAINA.TMX", "init_free.bin/field/fldEff_rainA.tmx"}, {"FIELD/FLDEFF_RAINB.TMX", "init_free.bin/field/fldEff_rainB.tmx"},
        {"FIELD/FLDEFF_RAINC.TMX", "init_free.bin/field/fldEff_rainC.tmx"}, {"FIELD/FLDEFF_TVA.TMX", "init_free.bin/field/fldEff_tvA.tmx"},
        {"FIELD/FLDEFF_TVB.TMX", "init_free.bin/field/fldEff_tvB.tmx"}, {"SMAP/SYMBOL/SMAP_P.TMX", "init_free.bin/smap/symbol/smap_p.tmx"}};
    for (size_t i = 0; i < sizeof as_is / sizeof as_is[0]; ++i)
        if (upper_equals(key, as_is[i].ps2)) { *golden = as_is[i].golden; return ROUTE_AS_IS; }
    return ROUTE_NONE;
}
/* The bytes of a stored (not nested) file are read on demand; a converter needs them all. */
static int materialize(OpenFile *file)
{
    if (file->data) return 0;
    if (file->size > SIZE_MAX - 1) return -1;
    file->owned = malloc(file->size ? file->size : 1);
    if (!file->owned || read_raw(file->archive, file->entry.offset, file->owned, file->size)) return -1;
    file->data = file->owned;
    return 0;
}
/* Another Golden file by key (all archives, nested members), fully read; 0 = found, 1 = absent, -1 = failure. */
static int fetch_member(GoldenVfs *vfs, const char *key, OpenFile **out)
{
    for (size_t i = 0; i < ARCHIVES; ++i) {
        Archive *archive = &vfs->archives[i];
        P4GoldenCpkEntry entry;
        size_t prefix = 0;
        int found = find(archive, key, &entry, &prefix);
        if (found < 0) return -1;
        if (found) continue;
        OpenFile *file = calloc(1, sizeof *file);
        if (!file) return -1;
        if (load(archive, &entry, file) || (key[prefix] && nested(file, key + prefix + 1)) || materialize(file)) { release_file(NULL, file); return -1; }
        *out = file;
        return 0;
    }
    return 1;
}
extern void p4pc_heap_report_tick(const char *tag) __attribute__((weak));   /* kernel_heap.c; absent in the unit tests */
static int route_convert(GoldenVfs *vfs, Route route, OpenFile *file)
{
    if (p4pc_heap_report_tick) p4pc_heap_report_tick("vfs");
    unsigned char *pack = NULL; size_t pack_size = 0; char reason[160]; const char *what = "pack"; int refused = 0;
    if (route != ROUTE_AS_IS && materialize(file)) { fprintf(stderr, "Golden VFS: a file to convert could not be read%c", 10); return -1; }
    switch (route) {
    case ROUTE_AS_IS: return 0;
    case ROUTE_COMUTBL:
        /* k_fldNpcTable.c copies the file into a block of its own size and counts size / 0x84 rows: any size with the 12-byte tail of both layouts fits. */
        if (file->size < 12 + 0x84 || (file->size - 12) % 0x84) { fprintf(stderr, "Golden VFS: NPC table refused: %llu bytes are not rows of 132 plus the 12-byte tail%c", (unsigned long long)file->size, 10); return -1; }
        return 0;
    case ROUTE_ENEMY:
        if (file->size != 800) { fprintf(stderr, "Golden VFS: enemy table refused: %llu bytes, the PS2 layout is 800%c", (unsigned long long)file->size, 10); return -1; }
        return 0;
    case ROUTE_DUNGEON:
        /* copied to a fixed buffer with a bound of 0xBFF bytes, 16-byte rows */
        if (file->size > 0xBFF || file->size % 16) { fprintf(stderr, "Golden VFS: dungeon table refused: %llu bytes%c", (unsigned long long)file->size, 10); return -1; }
        return 0;
    case ROUTE_MAP_PASS:
        /* A fixed room's saved board: u32 header (room << 16 | field) then the 24 x 16 x 16-byte cell array the guest copies (0x1800 bytes from +4); the family gate does not apply to a file
         * whose layout equals the PS2's (6,656 bytes for the floors' fixed rooms, 6,212 for Golden's own f069 rooms). */
        if (file->size < 4 + 0x1800) { fprintf(stderr, "Golden VFS: fixed room board refused: %llu bytes are fewer than the 6,148 the loader copies%c", (unsigned long long)file->size, 10); return -1; }
        return 0;
    case ROUTE_SPR_PASS:
        /* fld_map_01.spr: same 28,896-byte SPR0 shape (4 textures, 20 sprites), identical texture bytes, rectangles and draw-read fields (minimap-spr spec); the SPR
         * family gate does not apply to a file that was proven equal where the draw reads it. */
        if (file->size != 28896 || memcmp(file->data + 8, "SPR0", 4) || file->data[0x14] != 4 || file->data[0x15] || file->data[0x16] != 20 || file->data[0x17]) {
            fprintf(stderr, "Golden VFS: field map sprite refused: not the known 4-texture/20-sprite SPR0 of 28,896 bytes%c", 10);
            return -1;
        }
        return 0;
    case ROUTE_TITLE: {
        OpenFile *base = NULL;
        what = "title archive";
        int found = fetch_member(vfs, "init_free.bin/field/base.AMD", &base);
        if (found) { fprintf(stderr, "Golden VFS: title archive refused: Golden's field/base.AMD is %s%c", found > 0 ? "absent" : "unreadable", 10); return -1; }
        refused = p4_golden_title_to_ps2(file->data, file->size, base->data, base->size, 0, &pack, &pack_size, reason, sizeof reason);
        release_file(NULL, base);
        if (!refused) fprintf(stderr, "Golden VFS: title archive: stage-A title (blank sprites, silent music, Golden's eight title characters held at frame 0, placeholder shadow models)%c", 10);
        break; }
    case ROUTE_FIELD_P00: {
        unsigned converted = 0;
        what = "field pack";
        refused = p4_golden_field_pack_to_ps2(file->data, file->size, route_major, route_minor, &pack, &pack_size, &converted, reason, sizeof reason);
        if (!refused) fprintf(stderr, "Golden VFS: field pack f%03u_%03u: %u environments converted to the PS2 layout%c", route_major, route_minor, converted, 10);
        break; }
    case ROUTE_FIELD_P01:
        what = "field scenery";
        {
            /* the field's camera path (the PS2 keeps it as chunk 0x0C of the scenery stream): Golden's own spline model, when the field has one */
            float keys[32][3];
            unsigned key_count = 0;
            OpenFile *spline = NULL;
            char spline_key[96];
            snprintf(spline_key, sizeof spline_key, "field/pack/f%03u_%03u.arc/f%03u_%03u_spline.AMD", route_major, route_minor, route_major, route_minor);
            if (route_major < 40 && !fetch_member(vfs, spline_key, &spline)) {
                if (p4_golden_spline_from_amd(spline->data, spline->size, keys, 32, &key_count, reason, sizeof reason)) {
                    fprintf(stderr, "Golden VFS: field camera spline f%03u_%03u refused: %s (the camera stays at its first record)%c", route_major, route_minor, reason, 10);
                    key_count = 0;
                }
                release_file(NULL, spline);
            }
            refused = p4_golden_p01_stand_in_camera(route_major, route_minor, keys, key_count, &pack, &pack_size, reason, sizeof reason);
            if (!refused) fprintf(stderr, "Golden VFS: field scenery f%03u_%03u: empty stand-in, no field geometry%s (labelled stage-A deviation)%c", route_major, route_minor, key_count ? ", the camera spline is Golden's" : "", 10);
        }
        break;
    case ROUTE_PM: {
        /* safe as is, except event/e550/e550_080.pm1: 6,368 bytes that declare 6,384 (served padded) */
        what = "event polygon-movie file";
        refused = p4_golden_pm_check(route_pm_kind, file->data, file->size, reason, sizeof reason);
        if (refused && route_pm_kind == 1 && file->size == 6368 && upper_equals(route_name, "EVENT/E550/E550_080.PM1")) {
            unsigned char *padded = calloc(1, 6384);
            if (!padded) { snprintf(reason, sizeof reason, "out of memory"); break; }
            memcpy(padded, file->data, file->size);
            refused = p4_golden_pm_check(1, padded, 6384, reason, sizeof reason);
            if (refused) { free(padded); break; }
            pack = padded; pack_size = 6384;
            break;
        }
        if (!refused) return 0;
        break; }
    case ROUTE_FLD_SMAP: what = "field map textures"; refused = p4_golden_fld_smap_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason); break;
    case ROUTE_SKILL_SE: {
        what = "skill sound bank";
        pack = calloc(1, 768); pack_size = 768;
        if (!pack) return -1;
        break; }
    case ROUTE_PAC: what = "model pack"; refused = p4_golden_pac_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason); break;
    case ROUTE_FLD_EFFECT: what = "field effect archive"; refused = p4_golden_fld_effect_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason); break;
    case ROUTE_LMAP: what = "area map sprites"; refused = p4_golden_lmap_area_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason); break;
    case ROUTE_EFFPACK: what = "effect pack"; refused = p4_golden_effpack_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason); break;
    case ROUTE_CMM: what = "community pack"; refused = p4_golden_cmm_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason); break;
    case ROUTE_TRAEST: {
        size_t empty_size = 0;
        uint8_t *empty = p4_golden_empty_epl(&empty_size);
        what = "field transition effect";
        if (!empty) { fprintf(stderr, "Golden VFS: field transition effect refused: out of memory%c", 10); return -1; }
        pack = empty; pack_size = empty_size;
        fprintf(stderr, "Golden VFS: FIELD/TRAEST.EPL: the empty transition effect (labelled stage-A deviation: the escape and battle-start transition draws nothing)%c", 10);
        break; }
    case ROUTE_ICON: {
        unsigned replaced = 0;
        what = "event icon pack";
        refused = p4_golden_icon_to_ps2(file->data, file->size, &pack, &pack_size, &replaced, reason, sizeof reason);
        if (!refused) fprintf(stderr, "Golden VFS: event icon pack: %u Golden-format model effects replaced by the empty effect%c", replaced, 10);
        break; }
    case ROUTE_FNT:
        what = "font"; refused = p4_golden_fnt_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason);
        if (!refused) fprintf(stderr, "Golden VFS: font0.fnt downscaled to the PS2 32x32 layout for glyphs 0..503 (labelled stage-A deviation: no native Golden font path yet)%c", 10);
        break;
    case ROUTE_FILTER:
        /* 256 records x 292 bytes, the PS2 layout exactly (filter-fld-golden-vs-ps2.md); the FLD family gate does not apply to this colour table. */
        if (file->size != 74752) { fprintf(stderr, "Golden VFS: field filter table refused: %llu bytes, the PS2 layout is 74752%c", (unsigned long long)file->size, 10); return -1; }
        return 0;
    case ROUTE_PSMODEL: what = "persona model table"; refused = p4_golden_ps_model_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason); break;
    case ROUTE_ITEMTBL:
        what = "item table"; refused = p4_golden_itemtbl_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason);
        if (!refused) fprintf(stderr, "Golden VFS: item table cut to the PS2 table span (1536 rows); the 2560-row Golden table reaches the engine through the table service%c", 10);
        break;
    case ROUTE_BTLEFF: {
        unsigned dropped = 0;
        what = "battle effect table";
        refused = p4_golden_btleff_to_ps2(file->data, file->size, &pack, &pack_size, &dropped, reason, sizeof reason);
        if (!refused) fprintf(stderr, "Golden VFS: battle effect table: %u effect slots the PS2 builder cannot take were pruned (labelled stage-A deviation)%c", dropped, 10);
        break; }
    case ROUTE_COMMUNITY: what = "community pack"; refused = p4_golden_community_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason); break;
    case ROUTE_FISHING:
        what = "fishing pack"; refused = p4_golden_fishing_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason);
        if (!refused) fprintf(stderr, "Golden VFS: fishing pack: stage-A stand-in (empty TURI effects, blank sprite shell); Golden's fishing uses its own members%c", 10);
        break;
    case ROUTE_DATMSG: what = "help pack"; refused = p4_golden_datmsg_to_ps2(file->data, file->size, &pack, &pack_size, reason, sizeof reason); break;
    case ROUTE_PANEL: case ROUTE_PANEL_OP:
        what = "battle panel pack";
        refused = p4_golden_btlpanel_to_ps2(file->data, file->size, route == ROUTE_PANEL_OP, &pack, &pack_size, reason, sizeof reason);
        if (!refused) fprintf(stderr, "Golden VFS: battle panel pack: blank SPR shells with the PS2 table shapes (labelled stage-A deviation: Golden's merged sprites are not mapped)%c", 10);
        break;
    default: return -1;
    }
    if (refused) { fprintf(stderr, "Golden VFS: %s refused: %s%c", what, reason, 10); return -1; }
    if (file->cache) { --file->cache->refs; file->cache = NULL; }
    free(file->owned);
    file->owned = pack; file->data = pack; file->size = pack_size;
    return 0;
}
/* The PS2 battle sound partitions DATA/SOUND/{BTLMEM,BTLHLP_R,BTLHLP_K}.AFS (ADXF ptid 3/4/5) hold voices; Golden keeps the same
 * voices as plain-ADX waves of the AWB banks sound/adx2/<name>.awb (Japanese) and sound/adx2/en/<name>.awb, wave id == PS2 member
 * index (docs/golden_mode/specs/re/golden-battle-sound-partitions-vs-ps2.md). The partition is served as a generated PS2-layout AFS:
 * header "AFS" and a zero byte, count, count x {offset, size}, name table 0/0, padding to a whole sector, then member i = wave i, each padded to a
 * whole number of 2048-byte sectors and packed contiguously (ADXF assumes that and never reads the offset words). The member
 * count is the PS2 count, never the Golden count: ADXF writes a 16-bit sector table into an area sized for the PS2 file.
 * The Golden voice language is `golden.voice` ("ja", "jp" or "0" = Japanese bank; anything else, the default, the English bank). */
#define AFS_SECTOR 2048u
#define AFS_MEMBER_MAX (128u << 20)
typedef struct AfsPartition { char key[24], awb[16]; uint32_t members; } AfsPartition;
static const AfsPartition afs_partitions[] = {
    {"SOUND/BTLMEM.AFS", "btlmem.awb", 1372}, {"SOUND/BTLHLP_R.AFS", "btlhlp_r.awb", 644}, {"SOUND/BTLHLP_K.AFS", "btlhlp_k.awb", 445},
    /* the field voice bank: the first 374 waves (wave id == member index, English bank); the field task hands ADXF an area for 381 members, so the member
     * count is mandatory (v490001-afs-golden-vs-ps2.md) */
    {"SOUND/V490001.AFS", "v490001.awb", 374}};
/* The field/event voice partitions DATA/SOUND/Vnnnnnn.AFS (357 on the PS2 volume, nnnnnn = event number and part) are served the same way from
 * sound/adx2/[en/]vnnnnnn.awb: measured on the PS2 volume and the installed Golden data, member i is wave i (the same lines in the same order; Golden's
 * re-recorded takes differ in length only) and the Golden bank has at least as many waves as the PS2 file has members. Each row is {nnnnnn, the PS2 member
 * count} (the count is the PS2 one, see above); a number without a Golden bank is reported by the opener as not found. */
static const struct { uint32_t id, members; } event_voice_counts[] = {
    {95001, 22}, {95002, 6}, {95003, 16}, {101001, 7}, {102001, 22}, {104001, 17},
    {105001, 21}, {105002, 1}, {106001, 44}, {107001, 12}, {108001, 3}, {109001, 3},
    {109002, 1}, {110001, 35}, {111001, 58}, {112001, 25}, {113001, 46}, {114001, 22},
    {115001, 14}, {116001, 18}, {117001, 67}, {118001, 42}, {121001, 1}, {121002, 5},
    {122001, 40}, {123001, 40}, {124001, 39}, {124003, 6}, {125001, 29}, {126001, 43},
    {127001, 22}, {132001, 27}, {133001, 3}, {134001, 5}, {135001, 23}, {136001, 60},
    {137001, 28}, {137002, 28}, {139001, 140}, {141001, 23}, {144001, 35}, {145001, 60},
    {148001, 32}, {149001, 62}, {150001, 17}, {151001, 20}, {152001, 28}, {153001, 5},
    {154001, 28}, {155001, 39}, {156001, 43}, {157001, 34}, {158001, 36}, {162001, 13},
    {162002, 1}, {163001, 11}, {164001, 24}, {165001, 36}, {165002, 26}, {166001, 31},
    {167001, 3}, {168001, 27}, {169001, 7}, {170001, 39}, {171001, 32}, {172001, 55},
    {173001, 66}, {174001, 51}, {175001, 24}, {176001, 39}, {177001, 30}, {178001, 48},
    {179001, 54}, {180001, 19}, {181001, 33}, {182001, 22}, {182002, 2}, {183001, 1},
    {183002, 4}, {184001, 21}, {185001, 85}, {185002, 43}, {186001, 55}, {187001, 26},
    {188001, 22}, {189001, 10}, {190001, 39}, {191001, 23}, {192001, 19}, {193001, 32},
    {194001, 30}, {195001, 18}, {196001, 8}, {197001, 9}, {198001, 48}, {199001, 23},
    {200001, 16}, {201001, 34}, {202001, 53}, {203001, 26}, {204001, 22}, {205001, 30},
    {206001, 26}, {207001, 13}, {208001, 18}, {209001, 33}, {210001, 23}, {211001, 14},
    {212001, 28}, {213001, 27}, {214001, 31}, {215001, 16}, {216001, 18}, {217001, 4},
    {218001, 1}, {218002, 5}, {219001, 2}, {220001, 1}, {221001, 74}, {222001, 108},
    {223001, 41}, {224001, 24}, {225001, 8}, {227001, 27}, {228001, 51}, {229001, 82},
    {230001, 17}, {231001, 36}, {232001, 65}, {233001, 17}, {234001, 44}, {235001, 9},
    {236001, 16}, {237001, 49}, {238001, 68}, {239001, 37}, {240001, 12}, {241001, 4},
    {242001, 50}, {243001, 18}, {244001, 75}, {245001, 22}, {246001, 37}, {247001, 18},
    {248001, 20}, {249001, 30}, {250001, 36}, {251001, 75}, {252001, 25}, {253001, 26},
    {254001, 35}, {255001, 1}, {256001, 1}, {256002, 5}, {257001, 5}, {258001, 37},
    {259001, 52}, {260001, 38}, {262001, 19}, {263001, 60}, {264001, 32}, {265001, 64},
    {266001, 17}, {267001, 24}, {268001, 36}, {269001, 88}, {270001, 22}, {271001, 53},
    {272001, 9}, {273001, 28}, {274001, 54}, {275001, 38}, {276001, 7}, {277001, 37},
    {278001, 25}, {279001, 46}, {280001, 73}, {281001, 44}, {282001, 103}, {283001, 1},
    {283002, 6}, {284001, 32}, {285001, 94}, {286001, 18}, {287001, 37}, {288001, 56},
    {290001, 23}, {291001, 49}, {292001, 69}, {293001, 26}, {295001, 136}, {296001, 56},
    {297001, 32}, {298001, 21}, {299001, 45}, {300001, 14}, {301001, 34}, {302001, 17},
    {303001, 37}, {304001, 17}, {305001, 15}, {306001, 56}, {307001, 41}, {308001, 16},
    {309001, 44}, {310001, 1}, {310002, 7}, {311001, 2}, {313001, 21}, {314001, 83},
    {315001, 19}, {316001, 64}, {318001, 73}, {319001, 5}, {320001, 6}, {322001, 41},
    {323001, 43}, {324001, 20}, {325001, 51}, {326001, 27}, {327001, 14}, {328001, 41},
    {329001, 111}, {330001, 18}, {331001, 64}, {332001, 33}, {333001, 91}, {333002, 91},
    {334001, 28}, {335001, 29}, {336001, 48}, {337001, 35}, {338001, 32}, {339001, 12},
    {340001, 26}, {341001, 18}, {341002, 8}, {341003, 23}, {342001, 23}, {343001, 28},
    {344001, 43}, {344002, 2}, {345001, 2}, {346001, 20}, {347001, 117}, {350001, 45},
    {351001, 23}, {352001, 19}, {353001, 11}, {354001, 11}, {355001, 31}, {356001, 61},
    {357001, 7}, {358001, 6}, {359001, 52}, {360001, 1}, {360002, 7}, {361001, 30},
    {362001, 20}, {363001, 24}, {364001, 25}, {365001, 23}, {366001, 42}, {367001, 50},
    {368001, 18}, {369001, 34}, {370001, 8}, {371001, 2}, {372001, 16}, {373001, 11},
    {374001, 16}, {374002, 8}, {375001, 22}, {376001, 208}, {378001, 9}, {378002, 27},
    {379001, 24}, {380001, 27}, {381001, 28}, {382001, 28}, {383001, 6}, {384001, 13},
    {385001, 1}, {386001, 97}, {386002, 72}, {386003, 17}, {387001, 8}, {388001, 92},
    {389001, 30}, {390001, 42}, {391001, 18}, {392001, 33}, {392002, 3}, {393001, 4},
    {394001, 19}, {395001, 23}, {396001, 51}, {397001, 12}, {398001, 35}, {399001, 37},
    {400001, 33}, {401001, 24}, {402001, 85}, {403001, 29}, {404001, 5}, {405001, 21},
    {406001, 35}, {407001, 14}, {408001, 71}, {409001, 41}, {410001, 13}, {411001, 15},
    {412001, 16}, {413001, 19}, {414001, 20}, {415001, 16}, {416001, 94}, {418001, 86},
    {419001, 84}, {420001, 27}, {421001, 13}, {422001, 37}, {423001, 3}, {424001, 43},
    {425001, 71}, {426001, 1}, {427001, 10}, {427002, 1}, {427003, 1}, {427004, 1},
    {427005, 1}, {428001, 42}, {428002, 29}, {429001, 80}, {430001, 46}, {431001, 30},
    {432001, 7}, {433001, 42}, {434001, 21}, {435001, 20}, {436001, 8}, {437001, 56},
    {440001, 21}, {440002, 32}, {440003, 10}, {440004, 31}, {450001, 6}, {451001, 526},
    {452001, 1142}, {461001, 19}, {461002, 19}, {463001, 19}, {463002, 19}, {465004, 2},
    {466001, 13}, {480001, 48}, {490001, 374},
};
static const AfsPartition *afs_partition(const char *key, AfsPartition *scratch)
{
    for (size_t i = 0; i < sizeof afs_partitions / sizeof afs_partitions[0]; ++i)
        if (upper_equals(key, afs_partitions[i].key)) return afs_partitions + i;
    char up[18];
    if (strlen(key) != 17) return NULL;
    for (int i = 0; i < 18; ++i) up[i] = key[i] >= 'a' && key[i] <= 'z' ? (char)(key[i] - 32) : key[i];
    if (memcmp(up, "SOUND/V", 7) || memcmp(up + 13, ".AFS", 5)) return NULL;
    uint32_t id = 0;
    for (int i = 7; i < 13; ++i) {
        if (key[i] < '0' || key[i] > '9') return NULL;
        id = id * 10 + (uint32_t)(key[i] - '0');
    }
    for (size_t i = 0; i < sizeof event_voice_counts / sizeof event_voice_counts[0]; ++i)
        if (event_voice_counts[i].id == id) {
            snprintf(scratch->key, sizeof scratch->key, "SOUND/V%06u.AFS", (unsigned)id);
            snprintf(scratch->awb, sizeof scratch->awb, "v%06u.awb", (unsigned)id);
            scratch->members = event_voice_counts[i].members;
            return scratch;
        }
    return NULL;
}
static int voice_japanese(void)
{
    const char *voice = p4cfg_get("golden.voice");
    return voice && (!strcmp(voice, "ja") || !strcmp(voice, "jp") || !strcmp(voice, "0"));
}
static void put32(unsigned char *p, uint32_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static int read_awb(GoldenVfs *vfs, const char *path, unsigned char **bytes, size_t *size)
{
    for (size_t i = 0; i < ARCHIVES; ++i) {
        Archive *archive = &vfs->archives[i];
        P4GoldenCpkEntry entry;
        size_t prefix = 0;
        int found = find(archive, path, &entry, &prefix);
        if (found < 0) return -1;
        if (found || path[prefix]) continue;
        if (!same_file(archive) || entry.offset > archive->identity.size || entry.size > archive->identity.size - entry.offset) return -1;
        if (entry.size == entry.extract) {
            *bytes = malloc(entry.extract ? entry.extract : 1);
            if (!*bytes) return -1;
            if (read_raw(archive, entry.offset, *bytes, entry.extract)) { free(*bytes); *bytes = NULL; return -1; }
            *size = entry.extract;
            return 0;
        }
        char reason[160];
        return p4_golden_cpk_read(&archive->cpk, &entry, bytes, size, reason, sizeof reason) ? -1 : 0;
    }
    return 1;
}
static int build_afs(const uint8_t *awb_bytes, size_t awb_size, uint32_t members, unsigned char **out, size_t *out_size, char *reason, size_t capacity)
{
    P4GoldenAwb awb;
    uint8_t *copy = malloc(awb_size ? awb_size : 1);
    if (!copy) return -1;
    memcpy(copy, awb_bytes, awb_size);
    if (p4_golden_awb_open(&awb, copy, awb_size)) { free(copy); snprintf(reason, capacity, "Golden AWB bank is not readable"); return -1; }
    size_t first = ((size_t)8 + 8u * members + 8 + AFS_SECTOR - 1) / AFS_SECTOR * AFS_SECTOR, total = first;
    int result = -1;
    if (awb.count < members) { snprintf(reason, capacity, "Golden AWB bank has %u waves, the PS2 partition needs %u", (unsigned)awb.count, (unsigned)members); goto done; }
    for (uint32_t i = 0; i < members; ++i) {
        const P4GoldenWave *wave = awb.waves + i;
        if (wave->id != i || wave->payload.size >= AFS_MEMBER_MAX) { snprintf(reason, capacity, "Golden AWB wave ids are not the contiguous PS2 member indices"); goto done; }
        total += (wave->payload.size + AFS_SECTOR - 1) / AFS_SECTOR * AFS_SECTOR;
    }
    unsigned char *afs = calloc(1, total);
    if (!afs) { snprintf(reason, capacity, "out of memory"); goto done; }
    memcpy(afs, "AFS", 3);
    put32(afs + 4, members);
    size_t at = first;
    for (uint32_t i = 0; i < members; ++i) {
        const P4GoldenWave *wave = awb.waves + i;
        put32(afs + 8 + 8u * i, (uint32_t)at);
        put32(afs + 12 + 8u * i, (uint32_t)wave->payload.size);
        if (wave->payload.size) memcpy(afs + at, wave->payload.bytes, wave->payload.size);
        at += (wave->payload.size + AFS_SECTOR - 1) / AFS_SECTOR * AFS_SECTOR;
    }
    *out = afs; *out_size = total; result = 0;
done:
    p4_golden_awb_close(&awb);
    free(copy);
    return result;
}
/* BGM source: the cue sheet is read whole (about 0.8 MB), the 298 MB stream bank only by range (stored uncompressed in the archive). */
typedef struct BgmContext { GoldenVfs *vfs; Archive *bank; P4GoldenCpkEntry entry; } BgmContext;
static int bgm_read_cue_sheet(void *user, unsigned char **bytes, size_t *size)
{
    BgmContext *context = user;
    return read_awb(context->vfs, "sound/adx2/bgm/snd00_bgm.acb", bytes, size);
}
static int bgm_read_bank(void *user, uint64_t offset, void *out, size_t size)
{
    BgmContext *context = user;
    if (!context->bank || offset > context->entry.size || size > context->entry.size - offset) return -1;
    return read_raw(context->bank, context->entry.offset + offset, out, size);
}
static int bgm_context_open(GoldenVfs *vfs, BgmContext *context, P4GoldenBgmSource *bgm)
{
    memset(context, 0, sizeof *context);
    context->vfs = vfs;
    for (size_t i = 0; i < ARCHIVES && !context->bank; ++i) {
        P4GoldenCpkEntry entry;
        size_t prefix = 0;
        int found = find(&vfs->archives[i], "sound/adx2/bgm/snd00_bgm.awb", &entry, &prefix);
        if (found < 0) return -1;
        if (found || entry.size != entry.extract || !same_file(&vfs->archives[i])) continue;
        context->bank = &vfs->archives[i]; context->entry = entry;
    }
    if (!context->bank) return 1;
    memset(bgm, 0, sizeof *bgm);
    bgm->user = context; bgm->read_cue_sheet = bgm_read_cue_sheet; bgm->read_bank = bgm_read_bank; bgm->bank_size = context->entry.extract;
    return 0;
}
static int open_afs(GoldenVfs *vfs, void *user, const AfsPartition *partition, const char *key, size_t *size, void **handle,
                    char *chain, size_t chain_capacity, char sha256[65])
{
    char path[96], reason[200];
    unsigned char *awb = NULL, *afs = NULL;
    size_t awb_size = 0, afs_size = 0;
    snprintf(path, sizeof path, "sound/adx2/%s%s", voice_japanese() ? "" : "en/", partition->awb);
    int found = read_awb(vfs, path, &awb, &awb_size);
    if (found == 1 && partition->members == 1) {
        /* The PS2 partition V220001 has ONE member and Golden has no bank for it (field-object-metadata-golden-vs-ps2.md section 5): a one-member partition whose
         * member is the silent ADX (labelled stage-A deviation: that event's single voice line is silent). The other absent banks are never requested. */
        size_t adx_size = 0;
        uint8_t *adx = p4_golden_silent_adx(&adx_size);
        if (!adx) return -1;
        size_t first = AFS_SECTOR, total = first + (adx_size + AFS_SECTOR - 1) / AFS_SECTOR * AFS_SECTOR;
        unsigned char *silent = calloc(1, total);
        if (!silent) { free(adx); return -1; }
        memcpy(silent, "AFS", 3); put32(silent + 4, 1); put32(silent + 8, (uint32_t)first); put32(silent + 12, (uint32_t)adx_size);
        memcpy(silent + first, adx, adx_size); free(adx);
        OpenFile *file = calloc(1, sizeof *file);
        if (!file) { free(silent); return -1; }
        file->archive = &vfs->archives[0]; file->owned = silent; file->data = silent; file->size = total;
        if (digest_file(file, sha256) || snprintf(chain, chain_capacity, "golden-generated::silent-afs::%s", partition->key) >= (int)chain_capacity) { release_file(user, file); return -1; }
        fprintf(stderr, "Golden VFS: %s -> generated silent one-member partition (labelled stage-A deviation: Golden has no %s)%c", key, path, 10);
        *size = total; *handle = file;
        return 0;
    }
    if (found) { fprintf(stderr, "Golden VFS: %s: %s not found in the Golden install%c", key, path, 10); return found < 0 ? -1 : 1; }
    int built = build_afs(awb, awb_size, partition->members, &afs, &afs_size, reason, sizeof reason);
    free(awb);
    if (built) { fprintf(stderr, "Golden VFS: %s refused: %s%c", key, reason, 10); return -1; }
    OpenFile *file = calloc(1, sizeof *file);
    if (!file) { free(afs); return -1; }
    file->archive = &vfs->archives[0]; file->owned = afs; file->data = afs; file->size = afs_size;
    if (digest_file(file, sha256) || snprintf(chain, chain_capacity, "golden-composed::%s::%s", path, partition->key) >= (int)chain_capacity) {
        release_file(user, file); return -1;
    }
    fprintf(stderr, "Golden VFS: %s -> %s (PS2 layout, %u members, %llu bytes)%c", key, path, (unsigned)partition->members, (unsigned long long)afs_size, 10);
    *size = afs_size; *handle = file;
    return 0;
}
/* PS2 files that Golden also ships under the same name but in an incompatible layout (sizes measured on the PS2 volume and on
 * the installed Golden data; the PS2 loader copies them into buffers sized for the PS2 file). Serving the Golden bytes as is
 * would overrun those buffers (a hidden boot of TITLE/TITLE.BIN as is crashed the title task), so each is refused by name until
 * its converter exists (TITLE.BIN and FLD_EFFECT.BIN have theirs now). Every row is a pending item, not a deviation. */
static const struct { const char *key, *reason; } pending_converters[] = {
    {"CARD/PSC_BASIC.BIN", "card table: PS2 242456 bytes vs Golden 235008 bytes, no converter yet (pending:golden-converter-psc-basic-bin)"}};
static int open_file(void *user, const char *key, size_t *size, void **handle,
                     char *chain, size_t chain_capacity, char sha256[65])
{
    GoldenVfs *vfs = user;
    for (size_t i = 0; i < sizeof pending_converters / sizeof pending_converters[0]; ++i)
        if (upper_equals(strip_label(key), pending_converters[i].key)) {
            p4_golden_gate_log(P4_GOLDEN_GATE_ASSET, key, pending_converters[i].reason);
            return 1;
        }
    {
        /* BUSTUP/<name>.BIN (bustup-golden-vs-ps2.md): Golden's portrait of the same name converted to the PS2 BIN (Golden's body and its blink strip, 255 colours each);
         * a name Golden does not have, or a body that is not 1024 x 1024 RGBA32, is a transparent shell of the PS2 shape */
        const char *plain = strip_label(key);
        size_t length = strlen(plain);
        if (length > 11 && length < 40 && !strncmp(plain, "BUSTUP/", 7) && !strchr(plain + 7, '/') && upper_equals(plain + length - 4, ".BIN")) {
            uint8_t *shell = NULL;
            size_t shell_size = 0;
            const char *how = "generated transparent portrait shell (labelled stage-A deviation: no Golden portrait of this name)";
            OpenFile *file = calloc(1, sizeof *file);
            if (!file) return -1;
            {
                char suffix[40], member[64];
                const char *name = plain + 7;                              /* "B33_1_0.BIN" */
                const size_t n = length - 7 - 4;                           /* "B33_1_0" */
                if (n >= 2 && n - 1 < sizeof suffix && (name[0] == 'B' || name[0] == 'b')) {
                    unsigned character = 0;
                    size_t k = 0;
                    for (; k + 1 < n; ++k) suffix[k] = (char)(name[1 + k] >= 'A' && name[1 + k] <= 'Z' ? name[1 + k] + 32 : name[1 + k]);
                    suffix[k] = 0;
                    for (k = 0; suffix[k] >= '0' && suffix[k] <= '9' && k < 5; ++k) character = character * 10 + (unsigned)(suffix[k] - '0');
                    snprintf(member, sizeof member, "bustup/b%s.bin", suffix);
                    OpenFile *golden = NULL;
                    if (!fetch_member(vfs, member, &golden)) {
                        char reason[160];
                        const int converted = p4_golden_bustup_to_ps2(golden->data, golden->size, character, suffix, &shell, &shell_size, reason, sizeof reason);
                        release_file(NULL, golden);
                        if (!converted) how = "Golden portrait converted to the PS2 body + blink strip BIN (labelled stage-A deviation: 255 colours each)";
                        else shell = NULL;
                    }
                }
            }
            if (!shell && p4_golden_bustup_shell(plain + 7, &shell, &shell_size)) { free(file); return -1; }
            file->archive = &vfs->archives[0]; file->owned = shell; file->data = shell; file->size = shell_size;
            if (digest_file(file, sha256) || snprintf(chain, chain_capacity, "golden-generated::%s", plain) >= (int)chain_capacity) {
                release_file(user, file); return -1;
            }
            {
                uint32_t heap_capacity = 0, heap_break = heap_probe ? heap_probe(&heap_capacity) : 0;
                fprintf(stderr, "Golden VFS: %s -> %s, %llu bytes (guest heap break %u of %u KiB)%c", key, how, (unsigned long long)shell_size, (unsigned)(heap_break / 1024), (unsigned)(heap_capacity / 1024), 10);
            }
            *size = shell_size; *handle = file;
            return 0;
        }
    }
    const char *transparent = transparent_tmx(strip_label(key));
    if (transparent) {
        OpenFile *file = calloc(1, sizeof *file);
        unsigned char *bytes = malloc(DEBUG_ATLAS_SIZE);
        if (!file || !bytes) { free(file); free(bytes); return -1; }
        debug_atlas_bytes(bytes);
        file->archive = &vfs->archives[0]; file->owned = bytes; file->data = bytes; file->size = DEBUG_ATLAS_SIZE;
        if (digest_file(file, sha256) || snprintf(chain, chain_capacity, "golden-generated::%s", transparent) >= (int)chain_capacity) {
            release_file(user, file); return -1;
        }
        fprintf(stderr, "Golden VFS: %s -> generated transparent TMX0 (labelled stage-A deviation: Golden ships no %s)%c", key, transparent, 10);
        *size = DEBUG_ATLAS_SIZE; *handle = file;
        return 0;
    }
    {
        AfsPartition voice_scratch;
        const AfsPartition *partition = afs_partition(strip_label(key), &voice_scratch);
        if (partition) return open_afs(vfs, user, partition, key, size, handle, chain, chain_capacity, sha256);
    }
    {
        unsigned char *gen = NULL;
        size_t gen_size = 0;
        char reason[160];
        int generated = -2;
        const char *event_name = !strncmp(strip_label(key), "SOUND/EVENT/EVE_", 16) ? strip_label(key) + 16 : NULL;
        const char *env_name = !strncmp(key, "ENV/ENV_", 8) ? key + 8 : NULL;   /* ENV_301..366: the cue of the same number (bgm-content-fingerprint section 7) */
        if (bgm_builder && (event_name || env_name || !strncmp(key, "BGM/", 4))) {
            /* real music: BGM/NN.ADX -> the cue of the track (bgm-golden-vs-ps2.md), HCA decoded and re-encoded as the PS2 ADX the guest streams.
             * SOUND/EVENT/EVE_nnn.ADX (event music and jingles) -> the cue 1000 + nnn of the same cue sheet (305 of the 307 PS2 files have the Golden cue of the same
             * name, bgm-content-fingerprint-golden-vs-ps2.md section 7); a track number of 1000 or more is that cue id */
            const char *name = event_name ? event_name : env_name ? env_name : key + 4;
            unsigned track = 0, digits = 0;
            while (name[digits] >= '0' && name[digits] <= '9' && digits < 4) track = track * 10 + (unsigned)(name[digits++] - '0');
            if ((digits == 2 || digits == 3) && !upper_equals(name + digits, ".ADX")) digits = 0;
            if (event_name) { if (digits == 3) track += 1000; else digits = 0; }
            if (env_name && digits != 3) digits = 0;
            if (digits == 2 || digits == 3) {
                BgmContext context;
                P4GoldenBgmSource bgm;
                clock_t began = clock();
                /* a converted track is kept in the file cache (the guest opens a track several times in a row): synthetic entry, never an archive offset */
                P4GoldenCpkEntry slot;
                memset(&slot, 0, sizeof slot);
                slot.offset = 0x4247000000000000ull | track; slot.size = slot.extract = 0x4247u;
                Cached *hit = cache_get(&vfs->archives[0], &slot);
                int ready = hit ? 0 : bgm_context_open(vfs, &context, &bgm);
                int built = hit ? 0 : ready ? 1 : bgm_builder(&bgm, track, &gen, &gen_size, reason, sizeof reason);
                if (!built) {
                    OpenFile *file = calloc(1, sizeof *file);
                    if (!file) { if (hit) --hit->refs; free(gen); return -1; }
                    file->archive = &vfs->archives[0];
                    if (hit) { gen = hit->bytes; gen_size = hit->size; file->cache = hit; file->data = hit->bytes; file->size = hit->size; }
                    else {
                        file->cache = cache_put(&vfs->archives[0], &slot, gen, gen_size);
                        if (!file->cache) file->owned = gen;
                        file->data = gen; file->size = gen_size;
                    }
                    if (digest_file(file, sha256) || snprintf(chain, chain_capacity, "golden-bgm::%s", strip_label(key)) >= (int)chain_capacity) {
                        release_file(user, file); return -1;
                    }
                    fprintf(stderr, "Golden VFS: %s -> Golden music (track %u, HCA decoded, PS2 ADX %llu bytes, %ld ms)%c", key, track, (unsigned long long)gen_size, (long)((clock() - began) * 1000 / CLOCKS_PER_SEC), 10);
                    *size = gen_size; *handle = file;
                    return 0;
                }
                if (built < 0 || ready < 0)
                    fprintf(stderr, "Golden VFS: %s: Golden music unavailable (%s), silent stand-in%c", key, ready < 0 ? "archive error" : reason, 10);
            }
        }
        if (generated == -2) generated = p4_golden_generated_boot_file(!strncmp(key, "BGM/", 4) ? key : strip_label(key), &gen, &gen_size, reason, sizeof reason);
        if (generated < 0) { fprintf(stderr, "Golden VFS: %s refused: %s%c", key, reason, 10); return -1; }
        if (!generated) {
            OpenFile *file = calloc(1, sizeof *file);
            if (!file) { free(gen); return -1; }
            file->archive = &vfs->archives[0]; file->owned = gen; file->data = gen; file->size = gen_size;
            if (digest_file(file, sha256) || snprintf(chain, chain_capacity, "golden-generated::%s", strip_label(key)) >= (int)chain_capacity) {
                release_file(user, file); return -1;
            }
            fprintf(stderr, "Golden VFS: %s -> generated stage-A stand-in, %llu bytes (labelled deviation: Golden has no counterpart)%c", key, (unsigned long long)gen_size, 10);
            *size = gen_size; *handle = file;
            return 0;
        }
    }
    if (volume_image(strip_label(key))) {
        OpenFile *file = calloc(1, sizeof *file);
        if (!file) return -1;
        file->archive = &vfs->archives[0]; file->data = (const unsigned char *)""; file->size = 0;
        if (digest_file(file, sha256) || snprintf(chain, chain_capacity, "golden-volume::%s", key) >= (int)chain_capacity) {
            release_file(user, file); return -1;
        }
        *size = 0; *handle = file;
        return 0;
    }
    const char *golden_key = NULL;
    Route route = effect_route(strip_label(key), &golden_key);
    const char *keys[2] = {key, strip_label(key)};
    if (route) keys[0] = keys[1] = golden_key;
    for (size_t k = 0; k < 2; ++k) {
        if (k && keys[0] == keys[1]) break;
        for (size_t i = 0; i < ARCHIVES; ++i) {
            Archive *archive = &vfs->archives[i];
            P4GoldenCpkEntry entry;
            size_t prefix = 0;
            int found = find(archive, keys[k], &entry, &prefix);
            if (found < 0) return -1;
            if (found) continue;
            OpenFile *file = calloc(1, sizeof *file);
            if (!file) return -1;
            if (load(archive, &entry, file) || (keys[k][prefix] && nested(file, keys[k] + prefix + 1))) {
                release_file(user, file); return -1;
            }
            if (route && route_convert(vfs, route, file)) { release_file(user, file); return -1; }
            if (route != ROUTE_FILTER && route != ROUTE_SPR_PASS && route != ROUTE_PM && route != ROUTE_MAP_PASS && gate_refuses(file, key)) { release_file(user, file); return 1; }
            if (digest_file(file, sha256) || snprintf(chain, chain_capacity, "%s::%s", archive->name, keys[k]) >= (int)chain_capacity) {
                release_file(user, file); return -1;
            }
            *size = file->size; *handle = file;
            fprintf(stderr, "Golden VFS: %s -> %s size=%llu sha256=%s\n", key, chain, (unsigned long long)*size, sha256);
            return 0;
        }
    }
    fprintf(stderr, "Golden VFS: refused %s\n", key);
    return 1;
}
static int list_files(void *user, const char *directory, P4VfsVirtualVisitor visitor, void *visitor_user)
{
    GoldenVfs *vfs = user;
    static const char *const labels[] = {"DATA", "BTL", "BGM", "ENV", "ZZZZZ"};
    const char *dir = strip_label(directory);
    if (!*directory) {
        for (size_t i = 0; i < sizeof labels / sizeof labels[0]; ++i)
            if (visitor(labels[i], 1, 0, visitor_user)) return -1;
    } else {
        for (size_t i = 0; i < sizeof labels / sizeof labels[0]; ++i)
            if (!strcmp(directory, labels[i])) { dir = ""; break; }
    }
    size_t dir_len = strlen(dir);
    int any = !*dir;
    for (size_t a = 0; a < ARCHIVES; ++a) {
        P4GoldenCpk *cpk = &vfs->archives[a].cpk;
        if (!same_file(&vfs->archives[a])) return -1;
        for (uint32_t row = 0; row < cpk->utf.row_count; ++row) {
            const char *dir_name, *file_name;
            char path[KEY_CAP];
            uint64_t size;
            if (p4_golden_utf_str(&cpk->utf, row, "DirName", &dir_name) ||
                p4_golden_utf_str(&cpk->utf, row, "FileName", &file_name) ||
                p4_golden_utf_u64(&cpk->utf, row, "ExtractSize", &size) || size > LLONG_MAX) return -1;
            int n = snprintf(path, sizeof path, "%s%s%s", dir_name, *dir_name ? "/" : "", file_name);
            if (n < 0 || (size_t)n >= sizeof path) return -1;
            for (int i = 0; i < n; ++i)
                if (path[i] >= 'a' && path[i] <= 'z') path[i] = (char)(path[i] - 'a' + 'A');
            if (dir_len && (strncmp(path, dir, dir_len) || path[dir_len] != '/')) continue;
            char *child = path + dir_len + !!dir_len;
            char *slash = strchr(child, '/');
            if (slash) *slash = '\0';
            if (!*child) continue;
            any = 1;
            if (visitor(child, slash != NULL, slash ? 0 : (long long)size, visitor_user)) return -1;
        }
    }
    return any ? 0 : 1;
}
static int open_archives(GoldenVfs *vfs, const char *directory)
{
    static const char *const names[ARCHIVES] = {"data_e.cpk", "data.cpk", "data_movie.cpk", "sysdat.cpk"};
    char path[1200], reason[160];
    if (!directory || !*directory) return -1;
    for (size_t i = 0; i < ARCHIVES; ++i) {
        Archive *archive = &vfs->archives[i];
        archive->name = names[i];
        int n = snprintf(path, sizeof path, "%s/%s", directory, names[i]);
        if (n < 0 || (size_t)n >= sizeof path ||
            p4_golden_cpk_open(&archive->cpk, path, reason, sizeof reason) ||
            p4_os_file_identity(archive->cpk.file, &archive->identity)) return -1;
    }
    return 0;
}

static void close_archives(GoldenVfs *vfs)
{
    for (size_t i = 0; i < ARCHIVES; ++i) p4_golden_cpk_close(&vfs->archives[i].cpk);
}

static int export_voice_bank(GoldenVfs *vfs, const AfsPartition *bank, int japanese,
                             P4GoldenVoiceWriter write_bank, void *user)
{
    char source_path[96], output_path[32], reason[160] = "could not build AFS";
    unsigned char *awb = NULL, *afs = NULL;
    size_t awb_size = 0, afs_size = 0;
    snprintf(source_path, sizeof source_path, "sound/adx2/%s%s", japanese ? "" : "en/", bank->awb);
    snprintf(output_path, sizeof output_path, "DATA/%s", bank->key);
    int result = read_awb(vfs, source_path, &awb, &awb_size);
    if (result > 0) {
        fprintf(stderr, "%s unavailable; using the PS2 bank for %s\n", source_path, output_path);
        return 0;
    }
    if (result < 0) {
        fprintf(stderr, "%s: could not read Golden bank\n", source_path);
        return -1;
    }
    result = build_afs(awb, awb_size, bank->members, &afs, &afs_size, reason, sizeof reason);
    free(awb);
    if (result) {
        fprintf(stderr, "%s: %s\n", source_path, reason);
        return -1;
    }
    result = write_bank(user, output_path, afs, afs_size);
    free(afs);
    return result;
}

int p4_golden_cpk_export_voice(const char *directory, int japanese, P4GoldenVoiceWriter write_bank, void *user)
{
    GoldenVfs vfs = {0};
    int result = -1;
    if (!write_bank) return -1;
    if (open_archives(&vfs, directory)) {
        fprintf(stderr, "Could not open the Golden Steam archives in %s\n", directory ? directory : "(missing directory)");
        goto done;
    }
    for (size_t i = 0; i < sizeof afs_partitions / sizeof afs_partitions[0]; ++i)
        if (export_voice_bank(&vfs, afs_partitions + i, japanese, write_bank, user)) goto done;

    for (size_t i = 0; i < sizeof event_voice_counts / sizeof event_voice_counts[0]; ++i) {
        if (event_voice_counts[i].id == 490001) continue; /* Already exported as a field bank. */
        AfsPartition bank;
        snprintf(bank.key, sizeof bank.key, "SOUND/V%06u.AFS", (unsigned)event_voice_counts[i].id);
        snprintf(bank.awb, sizeof bank.awb, "v%06u.awb", (unsigned)event_voice_counts[i].id);
        bank.members = event_voice_counts[i].members;
        if (export_voice_bank(&vfs, &bank, japanese, write_bank, user)) goto done;
    }
    result = 0;
done:
    close_archives(&vfs);
    return result;
}

static int register_source(const char *directory, int hybrid, int dormant)
{
    P4VfsVirtualSource api = {open_file, read_file, release_file, list_files, &source, hybrid};
#ifdef NDEBUG
    if (hybrid) return -1;
#endif
    if (source.archives[0].cpk.file) return -1;
    memset(&source, 0, sizeof source);
    if (!open_archives(&source, directory) &&
        !(dormant ? vfs_virtual_register_dormant(&api) : vfs_virtual_register(&api))) return 0;
    close_archives(&source);
    return -1;
}

int p4_golden_cpk_vfs_register(const char *directory, int hybrid)
{
    return register_source(directory, hybrid, 0);
}

int p4_golden_cpk_vfs_register_dormant(const char *directory)
{
    int result = register_source(directory, 0, 1);
    if (!result) fprintf(stderr, "Golden VFS: dormant witness source registered; PS2 lookup unchanged\n");
    return result;
}

int p4_golden_cpk_vfs_start(void)
{
    char directory[1024];
    const char *setting = getenv("P4PC_GOLDEN_HYBRID");
    int hybrid = setting && *setting && strcmp(setting, "0");
#ifdef NDEBUG
    if (hybrid) {
        fprintf(stderr, "Golden VFS: hybrid fallback is unavailable in release builds\n");
        return -1;
    }
#endif
    if (p4_golden_locate(p4cfg_get("golden.install"), directory, sizeof directory)) return -1;
    if (hybrid) fprintf(stderr, "Golden VFS: HYBRID development disc fallback enabled\n");
    return p4_golden_cpk_vfs_register(directory, hybrid);
}

int p4_golden_cpk_vfs_dormant_requested(void)
{
    return getenv("P4PC_GOLDEN_VFS_DORMANT") != NULL;
}

int p4_golden_cpk_vfs_start_dormant(void)
{
    char directory[1024];
    if (p4_golden_locate(p4cfg_get("golden.install"), directory, sizeof directory)) return -1;
    return p4_golden_cpk_vfs_register_dormant(directory);
}
