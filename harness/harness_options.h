/* The harness's command line: what a run is asked, and its usage. */
#ifndef ORACLES_HARNESS_OPTIONS_H
#define ORACLES_HARNESS_OPTIONS_H

#include "compositor.h"
#include "hotkeys_live.h"

#include <stdint.h>

#define HARNESS_MAX_DUMPS 64u
#define HARNESS_MAX_FRAMES 512u   /* --frame-at */
#define HARNESS_MAX_POKES 64u

/* A byte of WRAM written at the end of a frame (--poke-at): a test's way into a scene no route reaches. */
typedef struct harness_poke { uint32_t frame; uint8_t bank; uint16_t addr; uint8_t value; } harness_poke;

/* What the command line asks of a run. */
typedef struct harness_options {
    const char *rom_path, *patch_path, *joined_path, *route_path, *out_path, *compare_a, *compare_b, *samples_dir;
    const char *ghost_dir, *enhanced_dir, *summary_path, *objects_dir, *render_expect, *hotkeys_dir;
    const char *ghost_chain;   /* --ghost-chain FRAME:DIRECTIONS: the live state at that frame run by a ghost room after room */
    const char *positions_path;               /* --positions: group, room and Link's position after every frame */
    const char *frame_times_path;             /* --frame-times: each frame's phases, timed */
    const char *sram_out_path;                /* --sram-out: the cartridge RAM at the end of the replay */
    const char *keys_read_path;               /* --keys-read: the keys the game read in every frame */
    const char *mods_dirs[8], *mod_trace_path;   /* the mods replayed with the route (--mods, repeated), and their state frame by frame */
    unsigned mods_count;
    const char *language, *eu_rom_path, *language_pack;   /* --language, its European ROM (a file or a directory) and its pack */
    uint32_t dump_at[HARNESS_MAX_DUMPS];
    const char *dump_path[HARNESS_MAX_DUMPS];
    unsigned dumps;
    uint32_t frame_at[HARNESS_MAX_FRAMES];      /* --frame-at: the core's frame at the end of that frame, a PPM */
    const char *frame_path[HARNESS_MAX_FRAMES];
    unsigned frames_shot;
    harness_poke pokes[HARNESS_MAX_POKES];
    unsigned poke_count;
    uint32_t turbo_at[8][3];                  /* --turbo-at: the turbo's spans, first frame, frames and speed (2 or 4 frames a presentation there) */
    unsigned turbo_spans;
    int turbo_mark;                           /* --turbo-mark: with --enhanced-check, the turbo's mark drawn in its spans, to look at */
    uint32_t surface_at[16];                  /* --surface-at, with the Enhanced check */
    const char *surface_path[16];
    unsigned surfaces;
    unsigned objects_lead, enhanced_budget, enhanced_camera, ghost_lead;
    int enhanced_link_phase, enhanced_subpixel;
    int beside_witness;   /* --beside-witness: the rooms drawn beside the room in play against the game's own entry into them */
    uint32_t enhanced_subpixel_switch[8];   /* --enhanced-subpixel-switch: the frames the sub-pixel camera switches at, as from the pause */
    unsigned enhanced_subpixel_switches;
    int enhanced_reload_in_place;
    uint32_t enhanced_reload_after;   /* --enhanced-reload-after: the frames from the save to the load, 0 for 120 */
    const char *enhanced_surfaces_out, *enhanced_surfaces_against;
    uint32_t enhanced_surfaces_from;
    const char *enhanced_band_out, *enhanced_band_against;   /* --enhanced-band-out, --enhanced-band-against: the world band floating against the replay's under the HUD band */
    uint32_t enhanced_band_from;
    uint32_t hud_switch[8];                  /* --hud-switch: the frames the status bar goes floating, or back, as from the pause */
    unsigned hud_switches;
    uint32_t unvisited_switch[8];            /* --unvisited-switch: the frames Unvisited rooms changes at, as from the pause */
    int unvisited_switch_mode[8];            /* and the mode it takes there, ORACLES_ENHANCED_UNVISITED_* */
    unsigned unvisited_switches;
    int floating_neutral;                    /* --hud-panel neutral: the floating panels light grey, not in the bar's colour */
    unsigned floating_layout, floating_opacity, floating_size, floating_corner;   /* --hud-layout, --hud-opacity, --hud-size, --hud-corner: 0 the defaults */
    int32_t floating_avoid[4][4];            /* --floating-avoid: the touch controls' rectangles on the surface, the panels kept clear of them */
    unsigned floating_avoid_count;
    uint32_t enhanced_reload_at, hotbar_forget_at, frames, corrupt_at, sample_rate_hz, colour_toggle_at;
    uint32_t framed_toggle[8];               /* --framed-toggle-at: the frames F3 switches between the wide world and the framed core */
    unsigned framed_toggles;
    unsigned enhanced_ghosts;                 /* --enhanced-ghosts: ghosts working at once, threaded (1 by default) */
    int object_animation;                  /* --object-animation-check: the objects' animation from the game's data against the live game */
    int enhanced_frozen;                   /* --neighbour-animation off: a neighbour's objects frozen and the rooms never visited cut straight, as the Low quality has them */
    int objects_capture, enhanced_objects, enhanced_threaded, enhanced_paced, enhanced_zoom_out, continuous_transitions, continuous_swim, continuous_diagonal, continuous_steps, continuous_line;
    int swim_hold;                         /* --swim-hold: the swim's strokes from a held button */
    int text_instant;                      /* --text-speed instant: each line of the text box whole */
    int advance_shop;                      /* --advance-shop: the shop of the Game Boy Advance opened from power on */
    unsigned cheats;                       /* --cheats: a mask of OraclesGuestCheat */
    int compact_text;                      /* --text compact: the text box's lines in the font's own widths */
    int text_box_check;                    /* --text-box-check: the text box drawn by the host, against the core's image */
    int reminder_check;                    /* --reminder-check: the frames the launcher's reminder over a game counts as in play */
    int flashes;                           /* --flashes: 1 original, 2 soft, the luminance shown counted (flash_check.h); 0 none */
    int text_box_wide;                     /* --text-box wide: the host's wide box, 192 pixels of text, classic or compact */
    int text_size;                         /* --text-size: 0 normal, 1 large (three halves, the presenter's), 2 xlarge (twice, in the band) */
    int menus_large;                       /* --menus-large: the framed core shown alone, its box the presenter's at every Text size */
    unsigned surface_scale;                /* --surface-scale K: the view shown K times: the surfaces written K times as large, the box with Large as the presenter shows it, the near view's floating panels laid out for it */
    int enhanced_level, enhanced_aspect;      /* --view (near unless --zoom-out) and --aspect: an OraclesEnhancedLevel and OraclesEnhancedAspect */
    int aspect_given;                         /* --aspect named the shape */
    unsigned screen_w, screen_h;              /* --screen: the screen the view's shape comes from, which far fits to; 0: none */
    int enhanced_hud;                         /* --hud full|wide: the status bar drawn full width, or laid out (OraclesEnhancedHud); original (0) by default, which every row hashed before it keeps */
    int unvisited_hidden;                     /* --unvisited-rooms hidden|dungeons|visited: in a dungeon the room in play alone, and with hidden the rooms never visited kept dark elsewhere; with visited those kept dark everywhere, as the launcher's unvisited_rooms= (ORACLES_ENHANCED_UNVISITED_*); shown without it */
    int screen_edge;                          /* --screen-edge off|dim|outline: the screen in play marked, as the launcher's screen_edge= (ORACLES_ENHANCED_SCREEN_EDGE_*); off without it */
    int hooks, colour_correction, ghost_threaded, ghost_trace, ghost_trace_load, compare_session;
    int core_kind;                            /* --core: an OraclesCoreKind; without it, the route's (SameBoy, or mGBA for a route that says so) */
    int core_given;
    int console_sound;                        /* --sound console: SameBoy's sound with the console's pops; clean without it (the state the same) */
    OraclesHotkeysLiveOptions hotkeys_live;   /* the live policy of the item hotkeys with scripted keys */
} harness_options;

/* The command line into `o`; 0, or -1 when it is not understood. */
int harness_parse_options(int argc, char **argv, harness_options *o);
/* Prints the usage; returns the exit status that goes with it. */
int harness_usage(void);
/* The Enhanced view's surface the options ask: the level's in the shape, or the far view fitted to --screen's
 * (compositor.h, oracles_enhanced_far_fitting), as the launcher sizes it. */
OraclesEnhancedSize harness_view_size(const harness_options *o);

#endif
