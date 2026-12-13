/* Shared bounded traversal after a CPK root member has been read. */
#ifndef P4PC_GOLDEN_ARCHIVE_SOURCE_H
#define P4PC_GOLDEN_ARCHIVE_SOURCE_H
#include <stddef.h>
#include <stdint.h>
/* storage owns the root allocation; bytes may name a child inside it.
 * Success preserves ownership, absent=1 and malformed=-1 clear/free outputs.
 * Every parent remains qualified; no basename or language fallback occurs. */
int p4_golden_unpack_members(const char *parent, const char *const *members, size_t count,
    uint8_t **storage, const uint8_t **bytes, size_t *size, char *reason, size_t capacity);
#endif
