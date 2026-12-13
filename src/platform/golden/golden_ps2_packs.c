#include "golden_ps2_packs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { ENTRY = 0x100, NAMEFIELD = 0xFC, ALIGN = 0x40, PAK_MAX = 256 };

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static int refuse(char *reason, size_t capacity, const char *text)
{
    if (reason && capacity) snprintf(reason, capacity, "%s", text);
    return -1;
}

/* ---- containers ------------------------------------------------------------------------ */

typedef struct Member { char name[33]; const uint8_t *bytes; size_t size; } Member;
/* PAK v2: u32 count, then count x {char name[32]; u32 size; payload}; no padding, no terminator; consumed exactly. */
static int parse_pak2(const uint8_t *data, size_t size, Member *members, unsigned *count, char *reason, size_t capacity)
{
    if (!data || size < 4) return refuse(reason, capacity, "pack missing or truncated");
    uint32_t n = rd32(data);
    size_t off = 4;
    if (!n || n > PAK_MAX) return refuse(reason, capacity, "pack member count out of range");
    for (uint32_t i = 0; i < n; ++i) {
        if (size - off < 36) return refuse(reason, capacity, "pack member header truncated");
        uint32_t z = rd32(data + off + 32);
        if (z > size - off - 36) return refuse(reason, capacity, "pack member runs past the end");
        memcpy(members[i].name, data + off, 32); members[i].name[32] = 0;
        members[i].bytes = data + off + 36; members[i].size = z;
        off += 36 + z;
    }
    if (off != size) return refuse(reason, capacity, "trailing bytes after the last pack member");
    *count = n;
    return 0;
}
typedef struct Piece { const char *name; const uint8_t *bytes; size_t size; } Piece;
static size_t padded(size_t n) { return (n + ALIGN - 1) / ALIGN * ALIGN; }
static int write_archive(const Piece *pieces, unsigned count, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    size_t total = ENTRY;
    for (unsigned i = 0; i < count; ++i) {
        if (strlen(pieces[i].name) >= NAMEFIELD) return refuse(reason, capacity, "member name too long");
        total += ENTRY + padded(pieces[i].size);
    }
    uint8_t *pack = calloc(1, total);
    if (!pack) return refuse(reason, capacity, "out of memory");
    size_t at = 0;
    for (unsigned i = 0; i < count; ++i) {
        memcpy(pack + at, pieces[i].name, strlen(pieces[i].name));
        wr32(pack + at + NAMEFIELD, (uint32_t)pieces[i].size);
        if (pieces[i].size) memcpy(pack + at + ENTRY, pieces[i].bytes, pieces[i].size);
        at += ENTRY + padded(pieces[i].size);
    }
    *out = pack; *out_size = total;
    return 0;
}
static int ieq(const char *a, const char *b)
{
    for (; *a && *b; ++a, ++b) {
        char x = *a >= 'a' && *a <= 'z' ? (char)(*a - 32) : *a, y = *b >= 'a' && *b <= 'z' ? (char)(*b - 32) : *b;
        if (x != y) return 0;
    }
    return !*a && !*b;
}

/* ---- event/icon.bin ---------------------------------------------------------------------- */

enum { EPL_ROOT = 0x90, EPL_PART = 0xC0, EPL_MAX_VERSION = 210, EPL_MAX_KIND = 32 };
/* Checked decode of the EPL file form plus the builder rules of 0x484BB0 (event-icon-bin-golden-vs-ps2.md section 5).
 * Returns 0 = builds, 1 = a part the builder cannot build, -1 = malformed file. */
static int epl_verdict(const uint8_t *epl, size_t size)
{
    if (size < EPL_ROOT) return -1;
    int32_t count = (int32_t)rd32(epl + 0x80);
    uint32_t array = rd32(epl + 0x88), first = rd32(epl + 0x8C);
    if (count < 0 || first != 0 || (uint64_t)array + (uint64_t)count * EPL_PART > size) return -1;
    int unbuildable = 0;
    for (int32_t i = 0; i < count; ++i) {
        size_t base = array + (size_t)i * EPL_PART;
        uint32_t flags = rd32(epl + base + 0x98), ref = rd32(epl + base + 0x90);
        if (flags & 1) { if (ref >= (uint32_t)i) return -1; continue; }
        if ((uint64_t)ref + 0x2C > size) return -1;
        const uint8_t *d = epl + ref;
        uint32_t version = rd32(d), kind = rd16(d + 4), po = rd32(d + 16), pl = rd32(d + 20), akind = rd16(d + 28), ao = rd32(d + 32), al = rd32(d + 36);
        if ((po && (uint64_t)ref + po + pl > size) || (ao && (uint64_t)ref + ao + al > size)) return -1;
        const uint8_t *adjunct = ao ? epl + ref + ao : NULL;
        if (kind > EPL_MAX_KIND || version > EPL_MAX_VERSION) unbuildable = 1;
        else if (akind == 3 && !(al >= 4 && adjunct && adjunct[0] == 0xF0 && adjunct[1] == 0x00 && adjunct[2] == 0xF0 && adjunct[3] == 0xF0)) unbuildable = 1;
        else if (akind == 5 || akind == 6) unbuildable = 1;
    }
    return unbuildable;
}

int p4_golden_icon_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, unsigned *replaced, char *reason, size_t capacity)
{
    Member members[PAK_MAX];
    Piece pieces[26];
    uint8_t *empty[26] = {0};
    unsigned count = 0, swapped = 0;
    int result = -1;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (replaced) *replaced = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_pak2(pak2, size, members, &count, reason, capacity)) return -1;
    if (count != 26) return refuse(reason, capacity, "icon pack: not 26 members");
    static char names[26][16];
    for (unsigned i = 0; i < 26; ++i) {
        snprintf(names[i], sizeof names[i], "_ICON%u.EPL", i + 1);
        if (strcmp(members[i].name, names[i])) return refuse(reason, capacity, "icon pack: members are not _ICON1.EPL .. _ICON26.EPL in order");
    }
    for (unsigned i = 0; i < 26; ++i) {
        int verdict = epl_verdict(members[i].bytes, members[i].size);
        if (verdict < 0) { refuse(reason, capacity, "icon pack: malformed EPL member"); goto done; }
        pieces[i] = (Piece){names[i], members[i].bytes, members[i].size};
        if (verdict) {
            empty[i] = calloc(1, EPL_ROOT);
            if (!empty[i]) { refuse(reason, capacity, "out of memory"); goto done; }
            memcpy(empty[i], members[i].bytes, EPL_ROOT);      /* the member's own root: part count 0, array offset 0x90, no list head */
            wr32(empty[i] + 0x80, 0); wr32(empty[i] + 0x88, EPL_ROOT); wr32(empty[i] + 0x8C, 0);
            pieces[i].bytes = empty[i]; pieces[i].size = EPL_ROOT;
            ++swapped;
        }
    }
    result = write_archive(pieces, 26, out, out_size, reason, capacity);
    if (!result && replaced) *replaced = swapped;
done:
    for (unsigned i = 0; i < 26; ++i) free(empty[i]);
    return result;
}

/* ---- init/datMsg.pak ---------------------------------------------------------------------- */

int p4_golden_datmsg_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const char *const wanted[9] = {"datWeaponHelp.bmd", "datArmorHelp.bmd", "datAccessoryHelp.bmd", "datAddEffectHelp.bmd", "datItemHelp.bmd",
                                          "datEventItemHelp.bmd", "datSkillHelp.bmd", "datMaterialHelp.bmd", "datQuestHelp.bmd"};
    Member members[PAK_MAX];
    Piece pieces[9];
    unsigned count = 0, kept = 0, seen = 0;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_pak2(pak2, size, members, &count, reason, capacity)) return -1;
    for (unsigned i = 0; i < count; ++i) {
        for (unsigned w = 0; w < 9; ++w) {
            if (!ieq(members[i].name, wanted[w])) continue;
            const uint8_t *b = members[i].bytes;
            if (members[i].size < 32 || b[0] != 7 || memcmp(b + 8, "MSG1", 4)) return refuse(reason, capacity, "help bank is not an MSG1 member");
            pieces[kept++] = (Piece){members[i].name, b, members[i].size};
            seen |= 1u << w;
        }
    }
    if (seen != 0x1FF || kept != 9) return refuse(reason, capacity, "help pack: one of the nine PS2 help banks is missing");
    return write_archive(pieces, 9, out, out_size, reason, capacity);
}

/* ---- battle/panel packs: blank SPR shells ------------------------------------------------- */

enum { SPR_HEADER = 0x20, SPRITE_BYTES = 0x80, TMX_HEADER = 0x40, BLANK_TEX = 16 };
static size_t blank_tmx_size(void) { return TMX_HEADER + 0x40 + (BLANK_TEX * BLANK_TEX) / 2; }
static void blank_tmx(uint8_t *p)
{
    size_t total = blank_tmx_size();
    memset(p, 0, total);
    wr16(p, 2); wr16(p + 2, 0); wr32(p + 4, (uint32_t)total);
    memcpy(p + 8, "TMX0", 4);
    wr16(p + 0x10, 1); wr16(p + 0x12, BLANK_TEX); wr16(p + 0x14, BLANK_TEX); wr16(p + 0x16, 0x14);
}
/* A valid SPR0 with the PS2 table shape: tex_count transparent 16 x 16 4-bit textures, sprite_count 1 x 1 sprites on texture 0. */
static uint8_t *blank_spr(unsigned tex_count, unsigned sprite_count, size_t *size)
{
    size_t sprites_at = SPR_HEADER + 8u * (tex_count + sprite_count);
    size_t pos = (sprites_at + (size_t)SPRITE_BYTES * sprite_count + 15) / 16 * 16, tmx = blank_tmx_size();
    size_t first = pos, total = pos;
    for (unsigned i = 0; i < tex_count; ++i) total = (total + tmx + 15) / 16 * 16;
    uint8_t *spr = calloc(1, total);
    if (!spr) return NULL;
    memcpy(spr + 8, "SPR0", 4);
    wr32(spr, 1); wr32(spr + 4, 0);
    wr32(spr + 0x0C, SPR_HEADER);
    wr32(spr + 0x10, (uint32_t)(total - 4));
    wr16(spr + 0x14, tex_count); wr16(spr + 0x16, sprite_count);
    wr32(spr + 0x18, SPR_HEADER); wr32(spr + 0x1C, SPR_HEADER + 8u * tex_count);
    pos = first;
    for (unsigned i = 0; i < tex_count; ++i) {
        wr32(spr + SPR_HEADER + 8u * i, 0); wr32(spr + SPR_HEADER + 8u * i + 4, (uint32_t)pos);
        blank_tmx(spr + pos);
        pos = (pos + tmx + 15) / 16 * 16;
    }
    for (unsigned i = 0; i < sprite_count; ++i) {
        size_t at = sprites_at + (size_t)SPRITE_BYTES * i;
        wr32(spr + SPR_HEADER + 8u * (tex_count + i), 0); wr32(spr + SPR_HEADER + 8u * (tex_count + i) + 4, (uint32_t)at);
        wr32(spr + at + 0x14, 0); wr32(spr + at + 0x18, 4);
        wr32(spr + at + 0x54, 0); wr32(spr + at + 0x58, 0); wr32(spr + at + 0x5C, 1); wr32(spr + at + 0x60, 1);
        memset(spr + at + 0x64, 0x80, 16);
    }
    *size = total;
    return spr;
}
int p4_golden_btlpanel_to_ps2(const uint8_t *pak2, size_t size, int opening, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const char *const ps2_names[12] = {"b_p_k01.spr", "b_p_k02.spr", "b_p_k03.spr", "b_p_k04.spr", "dummy.dat", "b_p_k06.spr",
                                              "b_p_k07.spr", "b_p_k08.spr", "battle_01.spr", "b_cammand01.spr", "corsol_01.spr", "b_badsta01.spr"};
    static const unsigned shapes[12][2] = {{2, 2}, {2, 2}, {2, 2}, {2, 2}, {0, 0}, {2, 2}, {2, 2}, {2, 2}, {4, 15}, {14, 85}, {11, 90}, {4, 29}};
    static const char *const golden_names[10] = {"b_p_k01x2.spr", "b_p_k02x2.spr", "b_p_k03x2.spr", "b_p_k04x2.spr", "dummy.dat", "b_p_k06x2.spr",
                                                 "b_p_k07x2.spr", "b_p_k08x2.spr", "b_badsta01x2.spr", "p4p_com01x2.spr"};
    Member members[PAK_MAX];
    Piece pieces[12];
    uint8_t *made[12] = {0};
    static const uint8_t dummy[8];
    unsigned count = 0;
    int result = -1;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_pak2(pak2, size, members, &count, reason, capacity)) return -1;
    if (count != 10) return refuse(reason, capacity, "panel pack: not the ten known members");
    for (unsigned i = 0; i < 10; ++i) {
        const char *want = i == 0 && opening ? "b_p_k01_op.spr" : golden_names[i];
        if (strcmp(members[i].name, want)) return refuse(reason, capacity, "panel pack: members are not the ten known members in order");
    }
    for (unsigned i = 0; i < 12; ++i) {
        if (i == 4) { pieces[i] = (Piece){ps2_names[i], dummy, sizeof dummy}; continue; }
        size_t n = 0;
        made[i] = blank_spr(shapes[i][0], shapes[i][1], &n);
        if (!made[i]) { refuse(reason, capacity, "out of memory"); goto done; }
        pieces[i] = (Piece){i == 0 && opening ? "b_p_k01_op.spr" : ps2_names[i], made[i], n};
    }
    result = write_archive(pieces, 12, out, out_size, reason, capacity);
done:
    for (unsigned i = 0; i < 12; ++i) free(made[i]);
    return result;
}

/* ---- system/font/font0.fnt ---------------------------------------------------------------- */

enum { FNT_PS2_SPACE = 0x1F6, FNT_GLYPHS = 504, FNT_CELL = 32, FNT_PACKED = 512, FNT_SRC_CELL = 64, FNT_SRC_PACKED = 2048 };
static const uint8_t fnt_palette[64] = {
    0x00, 0x00, 0x00, 0x00, 0x10, 0x10, 0x10, 0x80, 0x20, 0x20, 0x20, 0x80, 0x30, 0x30, 0x30, 0x80, 0x40, 0x40, 0x40, 0x80, 0x50, 0x50, 0x50, 0x80,
    0x60, 0x60, 0x60, 0x80, 0x70, 0x70, 0x70, 0x80, 0x80, 0x80, 0x80, 0x80, 0x90, 0x90, 0x90, 0x80, 0xA0, 0xA0, 0xA0, 0x80, 0xB0, 0xB0, 0xB0, 0x80,
    0xC0, 0xC0, 0xC0, 0x80, 0xD0, 0xD0, 0xD0, 0x80, 0xE0, 0xE0, 0xE0, 0x80, 0xF0, 0xF0, 0xF0, 0x80};
typedef struct Fnt {
    uint32_t count;
    const uint8_t *metrics; uint32_t metrics_bytes;
    const uint8_t *tree; uint32_t tree_records;
    const uint8_t *positions, *bits; uint32_t bits_bytes;
} Fnt;
static int parse_fnt(const uint8_t *b, size_t size, Fnt *f, char *reason, size_t capacity)
{
    if (size < 100 || rd32(b) != 32) return refuse(reason, capacity, "font: header");
    uint32_t count = rd16(b + 14), w = rd16(b + 16), h = rd16(b + 18), packed = rd16(b + 20);
    if (!count || w != FNT_SRC_CELL || h != FNT_SRC_CELL || packed != FNT_SRC_PACKED || b[10] != 1 || b[22] != 1) return refuse(reason, capacity, "font: not a 64 x 64 cell font");
    if (count < FNT_GLYPHS) return refuse(reason, capacity, "font: fewer than 504 glyphs");
    if (memcmp(b + 32, fnt_palette, 64)) return refuse(reason, capacity, "font: palette is not the PS2 palette");
    size_t p = 96;
    uint32_t n = rd32(b + p);
    p += 4;
    if (n < count * 2 || p + n > size) return refuse(reason, capacity, "font: metrics span");
    f->metrics = b + p; f->metrics_bytes = n;
    p += n;
    if (p + 4 > size) return refuse(reason, capacity, "font: aux span");
    n = rd32(b + p);
    p += 4 + (size_t)n;
    p += (size_t)count * 4;
    if (p + 32 > size) return refuse(reason, capacity, "font: compression header span");
    uint32_t hdr = rd32(b + p), tree = rd32(b + p + 4), bits = rd32(b + p + 8), ps = rd32(b + p + 16), npos = rd32(b + p + 20), pos_bytes = rd32(b + p + 24), total = rd32(b + p + 28);
    if (hdr != 32 || tree < 6 || tree % 6 || ps != packed || pos_bytes != (count + 1) * 4 || total != count * packed || npos != count + 1)
        return refuse(reason, capacity, "font: compression header");
    p += 32;
    if (tree > size - p) return refuse(reason, capacity, "font: tree span");
    f->tree = b + p; f->tree_records = tree / 6;
    p += tree;
    if (pos_bytes > size - p) return refuse(reason, capacity, "font: positions span");
    f->positions = b + p;
    p += pos_bytes;
    if (bits > size - p) return refuse(reason, capacity, "font: bitstream span");
    f->bits = b + p; f->bits_bytes = bits;
    uint32_t prev = rd32(f->positions);
    if (prev != 0) return refuse(reason, capacity, "font: positions");
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t next = rd32(f->positions + 4 * (i + 1));
        if (next <= prev) return refuse(reason, capacity, "font: positions");
        prev = next;
    }
    if (prev > (uint64_t)bits * 8) return refuse(reason, capacity, "font: positions");
    for (uint32_t i = 0; i < f->tree_records; ++i) {
        uint32_t a = rd16(f->tree + 6 * i + 2), c = rd16(f->tree + 6 * i + 4);
        if (a && (a >= f->tree_records || c >= f->tree_records)) return refuse(reason, capacity, "font: tree branch");
    }
    f->count = count;
    return 0;
}
/* 0x26E1E0: walk the tree per bit (LSB first); a record whose word at +2 is 0 is a leaf, the byte at +4 the symbol. */
static int decode_glyph(const Fnt *f, uint32_t g, uint8_t *out)
{
    uint32_t node = 0, n = 0;
    uint32_t from = rd32(f->positions + 4 * g), to = rd32(f->positions + 4 * (g + 1));
    for (uint32_t bit = from; bit < to; ++bit) {
        unsigned branch = (f->bits[bit >> 3] >> (bit & 7)) & 1;
        node = rd16(f->tree + 6 * node + 2 + 2 * branch);
        if (rd16(f->tree + 6 * node + 2) == 0) {
            if (n >= FNT_SRC_PACKED) return -1;
            out[n++] = (uint8_t)(rd16(f->tree + 6 * node + 4) & 255);
            node = 0;
        }
    }
    return node == 0 && n == FNT_SRC_PACKED ? 0 : -1;
}
static int floor_div2(int v) { return v >= 0 ? v / 2 : -((-v + 1) / 2); }
/* 64 x 64 -> 32 x 32: average each 2 x 2 block of ink (value - 1, floor 0), rescale 0..14 -> 0..15; packed low nibble first. */
static void downscale_glyph(const uint8_t *src, uint8_t *dst)
{
    uint8_t px[FNT_SRC_CELL * FNT_SRC_CELL];
    for (unsigned i = 0; i < FNT_SRC_PACKED; ++i) { px[2 * i] = src[i] & 15; px[2 * i + 1] = src[i] >> 4; }
    uint8_t small[FNT_CELL * FNT_CELL];
    for (unsigned y = 0; y < FNT_SRC_CELL; y += 2)
        for (unsigned x = 0; x < FNT_SRC_CELL; x += 2) {
            unsigned s = 0;
            for (unsigned dy = 0; dy < 2; ++dy) for (unsigned dx = 0; dx < 2; ++dx) { int v = px[(y + dy) * FNT_SRC_CELL + x + dx] - 1; s += v > 0 ? (unsigned)v : 0; }
            unsigned v = (s * 15 + 2 * 14) / (4 * 14);
            small[(y / 2) * FNT_CELL + x / 2] = (uint8_t)(v > 15 ? 15 : v);
        }
    for (unsigned i = 0; i < FNT_PACKED; ++i) dst[i] = (uint8_t)(small[2 * i] | small[2 * i + 1] << 4);
}
static int font_adapter_bound;
int p4_golden_font_adapter_bound(void) { return font_adapter_bound; }
int p4_golden_fnt_to_ps2(const uint8_t *fnt, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    Fnt f;
    uint8_t glyph[FNT_SRC_PACKED];
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size || !fnt) return refuse(reason, capacity, "no input or output");
    if (parse_fnt(fnt, size, &f, reason, capacity)) return -1;
    const uint32_t count = FNT_GLYPHS;
    const size_t stream_bytes = (size_t)count * FNT_PACKED;            /* one 8-bit code per byte of the packed glyph */
    const size_t tree_bytes = 511 * 6, positions_bytes = (count + 1) * 4, metrics_bytes = count * 2;
    const size_t file = 32 + 64 + 4 + metrics_bytes + 4 + (size_t)count * 4 + 32 + tree_bytes + positions_bytes + stream_bytes;
    uint8_t *b = calloc(1, file);
    if (!b) return refuse(reason, capacity, "out of memory");
    wr32(b, 32);
    wr32(b + 4, (uint32_t)(file - metrics_bytes - 7));
    b[8] = 1; b[9] = 1; b[10] = 1; b[11] = 0;
    wr16(b + 14, count); wr16(b + 16, FNT_CELL); wr16(b + 18, FNT_CELL); wr16(b + 20, FNT_PACKED);
    b[22] = 1;
    memcpy(b + 32, fnt_palette, 64);
    size_t p = 96;
    wr32(b + p, (uint32_t)metrics_bytes); p += 4;
    /* The PS2 text engine draws a space (0x20) as glyph 0x1F6 = 502 (a blank cell in the PS2 font); in Golden's font index 502 is a CJK glyph.
     * Cell 502 of the adapter is therefore a blank cell with the PS2 file's metrics (L, R = 0x0B, 0x15; Golden's glyph 0 would give a 25-pixel space). */
    for (uint32_t g = 0; g < count; ++g) {
        int8_t left = (int8_t)f.metrics[2 * g], right = (int8_t)f.metrics[2 * g + 1];
        b[p + 2 * g] = (uint8_t)(int8_t)floor_div2(left);
        b[p + 2 * g + 1] = (uint8_t)(int8_t)floor_div2(right + 1);
        if (g == FNT_PS2_SPACE) { b[p + 2 * g] = 0x0B; b[p + 2 * g + 1] = 0x15; }       /* the PS2 file's own metrics for its space cell */
    }
    p += metrics_bytes;
    wr32(b + p, 0); p += 4;
    p += (size_t)count * 4;                                           /* the zero map */
    wr32(b + p, 32); wr32(b + p + 4, (uint32_t)tree_bytes); wr32(b + p + 8, (uint32_t)stream_bytes); wr32(b + p + 12, (uint32_t)(stream_bytes * 8));
    wr32(b + p + 16, FNT_PACKED); wr32(b + p + 20, count + 1); wr32(b + p + 24, (uint32_t)positions_bytes); wr32(b + p + 28, count * FNT_PACKED);
    p += 32;
    /* flat tree: 255 internal nodes breadth first, 256 leaves in symbol order; internal record = {0, left, right}, leaf = {0, 0, symbol} */
    for (unsigned node = 0; node < 255; ++node) { wr16(b + p + 6 * node, 0); wr16(b + p + 6 * node + 2, 2 * node + 1); wr16(b + p + 6 * node + 4, 2 * node + 2); }
    for (unsigned sym = 0; sym < 256; ++sym) { wr16(b + p + 6 * (255 + sym), 0); wr16(b + p + 6 * (255 + sym) + 2, 0); wr16(b + p + 6 * (255 + sym) + 4, sym); }
    p += tree_bytes;
    for (uint32_t g = 0; g <= count; ++g) wr32(b + p + 4 * g, g * FNT_PACKED * 8);
    p += positions_bytes;
    for (uint32_t g = 0; g < count; ++g) {
        uint8_t packed[FNT_PACKED];
        if (g == FNT_PS2_SPACE) memset(glyph, 0, sizeof glyph);
        else if (decode_glyph(&f, g, glyph)) { free(b); return refuse(reason, capacity, "font: a glyph does not decode to 2048 bytes"); }
        downscale_glyph(glyph, packed);
        for (unsigned i = 0; i < FNT_PACKED; ++i)                       /* 8-bit symbol, most significant bit first, bitstream LSB first */
            for (unsigned k = 0; k < 8; ++k) {
                size_t bit = ((size_t)g * FNT_PACKED + i) * 8 + k;
                if ((packed[i] >> (7 - k)) & 1) b[p + (bit >> 3)] |= (uint8_t)(1u << (bit & 7));
            }
    }
    *out = b; *out_size = file;
    font_adapter_bound = 1;
    return 0;
}

/* ---- boot-chain files, second wave (specs: ps-model-bin, camp-bins, community-bin, fishing-bin, itemtbl-bin, spu-se-banks) ------ */

/* PS2 kind-1 archive: entries {name[0xFC], u32 size, payload padded to 0x40}, ended by an entry whose first name byte is 0. */
static int parse_kind1(const uint8_t *data, size_t size, Member *members, unsigned *count, char *reason, size_t capacity)
{
    size_t off = 0;
    unsigned n = 0;
    if (!data) return refuse(reason, capacity, "archive missing");
    while (off + ENTRY <= size && data[off]) {
        if (n >= PAK_MAX) return refuse(reason, capacity, "archive has too many members");
        size_t length = strnlen((const char *)data + off, NAMEFIELD);
        uint32_t z = rd32(data + off + NAMEFIELD);
        if (length >= 33) return refuse(reason, capacity, "archive member name too long");
        if (z > size - off - ENTRY) return refuse(reason, capacity, "archive member runs past the end");
        memcpy(members[n].name, data + off, length); members[n].name[length] = 0;
        members[n].bytes = data + off + ENTRY; members[n].size = z;
        ++n;
        off += ENTRY + padded(z);
    }
    *count = n;
    return 0;
}

/* facility/cmbroot.arc::ps_model.bin -> FACILITY/PS_MODEL.BIN: the PS2 persona model parameter table (two banks of 256 x 32-byte rows
 * and 5 x 16-byte light rows behind two 16-byte bank headers). Golden's member is the same table plus a 96-byte tail the PS2 loader never
 * reads; the first 16,576 bytes are served after the shape checks. */
enum { PSM_HEAD = 32, PSM_ROW = 32, PSM_LIGHT = 16, PSM_ROWS = 256, PSM_LIGHTS = 5, PSM_BANK = PSM_ROWS * PSM_ROW + PSM_LIGHTS * PSM_LIGHT,
       PSM_SIZE = PSM_HEAD + 2 * PSM_BANK, PSM_TAIL = 96 };
int p4_golden_ps_model_to_ps2(const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!in || !out || !out_size) return refuse(reason, capacity, "no input");
    if (size != PSM_SIZE && size != PSM_SIZE + PSM_TAIL) return refuse(reason, capacity, "ps_model: size is neither the PS2 size nor the PS2 size plus the measured 96-byte tail");
    if (rd32(in) != PSM_ROWS || rd32(in + 4) != PSM_LIGHTS || rd32(in + 16) != PSM_ROWS || rd32(in + 20) != PSM_LIGHTS)
        return refuse(reason, capacity, "ps_model: the row or light counts differ from the PS2 table shape");
    for (unsigned bank = 0; bank < 2; ++bank)
        for (unsigned i = 0; i < PSM_ROWS; ++i) {
            const uint8_t *row = in + PSM_HEAD + (size_t)bank * PSM_BANK + (size_t)i * PSM_ROW;
            int motion = (int16_t)rd16(row + 6), light = (int16_t)rd16(row + 18);
            if (motion < 0 || motion >= 16) return refuse(reason, capacity, "ps_model: a motion index is outside 0..15");
            if (light < -1 || light >= PSM_LIGHTS) return refuse(reason, capacity, "ps_model: a light row index is outside -1..4");
        }
    uint8_t *copy = malloc(PSM_SIZE);
    if (!copy) return refuse(reason, capacity, "out of memory");
    memcpy(copy, in, PSM_SIZE);
    *out = copy; *out_size = PSM_SIZE;
    return 0;
}

/* init/itemtbl.bin (section 0 = header {2560,1,256,1} + 2560 x 68-byte item rows, section 1 = names) -> INIT/ITEMTBL.BIN: header
 * {1536,1,256,1} + the first 1536 rows. The PS2 copies the file over its static table unclamped, so a larger file would overrun it. */
enum { ITEM_ROW = 68, ITEM_HEAD = 16, ITEM_PS2_ROWS = 1536, ITEM_GOLDEN_ROWS = 2560 };
int p4_golden_itemtbl_to_ps2(const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!in || !out || !out_size) return refuse(reason, capacity, "no input");
    if (size < ITEM_HEAD || rd32(in + 4) != 1 || rd32(in + 8) != 256 || rd32(in + 12) != 1) return refuse(reason, capacity, "itemtbl: section 0 header words");
    uint32_t rows = rd32(in);
    if (rows != ITEM_GOLDEN_ROWS) return refuse(reason, capacity, "itemtbl: the row count is not the measured Golden domain");
    size_t end0 = ITEM_HEAD + (size_t)rows * ITEM_ROW;
    if (end0 + ITEM_HEAD > size) return refuse(reason, capacity, "itemtbl: the names section is missing");
    if (rd32(in + end0) != rows || rd32(in + end0 + 4) != 1 || rd32(in + end0 + 8) != 256 || rd32(in + end0 + 12) != 1)
        return refuse(reason, capacity, "itemtbl: section 1 header");
    size_t rest = size - end0 - ITEM_HEAD;
    if (rest % rows || rest / rows < 16 || rest / rows > 32) return refuse(reason, capacity, "itemtbl: the names section shape");
    size_t total = ITEM_HEAD + (size_t)ITEM_PS2_ROWS * ITEM_ROW;
    uint8_t *file = malloc(total);
    if (!file) return refuse(reason, capacity, "out of memory");
    memcpy(file, in, total);
    wr32(file, ITEM_PS2_ROWS);
    *out = file; *out_size = total;
    return 0;
}

/* Effects and members the stand-ins are built from. */
static uint8_t *empty_epl(size_t *size)
{
    uint8_t *root = calloc(1, EPL_ROOT);
    if (root) { wr32(root + 0x88, EPL_ROOT); *size = EPL_ROOT; }
    return root;
}
uint8_t *p4_golden_empty_epl(size_t *size) { return empty_epl(size); }
static int check_tmx(const Member *m)
{
    return m->size >= TMX_HEADER && m->bytes[0] == 2 && m->bytes[1] == 0 && !memcmp(m->bytes + 8, "TMX", 3) && rd32(m->bytes + 4) == m->size;
}
static int check_bmd(const Member *m)
{
    return m->size >= 0x20 && !memcmp(m->bytes + 8, "MSG1", 4) && rd32(m->bytes + 4) == m->size;
}

/* event_data/community.bin (kind-1 archive, 15 members) -> EVENT_DATA/COMMUNITY.BIN: the ten members the PS2 rank-up code looks up by name.
 * Effects the PS2 builder accepts, c_card_gra.tmx and msg_RANKUP.bmd are carried; rank_up01.spr is a blank 4-texture/48-sprite shell; the
 * five Golden-only members are dropped. */
int p4_golden_community_to_ps2(const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const char *const ps2[10] = {"CMY01_02.EPL", "CMY02_01.EPL", "CMY04_06.EPL", "CMY05_05.EPL", "c_card_gra.tmx", "rank_up01.spr", "msg_RANKUP.bmd",
                                        "P_GET3.EPL", "E_KIRA.EPL", "E_KIRA2.EPL"};
    static const char *const golden[15] = {"CMY01_02.EPL", "CMY02_01.EPL", "CMY04_06.EPL", "CMY05_05.EPL", "c_card_gra.tmx", "com_rank01x2.spr", "msg_RANKUP.bmd",
                                           "P_GET3.EPL", "E_KIRA.EPL", "E_KIRA2.EPL", "CARD_30.EPL", "CARD_EF04.EPL", "CARD_EF06.EPL", "CARD_EF07.EPL", "TAROT_01.tmx"};
    Member members[PAK_MAX];
    Piece pieces[10];
    uint8_t *made[10] = {0};
    unsigned count = 0;
    int result = -1;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_kind1(in, size, members, &count, reason, capacity)) return -1;
    if (count != 15) return refuse(reason, capacity, "community pack: not the fifteen known members");
    for (unsigned i = 0; i < 15; ++i)
        if (strcmp(members[i].name, golden[i])) return refuse(reason, capacity, "community pack: members are not the fifteen known members in order");
    for (unsigned i = 0; i < 10; ++i) {
        const Member *m = &members[i];
        pieces[i] = (Piece){ps2[i], m->bytes, m->size};
        if (i == 5) {
            size_t n = 0;
            made[i] = blank_spr(4, 48, &n);
            if (!made[i]) { refuse(reason, capacity, "out of memory"); goto done; }
            pieces[i].bytes = made[i]; pieces[i].size = n;
        } else if (strstr(ps2[i], ".EPL")) {
            int verdict = epl_verdict(m->bytes, m->size);
            if (verdict < 0) { refuse(reason, capacity, "community pack: malformed EPL member"); goto done; }
            if (verdict) {
                size_t n = 0;
                made[i] = empty_epl(&n);
                if (!made[i]) { refuse(reason, capacity, "out of memory"); goto done; }
                pieces[i].bytes = made[i]; pieces[i].size = n;
            }
        } else if (i == 4) {
            if (!check_tmx(m)) { refuse(reason, capacity, "community pack: c_card_gra.tmx is not a TMX0 member"); goto done; }
        } else if (!check_bmd(m)) {
            refuse(reason, capacity, "community pack: msg_RANKUP.bmd is not an MSG1 bank");
            goto done;
        }
    }
    result = write_archive(pieces, 10, out, out_size, reason, capacity);
done:
    for (unsigned i = 0; i < 10; ++i) free(made[i]);
    return result;
}

/* event/fishing.bin (PAK v2, 15 members, a different fishing implementation) -> EVENT/FISHING.BIN: the five TURI_*.EPL names are empty
 * effects and fish_game01.spr a blank 6-texture/20-sprite shell (stage-A stand-in; Golden's fishing uses its own members). */
int p4_golden_fishing_to_ps2(const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const char *const ps2[6] = {"TURI_HIT.EPL", "TURI_HR.EPL", "TURI_IN.EPL", "TURI_UKI.EPL", "TURI_H.EPL", "fish_game01.spr"};
    static const char *const golden[15] = {"SPRAY_02.EPL", "SPRAY_01.EPL", "FLOAT_01.EPL", "WAVE_01.EPL", "WAVE_02.EPL", "WAVE_03.EPL", "WAVE_04.EPL", "WAVE_05.EPL",
                                           "WAVE_06.EPL", "fish_game01.spr", "SPRAY_03.EPL", "SPRAY_04.EPL", "FLOAT_WV.EPL", "msg_FishingTutorial.bmd", "fishing.spr"};
    Member members[PAK_MAX];
    Piece pieces[6];
    uint8_t *made[6] = {0};
    unsigned count = 0;
    int result = -1;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_pak2(in, size, members, &count, reason, capacity)) return -1;
    if (count != 15) return refuse(reason, capacity, "fishing pack: not the fifteen known members");
    for (unsigned i = 0; i < 15; ++i)
        if (strcmp(members[i].name, golden[i])) return refuse(reason, capacity, "fishing pack: members are not the fifteen known members in order");
    for (unsigned i = 0; i < 6; ++i) {
        size_t n = 0;
        made[i] = i == 5 ? blank_spr(6, 20, &n) : empty_epl(&n);
        if (!made[i]) { refuse(reason, capacity, "out of memory"); goto done; }
        pieces[i] = (Piece){ps2[i], made[i], n};
    }
    result = write_archive(pieces, 6, out, out_size, reason, capacity);
done:
    for (unsigned i = 0; i < 6; ++i) free(made[i]);
    return result;
}

/* ---- generated stage-A stand-ins (Golden has no counterpart; each one is listed in golden-stage-a-deviations.md) --------------- */

/* CAMP/ICON.BIN: the PS2 save-icon archive with the one member icon.ico, a minimal valid icon (one shape, one triangle, one frame, a solid
 * opaque black 128 x 128 texture in one run). */
static size_t minimal_icon(uint8_t *p)
{
    size_t at = 0;
    wr32(p, 0x10000); wr32(p + 4, 1); wr32(p + 8, 0xF); wr32(p + 12, 0x3F800000u); wr32(p + 16, 3); at = 20;
    for (unsigned v = 0; v < 3; ++v) {
        memset(p + at, 0, 24);
        wr16(p + at + 12, 0x1000);
        p[at + 20] = 128; p[at + 21] = 128; p[at + 22] = 128; p[at + 23] = 255;
        at += 24;
    }
    wr32(p + at, 1); wr32(p + at + 4, 101); wr32(p + at + 8, 0x3F800000u); wr32(p + at + 12, 1); wr32(p + at + 16, 1); at += 20;
    wr32(p + at, 0); wr32(p + at + 4, 1); wr32(p + at + 8, 0x3F800000u); wr32(p + at + 12, 0x3F800000u); at += 16;
    wr32(p + at, 4); at += 4;
    wr16(p + at, 128 * 128); wr16(p + at + 2, 0x8000); at += 4;
    return at;
}
static int gen_camp_icon(uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    uint8_t icon[160];
    memset(icon, 0, sizeof icon);
    size_t n = minimal_icon(icon);
    Piece piece = {"icon.ico", icon, n};
    return write_archive(&piece, 1, out, out_size, reason, capacity);
}
/* INIT/CAMP.BIN: six blank SPR0 members with the PS2 table shapes, in PS2 order. */
static int gen_init_camp(uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const char *const names[6] = {"c_equip_01.spr", "c_equip_help_02.spr", "c_tittle_01.spr", "c_top_01.spr", "fld_01.spr", "noiz.spr"};
    static const unsigned shapes[6][2] = {{6, 98}, {21, 208}, {3, 33}, {4, 76}, {11, 38}, {1, 4}};
    Piece pieces[6];
    uint8_t *made[6] = {0};
    int result = -1;
    for (unsigned i = 0; i < 6; ++i) {
        size_t n = 0;
        made[i] = blank_spr(shapes[i][0], shapes[i][1], &n);
        if (!made[i]) { refuse(reason, capacity, "out of memory"); goto done; }
        pieces[i] = (Piece){names[i], made[i], n};
    }
    result = write_archive(pieces, 6, out, out_size, reason, capacity);
done:
    for (unsigned i = 0; i < 6; ++i) free(made[i]);
    return result;
}

/* SPU/COMSE and SPU/BSE: structurally valid, silent sound banks with the PS2 shapes (counts only). Chunk ids are the four-character names
 * with every 32-bit word byte-reversed ("IECS" + reversed type). */
enum { SPU_TONE = 50, SPU_MAX = 16384 };
static void put_id(uint8_t *p, const char *type) { memcpy(p, "IECS", 4); p[4] = (uint8_t)type[3]; p[5] = (uint8_t)type[2]; p[6] = (uint8_t)type[1]; p[7] = (uint8_t)type[0]; }
static size_t make_hd(uint8_t *out, unsigned vags, const unsigned *tones, unsigned nsets, uint32_t body)
{
    size_t vagi_size = 0x10 + 12u * vags, table = 0x14, pos = table + 4 + 4u * nsets, blobs = 0;
    for (unsigned s = 0; s < nsets; ++s) blobs += 2 + (size_t)SPU_TONE * tones[s];
    size_t setb_size = pos + blobs, vagi_off = 0x50, setb_off = vagi_off + vagi_size, total = setb_off + setb_size;
    memset(out, 0, total);
    memcpy(out, "IECS", 4); memcpy(out + 4, "sreV", 4); wr32(out + 8, 0x10); wr32(out + 12, 0x20000);
    uint8_t *head = out + 0x10;
    put_id(head, "Head"); wr32(head + 8, 0x40); wr32(head + 12, (uint32_t)total); wr32(head + 16, body);
    wr32(head + 20, 0xFFFFFFFFu); wr32(head + 24, 0xFFFFFFFFu); wr32(head + 28, 0xFFFFFFFFu);
    wr32(head + 0x20, (uint32_t)vagi_off); wr32(head + 0x24, (uint32_t)setb_off);
    uint8_t *vagi = out + vagi_off;
    put_id(vagi, "Vagi"); wr32(vagi + 8, (uint32_t)vagi_size); wr32(vagi + 12, vags - 1);
    for (unsigned i = 0; i < vags; ++i) wr32(vagi + 0x10 + 4u * i, 0x10 + 4u * vags + 8u * i);
    for (unsigned i = 0; i < vags; ++i) { uint8_t *e = vagi + 0x10 + 4u * vags + 8u * i; wr32(e, 0); wr16(e + 4, 22050); e[6] = 0; e[7] = 0xFF; }
    uint8_t *setb = out + setb_off;
    put_id(setb, "Setb"); wr32(setb + 8, (uint32_t)setb_size); wr32(setb + 12, 0); wr32(setb + 16, (uint32_t)table); wr32(setb + 0x14, nsets - 1);
    size_t at = pos;
    for (unsigned s = 0; s < nsets; ++s) {
        wr32(setb + 0x18 + 4u * s, (uint32_t)at);
        at += 2;
        for (unsigned t = 0; t < tones[s]; ++t) { uint8_t *tone = setb + at; tone[9] = 0x64; tone[10] = 0x40; tone[19] = 3; at += SPU_TONE; }
    }
    return total;
}
static size_t make_sq(uint8_t *out, const unsigned *seqs, unsigned nsets)
{
    size_t base = 0x30, pos = 0x20 + 4u * nsets;
    uint8_t *sesq = out + base;
    memset(out, 0, SPU_MAX);
    for (unsigned s = 0; s < nsets; ++s) {
        size_t so = pos, hdr = 0x10 + 4u * seqs[s], seq_pos = so + hdr;
        uint8_t *set = sesq + so;
        wr32(sesq + 0x20 + 4u * s, (uint32_t)so);
        wr32(set, seqs[s] - 1); wr32(set + 4, 0x0C); set[8] = 0x78; set[9] = 0x40; wr16(set + 10, 1000); wr32(set + 12, 0xFFFFFFFFu);
        for (unsigned k = 0; k < seqs[s]; ++k) {
            size_t at = seq_pos + 20u * k;
            wr32(set + 0x10 + 4u * k, (uint32_t)at);
            uint8_t *q = sesq + at;
            wr32(q, 0x10); q[4] = 0x5A; q[5] = 0x40; wr16(q + 6, 1000); wr32(q + 8, 2); wr32(q + 12, 0); q[16] = 0; q[17] = 0xFF;
        }
        pos = so + hdr + 20u * seqs[s];
    }
    size_t total = base + pos;
    memcpy(out, "IECS", 4); memcpy(out + 4, "sreV", 4); wr32(out + 8, 0x10); wr32(out + 12, 0x20000);
    uint8_t *sequ = out + 0x10;
    put_id(sequ, "Sequ"); wr32(sequ + 8, 0x20); wr32(sequ + 12, (uint32_t)total); wr32(sequ + 16, 0xFFFFFFFFu); wr32(sequ + 20, 0xFFFFFFFFu);
    wr32(sequ + 24, (uint32_t)base); wr32(sequ + 28, 0xFFFFFFFFu);
    put_id(sesq, "Sesq"); wr32(sesq + 8, (uint32_t)pos); wr32(sesq + 12, nsets - 1); wr32(sesq + 16, 0x10); sesq[20] = 0x7F; sesq[21] = 0x40;
    wr16(sesq + 22, 1000); wr32(sesq + 24, 0xFFFFFFFFu); wr32(sesq + 28, 0xFFFFFFFFu);
    return total;
}
static int gen_spu(const char *name, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const unsigned comse_tones[] = {95}, comse_seqs[] = {11, 28, 28, 2, 4, 1}, bse_tones[] = {128, 125}, bse_seqs[] = {15, 16, 27, 6, 7, 15};
    int bse = !strncmp(name, "BSE.", 4);
    const char *ext = name + (bse ? 4 : 6);
    uint8_t *buffer = calloc(1, SPU_MAX);
    size_t n = 0;
    if (!buffer) return refuse(reason, capacity, "out of memory");
    if (!strcmp(ext, "HD")) n = bse ? make_hd(buffer, 61, bse_tones, 2, 32) : make_hd(buffer, 46, comse_tones, 1, 32);
    else if (!strcmp(ext, "SQ")) n = bse ? make_sq(buffer, bse_seqs, 6) : make_sq(buffer, comse_seqs, 6);
    else if (!strcmp(ext, "BD")) { buffer[17] = 1; n = 32; }   /* one silent ADPCM block (16 zero bytes), then an end block (flag 1) */
    else { free(buffer); return refuse(reason, capacity, "no such generated SPU file"); }
    *out = buffer; *out_size = n;
    return 0;
}

/* TITLE/LOGO.BIN: the PS2 archive with the two logo textures looked up by name (atlus_logo01.tmx 512x128, cri_logo01.tmx 1024x512, 4-bit),
 * each fully transparent. Golden's logos have other names and sizes (stage-A stand-in: a blank logo screen for the PS2 duration). */
static uint8_t *transparent_tmx(unsigned w, unsigned h, size_t *size)
{
    size_t total = TMX_HEADER + 0x40 + (size_t)w * h / 2;
    uint8_t *p = calloc(1, total);
    if (!p) return NULL;
    wr16(p, 2); wr16(p + 2, 0); wr32(p + 4, (uint32_t)total);
    memcpy(p + 8, "TMX0", 4);
    wr16(p + 0x10, 1); wr16(p + 0x12, w); wr16(p + 0x14, h); wr16(p + 0x16, 0x14);
    *size = total;
    return p;
}
/* BUSTUP/<name>.BIN: the PS2 archive (b<name>.tmx 512 x 256 and m<name>.tmx 512 x 64, 8-bit, 838 of the 844 PS2 files) with both textures fully
 * transparent. Golden's portraits are 1024 x 1024 RGBA with other names (34 names in common) and are not converted yet (stage-A stand-in: dialogs
 * show no portrait). */
static uint8_t *transparent_tmx8(unsigned w, unsigned h, size_t *size)
{
    size_t total = TMX_HEADER + 0x400 + (size_t)w * h;
    uint8_t *p = calloc(1, total);
    if (!p) return NULL;
    wr16(p, 2); wr16(p + 2, 0); wr32(p + 4, (uint32_t)total);
    memcpy(p + 8, "TMX0", 4);
    wr16(p + 0x10, 1); wr16(p + 0x12, w); wr16(p + 0x14, h); wr16(p + 0x16, 0x13);
    *size = total;
    return p;
}
int p4_golden_bustup_shell(const char *file_name, uint8_t **out, size_t *out_size)
{
    /* file_name is "B33_1_0.BIN": members "b33_1_0.tmx" and "m33_1_0.tmx" (the PS2 loader looks them up by name) */
    char base[64], bname[72], mname[72];
    size_t n = strlen(file_name);
    if (n < 5 || n - 4 >= sizeof base || !file_name[0]) return -1;
    memcpy(base, file_name + 1, n - 5);
    base[n - 5] = 0;
    snprintf(bname, sizeof bname, "b%s.tmx", base);
    snprintf(mname, sizeof mname, "m%s.tmx", base);
    for (char *c = bname; *c; ++c) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32);
    for (char *c = mname; *c; ++c) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32);
    size_t sizes[2] = {0, 0};
    uint8_t *made[2] = {transparent_tmx8(512, 256, &sizes[0]), transparent_tmx8(512, 64, &sizes[1])};
    char reason[64];
    int result = -1;
    if (made[0] && made[1]) {
        Piece pieces[2] = {{bname, made[0], sizes[0]}, {mname, made[1], sizes[1]}};
        result = write_archive(pieces, 2, out, out_size, reason, sizeof reason);
    }
    free(made[0]); free(made[1]);
    return result;
}
static int gen_logo(uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const char *const names[2] = {"atlus_logo01.tmx", "cri_logo01.tmx"};
    static const unsigned dims[2][2] = {{512, 128}, {1024, 512}};
    Piece pieces[2];
    uint8_t *made[2] = {0};
    int result = -1;
    for (unsigned i = 0; i < 2; ++i) {
        size_t n = 0;
        made[i] = transparent_tmx(dims[i][0], dims[i][1], &n);
        if (!made[i]) { refuse(reason, capacity, "out of memory"); goto done; }
        pieces[i] = (Piece){names[i], made[i], n};
    }
    result = write_archive(pieces, 2, out, out_size, reason, capacity);
done:
    for (unsigned i = 0; i < 2; ++i) free(made[i]);
    return result;
}

static uint8_t *silent_adx(size_t *size);
uint8_t *p4_golden_silent_adx(size_t *size) { return silent_adx(size); }
int p4_golden_generated_boot_file(const char *key, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const char *const spu[] = {"COMSE.HD", "COMSE.BD", "COMSE.SQ", "BSE.HD", "BSE.BD", "BSE.SQ"};
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!key || !out || !out_size) return refuse(reason, capacity, "no output");
    if (ieq(key, "CAMP/ICON.BIN")) return gen_camp_icon(out, out_size, reason, capacity);
    if (ieq(key, "INIT/CAMP.BIN")) return gen_init_camp(out, out_size, reason, capacity);
    if (ieq(key, "TITLE/LOGO.BIN")) return gen_logo(out, out_size, reason, capacity);
    if (ieq(key, "DICT/P4_NAMEENT01.SPR")) {
        /* the name entry screen's sprite file (PS2: 5 textures, 183 sprites): a blank shell of that table shape (Golden's p4p_nameent01x2.spr is a 2x file of another
         * layout; stage-A stand-in: the screen draws no art, its text and input run through the PS2 code) */
        *out = blank_spr(5, 183, out_size);
        return *out ? 0 : refuse(reason, capacity, "out of memory");
    }
    if (!strncmp(key, "BGM/", 4)) {
        /* the PS2 BGM volume holds one ADX file per track (01.ADX..115.ADX); Golden's music is ACB cue waves with another numbering, so every track is the
         * silent stand-in of the title music (labelled stage-A deviation: no music) */
        const char *name = key + 4;
        unsigned n = 0, digits = 0;
        while (name[digits] >= '0' && name[digits] <= '9' && digits < 4) n = n * 10 + (unsigned)(name[digits++] - '0');
        if ((digits == 2 || digits == 3) && n >= 1 && n <= 115 && (!strcmp(name + digits, ".ADX") || !strcmp(name + digits, ".adx"))) {
            size_t adx_size = 0;
            *out = silent_adx(&adx_size);
            if (!*out) return refuse(reason, capacity, "out of memory");
            *out_size = adx_size;
            return 0;
        }
        return 1;
    }
    if (!strncmp(key, "ENV_", 4) || !strncmp(key, "env_", 4)) {
        /* an environment sound without a single-wave cue: the silent ADX of the BGM stand-in */
        const char *name = key + 4;
        if (name[0] >= '0' && name[0] <= '9' && name[1] >= '0' && name[1] <= '9' && name[2] >= '0' && name[2] <= '9' && (!strcmp(name + 3, ".ADX") || !strcmp(name + 3, ".adx"))) {
            size_t adx_size = 0;
            *out = silent_adx(&adx_size);
            if (!*out) return refuse(reason, capacity, "out of memory");
            *out_size = adx_size;
            return 0;
        }
        return 1;
    }
    if (!strncmp(key, "SOUND/EVENT/EVE_", 16) || !strncmp(key, "sound/event/eve_", 16)) {
        /* an event sound without a single-wave Golden cue (or on an install without the music bank): the silent ADX of the BGM stand-in */
        const char *name = key + 16;
        if (name[0] >= '0' && name[0] <= '9' && name[1] >= '0' && name[1] <= '9' && name[2] >= '0' && name[2] <= '9' && (!strcmp(name + 3, ".ADX") || !strcmp(name + 3, ".adx"))) {
            size_t adx_size = 0;
            *out = silent_adx(&adx_size);
            if (!*out) return refuse(reason, capacity, "out of memory");
            *out_size = adx_size;
            return 0;
        }
        return 1;
    }
    if (ieq(key, "SMAP/I_MINI_MAP01.SPR")) return p4_golden_minimap_shell(out, out_size) ? refuse(reason, capacity, "out of memory") : 0;
    if (!strncmp(key, "SPU/", 4) || !strncmp(key, "spu/", 4))
        for (unsigned i = 0; i < sizeof spu / sizeof spu[0]; ++i)
            if (ieq(key + 4, spu[i])) return gen_spu(spu[i], out, out_size, reason, capacity);
    return 1;                                                           /* not a generated file */
}

/* ---- battle/btleff.bin (docs/golden_mode/specs/re/btleff-bin-golden-vs-ps2.md) --------------------------------------------- */

enum { BED_PREFIX = 0x630, BED_BANK = 0x314, BED_SLOT = 0x18, BED_SLOT_FE = 0xFE, BED_SLOTS = 32, BTLEFF_ENTRIES = 48, BTL_EPL_DEPTH = 4 };
/* The reasons the PS2 builder cannot take the EPL graph at buf[base..]: 1 = at least one part it cannot build (kind above 32, version above
 * 210, a kind-3 adjunct that is not a PS2 model resource, a nested EP/EPL with the same problems), 0 = builds, -1 = malformed. */
static int btl_epl_bad(const uint8_t *buf, size_t size, size_t base, unsigned depth)
{
    int bad = 0;
    if (base > size || size - base < EPL_ROOT) return -1;
    int32_t count = (int32_t)rd32(buf + base + 0x80);
    uint32_t array = rd32(buf + base + 0x88);
    if (count < 0 || (uint64_t)base + array + (uint64_t)count * EPL_PART > size) return -1;
    for (int32_t i = 0; i < count; ++i) {
        size_t p = base + array + (size_t)i * EPL_PART;
        uint32_t flags = rd32(buf + p + 0x98), ref = rd32(buf + p + 0x90);
        if (flags & 1) continue;
        size_t e = base + ref;
        if (e > size || size - e < 0x2C) return -1;
        uint32_t version = rd32(buf + e), kind = rd16(buf + e + 4), akind = rd16(buf + e + 28), ao = rd32(buf + e + 32), al = rd32(buf + e + 36);
        if (ao && (uint64_t)e + ao + al > size) return -1;
        const uint8_t *adj = ao ? buf + e + ao : buf;
        size_t adj_size = ao ? al : 0;
        if (kind > EPL_MAX_KIND || version > EPL_MAX_VERSION) bad = 1;
        if (akind == 3 && !(adj_size >= 4 && ((adj[0] == 0xF0 && adj[1] == 0x00 && adj[2] == 0xF0 && adj[3] == 0xF0) ||
                                              (adj[0] == 0x10 && adj[1] == 0x00 && adj[2] == 0x00 && adj[3] == 0x00)))) bad = 1;
        if (akind == 6 && depth < BTL_EPL_DEPTH) {
            int nested = btl_epl_bad(adj, adj_size, 0, depth + 1);
            if (nested < 0) return -1;
            if (nested) bad = 1;
        }
        if (akind == 5 && depth < BTL_EPL_DEPTH) {
            if (adj_size < 6) return -1;
            if (rd16(adj + 4) > EPL_MAX_KIND || rd32(adj) > EPL_MAX_VERSION) bad = 1;
        }
    }
    return bad;
}
/* Drops the live slots the builder cannot take: per bank the survivors are compacted to a live prefix, the freed slots become FE, the live
 * count is rewritten; every EPL byte stays. A dummy member (8 bytes) passes unchanged. */
static int prune_bed(const uint8_t *bed, size_t size, uint8_t **out, size_t *out_size, unsigned *dropped, char *reason, size_t capacity)
{
    *out = NULL;
    if (size == 8) {
        *out = malloc(8);
        if (!*out) return refuse(reason, capacity, "out of memory");
        memcpy(*out, bed, 8); *out_size = 8;
        return 0;
    }
    if (size < BED_PREFIX || memcmp(bed, "BED400\0\0", 8)) return refuse(reason, capacity, "btleff: a member is not a BED400");
    uint8_t *copy = malloc(size);
    if (!copy) return refuse(reason, capacity, "out of memory");
    memcpy(copy, bed, size);
    for (unsigned b = 0; b < 2; ++b) {
        size_t head = 8 + (size_t)b * BED_BANK;
        unsigned count = rd16(bed + head + 8), kept = 0;
        uint8_t keep[BED_SLOTS][BED_SLOT];
        if (count > BED_SLOTS) { free(copy); return refuse(reason, capacity, "btleff: live slot count above 32"); }
        for (unsigned i = 0; i < count; ++i) {
            const uint8_t *slot = bed + head + 0x14 + (size_t)i * BED_SLOT;
            if (slot[0] != 7) { free(copy); return refuse(reason, capacity, "btleff: a live slot is not a direct EPL slot"); }
            int bad = btl_epl_bad(bed, size, rd32(slot + 4), 0);
            if (bad < 0) { free(copy); return refuse(reason, capacity, "btleff: malformed EPL in a slot"); }
            if (bad) { if (dropped) ++*dropped; }
            else memcpy(keep[kept++], slot, BED_SLOT);
        }
        for (unsigned i = 0; i < BED_SLOTS; ++i) {
            uint8_t *slot = copy + head + 0x14 + (size_t)i * BED_SLOT;
            if (i < kept) memcpy(slot, keep[i], BED_SLOT);
            else { memset(slot, 0, BED_SLOT); slot[0] = BED_SLOT_FE; }
        }
        wr16(copy + head + 8, kept);
    }
    *out = copy; *out_size = size;
    return 0;
}

/* battle/btleff.bin (PAK v2, 49 members: the 48 PS2 effect banks in order, then R_BLOCK.BED) -> BATTLE/EFFECT/BTLEFF.BIN: the first 48 members in
 * order (the PS2 reads them by index) with the unbuildable slots pruned; R_BLOCK.BED is dropped. */
int p4_golden_btleff_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, unsigned *dropped, char *reason, size_t capacity)
{
    Member members[PAK_MAX];
    Piece pieces[BTLEFF_ENTRIES];
    uint8_t *made[BTLEFF_ENTRIES] = {0};
    unsigned count = 0;
    int result = -1;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (dropped) *dropped = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_pak2(pak2, size, members, &count, reason, capacity)) return -1;
    if (count != BTLEFF_ENTRIES + 1 || !ieq(members[BTLEFF_ENTRIES].name, "R_BLOCK.BED"))
        return refuse(reason, capacity, "btleff pack: not 48 effect banks followed by R_BLOCK.BED");
    for (unsigned i = 0; i < BTLEFF_ENTRIES; ++i) {
        size_t n = 0;
        if (prune_bed(members[i].bytes, members[i].size, &made[i], &n, dropped, reason, capacity)) goto done;
        pieces[i] = (Piece){members[i].name, made[i], n};
    }
    result = write_archive(pieces, BTLEFF_ENTRIES, out, out_size, reason, capacity);
done:
    for (unsigned i = 0; i < BTLEFF_ENTRIES; ++i) free(made[i]);
    return result;
}

/* ---- third wave: title archive, field data task files, field map sprites (docs/golden_mode/specs/re/title-bin-golden-vs-ps2.md,
 * fld-data-task-golden-vs-ps2.md, minimap-spr-golden-vs-ps2.md, boot-chain-survey-b10.md) ------------------------------------ */

enum { TITLE_GOLDEN_MEMBERS = 14, TITLE_PS2_MEMBERS = 18, ADX_FRAMES = 7251, ADX_HEAD = 0x28 };
static const char *const title_golden_names[TITLE_GOLDEN_MEMBERS] = {
    "fc001_title01.AMD", "fc002_title01.AMD", "fc003_title01.AMD", "fc004_title01.AMD", "fc005_title01.AMD", "fc006_title01.AMD",
    "fc007_title01.AMD", "fc008_title01.AMD", "PERSONA4theGOLDENmoji.tmx", "PRESS_ANY_BUTTONmoji.tmx", "P4Glogo.tmx",
    "Index_Corporationlogo.tmx", "title.plg", "p4g_menu01spr.spr"};
/* the PS2 member order: two sprite lists, the eight character models, the seven shadow models, the BGM */
static const char *const title_ps2_names[TITLE_PS2_MEMBERS] = {
    "p4_tittle01.spr", "tittle_bg01.spr", "tc01.RMD", "tc02.RMD", "tc03.RMD", "tc04.RMD", "tc05.RMD", "tc06.RMD", "tc07.RMD", "tc08.RMD",
    "tc01s.RMD", "tc02s.RMD", "tc03s.RMD", "tc04s.RMD", "tc05s.RMD", "tc06s.RMD", "tc07s.RMD", "TITLE_S.ADX"};
static const uint8_t adx_header[ADX_HEAD] = {
    0x80, 0x00, 0x00, 0x24, 0x03, 0x12, 0x04, 0x02, 0x00, 0x00, 0x5d, 0xc0, 0x00, 0x03, 0x8a, 0x58, 0x01, 0xf4, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x16, 0x00, 0x16, 0x00, 0x16, 0x00, 0x16, 0x00, 0x00, 0x28, 0x63, 0x29, 0x43, 0x52, 0x49};
static const uint8_t amd_magic[18] = {'C', 'H', 'N', 'K', 1, 0, 0, 0, 'M', 'O', 'D', 'E', 'L', '_', 'D', 'A', 'T', 'A'};
/* TITLE_S.ADX stand-in: the PS2 header, 7,251 all-zero 2-channel frames (scale 0: silence) and the end frame; 261,094 bytes like the PS2 file. */
static uint8_t *silent_adx(size_t *size)
{
    size_t total = ADX_HEAD + 36u * ADX_FRAMES + 18;
    uint8_t *adx = calloc(1, total);
    if (!adx) return NULL;
    memcpy(adx, adx_header, ADX_HEAD);
    adx[total - 18] = 0x80; adx[total - 17] = 0x01; adx[total - 16] = 0x00; adx[total - 15] = 0x0e;
    *size = total;
    return adx;
}
/* Golden title/title.bin (kind-1 archive, 14 members) -> the PS2 archive with its 17 names in PS2 order: blank SPR shells of the PS2 table shapes,
 * the silent BGM, and fifteen model members that carry AMD payloads (Golden mode refuses the PS2 RMD layout): inert = Golden's field/base.AMD for all
 * fifteen (the qualified source the model-memory seam already admits); otherwise tc01..tc08.RMD carry the eight Golden title AMDs. */
static int p4_golden_title_to_ps2_impl(Member *members, const uint8_t *in, size_t size, const uint8_t *base_amd, size_t base_size, int inert, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    Piece pieces[TITLE_PS2_MEMBERS];
    uint8_t *made[TITLE_PS2_MEMBERS] = {0};
    unsigned count = 0;
    int result = -1;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_kind1(in, size, members, &count, reason, capacity)) return -1;
    if (count != TITLE_GOLDEN_MEMBERS) return refuse(reason, capacity, "title archive: not the fourteen known Golden members");
    for (unsigned i = 0; i < count; ++i)
        if (strcmp(members[i].name, title_golden_names[i])) return refuse(reason, capacity, "title archive: Golden members are not the six known groups in order");
    for (unsigned i = 0; i < 8; ++i)
        if (members[i].size < sizeof amd_magic || memcmp(members[i].bytes, amd_magic, sizeof amd_magic))
            return refuse(reason, capacity, "title archive: a title model is not an AMD (CHNK MODEL_DATA)");
    if (!base_amd || base_size < sizeof amd_magic || memcmp(base_amd, amd_magic, sizeof amd_magic)) return refuse(reason, capacity, "title archive: the base model is not an AMD");
    for (unsigned i = 0; i < TITLE_PS2_MEMBERS; ++i) {
        const char *name = title_ps2_names[i];
        size_t n = 0;
        if (i < 2) {
            made[i] = i == 0 ? blank_spr(8, 16, &n) : blank_spr(1, 1, &n);
            pieces[i] = (Piece){name, made[i], n};
            if (!made[i]) { refuse(reason, capacity, "out of memory"); goto done; }
        } else if (i == TITLE_PS2_MEMBERS - 1) {
            made[i] = silent_adx(&n);
            pieces[i] = (Piece){name, made[i], n};
            if (!made[i]) { refuse(reason, capacity, "out of memory"); goto done; }
        } else if (!inert && i < 10) {
            pieces[i] = (Piece){name, members[i - 2].bytes, members[i - 2].size};
        } else {
            pieces[i] = (Piece){name, base_amd, base_size};
        }
    }
    result = write_archive(pieces, TITLE_PS2_MEMBERS, out, out_size, reason, capacity);
done:
    for (unsigned i = 0; i < TITLE_PS2_MEMBERS; ++i) free(made[i]);
    return result;
}
int p4_golden_title_to_ps2(const uint8_t *in, size_t size, const uint8_t *base_amd, size_t base_size, int inert, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    /* the member table is on the heap: the caller can be a guest coroutine with a 64 KiB stack */
    Member *members = calloc(PAK_MAX, sizeof *members);
    if (!members) return refuse(reason, capacity, "out of memory");
    int result = p4_golden_title_to_ps2_impl(members, in, size, base_amd, base_size, inert, out, out_size, reason, capacity);
    free(members);
    return result;
}

/* field/fld_smap.bin (PAK v2, 30 members) -> FIELD/FLD_SMAP.BIN: the same names and payloads in the PS2 kind-1 container. */
static const char *const smap_names[30] = {
    "smap01.tmx", "smap02.tmx", "smap02_01.tmx", "smap02_02.tmx", "smap03.tmx", "smap04.tmx", "smap05.tmx", "smap06.tmx", "smap07.tmx", "smap08.tmx",
    "smap09.tmx", "smap09_01.tmx", "smap09_02.tmx", "smap10.tmx", "smap10_01.tmx", "smap10_02.tmx", "smap11.tmx", "smap11_01.tmx", "smap11_02.tmx",
    "smap12.tmx", "smap12_01.tmx", "smap12_02.tmx", "smap13.tmx", "smap13_01.tmx", "smap13_02.tmx", "smap13_03.tmx", "smap14.tmx", "smap14_01.tmx",
    "smap14_02.tmx", "smap14_03.tmx"};
/* A plain 4-bit TMX0 (flag 0) whose size matches its header: the checks of the PS2 TMX parser, which accepts nothing else the title and map code use. */
static int plain_tmx4(const uint8_t *t, size_t size)
{
    if (size < TMX_HEADER || t[0] != 2 || t[1] != 0 || memcmp(t + 8, "TMX", 3)) return 0;
    uint32_t total = rd32(t + 4);
    unsigned w = rd16(t + 0x12), h = rd16(t + 0x14), psm = rd16(t + 0x16);
    return rd16(t + 2) == 0 && psm == 0x14 && total == size && total == TMX_HEADER + 0x40 + (size_t)w * h / 2;
}
static int p4_golden_fld_smap_to_ps2_impl(Member *members, const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    Piece pieces[30];
    unsigned count = 0;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_pak2(pak2, size, members, &count, reason, capacity)) return -1;
    if (count != 30) return refuse(reason, capacity, "field map textures: not the 30 table names");
    for (unsigned i = 0; i < 30; ++i) {
        if (strcmp(members[i].name, smap_names[i])) return refuse(reason, capacity, "field map textures: Golden members are not the 30 table names in order");
        if (!plain_tmx4(members[i].bytes, members[i].size)) return refuse(reason, capacity, "field map textures: a member is not a plain 4-bit TMX0");
        pieces[i] = (Piece){members[i].name, members[i].bytes, members[i].size};
    }
    return write_archive(pieces, 30, out, out_size, reason, capacity);
}
int p4_golden_fld_smap_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    /* the member table is on the heap: the caller can be a guest coroutine with a 64 KiB stack */
    Member *members = calloc(PAK_MAX, sizeof *members);
    if (!members) return refuse(reason, capacity, "out of memory");
    int result = p4_golden_fld_smap_to_ps2_impl(members, pak2, size, out, out_size, reason, capacity);
    free(members);
    return result;
}

/* model/pack/<name>.pac (Golden: PAK v2 with the members {<name>.se, <name>.AMD}) -> MODEL/PACK/<NAME>.PAC: the PS2 kind-1 archive mdlCreateModelObjectFromResource reads through H_Cdvd_GetArchiveEntry:
 * entry 0 = the model (the pointer and size that become the model memory pair), entry 1 = the model's sound bank (mdlSeRequestLoad). Golden stores the sound member first; the archive carries the AMD first.
 * The sound bank is the PS2 shape with nothing in it: three bank headers (0x100 bytes each, u32 size 0 at +0xFC; a type-2 enemy model splits the entry into three header-prefixed chunks, a type-1 party
 * model copies the entry), so model-bound sounds are silent (labelled stage-A deviation). A pac with no sound member (bc005.pac) gets the same empty bank. */
static int p4_golden_pac_to_ps2_impl(Member *members, const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    unsigned count = 0;
    int model = -1;
    static const uint8_t no_sound[3 * ENTRY];
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_pak2(pak2, size, members, &count, reason, capacity)) return -1;
    for (unsigned i = 0; i < count; ++i) {
        size_t n = strlen(members[i].name);
        if (n > 4 && ieq(members[i].name + n - 4, ".AMD")) { if (model >= 0) return refuse(reason, capacity, "model pack: two AMD members"); model = (int)i; }
    }
    if (model < 0) return refuse(reason, capacity, "model pack: no AMD member");
    if (members[model].size < 16 || memcmp(members[model].bytes, "CHNK", 4)) return refuse(reason, capacity, "model pack: the AMD member is not a Golden model");
    Piece pieces[2] = {{members[model].name, members[model].bytes, members[model].size}, {"se", no_sound, sizeof no_sound}};
    return write_archive(pieces, 2, out, out_size, reason, capacity);
}
int p4_golden_pac_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    Member *members = calloc(PAK_MAX, sizeof *members);
    if (!members) return refuse(reason, capacity, "out of memory");
    int result = p4_golden_pac_to_ps2_impl(members, pak2, size, out, out_size, reason, capacity);
    free(members);
    return result;
}

/* field/fld_effect.bin (kind-1, ENCONT_N.EPL, F_HAKEN.EPL, P_HAKEN.EPL) -> the PS2 file: the first two members, byte-identical to the PS2 file. */
static int p4_golden_fld_effect_to_ps2_impl(Member *members, const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const char *const names[3] = {"ENCONT_N.EPL", "F_HAKEN.EPL", "P_HAKEN.EPL"};
    Piece pieces[2];
    unsigned count = 0;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_kind1(in, size, members, &count, reason, capacity)) return -1;
    if (count != 3) return refuse(reason, capacity, "field effect archive: not the three known members");
    for (unsigned i = 0; i < 3; ++i)
        if (strcmp(members[i].name, names[i])) return refuse(reason, capacity, "field effect archive: Golden members are not the three known ones in order");
    for (unsigned i = 0; i < 2; ++i) pieces[i] = (Piece){members[i].name, members[i].bytes, members[i].size};
    return write_archive(pieces, 2, out, out_size, reason, capacity);
}
int p4_golden_fld_effect_to_ps2(const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    /* the member table is on the heap: the caller can be a guest coroutine with a 64 KiB stack */
    Member *members = calloc(PAK_MAX, sizeof *members);
    if (!members) return refuse(reason, capacity, "out of memory");
    int result = p4_golden_fld_effect_to_ps2_impl(members, in, size, out, out_size, reason, capacity);
    free(members);
    return result;
}

/* field/lmap_spr/l_map_NN.arc (PAK v2, 10 members) -> FIELD/FLD_LMAP(NN+1).BIN: the five PS2 area sprites, each the Golden SPR (identical sprite entries) with its
 * doubled 8-bit texture decimated 2 x 2 and the doubled flag cleared; the member sizes equal the PS2's. */
static int one_texture_spr(const uint8_t *spr, size_t size, const uint8_t **tex, size_t *tex_size, unsigned *sprites)
{
    if (size < SPR_HEADER || memcmp(spr + 8, "SPR0", 4) || rd16(spr + 0x14) != 1) return -1;
    unsigned sc = rd16(spr + 0x16);
    if (SPR_HEADER + 8u * (1 + sc) > size) return -1;
    uint32_t off = rd32(spr + SPR_HEADER + 4);
    if (off > size || size - off < TMX_HEADER) return -1;
    uint32_t t = rd32(spr + off + 4);
    if (t > size - off) return -1;
    for (unsigned i = 0; i < sc; ++i) {
        uint32_t e = rd32(spr + SPR_HEADER + 8u * (1 + i) + 4);
        if (e > size || size - e < SPRITE_BYTES) return -1;
    }
    *tex = spr + off; *tex_size = t; *sprites = sc;
    return 0;
}
static int lmap_member(const uint8_t *spr, size_t size, uint8_t **out, size_t *out_size)
{
    const uint8_t *tex;
    size_t tsize;
    unsigned sc;
    if (one_texture_spr(spr, size, &tex, &tsize, &sc)) return -1;
    unsigned w = rd16(tex + 0x12), h = rd16(tex + 0x14);
    if (tsize < TMX_HEADER + 0x400 || tex[0] != 2 || tex[1] || memcmp(tex + 8, "TMX", 3) || rd16(tex + 2) != 1 || rd16(tex + 0x16) != 0x13 || ((w | h) & 1) ||
        rd32(tex + 4) != tsize || tsize != TMX_HEADER + 0x400 + (size_t)w * h) return -1;
    size_t ntex = TMX_HEADER + 0x400 + (size_t)(w / 2) * (h / 2);
    size_t sprites_at = SPR_HEADER + 8u * (1 + sc), pos = (sprites_at + (size_t)SPRITE_BYTES * sc + 63) / 64 * 64;
    uint8_t *o = calloc(1, pos + ntex);
    if (!o) return -1;
    memcpy(o + 8, "SPR0", 4);
    wr32(o, 1); wr32(o + 4, 0); wr32(o + 0x0C, SPR_HEADER); wr32(o + 0x10, (uint32_t)(pos + ntex - 4));
    wr16(o + 0x14, 1); wr16(o + 0x16, sc); wr32(o + 0x18, SPR_HEADER); wr32(o + 0x1C, SPR_HEADER + 8);
    wr32(o + SPR_HEADER, 0); wr32(o + SPR_HEADER + 4, (uint32_t)pos);
    memcpy(o + pos, tex, TMX_HEADER + 0x400);
    wr16(o + pos + 2, 0); wr32(o + pos + 4, (uint32_t)ntex); wr16(o + pos + 0x12, w / 2); wr16(o + pos + 0x14, h / 2);
    const uint8_t *pix = tex + TMX_HEADER + 0x400;
    uint8_t *dst = o + pos + TMX_HEADER + 0x400;
    for (unsigned y = 0; y < h; y += 2)
        for (unsigned x = 0; x < w; x += 2) *dst++ = pix[(size_t)y * w + x];
    for (unsigned i = 0; i < sc; ++i) {
        uint32_t e = rd32(spr + SPR_HEADER + 8u * (1 + i) + 4);
        wr32(o + SPR_HEADER + 8u * (1 + i), 0); wr32(o + SPR_HEADER + 8u * (1 + i) + 4, (uint32_t)(sprites_at + (size_t)SPRITE_BYTES * i));
        memcpy(o + sprites_at + (size_t)SPRITE_BYTES * i, spr + e, SPRITE_BYTES);
    }
    *out = o; *out_size = pos + ntex;
    return 0;
}
static int p4_golden_lmap_area_to_ps2_impl(Member *members, const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const char *const names[5] = {"l_map_s_dou.spr", "l_map_s_inaba.spr", "l_map_s_jyu.spr", "l_map_s_same.spr", "l_map_s_yaso.spr"};
    Piece pieces[5];
    uint8_t *made[5] = {0};
    unsigned count = 0;
    int result = -1;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_pak2(pak2, size, members, &count, reason, capacity)) return -1;
    for (unsigned k = 0; k < 5; ++k) {
        unsigned found = count;
        size_t n = 0;
        for (unsigned i = 0; i < count; ++i) if (!strcmp(members[i].name, names[k])) { found = i; break; }
        if (found == count) { refuse(reason, capacity, "area map: a PS2 sprite is missing from the Golden pack"); goto done; }
        if (lmap_member(members[found].bytes, members[found].size, &made[k], &n)) { refuse(reason, capacity, "area map: not a doubled 8-bit one-texture SPR0"); goto done; }
        pieces[k] = (Piece){names[k], made[k], n};
    }
    result = write_archive(pieces, 5, out, out_size, reason, capacity);
done:
    for (unsigned i = 0; i < 5; ++i) free(made[i]);
    return result;
}
int p4_golden_lmap_area_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    /* the member table is on the heap: the caller can be a guest coroutine with a 64 KiB stack */
    Member *members = calloc(PAK_MAX, sizeof *members);
    if (!members) return refuse(reason, capacity, "out of memory");
    int result = p4_golden_lmap_area_to_ps2_impl(members, pak2, size, out, out_size, reason, capacity);
    free(members);
    return result;
}

/* SMAP/I_MINI_MAP01.SPR: Golden's mini map is re-authored (one 192 x 192 frame, doubled textures), so the file is a stage-A shell with the PS2 table shape: the three PS2
 * textures transparent, the 14 PS2 sprite entries (texture, rectangle, mode word). */
int p4_golden_minimap_shell(uint8_t **out, size_t *out_size)
{
    static const struct { unsigned w, h, psm; } textures[3] = {{128, 128, 0x14}, {64, 64, 0x13}, {64, 64, 0x14}};
    static const struct { int tex; unsigned rect[4], mode; } sprites[14] = {
        {0, {1, 1, 89, 87}, 4}, {0, {1, 1, 89, 87}, 5}, {0, {1, 1, 89, 87}, 6}, {0, {1, 1, 89, 87}, 7}, {1, {1, 1, 31, 30}, 4}, {1, {44, 42, 63, 59}, 4},
        {1, {32, 1, 53, 22}, 4}, {1, {44, 23, 63, 41}, 4}, {1, {44, 23, 63, 41}, 4}, {1, {44, 23, 63, 41}, 4}, {1, {21, 47, 34, 59}, 4},
        {1, {1, 31, 20, 49}, 4}, {1, {21, 31, 38, 46}, 4}, {2, {1, 1, 41, 39}, 4}};
    size_t sprites_at = SPR_HEADER + 8u * 17, pos = (sprites_at + (size_t)SPRITE_BYTES * 14 + 15) / 16 * 16, at[3], tsize[3], total;
    if (!out || !out_size) return -1;
    for (unsigned i = 0; i < 3; ++i) {
        size_t pixels = (size_t)textures[i].w * textures[i].h;
        tsize[i] = TMX_HEADER + (textures[i].psm == 0x13 ? 0x400u + pixels : 0x40u + pixels / 2);
        at[i] = pos;
        pos = (pos + tsize[i] + 15) / 16 * 16;
    }
    total = pos;
    uint8_t *spr = calloc(1, total);
    if (!spr) return -1;
    memcpy(spr + 8, "SPR0", 4);
    wr32(spr, 1); wr32(spr + 0x0C, SPR_HEADER); wr32(spr + 0x10, (uint32_t)(total - 4));
    wr16(spr + 0x14, 3); wr16(spr + 0x16, 14); wr32(spr + 0x18, SPR_HEADER); wr32(spr + 0x1C, SPR_HEADER + 8 * 3);
    for (unsigned i = 0; i < 3; ++i) {
        uint8_t *t = spr + at[i];
        wr32(spr + SPR_HEADER + 8u * i + 4, (uint32_t)at[i]);
        wr16(t, 2); wr32(t + 4, (uint32_t)tsize[i]); memcpy(t + 8, "TMX0", 4);
        wr16(t + 0x10, 1); wr16(t + 0x12, textures[i].w); wr16(t + 0x14, textures[i].h); wr16(t + 0x16, textures[i].psm);
    }
    for (unsigned i = 0; i < 14; ++i) {
        size_t e = sprites_at + (size_t)SPRITE_BYTES * i;
        wr32(spr + SPR_HEADER + 8u * (3 + i) + 4, (uint32_t)e);
        wr32(spr + e + 0x14, (uint32_t)sprites[i].tex); wr32(spr + e + 0x18, sprites[i].mode);
        for (unsigned r = 0; r < 4; ++r) wr32(spr + e + 0x54 + 4u * r, sprites[i].rect[r]);
        memset(spr + e + 0x64, 0x80, 16);
    }
    *out = spr; *out_size = total;
    return 0;
}

/* ---- BGM: PCM -> PS2 CRI ADX (docs/golden_mode/golden-stage-a-deviations.md, "BGM") ------------------------------------------------------ */

/* Version 4 ADX with a loop block: the header layout the PS2 reader takes (src/cri/adx_hdr.c): +0 0x8000, +2 data offset - 4, +4 coding 3,
 * +5 frame bytes 18, +6 bits 4, +7 channels, +8 rate, +12 total samples, +16 cutoff, +18/+19 version 4 rev 0, +24..+31 the initial delays,
 * +32 loop block {u16 instruction samples, u16 loop count 1, u16 0, u16 type 1, u32 start sample, u32 start byte, u32 end sample, u32 end byte},
 * "(c)CRI" ends the header. */
enum { ADXE_HEAD = 0x40, ADXE_FRAME_SAMPLES = 32, ADXE_FRAME_BYTES = 18, ADXE_CUTOFF = 500 };
static void be16w(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void be32w(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static int clip16(int v) { return v < -32768 ? -32768 : v > 32767 ? 32767 : v; }

/* The retail predictor coefficients (src/cri/cri_glue.c ADX_GetCoefficient, single precision, plain host cosf). */
static void adx_enc_coefficients(unsigned rate, int *c1, int *c2)
{
    float s2 = sqrtf(2.0f);
    float a = s2 - cosf(((float)ADXE_CUTOFF * 0x1.921fb4p+2f) / (float)rate);
    float k = s2 - 1.0f;
    float b = (a - sqrtf((a + k) * (a - k))) / k;
    *c1 = (int16_t)(int32_t)((b + b) * 4096.0f);
    *c2 = (int16_t)(int32_t)(-b * b * 4096.0f);
}

/* One frame (32 samples of one channel, `stride` ints apart): closed-loop quantisation against the decoder's own history (h[0] = last, h[1] = before). */
static void adx_enc_frame(const int16_t *x, unsigned stride, unsigned count, int c1, int c2, int *h, uint8_t *dst)
{
    int p1 = h[0], p2 = h[1], peak = 0, scale, nib[ADXE_FRAME_SAMPLES] = {0}, s1, s2;
    for (unsigned i = 0; i < ADXE_FRAME_SAMPLES; ++i) {                    /* open-loop estimate from the source samples */
        int v = i < count ? x[(size_t)i * stride] : 0;
        int r = v - ((c1 * p1 + c2 * p2) >> 12);
        if (r < 0) r = -r;
        if (r > peak) peak = r;
        p2 = p1; p1 = v;
    }
    scale = peak ? (peak + 6) / 7 : 0;
    for (int attempt = 0; attempt < 16; ++attempt) {
        int clipped = 0;
        s1 = h[0]; s2 = h[1];
        for (unsigned i = 0; i < ADXE_FRAME_SAMPLES; ++i) {
            int v = i < count ? x[(size_t)i * stride] : 0;
            int pred = (c1 * s1 + c2 * s2) >> 12, r = v - pred, q = 0;
            if (scale) {
                q = r >= 0 ? (r + scale / 2) / scale : -((-r + scale / 2) / scale);
                if (q > 7) { q = 7; clipped = clipped || r > 7 * scale + scale; }
                if (q < -8) { q = -8; clipped = clipped || -r > 8 * scale + scale; }
            }
            nib[i] = q;
            s2 = s1; s1 = clip16(q * scale + pred);
        }
        if (!clipped || scale >= 0x7FFF) break;
        scale += scale / 8 + 1;
        if (scale > 0x7FFF) scale = 0x7FFF;
    }
    be16w(dst, (uint32_t)scale);
    for (unsigned i = 0; i < ADXE_FRAME_SAMPLES; i += 2) dst[2 + i / 2] = (uint8_t)((nib[i] & 15) << 4 | (nib[i + 1] & 15));
    h[0] = s1; h[1] = s2;
}

struct P4GoldenAdxEnc {
    uint8_t *adx;
    size_t size;
    uint32_t frames, blocks, block, fill;                      /* declared frames, blocks, next block to write, frames waiting in `pending` */
    unsigned channels;
    int c1, c2, history[2][2];
    int16_t pending[ADXE_FRAME_SAMPLES * 2];
};

P4GoldenAdxEnc *p4_golden_adx_enc_begin(uint32_t frames, uint32_t rate, unsigned channels, int loop, uint32_t loop_start, uint32_t loop_end, char *reason, size_t capacity)
{
    if (!frames || rate < 8000 || rate > 96000 || channels < 1 || channels > 2) { refuse(reason, capacity, "PCM shape not supported (1..2 channels, 8..96 kHz, at least one frame)"); return NULL; }
    uint32_t blocks = (frames + ADXE_FRAME_SAMPLES - 1) / ADXE_FRAME_SAMPLES;
    size_t data = (size_t)blocks * ADXE_FRAME_BYTES * channels, total = ADXE_HEAD + data + 2048;
    uint32_t s = 0, e = 0;
    if (loop) {
        /* the loop points are frame aligned (the decoder restarts at a frame): start rounded down, end rounded up, both clamped to the stream */
        s = loop_start / ADXE_FRAME_SAMPLES * ADXE_FRAME_SAMPLES;
        e = (loop_end + ADXE_FRAME_SAMPLES - 1) / ADXE_FRAME_SAMPLES * ADXE_FRAME_SAMPLES;
        if (e > blocks * ADXE_FRAME_SAMPLES) e = blocks * ADXE_FRAME_SAMPLES;
        if (loop_end <= loop_start || s >= e) { refuse(reason, capacity, "loop points out of order"); return NULL; }
    }
    P4GoldenAdxEnc *enc = calloc(1, sizeof *enc);
    uint8_t *adx = total < (size_t)1 << 31 ? calloc(1, total) : NULL;
    if (!enc || !adx) { free(enc); free(adx); refuse(reason, capacity, "out of memory"); return NULL; }
    enc->adx = adx; enc->size = total; enc->frames = frames; enc->blocks = blocks; enc->channels = channels;
    adx_enc_coefficients(rate, &enc->c1, &enc->c2);
    be16w(adx, 0x8000); be16w(adx + 2, ADXE_HEAD - 4);
    adx[4] = 3; adx[5] = ADXE_FRAME_BYTES; adx[6] = 4; adx[7] = (uint8_t)channels;
    be32w(adx + 8, rate); be32w(adx + 12, frames); be16w(adx + 16, ADXE_CUTOFF);
    adx[18] = 4; adx[19] = 0;
    be16w(adx + 24, 0x16); be16w(adx + 26, 0x16); be16w(adx + 28, 0x16); be16w(adx + 30, 0x16);
    if (loop) {
        be16w(adx + 32, 0); be16w(adx + 34, 1); be16w(adx + 36, 0); be16w(adx + 38, 1);
        be32w(adx + 40, s); be32w(adx + 44, ADXE_HEAD + (s / ADXE_FRAME_SAMPLES) * ADXE_FRAME_BYTES * channels);
        be32w(adx + 48, e); be32w(adx + 52, ADXE_HEAD + (e / ADXE_FRAME_SAMPLES) * ADXE_FRAME_BYTES * channels);
    }
    memcpy(adx + ADXE_HEAD - 6, "(c)CRI", 6);
    return enc;
}

static const int16_t zero_pcm[ADXE_FRAME_SAMPLES * 2];
static void adx_enc_block(P4GoldenAdxEnc *e, const int16_t *pcm, uint32_t count)
{
    for (unsigned ch = 0; ch < e->channels; ++ch)
        adx_enc_frame(pcm + ch, e->channels, count, e->c1, e->c2, e->history[ch], e->adx + ADXE_HEAD + ((size_t)e->block * e->channels + ch) * ADXE_FRAME_BYTES);
    ++e->block;
}

int p4_golden_adx_enc_push(P4GoldenAdxEnc *e, const int16_t *pcm, uint32_t frames)
{
    if (!e || (!pcm && frames)) return -1;
    while (frames && e->block < e->blocks) {
        if (e->fill || frames < ADXE_FRAME_SAMPLES) {                      /* finish or start a partial block */
            uint32_t take = ADXE_FRAME_SAMPLES - e->fill < frames ? ADXE_FRAME_SAMPLES - e->fill : frames;
            memcpy(e->pending + (size_t)e->fill * e->channels, pcm, (size_t)take * e->channels * sizeof *pcm);
            e->fill += take; pcm += (size_t)take * e->channels; frames -= take;
            if (e->fill == ADXE_FRAME_SAMPLES) { adx_enc_block(e, e->pending, ADXE_FRAME_SAMPLES); e->fill = 0; }
        } else {
            adx_enc_block(e, pcm, ADXE_FRAME_SAMPLES);
            pcm += (size_t)ADXE_FRAME_SAMPLES * e->channels; frames -= ADXE_FRAME_SAMPLES;
        }
    }
    return 0;
}

/* Finishes the stream (a short input is padded with silence to the declared length) and hands the file over; the encoder is freed either way. */
int p4_golden_adx_enc_end(P4GoldenAdxEnc *e, uint8_t **out, size_t *out_size)
{
    if (!e) return -1;
    if (e->fill && e->block < e->blocks) { adx_enc_block(e, e->pending, e->fill); e->fill = 0; }
    while (e->block < e->blocks) adx_enc_block(e, zero_pcm, 0);
    uint8_t *end = e->adx + ADXE_HEAD + (size_t)e->blocks * ADXE_FRAME_BYTES * e->channels;
    end[0] = 0x80; end[1] = 0x01; end[2] = 0x00; end[3] = 0x0e;
    if (out) *out = e->adx; else free(e->adx);
    if (out_size) *out_size = e->size;
    free(e);
    return 0;
}
void p4_golden_adx_enc_abort(P4GoldenAdxEnc *e)
{
    if (!e) return;
    free(e->adx);
    free(e);
}

int p4_golden_pcm_to_adx(const int16_t *pcm, uint32_t frames, uint32_t rate, unsigned channels, int loop, uint32_t loop_start, uint32_t loop_end,
                         uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!out || !out_size || !pcm) return refuse(reason, capacity, "no input");
    P4GoldenAdxEnc *e = p4_golden_adx_enc_begin(frames, rate, channels, loop, loop_start, loop_end, reason, capacity);
    if (!e) return -1;
    if (p4_golden_adx_enc_push(e, pcm, frames)) { p4_golden_adx_enc_abort(e); return refuse(reason, capacity, "encoder push failed"); }
    return p4_golden_adx_enc_end(e, out, out_size);
}

/* ---- field route (docs/golden_mode/specs/re/field-env-cmr-p01-pm-golden-vs-ps2.md): fdNNN_MMM.arc -> FIELD/PACK/FNNN_MMM.P00, the empty scenery P01, PM1/PM2/PM3 ----------------- */

enum { ENV_PS2_SIZE = 1024, ENV_READ_END = 0x37C, ENV_FOG_AT = 0x294, ENV_FOG_END = 0x374, ENV_MAGIC = 0x23456789, ENV_PS2_VERSION = 0x10008,
       CMR_PS2_SIZE = 1024, CMR_READ_END = 0x250, CMR_MAGIC = 0x34567890 };

/* Golden ENV (version 0x10000..0x10014, at least 0x37C bytes) -> the 1,024-byte version 0x10008 file the PS2 loader consumes: Golden[0..0x293] + Golden[0x374..0x37B], rest zero.
 * The PS2 fog block 0x294..0x373 stays zero: no retail PS2 ENV carries fog the PS2 loader applies (GoldenBoot-12 fog audit), Golden zeroed it too. */
int p4_golden_env_to_ps2(const uint8_t *in, size_t size, uint8_t out[1024], char *reason, size_t capacity)
{
    if (!in || size < ENV_READ_END) return refuse(reason, capacity, "ENV shorter than 0x37C");
    uint32_t version = rd32(in + 4);
    if (rd32(in) != ENV_MAGIC || version < 0x10000 || version > 0x10014) return refuse(reason, capacity, "ENV magic or version not understood");
    memset(out, 0, ENV_PS2_SIZE);
    memcpy(out, in, ENV_FOG_AT);
    memcpy(out + ENV_FOG_END, in + ENV_FOG_END, ENV_READ_END - ENV_FOG_END);
    wr32(out + 4, ENV_PS2_VERSION);
    return 0;
}
/* Golden CMR (0x250 bytes or more, version 0x10000..0x10002) -> 1,024 bytes: bytes 0..0x24F, rest zero. */
int p4_golden_cmr_to_ps2(const uint8_t *in, size_t size, uint8_t out[1024], char *reason, size_t capacity)
{
    if (!in || size < CMR_READ_END) return refuse(reason, capacity, "CMR shorter than 0x250");
    uint32_t version = rd32(in + 4);
    if (rd32(in) != CMR_MAGIC || version < 0x10000 || version > 0x10002) return refuse(reason, capacity, "CMR magic or version not understood");
    memset(out, 0, CMR_PS2_SIZE);
    memcpy(out, in, CMR_READ_END);
    return 0;
}
/* The ENV member 'fMMM_SSS.ENV' of a pack: its state number SSS (the number after the underscore), -1 when the name is not that shape. */
static int env_member_state(const char *name, unsigned major)
{
    unsigned a = 0, b = 0;
    char tail[8] = {0};
    int n = 0;
    if (sscanf(name, "f%3u_%3u.%4s%n", &a, &b, tail, &n) < 3 || a != major || n != (int)strlen(name) || !ieq(tail, "ENV")) return -1;
    return (int)b;
}
static int env_pack_has(const Member *m, unsigned count, unsigned major, unsigned state)
{
    for (unsigned i = 0; i < count; ++i) if (env_member_state(m[i].name, major) == (int)state) return 1;
    return 0;
}
int p4_golden_field_pack_to_ps2(const uint8_t *pak2, size_t size, unsigned major, unsigned minor, uint8_t **out, size_t *out_size, unsigned *converted,
                                char *reason, size_t capacity)
{
    Member members[PAK_MAX];
    Piece pieces[2 * PAK_MAX];
    uint8_t *made[PAK_MAX] = {0};
    char alias_names[PAK_MAX][16];
    unsigned count = 0, kept = 0, made_count = 0, env_done = 0, aliases = 0;
    int result = -1;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (converted) *converted = 0;
    if (!out || !out_size) return refuse(reason, capacity, "no output");
    if (parse_pak2(pak2, size, members, &count, reason, capacity)) return -1;
    for (unsigned i = 0; i < count; ++i) {
        size_t len = strlen(members[i].name);
        const uint8_t *bytes = members[i].bytes;
        size_t n = members[i].size;
        if (len > 4 && ieq(members[i].name + len - 4, ".ENV")) {
            uint8_t *conv = malloc(ENV_PS2_SIZE);
            if (!conv) { refuse(reason, capacity, "out of memory"); goto done; }
            if (p4_golden_env_to_ps2(bytes, n, conv, NULL, 0)) { free(conv); continue; }   /* an ENV that is not understood is left out: the PS2 loader then applies nothing */
            made[made_count++] = conv; bytes = conv; n = ENV_PS2_SIZE; ++env_done;
        } else if (len > 4 && ieq(members[i].name + len - 4, ".CMR")) {
            uint8_t *conv = malloc(CMR_PS2_SIZE);
            if (!conv) { refuse(reason, capacity, "out of memory"); goto done; }
            if (p4_golden_cmr_to_ps2(bytes, n, conv, NULL, 0)) { free(conv); continue; }
            made[made_count++] = conv; bytes = conv; n = CMR_PS2_SIZE;
        }
        pieces[kept++] = (Piece){members[i].name, bytes, n};
    }
    /* The PS2 resolver adds +900 to the base state for the weather conditions 1, 3 and 4 while flag 0x8A is set; Golden's own resolver (FUN_00659580) keeps the BASE state there
     * and ships no +900 member. So a PS2 request for state + 900 is answered by the member of the base state (field-env-cmr-p01-pm spec, section 7). */
    (void)minor;
    for (unsigned i = 0, base_count = kept; i < base_count && aliases < PAK_MAX; ++i) {
        int st = env_member_state(pieces[i].name, major);
        if (st < 0 || st >= 100 || env_pack_has(members, count, major, (unsigned)st + 900)) continue;
        snprintf(alias_names[aliases], sizeof alias_names[aliases], "f%03u_%03u.ENV", major, (unsigned)st + 900);
        pieces[kept++] = (Piece){alias_names[aliases++], pieces[i].bytes, pieces[i].size};
    }
    if (converted) *converted = env_done;
    result = write_archive(pieces, kept, out, out_size, reason, capacity);
done:
    for (unsigned i = 0; i < made_count; ++i) free(made[i]);
    return result;
}

/* FIELD/PACK/FNNN_MMM.P01: the scenery archive. Stand-in A (specification section P01): ONE member 'fNNN_MMM.rws' = a 12-byte empty RenderWare extension chunk
 * {3, 0, 0x1C020037}: a valid stream with no clump, so the PS2 loader takes its designed "resource without scene" state (flag 0x10000000). No geometry.
 * With a camera path (stand-in with spline) the stream also carries the field's camera spline as the PS2's chunk 0x0C (FldResource_ParseChunks case 12 -> the
 * resource's animation = FldRaySelectionResource.cameraPath, read by the path camera modes 3/4 of FldCameraAdvanceCurve): the chunk of a PS2 pack is
 * {0x0C, 0x28 + 12 n, 0x1C020037} + a 0x28-byte header (32 zero bytes, u32 n at +0x20, u32 kind at +0x24; kind 1 in every camera spline measured: f008_002) + n x 3 floats;
 * func_003bba90 / func_003bb210 / func_003bbbe0 (the guest loader) build and evaluate the curve. */
int p4_golden_p01_stand_in_camera(unsigned major, unsigned minor, const float (*points)[3], unsigned count, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    static const uint8_t ext[12] = {3, 0, 0, 0, 0, 0, 0, 0, 0x37, 0x00, 0x02, 0x1C};
    char name[32];
    uint8_t rws[12 + 0x28 + 12 * 32 + 12];
    size_t size = 0;
    if (count && (!points || count > 32)) return refuse(reason, capacity, "camera spline: more than 32 keys (the PS2 camera asserts at 0x20)");
    if (count) {
        wr32(rws, 0x0C); wr32(rws + 4, 0x28 + 12 * count); wr32(rws + 8, 0x1C020037);
        memset(rws + 12, 0, 0x28);
        wr32(rws + 12 + 0x20, count); wr32(rws + 12 + 0x24, 1);
        for (unsigned i = 0; i < count; ++i)
            for (unsigned k = 0; k < 3; ++k) { uint32_t bits; memcpy(&bits, &points[i][k], 4); wr32(rws + 12 + 0x28 + 12 * i + 4 * k, bits); }
        size = 12 + 0x28 + 12 * (size_t)count;
    }
    memcpy(rws + size, ext, sizeof ext); size += sizeof ext;
    snprintf(name, sizeof name, "f%03u_%03u.rws", major, minor);
    /* A dungeon floor asks the archive for one stream per part of its load list: band A (majors 40..49, F04n_000.P01) the parts of floor `major`, band B (60..69, F06n_00m.P01) the
     * special list of the floor `major - 20` (FldResource_QueueFieldResources; the P01 of F06n_00m is byte-identical to the floor's own). Every part number 1..14 gets the same empty
     * extension chunk, so a part resource is the designed "resource without scene" (the native part model is installed by the field hooks) instead of a member the loader cannot find. */
    if ((major >= 40 && major <= 49) || (major >= 60 && major <= 69)) {
        enum { PARTS = 14 };
        char part_names[PARTS + 1][32];
        Piece pieces[PARTS + 1];
        unsigned floor = major >= 60 ? major - 20 : major;
        for (unsigned part = 1; part <= PARTS; ++part) {
            snprintf(part_names[part - 1], sizeof part_names[0], "f%03u_%03u.rws", floor, part);
            pieces[part - 1] = (Piece){part_names[part - 1], rws, size};
        }
        if (major >= 60 || minor == 0 || minor > PARTS) {          /* the own member, unless it is one of the part names */
            pieces[PARTS] = (Piece){name, rws, size};
            return write_archive(pieces, PARTS + 1, out, out_size, reason, capacity);
        }
        return write_archive(pieces, PARTS, out, out_size, reason, capacity);
    }
    Piece piece = {name, rws, size};
    return write_archive(&piece, 1, out, out_size, reason, capacity);
}
int p4_golden_p01_stand_in(unsigned major, unsigned minor, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    return p4_golden_p01_stand_in_camera(major, minor, NULL, 0, out, out_size, reason, capacity);
}
/* Golden's camera path (field/pack/fNNN_MMM.arc::fNNN_MMM_spline.AMD: a bone `spline_point_NN_Bone` per key, the key = the bone's translation) -> the keys in PS2
 * space (x, -y, -z): measured identical to the 7 keys of the PS2 f008_002 pack (point 5 = the camera record's position of f008_002.CMR). */
typedef struct SplineScan { float (*points)[3]; unsigned max, count; uint32_t seen; int bad; } SplineScan;
/* GMO walk (docs/golden_mode/specs/re model formats; tests/golden_dungeon_floors.py _gmo_walk): entries {u16 type, u16 header, u32 size}: a command (type & 0x8000, header 0) is `size` bytes
 * with its operands from +8; a block has its children offset at +8, its data offset at +12 and its NUL-terminated name from +16 to +header. A bone (type 4) named spline_point_NN_Bone carries
 * the key as its 0x8048 command (three floats). */
static void spline_scan(const uint8_t *g, size_t size, size_t o, size_t end, SplineScan *scan, int depth)
{
    while (!scan->bad && o + 8 <= end && depth < 16) {
        unsigned type = rd16(g + o), head = rd16(g + o + 2);
        size_t entry = rd32(g + o + 4);
        if (head == 0 && (type & 0x8000)) { if (entry < 8) return; o += entry; continue; }
        if (entry < 16 || o + entry > end || head < 16 || head > entry) return;
        size_t children = rd32(g + o + 8);
        if (type == 4 && head >= 16 + 14 && !memcmp(g + o + 16, "spline_point_", 13)) {
            const uint8_t *name = g + o + 16;
            if (name[13] < '0' || name[13] > '9' || name[14] < '0' || name[14] > '9') { scan->bad = 1; return; }
            unsigned index = (unsigned)((name[13] - '0') * 10 + (name[14] - '0'));
            int found = 0;
            for (size_t c = o + children; c + 8 <= o + entry;) {
                unsigned ct = rd16(g + c), ch = rd16(g + c + 2);
                size_t cs = rd32(g + c + 4);
                if (cs < 8 || c + cs > o + entry) break;
                if (ch == 0 && ct == 0x8048 && cs >= 8 + 12) {
                    for (unsigned k = 0; k < 3; ++k) { uint32_t bits = rd32(g + c + 8 + 4 * k); float v; memcpy(&v, &bits, 4); if (!isfinite(v)) scan->bad = 1; scan->points[index < scan->max ? index : 0][k] = k ? -v : v; }
                    found = 1;
                }
                c += cs;
            }
            if (!found || index >= scan->max || index >= 32 || (scan->seen & (1u << index))) scan->bad = 1;
            else { scan->seen |= 1u << index; ++scan->count; }
        }
        if (children > 0 && children < entry) spline_scan(g, size, o + children, o + entry, scan, depth + 1);
        o += entry;
    }
}
int p4_golden_spline_from_amd(const uint8_t *amd, size_t size, float (*points)[3], unsigned max, unsigned *count, char *reason, size_t capacity)
{
    if (size < 8 || memcmp(amd, "CHNK", 4)) return refuse(reason, capacity, "camera spline: not an AMD");
    uint32_t members = rd32(amd + 4);
    size_t o = 8;
    for (uint32_t i = 0; i < members && o + 24 <= size; ++i) {
        size_t len = rd32(amd + o + 20);
        if (len > size - o - 24) break;
        if (!strncmp((const char *)amd + o, "MODEL_DATA", 16) && len >= 24 && !memcmp(amd + o + 24, "OMG.", 4)) {
            const uint8_t *g = amd + o + 24;
            size_t root = rd32(g + 20);
            SplineScan scan = {points, max > 32 ? 32 : max, 0, 0, 0};
            if (16 + root > len) return refuse(reason, capacity, "camera spline: the model data is cut short");
            spline_scan(g, len, 16, 16 + root, &scan, 0);
            if (scan.bad || !scan.count || scan.seen != (scan.count >= 32 ? 0xFFFFFFFFu : (1u << scan.count) - 1))
                return refuse(reason, capacity, "camera spline: the keys spline_point_00.. are missing, repeated, not finite or not contiguous");
            *count = scan.count;
            return 0;
        }
        o += 24 + len;
    }
    return refuse(reason, capacity, "camera spline: no model data");
}

/* PM1/PM2/PM3 (evtPolygonMovieBind 0x28FC40): the problems the PS2 reader would meet: magic, variant word, unknown record code, element size, bounds. 0 = safe as is. */
int p4_golden_pm_check(int kind, const uint8_t *d, size_t size, char *reason, size_t capacity)
{
    static const uint8_t codes1[] = {1, 2, 3, 6, 7, 8, 9, 10, 11, 12, 22, 23, 27}, codes2[] = {0, 1, 4, 5, 13, 14, 15, 16, 17, 18, 19, 20, 21, 24, 25, 26}, codes3[] = {4};
    static const struct { int kind; uint32_t code, size; } fixed[] = {{1, 1, 32}, {1, 3, 32}, {1, 7, 16}, {1, 2, 16}, {2, 0, 36}, {2, 4, 60}, {2, 13, 48}, {2, 21, 20}, {2, 26, 304}, {3, 4, 60}};
    static const uint32_t variant[4] = {0, 3, 12, 12};
    if (kind < 1 || kind > 3 || !d || size < 0x20) return refuse(reason, capacity, "PM file shorter than its 0x20-byte header");
    if (memcmp(d + 8, kind == 1 ? "PMD1" : kind == 2 ? "PMD2" : "PMD3", 4)) return refuse(reason, capacity, "PM magic is wrong");
    if (rd32(d + 0x14) != variant[kind]) return refuse(reason, capacity, "PM variant word is not the PS2 one");
    uint32_t n = rd32(d + 0x10);
    if (n > (size - 0x20) / 16) return refuse(reason, capacity, "PM record table runs past the file");
    for (uint32_t i = 0; i < n; ++i) {
        const uint8_t *r = d + 0x20 + 16u * i;
        uint32_t code = rd32(r), esize = rd32(r + 4), count = rd32(r + 8), off = rd32(r + 12);
        const uint8_t *list = kind == 1 ? codes1 : kind == 2 ? codes2 : codes3;
        size_t lists = kind == 1 ? sizeof codes1 : kind == 2 ? sizeof codes2 : sizeof codes3;
        int known = 0;
        for (size_t k = 0; k < lists; ++k) known |= list[k] == code;
        if (!known) return refuse(reason, capacity, "PM record code is outside the PS2 vocabulary (the binder would assert)");
        uint64_t end = (uint64_t)off + esize;
        for (size_t k = 0; k < sizeof fixed / sizeof fixed[0]; ++k)
            if (fixed[k].kind == kind && fixed[k].code == code) {
                if (esize != fixed[k].size) return refuse(reason, capacity, "PM record element size is not the PS2 one");
                end = (uint64_t)off + (uint64_t)esize * count;
            }
        if (end > size) return refuse(reason, capacity, "PM record block runs past the end of the file");
    }
    return 0;
}

/* ---- Environment (weather / time-of-day) state: Golden's resolver ---------------------------------------------------------------------
 * Port of golden_env_state of docs/golden_mode/specs/re/field-env-cmr-p01-pm-golden-vs-ps2.md section 7 (the 2020 i386 build's FUN_00659580 with its
 * pre-step FUN_00660670), replacing the PS2 FldEnvResolveState (0x154720) in Golden mode so that Golden's own ENV member names (+150/+250/+450/+650/+750,
 * +810) are requested and no +900 variant ever is. kind = field major id, state = base state, cond = weather condition 0..7, period = time slot 0..5,
 * winter = the date lies in January 1 .. February 29, flag_f12 = Golden's flag 0xF12 (bit 0x40000 of the dword at +0x1E0), band_state = the step record's
 * state when the current room is in a band (-1 = not in a band). */
static const struct { int8_t kind, state, to_kind, to_state; } env_winter[] = {
    {1, 2, 1, 1}, {6, 0x12, 6, 0xF}, {6, 0x13, 6, 0xE}, {6, 0x14, 6, 9}, {7, 4, 7, 1}, {8, 0xC, 8, 1}, {8, 0xD, 8, 2}, {8, 0xE, 8, 9},
    {9, 5, 9, 1}, {10, 5, 10, 1}, {10, 6, 10, 2}, {0xD, 9, 0xD, 8}, {0x11, 5, 0x11, 1}, {0x11, 6, 0x11, 3}
};
int32_t p4_golden_env_state(int32_t kind, int32_t state, int32_t cond, int32_t period, int flag_8a, int winter, int flag_f12, int32_t band_state)
{
    if (winter)
        for (size_t i = 0; i < sizeof env_winter / sizeof env_winter[0]; ++i)
            if (env_winter[i].kind == kind && env_winter[i].state == state) { kind = env_winter[i].to_kind; state = env_winter[i].to_state; break; }
    int32_t env = state;
    if (kind == 0x1C) return state == 2 ? (flag_f12 ? 3 : 2) : state;
    if (kind >= 0x14 && kind < 0x28) return state;
    if (band_state >= 0) return band_state;
    switch (kind) {
    case 4: case 14: case 15: case 16: case 18: case 100: return state;
    case 6: if (state <= 5) env = 1; break;
    case 8:
        if (state == 5) return period == 5 ? (winter ? 755 : 205) : (winter ? 655 : 5);
        if (state >= 3 && state <= 8) return state;
        if (state == 0xF) return 3;
        if (state == 0xB) return state;
        break;
    case 9: if (state != 1 && state != 4) return state; break;
    case 10: if (state == 4) env = 3; break;
    case 11: if (state == 2) return 2; break;
    case 12: if (state == 4 || state == 3) return state; break;
    case 13: if (state != 8) return state; break;
    case 17: if (state == 8 || state == 9) return state; break;
    default: break;
    }
    if (flag_8a) return (cond == 0 || cond == 2) ? env + 800 + (period == 5 ? 10 : 0) : env;
    switch (cond) {
    case 0: case 6: return env + (period == 4 ? 100 : period == 5 ? 200 : 0);
    case 1: case 4: return env + (period < 5 ? 600 : period == 5 ? 700 : 0);
    case 2: case 3: {
        int snow = cond == 2 ? winter : 1;
        return env + (snow ? (period < 5 ? 650 : period == 5 ? 750 : 0) : (period < 5 ? 400 : period == 5 ? 500 : 0));
    }
    case 5: return env + 450;
    case 7: return env + (period < 5 ? 150 : period == 5 ? 250 : 0);
    default: return env;
    }
}
