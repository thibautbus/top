/* Enhanced check: along a replayed route, the Enhanced surface
 * of every frame is composed by the view and hashed; the camera is watched
 * for holes and jumps; the modes are counted.  Writes DIR/frames.tsv (one
 * line per frame: hash, mode, camera, room, Link, transition state) and
 * prints the report with the hash of the whole run, which two replays must
 * reproduce. */
#ifndef ORACLES_ENHANCED_CHECK_H
#define ORACLES_ENHANCED_CHECK_H

#include "room_transition.h"
#include "view.h"

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OraclesEnhancedCheck OraclesEnhancedCheck;

/* `ghost_budget` 0: the ghost runs in its worker thread, as in play (the
 * composition is then not reproducible); N: synchronous, N guest frames per
 * host frame. */
OraclesEnhancedCheck *oracles_enhanced_check_start(OraclesCore *core, OraclesGuest *guest,
                                                   const uint8_t *rom, size_t rom_size, const char *dir, unsigned ghost_budget);
/* The guest went to the other half of an image of two games: what the check remembers of the frames before forgotten. */
void oracles_enhanced_check_half_switched(OraclesEnhancedCheck *check, const uint8_t *rom, size_t rom_size);
/* A frame the game spends between two halves, which the check's frame's end does not see: its surface, as composed,
 * recorded or compared with --enhanced-surfaces-out and -against as the others, with the floating panels as the
 * presenter lays them over it; its hash taken as the check's frame's end takes it (oracles_enhanced_check_last_hash). */
uint64_t oracles_enhanced_check_held_frame(OraclesEnhancedCheck *check, const uint32_t *surface, uint32_t frame);
/* The hash of the surface last composed by the check's frame's end. */
uint64_t oracles_enhanced_check_last_hash(const OraclesEnhancedCheck *check);
/* At `frame`, the core's state and the view's host state are saved; 120
 * frames later both are loaded back. Outside a scroll, neighbours are
 * compared with the saved topology. If the save was during a scroll, the
 * natural topology immediately before the load is used once play has settled
 * on the destination identity captured at F. In both cases the post-load
 * wait is 300 frames (the route diverges after the load, so the run hash is
 * not the plain one). */
void oracles_enhanced_check_reload_at(OraclesEnhancedCheck *check, uint32_t frame);
void oracles_enhanced_check_hotbar_forget_at(OraclesEnhancedCheck *check, uint32_t frame);
/* The state loaded at the frame it was saved, not 120 frames later: the game stays on the route, frame for frame as
 * without the load, and only the view has lost what it held. */
void oracles_enhanced_check_reload_in_place(OraclesEnhancedCheck *check);
/* The state loaded `frames` after the save rather than 120: far enough on the route for a state of one half of an image
 * of two games to be loaded in the other half's rooms. */
void oracles_enhanced_check_reload_after(OraclesEnhancedCheck *check, uint32_t frames);
/* The surfaces from frame `from`, written to `out` or held against those a run wrote to `against`: a pixel the view
 * shows that the run without the load showed otherwise is a wrong picture, one left black is not (enhanced.against_*). */
void oracles_enhanced_check_surfaces(OraclesEnhancedCheck *check, const char *out, uint32_t from, const char *against);
/* The continuous transitions, whose progress the reload saves and loads back with the rest, as the launcher does. */
void oracles_enhanced_check_set_transition(OraclesEnhancedCheck *check, OraclesRoomTransition *transition);
/* Writes the surface composed at `frame` to `path` as a PPM, sixteen at most: to look at what a figure says. */
void oracles_enhanced_check_surface_at(OraclesEnhancedCheck *check, uint32_t frame, const char *path);
/* The view under check, for what feeds it from outside the check (the hotbar's model). */
struct OraclesEnhancedView *oracles_enhanced_check_view(OraclesEnhancedCheck *check);
/* The camera profile (1 or 2), before the first frame. */
void oracles_enhanced_check_set_camera_profile(OraclesEnhancedCheck *check, unsigned profile);
void oracles_enhanced_check_set_link_phase(OraclesEnhancedCheck *check, int enabled);
void oracles_enhanced_check_set_subpixel(OraclesEnhancedCheck *check, int enabled);
/* The sub-pixel camera switched during the run, off if on and on if off, before each of these frames is composed
 * (oracles_enhanced_view_switch_subpixel), up to eight. */
void oracles_enhanced_check_subpixel_switch_at(OraclesEnhancedCheck *check, const uint32_t *frames, unsigned count);
/* The status bar switched to floating during the run, or back to `base` (the run's --hud) if floating, before each of
 * these frames is composed, as Display's HUD from the pause, up to eight. */
void oracles_enhanced_check_hud_switch_at(OraclesEnhancedCheck *check, const uint32_t *frames, unsigned count, int base);
void oracles_enhanced_check_unvisited_switch_at(OraclesEnhancedCheck *check, const uint32_t *frames, const int *modes, unsigned count);
/* The touch controls' rectangles on the surface, given to the view too: the floating panels must keep clear of them. */
void oracles_enhanced_check_floating_avoid(OraclesEnhancedCheck *check, const int32_t (*rects)[4], unsigned count);
/* From `from`, the world band written to `out` (a replay under the HUD band), or held against the one `against` holds
 * (the same replay floating), world row by world row. */
void oracles_enhanced_check_band_surfaces(OraclesEnhancedCheck *check, const char *out, uint32_t from, const char *against);
/* The drawn-back view's surface, 480x270, before the first frame. */
void oracles_enhanced_check_set_zoom_out(OraclesEnhancedCheck *check, int enabled);
/* The surface of a view's level in a screen's shape (oracles_enhanced_view_size), before the first frame. */
void oracles_enhanced_check_set_size(OraclesEnhancedCheck *check, OraclesEnhancedSize size);
/* Each frame held to the Game Boy's period (59.7275 Hz), as a session plays
 * it: what the ghost in its thread delivers in a frame of play. */
void oracles_enhanced_check_set_paced(OraclesEnhancedCheck *check, int paced);
/* Draw the objects of the neighbours. */
void oracles_enhanced_check_set_neighbour_objects(OraclesEnhancedCheck *check, int enabled);
/* --text-box-check: each frame, the text box drawn by the host at the game's width and lines (the guest's host lines
 * armed) compared with the core's image, where the frame shows the game's box; nothing shown changes. */
void oracles_enhanced_check_set_text_box(OraclesEnhancedCheck *check, int enabled);
/* --text-box wide: the view draws the host's wide box (oracles_enhanced_view_set_text_box), the guest's wide box armed;
 * each frame it shows, its text against the layout's glyphs, its reveal against the game's steps. */
void oracles_enhanced_check_set_wide_text_box(OraclesEnhancedCheck *check, unsigned pixels, unsigned lines);
/* --text-size large|xlarge (ORACLES_ENHANCED_TEXT_*, oracles_enhanced_view_set_text_size): each frame the view draws the
 * box twice as large, the box enlarged judged against the box it enlarges; each frame it publishes the box for the
 * presenter (Large), that box judged against the box it shows. */
void oracles_enhanced_check_set_text_size(OraclesEnhancedCheck *check, unsigned size);
/* --surface-scale: the surfaces --surface-at writes `scale` times as large, the box with Large drawn over them as the
 * presenter shows it (oracles_text_box_enlarge); with the large menus, over the framed core the part the presenter shows
 * alone, at its own scale on a screen of that size; the near view's floating panels laid out for a screen showing the
 * view `scale` times, at half the game's scale from 2 on, B and A alone in the surface at 1, the panels' checks judging
 * them where that screen shows them. */
void oracles_enhanced_check_set_surface_scale(OraclesEnhancedCheck *check, unsigned scale);
/* --menus-large (oracles_enhanced_view_set_large_menus): over the framed core the box at its size, for the presenter, at
 * every Text size; the frames it is published at Very large counted. */
void oracles_enhanced_check_set_large_menus(OraclesEnhancedCheck *check, int large);
/* --beside-witness: once Link has stood half a second in a room, each
 * room drawn beside it with objects is entered by a ghost of the check's own
 * from the live state, and what the band shows of its objects is judged
 * against what that entry creates (enhanced.beside_orphans). */
int oracles_enhanced_check_set_beside_witness(OraclesEnhancedCheck *check, const uint8_t *rom, size_t rom_size);
void oracles_enhanced_check_event(OraclesEnhancedCheck *check, const OraclesGuestEvent *event);
void oracles_enhanced_check_frame_end(OraclesEnhancedCheck *check, uint32_t frame);
void oracles_enhanced_check_report(OraclesEnhancedCheck *check, FILE *out);
/* The figures as key=value lines (enhanced.*), for tools/check_routes.py. */
void oracles_enhanced_check_summary(OraclesEnhancedCheck *check, FILE *out);
void oracles_enhanced_check_stop(OraclesEnhancedCheck *check);

#ifdef __cplusplus
}
#endif

/* Whether the savestate of --enhanced-reload-at was loaded back on this frame. */
int oracles_enhanced_check_reloaded_at(const OraclesEnhancedCheck *c, uint32_t frame);

#endif
