/* The status bar floating over the world (hud=floating), without a ROM: the world band the whole surface, the same
 * world rows as under the HUD band a band's height higher, no HUD band composed, and the checks of rooms kept dark
 * reading the band where it stands. */
#include "compositor.h"
#include "core.h"
#include "floating.h"
#include "guest.h"
#include "oracles_rom.h"
#include "view_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

/* The band's top and height for each choice, and a surface's own lines. */
static void geometry(void)
{
    CHECK(oracles_enhanced_band_top(0) == ORACLES_ENHANCED_HUD_HEIGHT && oracles_enhanced_band_top(1) == 0u);
    for (unsigned l = 0; l < ORACLES_ENHANCED_LEVELS; l++)
        for (unsigned a = 0; a < ORACLES_ENHANCED_ASPECTS; a++) {
            const OraclesEnhancedSize s = oracles_enhanced_view_size((OraclesEnhancedLevel)l, (OraclesEnhancedAspect)a);
            CHECK(oracles_enhanced_world_height(s, 0) == oracles_enhanced_band_height(s));
            CHECK(oracles_enhanced_world_height(s, 1) == s.height);
        }
}

/* A world composed floating at a camera sixteen lines higher than under the band: every line from the band's top on the
 * same, the sixteen lines above it the world rows over it, the core's bar nowhere; the uncovered pixels the same less
 * those of the sixteen rows. */
static void composed(unsigned width, unsigned height)
{
    static uint32_t core[160u * 144u], neighbour[160u * 128u];
    for (unsigned i = 0; i < 160u * 144u; i++) core[i] = 0xff000000u | (i * 2654435761u >> 8);
    for (unsigned i = 0; i < 160u * 128u; i++) neighbour[i] = 0xff000000u | (0x51u + i * 40503u);
    uint32_t *under = malloc((size_t)width * height * sizeof *under), *floating = malloc((size_t)width * height * sizeof *floating);
    OraclesEnhancedNeighbour above = { 1000, 500 - 128, neighbour, 0, 0, 1, 0, 0 };
    OraclesEnhancedCompose in;
    memset(&in, 0, sizeof in);
    in.mode = ORACLES_ENHANCED_WORLD;
    in.border = 0xff101010u;
    in.size = (OraclesEnhancedSize){ width, height };
    in.window_world_left = 1000; in.window_world_top = 500;
    in.world_left = 1000 - (int32_t)(width - 160u) / 2; in.world_top = 500 - 40;
    in.neighbours = &above; in.neighbour_count = 1;
    const unsigned uncovered_under = oracles_enhanced_compose(core, &in, under);
    in.floating = 1;
    in.world_top -= (int32_t)ORACLES_ENHANCED_HUD_HEIGHT;
    const unsigned uncovered_floating = oracles_enhanced_compose(core, &in, floating);
    CHECK(memcmp(under + 16u * width, floating + 16u * width, (size_t)width * (height - 16u) * sizeof *under) == 0);
    unsigned uncovered_top = 0, bar = 0;
    for (unsigned y = 0; y < 16u; y++)
        for (unsigned x = 0; x < width; x++) {
            const int32_t wx = in.world_left + (int32_t)x, wy = in.world_top + (int32_t)y;
            const int lit = wx >= above.world_left && wx < above.world_left + 160 && wy >= above.world_top && wy < above.world_top + 128;
            if (!lit) uncovered_top++;
            else CHECK(floating[y * width + x] == neighbour[(unsigned)(wy - above.world_top) * 160u + (unsigned)(wx - above.world_left)]);
            bar += floating[y * width + x] == core[y * 160u + (x + 160u - width % 160u) % 160u];
        }
    CHECK(uncovered_floating == uncovered_under + uncovered_top);
    CHECK(bar < width);   /* the world, not the bar: a coincidence here and there at most */
    /* The HUD band alone draws nothing floating. */
    memcpy(under, floating, (size_t)width * height * sizeof *under);
    oracles_enhanced_compose_hud(core, &in, floating);
    CHECK(memcmp(under, floating, (size_t)width * height * sizeof *under) == 0);
    free(under); free(floating);
}

/* A room kept dark beside the window: lit past its edge or not, read on the band where it stands, floating or not. */
static void dark(void)
{
    static uint32_t core[160u * 144u], surface[480u * 270u];
    for (unsigned i = 0; i < 160u * 144u; i++) core[i] = 0xff808080u;
    for (int floating = 0; floating < 2; floating++) {
        OraclesEnhancedNeighbour kept = { 1160, 500, NULL, 0, 0, 0, 256, 0 };
        OraclesEnhancedCompose in;
        memset(&in, 0, sizeof in);
        in.mode = ORACLES_ENHANCED_WORLD;
        in.size = (OraclesEnhancedSize){ 480u, 270u };
        in.window_world_left = 1000; in.window_world_top = 500;
        in.world_left = 1000 - 160; in.world_top = 500 - 63 - (floating ? 16 : 0);
        in.neighbours = &kept; in.neighbour_count = 1;
        in.floating = floating;
        oracles_enhanced_compose(core, &in, surface);
        CHECK(oracles_enhanced_dark_lit(&in, surface) == 0u && oracles_enhanced_dark_stray(&in, surface) == 0u);
        const unsigned top = oracles_enhanced_band_top(floating);
        /* the room's middle, lit by hand */
        surface[(top + (unsigned)(500 + 64 - in.world_top)) * 480u + (unsigned)(1160 + 80 - in.world_left)] = 0xffffffffu;
        CHECK(oracles_enhanced_dark_lit(&in, surface) == 1u);
        oracles_enhanced_compose(core, &in, surface);
        /* its first line inside its top side, lit by hand */
        surface[(top + (unsigned)(500 - in.world_top)) * 480u + (unsigned)(1160 + 40 - in.world_left)] = 0xffffffffu;
        CHECK(oracles_enhanced_dark_stray(&in, surface) == 1u);
    }
}

static int panel_is(const OraclesFloatingPanel *p, OraclesFloatingKind kind, int32_t x, int32_t y, int32_t w, int32_t h)
{
    return p->kind == kind && p->x == x && p->y == y && p->w == w && p->h == h;
}

/* The panels in each case: the hearts sized from Link's, the money at the top-right, B and A at the bottom-left or the
 * pad's six tiles, the whole bar alone for a map of no layout, the touch controls' rectangles kept clear. */
static void layouts(void)
{
    OraclesFloatingInput in;
    OraclesFloatingLayout l;
    memset(&in, 0, sizeof in);
    in.width = 480u; in.height = 270u; in.known = 1; in.buttons = 80u; in.hearts = 13u; in.per_row = 7u; in.pad = 1;
    oracles_floating_layout(&in, &l);
    CHECK(l.count == 8u && l.radius == 2u && l.hearts_cols == 7u && l.hearts_rows == 2u);
    CHECK(panel_is(&l.panels[0], ORACLES_FLOATING_HEARTS, 6, 6, 60, 20) && l.panels[0].top);
    CHECK(panel_is(&l.panels[1], ORACLES_FLOATING_MONEY, 480 - 6 - 28, 6, 28, 20) && l.panels[1].top);
    /* LB X RB on top, Y and A in the middle, B below, the slots X, Y, LB, RB: 107 x 68 at the bottom-left, tiles 33 x 20
     * four apart */
    static const int32_t at[6][2] = { { 43, 196 }, { 6, 220 }, { 6, 196 }, { 80, 196 }, { 43, 244 }, { 80, 220 } };
    for (unsigned s = 0; s < 6u; s++) CHECK(panel_is(&l.panels[2u + s], ORACLES_FLOATING_TILE, at[s][0], at[s][1], 33, 20) && l.panels[2u + s].slot == s && !l.panels[2u + s].top);
    /* The keys taken from the keyboard: LB RB on top, X Y in the middle, B A below, 70 x 68 at the bottom-left */
    in.keyboard = 1;
    oracles_floating_layout(&in, &l);
    static const int32_t keys_at[6][2] = { { 6, 220 }, { 43, 220 }, { 6, 196 }, { 43, 196 }, { 6, 244 }, { 43, 244 } };
    CHECK(l.count == 8u);
    for (unsigned s = 0; s < 6u; s++) CHECK(panel_is(&l.panels[2u + s], ORACLES_FLOATING_TILE, keys_at[s][0], keys_at[s][1], 33, 20) && l.panels[2u + s].slot == s && l.panels[2u + s].anchor == ORACLES_FLOATING_BOTTOM);
    in.keyboard = 0;
    in.hearts = 3u;   /* three hearts: one row of three */
    oracles_floating_layout(&in, &l);
    CHECK(l.hearts_cols == 3u && l.hearts_rows == 1u && panel_is(&l.panels[0], ORACLES_FLOATING_HEARTS, 6, 6, 28, 12));
    in.hearts = 16u; in.per_row = 8u; in.buttons = 72u; in.pad = 0;   /* tightened: eight a row, B and A 72 wide */
    oracles_floating_layout(&in, &l);
    CHECK(l.count == 3u && l.hearts_cols == 8u && l.hearts_rows == 2u && panel_is(&l.panels[0], ORACLES_FLOATING_HEARTS, 6, 6, 68, 20));
    CHECK(panel_is(&l.panels[2], ORACLES_FLOATING_BUTTONS, 6, 270 - 6 - 20, 76, 20));
    in.hearts = 40u;   /* past the bar's two rows: its two rows */
    oracles_floating_layout(&in, &l);
    CHECK(l.hearts_cols == 8u && l.hearts_rows == 2u);
    /* Near: four from the edges, B and A alone with the pad asked */
    memset(&in, 0, sizeof in);
    in.width = 256u; in.height = 144u; in.near_view = 1; in.known = 1; in.buttons = 80u; in.hearts = 7u; in.per_row = 7u; in.pad = 1;
    oracles_floating_layout(&in, &l);
    CHECK(l.count == 3u && l.radius == 2u && panel_is(&l.panels[0], ORACLES_FLOATING_HEARTS, 4, 4, 60, 12));
    CHECK(panel_is(&l.panels[1], ORACLES_FLOATING_MONEY, 256 - 4 - 28, 4, 28, 20) && panel_is(&l.panels[2], ORACLES_FLOATING_BUTTONS, 4, 144 - 4 - 20, 84, 20));
    CHECK(l.panels[0].anchor == 0u && l.panels[1].anchor == ORACLES_FLOATING_RIGHT && l.panels[2].anchor == ORACLES_FLOATING_BOTTOM);
    /* A map of no layout: the whole bar at the top's middle */
    in.known = 0;
    oracles_floating_layout(&in, &l);
    CHECK(l.count == 1u && panel_is(&l.panels[0], ORACLES_FLOATING_BAR, (256 - 164) / 2, 4, 164, 20) && l.panels[0].top && l.panels[0].anchor == ORACLES_FLOATING_CENTRE);
    /* Near at half the game's scale: the layout of a surface twice as large, the pad's six tiles at the bottom-left */
    memset(&in, 0, sizeof in);
    in.width = 2u * 213u; in.height = 2u * 160u; in.known = 1; in.buttons = 80u; in.hearts = 7u; in.per_row = 7u; in.pad = 1;
    oracles_floating_layout(&in, &l);
    CHECK(l.count == 8u && panel_is(&l.panels[0], ORACLES_FLOATING_HEARTS, 6, 6, 60, 12) && l.panels[0].anchor == 0u);
    CHECK(panel_is(&l.panels[1], ORACLES_FLOATING_MONEY, 426 - 6 - 28, 6, 28, 20) && l.panels[1].anchor == ORACLES_FLOATING_RIGHT);
    for (unsigned i = 2; i < 8u; i++) CHECK(l.panels[i].kind == ORACLES_FLOATING_TILE && l.panels[i].anchor == ORACLES_FLOATING_BOTTOM);
    /* On the screen: a whole number of pixels a pixel from twice on, the near view's scale halved to the nearest, a half
     * up (7 at 1920x1080: 4; 3 at 640x480: 2), each panel as far from its corner's edges in them as in the layout */
    CHECK(oracles_floating_screen_unit(7.0f, 2u) == 4.0f && oracles_floating_screen_unit(3.0f, 2u) == 2.0f && oracles_floating_screen_unit(6.0f, 2u) == 3.0f);
    CHECK(oracles_floating_screen_unit(2.0f, 2u) == 1.0f && oracles_floating_screen_unit(1.0f, 2u) == 0.5f);
    CHECK(oracles_floating_screen_unit(2.5f, 2u) == 1.0f && oracles_floating_screen_unit(7.5f, 2u) == 4.0f);   /* Fill's 2.5 and 7.5 */
    /* Three quarters: exact at 4x and 8x, 3 and 6; to the nearest elsewhere, a half up; 8/3 (1280 wide, far) exact too */
    CHECK(oracles_floating_screen_unit(4.0f, 3u) == 3.0f && oracles_floating_screen_unit(8.0f, 3u) == 6.0f && oracles_floating_screen_unit(8.0f / 3.0f, 3u) == 2.0f);
    CHECK(oracles_floating_screen_unit(2.5f, 3u) == 2.0f && oracles_floating_screen_unit(3.0f, 3u) == 2.0f && oracles_floating_screen_unit(3.5f, 3u) == 3.0f);
    CHECK(oracles_floating_screen_unit(5.0f, 3u) == 4.0f && oracles_floating_screen_unit(6.0f, 3u) == 5.0f && oracles_floating_screen_unit(1.0f, 3u) == 0.75f);
    CHECK(oracles_floating_screen_unit(4.0f, 4u) == 4.0f);
    float place[4];
    const int32_t money[4] = { l.panels[1].x, l.panels[1].y, l.panels[1].w, l.panels[1].h }, tile[4] = { l.panels[7].x, l.panels[7].y, l.panels[7].w, l.panels[7].h };
    oracles_floating_screen_place(money, l.panels[1].anchor, 426u, 320u, 639.0f, 480.0f, 2.0f, place);
    CHECK(place[0] == 639.0f - 6.0f * 2.0f - 28.0f * 2.0f && place[1] == 12.0f && place[2] == 56.0f && place[3] == 40.0f);
    oracles_floating_screen_place(tile, l.panels[7].anchor, 426u, 320u, 639.0f, 480.0f, 2.0f, place);
    CHECK(place[0] == (float)tile[0] * 2.0f && place[1] + place[3] == 480.0f - (float)(320 - tile[1] - tile[3]) * 2.0f);
    in.known = 0;
    oracles_floating_layout(&in, &l);
    CHECK(l.count == 1u && l.panels[0].anchor == ORACLES_FLOATING_CENTRE);
    const int32_t bar[4] = { l.panels[0].x, l.panels[0].y, l.panels[0].w, l.panels[0].h };
    oracles_floating_screen_place(bar, l.panels[0].anchor, 426u, 320u, 639.0f, 480.0f, 2.0f, place);
    CHECK(place[0] == 319.0f - 82.0f * 2.0f && place[2] == 164.0f * 2.0f);
    /* The touch controls: the pause at the top-right, the pad at the bottom-left; B and A under the hearts */
    memset(&in, 0, sizeof in);
    in.width = 480u; in.height = 270u; in.known = 1; in.buttons = 80u; in.hearts = 10u; in.per_row = 7u; in.pad = 1;
    in.avoid_count = 2u;
    const int32_t pause[4] = { 440, 4, 36, 30 }, cross[4] = { 0, 180, 90, 90 };
    memcpy(in.avoid[0], cross, sizeof cross);
    memcpy(in.avoid[1], pause, sizeof pause);
    for (int keyboard = 1; keyboard >= 0; keyboard--) {   /* the keyboard's block or the pad: B and A alone either way */
        in.keyboard = keyboard;
        oracles_floating_layout(&in, &l);
        CHECK(l.count == 3u && panel_is(&l.panels[1], ORACLES_FLOATING_MONEY, 440 - 6 - 28, 6, 28, 20));
        CHECK(panel_is(&l.panels[2], ORACLES_FLOATING_BUTTONS, 6, 6 + 20 + 4, 84, 20));
    }
    for (unsigned i = 0; i < l.count; i++)
        for (unsigned a = 0; a < 2u; a++) {
            const int32_t *r = in.avoid[a];
            CHECK(!(l.panels[i].x < r[0] + r[2] && r[0] < l.panels[i].x + l.panels[i].w && l.panels[i].y < r[1] + r[3] && r[1] < l.panels[i].y + l.panels[i].h));
        }
    /* The pad's cells, and a panel's rounded corners: of radius 2, two pixels of its first line and of its first column
     * left out, the next and the one diagonal to the corner on the edge; the middle inside. */
    unsigned column, row;
    oracles_floating_pad_cell(ORACLES_FLOATING_SLOT_B, &column, &row);
    CHECK(column == 1u && row == 2u);
    oracles_floating_pad_cell(ORACLES_FLOATING_SLOT_A, &column, &row);
    CHECK(column == 2u && row == 1u);
    oracles_floating_keys_cell(ORACLES_FLOATING_SLOT_B, &column, &row);
    CHECK(column == 0u && row == 2u);
    oracles_floating_keys_cell(ORACLES_FLOATING_SLOT_A, &column, &row);
    CHECK(column == 1u && row == 2u);
    CHECK(oracles_floating_panel_pixel(28, 20, 2, 1, 0) == 0u && oracles_floating_panel_pixel(28, 20, 2, 0, 1) == 0u && oracles_floating_panel_pixel(28, 20, 2, 0, 0) == 0u);
    CHECK(oracles_floating_panel_pixel(28, 20, 2, 2, 0) == 1u && oracles_floating_panel_pixel(28, 20, 2, 0, 2) == 1u && oracles_floating_panel_pixel(28, 20, 2, 1, 1) == 1u);
    CHECK(oracles_floating_panel_pixel(28, 20, 2, 27, 19) == 0u && oracles_floating_panel_pixel(28, 20, 2, 14, 10) == 2u && oracles_floating_panel_pixel(28, 20, 2, 14, 19) == 1u);
    unsigned inside = 0, edge = 0;
    for (unsigned y = 0; y < 20u; y++) for (unsigned x = 0; x < 28u; x++) { const unsigned k = oracles_floating_panel_pixel(28, 20, 2, x, y); inside += k == 2u; edge += k == 1u; }
    CHECK(edge == 84u && inside == 26u * 18u - 4u);   /* the inside's corners: the pixel diagonal to each is the edge's */
}

/* Floating's look (hud_layout=, hud_opacity=, hud_size=, hud_corner=): the pad drawn ABXY, the keyboard's block kept; the
 * group at the bottom-right as it stands at the left, but under the hearts with the touch controls; the panels' alpha by
 * their opacity; half the game's scale in the near view or with Small, from twice on. */
static void looks(void)
{
    OraclesFloatingInput in;
    OraclesFloatingLayout l;
    unsigned column, row;
    /* ABXY: LB Y RB on top, X and B in the middle, A below; LB and RB where BAYX has them */
    static const uint8_t abxy[6][2] = { { 0, 1 }, { 1, 0 }, { 0, 0 }, { 2, 0 }, { 2, 1 }, { 1, 2 } };
    for (unsigned s = 0; s < 6u; s++) { oracles_floating_abxy_cell(s, &column, &row); CHECK(column == abxy[s][0] && row == abxy[s][1]); }
    memset(&in, 0, sizeof in);
    in.width = 480u; in.height = 270u; in.known = 1; in.buttons = 80u; in.hearts = 13u; in.per_row = 7u; in.pad = 1; in.abxy = 1;
    oracles_floating_layout(&in, &l);
    static const int32_t abxy_at[6][2] = { { 6, 220 }, { 43, 196 }, { 6, 196 }, { 80, 196 }, { 80, 220 }, { 43, 244 } };
    CHECK(l.count == 8u);
    for (unsigned s = 0; s < 6u; s++) CHECK(panel_is(&l.panels[2u + s], ORACLES_FLOATING_TILE, abxy_at[s][0], abxy_at[s][1], 33, 20) && l.panels[2u + s].slot == s);
    in.keyboard = 1;   /* the keyboard's block follows the keys whatever the layout */
    oracles_floating_layout(&in, &l);
    static const int32_t keys_at[6][2] = { { 6, 220 }, { 43, 220 }, { 6, 196 }, { 43, 196 }, { 6, 244 }, { 43, 244 } };
    for (unsigned s = 0; s < 6u; s++) CHECK(panel_is(&l.panels[2u + s], ORACLES_FLOATING_TILE, keys_at[s][0], keys_at[s][1], 33, 20));
    /* Bottom right: the pad 107 wide six from the right edge, the hearts and the money where they were */
    in.keyboard = 0; in.abxy = 0; in.right = 1;
    oracles_floating_layout(&in, &l);
    static const int32_t right_at[6][2] = { { 404, 196 }, { 367, 220 }, { 367, 196 }, { 441, 196 }, { 404, 244 }, { 441, 220 } };
    CHECK(l.count == 8u && panel_is(&l.panels[0], ORACLES_FLOATING_HEARTS, 6, 6, 60, 20) && panel_is(&l.panels[1], ORACLES_FLOATING_MONEY, 446, 6, 28, 20));
    for (unsigned s = 0; s < 6u; s++)
        CHECK(panel_is(&l.panels[2u + s], ORACLES_FLOATING_TILE, right_at[s][0], right_at[s][1], 33, 20)
              && l.panels[2u + s].anchor == (ORACLES_FLOATING_RIGHT | ORACLES_FLOATING_BOTTOM));
    in.keyboard = 1;   /* the keyboard's block, 70 wide */
    oracles_floating_layout(&in, &l);
    for (unsigned s = 0; s < 6u; s++) CHECK(panel_is(&l.panels[2u + s], ORACLES_FLOATING_TILE, keys_at[s][0] + 398, keys_at[s][1], 33, 20));
    in.keyboard = 0; in.pad = 0;   /* B and A alone */
    oracles_floating_layout(&in, &l);
    CHECK(l.count == 3u && panel_is(&l.panels[2], ORACLES_FLOATING_BUTTONS, 480 - 6 - 84, 270 - 6 - 20, 84, 20) && l.panels[2].anchor == (ORACLES_FLOATING_RIGHT | ORACLES_FLOATING_BOTTOM));
    in.width = 256u; in.height = 144u; in.near_view = 1; in.pad = 1;   /* the near view: four from the edges */
    oracles_floating_layout(&in, &l);
    CHECK(l.count == 3u && panel_is(&l.panels[2], ORACLES_FLOATING_BUTTONS, 256 - 4 - 84, 144 - 4 - 20, 84, 20));
    /* The touch controls shown: B and A under the hearts at the left, the corner set aside */
    memset(&in, 0, sizeof in);
    in.width = 480u; in.height = 270u; in.known = 1; in.buttons = 80u; in.hearts = 10u; in.per_row = 7u; in.pad = 1; in.right = 1; in.abxy = 1;
    in.avoid_count = 1u;
    const int32_t pause[4] = { 440, 4, 36, 30 };
    memcpy(in.avoid[0], pause, sizeof pause);
    oracles_floating_layout(&in, &l);
    CHECK(l.count == 3u && panel_is(&l.panels[2], ORACLES_FLOATING_BUTTONS, 6, 6 + 20 + 4, 84, 20) && l.panels[2].anchor == 0u);
    /* The panels' alpha: 80 % the default, for any other value too */
    CHECK(oracles_floating_alpha(80u) == ORACLES_FLOATING_ALPHA && oracles_floating_alpha(60u) == 154u && oracles_floating_alpha(100u) == 256u);
    CHECK(oracles_floating_alpha(0u) == ORACLES_FLOATING_ALPHA && oracles_floating_alpha(70u) == ORACLES_FLOATING_ALPHA);
    /* B and A alone, one shape in 72: drawn whole where the bar has it already (the tightened map, the sword's frame, in
     * BAYX); else the normal map's A box and letter moved to the right end, ABXY's A first, the sword's letters swapped */
    unsigned from, to, width;
    CHECK(!oracles_floating_button_parts(72u, 0, 0) && !oracles_floating_button_parts(72u, 1, 0) && !oracles_floating_button_parts(80u, 1, 0));
    CHECK(oracles_floating_button_parts(80u, 0, 0) == 4u && oracles_floating_button_parts(72u, 0, 1) == 4u && oracles_floating_button_parts(80u, 1, 1) == 3u);
    oracles_floating_button_part(80u, 0, 0, 2u, &from, &to, &width);
    CHECK(from == 46u && to == 38u && width == 28u);
    oracles_floating_button_part(80u, 0, 0, 3u, &from, &to, &width);
    CHECK(from == 40u && to == 66u && width == 6u);
    oracles_floating_button_part(80u, 0, 1, 0u, &from, &to, &width);
    CHECK(from == 40u && to == 0u && width == 6u);
    oracles_floating_button_part(72u, 0, 1, 0u, &from, &to, &width);
    CHECK(from == 66u && to == 0u && width == 6u);
    oracles_floating_button_part(72u, 0, 1, 1u, &from, &to, &width);
    CHECK(from == 38u && to == 6u && width == 28u);
    oracles_floating_button_part(72u, 0, 1, 3u, &from, &to, &width);
    CHECK(from == 0u && to == 66u && width == 6u);
    oracles_floating_button_part(72u, 1, 1, 0u, &from, &to, &width);
    CHECK(from == 58u && to == 8u && width == 6u);
    oracles_floating_button_part(80u, 1, 1, 1u, &from, &to, &width);
    CHECK(from == 14u && to == 14u && width == 44u);
    oracles_floating_button_part(80u, 1, 1, 2u, &from, &to, &width);
    CHECK(from == 8u && to == 58u && width == 6u);
    /* Half the game's scale: the near view or Small, where the screen shows the view twice or more; three quarters: Medium
     * from two and a half times, but in the near view, and at half where its whole pixels are Small's (3x to Fill's 3.33x:
     * 2); else the game's */
    const unsigned N = ORACLES_FLOATING_NORMAL, S = ORACLES_FLOATING_SMALL, M = ORACLES_FLOATING_MEDIUM;
    CHECK(oracles_floating_quarters(1, N, 2.0f) == 2u && oracles_floating_quarters(0, S, 2.0f) == 2u && oracles_floating_quarters(1, S, 4.0f) == 2u);
    CHECK(oracles_floating_quarters(0, N, 4.0f) == 4u && oracles_floating_quarters(0, S, 1.5f) == 4u && oracles_floating_quarters(1, N, 1.0f) == 4u);
    CHECK(oracles_floating_quarters(0, M, 2.5f) == 3u && oracles_floating_quarters(0, M, 8.0f) == 3u && oracles_floating_quarters(1, M, 4.0f) == 2u);
    CHECK(oracles_floating_quarters(0, M, 2.49f) == 4u && oracles_floating_quarters(0, M, 2.0f) == 4u && oracles_floating_quarters(1, M, 1.5f) == 4u);
    CHECK(oracles_floating_quarters(0, M, 3.0f) == 2u && oracles_floating_quarters(0, M, 3.2f) == 2u && oracles_floating_quarters(0, M, 2.99f) == 3u);
    CHECK(oracles_floating_quarters(0, M, 8.0f / 3.0f) == 3u && oracles_floating_quarters(0, M, 3.4f) == 3u && oracles_floating_quarters(0, M, 4.0f) == 3u);
    CHECK(oracles_floating_screen_unit(3.0f, oracles_floating_quarters(0, M, 3.0f)) == oracles_floating_screen_unit(3.0f, oracles_floating_quarters(0, S, 3.0f)));
    for (unsigned k = 3u; k <= 8u; k++) {   /* Medium under Normal at every whole scale it draws at, Small's at 3x alone */
        const float m = oracles_floating_screen_unit((float)k, oracles_floating_quarters(0, M, (float)k));
        CHECK(m < (float)k && m >= oracles_floating_screen_unit((float)k, 2u) && (m == oracles_floating_screen_unit((float)k, 2u)) == (k == 3u));
    }
    /* Their layout's surface: twice the view's, or four thirds of it rounded up to an even number */
    CHECK(oracles_floating_layer_side(480u, 2u) == 960u && oracles_floating_layer_side(480u, 4u) == 480u && oracles_floating_layer_side(480u, 3u) == 640u);
    CHECK(oracles_floating_layer_side(270u, 3u) == 360u && oracles_floating_layer_side(160u, 3u) == 214u && oracles_floating_layer_side(213u, 3u) == 284u);
    CHECK(oracles_floating_layer_side(320u, 3u) == 428u && oracles_floating_layer_side(412u, 3u) == 550u && oracles_floating_layer_side(213u, 4u) == 213u);
    /* The whole bar in the middle of Medium 4:3's layer (320 wide) keeps to it */
    OraclesFloatingInput whole;
    OraclesFloatingLayout centred;
    memset(&whole, 0, sizeof whole);
    whole.width = oracles_floating_layer_side(320u, 3u); whole.height = oracles_floating_layer_side(240u, 3u); whole.buttons = 80u; whole.per_row = 7u;
    oracles_floating_layout(&whole, &centred);
    CHECK(centred.count == 1u && centred.panels[0].kind == ORACLES_FLOATING_BAR && centred.panels[0].anchor == ORACLES_FLOATING_CENTRE);
}

/* Medium on the same core in the far view (W x H): at 4x the panels laid out on four thirds of the surface, each the
 * size in the layer's pixels that Normal's has in the surface's, the money 6 from the layer's right; shown at 4x
 * (oracles_enhanced_view_fold_floating_at), each pixel of theirs three of the screen's, the money 18 from its right
 * edge; at the game's scale each pixel of the picture the layer's under it by their areas, a line of the layer one
 * pixel wide three quarters of one there; from 2.5x on, not under; at 3x Small's layer and pixels, its unit 2 as
 * Small's; in the near view at half, as Near draws them. */
static void medium(OraclesEnhancedView *v, const OraclesEnhancedBar *bar, const uint32_t *image, uint32_t W, uint32_t H)
{
    uint32_t normal[ORACLES_ENHANCED_FLOATING_PANELS][4], rects[ORACLES_ENHANCED_FLOATING_PANELS][4], layer_w = 0, layer_h = 0;
    unsigned count = 0;
    oracles_enhanced_view_set_floating_screen(v, 4.0f);
    oracles_enhanced_view_set_floating_look(v, 0u, 80u, ORACLES_FLOATING_NORMAL, 0u);
    ev_floating_draw_bar(v, bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
    CHECK(oracles_enhanced_view_floating_quarters(v) == 4u && oracles_enhanced_view_floating_panels(v, normal) == 8u);
    oracles_enhanced_view_set_floating_look(v, 0u, 80u, ORACLES_FLOATING_MEDIUM, 0u);
    ev_floating_draw_bar(v, bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
    const uint32_t *layer = oracles_enhanced_view_floating_layer(v, rects, &count);
    oracles_enhanced_view_floating_layer_size(v, &layer_w, &layer_h);
    CHECK(oracles_enhanced_view_floating_quarters(v) == 3u && layer != NULL && count == 8u && layer_w == W * 4u / 3u && layer_h == H * 4u / 3u);
    for (unsigned i = 0; i < count; i++) CHECK(rects[i][2] == normal[i][2] && rects[i][3] == normal[i][3]);
    CHECK(rects[1][0] + rects[1][2] == layer_w - 6u && rects[1][1] == 6u && rects[1][2] == 28u);
    uint32_t *surface = (uint32_t *)oracles_enhanced_view_surface(v), *out = malloc((size_t)16u * W * H * sizeof *out);
    CHECK(out != NULL);
    if (out) {
        memset(surface, 0, (size_t)W * H * sizeof *surface);
        oracles_enhanced_view_fold_floating_at(v, surface, out, 4u);
        const uint32_t *row = out + (size_t)(18u + 30u) * 4u * W, right = 4u * W - 18u, left = right - 28u * 3u;
        CHECK(row[left - 1u] == 0u && row[left] != 0u && row[right - 1u] != 0u && row[right] == 0u);
        CHECK(row[left] == row[left + 2u] && row[left + 3u] != row[left + 2u] && row[left + 3u] == row[left + 5u]);   /* the edge's pixel three wide */
        uint8_t anchors[ORACLES_ENHANCED_FLOATING_PANELS];
        CHECK(oracles_enhanced_view_floating_anchors(v, anchors) == count && anchors[1] == ORACLES_FLOATING_RIGHT);
        uint32_t *writable = (uint32_t *)layer;
        for (uint32_t y = 0; y < rects[1][3]; y++)
            for (uint32_t x = 0; x < rects[1][2]; x++) writable[(size_t)(rects[1][1] + y) * layer_w + rects[1][0] + x] = x == 5u ? 0xffffffffu : 0u;
        oracles_enhanced_view_fold_floating_at(v, surface, out, 1u);
        const int32_t money[4] = { (int32_t)rects[1][0], (int32_t)rects[1][1], (int32_t)rects[1][2], (int32_t)rects[1][3] };
        float at[4];
        oracles_floating_screen_place(money, anchors[1], layer_w, layer_h, (float)W, (float)H, 0.75f, at);
        for (int32_t y = (int32_t)at[1] + 2; y < (int32_t)(at[1] + at[3]) - 2; y++) {
            unsigned red = 0;
            for (int32_t x = (int32_t)at[0]; x < (int32_t)(at[0] + at[2]) + 1; x++) red += out[(size_t)y * W + (size_t)x] & 0xffu;
            CHECK(red >= 189u && red <= 193u);
        }
        free(out);
    }
    uint32_t small_rects[ORACLES_ENHANCED_FLOATING_PANELS][4], small_w = 0, small_h = 0;
    unsigned small_count = 0;
    oracles_enhanced_view_set_floating_screen(v, 3.0f);
    oracles_enhanced_view_set_floating_look(v, 0u, 80u, ORACLES_FLOATING_SMALL, 0u);
    ev_floating_draw_bar(v, bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
    const uint32_t *small_layer = oracles_enhanced_view_floating_layer(v, small_rects, &small_count);
    oracles_enhanced_view_floating_layer_size(v, &small_w, &small_h);
    uint32_t *small_copy = small_layer ? malloc((size_t)small_w * small_h * sizeof *small_copy) : NULL;
    CHECK(small_copy != NULL && oracles_enhanced_view_floating_quarters(v) == 2u && small_w == 2u * W && small_h == 2u * H);
    if (small_copy) memcpy(small_copy, small_layer, (size_t)small_w * small_h * sizeof *small_copy);
    oracles_enhanced_view_set_floating_look(v, 0u, 80u, ORACLES_FLOATING_MEDIUM, 0u);
    ev_floating_draw_bar(v, bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
    layer = oracles_enhanced_view_floating_layer(v, rects, &count);
    oracles_enhanced_view_floating_layer_size(v, &layer_w, &layer_h);
    CHECK(oracles_enhanced_view_floating_quarters(v) == 2u && layer_w == small_w && layer_h == small_h && count == small_count);
    CHECK(!memcmp(rects, small_rects, small_count * sizeof *rects) && small_copy && layer && !memcmp(layer, small_copy, (size_t)small_w * small_h * sizeof *small_copy));
    CHECK(oracles_floating_screen_unit(3.0f, oracles_enhanced_view_floating_quarters(v)) == 2.0f);
    free(small_copy);
    oracles_enhanced_view_set_floating_screen(v, 2.4f);
    ev_floating_draw_bar(v, bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
    CHECK(oracles_enhanced_view_floating_quarters(v) == 4u && oracles_enhanced_view_floating_panels(v, rects) == 8u && !memcmp(rects, normal, 8u * sizeof *normal));
    oracles_enhanced_view_set_floating_screen(v, 2.5f);
    ev_floating_draw_bar(v, bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
    CHECK(oracles_enhanced_view_floating_quarters(v) == 3u);
    oracles_enhanced_view_set_size(v, oracles_enhanced_view_size(ORACLES_ENHANCED_NEAR, ORACLES_ENHANCED_16_9));
    oracles_enhanced_view_set_floating_screen(v, 4.0f);
    ev_floating_draw_bar(v, bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
    CHECK(oracles_enhanced_view_floating_quarters(v) == 2u);
    oracles_enhanced_view_set_size(v, oracles_enhanced_view_size(ORACLES_ENHANCED_FAR, ORACLES_ENHANCED_16_9));
    oracles_enhanced_view_set_floating_look(v, 0u, 80u, ORACLES_FLOATING_SMALL, 0u);
}

/* The panels as a composition draws them, on a synthetic Ages core: a bar whose every cell is its background colour,
 * the core's image showing that colour but on B's letter and box and A's (a colour each, where the normal map, the
 * tightened one or Biggoron's sword's put them), so that each part drawn is read off the surface.  B and A alone take one
 * shape, 72 wide, whatever the map, each letter outside, B first in BAYX and A first in ABXY, at the keyboard as with a
 * controller; Biggoron's sword's frame whole, its letters swapped in ABXY; the keyboard's block keeps its places; the
 * panels' ground at 60, 80 and 100 percent; Small's layer at half the game's scale in the far view where the screen
 * shows it twice or more, not under; Medium's (medium); the right corner. */
static void drawn(void)
{
    const size_t size = 1024u * 1024u;
    uint8_t *rom = calloc(size, 1);
    CHECK(rom != NULL);
    if (!rom) return;
    memcpy(rom + 0x134, "SYNTHETIC", 9);
    rom[0x143] = 0xc0; rom[0x147] = 0x1b; rom[0x148] = 0x05; rom[0x149] = 0x02;
    rom[0x100] = 0x00; rom[0x101] = 0xc3; rom[0x102] = 0x50; rom[0x103] = 0x01;
    rom[0x150] = 0x18; rom[0x151] = 0xfe;   /* jr -2 */
    const OraclesRomInfo info = { .game = ORACLES_GAME_AGES, .revision = ORACLES_ROM_REVISION_AGES_US, .known = 1 };
    const OraclesCoreOptions options = { 0, 0, ORACLES_CORE_SAMEBOY, 0 };
    OraclesCore *core = oracles_core_create(rom, size, &options);
    OraclesGuest *guest = core ? oracles_guest_attach(core, oracles_compat_find(&info)) : NULL;
    OraclesEnhancedView *v = guest ? oracles_enhanced_view_start(core, guest, NULL, 0) : NULL;
    CHECK(v != NULL);
    if (v) {
        oracles_enhanced_view_set_size(v, oracles_enhanced_view_size(ORACLES_ENHANCED_FAR, ORACLES_ENHANCED_16_9));
        oracles_enhanced_view_set_hud(v, ORACLES_ENHANCED_HUD_FLOATING);
        oracles_enhanced_view_set_floating_screen(v, 4.0f);
        static uint8_t tiles[64], attributes[64], vram0[0x2000], vram1[0x2000], palettes[64];
        palettes[0] = 0xff; palettes[1] = 0x7f;   /* every cell white */
        const OraclesEnhancedBar bar = { tiles, attributes, vram0, vram1, palettes, 0x91 };
        static uint32_t image[160u * 144u];
        const uint32_t white = oracles_core_convert_rgb555(core, 0x7fffu);
        const uint32_t W = oracles_enhanced_view_width(v), H = oracles_enhanced_view_height(v);
        uint32_t rects[ORACLES_ENHANCED_FLOATING_PANELS][4], keys[ORACLES_ENHANCED_FLOATING_PANELS][4];
#define BL 0xffff0000u
#define BB 0xff00ff00u
#define AL 0xff0000ffu
#define AB 0xffffff00u
#define SW 0xff00ffffu
        /* Each map's parts in the bar, from, to (excluded) and colour: the normal map "B[ ]  A[ ]" over 80, the tightened
         * one "B[ ]  [ ]A" over 72, Biggoron's sword's "B[ sword ]A" from 8 to 63. */
        static const struct { OraclesEnhancedBarLayout map; unsigned hearts, parts[4][3]; } maps[] = {
            { ORACLES_ENHANCED_BAR_NORMAL, 3u, { { 0, 6, BL }, { 6, 34, BB }, { 40, 46, AL }, { 46, 74, AB } } },
            { ORACLES_ENHANCED_BAR_TIGHT, 15u, { { 0, 6, BL }, { 6, 34, BB }, { 38, 66, AB }, { 66, 72, AL } } },
            { ORACLES_ENHANCED_BAR_BIGGORON, 3u, { { 8, 14, BL }, { 14, 58, SW }, { 58, 64, AL }, { 0, 0, 0 } } },
        };
        /* Read in the panel, each part's first and last columns: "B[ ]  [ ]A" in BAYX, "A[ ]  [ ]B" in ABXY; the sword's "B[ ]A" or
         * "A[ ]B"; and columns where no part stands. */
        static const uint32_t items[2][8][2] = {
            { { 0, BL }, { 5, BL }, { 6, BB }, { 33, BB }, { 38, AB }, { 65, AB }, { 66, AL }, { 71, AL } },
            { { 0, AL }, { 5, AL }, { 6, AB }, { 33, AB }, { 38, BB }, { 65, BB }, { 66, BL }, { 71, BL } },
        };
        static const uint32_t sword[2][6][2] = {
            { { 8, BL }, { 13, BL }, { 14, SW }, { 57, SW }, { 58, AL }, { 63, AL } }, { { 8, AL }, { 13, AL }, { 14, SW }, { 57, SW }, { 58, BL }, { 63, BL } },
        };
        static const unsigned items_empty[] = { 34u, 37u }, sword_empty[] = { 7u, 64u };
        for (unsigned m = 0; m < sizeof maps / sizeof maps[0]; m++) {
            for (unsigned i = 0; i < 160u * 144u; i++) {
                const unsigned x = i % 160u;
                image[i] = white;
                for (unsigned k = 0; k < 4u && i < 16u * 160u; k++)
                    if (x >= maps[m].parts[k][0] && x < maps[m].parts[k][1]) image[i] = maps[m].parts[k][2];
            }
            const int biggoron = maps[m].map == ORACLES_ENHANCED_BAR_BIGGORON;
            for (unsigned layout = 0; layout < 2u; layout++)
                for (int keyboard = 0; keyboard < 2; keyboard++) {
                    oracles_enhanced_view_set_floating_look(v, layout, 80u, 0u, 0u);
                    ev_floating_draw_bar(v, &bar, image, maps[m].map, maps[m].hearts, 0, keyboard);
                    CHECK(oracles_enhanced_view_floating_panels(v, rects) == 3u && rects[2][0] == 6u && rects[2][1] == H - 6u - 20u && rects[2][2] == 76u);
                    const uint32_t *surface = oracles_enhanced_view_surface(v), *row = surface + (size_t)(rects[2][1] + 2u + 4u) * W + rects[2][0] + 2u;
                    if (biggoron) {
                        for (unsigned k = 0; k < 6u; k++) CHECK(row[sword[layout][k][0]] == sword[layout][k][1]);
                        for (unsigned k = 0; k < 2u; k++) CHECK(row[sword_empty[k]] != BL && row[sword_empty[k]] != AL && row[sword_empty[k]] != SW);
                    } else {
                        for (unsigned k = 0; k < 8u; k++) CHECK(row[items[layout][k][0]] == items[layout][k][1]);
                        for (unsigned k = 0; k < 2u; k++) CHECK(row[items_empty[k]] != BB && row[items_empty[k]] != AB && row[items_empty[k]] != BL && row[items_empty[k]] != AL);
                    }
                }
        }
#undef BL
#undef BB
#undef AL
#undef AB
#undef SW
        /* The keyboard's block: the same places in ABXY as in BAYX. */
        oracles_enhanced_view_set_floating_look(v, 0u, 80u, 0u, 0u);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 1);
        CHECK(oracles_enhanced_view_floating_panels(v, keys) == 8u);
        oracles_enhanced_view_set_floating_look(v, 1u, 80u, 0u, 0u);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 1);
        CHECK(oracles_enhanced_view_floating_panels(v, rects) == 8u && !memcmp(rects, keys, 8u * sizeof *keys));
        /* The ground over the surface's black: the panel's white at its opacity, a pixel inside its edge and the bar's. */
        static const unsigned opacities[3] = { 60u, 80u, 100u }, channels[3] = { 153u, 204u, 255u };
        for (unsigned o = 0; o < 3u; o++) {
            oracles_enhanced_view_set_floating_look(v, 0u, opacities[o], 0u, 0u);
            memset((uint32_t *)oracles_enhanced_view_surface(v), 0, (size_t)W * H * sizeof(uint32_t));
            ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 0, 0);
            oracles_enhanced_view_floating_panels(v, rects);
            const uint32_t pixel = oracles_enhanced_view_surface(v)[(size_t)(rects[2][1] + 1u) * W + rects[2][0] + 10u];
            CHECK(((pixel >> 16) & 0xffu) == (((white >> 16) & 0xffu) * channels[o] + 127u) / 255u);
        }
        /* Small: the panels at half the game's scale in the far view, laid out on twice its surface, at 4x; at 1.5x not. */
        oracles_enhanced_view_set_floating_look(v, 0u, 80u, 1u, 0u);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
        CHECK(oracles_enhanced_view_floating_quarters(v) == 2u);
        uint8_t anchors[ORACLES_ENHANCED_FLOATING_PANELS];
        unsigned drawn_count = 0;
        uint32_t layer_w = 0, layer_h = 0;
        CHECK(oracles_enhanced_view_floating_layer(v, rects, &drawn_count) != NULL && drawn_count == 8u && oracles_enhanced_view_floating_anchors(v, anchors) == 8u);
        oracles_enhanced_view_floating_layer_size(v, &layer_w, &layer_h);
        CHECK(layer_w == 2u * W && layer_h == 2u * H);
        CHECK(rects[1][0] + rects[1][2] == 2u * W - 6u);   /* the money, 6 from the right of the twice-as-large layout */
        oracles_enhanced_view_set_floating_screen(v, 1.5f);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
        CHECK(oracles_enhanced_view_floating_quarters(v) == 4u && oracles_enhanced_view_floating_panels(v, rects) == 8u);
        medium(v, &bar, image, W, H);
        /* The right corner: B and A, then the pad, 6 from the right edge, as they are. */
        oracles_enhanced_view_set_floating_screen(v, 4.0f);
        oracles_enhanced_view_set_floating_look(v, 0u, 80u, 0u, 1u);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 0, 0);
        CHECK(oracles_enhanced_view_floating_panels(v, rects) == 3u && rects[2][0] == W - 6u - 76u);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
        CHECK(oracles_enhanced_view_floating_panels(v, rects) == 8u && rects[2][0] == W - 6u - 107u + 37u && rects[5][0] == W - 6u - 33u);
        /* The turbo's mark: a panel of theirs at the top's middle, 6 down, its two triangles in the dark ink on the panel's
         * ground; with Small in their layer, at the middle of the twice-as-large layout, its rect the ninth handed over. */
        const uint32_t mx = (W - ORACLES_FLOATING_TURBO_W) / 2u, my = 6u;
        oracles_enhanced_view_set_floating_look(v, 0u, 100u, 0u, 0u);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 0, 0);
        oracles_enhanced_view_set_turbo_mark(v, 2u);
        ev_draw_turbo(v, 1);
        const uint32_t *marked = oracles_enhanced_view_surface(v);
        CHECK(marked[(size_t)(my + 5u) * W + mx + 4u] == ORACLES_FLOATING_TURBO_INK && marked[(size_t)(my + 5u) * W + mx + 15u] == ORACLES_FLOATING_TURBO_INK);
        CHECK(marked[(size_t)(my + 2u) * W + mx + 4u] == ORACLES_FLOATING_TURBO_INK && marked[(size_t)(my + 2u) * W + mx + 5u] != ORACLES_FLOATING_TURBO_INK);
        CHECK(((marked[(size_t)(my + 5u) * W + mx + 2u] >> 16) & 0xffu) == ((white >> 16) & 0xffu));   /* the panel's white, at 100 % */
        /* Lifted (the pause's picture, the last one kept): the surface as the panels left it. */
        CHECK(oracles_enhanced_view_lift_turbo_mark(v) && marked[(size_t)(my + 5u) * W + mx + 4u] != ORACLES_FLOATING_TURBO_INK);
        CHECK(!oracles_enhanced_view_lift_turbo_mark(v));
        /* x4: three triangles on a panel 6 wider, still at the middle; lifted whole. */
        const uint32_t mx4 = (W - 25u) / 2u;
        oracles_enhanced_view_set_turbo_mark(v, 4u);
        ev_draw_turbo(v, 1);
        CHECK(marked[(size_t)(my + 5u) * W + mx4 + 4u] == ORACLES_FLOATING_TURBO_INK && marked[(size_t)(my + 5u) * W + mx4 + 21u] == ORACLES_FLOATING_TURBO_INK);
        CHECK(marked[(size_t)(my + 5u) * W + mx4 + 22u] != ORACLES_FLOATING_TURBO_INK);
        CHECK(oracles_enhanced_view_lift_turbo_mark(v) && marked[(size_t)(my + 5u) * W + mx4 + 21u] != ORACLES_FLOATING_TURBO_INK);
        oracles_enhanced_view_set_turbo_mark(v, 2u);
        oracles_enhanced_view_set_floating_look(v, 0u, 80u, 1u, 0u);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
        ev_draw_turbo(v, 1);
        CHECK(oracles_enhanced_view_floating_layer(v, rects, &drawn_count) != NULL && drawn_count == 9u && oracles_enhanced_view_floating_anchors(v, anchors) == 9u);
        CHECK(rects[8][0] == (2u * W - ORACLES_FLOATING_TURBO_W) / 2u && rects[8][1] == 6u && rects[8][2] == ORACLES_FLOATING_TURBO_W && rects[8][3] == ORACLES_FLOATING_TURBO_H);
        CHECK(anchors[8] == ORACLES_FLOATING_CENTRE);
        CHECK(oracles_enhanced_view_lift_turbo_mark(v) && oracles_enhanced_view_floating_layer(v, rects, &drawn_count) != NULL && drawn_count == 8u);
        oracles_enhanced_view_set_turbo_mark(v, 0u);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
        ev_draw_turbo(v, 1);
        CHECK(oracles_enhanced_view_floating_layer(v, rects, &drawn_count) != NULL && drawn_count == 8u);
        /* The pause's picture: the panels in their layer emptied, none drawn while hidden; drawn again once shown. */
        CHECK(oracles_enhanced_view_hide_floating(v, 1) && oracles_enhanced_view_floating_layer(v, rects, &drawn_count) == NULL);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
        CHECK(oracles_enhanced_view_floating_layer(v, rects, &drawn_count) == NULL && oracles_enhanced_view_floating_panels(v, rects) == 0u);
        CHECK(!oracles_enhanced_view_hide_floating(v, 1));
        oracles_enhanced_view_hide_floating(v, 0);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 1, 0);
        CHECK(oracles_enhanced_view_floating_layer(v, rects, &drawn_count) != NULL && drawn_count == 8u);
        /* In the surface: taken off it, the surface as it was under them (here the neutral panels an earlier draw left,
         * the band not composed again between two draws); drawn again over it once shown. */
        oracles_enhanced_view_set_floating_look(v, 0u, 100u, 0u, 0u);
        oracles_enhanced_view_set_floating_neutral(v, 1);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 0, 0);
        oracles_enhanced_view_set_floating_neutral(v, 0);
        CHECK(oracles_enhanced_view_floating_panels(v, rects) == 3u);
        const size_t inner = (size_t)(rects[0][1] + 3u) * W + rects[0][0] + 3u;
        const uint32_t world_pixel = marked[inner];
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 0, 0);
        const uint32_t panel_pixel = marked[inner];
        CHECK(panel_pixel != world_pixel);
        CHECK(oracles_enhanced_view_hide_floating(v, 1) && marked[inner] == world_pixel && oracles_enhanced_view_floating_panels(v, rects) == 0u);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 0, 0);
        CHECK(marked[inner] == world_pixel && !oracles_enhanced_view_hide_floating(v, 1));
        oracles_enhanced_view_hide_floating(v, 0);
        ev_floating_draw_bar(v, &bar, image, ORACLES_ENHANCED_BAR_NORMAL, 3u, 0, 0);
        CHECK(marked[inner] == panel_pixel);
        oracles_enhanced_view_stop(v);
    }
    if (guest) oracles_guest_detach(guest);
    oracles_core_destroy(core);
    free(rom);
}

/* The turbo's mark under a status bar, on a frame without the view: two triangles of 6 x 7 in the light ink at x2,
 * three on a ground 6 wider at x4, the dark ground at 60 % over the frame within its corners of 2, the frame's pixels
 * outside them untouched. */
static void turbo_mark(void)
{
    unsigned ink = 0, ink4 = 0;
    for (unsigned y = 0; y < ORACLES_FLOATING_TURBO_H; y++)
        for (unsigned x = 0; x < ORACLES_FLOATING_TURBO_W_MAX; x++) {
            ink += (unsigned)oracles_floating_turbo_ink(2u, x, y);
            ink4 += (unsigned)oracles_floating_turbo_ink(4u, x, y);
        }
    CHECK(ink == 2u * (1u + 3u + 5u + 6u + 5u + 3u + 1u) && ink4 == 3u * (1u + 3u + 5u + 6u + 5u + 3u + 1u));
    CHECK(oracles_floating_turbo_width(2u) == ORACLES_FLOATING_TURBO_W && oracles_floating_turbo_width(4u) == ORACLES_FLOATING_TURBO_W_MAX);
    CHECK(oracles_floating_turbo_width(0u) == ORACLES_FLOATING_TURBO_W && oracles_floating_turbo_triangles(4u) == 3u);
    CHECK(oracles_floating_turbo_ink(2u, 4u, 2u) && oracles_floating_turbo_ink(2u, 9u, 5u) && !oracles_floating_turbo_ink(2u, 9u, 4u) && oracles_floating_turbo_ink(2u, 15u, 5u));
    CHECK(!oracles_floating_turbo_ink(2u, 16u, 5u) && oracles_floating_turbo_ink(4u, 16u, 5u) && oracles_floating_turbo_ink(4u, 21u, 5u) && !oracles_floating_turbo_ink(4u, 22u, 5u));
    static uint32_t frame[160u * 144u];
    for (unsigned i = 0; i < 160u * 144u; i++) frame[i] = 0xffffffffu;
    oracles_floating_turbo_draw_dark(frame, 160u, 144u, 160u, 70, 50, 4u);
    CHECK(frame[55u * 160u + 74u] == ORACLES_FLOATING_TURBO_LIGHT && frame[55u * 160u + 91u] == ORACLES_FLOATING_TURBO_LIGHT);
    CHECK(frame[55u * 160u + 93u] == 0xff69696bu && frame[55u * 160u + 95u] == 0xffffffffu);
    oracles_floating_turbo_draw_dark(frame, 160u, 144u, 160u, 70, 20, 2u);
    CHECK(frame[25u * 160u + 74u] == ORACLES_FLOATING_TURBO_LIGHT && frame[25u * 160u + 80u] == ORACLES_FLOATING_TURBO_LIGHT);
    CHECK(frame[20u * 160u + 70u] == 0xffffffffu && frame[19u * 160u + 79u] == 0xffffffffu && frame[31u * 160u + 79u] == 0xffffffffu);
    CHECK(frame[25u * 160u + 71u] == 0xff69696bu);   /* white under 154 of 256 of 06 06 09 */
    oracles_floating_turbo_draw_dark(frame, 160u, 144u, 160u, 150, 140, 2u);   /* cut at the frame's edges */
    CHECK(frame[143u * 160u + 159u] != 0xffffffffu);
}

int main(void)
{
    geometry();
    layouts();
    drawn();
    looks();
    composed(256u, 144u);
    composed(213u, 160u);
    composed(384u, 216u);
    composed(480u, 360u);
    dark();
    turbo_mark();
    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("test_hud_floating: ok\n");
    return 0;
}
