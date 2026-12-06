#include "view_internal.h"

typedef struct edge_sprite { uint8_t y, x, tile, attr; } edge_sprite;

/* Link's sprite is two 8x16 columns, one OAM entry each, on the same line,
 * 8 px apart, drawn from his own graphics, which the game copies to tiles
 * $70-$73 of VRAM bank 1 (loadLinkAndCompanionAnimationFrame queues them
 * to $8701, the low byte the bank; attribute bit 3): tiles t and t+2
 * (the flipped pose swaps them) walking and swimming across, one tile twice,
 * the second flipped, swimming up or down (his pose's block of sprite data,
 * object_sprites.h, says which).  In the water the game draws him lower, up
 * to 6 px.  Past the edge of the game's screen the game writes no entry for
 * the outer column: during a scrolling transition, when exactly one column
 * stands at Link's place, the other is rebuilt from it, so that the
 * continuous transitions can walk or swim him past the edge
 * without cutting him in two. */
/* Link swimming, or on Ages' sea floor. */
static int link_in_water(OraclesEnhancedView *v)
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    return oracles_guest_read8(v->guest, t->link_swimming_state) || (oracles_guest_read8(v->guest, t->tileset_flags) & ORACLES_TILESETFLAG_UNDERWATER);
}

/* Link's place in the window the frame on screen was drawn with, a byte each way.  At a scroll's end, and at the frame
 * that chains two scrolls, his coordinates are the room entered's already, the camera the frame was drawn with still
 * the room left's: his place in that window is taken in the world. */
static void link_place_drawn(const OraclesEnhancedView *v, const uint8_t *link, unsigned *ax, unsigned *ay)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    const int world = ob->scroll_chained || ob->window_other_room;
    *ax = (unsigned)(world ? ob->world.link_x - ob->window_left : link[ORACLES_OBJ_XH] - ob->drawn_camera_x) & 0xffu;
    *ay = (unsigned)(world ? ob->world.link_y - ob->window_top : link[ORACLES_OBJ_YH] - ob->drawn_camera_y) & 0xffu;
}

/* Whether an OAM entry stands at Link's place: his left column (0) or his
 * right one (1), else -1.  The OAM lags Link's position by the moves of up
 * to two logic frames (the game's own and the policy's), two pixels either
 * way on the routes measured: each column is taken 4 px either side of its
 * place, the two windows meeting half-way. */
static int link_column(const OraclesEnhancedView *v, const edge_sprite *e)
{
    const uint8_t *link = oracles_guest_object(v->guest, 0, 0);
    if (!link || (e->tile & 0xfcu) != ORACLES_LINK_TILES || !(e->attr & ORACLES_OAM_ATTR_VRAM_BANK1)) return -1;
    unsigned ax = 0, ay = 0;
    link_place_drawn(v, link, &ax, &ay);
    ay = (ay + 24u) & 0xffu;
    const int dy = (int8_t)(uint8_t)(e->y - ay), dx = (int8_t)(uint8_t)(e->x - ax);
    if (dy < -2 || dy > 2 + (int)ORACLES_LINK_SWIM_LOWER) return -1;
    if (dx >= -4 && dx <= 3) return 0;
    if (dx >= 4 && dx <= 11) return 1;
    return -1;
}

/* His left column at x 0 standing at its very place, Link on the room's first pixel column (as far as two pixels on, the
 * OAM a frame or two behind him), never a column pushed there from further left. */
static int link_at_left_line(const OraclesEnhancedView *v, const edge_sprite *e)
{
    const uint8_t *link = oracles_guest_object(v->guest, 0, 0);
    if (!link || e->x != 0u || link_column(v, e) != 0) return 0;
    unsigned ax = 0, ay = 0;
    link_place_drawn(v, link, &ax, &ay);
    return ax <= 2u;
}

/* His left column at x 0 at its place by his place in the world, the frame's window's there, Link on the room's left line
 * (link_at_left_line's measure, whatever camera the frame was drawn with): the check of a column left out there. */
static int link_line_column(const OraclesEnhancedView *v, const edge_sprite *e)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    if (e->x != 0u || (e->tile & 0xfcu) != ORACLES_LINK_TILES || !(e->attr & ORACLES_OAM_ATTR_VRAM_BANK1) || ob->link_warping) return 0;
    const unsigned ax = (unsigned)(ob->world.link_x - ob->window_left) & 0xffu, ay = (unsigned)(ob->world.link_y - ob->window_top + 24) & 0xffu;
    const int dy = (int8_t)(uint8_t)(e->y - ay);
    return ax <= 2u && dy >= -2 && dy <= 2 + (int)ORACLES_LINK_SWIM_LOWER;
}

/* In the water, his left column at x 0 with his right one at x 8 on its line: Link just past the window's left edge
 * where the frame's camera is not yet the one his coordinates are in (the first frame after a scroll, his coordinates
 * the room's own and the camera still the scroll's); a column pushed there from further left has its twin short of 8. */
static int link_left_of_window(OraclesEnhancedView *v, const uint8_t *oam, const edge_sprite *e)
{
    if (e->x != 0u || (e->tile & 0xfcu) != ORACLES_LINK_TILES || !(e->attr & ORACLES_OAM_ATTR_VRAM_BANK1) || !link_in_water(v)) return 0;
    for (unsigned i = 0; i < 40u; i++)
        if (oam[i * 4] == e->y && oam[i * 4 + 1] == 8u && (oam[i * 4 + 2] & 0xfcu) == ORACLES_LINK_TILES && (oam[i * 4 + 3] & ORACLES_OAM_ATTR_VRAM_BANK1)) return 1;
    return 0;
}

int ev_link_column(const OraclesEnhancedView *v, const uint8_t entry[4])
{
    const edge_sprite e = { entry[0], entry[1], entry[2], entry[3] };
    return link_column(v, &e);
}

/* Whether Link's pose is one tile twice, flipped (swimming up or down). */
static int link_pose_mirrored(OraclesEnhancedView *v)
{
    const uint8_t *link = oracles_guest_object(v->guest, 0, 0);
    if (!link || !v->rom) return 0;
    OraclesObjectSprite sprites[ORACLES_OBJECT_SPRITES_MAX];
    const int built = oracles_object_sprites_build(v->guest, link, v->rom, v->rom_size, sprites, ORACLES_OBJECT_SPRITES_MAX);
    int own[2], n = 0;
    for (int i = 0; i < built && n < 2; i++) if (sprites[i].effect == ORACLES_SPRITE_OWN) own[n++] = i;
    return n == 2 && sprites[own[0]].tile == sprites[own[1]].tile;
}

static unsigned rebuild_link_column(OraclesEnhancedView *v, edge_sprite *entries, unsigned count)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    if (!ob->in_scroll && !ob->scroll_chained) return count;
    int found = -1, found_left = 0, others = 0;
    for (unsigned i = 0; i < count; i++) {
        const int column = link_column(v, &entries[i]);
        if (column < 0) continue;
        if (found >= 0) others++; else { found = (int)i; found_left = column == 0; }
    }
    if (found < 0 || others) return count;   /* none, or both columns there: nothing to rebuild */
    const edge_sprite *e = &entries[found];
    const int flipped = (e->attr & 0x20u) != 0;
    edge_sprite twin = *e;
    twin.x = (uint8_t)(found_left ? e->x + 8u : e->x - 8u);
    if (link_pose_mirrored(v)) twin.attr = (uint8_t)(e->attr ^ 0x20u);
    else twin.tile = (uint8_t)(found_left ? (flipped ? e->tile - 2 : e->tile + 2) : (flipped ? e->tile + 2 : e->tile - 2));
    entries[count] = twin;
    return count + 1u;
}

enum { ROWS_BELOW_BAR, ROWS_ALL, ROWS_UNDER_BAR };

/* Whether source `b`'s background at its pixel (bx, by) hides a sprite's pixel of attribute `attr`. */
static int source_hides(const band_background *b, int32_t bx, int32_t by, uint8_t attr)
{
    if (!b->drawn || !(b->regs.lcdc & 0x01u)) return 0;
    /* A large room's lower lines were drawn in a second pass, its SCY 128 further on, at the same lines of the frame. */
    const unsigned pass = (unsigned)by / ORACLES_ENHANCED_AREA_HEIGHT;
    OraclesPpuRegs r = b->regs;
    r.scy = (uint8_t)(r.scy + pass * ORACLES_ENHANCED_AREA_HEIGHT);
    const unsigned ly = ORACLES_ENHANCED_HUD_HEIGHT + (unsigned)by - pass * ORACLES_ENHANCED_AREA_HEIGHT;
    return oracles_ppu_hides_object(r.lcdc, oracles_ppu_background_at(&b->maps, &r, (unsigned)bx, ly), attr);
}

/* Whether what the band shows at world pixel (x, y) hides a sprite's pixel of attribute `attr` there, as the LCD
 * would: the core's window from the live VRAM (window_background), elsewhere the source the composition drew on top,
 * from its own map (a bridge's edge, an arch at a room's border).  A source without a map (a room kept dark, a large
 * room's older capture) hides nothing. */
int ev_background_hides(const OraclesEnhancedView *v, int32_t x, int32_t y, uint8_t attr)
{
    const band_background *w = &v->window_background;
    if (x >= w->left && x < w->left + (int32_t)w->width && y >= w->top && y < w->top + (int32_t)w->height) return source_hides(w, x - w->left, y - w->top, attr);
    for (unsigned n = 0; n < v->background_count; n++) {
        const band_background *b = &v->backgrounds[n];
        const int32_t bx = x - b->left, by = y - b->top;
        if (b->absent || bx < 0 || bx >= (int32_t)b->width || by < 0 || by >= (int32_t)b->height) continue;
        return source_hides(b, bx, by, attr);
    }
    return 0;
}

/* One sprite's pixels outside the core's window, drawn into the world band
 * at their place, with the sprite's palette and flips: the part inside the
 * window is already in the core's image.  `sx`, `sy`: its top left in the
 * game area.  The lines above the game area, under the status bar, are drawn
 * for ROWS_ALL, alone for ROWS_UNDER_BAR, not for ROWS_BELOW_BAR.  `made`: 1
 * for Link's built without the OAM, handed to the sub-pixel camera's layer; 2
 * the same, inside the window too, where the core's image has none of him. */
static void draw_sprite_outside(OraclesEnhancedView *v, int sx, int sy, uint8_t tile, uint8_t attr, unsigned height, int rows,
                                int32_t camera_x, int32_t camera_y, int made)
{
    const uint8_t *palettes = oracles_guest_obj_palettes(v->guest);
    const uint8_t *vram0 = oracles_guest_vram(v->guest, 0), *vram1 = oracles_guest_vram(v->guest, 1);
    if (!palettes || !vram0 || !vram1) return;
    const OraclesEnhancedObservation *ob = &v->observation;
    const uint8_t *bank = (attr & 0x08u) ? vram1 : vram0;
    const uint8_t *palette = palettes + (attr & 0x07u) * 8u;
    for (unsigned row = 0; row < height; row++) {
        const int gy = sy + (int)row;
        if (gy < 0 ? rows == ROWS_BELOW_BAR : rows == ROWS_UNDER_BAR) continue;
        const int inside_y = gy >= 0 && gy < (int)ORACLES_ENHANCED_AREA_HEIGHT;
        const unsigned line = (attr & 0x40u) ? height - 1u - row : row;
        const unsigned t = height == 16u ? ((tile & 0xfeu) + (line >> 3)) : tile;
        const uint8_t lo = bank[t * 16u + (line & 7u) * 2u], hi = bank[t * 16u + (line & 7u) * 2u + 1u];
        for (unsigned col = 0; col < 8; col++) {
            const int gx = sx + (int)col;
            if (made < 2 && inside_y && gx >= 0 && gx < (int)ORACLES_ENHANCED_CORE_WIDTH) continue;     /* inside the window: the core drew it */
            const unsigned bit = (attr & 0x20u) ? col : 7u - col;
            const unsigned colour = ((lo >> bit) & 1u) | (((hi >> bit) & 1u) << 1);
            if (!colour) continue;
            /* A ripple moves the room under the sprite, not the sprite: it keeps its place on the screen. */
            const int32_t py = ob->window_top + gy - camera_y;
            const int32_t px = ob->window_left + gx - camera_x;
            if (px < 0 || px >= (int32_t)v->size.width || py < 0 || py >= (int32_t)v->band_height) continue;
            if (ev_background_hides(v, ob->window_left + gx, ob->window_top + gy, attr)) { v->sprite_hidden_pixels++; continue; }
            const uint16_t rgb = (uint16_t)(palette[colour * 2u] | (palette[colour * 2u + 1u] << 8));
            uint32_t *pixel = ev_band_pixel(v, (unsigned)px, (unsigned)py);
            if (made) ev_subpixel_made(v, px, py, *pixel, v->colours[rgb & 0x7fffu]);   /* his, which the OAM does not hold */
            if (made == 2) v->link_chained_pixels++;
            *pixel = v->colours[rgb & 0x7fffu];
        }
    }
}

unsigned oracles_enhanced_view_link_unshown_frames(const OraclesEnhancedView *v) { return v->link_unshown_frames; }
unsigned oracles_enhanced_view_link_built_frames(const OraclesEnhancedView *v) { return v->link_built_frames; }
void oracles_enhanced_view_link_chained_frames(const OraclesEnhancedView *v, unsigned *built, unsigned *unshown)
{
    *built = v->link_chained_frames; *unshown = v->link_chained_unshown;
}
void oracles_enhanced_view_sprite_hidden(const OraclesEnhancedView *v, unsigned *pixels, unsigned *frames)
{
    *pixels = v->sprite_hidden_pixels; *frames = v->sprite_hidden_frames;
}
unsigned oracles_enhanced_view_link_left_line_frames(const OraclesEnhancedView *v) { return v->link_left_line_frames; }
unsigned oracles_enhanced_view_link_line_dropped_frames(const OraclesEnhancedView *v) { return v->link_line_dropped_frames; }
int oracles_enhanced_view_link_drawn(const OraclesEnhancedView *v, int *x, int *y)
{
    *x = v->link_drawn_x; *y = v->link_drawn_y;
    return v->link_drawn;
}

/* The sprites the game placed beyond the edges of its 160x128 game area:
 * the OAM still holds them (the game culls objects only past the room's
 * edge), the LCD does not show them, or hides them under the status bar.
 * They are drawn into the world band at their place, over the neighbours'
 * terrain, in OAM order (the first entry on top), with the object's palette
 * and flips; the part inside the window is already in the core's image.
 * Link walking past an edge during a continuous transition, an
 * enemy half out of the window, keep their whole sprite. */
void ev_overlay_edge_sprites(OraclesEnhancedView *v, int32_t camera_x, int32_t camera_y)
{
    v->edge_link_made = v->edge_link_built = 0;
    v->link_drawn = 0;
    v->sub_made_count = 0; v->sub_made_lost = 0;
    const uint8_t *oam = oracles_guest_oam(v->guest), *io = oracles_guest_io(v->guest);
    if (!oam || !io || !(io[IO_LCDC] & 0x02u)) return;
    const unsigned height = (io[IO_LCDC] & 0x04u) ? 16u : 8u;
    const OraclesEnhancedObservation *ob = &v->observation;
    edge_sprite entries[41];
    unsigned count = 0;
    int link_present = 0, link_shown = 0, left_line = -1, on_line = 0, line_dropped = 0;
    for (unsigned i = 0; i < 40u; i++) {
        if (oam[i * 4] == 0) continue;
        const edge_sprite probe = { oam[i * 4], oam[i * 4 + 1], oam[i * 4 + 2], oam[i * 4 + 3] };
        const int link_entry = link_column(v, &probe) >= 0;
        /* x 0 is the game's hidden column as much as y 0 or 224: the LCD shows
         * neither, and a column pushed past the left edge lands on 0 whatever
         * its true place; but Link standing on the room's left line (xh 0, the
         * transitions at the line) has his left column's true place at x 0,
         * 8 px left of the window, as has Link in the water with his right
         * column at x 8 (link_left_of_window). */
        const int at_line = oam[i * 4 + 1] == 0 && link_at_left_line(v, &probe);
        if (oam[i * 4 + 1] == 0 && !at_line && !link_left_of_window(v, oam, &probe)) { line_dropped |= link_line_column(v, &probe); continue; }
        if (link_entry) link_present = 1;
        /* His graphics on the LCD, at his place or where an older drawing left them: the core's image shows him. */
        if ((probe.tile & 0xfcu) == ORACLES_LINK_TILES && (probe.attr & ORACLES_OAM_ATTR_VRAM_BANK1) && probe.y < 160u && probe.x < 168u) link_shown = 1;
        /* Past the screen's bottom (160 to 223), or past its top (224 and over, wrapped): Link's alone, which a
         * continuous transition takes there, swimming down or up across the edge (up to 30 px past it). */
        if (oam[i * 4] >= 160u && !link_entry) continue;
        if (v->blurb_mask & (1ull << i)) continue;   /* the area blurb: drawn apart (ev_overlay_area_blurb) */
        if (v->large_objects_entries & (1ull << i)) continue;   /* a large room's object: drawn from its model (ev_overlay_large_objects) */
        /* During a transition, the objects of the two rooms beyond the window
         * belong to the capture of the room entered and to the image of the
         * room left (docs/ARCHITECTURE.md, who draws an object during an entry): only Link and what persists across
         * rooms is drawn from the live OAM there. */
        if (v->neighbour_objects && ob->in_transition && ev_live_entry_is_room_object(v, i)) continue;
        if (oam[i * 4 + 1] == 0) { left_line = (int)count; on_line = at_line; }
        entries[count].y = oam[i * 4]; entries[count].x = oam[i * 4 + 1]; entries[count].tile = oam[i * 4 + 2]; entries[count].attr = oam[i * 4 + 3];
        count++;
    }
    unsigned rebuilt = 41u;   /* the column rebuilt, the last entry, when there is one */
    if (height == 16u) {
        const unsigned found = count;
        count = rebuild_link_column(v, entries, count);
        v->edge_link_made = count != found;
        if (v->edge_link_made) rebuilt = count - 1u;
    }
    for (int i = (int)count - 1; i >= 0; i--) {
        const uint8_t oy = entries[i].y, ox = entries[i].x;
        /* The x byte wraps: past 208 it stands for the left of the window; the y byte past 224, for its top. */
        const int sx = ox >= 208u ? (int)ox - 8 - 256 : (int)ox - 8;
        const int sy = (oy >= 224u ? (int)oy - 256 : (int)oy) - 16 - (int)ORACLES_ENHANCED_HUD_HEIGHT;   /* game-area row of its top line */
        if (link_column(v, &entries[i]) >= 0) {
            link_shown = 1;
            if (!v->link_drawn || sx < v->link_drawn_x) v->link_drawn_x = sx;
            if (!v->link_drawn || sy < v->link_drawn_y) v->link_drawn_y = sy;
            v->link_drawn = 1;
        }
        if (sx >= 0 && sx + 8 <= (int)ORACLES_ENHANCED_CORE_WIDTH && sy >= 0 && sy + (int)height <= (int)ORACLES_ENHANCED_AREA_HEIGHT) continue;   /* wholly inside the window */
        /* The lines under the status bar: the bar's own sprites (the item
         * icons) live there, so only Link's sprite, walking up past the
         * room's top, is drawn into the world above the room. */
        const int link_entry = sy < 0 && link_column(v, &entries[i]) >= 0;
        draw_sprite_outside(v, sx, sy, entries[i].tile, entries[i].attr, height, link_entry ? ROWS_ALL : ROWS_BELOW_BAR, camera_x, camera_y,
                            (unsigned)i == rebuilt || i == left_line);
    }
    v->link_line_dropped_frames += (unsigned)line_dropped;
    if (left_line >= 0) {
        if (on_line) v->link_left_line_frames++;
        /* In the water his layer takes that column too, as it takes a rebuilt one: his halves at one fraction. */
        if (link_in_water(v)) v->edge_link_made = 1;
    }
    /* Further past the screen's edge the game writes none of his sprites (an own sprite only above OAM y $a0 and left
     * of x $a8, object_sprites.h; the OAM on screen holds them hidden at 224), while a continuous transition takes him
     * on, up to 30 px past it (a column at x 0, his last on the left, is the hidden one): in a scroll, when the OAM on
     * screen has nothing of him on the screen nor past it, his sprites are built from his fields and the game's data
     * and drawn at his place, placed by the game's window as it stands less the one the frame on screen was drawn with,
     * both in the world (across a scroll's end the game's camera is the room entered's, the window drawn the room
     * left's), and moved back by his last step: his fields are a logic frame ahead of the frame on screen, which draws
     * him where the OAM would have him (link_step), as it draws his fraction of a pixel and the camera follows him.
     * His position is a byte, which wraps past the room's left or top edge (247 for -9) where the builder, made for
     * large rooms, unwraps only past 248: his place on the screen is taken from -64 to 191, the screen and 30 px around
     * it with his sprite's size.  So too at the frame that chains two scrolls, which counts as the room entered's: the
     * game draws it as a scroll's first, the OAM holding nothing of him, while the window already stands where he is
     * inside it, so that he is drawn there too, the core's image having none of him; and in play, past the window's
     * edge (the frame between two scrolls, where he turned back across the line during the first). */
    const uint8_t *link = oracles_guest_object(v->guest, 0, 0);
    const int32_t at_x = ob->world.link_x - ob->link_step_x - ob->window_left, at_y = ob->world.link_y - ob->link_step_y - ob->window_top;
    const int outside = at_x < 0 || at_x >= (int32_t)ORACLES_ENHANCED_CORE_WIDTH || at_y < 0 || at_y >= (int32_t)ORACLES_ENHANCED_AREA_HEIGHT;
    if ((ob->in_scroll || ob->scroll_chained || (!ob->in_transition && outside)) && ob->playing && !ob->cutscene && link && v->rom && height == 16u) {
        OraclesObjectSprite sprites[ORACLES_OBJECT_SPRITES_MAX];
        const int built = oracles_object_sprites_build(v->guest, link, v->rom, v->rom_size, sprites, ORACLES_OBJECT_SPRITES_MAX);
        int own = 0;
        for (int i = 0; i < built; i++) own += sprites[i].effect == ORACLES_SPRITE_OWN;
        if (own && !link_present && !link_shown) {
            const OraclesGuestTables *t = oracles_guest_tables(v->guest);
            const int chained = ob->scroll_chained;   /* the scroll not begun: the core's image has none of him in the window either */
            v->link_chained_pixels = 0;
            const int dx = ob->world.origin_x + (int16_t)oracles_guest_read16(v->guest, t->camera_x) - ob->window_left - ob->link_step_x;
            const int dy = ob->world.origin_y + (int16_t)oracles_guest_read16(v->guest, t->camera_y) - ob->window_top - ob->link_step_y;
            for (int i = built - 1; i >= 0; i--) {
                if (sprites[i].effect != ORACLES_SPRITE_OWN) continue;
                const int sx = ((sprites[i].x + 64) & 0xff) - 64, sy = ((sprites[i].y + 64) & 0xff) - 64;
                if (v->link_drawn != 2 || sx + dx < v->link_drawn_x) v->link_drawn_x = sx + dx;
                if (v->link_drawn != 2 || sy - (int)ORACLES_ENHANCED_HUD_HEIGHT + dy < v->link_drawn_y) v->link_drawn_y = sy - (int)ORACLES_ENHANCED_HUD_HEIGHT + dy;
                v->link_drawn = 2;
                draw_sprite_outside(v, sx + dx, sy - (int)ORACLES_ENHANCED_HUD_HEIGHT + dy, sprites[i].tile, sprites[i].attr, height, ROWS_ALL,
                                    camera_x, camera_y, chained ? 2 : 1);
            }
            link_shown = 1;
            v->edge_link_made = v->edge_link_built = 1;
            v->link_built_frames++;
            if (chained) { v->link_chained_frames++; v->link_chained_unshown += !v->link_chained_pixels; }
        }
        if (own && !link_shown) v->link_unshown_frames++;
    }
}

/* The blurb the game shows at the top of the screen on entering an area
 * (INTERAC_ERA_OR_SEASON_INFO, eraOrSeasonInfo.s: the season in Seasons,
 * the era in Ages).  It is an object of the room: y $0a, x sliding from $b0
 * to $10, then away to the left; with the room's camera at 0 its place in the
 * room is its place on the screen.  In the wide world the room is wherever
 * the camera puts it, and the blurb with it, off the band as often as not.
 * It is taken out of the core's window (its pixels repainted from the
 * software PPU without its sprites) and drawn at the top left of the band,
 * its slide in stretched so that it enters from the band's right edge
 * (deliberately, as the game slides it in from its own screen's right edge). */
static const uint8_t *area_blurb(OraclesEnhancedView *v)
{
    for (unsigned k = 0; k < 16u; k++) {
        const uint8_t *o = oracles_guest_object(v->guest, k, 1);
        if (o && o[ORACLES_OBJ_ENABLED] && o[ORACLES_OBJ_ID] == INTERAC_ERA_OR_SEASON_INFO) return o;
    }
    return NULL;
}

void ev_blurb_event(OraclesEnhancedView *v, const OraclesGuestEvent *event)
{
    /* drawAllSprites returning at once leaves wOam as it was (ev_large_objects_event). */
    if (event->type != ORACLES_EVENT_FRAME_DRAWN || !v->large_objects_drawn) return;
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const uint8_t *woam = oracles_guest_ptr(v->guest, t->oam, 160u);
    if (!woam) return;
    blurb_drawing *d = &v->blurb_drawings[v->blurb_drawings_head];
    v->blurb_drawings_head = (v->blurb_drawings_head + 1u) % BLURB_DRAWINGS;
    const uint8_t *blurb = area_blurb(v);
    memcpy(d->oam, woam, sizeof d->oam);
    d->valid = 1;
    d->there = blurb != NULL;
    if (blurb) { d->x = blurb[ORACLES_OBJ_XH]; d->y = blurb[ORACLES_OBJ_YH]; d->state = blurb[ORACLES_OBJ_STATE]; }
    d->camera_x = (int16_t)oracles_guest_read16(v->guest, t->camera_x);
    d->camera_y = (int16_t)oracles_guest_read16(v->guest, t->camera_y);
}

void ev_find_area_blurb(OraclesEnhancedView *v)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    const uint8_t *oam = oracles_guest_oam(v->guest);
    v->blurb_shown = 0;
    v->blurb_mask = 0;
    v->blurb_cover_on = 0;
    if (!oam) return;
    /* The OAM on screen was written by one of the game's last drawings: the
     * frame before's, where the slide stood 4 or 6 px further right, or an
     * older one through a room's load, which draws none while the camera
     * moves on.  The blurb as it stood then, placed by that drawing's camera;
     * on the frame after the game deletes it, at the end of its slide out,
     * that drawing still holds its last column.  Without one (a state just
     * loaded), the blurb as it is, by the camera of the frame on screen. */
    const blurb_drawing *drawn = NULL;
    for (unsigned k = 0; k < BLURB_DRAWINGS && !drawn; k++) {
        const blurb_drawing *d = &v->blurb_drawings[(v->blurb_drawings_head + BLURB_DRAWINGS - 1u - k) % BLURB_DRAWINGS];
        if (d->valid && memcmp(d->oam, oam, sizeof d->oam) == 0) drawn = d;
    }
    const uint8_t *blurb = drawn ? NULL : area_blurb(v);
    if (drawn ? !drawn->there : !blurb) return;
    int built_x = drawn ? drawn->x : blurb[ORACLES_OBJ_XH];
    const uint8_t built_y = drawn ? drawn->y : blurb[ORACLES_OBJ_YH], state = drawn ? drawn->state : blurb[ORACLES_OBJ_STATE];
    const int camera_x = drawn ? drawn->camera_x : ob->drawn_camera_x, camera_y = drawn ? drawn->camera_y : ob->drawn_camera_y;
    /* The slide out (state 3) runs the byte past 0 to the left; the slide in starts at $b0, to the right. */
    if (state == 3u && built_x >= 128) built_x -= 256;
    v->blurb_shown = 1;
    v->blurb_built_x = built_x;
    v->blurb_built_y = built_y;
    v->blurb_built_camera_x = camera_x;
    /* Its sprites: one 8x16 column every 8 px from OAM x = x (screen x - 8),
     * on the OAM line y + 24, less the camera the OAM was built with; a column
     * past the left edge is not written. */
    const unsigned oy = (unsigned)(built_y - camera_y + 24) & 0xffu;
    const int left = built_x - camera_x - 8;   /* the OAM x of its first column */
    for (unsigned i = 0; i < 40u; i++) {
        const uint8_t *e = oam + i * 4u;
        const int dx = (int)e[1] - left;
        if (e[0] == oy && e[1] != 0 && dx >= 0 && dx < 32 && dx % 8 == 0) v->blurb_mask |= 1ull << i;
    }
}

void ev_overlay_area_blurb(OraclesEnhancedView *v, int32_t camera_x, int32_t camera_y)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    const uint8_t *oam = oracles_guest_oam(v->guest), *io = oracles_guest_io(v->guest), *palettes = oracles_guest_obj_palettes(v->guest);
    const uint8_t *vram0 = oracles_guest_vram(v->guest, 0), *vram1 = oracles_guest_vram(v->guest, 1);
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const uint8_t *regs = oracles_guest_ptr(v->guest, t->gfx_regs3, 6);
    if (!v->blurb_shown || !v->blurb_mask || !oam || !io || !palettes || !vram0 || !vram1 || !regs || !(io[IO_LCDC] & 0x02u)) return;
    const int built_x = v->blurb_built_x;
    uint8_t without[160];
    memcpy(without, oam, sizeof without);
    edge_sprite entries[40];
    unsigned count = 0;
    for (unsigned i = 0; i < 40u; i++) {
        if (!(v->blurb_mask & (1ull << i))) continue;
        const uint8_t *e = oam + i * 4u;
        entries[count].y = e[0]; entries[count].x = e[1]; entries[count].tile = e[2]; entries[count].attr = e[3];
        count++;
        without[i * 4u] = 0;   /* y 0: hidden */
    }
    if (!count) return;
    const unsigned height = (io[IO_LCDC] & 0x04u) ? 16u : 8u;
    /* The window's pixels under it: the frame as the LCD drew it, without its sprites. */
    OraclesPpuInput in;
    in.vram = v->hybrid_vram;
    memcpy(v->hybrid_vram, vram0, 0x2000u);
    memcpy(v->hybrid_vram + 0x2000u, vram1, 0x2000u);
    in.oam = without;
    in.bg_palettes = oracles_guest_bg_palettes(v->guest);
    in.obj_palettes = palettes;
    in.colours = v->colours;
    const OraclesPpuRegs r = { (uint8_t)(regs[0] | 0x80u), (uint8_t)(ob->drawn_camera_y + ob->drawn_offset_y - (int)ORACLES_ENHANCED_HUD_HEIGHT),
                               (uint8_t)(ob->drawn_camera_x + ob->drawn_offset_x), regs[3], regs[4] };
    if (!in.bg_palettes) return;
    for (unsigned ly = 0; ly < ORACLES_PPU_HEIGHT; ly++) in.lines[ly] = r;
    oracles_ppu_render(&in, v->popup_frame);
    for (unsigned n = 0; n < count; n++) {
        const int sx = (int)entries[n].x - 8, sy = (int)entries[n].y - 16 - (int)ORACLES_ENHANCED_HUD_HEIGHT;
        for (unsigned row = 0; row < height; row++)
            for (unsigned col = 0; col < 8u; col++) {
                const int gx = sx + (int)col, gy = sy + (int)row;
                if (gx < 0 || gx >= (int)ORACLES_ENHANCED_CORE_WIDTH || gy < 0 || gy >= (int)ORACLES_ENHANCED_AREA_HEIGHT) continue;
                const int32_t px = ob->window_left + gx - camera_x, py = ob->window_top + gy - camera_y;
                if (px < 0 || px >= (int32_t)v->size.width || py < 0 || py >= (int32_t)v->band_height) continue;
                *ev_band_pixel(v, (unsigned)px, (unsigned)py) =
                    v->popup_frame[(ORACLES_ENHANCED_HUD_HEIGHT + (unsigned)gy) * ORACLES_PPU_WIDTH + (unsigned)gx];
            }
    }
    /* Drawn at the top left of the band: the room's x at rest ($10) is the
     * band's; on the way in, beyond it, the distance is stretched from the
     * game's 160 px to the band's width, so that it enters from the band's edge. */
    const int x = built_x;
    const int band_x = x <= 16 ? x : 16 + (x - 16) * (int)v->size.width / (int)ORACLES_ENHANCED_CORE_WIDTH;
    const int shift = band_x - (x - v->blurb_built_camera_x);   /* band column minus screen column */
    /* Its pixels kept with their place on the surface, for the floating panels to leave them to it: the blurb shows
     * over the status bar's panels as it shows under the bar in the game. */
    int32_t cover_x = INT32_MAX;
    for (unsigned n = 0; n < count; n++) if ((int)entries[n].x - 8 + shift < cover_x) cover_x = (int)entries[n].x - 8 + shift;
    v->blurb_cover_x = cover_x;
    v->blurb_cover_y = (int32_t)v->band_top + (int)v->blurb_built_y + 24 - 16 - (int)ORACLES_ENHANCED_HUD_HEIGHT;
    memset(v->blurb_cover, 0, sizeof v->blurb_cover);
    for (unsigned n = 0; n < count; n++) {
        /* The line its room y gives on the LCD with the room's camera at 0: the top of the game area. */
        const int sx = (int)entries[n].x - 8 + shift, sy = (int)v->blurb_built_y + 24 - 16 - (int)ORACLES_ENHANCED_HUD_HEIGHT;
        ev_subpixel_fixed(v, sx, sy, 8, (int32_t)height);   /* it stands on the screen */
        const uint8_t tile = entries[n].tile, attr = entries[n].attr;
        const uint8_t *bank = (attr & 0x08u) ? vram1 : vram0;
        const uint8_t *palette = palettes + (attr & 0x07u) * 8u;
        for (unsigned row = 0; row < height; row++) {
            const int py = sy + (int)row;
            if (py < 0 || py >= (int)v->band_height) continue;
            const unsigned line = (attr & 0x40u) ? height - 1u - row : row;
            const unsigned tt = height == 16u ? ((tile & 0xfeu) + (line >> 3)) : tile;
            const uint8_t lo = bank[tt * 16u + (line & 7u) * 2u], hi = bank[tt * 16u + (line & 7u) * 2u + 1u];
            for (unsigned col = 0; col < 8u; col++) {
                const int px = sx + (int)col;
                if (px < 0 || px >= (int)v->size.width) continue;
                const unsigned bit = (attr & 0x20u) ? col : 7u - col;
                const unsigned colour = ((lo >> bit) & 1u) | (((hi >> bit) & 1u) << 1);
                if (!colour) continue;
                const uint16_t rgb = (uint16_t)(palette[colour * 2u] | (palette[colour * 2u + 1u] << 8));
                *ev_band_pixel(v, (unsigned)px, (unsigned)py) = v->colours[rgb & 0x7fffu];
                const int32_t bx = px - v->blurb_cover_x, by = (int32_t)v->band_top + py - v->blurb_cover_y;
                if (bx < 0 || bx >= (int32_t)BLURB_COVER_W || by < 0 || by >= (int32_t)BLURB_COVER_H) continue;
                v->blurb_cover[by] |= 1u << bx;
                v->blurb_colour[by][bx] = v->colours[rgb & 0x7fffu];
                v->blurb_cover_on = 1;
            }
        }
    }
}

#define CURTAIN_SCROLL_MODE 0x02u        /* wScrollMode while the screen opens (screenTransitionState1) */
#define CURTAIN_TRANSITION_STATE 0x01u   /* wScreenTransitionState */
#define CURTAIN_SUBSTATE 0x02u           /* wScreenTransitionState2: the substate that draws a column a frame */
#define CURTAIN_COLUMNS 32u              /* the columns of the game's map, the width of the world band */
#define CURTAIN_SAMPLES 8u               /* lines sampled in a column of the window to read the curtain's colour */

/* ---- the curtain of a warp ------------------------------------------------------------------- */

/* Coming out of a house, out of a cave, back from a portal, the game does not
 * show the room at once: in state 1 of its screen transition it redraws the
 * thirty-two columns of its map outward from the centre of its window, one
 * per frame and one side at a time, and a column not yet drawn shows the
 * blank tile.  Only twenty of those columns are on the core's screen, so the
 * curtain stopped at the window's edges and the band around it stayed drawn
 * in full.  The view paints the columns the game has not
 * drawn yet over the whole band, in the colour the blank tile has on screen:
 * the curtain then opens across the band, and ends with the game's own.
 *
 * `wScreenScrollRow` holds the next column to draw on the left, its
 * counterpart `wScreenScrollDirection` the next one on the right (the two
 * variables of a scrolling transition, used here as the two edges); the
 * columns still to draw run from the right one forward to the left one. */
static int curtain_open_range(OraclesEnhancedView *v, uint8_t scx, int *left, int *right)
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    if (oracles_guest_read8(v->guest, t->scroll_mode) != CURTAIN_SCROLL_MODE) return 0;
    const uint8_t state = oracles_guest_read8(v->guest, t->screen_transition_state);
    const uint8_t substate = oracles_guest_read8(v->guest, t->screen_transition_substate);
    /* Before the first column (the room entered from scratch in state 0, the
     * substates of state 1 that wait for the fade and set the edges), the
     * window holds the blank tile alone, where the load cleared the map: the
     * curtain is closed over the band too, or the rooms around showed for
     * those frames around the blank window, to be covered again as it starts
     * opening.  At a house's or a cave's door, a dungeon's, a file's first
     * room alike. */
    if (oracles_enhanced_curtain_closed(state, substate) && oracles_enhanced_window_blank(oracles_core_pixels(v->core))) {
        *left = *right = 0;
        return 1;
    }
    if (state != CURTAIN_TRANSITION_STATE || substate != CURTAIN_SUBSTATE) return 0;
    /* The game starts from the column of the middle of its window and walks
     * outward, so the columns drawn run from the one left of the middle to
     * the one the right edge has reached; counted in columns rather than
     * read off the map, the two edges never wrap round it. */
    const unsigned next_left = oracles_guest_read8(v->guest, t->screen_scroll_row) & (CURTAIN_COLUMNS - 1u);
    const unsigned next_right = oracles_guest_read8(v->guest, t->screen_scroll_column_right) & (CURTAIN_COLUMNS - 1u);
    const unsigned middle = (((unsigned)scx + ORACLES_ENHANCED_CORE_WIDTH / 2u) >> 3) & (CURTAIN_COLUMNS - 1u);
    const unsigned drawn_left = ((middle - 1u - next_left) & (CURTAIN_COLUMNS - 1u));
    const unsigned drawn_right = ((next_right - middle) & (CURTAIN_COLUMNS - 1u));
    const int middle_px = (int)(((middle * 8u) - scx) & 0xffu);   /* the middle column's left edge, in the window */
    *left = middle_px - (int)drawn_left * 8;
    *right = middle_px + (int)drawn_right * 8;
    return 1;
}

int oracles_enhanced_curtain_closed(uint8_t state, uint8_t substate)
{
    return state == 0u || (state == CURTAIN_TRANSITION_STATE && substate < CURTAIN_SUBSTATE);
}

int oracles_enhanced_window_blank(const uint32_t *core)
{
    if (!core) return 0;
    const uint32_t *area = core + ORACLES_ENHANCED_HUD_HEIGHT * ORACLES_ENHANCED_CORE_WIDTH;
    for (size_t i = 1; i < (size_t)ORACLES_ENHANCED_CORE_WIDTH * ORACLES_ENHANCED_AREA_HEIGHT; i++) if (area[i] != area[0]) return 0;
    return 1;
}

/* The curtain closed while the game's window is still its white, the screen
 * just switched back on (or the file's first room fading in from white):
 * nothing of the room yet, and the frame is the load's blank still, framed as
 * the load framed the frames before (ev_choose_mode). */
int ev_curtain_closed_white(OraclesEnhancedView *v)
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    return oracles_guest_read8(v->guest, t->scroll_mode) == CURTAIN_SCROLL_MODE
        && oracles_enhanced_curtain_closed(oracles_guest_read8(v->guest, t->screen_transition_state), oracles_guest_read8(v->guest, t->screen_transition_substate))
        && oracles_enhanced_window_white(v->core);
}

int oracles_enhanced_window_white(const OraclesCore *core)
{
    const uint32_t *pixels = oracles_core_pixels(core);
    return oracles_enhanced_window_blank(pixels)
        && pixels[ORACLES_ENHANCED_HUD_HEIGHT * ORACLES_ENHANCED_CORE_WIDTH] == oracles_core_convert_rgb555(core, 0x7fffu);
}

/* The curtain's colour, taken from the core's own image rather than computed:
 * a column of the window the game has not drawn yet is the curtain, and the
 * colour that covers most of it is the blank tile's (a sprite may cross it).
 * Once the window is open the band still has columns to draw: the colour of
 * the frames before is kept for them. */
static uint32_t curtain_colour(OraclesEnhancedView *v, int left, int right, uint8_t scx)
{
    const uint32_t *core = oracles_core_pixels(v->core);
    (void)scx;
    for (unsigned gx = 4; core && gx < ORACLES_ENHANCED_CORE_WIDTH; gx += 8) {
        if ((int)gx >= left && (int)gx < right) continue;
        uint32_t seen[CURTAIN_SAMPLES]; unsigned times[CURTAIN_SAMPLES], kinds = 0;
        for (unsigned i = 0; i < CURTAIN_SAMPLES; i++) {
            const unsigned y = ORACLES_ENHANCED_HUD_HEIGHT + (i * ORACLES_ENHANCED_AREA_HEIGHT) / CURTAIN_SAMPLES;
            const uint32_t pixel = core[y * ORACLES_PPU_WIDTH + gx];
            unsigned k = 0;
            while (k < kinds && seen[k] != pixel) k++;
            if (k == kinds) { seen[kinds] = pixel; times[kinds++] = 1; } else times[k]++;
        }
        unsigned best = 0;
        for (unsigned k = 1; k < kinds; k++) if (times[k] > times[best]) best = k;
        v->curtain_colour = seen[best];
        v->curtain_colour_valid = 1;
        return v->curtain_colour;
    }
    return v->curtain_colour_valid ? v->curtain_colour : 0xff000000u;
}

void ev_overlay_warp_curtain(OraclesEnhancedView *v, int32_t camera_x, int32_t camera_y)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    const uint8_t scx = (uint8_t)(ob->drawn_camera_x + ob->drawn_offset_x);
    int left = 0, right = 0;
    if (!curtain_open_range(v, scx, &left, &right)) return;
    v->curtain_frames++;
    const uint32_t colour = curtain_colour(v, left, right, scx);
    for (unsigned x = 0; x < v->size.width; x++) {
        const int window_x = (int)(camera_x + (int32_t)x - ob->window_left);
        const int inside_x = window_x >= 0 && window_x < (int)ORACLES_ENHANCED_CORE_WIDTH;
        if (inside_x && window_x >= left && window_x < right) continue;               /* drawn, and the core's */
        for (unsigned y = 0; y < v->band_height; y++) {
            /* The core draws its own window; the band around it, the rows
             * above and below it that the vertical camera shows included. */
            const int window_y = (int)(camera_y + (int32_t)y - ob->window_top);
            if (inside_x && window_y >= 0 && window_y < (int)ORACLES_ENHANCED_AREA_HEIGHT) continue;
            if (window_x >= left && window_x < right) continue;                       /* already drawn */
            *ev_band_pixel(v, x, y) = colour;
        }
    }
}

/* ---- the objects of a large room beyond the window ---------------------------- */

void ev_large_objects_event(OraclesEnhancedView *v, const OraclesGuestEvent *event)
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    if (event->type == ORACLES_EVENT_ANIMATIONS) { v->animation_steps++; return; }
    if (event->type == ORACLES_EVENT_FRAME_DONE) { v->large_objects_first = oracles_guest_read8(v->guest, t->oam_tail) / 4u; v->large_objects_drawn = 0; return; }
    if (event->type == ORACLES_EVENT_OBJECT_DRAW) { v->large_objects_drawn++; return; }
    if (event->type != ORACLES_EVENT_FRAME_DRAWN) return;
    /* drawAllSprites returns at once when wc4b6 says so, the OAM as it was:
     * a drawing rebuilt now would not be the one on screen (a shadow's
     * parity has turned meanwhile).  Nothing is kept, as the harness judges
     * nothing there. */
    if (!v->large_objects_drawn) return;
    const uint8_t *oam = oracles_guest_ptr(v->guest, t->oam, 160u);
    if (!oam || !oracles_guest_read8(v->guest, t->room_is_large) || oracles_guest_read8(v->guest, t->scroll_mode) == ORACLES_SCROLL_MODE_TRANSITION) return;   /* the game then places objects by another routine: nothing kept */
    /* The return of drawAllSprites: the objects stand where the game drew
     * them, the camera with them. */
    OraclesDrawnObject objects[64];
    unsigned count = 0;
    large_object_frame *f = &v->large_objects[v->large_objects_head];
    v->large_objects_head = (v->large_objects_head + 1u) % LARGE_OBJECT_FRAMES;
    const int drawn = oracles_object_sprites_all(v->guest, v->rom, v->rom_size, v->large_objects_first, objects, 64u, f->sprites, LARGE_OBJECT_SPRITES, &count);
    f->valid = drawn >= 0;
    f->count = f->valid ? count : 0;
    f->entries = 0;
    for (unsigned i = 0; i < f->count; i++) if (f->sprites[i].written) f->entries |= 1ull << f->sprites[i].oam_index;
    const uint8_t group = oracles_guest_read8(v->guest, t->active_group), room = oracles_guest_read8(v->guest, t->active_room);
    memset(f->object_of, 0xff, sizeof f->object_of);
    f->place_count = 0;
    for (int k = 0; k < drawn; k++) {
        for (unsigned i = objects[k].first; i < (unsigned)objects[k].first + objects[k].count && i < f->count; i++) f->object_of[i] = (uint8_t)(objects[k].kind << 4 | (objects[k].slot & 0x0fu));
        const uint8_t *object = oracles_guest_object(v->guest, objects[k].slot, objects[k].kind);
        if (!object || f->place_count >= sizeof f->place_key) continue;
        f->place_key[f->place_count] = (uint8_t)(objects[k].kind << 4 | (objects[k].slot & 0x0fu));
        ev_object_place(object, f->place[f->place_count++]);
    }
    f->group = group;
    f->room = room;
    /* The objects the entry drew past the ghost's window, met in the game's drawing of the room. */
    if (v->entry_extra_count && group == v->entry_extra_group && room == v->entry_extra_room) v->entry_extra_drawings++;
    for (unsigned k = 0; k < v->entry_extra_count && group == v->entry_extra_group && room == v->entry_extra_room; k++)
        for (unsigned i = 0; i < f->count && !v->entry_extra_seen[k]; i++)
            v->entry_extra_seen[k] = f->object_of[i] == v->entry_extra_keys[k] && f->sprites[i].effect == ORACLES_SPRITE_OWN;
    f->camera_x = (int16_t)oracles_guest_read16(v->guest, t->camera_x);
    f->camera_y = (int16_t)oracles_guest_read16(v->guest, t->camera_y);
    f->kept_at = v->frame;
    memcpy(f->oam, oam, sizeof f->oam);
}

/* The drawing kept of the room `group`:`room` whose wOam is the OAM on screen: NULL when none is.  A drawing of another
 * room is not this one's, whatever its OAM. */
const large_object_frame *ev_large_drawing_shown(OraclesEnhancedView *v, uint8_t group, uint8_t room)
{
    const uint8_t *oam = oracles_guest_oam(v->guest);
    for (unsigned k = 0; k < LARGE_OBJECT_FRAMES && oam; k++) {
        const unsigned at = (v->large_objects_head + LARGE_OBJECT_FRAMES - 1u - k) % LARGE_OBJECT_FRAMES;
        const large_object_frame *g = &v->large_objects[at];
        if (g->valid && g->group == group && g->room == room && memcmp(g->oam, oam, 160u) == 0) return g;
    }
    return NULL;
}

/* Where the entry shown on this frame drew sprite `i` of the game's drawing
 * `n`: the place its object had when the ghost's window was captured, the
 * pose the entry draws it in built there (its record's, or the one the game
 * created it in during the transition: ev_entry_drawn_pose; the entry draws
 * the OAM of that moment, not the drawing's), the sprite at the same offset from its object's first own
 * sprite, the record in `*record`; 0 when the entry has no record of the object
 * (created since, or a shadow), the sprite's own place in the ghost's window
 * taken then. */
static int entry_place(OraclesEnhancedView *v, const large_object_frame *n, unsigned i, int *oam_x, int *oam_y, const OraclesObjectRecord **record_out)
{
    const OraclesObjectSprite *s = &n->sprites[i];
    *oam_x = s->x + 8 + n->camera_x - v->large_entry_camera_x;
    *oam_y = s->y + 16 + n->camera_y - v->large_entry_camera_y;
    *record_out = NULL;
    const entry *e = v->large_entry_drawn;
    const uint8_t object = n->object_of[i];
    if (!e || object == 0xffu || !v->rom) return 0;
    const OraclesObjectRecord *record = NULL;   /* the entry's object paired with the live one: the ghost may have put it in another slot */
    for (unsigned k = 0; k < e->object_count && !record; k++)
        if (ev_entry_live_key(v, e, &e->objects[k]) == object) record = &e->objects[k];
    unsigned first = 0;
    while (first < n->count && (n->object_of[first] != object || n->sprites[first].effect != ORACLES_SPRITE_OWN)) first++;
    if (!record || first == n->count) return 0;
    const OraclesObjectRecord d = oracles_objects_as_drawn(record);
    const OraclesObjectPlace place = { d.yh, d.xh, d.zh, (uint8_t)e->camera_y, (uint8_t)e->camera_x, d.oam_flags, d.oam_tile_base };
    OraclesObjectSprite pose[ORACLES_OBJECT_SPRITES_MAX];
    if (oracles_object_sprites_pose(oracles_guest_tables(v->guest), v->rom, v->rom_size, &place, ev_entry_drawn_pose(v, e, record), pose, ORACLES_OBJECT_SPRITES_MAX) < 1) return 0;
    *oam_x = pose[0].x + 8 + s->x - n->sprites[first].x;
    *oam_y = pose[0].y + 16 + s->y - n->sprites[first].y;
    *record_out = record;
    return 1;
}

/* A sprite of the game's drawing that the band lacks after a scroll into a
 * large room: one the core does not show, the game not writing it (beyond
 * its window) or writing it at x or y 0, which the LCD hides; and on the frame
 * the room's entry is shown, one the entry does not draw either: beyond the
 * ghost's window at its object's place then, in the pose the entry draws it in
 * (entry_place), of an object whose sprites there the entry leaves out
 * (ev_entry_unwritten_sprites).  `judging`:
 * those the entry draws past that window too, which the check looks for in the
 * band all the same. */
static int scroll_sprite_lacking(OraclesEnhancedView *v, const large_object_frame *n, unsigned i, int judging)
{
    const OraclesObjectSprite *s = &n->sprites[i];
    if (s->written && s->oam_x && s->oam_y) return 0;
    if (!v->large_entry_drawn || v->large_entry_shown_at != v->frame) return 1;
    int oam_x, oam_y;
    const OraclesObjectRecord *record;
    entry_place(v, n, i, &oam_x, &oam_y, &record);
    if (oam_y >= 1 && oam_y < 0xa0 && oam_x >= 0 && oam_x < 0xa8) return 0;
    if (judging) return 1;
    const entry *e = v->large_entry_drawn;
    OraclesObjectSprite drawn[ORACLES_OBJECT_SPRITES_MAX];
    return !record || s->effect != ORACLES_SPRITE_OWN || !ev_entry_unwritten_either(v, e, record, drawn);
}

/* Whether the object of the entry's record `r` stands in the game's drawing `n` where and as the entry draws it: in
 * the pose it draws it in (its record's, or the one the game created it in during the transition), the sprites that
 * pose builds where the ghost's window placed it, a puddle's pixel lower or not, at the places and with the flips of
 * its own sprites in `n`, placed by the two windows. */
static int stands_as_captured(OraclesEnhancedView *v, const entry *e, const large_object_frame *n, const OraclesObjectRecord *r)
{
    OraclesObjectRecord d = oracles_objects_as_drawn(r);
    d.oam_data_address = ev_entry_drawn_pose(v, e, r);
    const uint8_t key = ev_entry_live_key(v, e, r);
    unsigned first = n->count, own = 0;
    for (unsigned i = 0; i < n->count; i++) {
        if (n->object_of[i] != key || n->sprites[i].effect != ORACLES_SPRITE_OWN) continue;
        if (first == n->count) first = i;
        own++;
    }
    /* The same pose: its block of sprite data, and its tiles counted from the object's own first one (the ghost may
     * have loaded its graphics elsewhere; an animation may step the tiles alone). */
    const uint8_t *live = key != 0xffu ? oracles_guest_object(v->guest, key & 0x0fu, key >> 4) : NULL;
    if (!live || (uint16_t)(live[ORACLES_OBJ_OAM_DATA_ADDRESS] | live[ORACLES_OBJ_OAM_DATA_ADDRESS + 1] << 8) != d.oam_data_address) return 0;
    for (unsigned lower = 0; own && lower < 2u; lower++) {
        const OraclesObjectPlace place = { d.yh, d.xh, (uint8_t)(d.zh + lower), (uint8_t)e->camera_y, (uint8_t)e->camera_x, d.oam_flags, d.oam_tile_base };
        OraclesObjectSprite pose[ORACLES_OBJECT_SPRITES_MAX];
        const int built = oracles_object_sprites_pose(oracles_guest_tables(v->guest), v->rom, v->rom_size, &place, d.oam_data_address, pose, ORACLES_OBJECT_SPRITES_MAX);
        if (built != (int)own) continue;
        int same = 1;
        for (unsigned j = 0, i = first; j < own && same; i++) {
            if (n->object_of[i] != key || n->sprites[i].effect != ORACLES_SPRITE_OWN) continue;
            const OraclesObjectSprite *s = &n->sprites[i];
            same = (pose[j].attr & 0x60u) == (s->attr & 0x60u) && pose[j].x == s->x + n->camera_x - e->camera_x && pose[j].y == s->y + n->camera_y - e->camera_y
                && (uint8_t)(pose[j].tile - d.oam_tile_base) == (uint8_t)(s->tile - live[ORACLES_OBJ_OAM_TILE_INDEX_BASE]);
            j++;
        }
        if (same) return 1;
    }
    return 0;
}

/* Sprite `i` of the drawing `n` belongs to an object of the entry shown on this frame that stands as captured. */
static int entry_object_as_captured(OraclesEnhancedView *v, const large_object_frame *n, unsigned i)
{
    const entry *e = v->large_entry_drawn;
    for (unsigned k = 0; e && k < e->object_count; k++)
        if (ev_record_shown(&e->objects[k]) && ev_entry_live_key(v, e, &e->objects[k]) == n->object_of[i]) return stands_as_captured(v, e, n, &e->objects[k]);
    return 0;
}

/* With the harness's check, a frame after a scroll into a large room that no
 * drawing kept matches: each sprite of the drawing the game just made that it
 * did not write, beyond the window, looked for in the band at its place, the
 * pixels a background hides aside; found at fewer than half, the person there
 * is missing from the frame. */
static void check_scroll_people(OraclesEnhancedView *v, const large_object_frame *n, unsigned height, int32_t camera_x, int32_t camera_y)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    const uint8_t *palettes = oracles_guest_obj_palettes(v->guest);
    const uint8_t *vram0 = oracles_guest_vram(v->guest, 0), *vram1 = oracles_guest_vram(v->guest, 1);
    if (!palettes || !vram0 || !vram1) return;
    unsigned judged = 0, missing = 0;
    for (unsigned i = 0; i < n->count; i++) {
        const OraclesObjectSprite *s = &n->sprites[i];
        if (!scroll_sprite_lacking(v, n, i, 1)) continue;
        /* One the entry draws past the ghost's window, as captured: judged where the game's drawing has it so too (an
         * object animating again from the scroll's end is a pose ahead of the entry's). */
        const int by_entry = !scroll_sprite_lacking(v, n, i, 0);
        if (by_entry && !entry_object_as_captured(v, n, i)) continue;
        const int sx = s->x + (int)(ob->world.origin_x + n->camera_x - ob->window_left), sy = s->y - (int)ORACLES_ENHANCED_HUD_HEIGHT + (int)(ob->world.origin_y + n->camera_y - ob->window_top);
        const uint8_t *bank = (s->attr & 0x08u) ? vram1 : vram0, *palette = palettes + (s->attr & 0x07u) * 8u;
        /* The entry draws with its capture's tiles and sprite palettes, the ghost having loaded the object's graphics
         * in its own place and at its own step (a capture of the ghost in its thread): those are taken as well. */
        const uint8_t *captured = palette, *captured_bank = bank;
        uint8_t captured_tile = s->tile;
        if (by_entry) {
            int ox, oy;
            const OraclesObjectRecord *record;
            entry_place(v, n, i, &ox, &oy, &record);
            const uint8_t *live = oracles_guest_object(v->guest, n->object_of[i] & 0x0fu, n->object_of[i] >> 4);
            const entry *e = v->large_entry_drawn;
            captured = e->obj_palettes + (s->attr & 0x07u) * 8u;
            captured_bank = e->tiles + ((s->attr & 0x08u) ? ORACLES_GHOST_TILE_BYTES : 0u);
            if (record && live) captured_tile = (uint8_t)(s->tile - live[ORACLES_OBJ_OAM_TILE_INDEX_BASE] + oracles_objects_as_drawn(record).oam_tile_base);
        }
        unsigned seen = 0, found = 0;
        for (unsigned row = 0; row < height; row++) {
            const unsigned line = (s->attr & 0x40u) ? height - 1u - row : row, t = height == 16u ? ((s->tile & 0xfeu) + (line >> 3)) : s->tile;
            const uint8_t lo = bank[t * 16u + (line & 7u) * 2u], hi = bank[t * 16u + (line & 7u) * 2u + 1u];
            const unsigned ct = height == 16u ? ((captured_tile & 0xfeu) + (line >> 3)) : captured_tile;
            const uint8_t clo = captured_bank[ct * 16u + (line & 7u) * 2u], chi = captured_bank[ct * 16u + (line & 7u) * 2u + 1u];
            for (unsigned col = 0; col < 8u; col++) {
                const int gx = sx + (int)col, gy = sy + (int)row;
                if (gy >= 0 && gy < (int)ORACLES_ENHANCED_AREA_HEIGHT && gx >= 0 && gx < (int)ORACLES_ENHANCED_CORE_WIDTH) continue;
                const unsigned bit = (s->attr & 0x20u) ? col : 7u - col, colour = ((lo >> bit) & 1u) | (((hi >> bit) & 1u) << 1);
                const unsigned ccolour = ((clo >> bit) & 1u) | (((chi >> bit) & 1u) << 1);
                const int32_t px = ob->window_left + gx - camera_x, py = ob->window_top + gy - camera_y;
                if (!colour || px < 0 || px >= (int32_t)v->size.width || py < 0 || py >= (int32_t)v->band_height) continue;
                /* The entry draws inside its room alone: a person standing over the room's edge is cut there. */
                const int32_t rx = ob->window_left + gx - ob->world.origin_x, ry = ob->window_top + gy - ob->world.origin_y;
                if (by_entry && (rx < 0 || rx >= (int32_t)LARGE_ROOM_W || ry < 0 || ry >= (int32_t)LARGE_ROOM_H)) continue;
                if (ev_background_hides(v, ob->window_left + gx, ob->window_top + gy, s->attr)) continue;
                if (by_entry) {   /* hidden as the entry's render hides it, by its own map */
                    const entry *e = v->large_entry_drawn;
                    const OraclesPpuMaps maps = { { e->tiles, e->tiles + ORACLES_GHOST_TILE_BYTES }, e->bg_map, e->bg_map + 0x800u };
                    const uint8_t lcdc = (uint8_t)(e->regs3[0] | 0x82u);
                    if (ev_large_entry_hides(e, &maps, lcdc, (uint8_t)(lcdc & ~0x02u), (unsigned)rx, (unsigned)ry, s->attr)) continue;
                }
                const uint16_t rgb = (uint16_t)(palette[colour * 2u] | (palette[colour * 2u + 1u] << 8));
                const uint16_t own = (uint16_t)(captured[ccolour * 2u] | (captured[ccolour * 2u + 1u] << 8));
                const uint32_t have = *ev_band_pixel(v, (unsigned)px, (unsigned)py);
                /* One the entry built wholly past the ghost's window stands a puddle's pixel higher than the game may
                 * draw it, nothing written to place it by (ev_entry_unwritten_sprites): the line above is taken too. */
                const int here = have == v->colours[rgb & 0x7fffu] || (ccolour && have == v->colours[own & 0x7fffu]);
                if (by_entry && !here && py == 0) continue;   /* its line above off the band: not judged */
                const uint32_t above = by_entry && py > 0 ? *ev_band_pixel(v, (unsigned)px, (unsigned)py - 1u) : have;
                seen++;
                found += here || (by_entry && (above == v->colours[rgb & 0x7fffu] || (ccolour && above == v->colours[own & 0x7fffu])));
            }
        }
        if (!seen) continue;
        judged = 1;
        if (found * 2u < seen) missing = 1;
    }
    v->large_scroll_people_frames += judged;
    v->large_scroll_people_missing += missing;
}

/* With the harness's check, on the frame a large room's entry is shown at the end of the scroll into it: each object
 * of the drawing `n` the game has just made with own sprites it did not put on the LCD, standing where and as the
 * entry draws it (stands_as_captured: its record's place, in its record's pose or the one the game created it in
 * during the transition), an object a neighbour shows, looked for in the entry's render at its place in the
 * room: the pixels of those sprites, in the game's tiles and the entry's sprite palettes or the live ones, those the entry's
 * background hides aside; found at fewer than half, the band showed the scroll without that person. */
static void check_entry_people(OraclesEnhancedView *v, const large_object_frame *n, unsigned height)
{
    const entry *e = v->large_entry_drawn;
    const uint8_t *live_palettes = oracles_guest_obj_palettes(v->guest), *vram0 = oracles_guest_vram(v->guest, 0), *vram1 = oracles_guest_vram(v->guest, 1);
    if (!e || !e->large || !v->rom || !live_palettes || !vram0 || !vram1) return;
    const OraclesPpuMaps maps = { { e->tiles, e->tiles + ORACLES_GHOST_TILE_BYTES }, e->bg_map, e->bg_map + 0x800u };
    const uint8_t lcdc = (uint8_t)(e->regs3[0] | 0x82u), terrain_lcdc = (uint8_t)(lcdc & ~0x02u);
    for (unsigned k = 0; k < e->object_count; k++) {
        if (!ev_record_shown(&e->objects[k])) continue;   /* no neighbour shows it (placed at random: where it lands, a scroll's end alone says) */
        const uint8_t key = ev_entry_live_key(v, e, &e->objects[k]);
        unsigned first = n->count, lacking = 0;
        for (unsigned i = 0; i < n->count; i++) {
            if (n->object_of[i] != key || n->sprites[i].effect != ORACLES_SPRITE_OWN) continue;
            if (first == n->count) first = i;
            lacking += !(n->sprites[i].written && n->sprites[i].oam_x && n->sprites[i].oam_y);
        }
        if (!lacking) continue;
        if (!stands_as_captured(v, e, n, &e->objects[k])) {
            /* Drawn past the window by the entry, the game drawing it elsewhere or in another pose at the scroll's
             * end: it changes there at once. */
            if (e->beyond_drawn[k]) v->large_entry_beyond_moved++;
            continue;
        }
        if (v->fade_effective) continue;   /* a fade (a dark room's) colours the band otherwise: its pixels are not judged */
        unsigned seen = 0, found = 0;
        for (unsigned i = first; i < n->count; i++) {
            const OraclesObjectSprite *s = &n->sprites[i];
            if (n->object_of[i] != key || s->effect != ORACLES_SPRITE_OWN || (s->written && s->oam_x && s->oam_y)) continue;
            const uint8_t *tiles = (s->attr & 0x08u) ? vram1 : vram0;   /* the game's own tiles: the entry draws with its capture's */
            for (unsigned row = 0; row < height; row++) {
                const int ry = s->y + (int)row - (int)ORACLES_ENHANCED_HUD_HEIGHT + n->camera_y;
                if (ry < 0 || ry >= (int)LARGE_ROOM_H) continue;
                const unsigned line = (s->attr & 0x40u) ? height - 1u - row : row, t = height == 16u ? ((s->tile & 0xfeu) + (line >> 3)) : s->tile;
                const uint8_t lo = tiles[t * 16u + (line & 7u) * 2u], hi = tiles[t * 16u + (line & 7u) * 2u + 1u];
                for (unsigned col = 0; col < 8u; col++) {
                    const int rx = s->x + (int)col + n->camera_x;
                    const unsigned bit = (s->attr & 0x20u) ? col : 7u - col, colour = ((lo >> bit) & 1u) | (((hi >> bit) & 1u) << 1);
                    if (!colour || rx < 0 || rx >= (int)LARGE_ROOM_W) continue;
                    if (ev_large_entry_hides(e, &maps, lcdc, terrain_lcdc, (unsigned)rx, (unsigned)ry, s->attr)) continue;
                    const unsigned c = (s->attr & 7u) * 8u + colour * 2u;
                    const uint32_t have = e->live_area[(unsigned)ry * LARGE_ROOM_W + (unsigned)rx];
                    seen++;
                    found += have == v->colours[(e->obj_palettes[c] | (e->obj_palettes[c + 1u] << 8)) & 0x7fffu]
                          || have == v->colours[(live_palettes[c] | (live_palettes[c + 1u] << 8)) & 0x7fffu];
                }
            }
        }
        if (!seen) continue;
        v->large_entry_beyond_people++;
        if (found * 2u < seen) v->large_entry_beyond_missing++;
    }
}

#define ENTRY_EXTRA_FRAMES 60u   /* the frames after a scroll's end within which the game draws each person the entry drew */
#define ENTRY_EXTRA_DRAWINGS 30u /* the game's drawings of the room kept meanwhile for the judgement to stand */

/* With the harness's check, on the frame a large room's entry is shown at the end of the scroll into it: the objects
 * it drew past the ghost's window, built from their records, each to be met in a drawing of the game within
 * ENTRY_EXTRA_FRAMES frames (ev_large_objects_event), or counted as drawn by the entry and absent from the game; Link
 * leaving the room before then judges none. */
static void note_entry_extra(OraclesEnhancedView *v)
{
    const entry *e = v->large_entry_drawn;
    v->entry_extra_count = 0;
    v->entry_extra_drawings = 0;
    if (!e || !e->large) return;
    v->entry_extra_since = v->frame;
    v->entry_extra_group = v->observation.group;
    v->entry_extra_room = v->observation.room;
    for (unsigned k = 0; k < e->object_count && v->entry_extra_count < ORACLES_OBJECT_RECORDS; k++) {
        OraclesObjectSprite s[ORACLES_OBJECT_SPRITES_MAX];
        if (ev_entry_unwritten_either(v, e, &e->objects[k], s) <= 0) continue;
        v->entry_extra_keys[v->entry_extra_count] = ev_entry_live_key(v, e, &e->objects[k]);   /* none: absent at once */
        v->entry_extra_seen[v->entry_extra_count++] = 0;
    }
}

/* In a large room, every object's sprites outside the game's window, from
 * the drawing whose wOam is the OAM on screen, so that they move with the
 * ones the core shows: those the game did not write because they fall
 * beyond its window (an enemy of a wide dungeon room, Farore's book in the
 * Maku Tree), the parts beyond the window of those it wrote, the lines under
 * the status bar, the grass, puddles and shadows, at their true place (the
 * OAM's wrapped bytes would put an effect beyond the window elsewhere), in the
 * game's order, the first on top.  The edge overlay leaves them the entries
 * they account for. */
void ev_overlay_large_objects(OraclesEnhancedView *v, int32_t camera_x, int32_t camera_y)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    const uint8_t *oam = oracles_guest_oam(v->guest), *io = oracles_guest_io(v->guest);
    v->large_objects_entries = 0;
    /* A warp's fade and the frames around it are no transition for the
     * objects: the game places them as in play, the drawings kept follow
     * them.  Only the scroll between two rooms places them otherwise, and
     * no drawing of it is kept. */
    if (!ob->large || ob->in_scroll) v->large_after_scroll = 0;
    /* The people the entry drew, judged once the game has had ENTRY_EXTRA_FRAMES frames to draw them: Link gone to
     * another room before then judges none, nor do frames the game drew nothing in (a text, a cutscene). */
    if (v->entry_extra_count && (v->frame - v->entry_extra_since > ENTRY_EXTRA_FRAMES || ob->group != v->entry_extra_group || ob->room != v->entry_extra_room)) {
        if (ob->group == v->entry_extra_group && ob->room == v->entry_extra_room && v->entry_extra_drawings >= ENTRY_EXTRA_DRAWINGS)
            for (unsigned k = 0; k < v->entry_extra_count; k++) v->large_entry_extra += !v->entry_extra_seen[k];
        v->entry_extra_count = 0;
    }
    if (!ob->large || ob->in_scroll || !oam || !io || !(io[IO_LCDC] & 0x02u) || !v->rom || v->large_room_bare) return;   /* no floor to stand them on */
    const unsigned height = (io[IO_LCDC] & 0x04u) ? 16u : 8u;
    const large_object_frame *f = ev_large_drawing_shown(v, ob->group, ob->room);
    /* The entry shown at the scroll's end, against the game's drawing of the room: the one on screen, or the one it
     * has just made. */
    const large_object_frame *latest = &v->large_objects[(v->large_objects_head + LARGE_OBJECT_FRAMES - 1u) % LARGE_OBJECT_FRAMES];
    if (v->pose_verify && v->large_entry_shown_at == v->frame) {
        const large_object_frame *judged = f ? f : (latest->valid && latest->kept_at + 1u == v->frame && latest->group == ob->group && latest->room == ob->room) ? latest : NULL;
        if (judged) check_entry_people(v, judged, height);
        note_entry_extra(v);
    }
    if (!f) {
        v->large_object_frames_unmatched++;
        /* Right after a scroll into the room, the OAM on screen is one the
         * game wrote while scrolling, which no drawing kept matches.  The
         * drawing the game has just made of this room, whose wOam goes on
         * screen next, gives meanwhile the sprites the band lacks
         * (scroll_sprite_lacking), placed in the world as the game placed
         * them; the OAM on screen keeps the others, which the core's image
         * and the edge overlay draw.  Before the game draws the room, none. */
        const large_object_frame *n = latest;
        if (!v->large_after_scroll || v->frame - v->large_entry_shown_at >= LARGE_OBJECT_FRAMES || !n->valid || n->kept_at + 1u != v->frame
            || n->group != ob->group || n->room != ob->room) return;
        const int dx = (int)(ob->world.origin_x + n->camera_x - ob->window_left), dy = (int)(ob->world.origin_y + n->camera_y - ob->window_top);
        for (int i = (int)n->count - 1; i >= 0; i--) {
            const OraclesObjectSprite *s = &n->sprites[i];
            if (!scroll_sprite_lacking(v, n, (unsigned)i, 0)) continue;
            draw_sprite_outside(v, s->x + dx, s->y - (int)ORACLES_ENHANCED_HUD_HEIGHT + dy, s->tile, s->attr, height, ROWS_ALL, camera_x, camera_y, 0);
            v->large_object_sprites_drawn++;
        }
        if (v->pose_verify) check_scroll_people(v, n, height, camera_x, camera_y);
        return;
    }
    v->large_after_scroll = 0;
    v->large_objects_entries = f->entries;
    if (v->pose_verify) ev_note_large_beyond(v, f, height);
    for (int i = (int)f->count - 1; i >= 0; i--) {
        const OraclesObjectSprite *s = &f->sprites[i];
        draw_sprite_outside(v, s->x, s->y - (int)ORACLES_ENHANCED_HUD_HEIGHT, s->tile, s->attr, height, ROWS_ALL, camera_x, camera_y, 0);
        if (!s->written) v->large_object_sprites_drawn++;
    }
}
