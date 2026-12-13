#ifndef P4_GOLDEN_CPK_VFS_H
#define P4_GOLDEN_CPK_VFS_H
#include <stddef.h>
#include <stdint.h>
/* Active source is Golden-only. Dormant registration is for PS2 witnesses. */
int p4_golden_cpk_vfs_start(void);
int p4_golden_cpk_vfs_register(const char *directory, int hybrid);
int p4_golden_cpk_vfs_register_dormant(const char *directory);
int p4_golden_cpk_vfs_dormant_requested(void);
int p4_golden_cpk_vfs_start_dormant(void);
/* Offline export of compatible voice partitions. Missing Golden banks leave the
 * corresponding retail files available. The writer borrows the bytes per call. */
typedef int (*P4GoldenVoiceWriter)(void *user, const char *path, const void *bytes, size_t size);
int p4_golden_cpk_export_voice(const char *directory, int japanese, P4GoldenVoiceWriter write_bank, void *user);
/* Load-time BF gate (owner ruling G-D1): answers whether the PS2 command tables implement a command.
 * Without a provider every BF script is refused (fail closed). */
typedef int (*P4GoldenVfsBfPresent)(void *context, const char *key, unsigned group, unsigned index);
void p4_golden_cpk_vfs_set_bf_presence(P4GoldenVfsBfPresent present, void *context);
/* The live provider (golden_vm_native.c): PS2 command tables from guest memory, plus the twelve Golden-only
 * AI commands for battle scripts only. */
int p4_golden_vm_native_bf_present(void *context, const char *key, unsigned group, unsigned index);
/* BGM: the VFS builds BGM/NN.ADX from Golden's music cue sheet through this builder (golden_bgm.c's p4_golden_bgm_track_to_adx, registered by the loader):
 * returns 0 and a malloc'd ADX, 1 when the track claims no cue (silent), -1 with a reason. Without a builder every BGM track is the labelled silent stand-in. */
struct P4GoldenBgmSource;
typedef int (*P4GoldenVfsBgmBuilder)(const struct P4GoldenBgmSource *source, unsigned track, unsigned char **out, size_t *out_size, char *reason, size_t capacity);
void p4_golden_cpk_vfs_set_bgm_builder(P4GoldenVfsBgmBuilder builder);
/* Diagnostic: bytes of the retail heap below its break and its capacity (the portrait lines of the log carry them). */
void p4_golden_cpk_vfs_set_heap_probe(uint32_t (*probe)(uint32_t *capacity));
#endif
