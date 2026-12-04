/* The status bar floating over the world (hud=floating): where its blocks stand, each in a panel of its own over the
 * world band, which takes the whole surface.  The hearts at the top-left corner, as many cells as Link has hearts; the
 * money at the top-right; B and A at the bottom-left, or, with the item hotkeys, the six buttons as a Nintendo pad has
 * them (the shoulders LB and RB with X between them on top, Y and A in the middle, B below), each a tile of its own, its
 * key's badge beside its item; the keys taken from the keyboard, the same tiles as a block of three rows of two (LB and
 * RB, X and Y, B and A).  ABXY draws the pad A below and B right, LB, Y and RB on top, X and B in the middle; and the
 * group, B and A or the tiles, may stand at the bottom-right as it is.  In the near view B and A alone.  A bar whose map signs none of the game's layouts stands whole in one panel at the top's
 * middle.  With the touch controls shown, B and A alone under the hearts, the money left of the controls' top-right
 * rectangle (the pause), the other rectangles avoided.  This file is the arithmetic alone, tested without a ROM. */
#ifndef ORACLES_ENHANCED_FLOATING_H
#define ORACLES_ENHANCED_FLOATING_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define ORACLES_FLOATING_MARGIN 6u          /* from the surface's edges; 4 in the near view */
#define ORACLES_FLOATING_MARGIN_NEAR 4u
#define ORACLES_FLOATING_PAD 2u             /* between a panel's edge and the bar's pixels in it */
#define ORACLES_FLOATING_RADIUS 2u          /* a panel's corners, in whole pixels: two left out of its first line, one of the next */
/* An item's tile in the pad's layout: its key's badge in a gutter at its left (from BADGE_X, BADGE_Y), the bar's
 * picture of 24 x 16 right of it (from PICTURE_X), the pad around them. */
#define ORACLES_FLOATING_BADGE_X 1u
#define ORACLES_FLOATING_BADGE_Y 2u
#define ORACLES_FLOATING_PICTURE_X 7u
#define ORACLES_FLOATING_PICTURE_W 24u
#define ORACLES_FLOATING_TILE_W (ORACLES_FLOATING_PICTURE_X + ORACLES_FLOATING_PICTURE_W + ORACLES_FLOATING_PAD)
#define ORACLES_FLOATING_TILE_H 20u
#define ORACLES_FLOATING_TILE_GAP 4u
#define ORACLES_FLOATING_ALPHA 205u         /* the panels' opacity, of 256: 80 %, the default (oracles_floating_alpha) */
#define ORACLES_FLOATING_BADGE_ALPHA 230u   /* a key's badge's ground: 90 % */
#define ORACLES_FLOATING_PANELS 8u
#define ORACLES_FLOATING_AVOID 4u
/* The corner or edge a panel keeps to (OraclesFloatingPanel's anchor): the left and the top, or */
#define ORACLES_FLOATING_RIGHT 1u
#define ORACLES_FLOATING_BOTTOM 2u
#define ORACLES_FLOATING_CENTRE 4u          /* the middle across */

typedef enum OraclesFloatingKind {
    ORACLES_FLOATING_HEARTS = 0,
    ORACLES_FLOATING_MONEY,
    ORACLES_FLOATING_BUTTONS,          /* B and A as the bar draws them */
    ORACLES_FLOATING_BAR,              /* the whole bar, its map signing no layout */
    ORACLES_FLOATING_TILE              /* an item's tile in the pad's layout: `slot` 0 to 3 the hotkeys' slots, 4 B, 5 A */
} OraclesFloatingKind;
#define ORACLES_FLOATING_SLOT_B 4u
#define ORACLES_FLOATING_SLOT_A 5u

typedef struct OraclesFloatingPanel {
    OraclesFloatingKind kind;
    unsigned slot;
    int32_t x, y, w, h;                /* the panel on the surface */
    int top;                           /* at the surface's top: a text box it meets hides it; the others hide under any text */
    unsigned anchor;                   /* ORACLES_FLOATING_RIGHT, _BOTTOM, _CENTRE: the corner it keeps to on a screen of another size */
} OraclesFloatingPanel;

typedef struct OraclesFloatingInput {
    unsigned width, height;            /* the surface */
    int near_view;                     /* the near view: the narrower margin, B and A alone */
    int known;                         /* the bar's map signs one of the game's layouts */
    unsigned buttons;                  /* B and A's width in their panel: ORACLES_FLOATING_BUTTONS_W, whatever the hearts */
    unsigned hearts, per_row;          /* Link's hearts (0: the bar's two rows whole) and the cells a row, 7 or 8 tightened */
    int pad;                           /* the item hotkeys shown: the pad's six tiles */
    int keyboard;                      /* in the keyboard's block (oracles_floating_keys_cell) */
    int abxy;                          /* the pad drawn A below and B right (oracles_floating_abxy_cell); the keyboard's block kept */
    int right;                         /* B and A, or the pad's tiles, at the bottom-right, the group as it is; not with the touch controls */
    unsigned avoid_count;              /* the touch controls' rectangles, x, y, w, h: B and A under the hearts, the money left of */
    int32_t avoid[ORACLES_FLOATING_AVOID][4];   /* the one at the top-right (the pause) */
} OraclesFloatingInput;

typedef struct OraclesFloatingLayout {
    unsigned count;
    OraclesFloatingPanel panels[ORACLES_FLOATING_PANELS];
    unsigned radius, pad;              /* the corners' radius, the pixels between a panel's edge and its content */
    unsigned hearts_cols, hearts_rows; /* the hearts' cells shown */
} OraclesFloatingLayout;

void oracles_floating_layout(const OraclesFloatingInput *in, OraclesFloatingLayout *out);
/* The pad's place of an item's tile, column and row of three by three: LB, X, RB on top, Y and A in the middle, B below;
 * the hotkeys' slots where a controller's buttons take them at first, X, Y, LB and RB. */
void oracles_floating_pad_cell(unsigned slot, unsigned *column, unsigned *row);
/* The same in the ABXY layout, A below and B right: LB, Y, RB on top, X and B in the middle, A below. */
void oracles_floating_abxy_cell(unsigned slot, unsigned *column, unsigned *row);
/* The keyboard's place of an item's tile, column and row of two by three: LB and RB on top, X and Y in the middle, B and
 * A below. */
void oracles_floating_keys_cell(unsigned slot, unsigned *column, unsigned *row);
/* The corner a panel (x, y, w, h) of a layout `width` x `height` keeps to on a screen of another size: the side of the
 * middle its own middle stands on, across and down; the middle across when it stands on it. */
static inline unsigned oracles_floating_corner(const int32_t rect[4], uint32_t width, uint32_t height)
{
    const int32_t across = 2 * rect[0] + rect[2] - (int32_t)width, down = 2 * rect[1] + rect[3] - (int32_t)height;
    return (across > 0 ? ORACLES_FLOATING_RIGHT : 0u) | (across == 0 ? ORACLES_FLOATING_CENTRE : 0u) | (down > 0 ? ORACLES_FLOATING_BOTTOM : 0u);
}
/* The panels' size, hud_size=: the game's scale (normal, the default), half of it (small) or three quarters (medium). */
#define ORACLES_FLOATING_NORMAL 0u
#define ORACLES_FLOATING_SMALL 1u
#define ORACLES_FLOATING_MEDIUM 2u
/* The screen's pixels a pixel of the panels takes across, the view shown `scale` times: `quarters` of a quarter of it, to
 * the nearest from one on, a half up (a whole number: each pixel the same square; at half the game's scale 4 at seven
 * times, 2 at three times; at three quarters 3 at four times, 6 at eight), unrounded under it. */
static inline float oracles_floating_screen_unit(float scale, unsigned quarters)
{
    const float unit = scale * (float)quarters / 4.0f;
    return unit >= 1.0f ? floorf(unit + 0.5f) : unit;
}
/* A pixel of the panels in quarters of the game's: 2, half, in the near view or with Small where the screen shows the view
 * `screen_scale` times, twice or more; 3 with Medium from two and a half times, where three quarters of it is a whole
 * number of the screen's pixels smaller than the game's, but 2 where that number is Small's (at three times: both 2);
 * else 4, the game's own.  The panels are then laid out on a surface 4 / quarters times the view's
 * (oracles_floating_layer_side), a pixel of theirs one of it. */
static inline unsigned oracles_floating_quarters(int near_view, unsigned size, float screen_scale)
{
    if ((near_view || size == ORACLES_FLOATING_SMALL) && screen_scale >= 2.0f) return 2u;
    if (size != ORACLES_FLOATING_MEDIUM || screen_scale < 2.5f) return 4u;
    return oracles_floating_screen_unit(screen_scale, 3u) == oracles_floating_screen_unit(screen_scale, 2u) ? 2u : 3u;
}
/* A side of that surface for a side `side` of the view's: twice it at half the game's scale, four thirds of it at three
 * quarters, rounded up to an even number, so that a panel in its middle across keeps to it (oracles_floating_corner). */
static inline uint32_t oracles_floating_layer_side(uint32_t side, unsigned quarters)
{
    if (!quarters || quarters >= 4u) return side;
    return ((side * 4u + quarters - 1u) / quarters + 1u) & ~1u;
}
/* A panel (x, y, w, h of a layout `layer_w` x `layer_h`, its corner `anchor`) on a picture of the view `picture_w` x
 * `picture_h` screen pixels, `unit` of them a pixel of the panel (oracles_floating_screen_unit): its place from the
 * picture's corner, x, y, w, h in screen pixels, as far from the picture's edges at that unit as from the layout's; whole
 * pixels from one on. */
static inline void oracles_floating_screen_place(const int32_t rect[4], unsigned anchor, uint32_t layer_w, uint32_t layer_h, float picture_w, float picture_h,
                                                 float unit, float out[4])
{
    const int whole = unit >= 1.0f;
    float x = (float)rect[0] * unit, y = (float)rect[1] * unit;
    if (anchor & ORACLES_FLOATING_RIGHT) x = picture_w - (float)((int32_t)layer_w - rect[0]) * unit;
    else if (anchor & ORACLES_FLOATING_CENTRE) x = picture_w / 2.0f - (float)((int32_t)layer_w / 2 - rect[0]) * unit;
    if (anchor & ORACLES_FLOATING_BOTTOM) y = picture_h - (float)((int32_t)layer_h - rect[1]) * unit;
    out[0] = whole ? floorf(x) : x;
    out[1] = whole ? floorf(y) : y;
    out[2] = (float)rect[2] * unit;
    out[3] = (float)rect[3] * unit;
}
/* The same panel, of panels `quarters` of the game's pixel laid out on `layer_w` x `layer_h`, on the view's own surface
 * `view_w` x `view_h` shown at `scale`: x, y, w, h in its pixels. */
static inline void oracles_floating_surface_place(const int32_t rect[4], unsigned anchor, uint32_t layer_w, uint32_t layer_h, uint32_t view_w, uint32_t view_h,
                                                  float scale, unsigned quarters, float out[4])
{
    oracles_floating_screen_place(rect, anchor, layer_w, layer_h, (float)view_w * scale, (float)view_h * scale, oracles_floating_screen_unit(scale, quarters), out);
    for (unsigned i = 0; i < 4u; i++) out[i] /= scale;
}
/* B and A drawn alone: one shape whatever Link's hearts, each letter outside its box, B first in BAYX and A first in ABXY,
 * "B[ ]  [ ]A" or "A[ ]  [ ]B", in the tightened map's ORACLES_FLOATING_BUTTONS_W, so that the panel keeps its width at
 * the fifteenth heart.  The game's bar has B's letter at its left (0 to 5), its box after it (6 to 33), and A's letter
 * before its box in the normal map (40 to 45, 46 to 73) but after it in the map tightened for the hearts (38 to 65, 66
 * to 71).  Biggoron's sword's frame, "B[ sword ]A" from 8 to 63 in either, keeps its box whole, its two letters swapped
 * in ABXY.  The parts a bar `bar_w` wide (80, or 72 tightened) is drawn in (oracles_floating_button_part), or 0 where
 * it is drawn whole, as it stands (the tightened map's, or the sword's, in BAYX). */
#define ORACLES_FLOATING_BUTTONS_W 72u
#define ORACLES_FLOATING_LETTER_W 6u
#define ORACLES_FLOATING_BOX_W 28u
#define ORACLES_FLOATING_SWORD_X 8u       /* B's letter in the sword's frame, its box after it, A's letter after the box */
#define ORACLES_FLOATING_SWORD_BOX_W 44u
static inline unsigned oracles_floating_button_parts(unsigned bar_w, int biggoron, int abxy)
{
    if (!abxy && (biggoron || bar_w == ORACLES_FLOATING_BUTTONS_W)) return 0u;
    return biggoron ? 3u : 4u;
}
/* Part `part` of those: the column it is read `from` in the bar, the column it is drawn `to` in the panel, its `width`. */
static inline void oracles_floating_button_part(unsigned bar_w, int biggoron, int abxy, unsigned part, unsigned *from, unsigned *to, unsigned *width)
{
    const unsigned letter = ORACLES_FLOATING_LETTER_W, box = ORACLES_FLOATING_BOX_W, end = ORACLES_FLOATING_BUTTONS_W - letter;
    if (biggoron) {
        const unsigned b = ORACLES_FLOATING_SWORD_X, a = b + letter + ORACLES_FLOATING_SWORD_BOX_W;
        switch (part) {
            case 0: *from = abxy ? a : b; *to = b; *width = letter; break;
            case 1: *from = b + letter; *to = b + letter; *width = ORACLES_FLOATING_SWORD_BOX_W; break;
            default: *from = abxy ? b : a; *to = a; *width = letter; break;
        }
        return;
    }
    const int tight = bar_w < 80u;
    const unsigned b_letter = 0u, b_box = letter, a_box = tight ? end - box : bar_w / 2u + letter, a_letter = tight ? end : bar_w / 2u;
    switch (part) {
        case 0: *from = abxy ? a_letter : b_letter; *to = 0u; *width = letter; break;
        case 1: *from = abxy ? a_box : b_box; *to = letter; *width = box; break;
        case 2: *from = abxy ? b_box : a_box; *to = end - box; *width = box; break;
        default: *from = abxy ? b_letter : a_letter; *to = end; *width = letter; break;
    }
}
/* The panels' ground's alpha, of 256, for an opacity of 60, 80 or 100 percent (hud_opacity=); 80's for any other. */
static inline unsigned oracles_floating_alpha(unsigned percent)
{
    if (percent != 60u && percent != 100u) percent = 80u;
    return (percent * 256u + 50u) / 100u;
}
/* A pixel (x, y) of a panel w x h with corners of `radius`: 0 outside its rounded corners, 1 on its edge, 2 inside. */
unsigned oracles_floating_panel_pixel(unsigned w, unsigned h, unsigned radius, unsigned x, unsigned y);

/* The turbo's mark while it runs, a triangle pointing right for each of its speed's steps, two at x2 on a ground of 19 x
 * 11 and three at x4 on one of 25 x 11, at the top's middle: with the floating bar, a panel of its kind (colour, edge,
 * opacity, scale) ORACLES_FLOATING_MARGIN under the top, below the whole bar's panel where that one stands there; under
 * a status bar, 4 rows under it, on a dark ground of 60 % with corners of 2, its triangles light. */
#define ORACLES_FLOATING_TURBO_W 19u
#define ORACLES_FLOATING_TURBO_W_MAX 25u
#define ORACLES_FLOATING_TURBO_H 11u
#define ORACLES_FLOATING_TURBO_UNDER_BAR 20u
#define ORACLES_FLOATING_TURBO_DARK 0xff060609u
#define ORACLES_FLOATING_TURBO_DARK_ALPHA 154u
#define ORACLES_FLOATING_TURBO_LIGHT 0xffefedf2u
#define ORACLES_FLOATING_TURBO_INK 0xff2a2d33u
/* The mark's triangles at a speed: 3 at 4 (x4), else 2 (x2). */
unsigned oracles_floating_turbo_triangles(unsigned speed);
/* Its width at a speed: 7 and 6 a triangle, 19 at x2, 25 at x4. */
unsigned oracles_floating_turbo_width(unsigned speed);
/* Whether the mark's pixel (x, y) at a speed is a triangle's: each 6 wide and 7 high, from (4, 2), (10, 2) and at x4 (16, 2). */
int oracles_floating_turbo_ink(unsigned speed, unsigned x, unsigned y);
/* The mark at a speed on its dark ground in `pixels` (`width` x `height`, `pitch` pixels a line), its left at `left` and
 * its top at `top`: the frame of a game shown without the Enhanced view, under its status bar. */
void oracles_floating_turbo_draw_dark(uint32_t *pixels, uint32_t width, uint32_t height, size_t pitch, int32_t left, int32_t top, unsigned speed);

#endif
