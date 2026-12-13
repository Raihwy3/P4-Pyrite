#ifndef P4PC_GOLDEN_MESSAGE_RUNTIME_H
#define P4PC_GOLDEN_MESSAGE_RUNTIME_H
#include "p4pc/golden_message.h"

typedef struct P4GoldenControlRule {
    uint16_t code;
    const char *open; /* Committed evidence gaps; NULL only after implementation. */
} P4GoldenControlRule;
typedef struct P4GoldenMessageRefusal {
    char id[48];
    const char *open;
    uint32_t message_id;
    uint16_t page;
    size_t byte_offset;
    uint32_t null_slot_diagnostics; /* Counted, bounded safe dispositions during this preflight. */
    P4GoldenToken token; /* Borrowed raw operands, never consumed as following text. */
} P4GoldenMessageRefusal;
size_t p4_golden_control_rule_count(void);
const P4GoldenControlRule *p4_golden_control_rule_at(size_t index);
/* Native biased-pair decoding, not a raw little-endian u16. No read beyond argc. */
const char *p4_golden_control_operand(const P4GoldenToken *token, unsigned index, uint16_t *out);
/* Preflight the entire selected message before any rendering/substitution/effect.
 * NULL means no unresolved control; otherwise a named refusal or framing error.
 * This grants no permission to run the PS2 interpreter or invent UI bindings. */
const char *p4_golden_message_runtime_preflight(const P4GoldenMessage *message,
    uint32_t message_id, P4GoldenMessageRefusal *refusal);
#endif
