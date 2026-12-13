#ifndef P4_GOLDEN_CMM_PACK_H
#define P4_GOLDEN_CMM_PACK_H
/* Golden's event/cmm.bin (PAK v2, 36 members: the community data) as the PS2 loader reads EVENT/CMM.BIN: a PS2 archive (0x100-byte entry
 * headers, payloads padded to 0x40, zero terminator) of the first 28 members, in order and addressed by position, with four tables
 * whose row size changed adapted (docs/golden_mode/specs/re/cmm-bin-golden-vs-ps2.md): cmmPC_PARAM_Help 14->13 byte slots,
 * cmmBookTable drop the 12-byte tail, cmmFishTrade first six weights per weather row, cmmFishingTable six zero rows (no mapping).
 * Any other shape (names, order, row sizes, bad DAT headers, out-of-range indices) is refused by name. */
#include <stddef.h>
#include <stdint.h>
int p4_golden_cmm_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
#endif
