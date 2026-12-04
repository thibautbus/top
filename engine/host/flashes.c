/* Soft flashes: the slope and the budget of the luminance shown (flashes.h). */
#include "flashes.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define GAMMA 2.2f
#define BIG_STEP 0.3f
#define BAD_TRANSITIONS 7u   /* more than three flashes */

/* Each channel's share of the relative luminance, the channel made linear as sRGB says. */
static float weighted[3][256];
static int weighted_ready;

static void weigh(void)
{
    static const float weights[3] = { 0.2126f, 0.7152f, 0.0722f };
    for (int i = 0; i < 256; i++) {
        const double c = i / 255.0, linear = c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4);
        for (int k = 0; k < 3; k++) weighted[k][i] = (float)(weights[k] * linear);
    }
    weighted_ready = 1;
}

float oracles_flashes_luminance(const uint32_t *pixels, uint32_t width, uint32_t height, size_t pitch_bytes)
{
    if (!pixels || !width || !height) return 0.0f;
    if (!weighted_ready) weigh();
    double sum = 0.0;
    uint32_t n = 0;
    /* The middle of each block of 4 x 4 pixels. */
    for (uint32_t y = height > 2u ? 2u : 0u; y < height; y += 4u) {
        const uint32_t *line = (const uint32_t *)((const uint8_t *)pixels + (size_t)y * pitch_bytes);
        for (uint32_t x = width > 2u ? 2u : 0u; x < width; x += 4u) {
            const uint32_t p = line[x];
            sum += weighted[0][(p >> 16) & 0xffu] + weighted[1][(p >> 8) & 0xffu] + weighted[2][p & 0xffu];
            n++;
        }
    }
    return n ? (float)(sum / n) : 0.0f;
}

int oracles_flash_turns_step(OraclesFlashTurns *turns, uint32_t at, float luminance, uint32_t *ended)
{
    if (!turns->started) {
        turns->started = 1;
        turns->turn = turns->extreme = luminance;
        turns->extreme_at = at;
        turns->direction = 0;
        return 0;
    }
    if (turns->direction >= 0 && luminance > turns->extreme) {
        turns->extreme = luminance;
        turns->extreme_at = at;
        if (!turns->direction && luminance - turns->turn >= ORACLES_FLASHES_TURN) turns->direction = 1;
    }
    if (turns->direction <= 0 && luminance < turns->extreme) {
        turns->extreme = luminance;
        turns->extreme_at = at;
        if (!turns->direction && turns->turn - luminance >= ORACLES_FLASHES_TURN) turns->direction = -1;
    }
    if ((turns->direction == 1 && turns->extreme - luminance >= ORACLES_FLASHES_TURN)
        || (turns->direction == -1 && luminance - turns->extreme >= ORACLES_FLASHES_TURN)) {
        const int transition = oracles_flash_turns_end(turns, ended);
        turns->turn = turns->extreme;
        turns->extreme = luminance;
        turns->extreme_at = at;
        turns->direction = -turns->direction;
        return transition;
    }
    return 0;
}

int oracles_flash_turns_end(const OraclesFlashTurns *turns, uint32_t *ended)
{
    if (!turns->started) return 0;
    const float darker = turns->extreme < turns->turn ? turns->extreme : turns->turn;
    if (fabsf(turns->extreme - turns->turn) < ORACLES_FLASHES_SWING || darker >= ORACLES_FLASHES_DARKER) return 0;
    if (ended) *ended = turns->extreme_at;
    return 1;
}

void oracles_flashes_reset(OraclesFlashes *flashes)
{
    uint8_t *shadow = flashes->shadow, *fresh = flashes->fresh, *trial = flashes->trial;
    int32_t *map = flashes->map;
    const size_t capacity = flashes->capacity, map_capacity = flashes->map_capacity;
    memset(flashes, 0, sizeof *flashes);
    flashes->shadow = shadow; flashes->fresh = fresh; flashes->trial = trial; flashes->map = map;
    flashes->capacity = capacity; flashes->map_capacity = map_capacity;
}

void oracles_flashes_release(OraclesFlashes *flashes)
{
    free(flashes->shadow);
    free(flashes->fresh);
    free(flashes->trial);
    free(flashes->map);
    memset(flashes, 0, sizeof *flashes);
}

/* The window's samples: the middles of its blocks of `spacing` pixels, as many as about a pixel in 16 of a picture of
 * 480 x 360, a pixel in 16 of a smaller one. */
#define SAMPLES_MOST 16384u
static uint32_t spacing_of(uint32_t width, uint32_t height)
{
    uint32_t spacing = 4u;
    while ((uint64_t)width * height > (uint64_t)SAMPLES_MOST * spacing * spacing) spacing++;
    return spacing;
}
static uint32_t first_of(uint32_t side, uint32_t spacing) { return side > spacing / 2u ? spacing / 2u : 0u; }
static uint32_t samples_of(uint32_t side, uint32_t spacing) { return (side - first_of(side, spacing) + spacing - 1u) / spacing; }

void oracles_flashes_place_whole(OraclesFlashesPlace *place, uint32_t width, uint32_t height)
{
    *place = (OraclesFlashesPlace){ width, height, 0.0f, 0.0f, (float)width, (float)height, 0, 0, width, height };
}

static float luminance_of(const uint8_t *rgb, size_t count)
{
    double sum = 0.0;
    for (size_t i = 0; i < count; i++) sum += weighted[0][rgb[3 * i]] + weighted[1][rgb[3 * i + 1]] + weighted[2][rgb[3 * i + 2]];
    return count ? (float)(sum / (double)count) : 0.0f;
}

/* `from` blended toward `to` by k / 255, each channel rounded to 8 bits as a render target keeps it. */
static void blend(uint8_t *out, const uint8_t *from, const uint8_t *to, size_t bytes, unsigned k)
{
    for (size_t i = 0; i < bytes; i++) out[i] = (uint8_t)(((unsigned)from[i] * (255u - k) + (unsigned)to[i] * k + 127u) / 255u);
}

/* The luminance of `from` blended toward `to` by k / 255, as blend would write it. */
static float blended_luminance(const uint8_t *from, const uint8_t *to, size_t count, unsigned k)
{
    double sum = 0.0;
    for (size_t i = 0; i < 3 * count; i += 3) {
        const unsigned r = ((unsigned)from[i] * (255u - k) + (unsigned)to[i] * k + 127u) / 255u;
        const unsigned g = ((unsigned)from[i + 1] * (255u - k) + (unsigned)to[i + 1] * k + 127u) / 255u;
        const unsigned b = ((unsigned)from[i + 2] * (255u - k) + (unsigned)to[i + 2] * k + 127u) / 255u;
        sum += weighted[0][r] + weighted[1][g] + weighted[2][b];
    }
    return count ? (float)(sum / (double)count) : 0.0f;
}

static float gamma_of(float linear) { return powf(linear > 0.0f ? linear : 0.0f, 1.0f / GAMMA); }

/* Whether showing `luminance` keeps the budget: a swing that becomes a transition there (one turning into a transition,
 * or a turning point confirmed and the swing from it one at once) only with fewer than ORACLES_FLASHES_BUDGET
 * transitions ended within ORACLES_FLASHES_WINDOW pictures, that one confirmed included. */
static int keeps_budget(const OraclesFlashes *flashes, float luminance)
{
    OraclesFlashTurns turns = flashes->turns;
    const int before = oracles_flash_turns_end(&turns, NULL);
    uint32_t end = 0;
    const int ended = oracles_flash_turns_step(&turns, flashes->picture, luminance, &end);
    const int turned = flashes->turns.direction != 0 && turns.direction == -flashes->turns.direction;
    if (!oracles_flash_turns_end(&turns, NULL) || (before && !turned)) return 1;
    unsigned within = ended && flashes->picture - end < ORACLES_FLASHES_WINDOW;
    for (unsigned i = 0; i < flashes->ends_count; i++) within += flashes->picture - flashes->ends[i] < ORACLES_FLASHES_WINDOW;
    return within < ORACLES_FLASHES_BUDGET;
}

/* `luminance` within the slope of the picture shown, and keeping the budget; *budget set when the budget refuses it. */
static int allowed(const OraclesFlashes *flashes, float luminance, int *budget)
{
    if (fabsf(gamma_of(luminance) - gamma_of(flashes->shown)) > ORACLES_FLASHES_SLOPE) return 0;
    if (keeps_budget(flashes, luminance)) return 1;
    *budget = 1;
    return 0;
}

/* A transition the luminance shown ended, kept for the budget. */
static void turn_to(OraclesFlashes *flashes, uint32_t picture, float luminance)
{
    uint32_t ended = picture;
    if (!oracles_flash_turns_step(&flashes->turns, picture, luminance, &ended)) return;
    if (flashes->ends_count == ORACLES_FLASHES_BUDGET) {
        memmove(flashes->ends, flashes->ends + 1, (ORACLES_FLASHES_BUDGET - 1u) * sizeof flashes->ends[0]);
        flashes->ends_count--;
    }
    flashes->ends[flashes->ends_count++] = ended;
}

/* The window's samples of the new picture into `fresh`: the picture's pixel each falls on, black around it.  Their grid
 * is the shadow's from now on; a shadow of another grid (another window) becomes a gray as bright as it, which the
 * picture then shown blends over: the step from the window shown before is that picture's, and the budget counts it. */
static int read_window(OraclesFlashes *flashes, const uint32_t *pixels, size_t pitch_bytes, const OraclesFlashesPlace *at)
{
    const uint32_t spacing = spacing_of(at->window_w, at->window_h);
    const uint32_t columns = samples_of(at->window_w, spacing), rows = samples_of(at->window_h, spacing);
    const size_t count = (size_t)columns * rows;
    if (count > flashes->capacity) {
        uint8_t *buffers[3] = { realloc(flashes->shadow, 3 * count), NULL, NULL };
        if (buffers[0]) flashes->shadow = buffers[0];
        buffers[1] = buffers[0] ? realloc(flashes->fresh, 3 * count) : NULL;
        if (buffers[1]) flashes->fresh = buffers[1];
        buffers[2] = buffers[1] ? realloc(flashes->trial, 3 * count) : NULL;
        if (buffers[2]) flashes->trial = buffers[2];
        if (!buffers[2]) return 0;
        flashes->capacity = count;
    }
    if (columns + rows > flashes->map_capacity) {
        int32_t *map = realloc(flashes->map, (columns + rows) * sizeof *map);
        if (!map) return 0;
        flashes->map = map;
        flashes->map_capacity = columns + rows;
    }
    /* Each column's and row's pixel of the picture, -1 outside it. */
    int32_t *column_of = flashes->map, *row_of = flashes->map + columns;
    for (uint32_t i = 0; i < columns + rows; i++) {
        const int across = i < columns;
        const double centre = (double)(first_of(across ? at->window_w : at->window_h, spacing) + (across ? i : i - columns) * spacing) + 0.5;
        const double from = across ? at->x : at->y, size = across ? at->w : at->h;
        const uint32_t part = across ? at->part_w : at->part_h, offset = across ? at->part_x : at->part_y;
        const double inside = size > 0.0 ? (centre - from) * part / size : -1.0;
        flashes->map[i] = inside >= 0.0 && inside < (double)part ? (int32_t)(offset + (uint32_t)floor(inside)) : -1;
    }
    uint8_t *out = flashes->fresh;
    for (uint32_t y = 0; y < rows; y++) {
        const uint32_t *line = row_of[y] >= 0 ? (const uint32_t *)((const uint8_t *)pixels + (size_t)row_of[y] * pitch_bytes) : NULL;
        for (uint32_t x = 0; x < columns; x++, out += 3) {
            const uint32_t p = line && column_of[x] >= 0 ? line[column_of[x]] : 0u;
            out[0] = (uint8_t)(p >> 16); out[1] = (uint8_t)(p >> 8); out[2] = (uint8_t)p;
        }
    }
    if (flashes->started && (columns != flashes->columns || rows != flashes->rows)) {
        /* Nothing says where the window shown had what: a gray as bright as it was, the closer of the two of the 256
         * around it that keeps the budget (the other going toward the last turning point). */
        unsigned below = 0u;
        while (below < 255u && weighted[0][below + 1u] + weighted[1][below + 1u] + weighted[2][below + 1u] <= flashes->shown) below++;
        const unsigned above = below < 255u ? below + 1u : below;
        const float dark = weighted[0][below] + weighted[1][below] + weighted[2][below], light = weighted[0][above] + weighted[1][above] + weighted[2][above];
        unsigned level = flashes->shown - dark <= light - flashes->shown ? below : above;
        if (!keeps_budget(flashes, weighted[0][level] + weighted[1][level] + weighted[2][level])) level = level == below ? above : below;
        memset(flashes->shadow, (int)level, 3 * count);
        flashes->shown = weighted[0][level] + weighted[1][level] + weighted[2][level];
    }
    flashes->columns = columns;
    flashes->rows = rows;
    return 1;
}

float oracles_flashes_step(OraclesFlashes *flashes, const uint32_t *pixels, size_t pitch_bytes, const OraclesFlashesPlace *at)
{
    flashes->held = 0;
    if (!pixels || !at->window_w || !at->window_h || !at->part_w || !at->part_h) return 1.0f;
    if (!weighted_ready) weigh();
    if (!read_window(flashes, pixels, pitch_bytes, at)) {
        oracles_flashes_reset(flashes);
        return 1.0f;
    }
    const size_t bytes = 3 * (size_t)flashes->columns * flashes->rows;
    const float whole = luminance_of(flashes->fresh, bytes / 3);
    if (!flashes->started) {
        flashes->started = 1;
        memcpy(flashes->shadow, flashes->fresh, bytes);
        flashes->shown = whole;
        oracles_flash_turns_step(&flashes->turns, 0, whole, NULL);
        return 1.0f;
    }
    const uint32_t picture = ++flashes->picture;
    while (flashes->ends_count && picture - flashes->ends[0] >= ORACLES_FLASHES_WINDOW) {
        memmove(flashes->ends, flashes->ends + 1, (flashes->ends_count - 1u) * sizeof flashes->ends[0]);
        flashes->ends_count--;
    }
    unsigned k = 255u;
    float shown = whole;
    if (!allowed(flashes, whole, &flashes->held)) {
        /* The largest weight both rules allow; none (k 0) leaves the picture shown, which always keeps them. */
        unsigned low = 0u, high = 255u;
        float at_low = flashes->shown;
        while (high - low > 1u) {
            const unsigned middle = (low + high) / 2u;
            const float tried = blended_luminance(flashes->shadow, flashes->fresh, bytes / 3, middle);
            if (allowed(flashes, tried, &flashes->held)) { low = middle; at_low = tried; }
            else high = middle;
        }
        k = low;
        shown = at_low;
    }
    if (k == 255u) memcpy(flashes->shadow, flashes->fresh, bytes);
    else if (k) {
        blend(flashes->trial, flashes->shadow, flashes->fresh, bytes, k);
        uint8_t *swap = flashes->shadow;
        flashes->shadow = flashes->trial;
        flashes->trial = swap;
    }
    flashes->shown = shown;
    turn_to(flashes, picture, shown);
    return (float)k / 255.0f;
}

float oracles_flashes_shown(const OraclesFlashes *flashes)
{
    return flashes->started ? flashes->shown : 0.0f;
}

static void count_transition(OraclesFlashCount *count, uint32_t end)
{
    const unsigned kept = sizeof count->ends / sizeof count->ends[0];
    count->transitions++;
    if (count->ends_count == kept) {
        memmove(count->ends, count->ends + 1, (kept - 1u) * sizeof count->ends[0]);
        count->ends_count--;
    }
    count->ends[count->ends_count++] = end;
    uint32_t within = 0;
    for (unsigned i = 0; i < count->ends_count; i++)
        if (end - count->ends[i] < ORACLES_FLASHES_WINDOW) within++;
    if (within > count->most_per_window) count->most_per_window = within;
    if (within >= BAD_TRANSITIONS) {
        const uint32_t second = end / ORACLES_FLASHES_WINDOW;
        if (!count->any_bad || second != count->last_bad_second) count->bad_seconds++;
        count->any_bad = 1;
        count->last_bad_second = second;
    }
}

void oracles_flash_count_step(OraclesFlashCount *count, uint32_t at, float luminance)
{
    count->pictures++;
    if (count->started) {
        const float moved = fabsf(luminance - count->last);
        if (moved >= ORACLES_FLASHES_SWING) count->steps++;
        if (moved >= BIG_STEP) count->big_steps++;
    }
    count->started = 1;
    count->last = luminance;
    uint32_t end = 0;
    if (oracles_flash_turns_step(&count->turns, at, luminance, &end)) count_transition(count, end);
}

void oracles_flash_count_end(OraclesFlashCount *count)
{
    uint32_t end = 0;
    if (oracles_flash_turns_end(&count->turns, &end)) count_transition(count, end);
}
