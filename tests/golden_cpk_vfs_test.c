/* Synthetic archives only; driver owns and cleans up the fixture directory. */
#include "../src/platform/golden/golden_cpk_vfs.h"
#include "../src/platform/golden/golden_bgm.h"
#include "../src/platform/files/vfs.h"
#include "p4pc/content_digest.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "golden_cpk_vfs:%d: %s\n", __LINE__, #x); return 1; } } while (0)
static const char *voice_setting;
const char *p4cfg_get(const char *key) { return !strcmp(key, "golden.voice") ? voice_setting : NULL; }

static unsigned bgm_builds;
/* a stand-in for golden_bgm.c's builder: track 19 claims a cue (a 64-byte file whose first word counts the builds), 20 claims none, 21 fails */
static int fake_bgm(const struct P4GoldenBgmSource *source, unsigned track, unsigned char **out, size_t *out_size, char *reason, size_t capacity)
{
    (void)capacity;
    if (!source || !source->read_bank || source->bank_size != 16) return -1;
    if (track == 20) return 1;
    if (track == 21) { strcpy(reason, "fake failure"); return -1; }
    unsigned char *file = calloc(1, 64);
    file[0] = 0x80; file[3] = 0x24; file[4] = (unsigned char)++bgm_builds;
    *out = file; *out_size = 64;
    return 0;
}
int main(int argc, char **argv)
{
    char bytes[65536], hash[65];
    P4VfsOrigin origin;
    long long size;
    int is_dir;
    CHECK(argc == 2 || argc == 3 || argc == 5);
    if (argc == 5) {
        P4ContentDigest digest;
        CHECK(!strcmp(argv[2], "steam"));
        CHECK(!p4_golden_cpk_vfs_register(argv[1], 0) && !vfs_mount(NULL, NULL));
        int sample = vfs_open(argv[3], 0);
        CHECK(sample >= 0 && !vfs_origin(sample, &origin) && origin.kind == P4_VFS_GOLDEN);
        p4_content_digest_begin(&digest);
        int n;
        while ((n = vfs_read(sample, bytes, sizeof bytes)) > 0)
            p4_content_digest_update(&digest, bytes, (size_t)n);
        CHECK(n == 0);
        p4_content_digest_end(&digest, hash);
        CHECK(!strcmp(hash, argv[4]) && !strcmp(origin.sha256, argv[4]));
        CHECK(!vfs_close(sample));
        return 0;
    }
    if (argc == 3) {
        CHECK(!strcmp(argv[2], "dormant"));
        CHECK(!p4_golden_cpk_vfs_register_dormant(argv[1]));
        CHECK(!vfs_mount(NULL, argv[1]));
        int retail = vfs_open("foo.bin", 0);
        CHECK(retail >= 0 && vfs_read(retail, bytes, sizeof bytes) == 6 && !memcmp(bytes, "retail", 6));
        CHECK(!vfs_origin(retail, &origin) && origin.kind == P4_VFS_DEVELOPER);
        CHECK(!vfs_close(retail));
        puts("golden_cpk_vfs dormant: ok");
        return 0;
    }
    CHECK(!p4_golden_cpk_vfs_register(argv[1], 0));
    CHECK(!vfs_mount(NULL, NULL));
    int fd = vfs_open("DATA/foo.bin", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 6 && !memcmp(bytes, "locale", 6));
    CHECK(!vfs_origin(fd, &origin) && origin.kind == P4_VFS_GOLDEN);
    p4_content_digest("locale", 6, hash);
    CHECK(origin.sha256 && !strcmp(origin.sha256, hash));
    CHECK(origin.chain && !strcmp(origin.chain, "data_e.cpk::FOO.BIN"));
    CHECK(vfs_is_override(fd) && !vfs_close(fd));
    fd = vfs_open("data/stuff.pack/inner.bin", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 5 && !memcmp(bytes, "inner", 5));
    CHECK(!vfs_close(fd));
    fd = vfs_open("stuff.pack/inner.pack/deep.bin", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 4 && !memcmp(bytes, "deep", 4));
    CHECK(!vfs_close(fd));
    /* VOL \EFFECT\: EFFPACK.BIN is rebuilt into the PS2 archive container, Z0.TMX is served as is (init_free.bin members). */
    fd = vfs_open("DATA/EFFECT/EFFPACK.BIN", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 4 * 0x100 + 64 + 128 + 128);
    CHECK(!strcmp(bytes, "be_0001.tmx") && (unsigned char)bytes[0xFC] == 64 && (unsigned char)bytes[0x100] == 0x40);
    CHECK(!strcmp(bytes + 0x100 + 64, "be_0002.tmx") && (unsigned char)bytes[0x100 + 64 + 0xFC] == 74);
    CHECK(!strcmp(bytes + 0x200 + 64 + 128, "be_0003.tmx") && (unsigned char)bytes[0x200 + 64 + 128 + 0xFC] == 84);
    CHECK(bytes[0x300 + 64 + 128 + 128] == 0);
    CHECK(!vfs_origin(fd, &origin) && origin.kind == P4_VFS_GOLDEN && origin.chain && strstr(origin.chain, "init_free.bin"));
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/effect/z0.tmx", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 10 && !memcmp(bytes, "z0-texture", 10));
    CHECK(!vfs_close(fd));
    /* SHADOW_S.BED as is, CORSOL_08.TMX the transparent placeholder, EVENT/CMM.BIN the rebuilt community archive. */
    fd = vfs_open("BTL/BATTLE/EFFECT/SHADOW_S.BED", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 13 && !memcmp(bytes, "BED400-shadow", 13));
    CHECK(!vfs_close(fd));
    fd = vfs_open("BTL/BATTLE/PANEL/CORSOL_08.TMX", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 0x8080 && !memcmp(bytes + 8, "TMX0", 4) && bytes[0x16] == 0x14);
    for (int i = 0x40; i < 0x8080; ++i) CHECK(bytes[i] == 0);
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/EVENT/CMM.BIN", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) > 28 * 0x100);
    CHECK(!strcmp(bytes, "cmmFormat.dat") && !strcmp(bytes + 0x100 + 0x40, "cmmName.dat"));
    CHECK(!vfs_origin(fd, &origin) && origin.chain && strstr(origin.chain, "init.bin/event/cmm.bin"));
    CHECK(!vfs_close(fd));
    /* Plain init.bin members, and the rebuilt help archive (nine PS2 banks; the Golden-only ones dropped). */
    fd = vfs_open("DATA/EVENT/NPC_DEF.DAT", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 12 && !memcmp(bytes, "npc-def-rows", 12));
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/FIELD/F_ICON01.EPL", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 8 && !memcmp(bytes, "f-icon-1", 8));
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/HELP/DATMSG.PAK", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 9 * (0x100 + 0x40) + 0x100 && !strcmp(bytes, "datWeaponHelp.bmd"));
    CHECK(!vfs_close(fd));
    /* Second wave: the field filter table (74752 bytes, FLD family gate bypassed), same-name TMX members as is, generated stand-ins. */
    fd = vfs_open("DATA/FIELD/FILTER.FLD", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) > 0 && bytes[0] == 5);
    CHECK(!vfs_origin(fd, &origin) && origin.kind == P4_VFS_GOLDEN && origin.chain && strstr(origin.chain, "init_free.bin/field/FILTER.FLD"));
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/FIELD/FLDMP_M0.TMX", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 10 && !memcmp(bytes, "fldmp0-tmx", 10));
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/SMAP/SYMBOL/SMAP_P.TMX", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 10 && !memcmp(bytes, "smap-p-tmx", 10));
    CHECK(!vfs_close(fd));
    /* The PS2 movie names Golden does not have: P4CTOP2 (_E) plays P4CTOP3 (_E), P4SR plays P4CT042 (the _E variant is absent in the fixture: refused by name). */
    fd = vfs_open("DATA/MOVIE/P4CTOP2_E.USM", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 12 && !memcmp(bytes, "top3-e-movie", 12));
    CHECK(!vfs_origin(fd, &origin) && origin.kind == P4_VFS_GOLDEN && origin.chain && strstr(origin.chain, "data/movie/P4CTOP3_E.usm"));
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/MOVIE/P4SR.USM", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 11 && !memcmp(bytes, "staff-movie", 11));
    CHECK(!vfs_close(fd));
    CHECK(vfs_open("DATA/MOVIE/P4CTOP2.USM", 0) < 0 && vfs_open("DATA/MOVIE/P4SR_E.USM", 0) < 0);
    /* The field route: the P00 pack (ENV/CMR converted, +900 aliased), the empty P01 stand-in and the PM files (safe as is, one padded, one refused by name). */
    fd = vfs_open("DATA/FIELD/PACK/F008_003.P00", 0);
    {
        static char pack[16384];
        int n = fd >= 0 ? vfs_read(fd, pack, sizeof pack) : -1;
        CHECK(n > 0 && !strcmp(pack, "f008.bf") && strstr(pack + 0x100, "script") == pack + 0x100);
        int found_903 = 0, found_env = 0;
        for (int at = 0; at + 0x100 <= n && pack[at]; ) {
            unsigned msize = (unsigned char)pack[at + 0xFC] | (unsigned char)pack[at + 0xFD] << 8 | (unsigned char)pack[at + 0xFE] << 16;
            if (!strcmp(pack + at, "f008_903.ENV")) found_903 = msize == 1024;
            if (!strcmp(pack + at, "f008_003.ENV")) found_env = msize == 1024 && pack[at + 0x100 + 4] == 8 && pack[at + 0x100 + 5] == 0 && pack[at + 0x100 + 6] == 1;
            at += 0x100 + (int)((msize + 63) / 64 * 64);
        }
        CHECK(found_903 && found_env);
    }
    CHECK(fd >= 0 && !vfs_origin(fd, &origin) && origin.chain && strstr(origin.chain, "field/pack/fd008_003.arc") && !vfs_close(fd));
    /* dungeon floors: the PS2 minors 001/002 are served from Golden's merged minor-000 pack; a dropped minor (f067_003) from the nearest lower one; a pack Golden lacks is refused */
    fd = vfs_open("DATA/FIELD/PACK/F041_002.P00", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) > 0 && !strcmp(bytes, "f041.bf") && !vfs_origin(fd, &origin) && strstr(origin.chain, "fd041_000.arc") && !vfs_close(fd));
    fd = vfs_open("DATA/FIELD/PACK/F067_003.P00", 0);
    CHECK(fd >= 0 && !vfs_origin(fd, &origin) && strstr(origin.chain, "fd067_002.arc") && !vfs_close(fd));
    fd = vfs_open("DATA/FIELD/PACK/F041_001.P01", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) > 0 && !strcmp(bytes, "f041_001.rws") && !vfs_close(fd));
    CHECK(vfs_open("DATA/FIELD/PACK/F013_007.P00", 0) == -1 && vfs_open("DATA/FIELD/PACK/F050_001.P00", 0) == -1);
    fd = vfs_open("DATA/FIELD/PACK/F008_003.P01", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 0x100 + 0x100 + 0x40 && !strcmp(bytes, "f008_003.rws") && !vfs_close(fd));
    CHECK(vfs_open("DATA/FIELD/PACK/F009_001.P00", 0) == -1 && vfs_open("DATA/FIELD/PACK/F009_001.P01", 0) == -1);
    /* Golden's own field model (the native scenery route asks FIELD/MODEL/Fnnn_mmm.AMD): member fNNN_MMM.AMD of field/pack/fNNN_MMM.arc, as it is */
    fd = vfs_open("FIELD/MODEL/F008_003.AMD", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 21 && !memcmp(bytes, "AMD-field-model-bytes", 21) && !vfs_origin(fd, &origin) && strstr(origin.chain, "f008_003.arc") && !vfs_close(fd));
    CHECK(vfs_open("FIELD/MODEL/F009_001.AMD", 0) == -1 && vfs_open("FIELD/MODEL/F008_3.AMD", 0) == -1);
    /* a dungeon floor piece: member fNNN_PPP.AMD of the floor's model arc fNNN_kkk.arc (route form Fnnn_ppp_k.AMD) */
    fd = vfs_open("FIELD/MODEL/F041_004_1.AMD", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 17 && !memcmp(bytes, "AMD-floor-piece-4", 17) && !vfs_close(fd));
    CHECK(vfs_open("FIELD/MODEL/F041_004_0.AMD", 0) == -1 && vfs_open("FIELD/MODEL/F041_004_3.AMD", 0) == -1 && vfs_open("FIELD/MODEL/F008_003_0.AMD", 0) == -1);
    fd = vfs_open("DATA/EVENT/E100/E101_001.PM1", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 0x80 && !memcmp(bytes + 8, "PMD1", 4) && !vfs_close(fd));
    fd = vfs_open("DATA/EVENT/E550/E550_080.PM1", 0);
    CHECK(fd >= 0 && vfs_seek(fd, 0, 2) == 6384 && !vfs_close(fd));
    CHECK(vfs_open("DATA/EVENT/E100/E101_001.PM2", 0) == -1);
    fd = vfs_open("DATA/SPU/COMSE.HD", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 5428 && !memcmp(bytes, "IECS", 4));
    CHECK(!vfs_origin(fd, &origin) && origin.chain && !strcmp(origin.chain, "golden-generated::SPU/COMSE.HD"));
    CHECK(!vfs_close(fd));
    /* Same-name Golden files in another layout that still have no converter are refused by name, never served as is (they overrun the PS2 buffers). */
    /* The field transition effect is generated: the empty effect of the PS2 shape (0x90 bytes, part count 0, the array offset 0x90 at +0x88), whatever Golden's own file holds. */
    fd = vfs_open("DATA/FIELD/TRAEST.EPL", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 0x90 && (unsigned char)bytes[0x88] == 0x90 && bytes[0x80] == 0 && bytes[0x8C] == 0 && memcmp(bytes, "golden-traest", 13));
    CHECK(!vfs_close(fd));
    /* Third wave: the title archive (18 PS2 members, models carry the field base model), the field data task files, the map sprites. */
    fd = vfs_open("DATA/TITLE/TITLE.BIN", 0);
    CHECK(fd >= 0 && (size = vfs_read(fd, bytes, sizeof bytes)) > 0x100 * 18 && size < 2552320 && !strcmp(bytes, "p4_tittle01.spr"));
    CHECK(!vfs_origin(fd, &origin) && origin.chain && strstr(origin.chain, "title/title.bin"));
    {   /* tc03.RMD carries Golden's third title character (the model-memory seam proves identity against TITLE/MODEL/TC03.RMD); the shadow models carry the field base model */
        static const unsigned char want[26] = {'C', 'H', 'N', 'K', 1, 0, 0, 0, 'M', 'O', 'D', 'E', 'L', '_', 'D', 'A', 'T', 'A', 3, 3, 3, 3, 3, 3, 3, 3};
        int tc03 = 0, base = 0;
        for (int at = 0; at + 26 <= size; ++at) {
            tc03 |= !memcmp(bytes + at, want, 26);
            base |= !memcmp(bytes + at + 18, "base-model", 10);
        }
        CHECK(tc03 && base);
    }
    CHECK(!vfs_close(fd));
    fd = vfs_open("TITLE/MODEL/TC03.RMD", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 26 && bytes[25] == 3 && !vfs_close(fd));
    CHECK(vfs_open("TITLE/MODEL/TC09.RMD", 0) == -1 && vfs_open("TITLE/MODEL/TC00.RMD", 0) == -1);
    fd = vfs_open("DATA/FIELD/BASE.RMD", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 18 + 10 && !memcmp(bytes, "CHNK", 4) && !memcmp(bytes + 18, "base-model", 10));
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/FIELD/FLD_SMAP.BIN", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) > 0 && !strcmp(bytes, "smap01.tmx") && !strcmp(bytes + (0x100 + 0x80 + 512 + 0x3F) / 0x40 * 0x40, "smap02.tmx"));
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/FIELD/FLD_EFFECT.BIN", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 0x100 + 128 + 0x100 + 128 + 0x100 && !strcmp(bytes, "ENCONT_N.EPL") && !strcmp(bytes + 0x180, "F_HAKEN.EPL"));
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/FIELD/FLD_LMAP2.BIN", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) > 0 && !strcmp(bytes, "l_map_s_dou.spr"));
    CHECK(!vfs_close(fd));
    CHECK(vfs_open("DATA/FIELD/FLD_LMAP3.BIN", 0) == -1);                          /* l_map_02.arc is not in the fixture */
    fd = vfs_open("DATA/FIELD/TABLE/ENEMY.BIN", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 800 && bytes[0] == 9);
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/FIELD/TABLE/DUNGEON.BIN", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 160 && bytes[0] == 8);
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/FIELD/TABLE/COMUTBL.BIN", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 12 + 132 * 2);
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/SMAP/FLD_MAP_01.SPR", 0);                                  /* proven equal where the draw reads it: the SPR family gate does not apply */
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 28896 && !memcmp(bytes + 8, "SPR0", 4));
    CHECK(!vfs_close(fd));
    fd = vfs_open("BGM/19.ADX", 0);                                                /* every PS2 BGM track is the silent ADX stand-in */
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) > 0x28 && (unsigned char)bytes[0] == 0x80 && bytes[1] == 0 && bytes[3] == 0x24 && bytes[0x26] == 'R');
    CHECK(!vfs_origin(fd, &origin) && origin.chain && strstr(origin.chain, "golden-generated::19.ADX"));
    CHECK(!vfs_close(fd));
    CHECK(vfs_open("BGM/116.ADX", 0) == -1 && vfs_open("BGM/1.ADX", 0) == -1 && vfs_open("BGM/19.WAV", 0) == -1);
    /* a registered BGM builder: a claimed track is the builder's file and is kept in the file cache across opens, an unclaimed track and a failure are the silent stand-in */
    p4_golden_cpk_vfs_set_bgm_builder(fake_bgm);
    fd = vfs_open("BGM/19.ADX", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 64 && (unsigned char)bytes[0] == 0x80 && bytes[4] == 1);
    CHECK(!vfs_origin(fd, &origin) && origin.chain && !strcmp(origin.chain, "golden-bgm::19.ADX"));
    int again = vfs_open("BGM/19.ADX", 0);                                         /* opened twice at once: one build */
    CHECK(again >= 0 && vfs_read(again, bytes, sizeof bytes) == 64 && bytes[4] == 1 && bgm_builds == 1);
    CHECK(!vfs_close(fd) && !vfs_close(again));
    fd = vfs_open("BGM/19.ADX", 0);                                                /* and after both are closed: still the cached file */
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 64 && bytes[4] == 1 && bgm_builds == 1 && !vfs_close(fd));
    fd = vfs_open("BGM/20.ADX", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) > 0x28 && bytes[0x26] == 'R' && !vfs_origin(fd, &origin) && strstr(origin.chain, "golden-generated::20.ADX") && !vfs_close(fd));
    fd = vfs_open("BGM/21.ADX", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) > 0x28 && !vfs_origin(fd, &origin) && strstr(origin.chain, "golden-generated::21.ADX") && !vfs_close(fd));
    p4_golden_cpk_vfs_set_bgm_builder(NULL);
    fd = vfs_open("DATA/SMAP/I_MINI_MAP01.SPR", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 17648 && !memcmp(bytes + 8, "SPR0", 4) && bytes[0x14] == 3 && bytes[0x16] == 14);
    CHECK(!vfs_origin(fd, &origin) && origin.chain && !strcmp(origin.chain, "golden-generated::SMAP/I_MINI_MAP01.SPR"));
    CHECK(!vfs_close(fd));
    fd = vfs_open("DATA/CAMP/ICON.BIN", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 0x100 + 192 + 0x100 && !strcmp(bytes, "icon.ico"));
    CHECK(!vfs_close(fd));
    /* The battle sound partitions are generated PS2-layout AFS files of Golden's voice waves (wave id == member index, PS2 member count). */
    {
        static unsigned char afs[8u << 20];
        static const struct { const char *key; unsigned members; unsigned char en_tag, ja_tag; } parts[] = {
            {"DATA/SOUND/BTLMEM.AFS", 1372, 0x10, 0x50}, {"DATA/SOUND/BTLHLP_R.AFS", 644, 0x20, 0x60}, {"DATA/SOUND/BTLHLP_K.AFS", 445, 0x30, 0},
            {"DATA/SOUND/V490001.AFS", 374, 0x70, 0},
            /* the event voice partitions Vnnnnnn.AFS: PS2 member count from the table, the Golden bank may have more waves (104001: 23 for 17) */
            {"DATA/SOUND/V101001.AFS", 7, 0x80, 0}, {"DATA/SOUND/V104001.AFS", 17, 0x90, 0}};
        for (unsigned voice = 0; voice < 2; ++voice) {
            voice_setting = voice ? "ja" : NULL;
            for (unsigned p = 0; p < 6; ++p) {
                if (voice && !parts[p].ja_tag) { CHECK(vfs_open(parts[p].key, 0) == -1); continue; }
                fd = vfs_open(parts[p].key, 0);
                CHECK(fd >= 0);
                long long total = 0; int n;
                while ((n = vfs_read(fd, (char *)afs + total, (size_t)(sizeof afs - (size_t)total))) > 0) total += n;
                CHECK(n == 0 && !memcmp(afs, "AFS", 4) && afs[4] == (parts[p].members & 255) && afs[5] == (parts[p].members >> 8) && !afs[6] && !afs[7]);
                CHECK(!vfs_origin(fd, &origin) && origin.chain && strstr(origin.chain, "golden-composed::sound/adx2/"));
                CHECK(!vfs_close(fd));
                /* the model of ADXF's table read: contiguous sectors from the first member, 16-bit sector table, PS2 count only */
                size_t first = ((size_t)8 + 8u * parts[p].members + 8 + 2047) / 2048 * 2048, pos = first;
                CHECK(((unsigned)afs[8] | (unsigned)afs[9] << 8 | (unsigned)afs[10] << 16 | (unsigned)afs[11] << 24) == first);
                for (unsigned i = 0; i < parts[p].members; ++i) {
                    const unsigned char *e = afs + 8 + 8 * i;
                    size_t off = (size_t)e[0] | (size_t)e[1] << 8 | (size_t)e[2] << 16 | (size_t)e[3] << 24;
                    size_t sz = (size_t)e[4] | (size_t)e[5] << 8 | (size_t)e[6] << 16 | (size_t)e[7] << 24;
                    unsigned char tag = (unsigned char)((voice ? parts[p].ja_tag : parts[p].en_tag) + i % 7);
                    CHECK(off == pos && sz == 20 + (i * 37) % 4000 && afs[off] == tag && afs[off + sz - 1] == tag);
                    for (size_t b = sz; b < (sz + 2047) / 2048 * 2048; ++b) CHECK(afs[off + b] == 0);
                    pos += (sz + 2047) / 2048 * 2048;
                }
                CHECK((size_t)total == pos);   /* the extra Golden-only waves are not served */
            }
        }
        voice_setting = NULL;
        CHECK(vfs_open("DATA/SOUND/BTLMEM.BIN", 0) == -1 && vfs_open("DATA/OTHER/X.AFS", 0) == -1);
        CHECK(vfs_open("DATA/SOUND/V999999.AFS", 0) == -1 && vfs_open("DATA/SOUND/V10100A.AFS", 0) == -1 && vfs_open("DATA/SOUND/V0101001.AFS", 0) == -1);
    }
    fd = vfs_open("compressed.bin", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 300);
    for (int i = 0; i < 300; ++i) CHECK(bytes[i] == 'x');
    CHECK(!vfs_close(fd));
    CHECK(vfs_open("missing.bin", 0) == -1 && vfs_open("foo.bin", 1) == -1);
    fd = vfs_open("DATA/FONT/SIZE12/F11_001.TMX", 0);
    CHECK(fd >= 0 && vfs_read(fd, bytes, sizeof bytes) == 0x8080);
    CHECK(!memcmp(bytes + 8, "TMX0", 4) && (unsigned char)bytes[0x13] == 1 && (unsigned char)bytes[0x15] == 1 && bytes[0x16] == 0x14);
    for (int i = 0x40; i < 0x8080; ++i) CHECK(bytes[i] == 0);
    CHECK(!vfs_origin(fd, &origin) && origin.kind == P4_VFS_GOLDEN && !strcmp(origin.chain, "golden-generated::FONT/SIZE12/F11_001.TMX"));
    CHECK(!vfs_close(fd));
    CHECK(vfs_open("DATA/FONT/SIZE12/F11_002.TMX", 0) == -1);
    CHECK(!vfs_stat("data/foo.bin", &is_dir, &size) && !is_dir && size == 6);
    CHECK(!vfs_stat("data", &is_dir, &size) && is_dir);
    int dir = vfs_dir_open("data");
    CHECK(dir >= 0);
    int seen = 0;
    while (vfs_dir_next(dir, bytes, sizeof bytes, &is_dir, &size) > 0)
        if (!strcmp(bytes, "FOO.BIN")) seen = 1;
    CHECK(seen && !vfs_dir_close(dir));
    puts("golden_cpk_vfs: ok");
    return 0;
}
