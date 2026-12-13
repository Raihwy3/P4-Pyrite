#ifndef P4_GOLDEN_PS2_PACKS_H
#define P4_GOLDEN_PS2_PACKS_H
/* Converters from Golden's boot-time packs to the files the PS2 loader reads (docs/golden_mode/specs/re/event-icon-bin-golden-vs-ps2.md,
 * font0-fnt-golden-vs-ps2.md, init-bin-members-golden-vs-ps2.md, btlpanel-bin-golden-vs-ps2.md). Every result is malloc'd (free it) and
 * must stay alive for the whole run (the PS2 code reads the archives in place). A shape the specs do not cover is refused (-1) with a
 * reason, never guessed. The PS2 archive container is H_Cdvd_ParseArchive kind 1: 0x100-byte entry headers {name[0xFC], u32 size},
 * payloads padded to 0x40, an all-zero 0x100 header at the end. */
#include <stddef.h>
#include <stdint.h>

/* event/icon.bin (PAK v2, _ICON1.EPL.._ICON26.EPL) -> EVENT/ICON.BIN. Members the PS2 effect builder cannot build (Golden-format models,
 * kinds above 32, versions above 210, nested EP adjuncts) are replaced by the empty effect (the member's 0x90-byte root with no parts). */
int p4_golden_icon_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, unsigned *replaced, char *reason, size_t capacity);
/* system/font/font0.fnt (64 x 64 cells) -> FONT/FONT0.FNT: the first 504 glyphs downscaled to 32 x 32, PS2 layout, flat 8-bit code tree. */
int p4_golden_fnt_to_ps2(const uint8_t *fnt, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* True once p4_golden_fnt_to_ps2 has produced the adapter font (the guard of the raw-text font builder reads it; also declared in p4pc/golden_message_native.h). */
int p4_golden_font_adapter_bound(void);
/* init/datMsg.pak (PAK v2, 13 members) -> HELP/DATMSG.PAK with the nine PS2 help banks (the Golden-only ones are dropped). */
int p4_golden_datmsg_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* battle/panel/btlpanel.bin (opening = 0) or btlpnlop.bin (opening = 1), PAK v2 of ten members -> the 12 PS2 members as blank SPR shells
 * with the PS2 table shapes (the PS2 panel loader looks them up by name; Golden's merged sprites cannot be mapped yet). */
int p4_golden_btlpanel_to_ps2(const uint8_t *pak2, size_t size, int opening, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* Second wave of the boot chain (specs ps-model-bin, itemtbl-bin, community-bin, fishing-bin, camp-bins, spu-se-banks). */
/* facility/cmbroot.arc::ps_model.bin -> FACILITY/PS_MODEL.BIN: shape checks, then the first 16,576 bytes (the PS2 loader never reads Golden's 96-byte tail). */
int p4_golden_ps_model_to_ps2(const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* init/itemtbl.bin (2,560 rows + names) -> INIT/ITEMTBL.BIN: header {1536,1,256,1} + the first 1,536 rows (the PS2 copies the file unclamped over its table). */
int p4_golden_itemtbl_to_ps2(const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* event_data/community.bin (kind-1 archive, 15 members) -> EVENT_DATA/COMMUNITY.BIN with the ten PS2 members (blank rank-up sprite shell, Golden-only members dropped). */
int p4_golden_community_to_ps2(const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* event/fishing.bin (PAK v2, 15 members) -> EVENT/FISHING.BIN: stage-A stand-in (five empty effects + a blank 6/20 sprite shell). */
int p4_golden_fishing_to_ps2(const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* Files Golden has no counterpart for, generated as labelled stage-A stand-ins: CAMP/ICON.BIN, INIT/CAMP.BIN, TITLE/LOGO.BIN, SPU/COMSE.{HD,BD,SQ}, SPU/BSE.{HD,BD,SQ}
 * (key without the volume label, case-insensitive). Returns 0 and a malloc'd file, 1 when `key` is not a generated file, -1 on failure. */
/* BUSTUP/<name>.BIN shell (two transparent 8-bit textures of the PS2 shape); 0 on success, *out is malloc'd. */
int p4_golden_bustup_shell(const char *file_name, uint8_t **out, size_t *out_size);
int p4_golden_generated_boot_file(const char *key, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* battle/btleff.bin (PAK v2, 49 members) -> BATTLE/EFFECT/BTLEFF.BIN: the 48 PS2 effect banks in order with the slots the PS2 effect builder cannot take pruned
 * (btleff-bin-golden-vs-ps2.md); `dropped` (optional) receives the number of pruned slots. */
int p4_golden_btleff_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, unsigned *dropped, char *reason, size_t capacity);
/* Third wave (specs title-bin, fld-data-task, minimap-spr, boot-chain-survey-b10). */
/* title/title.bin (kind-1, 14 members) -> TITLE/TITLE.BIN: the 18 PS2 names, blank SPR shells, a silent BGM, fifteen AMD model members (inert: all Golden's
 * field/base.AMD `base_amd`; otherwise tc01..tc08.RMD carry the eight Golden title AMDs). */
int p4_golden_title_to_ps2(const uint8_t *in, size_t size, const uint8_t *base_amd, size_t base_size, int inert, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* field/fld_smap.bin (PAK v2, 30 TMX0 members) -> FIELD/FLD_SMAP.BIN: the same members in the PS2 kind-1 container. */
int p4_golden_fld_smap_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* model/pack/<name>.pac (PAK v2 {se, AMD}) -> the PS2 kind-1 archive {AMD, empty sound bank} that mdlCreateModelObjectFromResource reads (golden_ps2_packs.c). */
int p4_golden_pac_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* field/fld_effect.bin (three members) -> FIELD/FLD_EFFECT.BIN: the first two (byte-identical to the PS2 file). */
int p4_golden_fld_effect_to_ps2(const uint8_t *in, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* field/lmap_spr/l_map_NN.arc (PAK v2) -> FIELD/FLD_LMAP(NN+1).BIN: five area sprites with the textures decimated 2 x 2 (the PS2 member sizes). */
int p4_golden_lmap_area_to_ps2(const uint8_t *pak2, size_t size, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* SMAP/I_MINI_MAP01.SPR: the labelled stage-A shell with the PS2 table shape (3 transparent PS2 textures, the 14 PS2 sprite entries). */
int p4_golden_minimap_shell(uint8_t **out, size_t *out_size);
/* Fourth wave (BGM): interleaved s16 PCM (1..2 channels) -> a PS2 CRI ADX file (version 4, 4-bit, 18-byte frames, cutoff 500 Hz, closed-loop quantisation).
 * loop != 0 adds a loop block over [loop_start, loop_end) samples, rounded out to whole 32-sample frames. Returns 0 and a malloc'd file, -1 with a reason. */
int p4_golden_pcm_to_adx(const int16_t *pcm, uint32_t frames, uint32_t rate, unsigned channels, int loop, uint32_t loop_start, uint32_t loop_end,
                         uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* Incremental form of the same encoder (the BGM route decodes a wave in chunks): begin declares the length and the loop; push takes any number of interleaved frames;
 * end pads a short input with silence, returns the file and frees the encoder; abort frees it without a file. */
typedef struct P4GoldenAdxEnc P4GoldenAdxEnc;
P4GoldenAdxEnc *p4_golden_adx_enc_begin(uint32_t frames, uint32_t rate, unsigned channels, int loop, uint32_t loop_start, uint32_t loop_end, char *reason, size_t capacity);
int p4_golden_adx_enc_push(P4GoldenAdxEnc *e, const int16_t *pcm, uint32_t frames);
int p4_golden_adx_enc_end(P4GoldenAdxEnc *e, uint8_t **out, size_t *out_size);
void p4_golden_adx_enc_abort(P4GoldenAdxEnc *e);
/* Fifth wave: the field route (specs field-env-cmr-p01-pm-golden-vs-ps2). */
/* Golden ENV -> the 1,024-byte PS2 ENV (version 0x10008; the PS2 fog block stays zero, no retail ENV uses it). */
int p4_golden_env_to_ps2(const uint8_t *in, size_t size, uint8_t out[1024], char *reason, size_t capacity);
/* Golden CMR (0x250 bytes or more) -> 1,024 bytes (bytes 0..0x24F, rest zero). */
int p4_golden_cmr_to_ps2(const uint8_t *in, size_t size, uint8_t out[1024], char *reason, size_t capacity);
/* fdNNN_MMM.arc (PAK v2) -> FNNN_MMM.P00 (kind-1): ENV and CMR converted, every other member as it is under its own name,
 * a missing +900 ENV state aliased to the same base state of a lower hundreds digit. `converted` (optional) = number of ENV members converted. */
int p4_golden_field_pack_to_ps2(const uint8_t *pak2, size_t size, unsigned major, unsigned minor, uint8_t **out, size_t *out_size, unsigned *converted,
                                char *reason, size_t capacity);
/* FNNN_MMM.P01 stand-in A: a kind-1 archive with one member 'fNNN_MMM.rws' = an empty RenderWare extension chunk (no scenery). */
int p4_golden_p01_stand_in(unsigned major, unsigned minor, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* The same with the field's camera spline as chunk 0x0C (count keys in PS2 space, 0 = none); count <= 32. */
int p4_golden_p01_stand_in_camera(unsigned major, unsigned minor, const float (*points)[3], unsigned count, uint8_t **out, size_t *out_size, char *reason, size_t capacity);
/* Golden's fNNN_MMM_spline.AMD -> its keys in PS2 space (x, -y, -z); *count keys (1..max, max <= 32). */
int p4_golden_spline_from_amd(const uint8_t *amd, size_t size, float (*points)[3], unsigned max, unsigned *count, char *reason, size_t capacity);
/* The empty effect pack of the PS2 shape (0x90-byte root, part count 0), malloc'ed; NULL on allocation failure. */
uint8_t *p4_golden_empty_epl(size_t *size);
/* PM1/PM2/PM3 (kind 1..3) safe-as-is check; 0 = safe. */
/* A fully silent PS2 ADX (the 261,094-byte title stand-in), malloc'ed; NULL on allocation failure. */
uint8_t *p4_golden_silent_adx(size_t *size);
int p4_golden_pm_check(int kind, const uint8_t *data, size_t size, char *reason, size_t capacity);
/* Golden's environment state resolver (see golden_ps2_packs.c); also declared in p4pc/golden_model_game.h for the FldEnvResolveState hook. */
int32_t p4_golden_env_state(int32_t kind, int32_t state, int32_t cond, int32_t period, int flag_8a, int winter, int flag_f12, int32_t band_state);
#endif
