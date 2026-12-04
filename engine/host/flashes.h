/* Soft flashes (flashes=soft): a limit on how fast the picture shown may brighten or darken, and on how often it may
 * flash, worked out from the pictures alone, whatever drew them (the game, a fan game, a mod).
 *
 * The luminance of a picture is the mean relative luminance (sRGB made linear, Rec. 709 weights) of a pixel in 16, the
 * middle of each block of 4 x 4.  The presenter keeps the window it showed last and blends each new one over it, each
 * channel of each pixel, by the weight oracles_flashes_step gives, a multiple of 1/255.  The step reads the window as
 * the presenter composes it, the frame's part placed in it and black around it, at the middles of its blocks of 4 x 4
 * pixels or wider (about 16384 of them at most; a window that is the picture itself reads a pixel in 16 of it), keeps
 * those samples of the window shown (its shadow) blended the same way, and holds the luminance of the shadow, which is
 * what the screen shows, to two rules, the weight the largest that keeps both:
 *  - the slope: taken in a gamma 2.2 space, the luminance shown moves by ORACLES_FLASHES_SLOPE a picture at most; a
 *    picture nearer than that to the one shown is shown as it is, so that play and the game's slow fades stay exact;
 *  - the budget: a swing of the luminance shown becomes a transition only while fewer than ORACLES_FLASHES_BUDGET
 *    transitions have ended within the last ORACLES_FLASHES_WINDOW pictures, so that no ORACLES_FLASHES_WINDOW
 *    pictures ever hold more than ORACLES_FLASHES_BUDGET of them (three flashes); otherwise the picture shown moves
 *    only as far as it can without making one.
 * A transition is a swing between two turning points of the luminance shown at least ORACLES_FLASHES_SWING apart,
 * the darker of the two under ORACLES_FLASHES_DARKER, a turning point being confirmed once the luminance has gone
 * ORACLES_FLASHES_TURN back from it, and it ends at its second turning point (the general flash of WCAG 2.3.1, a flash
 * being two transitions).  Nothing here reads or changes the game. */
#ifndef ORACLES_FLASHES_H
#define ORACLES_FLASHES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ORACLES_FLASHES_SLOPE 0.04f
#define ORACLES_FLASHES_BUDGET 6u
#define ORACLES_FLASHES_WINDOW 60u
#define ORACLES_FLASHES_SWING 0.1f
#define ORACLES_FLASHES_TURN 0.05f
#define ORACLES_FLASHES_DARKER 0.8f

/* The turning points of a luminance followed picture by picture, and the transitions they make. */
typedef struct OraclesFlashTurns {
    int started;
    float turn;        /* the last turning point */
    float extreme;     /* the furthest the luminance went from it since */
    uint32_t extreme_at;
    int direction;     /* 1 rising from the turning point, -1 falling, 0 not yet either */
} OraclesFlashTurns;

/* Where the presenter draws the frame: its part (x, y, w, h, in the frame's pixels) scaled into the rectangle x, y, w, h
 * of a window of window_w x window_h pixels, black around it. */
typedef struct OraclesFlashesPlace {
    uint32_t window_w, window_h;
    float x, y, w, h;
    uint32_t part_x, part_y, part_w, part_h;
} OraclesFlashesPlace;

/* A window that is the picture of `width` x `height` itself (the harness's, a test's). */
void oracles_flashes_place_whole(OraclesFlashesPlace *place, uint32_t width, uint32_t height);

typedef struct OraclesFlashes {
    int started;
    uint32_t picture;  /* pictures since the reset */
    OraclesFlashTurns turns;                 /* of the luminance shown */
    uint32_t ends[ORACLES_FLASHES_BUDGET];   /* the pictures the last transitions ended at, the oldest first */
    unsigned ends_count;
    float shown;       /* the luminance of the shadow */
    /* The pixels read of the picture shown (the shadow), of the new picture, and of a weight tried: red, green, blue,
     * `columns` x `rows` of them, room for `capacity`. */
    uint8_t *shadow, *fresh, *trial;
    uint32_t columns, rows;
    size_t capacity;
    int32_t *map;      /* the picture's pixel under each column, then each row, of the samples; -1 outside it */
    size_t map_capacity;
    int held;          /* the last step was held back by the budget */
} OraclesFlashes;

/* The mean relative luminance of `width` x `height` pixels (0xAARRGGBB, `pitch_bytes` a line), a pixel in 16. */
float oracles_flashes_luminance(const uint32_t *pixels, uint32_t width, uint32_t height, size_t pitch_bytes);

/* Forgets the pictures shown, its memory kept: the next one is shown as it is (another window, a renderer made again,
 * the pause's own picture).  A zeroed OraclesFlashes is reset. */
void oracles_flashes_reset(OraclesFlashes *flashes);
/* Its memory released, reset. */
void oracles_flashes_release(OraclesFlashes *flashes);

/* The weight of a new frame (`pixels`, `pitch_bytes` a line), placed in the window as `at` says, over the window shown,
 * k / 255 (1: shown as it is, 0: the window shown kept), the shadow taken to the window then shown.  A frame placed
 * otherwise blends over the window shown as any other: a cross-fade, its black borders included.  A window of another
 * size blends over a gray as bright as the window shown.  1 without the memory for the shadow, which is then reset. */
float oracles_flashes_step(OraclesFlashes *flashes, const uint32_t *pixels, size_t pitch_bytes, const OraclesFlashesPlace *at);

/* The mean luminance of the window shown, relative (linear): the shadow's. */
float oracles_flashes_shown(const OraclesFlashes *flashes);

/* The turning points of `luminance`, given picture by picture (`at` growing): 1 when the picture confirms a turning
 * point that ends a transition, whose extreme was at *ended (NULL: not wanted). */
int oracles_flash_turns_step(OraclesFlashTurns *turns, uint32_t at, float luminance, uint32_t *ended);
/* At the end of a series: 1 when the swing still open makes a transition, whose extreme was at *ended. */
int oracles_flash_turns_end(const OraclesFlashTurns *turns, uint32_t *ended);

/* A series' flashes, counted as the measure of the flashes counts them: the pictures whose luminance moved by
 * ORACLES_FLASHES_SWING or more from the one before (steps), by 0.3 or more (big steps), the transitions, the most
 * transitions within ORACLES_FLASHES_WINDOW pictures, and the seconds (ORACLES_FLASHES_WINDOW pictures from the first)
 * in which a transition ends seven or more within that window (more than three flashes a second). */
typedef struct OraclesFlashCount {
    OraclesFlashTurns turns;
    int started;
    float last;
    uint32_t pictures, steps, big_steps, transitions, most_per_window, bad_seconds;
    uint32_t ends[64];   /* the last transitions' extremes, the oldest first: more than a window holds */
    unsigned ends_count;
    uint32_t last_bad_second;
    int any_bad;
} OraclesFlashCount;

void oracles_flash_count_step(OraclesFlashCount *count, uint32_t at, float luminance);
/* The series ended: the swing still open counted. */
void oracles_flash_count_end(OraclesFlashCount *count);

#ifdef __cplusplus
}
#endif

#endif
