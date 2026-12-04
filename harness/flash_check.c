/* --flashes: the luminance shown, counted (flash_check.h). */
#include "flash_check.h"

void oracles_flash_check_frame(OraclesFlashCheck *check, uint32_t frame, const uint32_t *pixels, uint32_t width, uint32_t height, size_t pitch_bytes)
{
    if (!pixels || !width || !height) return;
    float luminance = oracles_flashes_luminance(pixels, width, height, pitch_bytes);
    if (check->soft) {
        /* What the screen shows: the pixels read blended as the presenter blends the picture. */
        OraclesFlashesPlace whole;
        oracles_flashes_place_whole(&whole, width, height);
        if (oracles_flashes_step(&check->flashes, pixels, pitch_bytes, &whole) < 1.0f) check->blended++;
        if (check->flashes.held) check->held++;
        luminance = oracles_flashes_shown(&check->flashes);
    }
    oracles_flash_count_step(&check->count, frame, luminance);
}

void oracles_flash_check_end(OraclesFlashCheck *check)
{
    oracles_flash_count_end(&check->count);
    oracles_flashes_release(&check->flashes);
}

void oracles_flash_check_summary(const OraclesFlashCheck *check, FILE *out)
{
    const OraclesFlashCount *c = &check->count;
    fprintf(out, "flash.pictures=%u\nflash.steps=%u\nflash.big_steps=%u\nflash.transitions=%u\nflash.most_per_second=%u\nflash.bad_seconds=%u\nflash.blended=%u\nflash.held=%u\n",
            c->pictures, c->steps, c->big_steps, c->transitions, c->most_per_window, c->bad_seconds, check->blended, check->held);
}

void oracles_flash_check_report(const OraclesFlashCheck *check, FILE *out)
{
    const OraclesFlashCount *c = &check->count;
    fprintf(out, "flashes %s: %u pictures, %u steps of 0.1 or more (%u of 0.3), %u transitions, at most %u in a second, %u seconds of more than three flashes; %u pictures blended, %u held\n",
            check->soft ? "soft" : "original", c->pictures, c->steps, c->big_steps, c->transitions, c->most_per_window, c->bad_seconds, check->blended, check->held);
}
