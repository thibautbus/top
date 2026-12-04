#include "view_internal.h"

#define ANIMATION_RENDERS_PER_FRAME 3u   /* neighbours rendered again for their own tiles alone, per frame: the others wait a frame */
#define RENDER_WAIT_LIMIT 4u             /* frames such a render waits at most for the budget */
#define FULL_FADE_PALETTES 6u            /* palettes all black (or all white), the others unchanged: a full fade */

#define TILES_SETTLING_FRAMES 8u   /* frames of play after a load where the vblank queue still writes the room's own graphics */

/* ---- the room Link is in ------------------------------------------------------------------- */

/* Whether an entry's terrain is shown: a valid one, one being run again
 * after a season change included.  Past the game's fade its season is the old
 * one until the ghost delivers the new: deliberately, the old
 * season stands for that moment rather than a black
 * room, the less abrupt of the two. */
/* A room run again stays drawn through one failed run; the second drops it (record_failure). */
int ev_entry_drawable(const OraclesEnhancedView *v, const entry *e)
{
    (void)v;
    return e && e->valid;
}

/* In normal play on the map, the room's terrain from the live VRAM (objects
 * left out).  During the scroll that follows, the game rewrites its map with
 * the destination row by row, so only this render can fill the part of the
 * room the game's window leaves behind, when the cache has no entry for the
 * room (the entry, computed back from a neighbour, is preferred). */
/* The object of a tag, in the live instance: NULL for Link, the companion and
 * the items, and for an object that persists across rooms (mode 3), which the
 * live instance draws wherever Link goes. */
static const uint8_t *live_room_object(OraclesEnhancedView *v, const OraclesSpriteTag *tag)
{
    if (tag->kind < 1u || tag->kind > 3u) return NULL;
    const uint8_t *object = oracles_guest_object(v->guest, tag->slot, tag->kind);
    if (!object || (object[ORACLES_OBJ_ENABLED] & 3u) == 3u) return NULL;
    return object;
}

int ev_live_room_objects_oam(OraclesEnhancedView *v, uint8_t out[160], OraclesSpriteTag kept[ORACLES_SPRITE_TAGS], unsigned *kept_count)
{
    memset(out, 0, 160);
    *kept_count = 0;
    const uint8_t *oam = oracles_guest_oam(v->guest);
    if (!v->live_sprites || !oam) return 0;
    OraclesSpriteTag tags[ORACLES_SPRITE_TAGS];
    const unsigned count = oracles_sprites_tags_for_oam(v->live_sprites, oam, tags, ORACLES_SPRITE_TAGS);
    int any = 0;
    for (unsigned i = 0; i < count; i++) {
        if (!live_room_object(v, &tags[i])) continue;
        kept[(*kept_count)++] = tags[i];
        for (unsigned n = 0; n < tags[i].count && tags[i].first + n < 40u; n++) {
            memcpy(out + (tags[i].first + n) * 4u, oam + (tags[i].first + n) * 4u, 4u);
            any = 1;
        }
    }
    return any;
}

int ev_live_entry_is_room_object(OraclesEnhancedView *v, unsigned index)
{
    const uint8_t *oam = oracles_guest_oam(v->guest);
    if (!v->live_sprites || !oam) return 0;
    OraclesSpriteTag tags[ORACLES_SPRITE_TAGS];
    const unsigned count = oracles_sprites_tags_for_oam(v->live_sprites, oam, tags, ORACLES_SPRITE_TAGS);
    for (unsigned i = 0; i < count; i++)
        if (index >= tags[i].first && index < (unsigned)tags[i].first + tags[i].count) return live_room_object(v, &tags[i]) != NULL;
    return 0;
}

void ev_capture_source_terrain(OraclesEnhancedView *v)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    if (ob->in_transition || ob->large_grid) return;   /* a large room keeps its own whole capture */
    /* The capture of the room a scroll came from is kept until the ghost has
     * delivered that room: it is what stands beside the room entered meanwhile. */
    if (v->source_valid && v->have_came_from && v->source_group == v->observer.ref_group && v->source_room == v->came_from_room) {
        const entry *e = ev_find_entry(v, v->source_group, v->source_room);
        if (!ev_entry_drawable(v, e)) return;
    }
    v->source_valid = 0;
    if (!ob->playing || ob->cutscene || !ev_on_map(v) || !oracles_ghost_primeable(v->guest, NULL)) return;
    ev_refresh_colours(v);
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const uint8_t *regs = oracles_guest_ptr(v->guest, t->gfx_regs3, 6);
    OraclesPpuInput in;
    /* With the neighbours' objects drawn, the room's own objects are in the
     * capture as the game draws them: it becomes the image of the room when a
     * scroll leaves it.  Link, his companion and his items are left out. */
    uint8_t objects_oam[160];
    const int with_objects = v->neighbour_objects && ev_live_room_objects_oam(v, objects_oam, v->source_tags, &v->source_tag_count);
    in.vram = oracles_guest_vram(v->guest, 0);
    in.oam = with_objects ? objects_oam : oracles_guest_oam(v->guest);
    in.bg_palettes = oracles_guest_bg_palettes(v->guest);
    in.obj_palettes = oracles_guest_obj_palettes(v->guest);
    in.colours = v->raw_colours;   /* RGB555: the compose fades it with the game and converts it */
    if (!regs || !in.vram || !in.oam || !in.bg_palettes || !in.obj_palettes) return;
    const OraclesPpuRegs r = { (uint8_t)(with_objects ? (regs[0] | 0x82u) : ((regs[0] | 0x80u) & ~0x02u)), regs[1], regs[2], regs[3], regs[4] };
    /* Its render waits until it is read (ev_source_area), from these inputs: most captures are never read. */
    v->source_render_regs = r;
    memcpy(v->source_oam, in.oam, sizeof v->source_oam);
    memcpy(v->source_obj_palettes, in.obj_palettes, sizeof v->source_obj_palettes);
    if (!with_objects) v->source_tag_count = 0;
    /* Its objects' records, numbered by the room's entry: which of them the
     * room's capture shows, once a scroll leaves it (view_objects.c). */
    v->source_object_count = with_objects ? oracles_objects_snapshot(v->live_objects, v->source_objects, ORACLES_OBJECT_RECORDS) : 0;
    v->source_area_pending = 1;
    ev_scroll_keep_capture(v, &r, in.bg_palettes);
    v->source_shown_version = 0;
    v->source_group = v->observer.ref_group;
    v->source_room = v->observer.ref_room;
    v->source_left = ob->window_left;
    v->source_top = ob->window_top;
    v->source_epoch = ob->epoch;
    v->source_pipeline = v->colours_pipeline;
    v->source_valid = 1;
}

const uint32_t *ev_source_area(OraclesEnhancedView *v)
{
    if (!v->source_area_pending) return v->source_area;
    v->source_area_pending = 0;
    OraclesPpuInput in;
    in.vram = v->source_vram;   /* bank 0 then bank 1, as the capture copied them */
    in.oam = v->source_oam;
    in.bg_palettes = v->source_palettes;
    in.obj_palettes = v->source_obj_palettes;
    in.colours = v->raw_colours;
    for (unsigned ly = 0; ly < ORACLES_PPU_HEIGHT; ly++) in.lines[ly] = v->source_render_regs;
    const unsigned first = ORACLES_PPU_HEIGHT - ORACLES_GHOST_AREA_HEIGHT;
    oracles_ppu_render_wide_lines(&in, v->hybrid_frame, ORACLES_PPU_WIDTH, first, ORACLES_PPU_HEIGHT);   /* the game area only */
    memcpy(v->source_area, v->hybrid_frame + first * ORACLES_PPU_WIDTH, sizeof v->source_area);
    return v->source_area;
}

/* The capture stands for the room being left during its scrolling
 * transition, and, once the scroll is over, for that room beside the one
 * entered until the ghost has delivered it. */
int ev_source_is_scroll_source(const OraclesEnhancedView *v)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    if (!v->source_valid || v->source_pipeline != v->colours_pipeline || v->source_epoch != ob->epoch || v->source_group != v->observer.ref_group) return 0;
    if (ob->in_scroll) return v->source_room == v->observer.ref_room;
    return v->have_came_from && v->source_room == v->came_from_room;
}

/* ---- rendering the neighbours --------------------------------------------------------------- */

/* A neighbour whose tileset is the one the live room has loaded is rendered
 * from its own map with the live tiles and palettes, so its animated tiles
 * (water, flowers, torches) move in step with the room's; rendered again
 * whenever the live tiles or palettes change.  Otherwise the ghost's render. */
/* Which tiles the live VRAM animates: compared with the previous frame of
 * normal play under the same tileset. */
void ev_track_animated_tiles(OraclesEnhancedView *v)
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const uint8_t gfx = oracles_guest_read8(v->guest, t->tileset_gfx);
    const uint8_t *vram0 = oracles_guest_vram(v->guest, 0), *vram1 = oracles_guest_vram(v->guest, 1);
    v->have_live_tiles_hash = 0;
    if (!vram0 || !vram1) return;
    /* The live tiles change once a frame at most: hashed here once, for the
     * renders of every neighbour of the same tileset this frame. */
    v->live_tiles_hash = oracles_guest_hash(vram1, TILE_DATA_BYTES, oracles_guest_hash(vram0, TILE_DATA_BYTES, ORACLES_HASH_SEED));
    v->have_live_tiles_hash = 1;
    if (gfx != v->animated_tileset_gfx) {
        memset(v->animated, 0, sizeof v->animated); memset(v->tile_changes, 0, sizeof v->tile_changes);
        v->animated_tileset_gfx = gfx; v->have_live_tiles_prev = 0;
    }
    /* A text box loads its font, a menu its tiles: not frames of play. */
    const int text = oracles_guest_read8(v->guest, t->text_is_active) != 0, menu = oracles_guest_read8(v->guest, t->opened_menu_type) != 0;
    if (v->observation.in_transition || !v->observation.playing || text || menu) {
        v->have_live_tiles_prev = 0;
        v->tiles_settling = TILES_SETTLING_FRAMES;
        return;
    }
    /* The graphics a room owns (a shop's sign, a house's front) reach the
     * VRAM through the vblank queue, a few frames after the scroll has
     * ended, on frames of play: counted as changes they would look animated
     * after two entries, and a neighbour of the same tileset would take the
     * live room's sign for its own.  The frames that follow a load are not
     * counted; a tile that truly animates is counted on the frames after. */
    if (v->tiles_settling) v->tiles_settling--;
    if (v->have_live_tiles_prev && !v->tiles_settling) {
        for (unsigned bank = 0; bank < 2; bank++) {
            const uint8_t *now = bank ? vram1 : vram0, *prev = v->live_tiles_prev + bank * ORACLES_GHOST_TILE_BYTES;
            for (unsigned tile = 0; tile < 384u; tile++)
                if (memcmp(now + tile * 16u, prev + tile * 16u, 16u) != 0) {
                    uint8_t *changes = &v->tile_changes[bank * 384u + tile];
                    if (*changes < 255u) (*changes)++;
                    if (*changes >= 2u) v->animated[(bank * 384u + tile) >> 3] |= (uint8_t)(1u << ((bank * 384u + tile) & 7u));
                }
        }
    }
    memcpy(v->live_tiles_prev, vram0, ORACLES_GHOST_TILE_BYTES);
    memcpy(v->live_tiles_prev + ORACLES_GHOST_TILE_BYTES, vram1, ORACLES_GHOST_TILE_BYTES);
    v->have_live_tiles_prev = 1;
}

/* Each cached neighbour's own tile animation, as many steps as the game took
 * for its own room (normal play: bit 0 of wScrollMode), written into the
 * neighbour's tiles.  A neighbour in step with the live room is
 * advanced too, its render taking the live tiles meanwhile. */
void ev_advance_neighbour_animations(OraclesEnhancedView *v)
{
    ev_poses_advance(v);   /* their objects' poses, at the live game's updates of its own (view_poses.c) */
    /* As many steps as the game took since the last composition: none on a
     * frame whose logic ran long past the vblank, two on the next. */
    unsigned steps = v->animation_steps_counted ? v->animation_steps : 1u;
    v->animation_steps = 0;
    if (steps > ANIMATION_STEPS_MAX) steps = ANIMATION_STEPS_MAX;
    if (!v->rom || !v->observation.playing) return;
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    /* During a scroll the game's animation stands still, and so does this
     * one, unless the view runs the scroll's (view_scroll.c): the neighbours
     * of another animation then go on a step a frame, their streams that
     * follow the live room's following the view's. */
    const int scroll = v->shown_active;
    if (!scroll && !(oracles_guest_read8(v->guest, t->scroll_mode) & 0x01u)) return;
    if (scroll) steps = 1u;
    const uint8_t gfx = oracles_guest_read8(v->guest, t->tileset_gfx), animation = oracles_guest_read8(v->guest, t->tileset_animation);
    OraclesAnimationState live;
    if (scroll) live = v->scroll.now;
    else oracles_animation_read(v->guest, &live);
    const uint8_t *live_vram[2] = { ev_shown_vram(v, 0), ev_shown_vram(v, 1) };
    const uint32_t key = 0x80000000u | (uint32_t)v->observation.group << 16 | (uint32_t)v->observation.room << 8 | animation;
    for (unsigned i = 0; i < v->slot_count; i++) {
        entry *e = &v->slots[i];
        if (!e->used || !e->valid) continue;
        const int in_step = e->tileset_gfx == gfx && e->animation.tileset_animation == animation;
        if (scroll && in_step) continue;   /* drawn with the view's tiles; its own count stays the game's */
        /* Its streams that follow the live room's are not stepped by their own
         * count: their steps and their images come from the following below,
         * on the frame the live VRAM takes the twin's copy. */
        const unsigned followed = e->align_key == key ? oracles_animation_followed_streams(&e->follow) : 0u;
        int copied = 0;
        for (unsigned step = 0; step < steps && copied >= 0; step++) {
            const int c = oracles_animation_step_except(&e->animation, followed, t, v->rom, v->rom_size, e->tiles, e->own_animated);
            copied = c < 0 ? -1 : copied + c;
        }
        if (copied < 0) { e->animation.tileset_animation = 0xffu; continue; }   /* data it cannot read: left still */
        if (copied) {
            e->animation_version++;
            v->own_animation_copies++;
            if (e->tileset_gfx != gfx || e->animation.tileset_animation != animation) v->other_animation_copies++;
        }
        /* Its streams that run the same loop as the live room's follow them,
         * step for step, after this frame's own step: matched when it
         * arrives and when the room in play changes. */
        if (in_step) continue;
        if (e->align_key != key) {
            v->streams_matched += oracles_animation_match(&e->animation, &live, t, v->rom, v->rom_size, &e->follow);
            e->align_key = key;
        }
        if (!e->follow.count) continue;
        if (oracles_animation_follow(&e->animation, &live, &e->follow, t, v->rom, v->rom_size, e->tiles, e->own_animated, live_vram)) {
            e->animation_version++;
            v->streams_followed++;
        }
    }
}

/* The live room's animation handed to its own entry as it becomes a
 * neighbour: the game's state, and the live tiles its animation writes,
 * which are then its own and no longer the ghost's. */
void ev_hand_live_animation(OraclesEnhancedView *v, entry *e)
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const uint8_t *vram0 = oracles_guest_vram(v->guest, 0), *vram1 = oracles_guest_vram(v->guest, 1);
    if (!vram0 || !vram1 || e->tileset_gfx != oracles_guest_read8(v->guest, t->tileset_gfx)) return;
    oracles_animation_read(v->guest, &e->animation);
    e->image_count = oracles_animation_images(&e->animation, t, v->rom, v->rom_size, e->image_tiles, e->image_sources, ENTRY_ANIMATION_IMAGES);
    for (unsigned k = 0; k < e->image_count; k++) {
        const unsigned bank = e->image_tiles[k] / 384u, tile = e->image_tiles[k] % 384u;
        memcpy(e->tiles + bank * ORACLES_GHOST_TILE_BYTES + tile * 16u, (bank ? vram1 : vram0) + tile * 16u, 16u);
        e->own_animated[e->image_tiles[k] >> 3] |= (uint8_t)(1u << (e->image_tiles[k] & 7u));
    }
    e->animation_version++;
}

/* The game's palette fade as displayed: the offset the palette thread
 * added to every channel of the tileset's base palettes
 * (w2TilesetBgPalettes) to make the live ones (updateFadingPalettes:
 * saturated to white or black past the range).  An unsaturated channel
 * shows the offset exactly: the offset most channels agree on (a palette
 * set apart from the base by other code, white in Seasons' outdoors, is
 * outvoted); channels all saturated are a full fade. */
int ev_displayed_fade(const uint8_t live[64], const uint8_t base[64])
{
    /* A full fade that spares a palette or two: the Maku Tree's remote voice
     * (remoteMakuCutscene) fades the screen to black, then puts the text
     * box's palette back, in the base palettes too; its unchanged channels
     * would outvote the black ones, which do not vote. */
    unsigned black_palettes = 0, white_palettes = 0, same_palettes = 0;
    for (unsigned p = 0; p < 8u; p++) {
        if (memcmp(live + p * 8u, base + p * 8u, 8u) == 0) { same_palettes++; continue; }
        unsigned black_colours = 0, white_colours = 0;
        for (unsigned c = 0; c < 4u; c++) {
            const unsigned colour = (unsigned)(live[p * 8u + c * 2u] | (live[p * 8u + c * 2u + 1u] << 8)) & 0x7fffu;
            black_colours += colour == 0u;
            white_colours += colour == 0x7fffu;
        }
        black_palettes += black_colours == 4u;
        white_palettes += white_colours == 4u;
    }
    if (black_palettes >= FULL_FADE_PALETTES && black_palettes + same_palettes == 8u) return -32;
    if (white_palettes >= FULL_FADE_PALETTES && white_palettes + same_palettes == 8u) return 31;
    unsigned votes[63] = { 0 }, white = 0, black = 0;
    for (unsigned i = 0; i < 32u; i++) {
        const unsigned a = (unsigned)(live[i * 2u] | (live[i * 2u + 1u] << 8)), b = (unsigned)(base[i * 2u] | (base[i * 2u + 1u] << 8));
        for (unsigned shift = 0; shift < 15u; shift += 5u) {
            const int l = (int)((a >> shift) & 31u), d = l - (int)((b >> shift) & 31u);
            if (l == 31) white++;
            else if (l == 0) black++;
            else votes[d + 31]++;
        }
    }
    int best = 0;
    unsigned best_votes = 0;
    for (int d = 0; d <= 31; d++)
        for (int sign = 1; sign >= -1; sign -= 2) {
            const int o = d * sign;
            if (votes[o + 31] > best_votes) { best_votes = votes[o + 31]; best = o; }
        }
    if (best_votes) return best;
    if (white && !black) return 31;
    if (black && !white) return -32;
    return 0;
}

int oracles_enhanced_capture_blank(const uint8_t bg_palettes[64], const uint8_t base_palettes[64], int kept_offset, const uint32_t *area, unsigned pixels)
{
    /* Palettes equal to the base are no fade, even all white or all black
     * (3:f0 and 3:f2 of Ages, whose own palettes are white): every channel
     * saturated would read as a full fade. */
    const int fade = memcmp(bg_palettes, base_palettes, 64u) == 0 ? 0 : ev_displayed_fade(bg_palettes, base_palettes);
    if (fade - kept_offset > 2 || fade - kept_offset < -2) return 1;
    unsigned same = 0;
    for (unsigned i = 0; area && i < pixels; i++) if (area[i] == area[0]) same++;
    return area && pixels && same > pixels * 9u / 10u;
}

/* Read off the palettes on screen rather than from the thread, which is a
 * frame ahead of the hardware and forgets its offset once a fade ends,
 * while the palettes stay white until the next room's are loaded. */
void ev_track_fade(OraclesEnhancedView *v)
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const uint8_t *live = oracles_guest_bg_palettes(v->guest), *base = oracles_guest_ptr(v->guest, t->tileset_bg_palettes, 64u);
    v->fade_effective = live && base ? ev_displayed_fade(live, base) : 0;
}

#define WASHED_OUT_STEPS 2   /* a fade this close to white or black shows the faintest outlines at most */

/* Every colour the sprites can show (colour 0 is transparent) as close to white, or to black, every channel: the
 * scenes that fade the background alone (the time portal, a voice from afar) keep the sprites lit over it. */
static int sprites_washed(OraclesGuest *guest, int white)
{
    const uint8_t *obj = oracles_guest_obj_palettes(guest);
    if (!obj) return 0;
    for (unsigned p = 0; p < 8u; p++)
        for (unsigned c = 1; c < 4u; c++) {
            const unsigned colour = (unsigned)(obj[p * 8u + c * 2u] | (obj[p * 8u + c * 2u + 1u] << 8));
            for (unsigned shift = 0; shift < 15u; shift += 5u) {
                const unsigned ch = (colour >> shift) & 31u;
                if (white ? ch < 31u - WASHED_OUT_STEPS : ch > WASHED_OUT_STEPS) return 0;
            }
        }
    return 1;
}

int ev_washed_out(const OraclesEnhancedView *v)
{
    if (v->fade_effective >= 31 - WASHED_OUT_STEPS) return sprites_washed(v->guest, 1);
    if (v->fade_effective <= -32 + WASHED_OUT_STEPS) return sprites_washed(v->guest, 0);
    return 0;
}
int oracles_enhanced_view_washed_out(const OraclesEnhancedView *v) { return ev_washed_out(v); }
int oracles_enhanced_view_faded(const OraclesEnhancedView *v) { return v->fade_effective != 0; }

/* Washed out with every background palette too (ev_washed_out lets a fade spare two, the Maku Tree's remote voice
 * putting its text box's back): nothing of the world shows, its tiles of any palette. */
int ev_washed_out_whole(const OraclesEnhancedView *v)
{
    if (!ev_washed_out(v)) return 0;
    const uint8_t *bg = oracles_guest_bg_palettes(v->guest);
    if (!bg) return 0;
    const int white = v->fade_effective > 0;
    for (unsigned i = 0; i < 32u; i++) {
        const unsigned colour = (unsigned)(bg[i * 2u] | (bg[i * 2u + 1u] << 8));
        for (unsigned shift = 0; shift < 15u; shift += 5u) {
            const unsigned ch = (colour >> shift) & 31u;
            if (white ? ch < 31u - WASHED_OUT_STEPS : ch > WASHED_OUT_STEPS) return 0;
        }
    }
    return 1;
}

/* A palette set with the displayed fade applied, as the palette thread does it. */
static void faded_palettes(const uint8_t *own, int fade, uint8_t *out)
{
    for (unsigned i = 0; i < 32u; i++) {
        const unsigned c = (unsigned)(own[i * 2u] | (own[i * 2u + 1u] << 8));
        unsigned f = 0;
        for (unsigned shift = 0; shift < 15u; shift += 5u) {
            const int ch = (int)((c >> shift) & 31u) + fade;
            f |= (unsigned)(ch < 0 ? 0 : ch > 31 ? 31 : ch) << shift;
        }
        out[i * 2u] = (uint8_t)f; out[i * 2u + 1u] = (uint8_t)(f >> 8);
    }
}

/* Whether a neighbour of the live room's palette header is drawn with the
 * palettes on screen rather than its own: a smooth palette transition
 * (paletteTransitions.s, paletteFadeHandler08) leaves the room it enters at
 * its last displayed mix, 1/16 of the palette left and 15/16 of the one
 * entered, truncated (a channel up to 2 apart), until the palettes are
 * refreshed at the end of the scroll (Yoll Graveyard's edge: the last
 * dozen frames of it).  The same header, no palette thread running and every channel
 * within 2 of the neighbour's own: that tint, not another palette (the load
 * sets wTilesetPalette before it loads the palettes).  Palettes equal to its
 * own are no tint: the own path draws them and checks the render. */
static int neighbour_takes_live_palettes(OraclesEnhancedView *v, const entry *e, const uint8_t *live)
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    if (!live || e->tileset_palette != oracles_guest_read8(v->guest, t->tileset_palette)
        || oracles_guest_read8(v->guest, t->palette_thread_mode) != 0) return 0;
    int differs = 0;
    for (unsigned i = 0; i < 32u; i++) {
        const unsigned a = (unsigned)(live[i * 2u] | (live[i * 2u + 1u] << 8)), b = (unsigned)(e->bg_palettes[i * 2u] | (e->bg_palettes[i * 2u + 1u] << 8));
        for (unsigned shift = 0; shift < 15u; shift += 5u) {
            const int d = (int)((a >> shift) & 31u) - (int)((b >> shift) & 31u);
            if (d < -2 || d > 2) return 0;
            differs |= d != 0;
        }
    }
    return differs;
}

/* The room's terrain rendered by the view from what the ghost delivered:
 * its own map, tiles and palettes (the whole room, 240x176 for a large
 * one), the palettes carrying the fade the game displays.  Under the same
 * tileset as the live room, the tiles the live VRAM animates are taken
 * live, so that the water and the flowers move in step. */
/* The tiles a neighbour's map draws with, once for its map: what its render
 * takes from the live tiles is among them. */
void ev_entry_used_tiles(entry *e)
{
    memset(e->used_tiles, 0, sizeof e->used_tiles);
    const int unsigned_tiles = (e->regs3[0] & 0x10u) != 0;
    for (unsigned i = 0; i < 0x400u; i++) {
        const uint8_t n = e->bg_map[i], attr = e->bg_map[0x800u + i];
        const unsigned tile = unsigned_tiles ? n : (n < 128u ? 256u + n : n), bank = (attr >> 3) & 1u;
        e->used_tiles[(bank * 384u + tile) >> 3] |= (uint8_t)(1u << ((bank * 384u + tile) & 7u));
    }
}

/* What a neighbour's render reads beyond what its delivery fixed: the live
 * tiles it takes, the tiles of its own its animation has written, its
 * objects, the fade and the palettes.  Equal, the render it made is the one
 * it would make again. */
static uint64_t render_inputs(const OraclesEnhancedView *v, const entry *e, int in_step, const uint8_t *vram0, const uint8_t *vram1,
                              const uint8_t *animated, int draw_objects, const uint8_t oam[160], int use_live, const uint8_t *live_palettes)
{
    uint64_t key = ORACLES_HASH_SEED;
    const uint8_t flags[4] = { (uint8_t)in_step, (uint8_t)draw_objects, (uint8_t)use_live, (uint8_t)v->fade_effective };
    key = oracles_guest_hash(flags, sizeof flags, key);
    for (unsigned i = 0; i < sizeof e->used_tiles; i++) {
        /* The live tiles it takes: in step, the animated ones its map draws
         * with; otherwise those of its animation's images its map draws with. */
        uint8_t live = 0;
        if (in_step) live = (uint8_t)(animated[i] & e->used_tiles[i]);
        /* Its own tiles that may differ from its delivery: its animation's,
         * a live tile not one of its images leaving its own; all of them
         * while it draws objects, whose tiles its map need not use. */
        const uint8_t own = (uint8_t)(e->own_animated[i] & (draw_objects ? 0xffu : e->used_tiles[i]));
        if (!live && !own) continue;
        const uint8_t place[3] = { (uint8_t)i, live, own };
        key = oracles_guest_hash(place, sizeof place, key);
        for (unsigned b = 0; b < 8u; b++) {
            const unsigned bit = i * 8u + b, bank = bit / 384u, tile = bit % 384u;
            if (live & (1u << b)) key = oracles_guest_hash((bank ? vram1 : vram0) + tile * 16u, 16u, key);
            if (own & (1u << b)) key = oracles_guest_hash(e->tiles + bank * ORACLES_GHOST_TILE_BYTES + tile * 16u, 16u, key);
        }
    }
    for (unsigned k = 0; k < e->image_count && !in_step; k++) {
        /* The live tile an image's tile may take instead of its own. */
        const unsigned bit = e->image_tiles[k], bank = bit / 384u, tile = bit % 384u;
        if (e->used_tiles[bit >> 3] & (1u << (bit & 7u))) key = oracles_guest_hash((bank ? vram1 : vram0) + tile * 16u, 16u, key);
    }
    if (draw_objects) key = oracles_guest_hash(oam, 160u, key);
    if (draw_objects && e == v->entry_poses_of && v->entry_live_count) key = oracles_guest_hash((const uint8_t *)v->entry_live_pose, sizeof v->entry_live_pose, key);
    if (use_live) key = oracles_guest_hash(live_palettes, 64u, key);
    else if (v->scene_tint) key = oracles_guest_hash((const uint8_t *)&v->tint_key, sizeof v->tint_key, key);
    if (draw_objects && use_live) key = oracles_guest_hash(oracles_guest_obj_palettes(v->guest), 64u, key);
    const uint8_t pipeline = (uint8_t)v->colours_pipeline;
    return oracles_guest_hash(&pipeline, 1, key);
}

/* The lines of a small room's render (0 to its height) that show one of the
 * `changed` tiles: in its map, at the place its registers show, or in one of its
 * objects; and those an OAM entry changed since `drawn` covered or covers (an
 * object's pose).  Every other line reads the same tiles, palettes and objects
 * as when it was drawn, and would be drawn the same. */
static unsigned changed_lines(const entry *e, const uint8_t *oam, int draw_objects, uint8_t lcdc, const uint8_t changed[2u * 384u / 8u],
                              const uint8_t drawn[160], uint8_t lines[ORACLES_GHOST_AREA_HEIGHT])
{
    memset(lines, 0, ORACLES_GHOST_AREA_HEIGHT);
    const unsigned scy = (uint8_t)(e->regs3[1] - e->camera_y), scx = (uint8_t)(e->regs3[2] - e->camera_x), unsigned_tiles = (e->regs3[0] & 0x10u) != 0;
    uint32_t rows_changed = 0;   /* the map's rows of 8 lines showing a changed tile in the columns shown */
    for (unsigned row = 0; row < 32u; row++)
        for (unsigned x = 0; x <= ORACLES_GHOST_AREA_WIDTH; x += 8u) {
            const unsigned col = ((scx + x) >> 3) & 31u;
            const uint8_t n = e->bg_map[row * 32u + col], attr = e->bg_map[0x800u + row * 32u + col];
            const unsigned bit = ((attr >> 3) & 1u) * 384u + (unsigned_tiles ? n : (n < 128u ? 256u + n : n));
            if (changed[bit >> 3] & (1u << (bit & 7u))) { rows_changed |= 1u << row; break; }
        }
    unsigned count = 0;
    for (unsigned y = 0; y < ORACLES_GHOST_AREA_HEIGHT; y++)
        if (rows_changed & (1u << (((scy + ORACLES_ENHANCED_HUD_HEIGHT + y) >> 3) & 31u))) { lines[y] = 1; count++; }
    if (!draw_objects) return count;
    const unsigned height = (lcdc & 0x04u) ? 16u : 8u;
    for (unsigned i = 0; i < 40u; i++) {
        const uint8_t *o = oam + i * 4u;
        const unsigned bank = (o[3] >> 3) & 1u, tile = height == 16u ? o[2] & 0xfeu : o[2];
        int uses = 0;
        for (unsigned t = tile; t < tile + height / 8u; t++) if (changed[(bank * 384u + t) >> 3] & (1u << ((bank * 384u + t) & 7u))) uses = 1;
        if (!uses) continue;
        for (unsigned k = 0; k < height; k++) {
            const int y = (int)o[0] - 16 + (int)k - (int)ORACLES_ENHANCED_HUD_HEIGHT;
            if (y >= 0 && y < (int)ORACLES_GHOST_AREA_HEIGHT && !lines[y]) { lines[y] = 1; count++; }
        }
    }
    for (unsigned i = 0; i < 40u; i++) {
        if (memcmp(drawn + i * 4u, oam + i * 4u, 4u) == 0) continue;
        for (unsigned k = 0; k < 2u * height; k++) {
            const int y = (int)(k < height ? drawn : oam)[i * 4u] - 16 + (int)(k % height) - (int)ORACLES_ENHANCED_HUD_HEIGHT;
            if (y >= 0 && y < (int)ORACLES_GHOST_AREA_HEIGHT && !lines[y]) { lines[y] = 1; count++; }
        }
    }
    return count;
}

/* The ghost's window inside a large room: its camera, where the game placed
 * the objects whose sprites the capture keeps.  0 when it is not inside the room. */
static int large_entry_window(const entry *e)
{
    return e->camera_x >= 0 && e->camera_y >= 0 && e->camera_x + (int)ORACLES_ENHANCED_CORE_WIDTH <= (int)LARGE_ROOM_W
        && e->camera_y + (int)ORACLES_ENHANCED_AREA_HEIGHT <= (int)LARGE_ROOM_H;
}

int ev_large_entry_hides(const entry *e, const OraclesPpuMaps *maps, uint8_t lcdc, uint8_t terrain_lcdc, unsigned rx, unsigned ry, uint8_t attr)
{
    const unsigned pass = ry / ORACLES_ENHANCED_AREA_HEIGHT;
    const OraclesPpuRegs r = { terrain_lcdc, (uint8_t)(e->regs3[1] - e->camera_y + pass * ORACLES_ENHANCED_AREA_HEIGHT), (uint8_t)(e->regs3[2] - e->camera_x), e->regs3[3], e->regs3[4] };
    return oracles_ppu_hides_object(lcdc, oracles_ppu_background_at(maps, &r, rx, ORACLES_ENHANCED_HUD_HEIGHT + ry - pass * ORACLES_ENHANCED_AREA_HEIGHT), attr);
}

/* A sprite a large room's entry draws past the ghost's window: its top left on the ghost's screen, the status bar's
 * lines included, unwrapped. */
typedef struct margin_sprite { int top, left; uint8_t tile, attr; } margin_sprite;

/* The pixels of a large room's objects past the ghost's window, which the LCD
 * cut: a sprite at the window's left or right edge (an entry at x 0 stands 8
 * pixels left of it), under the status bar or past the window's bottom, drawn
 * into the room's render at its place in the room, the first sprite of the
 * list first on a pixel, a background with priority hiding it as in the window. */
static void large_entry_margin(entry *e, const OraclesPpuInput *in, uint8_t lcdc, uint8_t terrain_lcdc, const margin_sprite *sprites, unsigned count)
{
    const unsigned height = (lcdc & 0x04u) ? 16u : 8u;
    const OraclesPpuMaps maps = { { in->vram, in->vram + 0x2000u }, in->vram + MAP_OFFSET, in->vram + 0x2000u + MAP_OFFSET };
    uint8_t claimed[LARGE_ROOM_W * LARGE_ROOM_H / 8u];
    memset(claimed, 0, sizeof claimed);
    for (unsigned i = 0; i < count; i++) {
        const margin_sprite *o = &sprites[i];
        const uint8_t attr = o->attr;
        const uint8_t *tiles = in->vram + ((attr & 0x08u) ? 0x2000u : 0u);
        for (unsigned row = 0; row < height; row++) {
            const int ly = o->top + (int)row, ry = e->camera_y + ly - (int)ORACLES_ENHANCED_HUD_HEIGHT;
            if (ry < 0 || ry >= (int)LARGE_ROOM_H) continue;
            const int inside_y = ly >= (int)ORACLES_ENHANCED_HUD_HEIGHT && ly < (int)(ORACLES_ENHANCED_HUD_HEIGHT + ORACLES_ENHANCED_AREA_HEIGHT);
            const unsigned line = (attr & 0x40u) ? height - 1u - row : row, tile = height == 16u ? (o->tile & 0xfeu) + (line >> 3) : o->tile;
            const uint8_t lo = tiles[tile * 16u + (line & 7u) * 2u], hi = tiles[tile * 16u + (line & 7u) * 2u + 1u];
            for (unsigned col = 0; col < 8u; col++) {
                const int x = o->left + (int)col, rx = e->camera_x + x;
                if ((inside_y && x >= 0 && x < (int)ORACLES_ENHANCED_CORE_WIDTH) || rx < 0 || rx >= (int)LARGE_ROOM_W) continue;
                const unsigned bit = (attr & 0x20u) ? col : 7u - col, colour = ((lo >> bit) & 1u) | (((hi >> bit) & 1u) << 1);
                const unsigned at = (unsigned)ry * LARGE_ROOM_W + (unsigned)rx;
                if (!colour || (claimed[at >> 3] & (1u << (at & 7u)))) continue;
                claimed[at >> 3] |= (uint8_t)(1u << (at & 7u));
                if (ev_large_entry_hides(e, &maps, lcdc, terrain_lcdc, (unsigned)rx, (unsigned)ry, attr)) continue;
                const unsigned c = (attr & 7u) * 8u + colour * 2u;
                e->live_area[at] = in->colours[(in->obj_palettes[c] | (in->obj_palettes[c + 1u] << 8)) & 0x7fffu];
            }
        }
    }
}

/* What the entry draws past the ghost's window: the OAM's entries the LCD cut, in their order, then the sprites of
 * its objects the ghost's game did not write (ev_entry_unwritten_sprites: a person standing past the window's bottom,
 * which the game draws once Link has entered), by the objects' drawing priority, as the game orders them; `drawn`,
 * when given, keeps by record whether the render drew some of its sprites.  Returns how many. */
static unsigned large_entry_margin_sprites(const OraclesEnhancedView *v, const entry *e, const uint8_t *oam, margin_sprite *out, unsigned max, uint8_t *drawn)
{
    for (unsigned k = 0; drawn && k < e->object_count; k++) drawn[k] = 0;
    unsigned count = 0;
    for (unsigned i = 0; i < 40u && count < max; i++) {
        const uint8_t *o = oam + i * 4u;
        if (!o[0] || o[0] >= 0xa0u || o[1] >= 0xa8u) continue;
        out[count++] = (margin_sprite){ (int)o[0] - 16, (int)o[1] - 8, o[2], o[3] };
    }
    for (unsigned priority = 0; priority < 4u; priority++)
        for (unsigned k = 0; k < e->object_count; k++) {
            if ((e->objects[k].drawn.visible & 0x03u) != priority) continue;
            OraclesObjectSprite s[ORACLES_OBJECT_SPRITES_MAX];
            /* Whichever of the two frames kept vouches for it: the render, kept across the two while their OAM is
             * the same, draws it alike on both. */
            const int n = ev_entry_unwritten_either(v, e, &e->objects[k], s);
            for (int i = 0; i < n && count < max; i++) out[count++] = (margin_sprite){ s[i].y, s[i].x, s[i].tile, s[i].attr };
            if (drawn && n > 0) drawn[k] = 1;
        }
    return count;
}

/* Whether an OAM entry before `upto`, which the PPU draws over the later ones, has a pixel of its own at (x, ly) on the
 * screen (the status bar's lines included). */
static int earlier_sprite_at(const OraclesPpuInput *in, unsigned upto, unsigned height, int x, int ly)
{
    for (unsigned q = 0; q < upto && q < 40u; q++) {
        const uint8_t *o = in->oam + q * 4u;
        const int top = (int)o[0] - 16, left = (int)o[1] - 8;
        if (!o[0] || ly < top || ly >= top + (int)height || x < left || x >= left + 8) continue;
        const uint8_t attr = o[3], *tiles = in->vram + ((attr & 0x08u) ? 0x2000u : 0u);
        const unsigned line = (attr & 0x40u) ? height - 1u - (unsigned)(ly - top) : (unsigned)(ly - top);
        const unsigned tile = height == 16u ? (o[2] & 0xfeu) + (line >> 3) : o[2];
        const unsigned col = (unsigned)(x - left), bit = (attr & 0x20u) ? col : 7u - col;
        if (((tiles[tile * 16u + (line & 7u) * 2u] >> bit) & 1u) | ((tiles[tile * 16u + (line & 7u) * 2u + 1u] >> bit) & 1u)) return 1;
    }
    return 0;
}

/* With the harness's check, a large room's entry just rendered with its
 * objects: what lay past each edge of the ghost's window brought onto the LCD
 * by the PPU itself, the entry's sprites (the ghost's OAM, then those of its
 * objects the game did not write) and its scroll registers shifted by 8
 * pixels (the sides) or 16 lines (the status bar, the bottom), rendered with
 * the objects and without, and the band past that edge compared with the
 * room's render there: an object's pixel (where the two differ) it does not
 * show, a background's pixel that differs.  The sprites across an edge, the
 * empty entries and those the game hides aside, are counted. */
static void check_large_entry_edges(OraclesEnhancedView *v, const entry *e, const OraclesPpuInput *in0, uint8_t lcdc, uint8_t terrain_lcdc)
{
    static const int shifts[4][2] = { { 8, 0 }, { -8, 0 }, { 0, 16 }, { 0, -16 } };
    uint32_t *with = v->hybrid_frame, *without = v->strip;   /* scratch, 160 pixels a line */
    const unsigned height = (lcdc & 0x04u) ? 16u : 8u;
    OraclesPpuInput in = *in0;
    uint8_t oam[160];
    in.oam = oam;
    for (unsigned i = 0; i < 40u; i++) {
        const uint8_t *o = in0->oam + i * 4u;
        if (!o[0] || o[0] >= 0xa0u || o[1] >= 0xa8u) continue;
        const int left = e->camera_x + (int)o[1] - 8, top = e->camera_y + (int)o[0] - 32;
        const int out = o[1] < 8u || o[1] > 160u || o[0] < 32u || (int)o[0] - 16 + (int)height > (int)(ORACLES_ENHANCED_HUD_HEIGHT + ORACLES_ENHANCED_AREA_HEIGHT);
        if (out && left + 8 > 0 && left < (int)LARGE_ROOM_W && top + (int)height > 0 && top < (int)LARGE_ROOM_H) v->large_entry_edge_sprites++;
    }
    /* The sprites the entry draws past the window, in its order: the OAM's, then its objects' the game did not write. */
    margin_sprite sprites[LARGE_OBJECT_SPRITES];
    const unsigned count = large_entry_margin_sprites(v, e, in0->oam, sprites, LARGE_OBJECT_SPRITES, NULL);
    for (unsigned k = 0; k < 4u; k++) {
        const int dx = shifts[k][0], dy = shifts[k][1];
        /* The strip of the LCD the shift brings past the edge onto it, and the sprites that meet it, forty at most in
         * their order; a line that more than ten of them cross is not judged, the PPU drawing only ten a line. */
        const int strip_left = dx > 0 ? 0 : dx < 0 ? (int)ORACLES_ENHANCED_CORE_WIDTH + dx : 0, strip_right = dx > 0 ? dx : (int)ORACLES_ENHANCED_CORE_WIDTH;
        const int strip_top = dy > 0 ? (int)ORACLES_ENHANCED_HUD_HEIGHT : dy < 0 ? (int)(ORACLES_ENHANCED_HUD_HEIGHT + ORACLES_ENHANCED_AREA_HEIGHT) + dy : (int)ORACLES_ENHANCED_HUD_HEIGHT;
        const int strip_bottom = dy > 0 ? (int)ORACLES_ENHANCED_HUD_HEIGHT + dy : (int)(ORACLES_ENHANCED_HUD_HEIGHT + ORACLES_ENHANCED_AREA_HEIGHT);
        uint8_t crossing[ORACLES_PPU_HEIGHT];
        memset(crossing, 0, sizeof crossing);
        memset(oam, 0, sizeof oam);
        unsigned used = 0;
        for (unsigned i = 0; i < count && used < 40u; i++) {
            const int y = sprites[i].top + dy, x = sprites[i].left + dx;   /* its top left on the LCD shifted so */
            if (x + 8 <= strip_left || x >= strip_right || y + (int)height <= strip_top || y >= strip_bottom) continue;
            oam[used * 4u] = (uint8_t)(y + 16);
            oam[used * 4u + 1u] = (uint8_t)(x + 8);
            oam[used * 4u + 2u] = sprites[i].tile;
            oam[used * 4u + 3u] = sprites[i].attr;
            used++;
            for (int ly = y; ly < y + (int)height; ly++) if (ly >= 0 && ly < (int)ORACLES_PPU_HEIGHT && crossing[ly] < 0xffu) crossing[ly]++;
        }
        for (unsigned pass = 0; pass < 2u; pass++) {
            const OraclesPpuRegs r = { pass ? terrain_lcdc : lcdc, (uint8_t)(e->regs3[1] - dy), (uint8_t)(e->regs3[2] - dx), e->regs3[3], e->regs3[4] };
            for (unsigned ly = 0; ly < ORACLES_PPU_HEIGHT; ly++) in.lines[ly] = r;
            oracles_ppu_render_wide_lines(&in, pass ? without : with, ORACLES_PPU_WIDTH, ORACLES_ENHANCED_HUD_HEIGHT, ORACLES_ENHANCED_HUD_HEIGHT + ORACLES_ENHANCED_AREA_HEIGHT);
        }
        for (unsigned ly = ORACLES_ENHANCED_HUD_HEIGHT; ly < ORACLES_ENHANCED_HUD_HEIGHT + ORACLES_ENHANCED_AREA_HEIGHT; ly++)
            for (unsigned x = 0; x < ORACLES_PPU_WIDTH && crossing[ly] <= 10u; x++) {
                const int sx = (int)x - dx, sy = (int)ly - dy;   /* where it lay on the ghost's screen */
                if (sx >= 0 && sx < (int)ORACLES_ENHANCED_CORE_WIDTH && sy >= (int)ORACLES_ENHANCED_HUD_HEIGHT && sy < (int)(ORACLES_ENHANCED_HUD_HEIGHT + ORACLES_ENHANCED_AREA_HEIGHT)) continue;
                const int rx = e->camera_x + sx, ry = e->camera_y + sy - (int)ORACLES_ENHANCED_HUD_HEIGHT;
                if (rx < 0 || rx >= (int)LARGE_ROOM_W || ry < 0 || ry >= (int)LARGE_ROOM_H) continue;
                const uint32_t want = with[ly * ORACLES_PPU_WIDTH + x], have = e->live_area[(unsigned)ry * LARGE_ROOM_W + (unsigned)rx];
                if (want != without[ly * ORACLES_PPU_WIDTH + x]) {
                    v->large_entry_edge_object_pixels++;
                    v->large_entry_edge_object_wrong += have != want;
                } else v->large_entry_edge_background_wrong += have != want;
            }
    }
}

/* A large room's objects, as the game drew them on the ghost's window: that
 * window rendered with them, the registers as captured, laid over the room's
 * terrain where it stands in the room: the OAM's places are the window's,
 * not the room's. */
static void large_entry_objects(OraclesEnhancedView *v, entry *e, OraclesPpuInput *in, uint8_t lcdc, uint8_t terrain_lcdc)
{
    if (!large_entry_window(e)) return;
    const OraclesPpuRegs r = { lcdc, e->regs3[1], e->regs3[2], e->regs3[3], e->regs3[4] };
    for (unsigned ly = 0; ly < ORACLES_PPU_HEIGHT; ly++) in->lines[ly] = r;
    oracles_ppu_render_wide_lines(in, v->strip, ORACLES_ENHANCED_CORE_WIDTH, ORACLES_ENHANCED_HUD_HEIGHT, ORACLES_ENHANCED_HUD_HEIGHT + ORACLES_ENHANCED_AREA_HEIGHT);
    for (unsigned y = 0; y < ORACLES_ENHANCED_AREA_HEIGHT; y++)
        memcpy(e->live_area + ((unsigned)e->camera_y + y) * LARGE_ROOM_W + (unsigned)e->camera_x, v->strip + (ORACLES_ENHANCED_HUD_HEIGHT + y) * ORACLES_ENHANCED_CORE_WIDTH,
               ORACLES_ENHANCED_CORE_WIDTH * sizeof *v->strip);
    margin_sprite sprites[LARGE_OBJECT_SPRITES];
    large_entry_margin(e, in, lcdc, terrain_lcdc, sprites, large_entry_margin_sprites(v, e, in->oam, sprites, LARGE_OBJECT_SPRITES, e->beyond_drawn));
    /* The room a transition enters: a record this render and the last drew in two poses. */
    for (unsigned k = 0; k < e->object_count; k++) {
        const int drawn = ev_record_shown(&e->objects[k]) && ev_entry_draws(v, e, &e->objects[k]);
        const uint16_t pose = ev_entry_drawn_pose(v, e, &e->objects[k]);
        if (e == v->entry_poses_of && drawn && e->pose_drawn[k] && e->drawn_pose[k] != pose) { v->pose_switched[k] = 1; v->pose_switch_entry = e; }
        e->pose_drawn[k] = (uint8_t)drawn;
        e->drawn_pose[k] = pose;
    }
}

/* With the harness's check, a large room's entry just rendered with its
 * objects: each object whose capture shows the pose its record holds, that
 * pose built where the ghost's window placed it, its pixels looked for in the
 * room's render at their place there (those the background hides aside, and
 * those another object drawn over it covers, a puddle lowering it a pixel);
 * found at fewer than half, it is drawn elsewhere, or not at all. */
static void check_large_entry_people(OraclesEnhancedView *v, const entry *e, const OraclesPpuInput *in, uint8_t lcdc)
{
    if (!large_entry_window(e)) return;
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const int before = e->tag_count_before && (v->frame & 1u);   /* the tags ev_neighbour_oam drew from */
    const OraclesSpriteTag *tags = before ? e->tags_before : e->tags;
    const unsigned tag_count = before ? e->tag_count_before : e->tag_count, height = (lcdc & 0x04u) ? 16u : 8u;
    const OraclesPpuMaps maps = { { in->vram, in->vram + 0x2000u }, in->vram + MAP_OFFSET, in->vram + 0x2000u + MAP_OFFSET };
    const OraclesPpuRegs r = { lcdc, e->regs3[1], e->regs3[2], e->regs3[3], e->regs3[4] };
    unsigned off = 0;
    for (unsigned i = 0; i < tag_count; i++) {
        const OraclesSpriteTag *tag = &tags[i];
        unsigned first, count;   /* where the render's OAM holds it: created poses move the tags after theirs */
        ev_entry_tag_place(v, e, before, i, tag, &first, &count);
        if (!tag->kind || tag->terrain_effect || !count || first + count > 40u) continue;
        const OraclesObjectRecord *record = NULL;
        for (unsigned k = 0; k < e->object_count && !record; k++)
            if (e->objects[k].kind == tag->kind && e->objects[k].slot == tag->slot) record = &e->objects[k];
        if (!record) continue;
        const OraclesObjectRecord d = oracles_objects_as_drawn(record);
        const OraclesObjectPlace place = { d.yh, d.xh, d.zh, (uint8_t)e->camera_y, (uint8_t)e->camera_x, d.oam_flags, d.oam_tile_base };
        OraclesObjectSprite s[ORACLES_OBJECT_SPRITES_MAX];
        const int n = oracles_object_sprites_pose(t, v->rom, v->rom_size, &place, ev_entry_drawn_pose(v, e, record), s, ORACLES_OBJECT_SPRITES_MAX);
        int last = n - 1;
        while (last >= 0 && !s[last].in_window) last--;
        if (last < 0) continue;
        /* Its own sprites are the tag's last entries, those the game's window holds: the same pose, or a pose past
         * its record's (left unjudged). */
        const uint8_t *drawn = in->oam + (first + count - 1u) * 4u;
        const int lower = (int)drawn[0] - (int)s[last].oam_y;
        if (!drawn[0] || drawn[2] != s[last].tile || drawn[1] != s[last].oam_x || (lower != 0 && lower != 1)) continue;
        unsigned seen = 0, found = 0;
        for (int k = 0; k <= last; k++) {
            if (!s[k].in_window) continue;
            const uint8_t attr = s[k].attr, *tiles = in->vram + ((attr & 0x08u) ? 0x2000u : 0u);
            for (unsigned row = 0; row < height; row++) {
                const int ly = s[k].y + lower + (int)row;   /* the screen's line, the status bar's included */
                if (ly < (int)ORACLES_ENHANCED_HUD_HEIGHT || ly >= (int)(ORACLES_ENHANCED_HUD_HEIGHT + ORACLES_ENHANCED_AREA_HEIGHT)) continue;
                const unsigned line = (attr & 0x40u) ? height - 1u - row : row, tile = height == 16u ? (s[k].tile & 0xfeu) + (line >> 3) : s[k].tile;
                const uint8_t lo = tiles[tile * 16u + (line & 7u) * 2u], hi = tiles[tile * 16u + (line & 7u) * 2u + 1u];
                for (unsigned col = 0; col < 8u; col++) {
                    const int x = s[k].x + (int)col;
                    const unsigned bit = (attr & 0x20u) ? col : 7u - col, colour = ((lo >> bit) & 1u) | (((hi >> bit) & 1u) << 1);
                    if (!colour || x < 0 || x >= (int)ORACLES_ENHANCED_CORE_WIDTH) continue;
                    if (oracles_ppu_hides_object(lcdc, oracles_ppu_background_at(&maps, &r, (unsigned)x, (unsigned)ly), attr)) continue;
                    if (earlier_sprite_at(in, first, height, x, ly)) continue;
                    const unsigned at = (attr & 7u) * 8u + colour * 2u;
                    const uint32_t want = in->colours[(in->obj_palettes[at] | (in->obj_palettes[at + 1u] << 8)) & 0x7fffu];
                    seen++;
                    found += e->live_area[(unsigned)(ly - (int)ORACLES_ENHANCED_HUD_HEIGHT + e->camera_y) * LARGE_ROOM_W + (unsigned)(x + e->camera_x)] == want;
                }
            }
        }
        if (!seen) continue;
        v->large_entry_people++;
        if (found * 2u < seen) off++;
    }
    v->large_entry_people_off += off;
    if (off) v->large_entry_off_renders++;
}

const uint32_t *ev_neighbour_pixels(OraclesEnhancedView *v, entry *e)
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    /* A neighbour of the live room's tileset and animation takes the tiles the
     * live VRAM animates, in step with the room across the edge; any other is
     * animated by its own animation, advanced from the game's data in its own
     * tiles (ev_advance_neighbour_animations). */
    const int in_step = e->tileset_gfx == oracles_guest_read8(v->guest, t->tileset_gfx)
        && e->animation.tileset_animation == oracles_guest_read8(v->guest, t->tileset_animation);
    /* During a scroll the view animates by itself, the tiles of the live
     * tileset are its own (view_scroll.c). */
    const uint8_t *vram0 = ev_shown_vram(v, 0), *vram1 = ev_shown_vram(v, 1), *animated = ev_shown_animated(v);
    if (!vram0 || !vram1) return e->game_area;
    uint64_t hash = ORACLES_HASH_SEED;
    const uint64_t live_tiles = v->have_live_tiles_hash ? v->live_tiles_hash : oracles_guest_hash(vram1, TILE_DATA_BYTES, oracles_guest_hash(vram0, TILE_DATA_BYTES, ORACLES_HASH_SEED));
    if (in_step) {
        hash = live_tiles;
        hash = oracles_guest_hash(animated, sizeof v->animated, hash);
    }
    /* Its objects as captured, and in their poses (view_poses.c): the latter count
     * once they have left the former, a render they alone ask for waiting on the
     * frame's budget as the tiles' does. */
    uint8_t oam[160], posed[160];
    const int draw_objects = ev_neighbour_oam(v, e, oam, posed);
    const int moved = draw_objects && memcmp(oam, posed, sizeof oam) != 0;
    if (draw_objects) hash = oracles_guest_hash(oam, sizeof oam, hash);
    /* The room a transition enters, its objects past the window in the poses the game created them in. */
    if (draw_objects && e == v->entry_poses_of && v->entry_live_count) hash = oracles_guest_hash((const uint8_t *)v->entry_live_pose, sizeof v->entry_live_pose, hash);
    const uint8_t fade_byte = (uint8_t)v->fade_effective, pipeline = (uint8_t)v->colours_pipeline;
    hash = oracles_guest_hash(&fade_byte, 1, hash);
    hash = oracles_guest_hash(&pipeline, 1, hash);
    /* While the game fades, the whole band is drawn with the live palettes,
     * the fade in them, as the game draws whatever is on its screen (the
     * room being entered included, in the palettes of the room left): every
     * room reaches white or black on the same frame.  A room of the live
     * palette header takes the tint a palette transition left on screen.
     * Otherwise its own. */
    const uint8_t *live_palettes = oracles_guest_bg_palettes(v->guest);
    const int fading = v->fade_effective != 0 && live_palettes != NULL;
    const int use_live = fading || neighbour_takes_live_palettes(v, e, live_palettes);
    const uint8_t use_live_byte = (uint8_t)use_live;
    hash = oracles_guest_hash(&use_live_byte, 1, hash);
    if (use_live) hash = oracles_guest_hash(live_palettes, 64u, hash);
    else if (v->scene_tint) hash = oracles_guest_hash((const uint8_t *)&v->tint_key, sizeof v->tint_key, hash);
    /* Its own animation: rendered again when a copy has changed its tiles or
     * the live tiles it takes have changed, a few such neighbours a frame
     * (the others a frame later), so that rooms whose tiles turn on the same
     * frame do not all render at once. */
    const uint64_t base = hash;
    if (!in_step) {
        const uint8_t version[4] = { (uint8_t)e->animation_version, (uint8_t)(e->animation_version >> 8), (uint8_t)(e->animation_version >> 16), (uint8_t)(e->animation_version >> 24) };
        hash = oracles_guest_hash(version, sizeof version, hash);
        /* The live tiles it takes when they show one of its images. */
        if (e->image_count) {
            const uint8_t live[8] = { (uint8_t)live_tiles, (uint8_t)(live_tiles >> 8), (uint8_t)(live_tiles >> 16), (uint8_t)(live_tiles >> 24),
                                      (uint8_t)(live_tiles >> 32), (uint8_t)(live_tiles >> 40), (uint8_t)(live_tiles >> 48), (uint8_t)(live_tiles >> 56) };
            hash = oracles_guest_hash(live, sizeof live, hash);
        }
    }
    if (moved) hash = oracles_guest_hash(posed, sizeof posed, hash);
    /* The render that shows the room entered back in its captured poses has its place in the frame's budget kept
     * (ev_poses_reset): it waits for none. */
    const int animation_only = e->live_valid && e->live_base_hash == base && e->live_tiles_hash != hash && !e->poses_reset;
    if (!e->live_valid || e->live_tiles_hash != hash) {
        /* The live tiles change every frame the game streams its objects' in:
         * a render reads few of them, and is made again only when they change.
         * That check costs none of the frame's renders: counted before it, the
         * first neighbours of another animation spent them every frame and the
         * others were never drawn again, their water left at an old step. */
        const uint64_t inputs = render_inputs(v, e, in_step, vram0, vram1, animated, draw_objects, posed, use_live, live_palettes);
        if (e->live_valid && e->live_inputs == inputs) {
            e->live_base_hash = base;
            e->live_tiles_hash = hash;
            v->live_renders_kept++;
            if (draw_objects) ev_poses_drawn(v, e, posed, 0);
            ev_poses_shown(v, e, draw_objects);
            return e->live_area;
        }
        /* The frame's budget spent, the render waits; past RENDER_WAIT_LIMIT frames it is made anyway: the
         * neighbours first in the cache, whose animation may change every frame, would otherwise take the budget
         * each frame and leave the others behind (the past of Ages, 45 frames). */
        if (animation_only && v->animation_renders >= ANIMATION_RENDERS_PER_FRAME) {
            /* Frames in a row: a wait the neighbour left the band during starts again. */
            if (!e->render_wanted_at || e->render_put_off_at + 1u != v->frame) e->render_wanted_at = v->frame + 1u;
            const unsigned waited = v->frame + 2u - e->render_wanted_at;
            if (waited > v->render_wait_max) v->render_wait_max = waited;
            if (waited <= RENDER_WAIT_LIMIT) {
                e->render_put_off_at = v->frame;
                ev_poses_shown(v, e, draw_objects);
                return e->live_area;
            }
            v->renders_forced++;
        }
        e->render_wanted_at = 0;
        if (animation_only) v->animation_renders++;
        const int pose_lines = draw_objects && memcmp(posed, e->rendered_oam, sizeof posed) != 0;
        if (animation_only && pose_lines) v->poses.renders++;
        e->live_base_hash = base;
        e->live_inputs = inputs;
        memcpy(v->hybrid_vram, e->tiles, TILE_DATA_BYTES);
        memcpy(v->hybrid_vram + MAP_OFFSET, e->bg_map, 0x800u);
        memcpy(v->hybrid_vram + 0x2000u, e->tiles + ORACLES_GHOST_TILE_BYTES, TILE_DATA_BYTES);
        memcpy(v->hybrid_vram + 0x2000u + MAP_OFFSET, e->bg_map + 0x800u, 0x800u);
        /* Only the tiles the neighbour's own map draws with: the live VRAM
         * also animates the tiles of the objects the game is drawing (their
         * frames reach it through the vblank queue), and those belong to the
         * live room's objects, not to the neighbour's, which take theirs
         * from the ghost. */
        if (e->image_count) {
            const uint8_t *used = e->used_tiles;
            /* The live tile wherever the live room shows on it an image its
             * animation can put there: the same element, kept in step with
             * the room across the edge; in step, among the tiles the live
             * VRAM animates.  Any other stays its own: the game names the
             * room's animation as a scroll begins and its queue brings the
             * images over the frames after, the live tiles meanwhile those of
             * the room left. */
            for (unsigned k = 0; k < e->image_count; k++) {
                const unsigned bit = e->image_tiles[k], bank = bit / 384u, tile = bit % 384u;
                if (!(used[bit >> 3] & (1u << (bit & 7u)))) continue;
                if (in_step && !(animated[bit >> 3] & (1u << (bit & 7u)))) continue;
                const uint8_t *live = (bank ? vram1 : vram0) + tile * 16u;
                if (e->image_sources[k] + 16u <= v->rom_size && memcmp(live, v->rom + e->image_sources[k], 16u) == 0) {
                    memcpy(v->hybrid_vram + bank * 0x2000u + tile * 16u, live, 16u);
                    if (!in_step) v->image_live_tiles++;
                }
            }
        }
        uint8_t palettes[64];
        if (use_live) memcpy(palettes, live_palettes, sizeof palettes);
        else if (v->scene_tint) {
            uint8_t tinted[64];
            oracles_enhanced_scene_tinted(e->bg_palettes, v->tint_reference, v->tint_scene, v->tint_changed, v->tint_coefficients, tinted);
            faded_palettes(tinted, v->fade_effective, palettes);
        } else faded_palettes(e->bg_palettes, v->fade_effective, palettes);
        OraclesPpuInput in;
        in.vram = v->hybrid_vram;
        in.oam = draw_objects ? posed : oracles_guest_oam(v->guest);
        in.bg_palettes = palettes;
        /* The neighbour's own sprite palettes while it draws its own objects;
         * the live ones while the game fades, as for the background. */
        in.obj_palettes = draw_objects && !use_live ? e->obj_palettes : oracles_guest_obj_palettes(v->guest);
        in.colours = v->colours;
        const unsigned width = e->large ? LARGE_ROOM_W : ORACLES_GHOST_AREA_WIDTH, height = e->large ? LARGE_ROOM_H : ORACLES_GHOST_AREA_HEIGHT;
        /* Bit 1 of LCDC: the objects are drawn only when the neighbour has
         * some to show; a large room's terrain is drawn without them, and they
         * are drawn after it where the ghost's window was (large_entry_objects). */
        const uint8_t lcdc = (uint8_t)(draw_objects ? (e->regs3[0] | 0x82u) : ((e->regs3[0] | 0x80u) & ~0x02u));
        const uint8_t terrain_lcdc = e->large ? (uint8_t)(lcdc & ~0x02u) : lcdc;
        /* What the render reads besides its tiles; the same as the last render's,
         * only the lines showing a tile that changed since are drawn again.  A
         * large room is drawn whole, and so is a room under a window, whose lines
         * the window's own count ties together. */
        uint64_t rest = oracles_guest_hash(palettes, sizeof palettes, ORACLES_HASH_SEED);
        rest = oracles_guest_hash(&lcdc, 1, rest);
        if (draw_objects) rest = oracles_guest_hash(in.obj_palettes, 64u, oracles_guest_hash(oam, 160u, rest));
        uint8_t lines[ORACLES_GHOST_AREA_HEIGHT];
        unsigned count = ORACLES_GHOST_AREA_HEIGHT;
        if (e->live_valid && !e->large && e->rendered_rest == rest && !((lcdc & 0x20u) && e->regs3[4] <= 166u)) {
            uint8_t changed[2u * 384u / 8u];
            memset(changed, 0, sizeof changed);
            for (unsigned bank = 0; bank < 2u; bank++)
                for (unsigned tile = 0; tile < 384u; tile++)
                    if (memcmp(v->hybrid_vram + bank * 0x2000u + tile * 16u, e->rendered_tiles + bank * ORACLES_GHOST_TILE_BYTES + tile * 16u, 16u) != 0)
                        changed[(bank * 384u + tile) >> 3] |= (uint8_t)(1u << ((bank * 384u + tile) & 7u));
            count = changed_lines(e, posed, draw_objects, lcdc, changed, e->rendered_oam, lines);
        } else memset(lines, 1, sizeof lines);
        e->rendered_rest = rest;
        memcpy(e->rendered_oam, posed, sizeof posed);
        memcpy(e->rendered_tiles, v->hybrid_vram, ORACLES_GHOST_TILE_BYTES);
        memcpy(e->rendered_tiles + ORACLES_GHOST_TILE_BYTES, v->hybrid_vram + 0x2000u, ORACLES_GHOST_TILE_BYTES);
        if (count < ORACLES_GHOST_AREA_HEIGHT) {
            v->live_lines_kept += ORACLES_GHOST_AREA_HEIGHT - count;
            const OraclesPpuRegs r = { lcdc, (uint8_t)(e->regs3[1] - e->camera_y), (uint8_t)(e->regs3[2] - e->camera_x), e->regs3[3], e->regs3[4] };
            for (unsigned ly = 0; ly < ORACLES_PPU_HEIGHT; ly++) in.lines[ly] = r;
            for (unsigned y = 0; y < ORACLES_GHOST_AREA_HEIGHT;) {   /* each run of lines to draw */
                if (!lines[y]) { y++; continue; }
                unsigned end = y;
                while (end < ORACLES_GHOST_AREA_HEIGHT && lines[end]) end++;
                oracles_ppu_render_wide_lines(&in, v->strip, width, ORACLES_ENHANCED_HUD_HEIGHT + y, ORACLES_ENHANCED_HUD_HEIGHT + end);
                memcpy(e->live_area + y * width, v->strip + (ORACLES_ENHANCED_HUD_HEIGHT + y) * width, (end - y) * width * sizeof *v->strip);
                y = end;
            }
            if (pose_lines) ev_poses_check_lines(v, e, &in, width);
        } else {
            for (unsigned pass = 0; pass * ORACLES_ENHANCED_AREA_HEIGHT < height; pass++) {
                const OraclesPpuRegs r = { terrain_lcdc, (uint8_t)(e->regs3[1] - e->camera_y + pass * ORACLES_ENHANCED_AREA_HEIGHT), (uint8_t)(e->regs3[2] - e->camera_x), e->regs3[3], e->regs3[4] };
                for (unsigned ly = 0; ly < ORACLES_PPU_HEIGHT; ly++) in.lines[ly] = r;
                const unsigned rows = height - pass * ORACLES_ENHANCED_AREA_HEIGHT < ORACLES_ENHANCED_AREA_HEIGHT ? height - pass * ORACLES_ENHANCED_AREA_HEIGHT : ORACLES_ENHANCED_AREA_HEIGHT;
                oracles_ppu_render_wide_lines(&in, v->strip, width, ORACLES_ENHANCED_HUD_HEIGHT, ORACLES_ENHANCED_HUD_HEIGHT + rows);   /* the lines kept */
                memcpy(e->live_area + pass * ORACLES_ENHANCED_AREA_HEIGHT * width, v->strip + ORACLES_ENHANCED_HUD_HEIGHT * width, rows * width * sizeof *v->strip);
            }
            if (e->large && draw_objects) large_entry_objects(v, e, &in, lcdc, terrain_lcdc);
            if (e->large && draw_objects && v->pose_verify) {
                check_large_entry_people(v, e, &in, lcdc);
                if (large_entry_window(e)) check_large_entry_edges(v, e, &in, lcdc, terrain_lcdc);
            }
        }
        /* Blocks that differ from the ghost's render although their tile is
         * not one the live VRAM animates: none if the live render is right.
         * The ghost's render has no objects, so a neighbour drawing its own
         * is not compared, nor one the ghost drew before the colour pipeline changed,
         * nor one drawn under a scene's tint, in other palettes than the ghost's. */
        if (in_step && !e->large && !use_live && !v->scene_tint && !draw_objects && e->game_area_pipeline == v->colours_pipeline) {
            unsigned blocks = 0;
            const unsigned scy = e->regs3[1], scx = e->regs3[2], unsigned_tiles = (e->regs3[0] & 0x10u) != 0;
            for (unsigned by = 0; by < ORACLES_GHOST_AREA_HEIGHT / 8u; by++)
                for (unsigned bx = 0; bx < ORACLES_GHOST_AREA_WIDTH / 8u; bx++) {
                    const unsigned row = ((scy + ORACLES_ENHANCED_HUD_HEIGHT + by * 8u) >> 3) & 31u, col = ((scx + bx * 8u) >> 3) & 31u;
                    const uint8_t n = e->bg_map[row * 32u + col], attr = e->bg_map[0x800u + row * 32u + col];
                    const unsigned tile = unsigned_tiles ? n : (n < 128u ? 256u + n : n), bank = (attr >> 3) & 1u;
                    if (animated[(bank * 384u + tile) >> 3] & (1u << ((bank * 384u + tile) & 7u))) continue;
                    if (e->own_animated[(bank * 384u + tile) >> 3] & (1u << ((bank * 384u + tile) & 7u))) continue;   /* its own animation moved it */
                    int differs = 0;
                    for (unsigned y = 0; y < 8u && !differs; y++)
                        if (memcmp(e->live_area + (by * 8u + y) * ORACLES_GHOST_AREA_WIDTH + bx * 8u, e->game_area + (by * 8u + y) * ORACLES_GHOST_AREA_WIDTH + bx * 8u, 8u * sizeof *e->live_area) != 0) differs = 1;
                    blocks += (unsigned)differs;
                }
            if (blocks > v->live_diff_max) v->live_diff_max = blocks;
        }
        e->live_tiles_hash = hash;
        e->live_valid = 1;
        v->live_renders++;
        if (animation_only && pose_lines) v->poses.lines += count;
        if (draw_objects) ev_poses_drawn(v, e, posed, moved);
    }
    ev_poses_shown(v, e, draw_objects);
    return e->live_area;
}

/* The whole terrain of a large room: the game keeps the room (15x11
 * metatiles, 240x176) in its 32x32 background map, so the software PPU
 * renders it from the live VRAM with the committed game-area registers
 * (wGfxRegs3) less the game's camera, in two passes of 128 and 48 lines,
 * objects left out.  The vertical camera then shows any part of it. */
void ev_render_large_room(OraclesEnhancedView *v)
{
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const uint8_t *regs = oracles_guest_ptr(v->guest, t->gfx_regs3, 6);
    v->strip_valid = 0;
    if (!regs) return;
    ev_refresh_colours(v);
    OraclesPpuInput in;
    in.vram = oracles_guest_vram(v->guest, 0);
    in.oam = oracles_guest_oam(v->guest);
    in.bg_palettes = oracles_guest_bg_palettes(v->guest);
    in.obj_palettes = oracles_guest_obj_palettes(v->guest);
    in.colours = v->raw_colours;   /* RGB555 first: the capture kept for a scroll is faded by the compose with the game */
    const int camera_x = v->observation.drawn_camera_x, camera_y = v->observation.drawn_camera_y;   /* the camera the registers on screen were copied from */
    for (unsigned pass = 0; pass < 2; pass++) {
        const OraclesPpuRegs r = { (uint8_t)((regs[0] | 0x80u) & ~0x02u), (uint8_t)(regs[1] - camera_y + pass * ORACLES_ENHANCED_AREA_HEIGHT), (uint8_t)(regs[2] - camera_x), regs[3], regs[4] };
        for (unsigned ly = 0; ly < ORACLES_PPU_HEIGHT; ly++) in.lines[ly] = r;
        const unsigned rows = pass ? LARGE_ROOM_H - ORACLES_ENHANCED_AREA_HEIGHT : ORACLES_ENHANCED_AREA_HEIGHT;
        oracles_ppu_render_wide_lines(&in, v->strip, LARGE_ROOM_W, ORACLES_ENHANCED_HUD_HEIGHT, ORACLES_ENHANCED_HUD_HEIGHT + rows);   /* the lines kept */
        memcpy(v->strip_raw + pass * ORACLES_ENHANCED_AREA_HEIGHT * LARGE_ROOM_W, v->strip + ORACLES_ENHANCED_HUD_HEIGHT * LARGE_ROOM_W, rows * LARGE_ROOM_W * sizeof *v->strip);
    }
    for (unsigned i = 0; i < LARGE_ROOM_W * LARGE_ROOM_H; i++) v->strip_area[i] = v->colours[v->strip_raw[i] & (ORACLES_PPU_COLOURS - 1u)];
    v->strip_valid = 1;
}
