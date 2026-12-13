/* Guest-visible entry admission is scalar-only. Native policy records belong
 * in golden_debug.h, outside the guest rewriter's data-layout census. */
#ifndef P4PC_GOLDEN_DEBUG_ENTRY_H
#define P4PC_GOLDEN_DEBUG_ENTRY_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Executes before the original body, mod hook/bypass and native bridge aliases. */
void p4_golden_debug_require_entry(uint32_t pc, uint32_t table, uint32_t selector);
#ifdef __cplusplus
}
#endif
#endif
