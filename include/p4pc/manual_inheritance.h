#ifndef P4PC_MANUAL_INHERITANCE_H
#define P4PC_MANUAL_INHERITANCE_H

#include <stdint.h>

enum { P4_MANUAL_INHERITANCE_CAPACITY = 48 };

typedef struct P4ManualInheritance {
    uint16_t skills[P4_MANUAL_INHERITANCE_CAPACITY];
    unsigned count;
    unsigned slots;
} P4ManualInheritance;

/* Collect candidates from up to six 0x30-byte source records. The preview
 * mask marks the randomly inherited slots that the player may replace. */
int p4_manual_inheritance_prepare(P4ManualInheritance *out, uint16_t *preview,
                                  const uint16_t *sources, unsigned source_count,
                                  uint8_t mask);

/* Apply a complete selection in slot order. Invalid selections leave the
 * preview untouched. Rebuild the choices from the current fusion on confirm. */
int p4_manual_inheritance_apply(uint16_t *preview, const uint16_t *sources,
                                unsigned source_count, uint8_t mask,
                                const uint16_t *choices, unsigned count);

#endif
