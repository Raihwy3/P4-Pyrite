/* Golden field object metadata decoder (a C port of tests/golden_field_objects.py p3_parse_name / ps2_pose / ps2_entry / rmd_arc_for). */
#include "golden_field_objects.h"
#include <math.h>
#include <string.h>

/* x*10+y arithmetic over raw bytes without digit validation: the loader folds the ASCII bias into one constant. */
static int digit_sum(const uint8_t *b, int at, int n)
{
    int v = 0;
    for (int k = 0; k < n; ++k) v = v * 10 + b[at + k];
    int bias = 0;
    for (int k = 0; k < n; ++k) bias = bias * 10 + 48;
    return v - bias;
}
static uint32_t rbit(const uint8_t *b, int i) { return 1u << ((((int)b[i] - 0x30) + 1) & 0x1f); }
int p4_golden_p3_parse_name(const char *name, size_t size, P4GoldenFieldObject *out)
{
    uint8_t b[96];
    memset(b, 0, sizeof b);
    size_t n = 0;
    while (n < size && n < 48 && name[n]) { b[n] = (uint8_t)name[n]; ++n; }
    if (memcmp(b, "P3FieldPos", 10) || b[10] != '_' || b[13] != '_') return 0;
    memset(out, 0, sizeof *out);
    out->resid = (uint16_t)digit_sum(b, 11, 2);
    uint32_t fl = 0;
    char t = (char)b[14];
    switch (t) {
    case 'f': out->type = 0; break;
    case 'g': out->type = 2; break;
    case 's':
        if (b[15] == 'p') { out->type = 5; fl |= 0x400; out->id = (uint16_t)digit_sum(b, 16, 3); out->resid = (uint16_t)(out->resid + 200); }
        else { out->type = 3; fl |= 0x100; }
        break;
    case 'c':
        if (b[15] == 'r') {
            out->id = (uint16_t)digit_sum(b, 16, 3); out->resid = (uint16_t)(out->resid + 200);
            if (b[19] == '_') {
                if (b[20] == 's') {
                    if (b[21] == 't') { fl |= 0x8000; out->type = 10; if (b[22] == 'n' && b[23] == 'o') fl |= 0x20000; }
                } else if (b[20] == 'e') {
                    if (b[21] == 'd') { fl |= 0x10000; out->type = 0xB; }
                } else if (b[20] == 'n' && b[21] == 'o') { fl |= 0x20000; out->type = 0xC; }
            }
        } else { out->type = 4; fl |= 0x200; out->resid = (uint16_t)(out->resid + 200); }
        break;
    case 'e':
        if (b[15] == 'l') {
            if (b[16] == '1') { out->type = 8; fl |= 0x40; }
            else if (b[16] == '2') { out->type = 8; fl |= 0x2000; }
        } else { out->type = 6; fl |= 0x800; }
        break;
    case 'w': out->type = 7; fl |= 0x1000; break;
    case 'b': out->type = 9; fl |= 0x4000; break;
    case 'h': out->type = 0xD; fl |= 0x40000; break;
    case 't': out->type = 0xE; fl |= 0x80000; break;
    case 'r': out->type = 0xF; fl |= 0x100000; break;
    default: break;
    }
    if (!(fl & 0x19700)) {
        out->id = (uint16_t)digit_sum(b, 16, 3);
        out->anim = 0;
        if (b[19] == '_') {
            char c20 = (char)b[20];
            if (c20 == 'o') {
                if (b[21] == 'n') {
                    out->anim = 1;
                    if (b[22] == '_') {
                        char c23 = (char)b[23];
                        if (c23 == 'd') {
                            if (b[24] == 'o') {
                                if (b[25] == 'o') {
                                    if (b[26] == 'r') {
                                        fl |= 1;
                                        if (!memcmp(b + 27, "_atari", 6)) fl = (fl & ~1u) | 2u;
                                    }
                                } else if (b[25] == 'b' && b[26] == 'j') fl |= 0x200000;
                            }
                        } else if (c23 == 'r') fl |= rbit(b, 24);
                        else if (c23 == 'p' && b[24] == 'l') {
                            out->player = (uint8_t)(((b[25] - 0x30) * 10 - 0x30 + b[26]) & 0xff);
                            fl |= 0x80;
                            if (b[27] == '_' && b[28] == 'r') fl |= rbit(b, 29);
                        }
                    }
                }
            } else if (c20 == 'e') {
                if (b[21] == 'l') fl |= 0x40;
            } else if (c20 == 'd') {
                if (b[21] == 'o') {
                    if (b[22] == 'o') {
                        if (b[23] == 'r') {
                            fl |= 1;
                            if (!memcmp(b + 24, "_atari", 6)) fl = (fl & ~1u) | 2u;
                        }
                    } else if (b[22] == 'b' && b[23] == 'j') fl |= 0x200000;
                }
            } else if (c20 == 'p') {
                if (b[21] == 'l') {
                    out->player = (uint8_t)(((b[22] - 0x30) * 10 - 0x30 + b[23]) & 0xff);
                    fl |= 0x80;
                    if (b[24] == '_' && b[25] == 'r') fl |= rbit(b, 26);
                }
            } else if (c20 == 'r') fl |= rbit(b, 21);
        }
    }
    out->flags = fl;
    return 1;
}
static void mul(float r[9], const float a[9], const float b[9])
{
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) r[i * 3 + j] = a[i * 3] * b[j] + a[i * 3 + 1] * b[3 + j] + a[i * 3 + 2] * b[6 + j];
}
void p4_golden_p3_pose(const float t[3], const float e[3], float rw[16])
{
    float cx = cosf(e[0]), sx = sinf(e[0]), cy = cosf(e[1]), sy = sinf(e[1]), cz = cosf(e[2]), sz = sinf(e[2]);
    const float rx[9] = {1, 0, 0, 0, cx, -sx, 0, sx, cx};
    const float ry[9] = {cy, 0, sy, 0, 1, 0, -sy, 0, cy};
    const float rz[9] = {cz, -sz, 0, sz, cz, 0, 0, 0, 1};
    float a[9], m[9];
    mul(a, rx, rz);
    mul(m, a, ry);
    memset(rw, 0, 16 * sizeof *rw);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) rw[i * 4 + j] = m[i * 3 + j];
    rw[12] = t[0]; rw[13] = -t[1]; rw[14] = -t[2];
}
int p4_golden_field_object_entry(const P4GoldenFieldObject *o, uint16_t *type, uint16_t *flags)
{
    if ((o->type != 0 && o->type != 2) || o->id == 0 || o->resid == 0) return 0;
    uint16_t f = 0;
    if (o->flags & (2u | 0x200000u)) f |= 2;       /* Collis: a hit door (door_atari) or a dobj */
    if (o->type == 0 && o->anim != 1) f |= 1;      /* static (layer weight 0) unless Golden's 'on' (animated) */
    *type = o->type; *flags = f;
    return 1;
}
void p4_golden_rmd_arc(unsigned major, unsigned minor, unsigned *arc_major, unsigned *arc_minor)
{
    static const struct { unsigned a, b, c, d; } winter[] = {
        {1, 2, 1, 1}, {6, 0x12, 6, 0xF}, {6, 0x13, 6, 0xE}, {6, 0x14, 6, 9}, {7, 4, 7, 1}, {8, 0xC, 8, 1}, {8, 0xD, 8, 2}, {8, 0xE, 8, 9},
        {9, 5, 9, 1}, {10, 5, 10, 1}, {10, 6, 10, 2}, {13, 9, 13, 8}, {17, 5, 17, 1}, {17, 6, 17, 3}};
    if (major >= 60 && major < 70) { *arc_major = major - 20; *arc_minor = 0; return; }
    if (major >= 40 && major < 50) { *arc_major = major; *arc_minor = 0; return; }
    for (size_t i = 0; i < sizeof winter / sizeof winter[0]; ++i)
        if (winter[i].a == major && winter[i].b == minor) { *arc_major = winter[i].c; *arc_minor = winter[i].d; return; }
    *arc_major = major; *arc_minor = minor;
}
