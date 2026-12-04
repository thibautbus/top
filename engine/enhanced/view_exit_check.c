/* The harness's check of the people of a large room a scroll leaves (ev_keep_large_exit, view_objects.c): judged against
 * the game's own drawing in its window and the overlay's past it, never against the objects kept. */
#include "view_internal.h"

#define EXIT_SEEN_PIXELS 8u   /* fewest pixels of a person beyond the window to judge it on a frame */

/* Whether the object `o` as the game drew it has an opaque pixel at world (wx, wy), a sprite of it other than `but`
 * (one of its entries the game writes before, which the LCD shows on top, when `before` is set). */
static int exit_seen_at(const exit_seen_object *o, int32_t wx, int32_t wy, unsigned but, int before)
{
    for (unsigned k = 0; k < o->count && (!before || k < but); k++) {
        const exit_seen_sprite *s = &o->sprites[k];
        if (k == but || !(o->valid & (1u << k)) || wx < s->x || wx >= s->x + 8 || wy < s->y || wy >= s->y + (int32_t)s->height) continue;
        const unsigned row = (unsigned)(wy - s->y), col = (unsigned)(wx - s->x);
        const unsigned line = (s->attr & 0x40u) ? s->height - 1u - row : row, bit = (s->attr & 0x20u) ? col : 7u - col;
        if (((s->data[line * 2u] >> bit) & 1u) | ((s->data[line * 2u + 1u] >> bit) & 1u)) return 1;
    }
    return 0;
}

/* One sprite of an object as the game drew it at world (x, y): its tiles and palette as they are. */
static void seen_sprite(OraclesEnhancedView *v, exit_seen_object *o, unsigned k, int32_t x, int32_t y, uint8_t tile, uint8_t attr, unsigned height)
{
    const uint8_t *palettes = oracles_guest_obj_palettes(v->guest), *bank = oracles_guest_vram(v->guest, (attr & 0x08u) ? 1u : 0u);
    if (!palettes || !bank || k >= EXIT_SEEN_SPRITES) return;
    exit_seen_sprite *s = &o->sprites[k];
    s->x = x;
    s->y = y;
    s->tile = tile;
    s->attr = attr;
    s->height = (uint8_t)height;
    memcpy(s->data, bank + (height == 16u ? (tile & 0xfeu) : tile) * 16u, height * 2u);
    memcpy(s->palette, palettes + (attr & 0x07u) * 8u, sizeof s->palette);
    o->valid |= (uint16_t)(1u << k);
    if (k >= o->count) o->count = k + 1u;
}

void ev_object_place(const uint8_t *object, uint8_t place[6])
{
    place[0] = object[ORACLES_OBJ_YH]; place[1] = object[ORACLES_OBJ_XH]; place[2] = object[ORACLES_OBJ_ZH];
    place[3] = object[ORACLES_OBJ_OAM_DATA_ADDRESS]; place[4] = object[ORACLES_OBJ_OAM_DATA_ADDRESS + 1]; place[5] = object[ORACLES_OBJ_OAM_FLAGS];
}

int ev_exit_pose_sprites(OraclesEnhancedView *v, const uint8_t *object, uint16_t before, const uint8_t *oam, const OraclesSpriteTag *tag, int window_x, int window_y,
                         OraclesObjectSprite out[ORACLES_OBJECT_SPRITES_MAX])
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const int camera_x = oracles_guest_read8(v->guest, t->camera_x), camera_y = oracles_guest_read8(v->guest, t->camera_y);
    int wx[ORACLES_OBJECT_SPRITES_MAX], wy[ORACLES_OBJECT_SPRITES_MAX];
    uint8_t wt[ORACLES_OBJECT_SPRITES_MAX], wa[ORACLES_OBJECT_SPRITES_MAX];
    unsigned written = 0;
    for (unsigned k = 0; k < tag->count && tag->first + k < 40u && written < ORACLES_OBJECT_SPRITES_MAX; k++) {
        const uint8_t *entry = oam + (tag->first + k) * 4u;
        if (entry[0] == 0 || entry[0] >= 160u || entry[1] == 0 || entry[1] >= 168u) continue;   /* off the LCD */
        wx[written] = window_x + (int)entry[1] - 8;
        wy[written] = window_y + (int)entry[0] - 16;
        wt[written] = entry[2];
        wa[written++] = entry[3];
    }
    if (!written || !v->rom) return 0;
    const uint16_t blocks[2] = { before, (uint16_t)(object[ORACLES_OBJ_OAM_DATA_ADDRESS] | object[ORACLES_OBJ_OAM_DATA_ADDRESS + 1] << 8) };
    for (unsigned c = 0; c < 2u; c++) {
        if (!blocks[c] || (c && blocks[1] == blocks[0])) continue;
        const OraclesObjectPlace place = { object[ORACLES_OBJ_YH], object[ORACLES_OBJ_XH], object[ORACLES_OBJ_ZH], (uint8_t)camera_y, (uint8_t)camera_x,
                                           object[ORACLES_OBJ_OAM_FLAGS], object[ORACLES_OBJ_OAM_TILE_INDEX_BASE] };
        OraclesObjectSprite built[ORACLES_OBJECT_SPRITES_MAX];
        const int n = oracles_object_sprites_pose(t, v->rom, v->rom_size, &place, blocks[c], built, ORACLES_OBJECT_SPRITES_MAX);
        if (n < (int)written) continue;
        /* Moved by what puts its first entry written on one of its sprites, every other entry written on another. */
        for (int a = 0; a < n; a++) {
            if (built[a].tile != wt[0] || built[a].attr != wa[0]) continue;
            const int dx = wx[0] - (camera_x + built[a].x), dy = wy[0] - (camera_y + built[a].y);
            unsigned met = 1;
            for (unsigned w = 1; w < written; w++) {
                int found = 0;
                for (int b = 0; b < n && !found; b++)
                    found = built[b].tile == wt[w] && built[b].attr == wa[w] && camera_x + built[b].x + dx == wx[w] && camera_y + built[b].y + dy == wy[w];
                met += (unsigned)found;
            }
            if (met != written) continue;
            for (int b = 0; b < n; b++) {
                out[b] = built[b];
                out[b].x = (int16_t)(camera_x + built[b].x + dx);
                out[b].y = (int16_t)(camera_y + built[b].y + dy);
            }
            return n;
        }
    }
    return 0;
}

void ev_note_large_beyond(OraclesEnhancedView *v, const large_object_frame *f, unsigned height)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    v->exit_beyond_next_count = 0;
    v->exit_beyond_next_at = v->frame;
    memcpy(v->exit_beyond_next_oam, f->oam, sizeof v->exit_beyond_next_oam);
    v->exit_beyond_next_dx = ob->world.origin_x + f->camera_x - ob->window_left;
    v->exit_beyond_next_dy = ob->world.origin_y + f->camera_y - ob->window_top;
    for (unsigned i = 0; i < f->count; i++) {
        const uint8_t key = f->object_of[i];
        const unsigned kind = key >> 4u;
        if (key == 0xffu || kind < ORACLES_OBJECT_KIND_INTERACTION || kind > ORACLES_OBJECT_KIND_PART) continue;
        const uint8_t *object = oracles_guest_object(v->guest, key & 0x0fu, kind);
        if (!object || (object[ORACLES_OBJ_ENABLED] & 3u) == 3u) continue;
        if (kind == ORACLES_OBJECT_KIND_INTERACTION && object[ORACLES_OBJ_ID] == INTERAC_ERA_OR_SEASON_INFO) continue;
        unsigned n = 0, rank = 0;
        while (n < v->exit_beyond_next_count && v->exit_beyond_next[n].key != key) n++;
        for (unsigned j = 0; j < i; j++) rank += f->object_of[j] == key;
        if (n == ORACLES_OBJECT_RECORDS) continue;
        exit_seen_object *o = &v->exit_beyond_next[n];
        if (n == v->exit_beyond_next_count) {
            v->exit_beyond_next_count++;
            memset(o, 0, sizeof *o);
            o->key = key;
            for (unsigned k = 0; k < f->place_count; k++)   /* as the drawing placed it, not as it stands since */
                if (f->place_key[k] == key) memcpy(o->place, f->place[k], sizeof o->place);
        }
        const OraclesObjectSprite *s = &f->sprites[i];
        seen_sprite(v, o, rank, ob->window_left + s->x, ob->window_top + s->y - (int32_t)ORACLES_ENHANCED_HUD_HEIGHT, s->tile, s->attr, height);
    }
}

/* Each object of `list` looked for where it was drawn, beyond the game's window in the band: those under another of
 * the room's people left out, where the game's order of a frame (it alternates some) is not judged. */
static void judge_exit_objects(OraclesEnhancedView *v, exit_seen_object *list, unsigned count, int beyond, int32_t camera_x, int32_t camera_y)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    const int32_t wl = ob->window_left, wt = ob->window_top;
    for (unsigned n = 0; n < count; n++) {
        exit_seen_object *o = &list[n];
        if (o->moved) continue;
        unsigned seen = 0, found = 0;
        for (unsigned k = 0; k < o->count; k++) {
            if (!(o->valid & (1u << k))) continue;
            const exit_seen_sprite *s = &o->sprites[k];
            for (unsigned row = 0; row < s->height; row++) {
                const unsigned line = (s->attr & 0x40u) ? s->height - 1u - row : row;
                for (unsigned col = 0; col < 8u; col++) {
                    const unsigned bit = (s->attr & 0x20u) ? col : 7u - col;
                    const unsigned colour = ((s->data[line * 2u] >> bit) & 1u) | (((s->data[line * 2u + 1u] >> bit) & 1u) << 1);
                    const int32_t wx = s->x + (int32_t)col, wy = s->y + (int32_t)row;
                    if (!colour || (wx >= wl && wx < wl + (int32_t)ORACLES_ENHANCED_CORE_WIDTH && wy >= wt && wy < wt + (int32_t)ORACLES_ENHANCED_AREA_HEIGHT)) continue;
                    const int32_t px = wx - camera_x, py = wy - camera_y;
                    if (px < 0 || px >= (int32_t)v->size.width || py < 0 || py >= (int32_t)v->band_height) continue;
                    if (exit_seen_at(o, wx, wy, k, 1)) continue;   /* its own sprite written before covers it */
                    int under = 0;
                    for (unsigned m = 0; m < v->exit_seen_count && !under; m++) under = (beyond || m != n) && v->exit_seen[m].key != o->key && exit_seen_at(&v->exit_seen[m], wx, wy, EXIT_SEEN_SPRITES, 0);
                    for (unsigned m = 0; m < v->exit_beyond_count && !under; m++) under = v->exit_beyond[m].key != o->key && exit_seen_at(&v->exit_beyond[m], wx, wy, EXIT_SEEN_SPRITES, 0);
                    if (under) continue;
                    const uint32_t rgb = (uint32_t)(s->palette[colour * 2u] | (s->palette[colour * 2u + 1u] << 8)) & 0x7fffu;
                    seen++;
                    found += *ev_band_pixel(v, (unsigned)px, (unsigned)py) == oracles_enhanced_faded_pixel(v->colours, rgb, v->fade_effective);
                }
            }
        }
        if (seen < EXIT_SEEN_PIXELS) continue;
        if (!o->judged) { o->judged = 1; v->large_exit_people++; v->large_exit_beyond += beyond != 0; }
        if (found * 10u < seen * 9u) v->large_exit_missing++;
    }
}

/* With the harness's check, through a scroll out of a large room: each object
 * of the room the game froze (mode 2) as the game last drew it in its window,
 * by the live OAM's tags, sprite by sprite (an entry it writes off the LCD, a
 * person leaving by the top, keeps the last one seen; one it leaves out, past its
 * screen, is built in the pose the others show), its tiles and palette,
 * placed in the world by the window; and those the overlay drew past the
 * window at the last frame of play, while the scroll leaves them as they
 * stood.  Beyond the window in the band, each is looked for at that place, at
 * fewer than nine tenths of its pixels found a frame that lacks it.  The
 * reference is the game's own drawing and the overlay's, not the objects kept
 * (ev_keep_large_exit). */
void ev_check_large_exit(OraclesEnhancedView *v, int32_t camera_x, int32_t camera_y)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    if (!v->pose_verify) return;
    if (!ob->in_scroll || !ob->large_grid) { v->exit_seen_scroll = 0; return; }
    if (v->exit_seen_scroll < 0) return;   /* a state loaded during the scroll: none of it was kept */
    if (!v->exit_seen_scroll) {
        v->exit_seen_scroll = 1;
        v->exit_seen_count = 0;
        /* The overlay's drawing at the last frame of play, a frame or two before the scroll's first. */
        const int fresh = v->frame - v->exit_beyond_next_at <= 3u;
        v->exit_beyond_count = fresh ? v->exit_beyond_next_count : 0u;
        memcpy(v->exit_beyond, v->exit_beyond_next, v->exit_beyond_count * sizeof v->exit_beyond[0]);
        memcpy(v->exit_beyond_oam, v->exit_beyond_next_oam, sizeof v->exit_beyond_oam);
        v->exit_beyond_dx = v->exit_beyond_next_dx;
        v->exit_beyond_dy = v->exit_beyond_next_dy;
        v->exit_beyond_shifted = 0;
    }
    const uint8_t *oam = oracles_guest_oam(v->guest), *io = oracles_guest_io(v->guest);
    if (!v->live_sprites || !oam || !io) return;
    const unsigned height = (io[IO_LCDC] & 0x04u) ? 16u : 8u;
    /* The overlay placed them by the window, which a moving camera leaves a frame off the drawing's: once the game's own
     * drawing of the scroll is on screen, they stand in the room's place, as the game draws its own. */
    if (!v->exit_beyond_shifted && memcmp(oam, v->exit_beyond_oam, sizeof v->exit_beyond_oam) != 0) {
        v->exit_beyond_shifted = 1;
        for (unsigned n = 0; n < v->exit_beyond_count; n++)
            for (unsigned k = 0; k < v->exit_beyond[n].count; k++) { v->exit_beyond[n].sprites[k].x += v->exit_beyond_dx; v->exit_beyond[n].sprites[k].y += v->exit_beyond_dy; }
    }
    /* Those past the window as the scroll started: judged while the scroll leaves them where and as they stood (the game
     * hides them once off its screen, which the band does not), with the tiles and palettes the game draws its own with
     * now. */
    for (unsigned n = 0; n < v->exit_beyond_count; n++) {
        exit_seen_object *o = &v->exit_beyond[n];
        for (unsigned k = 0; k < o->count; k++)
            if (o->valid & (1u << k)) seen_sprite(v, o, k, o->sprites[k].x, o->sprites[k].y, o->sprites[k].tile, o->sprites[k].attr, o->sprites[k].height);
        const uint8_t *object = oracles_guest_object(v->guest, o->key & 0x0fu, o->key >> 4u);
        uint8_t place[6] = { 0 };
        if (object) ev_object_place(object, place);
        if (!o->moved && (!object || (object[ORACLES_OBJ_ENABLED] & 3u) != 2u || memcmp(place, o->place, sizeof place) != 0)) {
            o->moved = 1;
            if (o->judged) continue;
            v->large_exit_moved++;
        }
    }
    OraclesSpriteTag tags[ORACLES_SPRITE_TAGS];
    const unsigned tag_count = oracles_sprites_tags_for_oam(v->live_sprites, oam, tags, ORACLES_SPRITE_TAGS);
    uint8_t written[ORACLES_OBJECT_RECORDS] = { 0 };
    for (unsigned i = 0; i < tag_count; i++) {
        const OraclesSpriteTag *tag = &tags[i];
        /* A person's own entries alone: its shadow, grass and puddle, tags of their own under the same key (a shadow
         * written one frame in two would stand for the person on those frames), are not judged. */
        if (tag->terrain_effect || tag->kind < ORACLES_OBJECT_KIND_INTERACTION || tag->kind > ORACLES_OBJECT_KIND_PART) continue;
        const uint8_t *object = oracles_guest_object(v->guest, tag->slot, tag->kind);
        if (!object || (object[ORACLES_OBJ_ENABLED] & 3u) != 2u) continue;
        if (tag->kind == ORACLES_OBJECT_KIND_INTERACTION && object[ORACLES_OBJ_ID] == INTERAC_ERA_OR_SEASON_INFO) continue;
        const uint8_t key = (uint8_t)(tag->kind << 4 | (tag->slot & 0x0fu));
        unsigned n = 0;
        while (n < v->exit_seen_count && v->exit_seen[n].key != key) n++;
        if (n == ORACLES_OBJECT_RECORDS) continue;
        exit_seen_object *o = &v->exit_seen[n];
        if (n == v->exit_seen_count) { v->exit_seen_count++; memset(o, 0, sizeof *o); o->key = key; }
        /* The entries it put on the LCD, in the game's order: where they all stand where some of the last seen stood,
         * those are seen again and the others kept (a person leaving by the top, whose entries off the LCD the game
         * writes at y 0 or leaves out); otherwise they are its drawing now. */
        written[n] = 1;
        exit_seen_object now;
        memset(&now, 0, sizeof now);
        unsigned kept = 0;
        for (unsigned k = 0; k < tag->count && tag->first + k < 40u && now.count < EXIT_SEEN_SPRITES; k++) {
            const uint8_t *entry = oam + (tag->first + k) * 4u;
            if (entry[0] == 0 || entry[0] >= 160u || entry[1] == 0 || entry[1] >= 168u) continue;   /* off the LCD */
            const int32_t x = ob->window_left + (int32_t)entry[1] - 8, y = ob->window_top + (int32_t)entry[0] - 16 - (int32_t)ORACLES_ENHANCED_HUD_HEIGHT;
            unsigned m = 0;
            while (m < o->count && !((o->valid & (1u << m)) && o->sprites[m].x == x && o->sprites[m].y == y && o->sprites[m].tile == entry[2] && o->sprites[m].attr == entry[3])) m++;
            if (m < o->count) { seen_sprite(v, o, m, x, y, entry[2], entry[3], height); kept++; }
            seen_sprite(v, &now, now.count, x, y, entry[2], entry[3], height);
        }
        /* Entries of its own the game leaves out (past its screen, a person half out of it): all its sprites as its pose
         * builds them, in the pose the entries written show (the game animates some through the scroll), in the block's
         * order, the game's (the first on top). */
        OraclesObjectSprite built[ORACLES_OBJECT_SPRITES_MAX];
        const int builds = now.count ? ev_exit_pose_sprites(v, object, o->block_before, oam, tag, (int)(ob->window_left - ob->world.origin_x), (int)(ob->window_top - ob->world.origin_y), built) : 0;
        if (builds > (int)now.count) {
            memset(&now, 0, sizeof now);
            for (int b = 0; b < builds && now.count < EXIT_SEEN_SPRITES; b++)
                seen_sprite(v, &now, now.count, ob->world.origin_x + built[b].x, ob->world.origin_y + built[b].y - (int32_t)ORACLES_ENHANCED_HUD_HEIGHT, built[b].tile, built[b].attr, height);
            kept = 0;
        }
        if (now.count && kept < now.count) { now.key = key; now.judged = o->judged; now.block_before = o->block_before; *o = now; }
    }
    for (unsigned n = 0; n < v->exit_seen_count; n++) {
        const uint8_t *object = oracles_guest_object(v->guest, v->exit_seen[n].key & 0x0fu, v->exit_seen[n].key >> 4u);
        if (object) v->exit_seen[n].block_before = (uint16_t)(object[ORACLES_OBJ_OAM_DATA_ADDRESS] | object[ORACLES_OBJ_OAM_DATA_ADDRESS + 1] << 8);
    }
    /* Not drawn this frame though a sprite of it stands in the window: the game no longer shows it. */
    const int32_t wl = ob->window_left, wt = ob->window_top;
    for (unsigned n = 0; n < v->exit_seen_count; n++) {
        exit_seen_object *o = &v->exit_seen[n];
        for (unsigned k = 0; k < o->count && !written[n]; k++)
            if ((o->valid & (1u << k)) && o->sprites[k].x + 8 > wl && o->sprites[k].x < wl + (int32_t)ORACLES_ENHANCED_CORE_WIDTH
                && o->sprites[k].y + (int32_t)o->sprites[k].height > wt && o->sprites[k].y < wt + (int32_t)ORACLES_ENHANCED_AREA_HEIGHT) { o->count = 0; o->valid = 0; }
    }
    /* One the game has drawn on the LCD since is judged by that drawing alone. */
    for (unsigned n = 0; n < v->exit_beyond_count; n++)
        for (unsigned m = 0; m < v->exit_seen_count; m++)
            if (v->exit_seen[m].key == v->exit_beyond[n].key && v->exit_seen[m].valid) v->exit_beyond[n].valid = 0;
    judge_exit_objects(v, v->exit_seen, v->exit_seen_count, 0, camera_x, camera_y);
    judge_exit_objects(v, v->exit_beyond, v->exit_beyond_count, 1, camera_x, camera_y);
}

void oracles_enhanced_view_large_exit_people(const OraclesEnhancedView *v, unsigned *people, unsigned *beyond, unsigned *moved, unsigned *missing)
{
    *people = v->large_exit_people;
    *beyond = v->large_exit_beyond;
    *moved = v->large_exit_moved;
    *missing = v->large_exit_missing;
}
