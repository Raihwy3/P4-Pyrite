#include "golden_cmm_pack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MEMBERS = 28, ENTRY = 0x100, ALIGN = 0x40, NAME = 0xFC, MAX_PAK_MEMBERS = 64 };
typedef enum { AS_IS, BMD, REPACK_14_TO_13, DROP_TAIL_12, MONTH_PROFILE, ZERO_ROWS } Adapter;
static const struct { const char *name; Adapter adapter; unsigned golden_row; } table[MEMBERS] = {
    {"cmmFormat.dat", AS_IS, 0}, {"cmmName.dat", AS_IS, 0}, {"cmmPlace.dat", AS_IS, 0}, {"cmmEventNo.dat", AS_IS, 0},
    {"cmmCall.dat", AS_IS, 0}, {"cmmFickleCounter.dat", AS_IS, 0}, {"cmmNotReservation.dat", AS_IS, 0}, {"cmmHelp.dat", AS_IS, 0},
    {"cmmHelpMember.dat", AS_IS, 0}, {"cmmHelp.bmd", BMD, 0}, {"cmmPC_PARAM_Help.dat", REPACK_14_TO_13, 70},
    {"cmmPC_PARAM_EXP.dat", AS_IS, 0}, {"cmmArcanaSPHelp.dat", AS_IS, 0}, {"cmmNotInvite.dat", AS_IS, 0},
    {"cmmCommunityStatus.dat", AS_IS, 0}, {"cmmArbeit.dat", AS_IS, 0}, {"cmmEventBGM.dat", AS_IS, 0}, {"cmmClubName.dat", AS_IS, 0},
    {"cmmEventWEATHER.dat", AS_IS, 0}, {"cmmPC_PARAM_GRADE_POINT.dat", AS_IS, 0}, {"cmmMailOrder.dat", AS_IS, 0},
    {"cmmMailOrder_Text.dat", AS_IS, 0}, {"cmmMailOrder_Name.dat", AS_IS, 0}, {"cmmMemberName.dat", AS_IS, 0},
    {"cmmBookTable.dat", DROP_TAIL_12, 84}, {"cmmCommunityMaxWork.dat", AS_IS, 0}, {"cmmFishTrade.dat", MONTH_PROFILE, 96},
    {"cmmFishingTable.dat", ZERO_ROWS, 72}};

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static int refuse(char *reason, size_t capacity, const char *name, const char *text)
{
    if (reason && capacity) snprintf(reason, capacity, "cmm.bin: %s%s%s", name ? name : "", name ? ": " : "", text);
    return -1;
}
typedef struct Piece { uint8_t *bytes; size_t size; } Piece;
/* One DAT member: u32 payload bytes, u32 row count, rows. Returns the adapted member (malloc'd). */
static int adapt(unsigned index, const uint8_t *member, size_t size, Piece *out, char *reason, size_t capacity)
{
    const char *name = table[index].name;
    Adapter adapter = table[index].adapter;
    if (adapter == BMD) {
        out->bytes = malloc(size ? size : 1);
        if (!out->bytes) return refuse(reason, capacity, name, "out of memory");
        memcpy(out->bytes, member, size); out->size = size;
        return 0;
    }
    if (size < 8) return refuse(reason, capacity, name, "truncated DAT header");
    uint32_t payload = rd32(member), rows = rd32(member + 4);
    if (!rows || payload % rows || (uint64_t)payload + 8 > size) return refuse(reason, capacity, name, "bad DAT header");
    uint32_t row = payload / rows, new_row, new_rows = rows;
    if (adapter != AS_IS && row != table[index].golden_row) return refuse(reason, capacity, name, "Golden row size differs from the measured layout");
    switch (adapter) {
    case REPACK_14_TO_13: new_row = 65; break;
    case DROP_TAIL_12: new_row = 72; break;
    case MONTH_PROFILE: new_row = 72; if (rows != 12) return refuse(reason, capacity, name, "the PS2 month accessor needs 12 months"); break;
    case ZERO_ROWS: new_row = 14; new_rows = 6; break;
    default: new_row = row; break;
    }
    out->size = 8 + (size_t)new_row * new_rows;
    out->bytes = calloc(1, out->size);
    if (!out->bytes) return refuse(reason, capacity, name, "out of memory");
    wr32(out->bytes, new_row * new_rows); wr32(out->bytes + 4, new_rows);
    const uint8_t *src = member + 8;
    uint8_t *dst = out->bytes + 8;
    for (uint32_t r = 0; r < rows && adapter != ZERO_ROWS; ++r, src += row, dst += new_row) {
        switch (adapter) {
        case AS_IS: memcpy(dst, src, row); break;
        case REPACK_14_TO_13:
            for (unsigned level = 0; level < 5; ++level) {
                if (src[level * 14 + 12] != 0) { free(out->bytes); out->bytes = NULL; return refuse(reason, capacity, name, "level string longer than 12 characters"); }
                memcpy(dst + level * 13, src + level * 14, 13);
            }
            break;
        case DROP_TAIL_12:
            if (src[8] > 4 && src[8] != 0xFF) { free(out->bytes); out->bytes = NULL; return refuse(reason, capacity, name, "name-table index outside -1..4"); }
            if (src[10] > 4 && src[10] != 0xFF) { free(out->bytes); out->bytes = NULL; return refuse(reason, capacity, name, "name-table index outside -1..4"); }
            memcpy(dst, src, 72);
            break;
        case MONTH_PROFILE:
            for (unsigned k = 0; k < 4; ++k) memcpy(dst + k * 6, src + k * 12, 6);
            memcpy(dst + 24, src + 48, 48);
            break;
        default: break;
        }
    }
    return 0;
}
int p4_golden_cmm_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity)
{
    Piece pieces[MEMBERS];
    size_t offset = 4, total = ENTRY;
    unsigned made = 0;
    int result = -1;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!pak2 || !out || !out_size || size < 4) return refuse(reason, capacity, NULL, "missing or truncated");
    uint32_t count = rd32(pak2);
    if (count < MEMBERS || count > MAX_PAK_MEMBERS) return refuse(reason, capacity, NULL, "member count out of range");
    for (uint32_t i = 0; i < count; ++i) {
        if (size - offset < 36) return refuse(reason, capacity, NULL, "truncated member header");
        uint32_t payload = rd32(pak2 + offset + 32);
        if (payload > size - offset - 36) return refuse(reason, capacity, NULL, "member runs past the end");
        if (i < MEMBERS) {
            char name[33];
            memcpy(name, pak2 + offset, 32); name[32] = 0;
            if (strcmp(name, table[i].name)) return refuse(reason, capacity, name, "the first 28 members are not the PS2 members in order");
        }
        offset += 36 + payload;
    }
    if (offset != size) return refuse(reason, capacity, NULL, "trailing bytes after the last member");
    offset = 4;
    for (uint32_t i = 0; i < MEMBERS; ++i) {
        uint32_t payload = rd32(pak2 + offset + 32);
        if (adapt(i, pak2 + offset + 36, payload, pieces + i, reason, capacity)) goto done;
        ++made;
        total += ENTRY + (pieces[i].size + ALIGN - 1) / ALIGN * ALIGN;
        offset += 36 + payload;
    }
    uint8_t *pack = calloc(1, total);
    if (!pack) { refuse(reason, capacity, NULL, "out of memory"); goto done; }
    size_t at = 0;
    for (unsigned i = 0; i < MEMBERS; ++i) {
        memcpy(pack + at, table[i].name, strlen(table[i].name));
        wr32(pack + at + NAME, (uint32_t)pieces[i].size);
        memcpy(pack + at + ENTRY, pieces[i].bytes, pieces[i].size);
        at += ENTRY + (pieces[i].size + ALIGN - 1) / ALIGN * ALIGN;
    }
    *out = pack; *out_size = total; result = 0;
done:
    for (unsigned i = 0; i < made; ++i) free(pieces[i].bytes);
    return result;
}
