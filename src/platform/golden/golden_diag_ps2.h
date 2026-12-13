#ifndef P4_GOLDEN_DIAG_PS2_H
#define P4_GOLDEN_DIAG_PS2_H
/* DEBUG-ONLY diagnostic PS2 fill (owner decision D-C, 2026-11-27).
 *
 * Golden mode has no disc: every guest-image object that no Golden source supplies yet keeps a refusal, and
 * the boot stops at the first one. To let developers witness Golden gameplay before that list is empty, a DEBUG
 * build may fill the still-unsupplied objects from the developer's own PS2 executable (the SLUS_217.82 file,
 * named explicitly by P4PC_GOLDEN_DIAG_PS2_ELF). This is a labelled diagnostic, never Golden evidence:
 *   - it exists only in builds without NDEBUG (the call sites in golden_composed_manifest.c are compiled out of
 *     release builds, and so is the environment variable's name);
 *   - it needs the explicit variable; nothing probes a disc, an ISO, P4PC_ISO or any default path;
 *   - it never touches objects a real source or the M6/M6b binder supplies, and never a forbidden debug row;
 *   - it prints a loud banner and the counts, and run_mode is reported as not reference eligible.
 * This file is only the ELF reader: a flat, bounds-checked view of the executable's loadable segments. It
 * performs no policy decision and is unit tested with synthetic ELF images. */
#include <stddef.h>
#include <stdint.h>

#define P4_GOLDEN_DIAG_PS2_MAX_SEGMENTS 16u
#define P4_GOLDEN_DIAG_PS2_MAX_SPAN (64u << 20)

typedef struct P4GoldenDiagPs2Segment { uint32_t address, size; } P4GoldenDiagPs2Segment;
typedef struct P4GoldenDiagPs2 {
    unsigned char *flat;     /* base .. base + span, zero where no segment covers it */
    uint32_t base, span;
    P4GoldenDiagPs2Segment segments[P4_GOLDEN_DIAG_PS2_MAX_SEGMENTS];
    unsigned segment_count;
} P4GoldenDiagPs2;

/* Parses a little-endian ELF32 MIPS executable held in memory. Returns 0 and fills *out (owning flat) or -1 with
 * a reason. Rejects bad magic/class/machine, truncated headers or segments, a loadable span above the maximum
 * and more than P4_GOLDEN_DIAG_PS2_MAX_SEGMENTS loadable segments. */
int p4_golden_diag_ps2_parse(P4GoldenDiagPs2 *out, const unsigned char *elf, size_t elf_size, char *reason, size_t capacity);
/* Reads the whole file (at most 64 MiB) and parses it. */
int p4_golden_diag_ps2_load(P4GoldenDiagPs2 *out, const char *path, char *reason, size_t capacity);
/* The bytes of [address, address + size) when that range lies wholly inside one loadable segment (file-backed or
 * zero-initialized part), else NULL. The pointer stays valid until free. */
const unsigned char *p4_golden_diag_ps2_bytes(const P4GoldenDiagPs2 *image, uint32_t address, uint32_t size);
void p4_golden_diag_ps2_free(P4GoldenDiagPs2 *image);
#endif
