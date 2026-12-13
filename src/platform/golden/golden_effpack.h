#ifndef P4_GOLDEN_EFFPACK_H
#define P4_GOLDEN_EFFPACK_H
/* Golden's effect pack (init_free.bin::system/effect/effpack.bin, PAK v2: u32 count, then count x {char name[32], u32 size,
 * payload}, members GENERAL_00.tmx..) as the PS2 effect init (TnInitModule) reads it: the PS2 archive container
 * (H_Cdvd_ParseArchive, kind 1) of 0x100-byte entry headers {name[0xFC], u32 size}, payloads padded to 0x40, ended by an
 * entry whose name starts with NUL, members named be_0001.tmx .. be_NNNN.tmx. Golden's members are the same TMX0 textures. */
#include <stddef.h>
#include <stdint.h>

/* Builds the PS2 pack from Golden's PAK v2 bytes. Member i must be named GENERAL_%02d.tmx (i, case-insensitive) and the pack
 * must be consumed exactly; any other shape is refused (-1) so a changed Golden layout stops by name instead of mis-mapping.
 * On success *out is malloc'd (free it) and *out_size its size. */
int p4_golden_effpack_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
#endif
