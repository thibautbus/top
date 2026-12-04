/* --flashes original|soft: the luminance of the picture the launcher would show at each frame (the Enhanced view's
 * surface, else the core's image), as it is, or as the screen shows it through the soft flashes, its pixels blended
 * as the presenter blends them (flashes.h's shadow), counted as the measure of the flashes counts them
 * (OraclesFlashCount): the steps, the transitions, and the seconds of more than three flashes. */
#ifndef ORACLES_HARNESS_FLASH_CHECK_H
#define ORACLES_HARNESS_FLASH_CHECK_H

#include "flashes.h"

#include <stdio.h>

typedef struct OraclesFlashCheck {
    int soft;
    OraclesFlashes flashes;
    OraclesFlashCount count;
    unsigned blended, held;   /* pictures the soft flashes blended over the one shown, and of them held by the budget */
} OraclesFlashCheck;

void oracles_flash_check_frame(OraclesFlashCheck *check, uint32_t frame, const uint32_t *pixels, uint32_t width, uint32_t height, size_t pitch_bytes);
/* The replay ended: the swing still open counted. */
void oracles_flash_check_end(OraclesFlashCheck *check);
/* Its figures, to `out` as the summary's keys (flash.*), or said to the standard error. */
void oracles_flash_check_summary(const OraclesFlashCheck *check, FILE *out);
void oracles_flash_check_report(const OraclesFlashCheck *check, FILE *out);

#endif
