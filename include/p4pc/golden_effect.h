/* Clean-room effect framing from committed m8f-*.md. No renderer registration. */
#ifndef P4PC_GOLDEN_EFFECT_H
#define P4PC_GOLDEN_EFFECT_H
#include <stddef.h>
#include <stdint.h>

#define P4_GOLDEN_EFFECT_NONE UINT32_MAX
#define P4_GOLDEN_EFFECT_BUDGET (256u << 20)
enum P4GoldenEffectFormat {
    P4_GE_BED, P4_GE_EPL, P4_GE_EP, P4_GE_AMD, P4_GE_TRCK,
    P4_GE_P2A, P4_GE_TLP, P4_GE_HFLC, P4_GE_PB
};
enum P4GoldenEffectKind {
    P4_GE_BANK = 16, P4_GE_SLOT, P4_GE_PART, P4_GE_DESCRIPTOR,
    P4_GE_PRIMARY, P4_GE_ADJUNCT, P4_GE_STREAM, P4_GE_FRAME,
    P4_GE_TEXTURE, P4_GE_TRACK_RECORD, P4_GE_MEMBER, P4_GE_NAME,
    P4_GE_MODEL, P4_GE_EDGE, P4_GE_BUCKET, P4_GE_HASH_RECORD
};
/* All offsets address owned immutable bytes. References address earlier wire slots/parts,
 * never host pointers. Each node preserves its complete wire span, including padding.
 * data/length identify the counted directory/child; suffix follows that region.
 * In offset-based EPLs it can precede separately addressed descriptors/resources. */
/* type/flags/reference are kind-specific wire selectors, not render support flags. */
typedef struct P4GoldenEffectNode {
    uint32_t kind, parent, first, next;
    uint32_t offset, size, data, length, suffix;
    uint32_t type, flags, reference;
} P4GoldenEffectNode;
typedef struct P4GoldenEffect {
    uint8_t *bytes;
    size_t size;
    P4GoldenEffectNode *nodes;
    uint32_t count;
} P4GoldenEffect;
typedef struct P4GoldenEffectCounts {
    uint32_t beds, epls, parts, descriptors, clones, shared_adjuncts;
    uint32_t p2as, tlps, tracks, amd_members[6]; /* tags 2E0..2E5 */
} P4GoldenEffectCounts;
typedef struct P4GoldenEffectRange { uint32_t offset, size; } P4GoldenEffectRange;
typedef struct P4GoldenEffectBank {
    uint32_t timing0, duration, timing1;
    uint16_t count;
    uint8_t scale_selector;
} P4GoldenEffectBank;
typedef struct P4GoldenEffectSlot {
    uint32_t resource, start;
    uint16_t bone_or_radius, displacement;
    uint8_t kind, attachment, height, position, auxiliary;
} P4GoldenEffectSlot;
typedef struct P4GoldenEffectDescriptor {
    uint32_t version;
    uint16_t kind, subtype, adjunct_kind;
    P4GoldenEffectRange primary, adjunct;
} P4GoldenEffectDescriptor;
typedef struct P4GoldenEffectAttached {
    uint32_t tag, flags, reserved, count;
    int32_t motion_group;
    uint16_t first_helper, last_helper;
    P4GoldenEffectRange child, suffix;
} P4GoldenEffectAttached;
typedef struct P4GoldenEffectTrackRecord {
    uint32_t geometry, subdivisions, textured, colors[4], legacy[5];
    int32_t start, length, hold, fade;
    int16_t helpers[2]; /* Effective source helpers, with signed16 query semantics. */
} P4GoldenEffectTrackRecord;
/* These are value projections, not overlays on wire bytes or live-instance ABIs. */
int p4_golden_effect_bank(const P4GoldenEffect *, uint32_t, P4GoldenEffectBank *);
int p4_golden_effect_slot(const P4GoldenEffect *, uint32_t, P4GoldenEffectSlot *);
int p4_golden_effect_descriptor(const P4GoldenEffect *, uint32_t, P4GoldenEffectDescriptor *);
int p4_golden_effect_attached(const P4GoldenEffect *, uint32_t, P4GoldenEffectAttached *);
int p4_golden_effect_track_record(const P4GoldenEffect *, uint32_t, P4GoldenEffectTrackRecord *);
/* Explicit input grammar: an untagged EPL must never be guessed from extension.
 * Failure leaves zero-initialized output unchanged. Diagnostics include logical path
 * and absolute byte offset. Decode success NEVER means render readiness. */
int p4_golden_effect_parse(const uint8_t *bytes, size_t size,
                          enum P4GoldenEffectFormat format, const char *path,
                          P4GoldenEffect *out, char *error, size_t capacity);
void p4_golden_effect_free(P4GoldenEffect *effect);
void p4_golden_effect_counts(const P4GoldenEffect *effect, P4GoldenEffectCounts *out);
/* Pure field projections; callers retain the graph until all borrowed views retire. */
int p4_golden_effect_track_helpers(const P4GoldenEffect *effect, uint32_t record,
                                   int16_t helpers[2]);
int p4_golden_effect_edge(const P4GoldenEffect *effect, uint32_t node,
                          uint16_t raw[6], float color[3], float controls[3]);
/* Native raw-digest strcmp lookup (digest already computed over exact raw bytes).
 * Returns first matching name node, NONE on absence; no generic image precedence. */
uint32_t p4_golden_effect_hflc_lookup(const P4GoldenEffect *effect,
                                    const uint8_t digest[16]);
/* M8f-1 has no render-ready owner; these exact OPENs block the pinned cards. */
const char *p4_golden_effect_witness_refusal(unsigned witness, unsigned open);
#endif
