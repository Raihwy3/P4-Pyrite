#ifndef P4PC_GOLDEN_IMAGE_SPANS_BOOT_H
#define P4PC_GOLDEN_IMAGE_SPANS_BOOT_H
#include "p4pc/golden_image_spans.h"
int p4_golden_image_spans_boot(P4GoldenImageSpanCache *cache, const P4GoldenImageSpanPlan *plan,
    char *reason, size_t capacity);
#endif
