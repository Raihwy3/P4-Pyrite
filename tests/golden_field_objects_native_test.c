/* Golden field object metadata (P3FieldPos bone names): vectors computed with the reference decoder tests/golden_field_objects.py (names are synthetic). */
#include "../src/platform/golden/golden_field_objects.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct { const char *name; int record; unsigned resid, type, id, anim, flags, player; int entry; unsigned entry_type, entry_flags; } Vector;
#define NOENT 0, 0, 0
#define ENT(t, f) 1, t, f
#define RES(r, t, i, a, fl, p, e) 1, r, t, i, a, fl, p, e
static const Vector vectors[] = {
    {"P3FieldPos_01_f_008_Bone", RES(1,0,8,0,0x0,0, ENT(0,1))},
    {"P3FieldPos_12_f_405_on_Bone", RES(12,0,405,1,0x0,0, ENT(0,0))},
    {"P3FieldPos_03_f_201_door_Bone", RES(3,0,201,0,0x1,0, ENT(0,1))},
    {"P3FieldPos_04_f_201_on_door_atari_Bone", RES(4,0,201,1,0x2,0, ENT(0,2))},
    {"P3FieldPos_05_f_100_dobj_Bone", RES(5,0,100,0,0x200000,0, ENT(0,3))},
    {"P3FieldPos_06_f_100_on_pl02_r3_Bone", RES(6,0,100,1,0x90,2, ENT(0,0))},
    {"P3FieldPos_07_g_102_Bone", RES(7,2,102,0,0x0,0, ENT(2,0))},
    {"P3FieldPos_08_sp_150_Bone", RES(208,5,4715,0,0x400,0, NOENT)},
    {"P3FieldPos_09_c_Bone", RES(209,4,0,0,0x200,0, NOENT)},
    {"P3FieldPos_14_el1_Bone", RES(14,8,588,0,0x40,0, NOENT)},
    {"P3FieldPos_15_w_Bone", RES(15,7,0,0,0x1000,0, NOENT)},
    {"P3FieldPos_16_f_050_r2_Bone", RES(16,0,50,0,0x8,0, ENT(0,1))},
    {"P3FieldPos_17_f_051_el_Bone", RES(17,0,51,0,0x40,0, ENT(0,1))},
    {"P3FieldPos_18_f_052_pl05_Bone", RES(18,0,52,0,0x80,5, ENT(0,1))},
    {"P3FieldPos_19_f_053_Bone", RES(19,0,53,0,0x0,0, ENT(0,1))},
    {"P3FieldPos_20_s_Bone", RES(20,3,0,0,0x100,0, NOENT)},
    {"P3FieldPos_10_cr120_st_Bone", RES(210,10,120,0,0x8000,0, NOENT)},
    {"P3FieldPos_11_cr121_ed_Bone", RES(211,11,121,0,0x10000,0, NOENT)},
    {"P3FieldPos_13_cr122_no_Bone", RES(213,12,122,0,0x20000,0, NOENT)},
    {"P3FieldPos_08_sp150_Bone", RES(208,5,150,0,0x400,0, NOENT)},
    {"P3FieldPos_21_cr123_st_no_Bone", RES(221,10,123,0,0x8000,0, NOENT)},
    {"Bone_Other", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {"P3FieldPos-01_f_008", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

int main(void)
{
    for (size_t i = 0; i < sizeof vectors / sizeof vectors[0]; ++i) {
        const Vector *v = &vectors[i];
        P4GoldenFieldObject o;
        int got = p4_golden_p3_parse_name(v->name, strlen(v->name), &o);
        assert(got == v->record);
        if (!got) continue;
        if (o.resid != v->resid || o.type != v->type || o.id != v->id || o.anim != v->anim || o.flags != v->flags || o.player != v->player) {
            fprintf(stderr, "%s: resid %u type %u id %u anim %u flags %x player %u\n", v->name, o.resid, o.type, o.id, o.anim, o.flags, o.player);
            return 1;
        }
        uint16_t type = 0, flags = 0;
        int entry = p4_golden_field_object_entry(&o, &type, &flags);
        assert(entry == v->entry);
        if (entry) assert(type == v->entry_type && flags == v->entry_flags);
    }
    /* the stored name is NUL terminated inside a larger buffer: bytes past it read as 0 */
    {
        char padded[64];
        memset(padded, 'x', sizeof padded);
        memcpy(padded, "P3FieldPos_01_f_008_Bone", 25);
        P4GoldenFieldObject o;
        assert(p4_golden_p3_parse_name(padded, sizeof padded, &o) && o.id == 8 && o.resid == 1);
    }
    /* placement: rows = Rx(ex) Rz(ez) Ry(ey), position (x, -y, -z) */
    {
        const float t[3] = {1, 2, 3}, e[3] = {0.1f, 0.7f, -0.4f}, want[9] = {0.7044663f, 0.38941834f, 0.5933638f, -0.23204115f, 0.91645953f, -0.32597369f, -0.67073402f, 0.09195267f, 0.73597593f};
        float rw[16];
        p4_golden_p3_pose(t, e, rw);
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) assert(fabsf(rw[r * 4 + c] - want[r * 3 + c]) < 1e-5f);
            assert(rw[r * 4 + 3] == 0.0f);
        }
        assert(rw[12] == 1.0f && rw[13] == -2.0f && rw[14] == -3.0f && rw[15] == 0.0f);
    }
    /* object model archive of a field id */
    {
        static const unsigned cases[][4] = {{4, 0, 4, 0}, {60, 3, 40, 0}, {45, 0, 45, 0}, {8, 3, 8, 3}, {1, 2, 1, 1}, {7, 4, 7, 1}, {10, 6, 10, 2}, {13, 9, 13, 8}, {17, 5, 17, 1}, {17, 6, 17, 3}, {6, 18, 6, 15}};
        for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
            unsigned a = 0, b = 0;
            p4_golden_rmd_arc(cases[i][0], cases[i][1], &a, &b);
            assert(a == cases[i][2] && b == cases[i][3]);
        }
    }
    puts("golden_field_objects ok");
    return 0;
}
