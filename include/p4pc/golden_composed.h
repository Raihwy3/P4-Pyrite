/* Golden-only, source-composed guest image. No ELF/disc reader is reachable in a release build; a debug build may
 * add the labelled diagnostic PS2 fill (golden_diag_ps2.h) for objects no Golden source supplies. */
#ifndef P4PC_GOLDEN_COMPOSED_H
#define P4PC_GOLDEN_COMPOSED_H
#include <stddef.h>
#include <stdint.h>

typedef enum P4GoldenComposedKind {
    P4_COMPOSED_ZERO, P4_COMPOSED_BYTES, P4_COMPOSED_MISSING
} P4GoldenComposedKind;
typedef struct P4GoldenComposedObject {
    const char *name;
    uint32_t address, size;
    P4GoldenComposedKind kind;
    const unsigned char *bytes;
    unsigned code_referenced;
    const char *status;
} P4GoldenComposedObject;

/* Trusted whole-extent supplier, stable for validation and construction.
 * Zero means covered: *bytes is either verified immutable source data or NULL
 * for a real M6/M6b staging reservation checked again after sealed binding.
 * The callback never writes guest memory or returns unverified package bytes. */
typedef int (*P4GoldenComposedSupplier)(const P4GoldenComposedObject *object,
    void *context, const unsigned char **bytes);

/* Validation is read-only. Every missing code-referenced object is named on
 * diagnostics; no caller can turn an unknown supplier into zero-filled data.
 * Objects must be sorted, nonoverlapping and wholly inside the guest arena. */
int p4_golden_composed_validate(const P4GoldenComposedObject *objects, size_t count,
    uint32_t base_address, size_t arena_size, P4GoldenComposedSupplier supplier, void *context,
    char *reason, size_t capacity);
/* All-or-nothing with respect to validation. The caller owns the exclusive
 * arena and supplies its actual size. No allocation, host pointer guest words,
 * file I/O, or guest code execution occurs. */
int p4_golden_composed_build(const P4GoldenComposedObject *objects, size_t count,
    void *arena, uint32_t base_address, size_t arena_size, P4GoldenComposedSupplier supplier, void *context,
    char *reason, size_t capacity);
const P4GoldenComposedObject *p4_golden_composed_manifest(size_t *count);
int p4_golden_composed_image(void *arena, uint32_t base_address, size_t size, char *reason, size_t capacity);
/* 1 only in a DEBUG build whose guest image was filled from the developer's own PS2 executable
 * (golden_diag_ps2.h, owner decision D-C); always 0 in release builds. Such a session is a labelled
 * diagnostic: never reference-eligible, never Golden evidence. */
int p4_golden_diag_ps2_active(void);
/* Mandatory after M6/M6b seal+bind and before any guest entry. */
int p4_golden_composed_finish(char *reason, size_t capacity);
#endif
