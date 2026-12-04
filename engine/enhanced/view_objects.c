/* The objects that appear on entry (design, 6.2.3): what the neighbour did not
 * show (the objects placed at random, those another object created, those the
 * capture could not pair) exists in the live instance from the load of the room
 * and becomes visible once its own initialisation has run.  For sixteen frames
 * from then the view draws it with an opacity rising from zero to one, inside
 * the game's window, over a render of that window without its sprites.
 * And the objects that vanish (design, 6.2.2): the image of a room left shows
 * its objects frozen; when a later transition replaces it, what the room's
 * capture does not show where the image did fades out over as many frames.
 * Nothing is written into the game. */
#include "view_internal.h"

#include "guest_struct_offsets.h"

#define FADE_FRAMES 16u          /* in and out, chosen by eye, on captures */
#define VANISH_NONE UINT32_MAX   /* no object's pixel there: the image's are RGB555 */

typedef struct appearing { unsigned oam_index; unsigned alpha_256; } appearing;

void ev_objects_event(OraclesEnhancedView *v, const OraclesGuestEvent *event)
{
    oracles_objects_event(v->live_objects, event);
    ev_poses_event(v, event);
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    if (event->type == ORACLES_EVENT_ROOM_ENTER) {
        /* A room entered by a scrolling transition, the only entry where it was
         * visible before: its objects may fade in.  A warp arrives on a blank
         * screen and shows its room whole. */
        memset(v->appear_seen, 0, sizeof v->appear_seen);
        v->appear_active = (oracles_guest_read8(v->guest, t->scroll_mode) & 0x7fu) == ORACLES_SCROLL_MODE_TRANSITION;   /* cutscene01 writes it before initializeRoom */
        v->appear_ready = 0;
        v->appear_ended = 0;
        for (unsigned i = 0; i < v->handoff_count; i++) if (!v->handoff[i].checked) v->handoff_unseen++;
        v->handoff_count = 0;
        v->handoff_armed = v->appear_active;
    } else if (event->type == ORACLES_EVENT_ROOM_INITIALIZED && v->appear_active) {
        /* Until the room entered is initialised, the OAM on screen is still the
         * room left's (the load waits for vblanks): nothing appears before. */
        v->appear_group = oracles_guest_read8(v->guest, t->active_group);
        v->appear_room = oracles_guest_read8(v->guest, t->active_room);
        v->appear_ready = 1;
    }
}

/* The object of a room's capture a live object is paired with: by its key as
 * the room created it and its rank among the numbered objects of that key
 * (docs/ARCHITECTURE.md, pairing), numbered, not placed at random. */
static const OraclesObjectRecord *paired_record(const entry *e, const OraclesObjectRecord *live, const OraclesObjectRecord *all, unsigned all_count)
{
    if (!e || !live->number || live->randomly_placed) return NULL;
    unsigned rank = 0;
    for (unsigned k = 0; k < all_count; k++)
        if (all[k].number && all[k].number < live->number && all[k].kind == live->kind && all[k].created_id == live->created_id
            && all[k].created_subid == live->created_subid && all[k].created_var03 == live->created_var03) rank++;
    unsigned seen = 0;
    for (unsigned k = 0; k < e->object_count; k++) {
        const OraclesObjectRecord *c = &e->objects[k];
        if (!c->number || c->kind != live->kind || c->created_id != live->created_id || c->created_subid != live->created_subid
            || c->created_var03 != live->created_var03) continue;
        if (seen++ != rank) continue;
        return c->randomly_placed ? NULL : c;
    }
    return NULL;
}

uint8_t ev_entry_live_key(OraclesEnhancedView *v, const entry *e, const OraclesObjectRecord *r)
{
    /* Paired once a frame for the entry asked about: the render path asks for each sprite past the window. */
    if (v->entry_keys_of != e || v->entry_keys_at != v->frame) {
        memset(v->entry_keys, 0xff, sizeof v->entry_keys);
        v->entry_keys_of = e;
        v->entry_keys_at = v->frame;
        OraclesObjectRecord live[ORACLES_OBJECT_RECORDS];
        const unsigned count = v->live_objects ? oracles_objects_snapshot(v->live_objects, live, ORACLES_OBJECT_RECORDS) : 0;
        for (unsigned k = 0; k < count; k++) {
            const OraclesObjectRecord *c = (live[k].enabled & 3u) == 1u ? paired_record(e, &live[k], live, count) : NULL;
            if (c) v->entry_keys[c - e->objects] = (uint8_t)(live[k].kind << 4 | (live[k].slot & 0x0fu));
        }
    }
    const ptrdiff_t at = r - e->objects;
    return at >= 0 && at < (ptrdiff_t)e->object_count ? v->entry_keys[at] : 0xffu;
}

void ev_entry_live_poses(OraclesEnhancedView *v, int start, uint8_t group, uint8_t room)
{
    memset(v->entry_live_pose, 0, sizeof v->entry_live_pose);
    v->entry_live_count = 0;
    v->pose_switch_entry = NULL;   /* a render's marks are counted in the composition that made it */
    memset(v->pose_switched, 0, sizeof v->pose_switched);
    if (start) {
        v->entry_poses_active = 1;
        v->entry_poses_group = group;
        v->entry_poses_room = room;
        memset(v->entry_created_pose, 0, sizeof v->entry_created_pose);
        memset(v->small_judged, 0, sizeof v->small_judged);
        memset(v->small_wrong, 0, sizeof v->small_wrong);
        memset(v->small_unjudged, 0, sizeof v->small_unjudged);
        memset(v->small_drawn, 0, sizeof v->small_drawn);
        v->small_scroll_judged = v->small_scroll_wrong = 0;
    }
    /* Through the transition and on the frame after, which shows the entry at the scroll's end; its entry as the
     * cache holds it now, the ghost may deliver it during the scroll. */
    const int entering = v->entry_poses_active && (v->observation.in_transition || v->was_in_transition);
    entry *e = entering ? ev_find_entry(v, v->entry_poses_group, v->entry_poses_room) : NULL;
    v->entry_poses_of = e && e->used && e->valid ? e : NULL;
    if (!v->entry_poses_of) return;
    /* The game draws a direction at random as it initialises many an enemy (the ghost drew its own, from another
     * state of the generator), and holds the pose it took until the scroll ends: taken on the frame it shows it
     * first, during the transition, and kept.  The scroll runs an enemy's code while its state is 0 alone
     * (_updateEnemiesIfStateIsZero), an interaction's or a part's while bit 7 of its enabled byte is set
     * (_updateInteractionsIfStateIsZero, updateParts): such one goes on changing, and keeps its capture's pose. */
    uint16_t poses[ORACLES_OBJECT_RECORDS];
    memset(poses, 0, sizeof poses);
    for (unsigned k = 0; k < e->object_count; k++) {
        if (!ev_record_shown(&e->objects[k])) continue;
        const uint8_t key = ev_entry_live_key(v, e, &e->objects[k]), kind = (uint8_t)(key >> 4), slot = (uint8_t)(key & 0x0fu);
        if (key == 0xffu || kind < ORACLES_OBJECT_KIND_INTERACTION || kind > ORACLES_OBJECT_KIND_PART) continue;
        uint16_t *created = &v->entry_created_pose[kind][slot];
        const uint8_t *live = oracles_guest_object(v->guest, slot, kind);
        const int held = kind == ORACLES_OBJECT_KIND_ENEMY || (live && !(live[ORACLES_OBJ_ENABLED] & 0x80u));
        if (!*created && held && v->observation.in_transition && live && live[ORACLES_OBJ_ENABLED] && live[ORACLES_OBJ_STATE] && (live[ORACLES_OBJ_VISIBLE] & 0x80u))
            *created = (uint16_t)(live[ORACLES_OBJ_OAM_DATA_ADDRESS] | live[ORACLES_OBJ_OAM_DATA_ADDRESS + 1] << 8);
        poses[k] = *created;
    }
    ev_entry_place_poses(v, e, poses);
}

void ev_entry_count_switches(OraclesEnhancedView *v, const entry *e, int32_t left, int32_t top, int32_t camera_x, int32_t camera_y)
{
    if (!e || v->pose_switch_entry != e) return;
    v->pose_switch_entry = NULL;
    int shown = 0;
    for (unsigned k = 0; k < e->object_count; k++) {
        if (!v->pose_switched[k]) continue;
        v->pose_switched[k] = 0;
        /* Its sprites in the pose drawn, inside the ghost's window and past it, at their place in the world. */
        const OraclesObjectRecord d = oracles_objects_as_drawn(&e->objects[k]);
        const OraclesObjectPlace place = { d.yh, d.xh, d.zh, (uint8_t)e->camera_y, (uint8_t)e->camera_x, d.oam_flags, d.oam_tile_base };
        OraclesObjectSprite s[ORACLES_OBJECT_SPRITES_MAX];
        const int n = v->rom ? oracles_object_sprites_pose(oracles_guest_tables(v->guest), v->rom, v->rom_size, &place, ev_entry_drawn_pose(v, e, &e->objects[k]), s, ORACLES_OBJECT_SPRITES_MAX) : 0;
        for (int i = 0; i < n && !shown; i++) {
            const int32_t x = left + e->camera_x + s[i].x, y = top + e->camera_y + s[i].y - (int32_t)ORACLES_ENHANCED_HUD_HEIGHT;
            shown = ev_shown_meets(v, camera_x, camera_y, x, y, 8, 16, 0);
        }
    }
    v->large_entry_pose_switches += (unsigned)shown;
}

/* Whether a live object is one the capture of its room showed: paired, and
 * drawn by the capture (ev_entry_draws: in its OAM, or past a large room's
 * window, built from its record). */
static const OraclesObjectRecord *paired_shown(const OraclesEnhancedView *v, const entry *e, const OraclesObjectRecord *live, const OraclesObjectRecord *all, unsigned all_count)
{
    const OraclesObjectRecord *c = paired_record(e, live, all, all_count);
    return c && ev_entry_draws(v, e, c) ? c : NULL;
}

static int shown_by_capture(const OraclesEnhancedView *v, const entry *e, const OraclesObjectRecord *live, const OraclesObjectRecord *all, unsigned all_count)
{
    return paired_shown(v, e, live, all, all_count) != NULL;
}

/* The box of an object's sprites in the capture, in room pixels: the ghost's
 * camera is at 0 in a small room, so an OAM entry at (y, x) covers the room's
 * pixels from (y - 16, x - 8).  Read from the ghost's own OAM and tags, an
 * entry off the screen left out: the capture does not show it there (Ages'
 * time portal flickers, and its hidden frame's entry is below the screen).  A
 * large room's entry adds the sprites it draws past its window, placed alike. */
static int capture_box(const OraclesEnhancedView *v, const entry *e, const OraclesObjectRecord *c, int32_t *left, int32_t *top, int32_t *right, int32_t *bottom)
{
    int any = 0;
    OraclesObjectSprite s[ORACLES_OBJECT_SPRITES_MAX];
    const int built = e->large ? ev_entry_unwritten_either(v, e, c, s) : 0;
    for (int i = 0; i < built; i++) {
        if (!any || s[i].x < *left) *left = s[i].x;
        if (!any || s[i].y < *top) *top = s[i].y;
        if (!any || s[i].x + 8 > *right) *right = s[i].x + 8;
        if (!any || s[i].y + 16 > *bottom) *bottom = s[i].y + 16;
        any = 1;
    }
    for (unsigned j = 0; j < e->tag_count; j++) {
        const OraclesSpriteTag *tag = &e->tags[j];
        if (tag->kind != c->kind || tag->slot != c->slot) continue;
        for (unsigned n = 0; n < tag->count && tag->first + n < 40u; n++) {
            const uint8_t *o = e->oam + (tag->first + n) * 4u;
            if (o[0] == 0 || o[1] == 0 || o[0] >= 160u || o[1] >= 168u) continue;
            const int32_t x = (int32_t)o[1] - 8, y = (int32_t)o[0] - 16;
            if (!any || x < *left) *left = x;
            if (!any || y < *top) *top = y;
            if (!any || x + 8 > *right) *right = x + 8;
            if (!any || y + 16 > *bottom) *bottom = y + 16;
            any = 1;
        }
    }
    return any;
}

/* The hand-off of the objects a capture showed (docs/ARCHITECTURE.md, who draws an object during an entry): once the
 * room entered is initialised, each such object is followed until its live twin
 * is visible.  A jump: the live twin appears elsewhere than the capture showed
 * it.  A hole frame: the object's box overlaps the game's window, where the
 * core draws and the capture does not, while its twin is not visible yet. */
static void measure_handoff(OraclesEnhancedView *v, const entry *captured, const OraclesObjectRecord *live, unsigned live_count)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    if (v->handoff_armed && captured) {
        v->handoff_armed = 0;
        for (unsigned k = 0; k < live_count && v->handoff_count < 48u; k++) {
            if ((live[k].enabled & 3u) != 1u) continue;
            const OraclesObjectRecord *c = paired_shown(v, captured, &live[k], live, live_count);
            if (!c) continue;
            int32_t l = 0, tp = 0, r = 0, b = 0;
            if (!capture_box(v, captured, c, &l, &tp, &r, &b)) continue;
            const int32_t origin_x = (int32_t)(v->appear_room & 0x0fu) * SMALL_ROOM_W, origin_y = (int32_t)(v->appear_room >> 4u) * (int32_t)ORACLES_GHOST_AREA_HEIGHT;
            v->handoff[v->handoff_count].kind = live[k].kind;
            v->handoff[v->handoff_count].slot = live[k].slot;
            v->handoff[v->handoff_count].checked = 0;
            v->handoff[v->handoff_count].shown = *c;
            v->handoff[v->handoff_count].box_left = origin_x + l;
            v->handoff[v->handoff_count].box_top = origin_y + tp;
            v->handoff[v->handoff_count].box_right = origin_x + r;
            v->handoff[v->handoff_count].box_bottom = origin_y + b;
            v->handoff_count++;
            v->handoff_shown++;
        }
    }
    for (unsigned i = 0; i < v->handoff_count; i++) {
        if (v->handoff[i].checked) continue;
        const uint8_t *object = oracles_guest_object(v->guest, v->handoff[i].slot, v->handoff[i].kind);
        if (!object || (object[ORACLES_OBJ_ENABLED] & 3u) != 1u) { v->handoff[i].checked = 1; continue; }   /* gone before it showed */
        /* The capture keeps an object once its own initialisation has run
         * (its state left 0); the live twin is followed to the same moment,
         * for an object is visible before its code has placed it (a monkey
         * sets its position after spawning the nine others).  One the
         * capture kept in state 0, waiting for Link, is judged as it is. */
        if ((object[ORACLES_OBJ_VISIBLE] & 0x80u) && (object[ORACLES_OBJ_STATE] != 0 || v->handoff[i].shown.state == 0)) {
            const OraclesObjectRecord *s = &v->handoff[i].shown;
            /* Against where the capture drew it, the frame whose OAM it keeps. */
            if (object[ORACLES_OBJ_Y] != s->drawn_y || object[ORACLES_OBJ_YH] != s->drawn_yh || object[ORACLES_OBJ_X] != s->drawn_x || object[ORACLES_OBJ_XH] != s->drawn_xh) v->handoff_jumps++;
            v->handoff[i].checked = 1;
            continue;
        }
        const int32_t wl = ob->window_left, wt = ob->window_top, wr = wl + (int32_t)ORACLES_ENHANCED_CORE_WIDTH, wb = wt + (int32_t)ORACLES_ENHANCED_AREA_HEIGHT;
        if (v->handoff[i].box_left < wr && v->handoff[i].box_right > wl && v->handoff[i].box_top < wb && v->handoff[i].box_bottom > wt) v->handoff_hole_frames++;
    }
}

/* The objects the capture of the room just entered showed that the live room
 * has none of, read as the fade's window closes, its objects settled: people
 * the neighbour showed that were not there (a capture older than the story
 * that decides them).  An object gone in the meantime counts too. */
static void count_orphans(OraclesEnhancedView *v)
{
    const entry *captured = ev_find_entry(v, v->appear_group, v->appear_room);
    if (!captured || !ev_entry_drawable(v, captured)) return;
    OraclesObjectRecord live[ORACLES_OBJECT_RECORDS];
    const unsigned live_count = oracles_objects_snapshot(v->live_objects, live, ORACLES_OBJECT_RECORDS);
    uint8_t twin[ORACLES_OBJECT_RECORDS] = { 0 };
    for (unsigned k = 0; k < live_count; k++) {
        const OraclesObjectRecord *c = (live[k].enabled & 3u) == 1u ? paired_shown(v, captured, &live[k], live, live_count) : NULL;
        if (c) twin[c - captured->objects] = 1;
    }
    for (unsigned k = 0; k < captured->object_count; k++) {
        const OraclesObjectRecord *c = &captured->objects[k];
        if (twin[k] || !c->number || c->randomly_placed) continue;
        if (ev_entry_draws(v, captured, c)) v->handoff_orphans++;
    }
}

void ev_fade_appearing(OraclesEnhancedView *v, int32_t camera_x, int32_t camera_y)
{
    if (!v->neighbour_objects || !v->appear_active || !v->appear_ready || !v->live_sprites || !v->live_objects) return;
    const OraclesEnhancedObservation *ob = &v->observation;
    /* The fade runs through the scroll and for as long as an object may still
     * be fading after it: the window closes FADE_FRAMES frames after the end. */
    if (!ob->in_transition) {
        if (!v->appear_ended) { v->appear_ended = 1; v->appear_end_frame = v->frame; }
        else if (v->frame > v->appear_end_frame + FADE_FRAMES) { v->appear_active = 0; count_orphans(v); return; }
    }
    const uint8_t *oam = oracles_guest_oam(v->guest), *io = oracles_guest_io(v->guest), *palettes = oracles_guest_obj_palettes(v->guest);
    const uint8_t *vram0 = oracles_guest_vram(v->guest, 0), *vram1 = oracles_guest_vram(v->guest, 1);
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const uint8_t *regs = oracles_guest_ptr(v->guest, t->gfx_regs3, 6);
    const uint8_t *bg_palettes = oracles_guest_bg_palettes(v->guest);
    if (!oam || !io || !palettes || !vram0 || !vram1 || !regs || !bg_palettes || !(io[IO_LCDC] & 0x02u)) return;

    OraclesObjectRecord live[ORACLES_OBJECT_RECORDS];
    const unsigned live_count = oracles_objects_snapshot(v->live_objects, live, ORACLES_OBJECT_RECORDS);
    const entry *captured = ev_find_entry(v, v->appear_group, v->appear_room);
    if (captured && !ev_entry_drawable(v, captured)) captured = NULL;
    measure_handoff(v, captured, live, live_count);
    OraclesSpriteTag tags[ORACLES_SPRITE_TAGS];
    const unsigned tag_count = oracles_sprites_tags_for_oam(v->live_sprites, oam, tags, ORACLES_SPRITE_TAGS);
    if (!tag_count) return;

    appearing sprites[40];
    unsigned count = 0;
    for (unsigned i = 0; i < tag_count; i++) {
        const OraclesSpriteTag *tag = &tags[i];
        if (tag->kind < 1u || tag->kind > 3u) continue;   /* Link, the companion, the items */
        const OraclesObjectRecord *record = NULL;
        for (unsigned k = 0; k < live_count; k++) if (live[k].kind == tag->kind && live[k].slot == tag->slot) { record = &live[k]; break; }
        /* Mode 1 only: mode 2 is the room left, cleared at the end of the scroll
         * and shown by its image; mode 3 persists across rooms. */
        if (!record || (record->enabled & 3u) != 1u) continue;
        if (shown_by_capture(v, captured, record, live, live_count)) continue;
        uint32_t *first = &v->appear_first[tag->kind][tag->slot];
        if (!v->appear_seen[tag->kind][tag->slot]) {
            v->appear_seen[tag->kind][tag->slot] = 1; *first = v->frame; v->faded_objects++;
            /* With the harness's check: the render of a large room's entry drew it past the ghost's window (whatever
             * says the capture shows it), and it fades in all the same, gone then back. */
            const OraclesObjectRecord *c = v->pose_verify && captured && captured->large ? paired_record(captured, record, live, live_count) : NULL;
            if (c && captured->beyond_drawn[c - captured->objects]) v->faded_entry_drawn++;
        }
        const uint32_t age = v->frame - *first + 1u;
        if (age >= FADE_FRAMES) continue;
        for (unsigned n = 0; n < tag->count && tag->first + n < 40u && count < 40u; n++) {
            sprites[count].oam_index = tag->first + n;
            sprites[count].alpha_256 = age * 256u / FADE_FRAMES;
            count++;
        }
    }
    if (!count) return;
    v->fade_frames++;

    /* The window as the LCD drew it without the sprites that appear. */
    uint8_t without[160];
    memcpy(without, oam, sizeof without);
    for (unsigned n = 0; n < count; n++) without[sprites[n].oam_index * 4u] = 0;   /* y 0: hidden */
    OraclesPpuInput in;
    in.vram = v->hybrid_vram;
    memcpy(v->hybrid_vram, vram0, 0x2000u);
    memcpy(v->hybrid_vram + 0x2000u, vram1, 0x2000u);
    in.oam = without;
    in.bg_palettes = bg_palettes;
    in.obj_palettes = palettes;
    in.colours = v->colours;
    const OraclesPpuRegs r = { (uint8_t)(regs[0] | 0x80u), (uint8_t)(ob->drawn_camera_y + ob->drawn_offset_y - (int)ORACLES_ENHANCED_HUD_HEIGHT),
                               (uint8_t)(ob->drawn_camera_x + ob->drawn_offset_x), regs[3], regs[4] };
    for (unsigned ly = 0; ly < ORACLES_PPU_HEIGHT; ly++) in.lines[ly] = r;
    oracles_ppu_render(&in, v->popup_frame);

    const unsigned height = (io[IO_LCDC] & 0x04u) ? 16u : 8u;
    for (unsigned n = 0; n < count; n++) {
        const uint8_t *e = oam + sprites[n].oam_index * 4u;
        const int sx = (int)e[1] - 8, sy = (int)e[0] - 16 - (int)ORACLES_ENHANCED_HUD_HEIGHT;
        const unsigned a = sprites[n].alpha_256;
        for (unsigned row = 0; row < height; row++)
            for (unsigned col = 0; col < 8u; col++) {
                const int gx = sx + (int)col, gy = sy + (int)row;
                if (gx < 0 || gx >= (int)ORACLES_ENHANCED_CORE_WIDTH || gy < 0 || gy >= (int)ORACLES_ENHANCED_AREA_HEIGHT) continue;
                const int32_t px = ob->window_left + gx - camera_x, py = ob->window_top + gy - camera_y;
                if (px < 0 || px >= (int32_t)v->size.width || py < 0 || py >= (int32_t)v->band_height) continue;
                uint32_t *dst = ev_band_pixel(v, (unsigned)px, (unsigned)py);
                const uint32_t shown = *dst, under = v->popup_frame[(ORACLES_ENHANCED_HUD_HEIGHT + (unsigned)gy) * ORACLES_PPU_WIDTH + (unsigned)gx];
                if (shown == under) continue;
                uint32_t out = shown & 0xff000000u;
                for (unsigned shift = 0; shift < 24u; shift += 8u) {
                    const unsigned s = (shown >> shift) & 0xffu, u = (under >> shift) & 0xffu;
                    out |= ((u * (256u - a) + s * a) >> 8) << shift;
                }
                *dst = out;
            }
    }
}

/* The objects of the room left that fade out (design, 6.2.2): at a scroll the
 * game's window leaves the room, whose objects it froze, and beyond the window
 * the room is shown by its capture, which holds only the objects it paired, at
 * the place it captured them.  Each other object, the companion, Link and his
 * items aside, is kept from the image of the room left, its pixels as the game
 * last drew it in normal play (they do not depend on the tiles the room entered
 * loads since): drawn whole beyond the window until the end of the scroll, as
 * frozen as the live object is, then fading out. */
static void start_vanish(OraclesEnhancedView *v, int32_t camera_x, int32_t camera_y)
{
    const entry *captured = ev_find_entry(v, v->left_group, v->left_room);
    if (captured && !ev_entry_drawable(v, captured)) captured = NULL;
    const unsigned height = (v->left_render_regs.lcdc & 0x04u) ? 16u : 8u;
    uint8_t under[160];
    memcpy(under, v->left_oam, sizeof under);
    unsigned objects = 0;
    for (unsigned i = 0; i < v->left_tag_count; i++) {
        const OraclesSpriteTag *tag = &v->left_tags[i];
        const OraclesObjectRecord *record = NULL;
        for (unsigned k = 0; k < v->left_object_count; k++)
            if (v->left_objects[k].kind == tag->kind && v->left_objects[k].slot == tag->slot) { record = &v->left_objects[k]; break; }
        if (!record || (record->kind == ORACLES_OBJECT_KIND_INTERACTION && record->id == INTERAC_ERA_OR_SEASON_INFO)) continue;
        const OraclesObjectRecord *c = paired_shown(v, captured, record, v->left_objects, v->left_object_count);
        if (c && c->drawn_yh == record->yh && c->drawn_xh == record->xh) continue;   /* the capture shows it there */
        int32_t l = 0, t = 0, r = 0, b = 0;
        int any = 0;
        for (unsigned n = 0; n < tag->count && tag->first + n < 40u; n++) {
            uint8_t *o = under + (tag->first + n) * 4u;
            if (o[0] == 0) continue;
            /* The image is an LCD frame's game area: its line 0 is the screen's 16, the OAM's 32. */
            const int32_t x = (int32_t)o[1] - 8, y = (int32_t)o[0] - 16 - (int32_t)ORACLES_ENHANCED_HUD_HEIGHT;
            if (!any || x < l) l = x;
            if (!any || y < t) t = y;
            if (!any || x + 8 > r) r = x + 8;
            if (!any || y + (int32_t)height > b) b = y + (int32_t)height;
            any = 1;
            o[0] = 0;   /* y 0: hidden */
        }
        if (any && ev_shown_meets(v, camera_x, camera_y, v->left_left + l, v->left_top + t, r - l, b - t, 0)) objects++;
    }
    if (!objects) return;
    /* Their pixels: where the image differs from its render without them. */
    OraclesPpuInput in;
    in.vram = v->left_vram;
    in.oam = under;
    in.bg_palettes = v->left_palettes;
    in.obj_palettes = v->left_obj_palettes;
    in.colours = v->raw_colours;
    for (unsigned ly = 0; ly < ORACLES_PPU_HEIGHT; ly++) in.lines[ly] = v->left_render_regs;
    const unsigned first = ORACLES_PPU_HEIGHT - ORACLES_GHOST_AREA_HEIGHT;
    oracles_ppu_render_wide_lines(&in, v->hybrid_frame, ORACLES_PPU_WIDTH, first, ORACLES_PPU_HEIGHT);
    const uint32_t *without = v->hybrid_frame + first * ORACLES_PPU_WIDTH;
    for (unsigned i = 0; i < ORACLES_GHOST_AREA_WIDTH * ORACLES_GHOST_AREA_HEIGHT; i++)
        v->vanish_area[i] = v->left_area[i] != without[i] ? v->left_area[i] : VANISH_NONE;
    v->vanish_active = 1;
    v->vanish_first = 0;
    v->vanish_left = v->left_left;
    v->vanish_top = v->left_top;
    v->vanish_epoch = v->left_epoch;
    v->faded_out_objects += objects;
}

/* The first frame of a transition: the last capture of the room in play, its
 * objects in it, becomes the image of the room left (design, 6.2.2), drawn
 * where no capture of that room is; at a scroll, what the capture does not
 * show of its objects is kept from it to fade out.  A warp shows nothing of
 * the room it leaves. */
void ev_keep_left_image(OraclesEnhancedView *v, int32_t camera_x, int32_t camera_y)
{
    memcpy(v->left_area, ev_source_area(v), sizeof v->left_area);
    v->left_group = v->source_group;
    v->left_room = v->source_room;
    v->left_entered_side = v->ref_entered_side;
    v->left_left = v->source_left;
    v->left_top = v->source_top;
    v->left_epoch = v->source_epoch;
    v->left_pipeline = v->source_pipeline;
    memcpy(v->left_vram, v->source_vram, sizeof v->left_vram);
    v->left_regs = v->source_regs;
    memcpy(v->left_palettes, v->source_palettes, sizeof v->left_palettes);
    v->left_render_regs = v->source_render_regs;
    memcpy(v->left_oam, v->source_oam, sizeof v->left_oam);
    memcpy(v->left_obj_palettes, v->source_obj_palettes, sizeof v->left_obj_palettes);
    memcpy(v->left_tags, v->source_tags, v->source_tag_count * sizeof v->left_tags[0]);
    v->left_tag_count = v->source_tag_count;
    memcpy(v->left_objects, v->source_objects, v->source_object_count * sizeof v->left_objects[0]);
    v->left_object_count = v->source_object_count;
    v->left_shown_version = 0;
    v->left_valid = 1;
    v->vanish_active = 0;
    /* The room the window still shows on a scroll's first frame: the room left
     * (a capture kept for another room stands beside it). */
    const OraclesEnhancedObservation *ob = &v->observation;
    if (ob->in_scroll && v->left_epoch == ob->epoch && v->left_left == ob->window_left && v->left_top == ob->window_top) start_vanish(v, camera_x, camera_y);
}

/* A pixel of an object kept from the room left, `colour` (RGB555) at world (wx, wy), over what the band shows there with
 * an opacity of a/256: outside the game's window, where the core draws the live game, and behind the background's
 * colours where its sprite's attribute `attr` says so and the band knows that background.  Returns whether it was
 * drawn. */
static int draw_kept_pixel(OraclesEnhancedView *v, int32_t wx, int32_t wy, uint32_t colour, unsigned a, uint8_t attr, int32_t camera_x, int32_t camera_y)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    const int32_t wl = ob->window_left, wt = ob->window_top;
    if (wx >= wl && wx < wl + (int32_t)ORACLES_ENHANCED_CORE_WIDTH && wy >= wt && wy < wt + (int32_t)ORACLES_ENHANCED_AREA_HEIGHT) return 0;
    const int32_t px = wx - camera_x, py = wy - camera_y;
    if (px < 0 || px >= (int32_t)v->size.width || py < 0 || py >= (int32_t)v->band_height) return 0;
    if ((attr & 0x80u) && ev_background_hides(v, wx, wy, attr)) return 0;
    uint32_t *dst = ev_band_pixel(v, (unsigned)px, (unsigned)py);
    const uint32_t shown = *dst, object = oracles_enhanced_faded_pixel(v->colours, colour, v->fade_effective);
    uint32_t out = shown & 0xff000000u;
    for (unsigned shift = 0; shift < 24u; shift += 8u) {
        const unsigned s = (shown >> shift) & 0xffu, o = (object >> shift) & 0xffu;
        out |= ((s * (256u - a) + o * a) >> 8) << shift;
    }
    *dst = out;
    return 1;
}

/* The objects kept from the image of the room left, over whatever the band
 * draws at their room's place (its capture): whole until the scroll ends, then
 * with an opacity falling from one to zero over FADE_FRAMES frames; outside
 * the game's window, where the core draws the live game, and inside their room. */
void ev_fade_vanishing(OraclesEnhancedView *v, int32_t camera_x, int32_t camera_y)
{
    if (!v->vanish_active) return;
    const OraclesEnhancedObservation *ob = &v->observation;
    if (ob->epoch != v->vanish_epoch) { v->vanish_active = 0; return; }
    if (!v->vanish_first && !ob->in_scroll) v->vanish_first = v->frame;
    const uint32_t age = v->vanish_first ? v->frame - v->vanish_first + 1u : 0u;
    if (age >= FADE_FRAMES) { v->vanish_active = 0; return; }
    const unsigned a = (FADE_FRAMES - age) * 256u / FADE_FRAMES;
    int drew = 0;
    for (unsigned y = 0; y < ORACLES_GHOST_AREA_HEIGHT; y++)
        for (unsigned x = 0; x < ORACLES_GHOST_AREA_WIDTH; x++) {
            const uint32_t colour = v->vanish_area[y * ORACLES_GHOST_AREA_WIDTH + x];
            if (colour != VANISH_NONE) drew |= draw_kept_pixel(v, v->vanish_left + (int32_t)x, v->vanish_top + (int32_t)y, colour, a, 0, camera_x, camera_y);
        }
    if (drew && age) v->fade_out_frames++;
}

/* ---- the objects of a large room a scroll leaves ---------------------------------------- */

/* One sprite of the object `n` kept in layer `l`, at (x, y) in the room (the game's screen with its camera at the
 * room's corner). */
static void keep_exit_sprite(exit_layer *l, unsigned n, int x, int y, uint8_t tile, uint8_t attr, int own)
{
    if (l->sprite_count >= LARGE_OBJECT_SPRITES) return;
    l->sprites[l->sprite_count++] = (exit_sprite){ (int16_t)(x + (int)EXIT_MARGIN), (int16_t)(y - (int)ORACLES_ENHANCED_HUD_HEIGHT + (int)EXIT_MARGIN), tile, attr, (uint8_t)n, (uint8_t)(own != 0) };
}

/* The pixels of the sprites kept, the last kept on top, with the tiles and palettes the game has now: those it draws
 * its own part of them with in its window through the scroll. */
static void render_exit_layer(OraclesEnhancedView *v, exit_layer *l)
{
    const uint8_t *palettes = oracles_guest_obj_palettes(v->guest);
    const uint8_t *banks[2] = { oracles_guest_vram(v->guest, 0), oracles_guest_vram(v->guest, 1) };
    if (!palettes || !banks[0] || !banks[1]) return;
    for (unsigned i = 0; i < EXIT_W * EXIT_H; i++) l->area[i] = VANISH_NONE;
    for (unsigned i = 0; i < l->sprite_count; i++) {
        const exit_sprite *s = &l->sprites[i];
        const uint8_t *bank = banks[(s->attr >> 3) & 1u], *palette = palettes + (s->attr & 0x07u) * 8u;
        for (unsigned row = 0; row < l->height; row++) {
            const int ry = s->y + (int)row;
            const unsigned line = (s->attr & 0x40u) ? l->height - 1u - row : row;
            const unsigned t = l->height == 16u ? ((s->tile & 0xfeu) + (line >> 3)) : s->tile;
            const uint8_t lo = bank[t * 16u + (line & 7u) * 2u], hi = bank[t * 16u + (line & 7u) * 2u + 1u];
            for (unsigned col = 0; col < 8u; col++) {
                const int rx = s->x + (int)col;
                const unsigned bit = (s->attr & 0x20u) ? col : 7u - col;
                const unsigned colour = ((lo >> bit) & 1u) | (((hi >> bit) & 1u) << 1);
                if (!colour || rx < 0 || rx >= (int)EXIT_W || ry < 0 || ry >= (int)EXIT_H) continue;
                l->area[(unsigned)ry * EXIT_W + (unsigned)rx] = (uint32_t)(palette[colour * 2u] | (palette[colour * 2u + 1u] << 8)) & 0x7fffu;
                l->owner[(unsigned)ry * EXIT_W + (unsigned)rx] = (uint8_t)(s->object | (s->attr & 0x80u));
            }
        }
    }
}

/* The sprites of the objects kept from the drawing `f` of a large room: its
 * sprites as drawn, placed by the window, or with `frozen` each object's built
 * again from its fields as the game draws it in a scroll (its place, pose and
 * shadow, no grass nor puddle); in the drawing's order (the first on top). */
static void keep_exit_sprites(OraclesEnhancedView *v, exit_layer *l, const large_object_frame *f, int frozen)
{
    l->sprite_count = 0;
    uint8_t posed[ORACLES_OBJECT_RECORDS] = { 0 };
    const OraclesGuestTables *t = oracles_guest_tables(v->guest);
    const int camera_x = oracles_guest_read8(v->guest, t->camera_x), camera_y = oracles_guest_read8(v->guest, t->camera_y);   /* the builder's */
    /* The drawing on screen placed by the window, as the overlay drew it beyond the window in play: nothing moves as the
     * scroll starts.  The game's own drawing of the scroll stands in the room's place, as the builder places it. */
    const int window_x = (int)(v->observation.window_left - v->observation.world.origin_x), window_y = (int)(v->observation.window_top - v->observation.world.origin_y);
    for (int i = (int)f->count - 1; i >= 0; i--) {
        const uint8_t key = f->object_of[i];
        const unsigned kind = key >> 4u;
        if (key == 0xffu || kind < ORACLES_OBJECT_KIND_INTERACTION || kind > ORACLES_OBJECT_KIND_PART) continue;
        const uint8_t *object = oracles_guest_object(v->guest, key & 0x0fu, kind);
        if (!object || (object[ORACLES_OBJ_ENABLED] & 3u) != 2u) continue;
        if (kind == ORACLES_OBJECT_KIND_INTERACTION && object[ORACLES_OBJ_ID] == INTERAC_ERA_OR_SEASON_INFO) continue;
        unsigned n = 0;
        while (n < l->count && l->keys[n] != key) n++;
        if (n == l->count) {
            l->keys[n] = key;
            l->ids[n] = object[ORACLES_OBJ_ID];
            l->blocks_before[n] = (uint16_t)(object[ORACLES_OBJ_OAM_DATA_ADDRESS] | object[ORACLES_OBJ_OAM_DATA_ADDRESS + 1] << 8);
            l->record_of[n] = 0xffu;
            for (unsigned k = 0; k < l->record_count; k++)
                if (l->records[k].kind == kind && l->records[k].slot == (key & 0x0fu)) l->record_of[n] = (uint8_t)k;
            l->count++;
        }
        const OraclesObjectSprite *s = &f->sprites[i];
        if (!frozen) { keep_exit_sprite(l, n, window_x + s->x, window_y + s->y, s->tile, s->attr, s->effect == ORACLES_SPRITE_OWN); continue; }
        if (posed[n]) continue;
        posed[n] = 1;
        /* Built where the camera stands, placed back by it.  The game hides those its screen has left: one hidden
         * so, all of it past the game's screen, is built from its pose alone, without the shadow only the visible
         * queue; one hidden otherwise (a flicker) is not kept, as the game shows it no more. */
        OraclesObjectSprite built[ORACLES_OBJECT_SPRITES_MAX];
        int count = oracles_object_sprites_build(v->guest, object, v->rom, v->rom_size, built, ORACLES_OBJECT_SPRITES_MAX);
        if (count == 0) {
            const OraclesObjectPlace place = { object[ORACLES_OBJ_YH], object[ORACLES_OBJ_XH], object[ORACLES_OBJ_ZH], (uint8_t)camera_y, (uint8_t)camera_x,
                                               object[ORACLES_OBJ_OAM_FLAGS], object[ORACLES_OBJ_OAM_TILE_INDEX_BASE] };
            const uint16_t block = (uint16_t)(object[ORACLES_OBJ_OAM_DATA_ADDRESS] | object[ORACLES_OBJ_OAM_DATA_ADDRESS + 1] << 8);
            count = oracles_object_sprites_pose(t, v->rom, v->rom_size, &place, block, built, ORACLES_OBJECT_SPRITES_MAX);
            for (int k = 0; k < count; k++)
                if (built[k].in_window) count = 0;
        }
        for (int k = count - 1; k >= 0; k--) keep_exit_sprite(l, n, camera_x + built[k].x, camera_y + built[k].y, built[k].tile, built[k].attr, built[k].effect == ORACLES_SPRITE_OWN);
    }
}

/* Through the scroll, each object kept, still the one its slot held, whose own
 * entries the game all writes on its LCD (each at least in part, as many as
 * kept) takes the game's drawing of it, placed by the window: one it animates
 * through the scroll (a portal's turn) keeps its pose across the window's edge.
 * One with an entry the game leaves out (past its screen) is built again in the
 * pose the entries it writes show (ev_exit_pose_sprites), the last kept when
 * none builds them. */
static void follow_exit_sprites(OraclesEnhancedView *v, exit_layer *l, const uint8_t *oam)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    OraclesSpriteTag tags[ORACLES_SPRITE_TAGS];
    const unsigned tag_count = v->live_sprites ? oracles_sprites_tags_for_oam(v->live_sprites, oam, tags, ORACLES_SPRITE_TAGS) : 0u;
    const int window_x = (int)(ob->window_left - ob->world.origin_x), window_y = (int)(ob->window_top - ob->world.origin_y);
    for (unsigned i = 0; i < tag_count; i++) {
        const OraclesSpriteTag *tag = &tags[i];
        if (tag->terrain_effect || tag->kind < ORACLES_OBJECT_KIND_INTERACTION || tag->kind > ORACLES_OBJECT_KIND_PART || tag->first + tag->count > 40u) continue;
        const uint8_t key = (uint8_t)(tag->kind << 4 | (tag->slot & 0x0fu));
        unsigned n = 0, own = 0, on_lcd = 0;
        while (n < l->count && l->keys[n] != key) n++;
        if (n == l->count) continue;
        const uint8_t *object = oracles_guest_object(v->guest, tag->slot, tag->kind);
        if (!object || (object[ORACLES_OBJ_ENABLED] & 3u) != 2u || object[ORACLES_OBJ_ID] != l->ids[n]) continue;
        for (unsigned k = 0; k < l->sprite_count; k++) own += l->sprites[k].object == n && l->sprites[k].own;
        for (unsigned k = 0; k < tag->count; k++) {
            const uint8_t *entry = oam + (tag->first + k) * 4u;
            on_lcd += entry[0] != 0 && entry[0] < 160u && entry[1] != 0 && entry[1] < 168u;
        }
        if (!own) continue;
        if (on_lcd != tag->count || own != tag->count) {
            /* An entry left out (past the game's screen) or off its LCD: all of it built again in the pose the entries
             * on its LCD show, when one builds them, so that the part past the window steps with the part inside. */
            OraclesObjectSprite built[ORACLES_OBJECT_SPRITES_MAX];
            const int count = on_lcd ? ev_exit_pose_sprites(v, object, l->blocks_before[n], oam, tag, window_x, window_y, built) : 0;
            if (count != (int)own) continue;
            unsigned b = own;   /* kept in the reverse of the block's order, as built */
            for (unsigned j = 0; j < l->sprite_count; j++) {
                exit_sprite *s = &l->sprites[j];
                if (s->object != n || !s->own) continue;
                const OraclesObjectSprite *from = &built[--b];
                s->x = (int16_t)(from->x + (int)EXIT_MARGIN);
                s->y = (int16_t)(from->y - (int)ORACLES_ENHANCED_HUD_HEIGHT + (int)EXIT_MARGIN);
                s->tile = from->tile;
                s->attr = from->attr;
            }
            continue;
        }
        unsigned k = tag->count;   /* kept the last on top, the game's first entry on top */
        for (unsigned j = 0; j < l->sprite_count; j++) {
            exit_sprite *s = &l->sprites[j];
            if (s->object != n || !s->own) continue;
            const uint8_t *entry = oam + (tag->first + --k) * 4u;
            s->x = (int16_t)(window_x + (int)entry[1] - 8 + (int)EXIT_MARGIN);
            s->y = (int16_t)(window_y + (int)entry[0] - 16 - (int)ORACLES_ENHANCED_HUD_HEIGHT + (int)EXIT_MARGIN);
            s->tile = entry[2];
            s->attr = entry[3];
        }
    }
    for (unsigned n = 0; n < l->count; n++) {
        const uint8_t *object = oracles_guest_object(v->guest, l->keys[n] & 0x0fu, l->keys[n] >> 4u);
        if (object) l->blocks_before[n] = (uint16_t)(object[ORACLES_OBJ_OAM_DATA_ADDRESS] | object[ORACLES_OBJ_OAM_DATA_ADDRESS + 1] << 8);
    }
}

/* A large room has no image of its own (design, 6.2.2): its capture is the
 * render of its terrain alone, drawn whole beyond the window through the
 * scroll, and the objects beyond the window are drawn in play from the game's
 * drawing (ev_overlay_large_objects), which the scroll stops.  Each object the
 * scroll freezes (mode 2, Link, the companion, the items, the objects that
 * persist and the area's blurb aside) is kept from the drawing on screen as it
 * starts, beyond the window too.  The scroll's first frame updated the objects
 * once more: once the game puts its own drawing of the scroll on screen, they
 * are built again as it froze them, then follow its drawing of each whose
 * entries it all writes (follow_exit_sprites).  Through the scroll their pixels follow the
 * tiles and palettes the game draws them with in its window; then they hold.
 * The objects kept from the scroll before, still shown, fade out. */
void ev_keep_large_exit(OraclesEnhancedView *v)
{
    const OraclesEnhancedObservation *ob = &v->observation;
    exit_layer *l = &v->exits[0];
    if (!ob->in_transition) {
        v->exit_kept = 0;
        /* Their records as play last had them: the room entered numbers its own once loaded. */
        if (ob->large_grid && ob->playing && v->live_objects) {
            v->large_record_count = oracles_objects_snapshot(v->live_objects, v->large_records, ORACLES_OBJECT_RECORDS);
            v->large_record_group = v->observer.ref_group;
            v->large_record_room = v->observer.ref_room;
        }
        return;
    }
    const uint8_t *io = oracles_guest_io(v->guest), *oam = oracles_guest_oam(v->guest);
    if (!io || !oam || !v->rom || !ob->in_scroll || !ob->large_grid) return;
    if (v->exit_kept) {
        if (!l->active || ob->epoch != l->epoch) return;
        if (!l->frozen && memcmp(oam, l->drawing.oam, sizeof l->drawing.oam) != 0) {
            keep_exit_sprites(v, l, &l->drawing, 1);
            l->frozen = 1;
        }
        if (l->frozen) follow_exit_sprites(v, l, oam);
        render_exit_layer(v, l);
        return;
    }
    v->exit_kept = 1;
    if (l->active) {
        if (!l->fade_from) l->fade_from = v->frame;
        if (!l->first) l->first = v->frame;
        v->exits[1] = *l;
    }
    l->active = 0;
    const uint8_t group = v->observer.ref_group, room = v->observer.ref_room;
    const large_object_frame *f = ev_large_drawing_shown(v, group, room);
    if (!f) return;
    l->drawing = *f;
    l->height = (io[IO_LCDC] & 0x04u) ? 16u : 8u;
    const int records = v->large_record_group == group && v->large_record_room == room;
    l->record_count = records ? v->large_record_count : 0u;
    memcpy(l->records, v->large_records, l->record_count * sizeof l->records[0]);
    l->count = 0;
    keep_exit_sprites(v, l, f, 0);
    render_exit_layer(v, l);
    l->active = l->count != 0;
    l->frozen = 0;
    l->first = 0;
    l->fade_from = 0;
    l->group = group;
    l->room = room;
    l->left = ob->world.origin_x - (int32_t)EXIT_MARGIN;
    l->top = ob->world.origin_y - (int32_t)EXIT_MARGIN;
    l->epoch = ob->epoch;
}

/* The objects kept from a large room a scroll left, at their place in the
 * world beyond the game's window (the core draws them inside, as the game
 * scrolls them): whole until the scroll ends, and then as long as the room is
 * drawn from its terrain alone, as the image of a small room shows them.  From
 * the first frame the room's entry stands there, those it shows where the game
 * last drew them are left to it and the others fade out over FADE_FRAMES
 * frames, as a small room's do; so do they all from the first frame nothing
 * shows the room, or the next scroll's start.  Dropped with Link back in the
 * room, as the room goes dark at the scroll's end (the rooms Link is not in
 * kept dark), and past the scroll's end with the neighbours' objects off. */
static void draw_exit_layer(OraclesEnhancedView *v, exit_layer *l, int32_t camera_x, int32_t camera_y)
{
    if (!l->active) return;
    const OraclesEnhancedObservation *ob = &v->observation;
    const int back = !ob->in_transition && v->observer.ref_group == l->group && v->observer.ref_room == l->room;
    if (ob->epoch != l->epoch || v->observer.ref_group != l->group || back) { l->active = 0; return; }
    if (!l->first && !ob->in_scroll) l->first = v->frame;
    if (l->first && (!v->neighbour_objects || ev_room_hidden(v, l->group, l->room))) { l->active = 0; return; }
    if (l->first && !l->fade_from && (l->entry_drawn || !l->terrain_drawn)) l->fade_from = v->frame;
    unsigned alpha[ORACLES_OBJECT_RECORDS];
    if (!l->fade_from) {
        for (unsigned n = 0; n < l->count; n++) alpha[n] = 256u;
    } else {
        const uint32_t age = v->frame - l->fade_from + 1u;
        if (age >= FADE_FRAMES) { l->active = 0; return; }
        const entry *e = l->entry_drawn ? ev_find_entry(v, l->group, l->room) : NULL;
        if (e && !ev_entry_drawable(v, e)) e = NULL;
        for (unsigned n = 0; n < l->count; n++) {
            const OraclesObjectRecord *r = l->record_of[n] != 0xffu ? &l->records[l->record_of[n]] : NULL;
            const OraclesObjectRecord *c = r ? paired_shown(v, e, r, l->records, l->record_count) : NULL;
            alpha[n] = c && c->drawn_yh == r->yh && c->drawn_xh == r->xh ? 0u : (FADE_FRAMES - age) * 256u / FADE_FRAMES;
        }
    }
    for (unsigned y = 0; y < EXIT_H; y++)
        for (unsigned x = 0; x < EXIT_W; x++) {
            const uint32_t colour = l->area[y * EXIT_W + x];
            if (colour == VANISH_NONE) continue;
            const uint8_t owner = l->owner[y * EXIT_W + x];
            if (alpha[owner & 0x7fu])
                draw_kept_pixel(v, l->left + (int32_t)x, l->top + (int32_t)y, colour, alpha[owner & 0x7fu], owner & 0x80u, camera_x, camera_y);
        }
}

void ev_draw_large_exit(OraclesEnhancedView *v, int32_t camera_x, int32_t camera_y)
{
    draw_exit_layer(v, &v->exits[1], camera_x, camera_y);
    draw_exit_layer(v, &v->exits[0], camera_x, camera_y);
}

void oracles_enhanced_view_fade_out_counts(const OraclesEnhancedView *v, unsigned *frames, unsigned *objects)
{
    if (frames) *frames = v->fade_out_frames;
    if (objects) *objects = v->faded_out_objects;
}

void oracles_enhanced_view_fade_counts(const OraclesEnhancedView *v, unsigned *frames, unsigned *objects)
{
    if (frames) *frames = v->fade_frames;
    if (objects) *objects = v->faded_objects;
}

unsigned oracles_enhanced_view_faded_entry_drawn(const OraclesEnhancedView *v) { return v->faded_entry_drawn; }

void oracles_enhanced_view_handoff_counts(const OraclesEnhancedView *v, unsigned *shown, unsigned *jumps, unsigned *hole_frames, unsigned *unseen)
{
    if (shown) *shown = v->handoff_shown;
    if (jumps) *jumps = v->handoff_jumps;
    if (hole_frames) *hole_frames = v->handoff_hole_frames;
    if (unseen) *unseen = v->handoff_unseen;
}

unsigned oracles_enhanced_view_handoff_orphans(const OraclesEnhancedView *v) { return v->handoff_orphans; }

int oracles_enhanced_view_beside_orphans(const OraclesEnhancedView *v, unsigned direction, const struct OraclesGhostResult *witness)
{
    if (direction > 3u || !v->shown[direction] || v->shown_slot[direction] >= v->slot_count || !witness) return -1;
    const entry *e = &v->slots[v->shown_slot[direction]];
    if (!ev_entry_drawable(v, e) || e->refresh || e->rerun || witness->group != e->group || witness->room != e->room) return -1;   /* run again already: judged once delivered */
    uint8_t twin[ORACLES_OBJECT_RECORDS] = { 0 };
    for (unsigned k = 0; k < witness->object_count; k++) {
        const OraclesObjectRecord *w = &witness->objects[k];
        int drawn = e->large;   /* a large room's people past the window, which the witness's OAM does not hold either */
        for (unsigned j = 0; j < witness->tag_count && !drawn; j++)
            drawn = !witness->tags[j].terrain_effect && witness->tags[j].kind == w->kind && witness->tags[j].slot == w->slot;
        const OraclesObjectRecord *c = drawn ? paired_shown(v, e, w, witness->objects, witness->object_count) : NULL;
        if (c) twin[c - e->objects] = 1;
    }
    int orphans = 0;
    for (unsigned k = 0; k < e->object_count; k++) {
        const OraclesObjectRecord *c = &e->objects[k];
        if (twin[k] || !c->number || c->randomly_placed) continue;
        orphans += ev_entry_draws(v, e, c);
    }
    return orphans;
}
