/* Golden event/cmm.bin (PAK v2) -> PS2 EVENT/CMM.BIN archive (src/platform/golden/golden_cmm_pack.c); synthetic data only. */
#include "../src/platform/golden/golden_cmm_pack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); return 1; } } while (0)

static const char *const names[28] = {
    "cmmFormat.dat", "cmmName.dat", "cmmPlace.dat", "cmmEventNo.dat", "cmmCall.dat", "cmmFickleCounter.dat", "cmmNotReservation.dat",
    "cmmHelp.dat", "cmmHelpMember.dat", "cmmHelp.bmd", "cmmPC_PARAM_Help.dat", "cmmPC_PARAM_EXP.dat", "cmmArcanaSPHelp.dat",
    "cmmNotInvite.dat", "cmmCommunityStatus.dat", "cmmArbeit.dat", "cmmEventBGM.dat", "cmmClubName.dat", "cmmEventWEATHER.dat",
    "cmmPC_PARAM_GRADE_POINT.dat", "cmmMailOrder.dat", "cmmMailOrder_Text.dat", "cmmMailOrder_Name.dat", "cmmMemberName.dat",
    "cmmBookTable.dat", "cmmCommunityMaxWork.dat", "cmmFishTrade.dat", "cmmFishingTable.dat"};
static void w32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t r32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
/* Golden row size and row count of member i (the four adapted members have their measured sizes; the month table needs 12 rows). */
static void shape(unsigned i, unsigned *row, unsigned *rows)
{
    *row = 8; *rows = 3;
    if (i == 10) *row = 70;
    if (i == 24) *row = 84;
    if (i == 26) { *row = 96; *rows = 12; }
    if (i == 27) { *row = 72; *rows = 12; }
}
static size_t build(uint8_t *pak, unsigned extra_members, unsigned corrupt)
{
    size_t at = 4;
    w32(pak, 28 + extra_members);
    for (unsigned i = 0; i < 28 + extra_members; ++i) {
        unsigned row, rows, pad = 24;
        const char *name = i < 28 ? names[i] : "cmmFishingGauge.dat";
        if (i < 28) shape(i, &row, &rows); else { row = 12; rows = 2; }
        size_t payload = i == 9 ? 100 : 8 + (size_t)row * rows + pad;
        memset(pak + at, 0, 36 + payload);
        strcpy((char *)pak + at, name);
        w32(pak + at + 32, (uint32_t)payload);
        uint8_t *m = pak + at + 36;
        if (i == 9) memset(m, 0x77, payload);
        else {
            w32(m, row * rows); w32(m + 4, rows);
            for (unsigned r = 0; r < rows; ++r) for (unsigned b = 0; b < row; ++b) m[8 + r * row + b] = (uint8_t)(i * 7 + r * 13 + b);
            if (i == 10) for (unsigned r = 0; r < rows; ++r) for (unsigned l = 0; l < 5; ++l) m[8 + r * row + l * 14 + 12] = 0;
            if (i == 24) for (unsigned r = 0; r < rows; ++r) { m[8 + r * row + 8] = 0xFF; m[8 + r * row + 10] = (uint8_t)(r % 5); }
        }
        if (corrupt == 1 && i == 10) m[8 + 12] = 'x';
        if (corrupt == 2 && i == 24) m[8 + 8] = 9;
        at += 36 + payload;
    }
    return at;
}
int main(void)
{
    static uint8_t pak[65536];
    uint8_t *out = NULL;
    size_t out_size = 0, size = build(pak, 8, 0);
    char reason[200];
    CHECK(!p4_golden_cmm_to_ps2(pak, size, &out, &out_size, reason, sizeof reason));
    /* walk the PS2 archive like H_Cdvd_ParseArchive: 28 entries, names in order, then a zero entry */
    size_t off = 0;
    for (unsigned i = 0; i < 28; ++i) {
        CHECK(out[off] && !strcmp((const char *)out + off, names[i]));
        uint32_t n = r32(out + off + 0xFC);
        const uint8_t *m = out + off + 0x100;
        unsigned row, rows;
        shape(i, &row, &rows);
        if (i == 9) CHECK(n == 100 && m[0] == 0x77);
        else {
            unsigned want_row = i == 10 ? 65 : i == 24 ? 72 : i == 26 ? 72 : i == 27 ? 14 : row, want_rows = i == 27 ? 6 : rows;
            CHECK(n == 8 + want_row * want_rows && r32(m) == want_row * want_rows && r32(m + 4) == want_rows);
            if (i == 10) for (unsigned l = 0; l < 5; ++l) CHECK(m[8 + l * 13 + 1] == (uint8_t)(i * 7 + l * 14 + 1));
            if (i == 24) CHECK(m[8] == (uint8_t)(i * 7) && m[8 + 72] == (uint8_t)(i * 7 + 13));
            if (i == 26) { CHECK(m[8 + 6] == (uint8_t)(i * 7 + 12) && m[8 + 24] == (uint8_t)(i * 7 + 48)); }
            if (i == 27) for (unsigned b = 8; b < n; ++b) CHECK(m[b] == 0);
            if (i == 0) CHECK(m[8] == 0);     /* rows as is: first byte i*7+0 = 0 */
            if (i == 1) CHECK(m[8] == 7);
        }
        off += 0x100 + (n + 0x3F) / 0x40 * 0x40;
    }
    CHECK(out[off] == 0 && out_size == off + 0x100);
    free(out);
    /* refusals */
    size = build(pak, 0, 1);
    CHECK(p4_golden_cmm_to_ps2(pak, size, &out, &out_size, reason, sizeof reason) && !out && strstr(reason, "cmmPC_PARAM_Help") && strstr(reason, "longer than 12"));
    size = build(pak, 0, 2);
    CHECK(p4_golden_cmm_to_ps2(pak, size, &out, &out_size, reason, sizeof reason) && strstr(reason, "cmmBookTable") && strstr(reason, "-1..4"));
    size = build(pak, 0, 0);
    CHECK(p4_golden_cmm_to_ps2(pak, size + 1, &out, &out_size, reason, sizeof reason) && strstr(reason, "trailing"));
    CHECK(p4_golden_cmm_to_ps2(pak, size - 1, &out, &out_size, reason, sizeof reason) && strstr(reason, "past the end"));
    memcpy(pak + 4, "cmmFormaX.dat", 14);
    CHECK(p4_golden_cmm_to_ps2(pak, size, &out, &out_size, reason, sizeof reason) && strstr(reason, "in order"));
    w32(pak, 27);
    CHECK(p4_golden_cmm_to_ps2(pak, size, &out, &out_size, reason, sizeof reason) && strstr(reason, "count"));
    puts("golden_cmm_pack: ok");
    return 0;
}
