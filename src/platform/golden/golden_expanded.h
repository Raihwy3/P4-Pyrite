#ifndef P4_GOLDEN_EXPANDED_H
#define P4_GOLDEN_EXPANDED_H
#include "golden_mode_projection.h"
#include "p4pc/golden_extra_source.h"

/* Producers of the Golden-only declaration rows behind the three boot capabilities "expanded enemy model sources"
 * (R5), "expanded item models" (R7b) and "expanded entity names and descriptions" (R8). Pure CPU work over the
 * converted banks; nothing touches guest memory and nothing is invented: an input that does not have the
 * measured shape is refused by name.
 *
 * R5: one u32 per enemy row. A retail row names itself; every Golden-only enemy is P4_ENEMY_MODEL_SOURCE_NATIVE,
 * i.e. its own Golden model (model/pack/em%03X, selected by the enemy ID). A missing file is refused by the
 * native model route when that enemy is spawned, never replaced by a retail model.
 * R7b: Golden-only weapons would need a weapon model mapping. The measured build (10836033) has none (the 1,024
 * Golden-only item rows are kinds 6..9), so the check refuses any expanded kind-0 row instead of guessing a model.
 * R8: decl/text rows for every Golden-only skill, enemy and item (the registries require both roles for a row): the
 * NAME bytes come from the converted fixed-width banks, the DESCRIPTION registry row is the empty string.
 * Golden help text is not carried by the PS2 text registry (M9 owns that routing); an empty description draws
 * nothing, and that boundary is documented in golden-deviations. */
int p4_golden_expanded_enemy_sources(const P4GoldenDomainMap *map, const P4GoldenExtraTable *model,
                                     uint8_t **sources, size_t *sources_size, char *reason, size_t capacity);
int p4_golden_expanded_item_models(const P4GoldenDomainMap *map, const uint8_t *item_metadata, size_t size,
                                   char *reason, size_t capacity);
int p4_golden_expanded_text(const P4GoldenDomainMap *map, const P4GoldenModeProjection *projection,
                            uint8_t **text, size_t *text_size, char *reason, size_t capacity);
#endif
