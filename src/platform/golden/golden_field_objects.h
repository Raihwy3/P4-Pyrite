/* Golden field objects: the per-object metadata the PS2 reads from RenderWare user data lives in Golden's field model as bones named
 * P3FieldPos_<RR>_<type>_<III>_<suffix>_Bone (docs/golden_mode/specs/re/field-object-metadata-golden-vs-ps2.md). Pure functions, no I/O. */
#ifndef P4_GOLDEN_FIELD_OBJECTS_H
#define P4_GOLDEN_FIELD_OBJECTS_H
#include <stddef.h>
#include <stdint.h>

typedef struct P4GoldenFieldObject {
    uint16_t resid;      /* placement identity (the handle scripts use); +200 for the types c, cr and sp */
    uint8_t type;        /* Golden record type: 0 model, 2 grmd fobj, 3 s, 4 c, 5 sp, 6 e, 7 w, 8 el, 9 b, 10..12 cr, 13 h, 14 t, 15 r */
    uint16_t id;         /* model asset number */
    uint32_t anim;       /* 1 = the name has the 'on' suffix (animated) */
    uint32_t flags;      /* Golden role flags: 1 door, 2 door_atari (hit), 0x200000 dobj, ... */
    uint8_t player;      /* pl<NN> suffix */
} P4GoldenFieldObject;

/* Decode one bone name (name[0..size) is the stored name; bytes past its NUL read as 0). Returns 1 when the loader fills a record for it, else 0. */
int p4_golden_p3_parse_name(const char *name, size_t size, P4GoldenFieldObject *out);
/* Bone local translation t and Euler e (radians) -> the PS2 RwFrame view: rw[0..2] right, rw[4..6] up, rw[8..10] at (rows = Rx(ex) Rz(ez) Ry(ey)), rw[12..14] = (tx, -ty, -tz);
 * the fourth word of every row is 0. */
void p4_golden_p3_pose(const float t[3], const float e[3], float rw[16]);
/* The PS2 entry the object becomes (FldResource +0x120 entry: type 0 model or 2 grmd fobj, flags bit 0 = static, bit 1 = collision). 0 when the PS2 loader makes no entry. */
int p4_golden_field_object_entry(const P4GoldenFieldObject *object, uint16_t *type, uint16_t *flags);
/* Object model archive of a field id: "field/pack/fMMM_mmm_rmd.arc" (dungeon floors 60..69 share f04N_000_rmd.arc; winter variants use their base field's archive). */
void p4_golden_rmd_arc(unsigned major, unsigned minor, unsigned *arc_major, unsigned *arc_minor);
#endif
