/* The state session.c and session_state.c share: not a public interface, the
 * launcher sees session.h. */
#ifndef ORACLES_SESSION_INTERNAL_H
#define ORACLES_SESSION_INTERNAL_H

#include "session.h"

#include "pause.h"

#include "core.h"
#include "diagnostics.h"
#include "frame_check.h"
#include "room_transition.h"
#include "hotkeys_session.h"
#include "view.h"
#include "guest.h"
#include "rom.h"
#include "route.h"
#include "state.h"
#include "mod_session.h"
#include "language_session.h"
#include "soundtrack.h"
#include "turbo.h"

#include <stdio.h>

#define PATH_MAX_LENGTH 4096

typedef struct save_file {
    char path[PATH_MAX_LENGTH];
    char sha1[41];   /* of the SRAM loaded before the run, or "none" */
} save_file;

typedef struct session {
    OraclesCore *core;
    uint8_t *rom;            /* until the view and the policies have read what they keep */
    size_t rom_size;
    OraclesRomInfo info;
    const OraclesCompatProfile *profile;   /* NULL for an image the loader accepted by its header alone */
    save_file save;
    char route_sram_path[PATH_MAX_LENGTH], record_sram_path[PATH_MAX_LENGTH];
    int enhanced, continuous_transitions, continuous_swim, continuous_diagonal, continuous_steps, continuous_line, zoom_out;   /* zoom_out: the view draws back (medium or far) */
    int swim_hold;                            /* the swim's hold: the option's, as a replayed route or the profile may change it */
    int compact_text;                         /* the compact text: the option's, as a replayed route or the profile may change it */
    int text_box_wide;                        /* the host's wide text box: the same */
    int text_instant;                         /* the instant text: the option's, as a replayed route or the pause may change it */
    int advance_shop;                         /* the Advance Shop: the option's, or a replayed route's */
    unsigned cheats;                          /* the cheats on (OraclesGuestCheat): the option's, as a replayed route or the profile may change them */
    /* The pause's Cheats: 1 when the pause has them (a pause, and a profile with cheats), the home screen keeping each
     * game's own, a fan game's too; the cheats the next frame begins with, once the pause changed them; the cheats a
     * replayed route's `cheat` lines change; and every cheat that was on, for the session's report. */
    int pause_cheats;
    unsigned cheats_next, cheats_route, cheats_used;
    int cheats_pending;
    /* The other settings the pause changes while the game runs (pause_settings_changed), each as the settings had it
     * when the game last took it, -1 when the pause cannot change the game's (OraclesSessionApplied): the swim's hold,
     * which the next frame begins with; the item hotkeys' mode of the settings' game the game plays (hotkeys_game, -1
     * for none), asked for at the next frame and taken once their policy is at rest; and the window, changed at once,
     * whose `set` line the next frame writes in a route recorded (window_line, -1 for none). */
    int swim_setting, swim_next, swim_pending;
    int hotkeys_game, hotkeys_setting, hotkeys_pending;
    OraclesHotkeysMode hotkeys_next;
    int window_setting, window_line;
    int swim_route;                           /* a replayed route's `set swim-hold` lines: the hold's tests armed from the start */
    int flashes_setting;                      /* settings.txt's flashes= as the session last took it: a change from the pause wins over --flashes */
    int sound_setting;                        /* settings.txt's sound= as the session last took it: a change from the pause wins over --sound */
    int text_speed_setting, text_speed_next, text_speed_pending;   /* the pause's Text speed, as the swim's hold's (-1: none) */
    int text_speed_route;                     /* a replayed route's `set text-speed` lines: the instant text's points armed from the start */
    int view_level;                              /* the Enhanced view's level (OraclesEnhancedLevel), its size the options' (oracles_session_view_size) */   /* the options, as a replayed route or the profile may change them */
    int ghosts;                                  /* the neighbour ghosts chosen, --ghosts' else the settings': 0 auto, 1, 2 */
    OraclesHotkeysMode hotkeys_mode;
    oracles_sdl_options sdl;
    unsigned display_hz;
    int display_paces;       /* under vsync, the display paces the frames (oracles_settings_display_paces); else the host does */
    oracles_host_backend backend;
    int backend_ready;
    int windowed;   /* the SDL backend's, not the null one (--no-window) */
    /* The turbo (oracles_host_run_config's turbo_frames): whether it runs, and without the Enhanced view the frame source
     * it draws its mark over, and the frame with the mark. */
    OraclesTurboLog turbo;   /* whether it runs, as the log said it */
    int turbo_mark;          /* its mark shows (not under the menu's reminder) */
    unsigned turbo_speed;    /* settings.txt's turbo_speed=: 2 or 4, the frames it runs a presentation */
    const uint32_t *(*turbo_source)(void *opaque);
    void *turbo_source_opaque;
    const uint32_t *turbo_unmarked;   /* the last frame without the view, as its source gave it */
    uint32_t turbo_frame[ORACLES_SCREEN_PIXELS];
    int ran;                 /* the host ran: the end-of-session reports have something to say */
    uint32_t display_unpaced_frame;   /* under vsync, the frame from which the host paced; 0: the display paced */
    uint32_t present_unwaited_frame;  /* the host pacing, the first frame from which vsync was off, its waits slowing the game; 0: none */
    uint32_t present_rewaited_frame;  /* and the first from which it was on again, the game no faster without it; 0: none */
    int present_waits_end;            /* and whether vsync was on again at the end */
    OraclesRoomTransition *transition;
    oracles_settings *settings;
    OraclesRoute play;
    int playing;
    OraclesRouteWriter record;
    int recording, route_written;
    const char *record_path;
    OraclesStateInfo state_info;
    char state_path[PATH_MAX_LENGTH];
    OraclesGuest *guest;
    OraclesGuest *bar_reader;   /* without a guest, the reminder over the game reads the status bar through it */
    unsigned bar_frames;        /* the frames presented in a row with the status bar in play, which the reminder waits for */
    OraclesDiagnostics *diag;
    OraclesFrameCheck *check;
    OraclesEnhancedView *view;
    OraclesHotkeysSession *hotkeys;
    OraclesModSession *mod;  /* --mods */
    OraclesLanguageSession *language;   /* --language */
    char state_mods[1100];   /* the savestate's identity of options and mods */
    FILE *fingerprints;      /* while recording with a guest: the session's live state frame by frame, to compare with the replay of its route */
    uint8_t host_state[1024];
    OraclesPause *pause;     /* a game the home screen started */
    int colour_applied;      /* the colour correction the core has: the option's, or the settings' */
    int colour_setting;      /* the settings' as the session last saw it: a change in the pause's Display applies */
    const char *vsync;       /* the vsync asked for: the option's, or the settings' */
    int vsync_setting;       /* the settings' vsync= as the session last saw it (0 auto, 1 on, 2 off): a change in the pause's Display applies */
    int paces_changed;       /* the pause changed who paces the frames: the host learns it at the resume (display_paces_now) */
    int present_waits;       /* the renderer presents under vsync while the host paces (present_waits_now) */
    int waits_changed;       /* the pause changed vsync: the host learns present_waits at the resume */
    int menus_large;         /* the Enhanced view's menus shown alone at their own scale (menus=large), as the pause may change it */
    int settings_hud_panel;  /* Floating's panels as the view took them (hud_panel=), as the pause may change them */
    int settings_hud_look[4];   /* and their look, hud_layout=, hud_opacity=, hud_size=, hud_corner=, the same */
    int screen_margin_option;   /* --screen-margin's, an OraclesScreenMargin plus one, which holds for the run; 0: the settings' */
    int text_size_option;       /* --text-size's, the size plus one, which holds for the run; 0: the settings' */
    int unvisited_option;       /* --unvisited-rooms', 1 shown, 2 hidden, 3 dungeons, 4 visited, which holds for the run; 0: the settings' */
    int screen_edge_option;     /* --screen-edge's, 1 off, 2 dim, 3 outline, which holds for the run; 0: the settings' */
    OraclesEnhancedFarChoice far_choice;   /* what decided the far view's size at the start, for a savestate's refusal */
    int subpixel_followed;      /* in a window: the view's sub-pixel camera follows the settings at the scale the screen shows it */
    uint32_t frames_presented;  /* the run's, once it ended: a run that presented none keeps no last picture */
    int subpixel_said;          /* the camera's line written, once the first frame knew that scale */
    const OraclesSessionOptions *options;   /* the session's, for the settings a savestate's load asks for */
    int load_at_start;          /* the savestate is loaded before the first frame (options' load_state) */
    int state_restart;          /* the pause's Load state asked for the game again with the savestate's Display */
    char state_notice[192];     /* what that changed */
    OraclesStateDisplay state_previous;   /* the choices of Display it changed, as they were */
    OraclesSoundtrack *soundtrack;   /* the player's songs in place of the game's (session_soundtrack.c), or NULL; */
    int soundtrack_on;               /* heard, or the game's own */
    int soundtrack_setting;          /* settings.txt's soundtrack= as the session last took it: a change from the pause wins over --soundtrack */
    struct OraclesSessionAchievements *achievements;   /* RetroAchievements watching the game (session_achievements.c), or NULL */
    char achievements_hash[33];                 /* the game's identity for them, taken before a mod or a language changed the image */
} session;

/* Writes a file through a temporary name (1 when done); reads a whole file into a buffer the caller frees (1, or 0
 * when it does not exist or cannot be read). */
int oracles_session_write_file(const char *path, const uint8_t *data, size_t size);
int oracles_session_read_file(const char *path, uint8_t **data, size_t *size);
void oracles_session_stop_recording(session *s, const char *why);
/* session_route.c: --play's route read and its options taken on, --record's opened; 1, or 0 with the reason in `error`. */
int oracles_session_replay_route(session *s, const OraclesSessionOptions *o, char *error, size_t capacity);
int oracles_session_record_route(session *s, const OraclesSessionOptions *o, char *error, size_t capacity);
/* The replay of a route is over, at its end, by a change from the pause or a state load: the player has the controls, the
 * route's exchanges stop, and a scene's walk is the game's again. */
void oracles_session_replay_over(session *s);
/* session_live.c: the settings a running game takes from `frame` on, before it runs: the guest attached at the first
 * that needs it (1 when there is one); the cheats, the swim's hold, the instant text, the item hotkeys' mode asked and the one the policy
 * settled on; the surface a window is a whole multiple of, and the window Display chose (window_scale=: 2 to 4, 0
 * fullscreen) opened as Play opens it. */
int oracles_session_ensure_guest(session *s, uint32_t frame);
/* The settings' item hotkey slots and mode of the game the session plays (settings.txt's hotkey_<game>_<n>): Oracles
 * Combined's in either half. */
unsigned oracles_session_hotkey_slots(const session *s);
/* The pause opens over a frame of the turbo: its mark taken off the picture behind the menu. */
void oracles_session_turbo_unmark(session *s);
/* After a frame and after a savestate's load: an image of two games whose game went to its other half has its guest
 * follow it (oracles_guest_follow_half), the view and the transitions with it. */
void oracles_session_follow_half(session *s, uint32_t frame);
void oracles_session_change_cheats(session *s, uint32_t frame, unsigned cheats);
void oracles_session_change_swim_hold(session *s, uint32_t frame, int on);
void oracles_session_change_text_speed(session *s, uint32_t frame, int instant);
void oracles_session_hotkeys_settled(session *s, uint32_t frame, int settled);
void oracles_session_change_hotkeys(session *s, uint32_t frame, OraclesHotkeysMode mode);
OraclesEnhancedSize oracles_session_window_surface(const session *s);
void oracles_session_apply_window(session *s, int window);
/* Before each frame: the sub-pixel camera Display's Camera gives the view at the whole scale the screen shows it at now
 * (oracles_settings_subpixel_camera), switched without a jolt where that changed (the pause's Camera, Scaling, Window or
 * screen margin). */
void oracles_session_follow_subpixel(session *s);
/* The host's frame_subpixel (`opaque` the view): the sub-pixel camera's move of the frame the view composed last; 0: none. */
int oracles_session_view_subpixel(void *opaque, oracles_host_video_subpixel *out);
/* session_pause.c: the item hotkeys' keys taken from the game or given back to it; the pause's renderer prepared once the
 * window is open; the pause menu run over the game, and the pacing its vsync leaves. */
void oracles_session_hotkey_keys(session *s, int on);
void oracles_session_started(void *opaque);
oracles_host_pause_result oracles_session_pause(void *opaque);
int oracles_session_display_paces_now(void *opaque);
/* After the pause: whether the presentation waits for the display's refresh from now on, the host pacing (vsync on
 * there, on a display faster than 61 Hz); -1 when the pause left vsync alone. */
int oracles_session_present_waits_now(void *opaque);
/* session_report.c: the frames a run presented late; its report on the standard error; the session ended, its save
 * written, its screenshot taken and its resources freed. */
uint32_t oracles_session_late_frames(const oracles_host_run_report *report);
void oracles_session_report_frames(const session *s, const oracles_host_run_report *report);
void oracles_session_finish(session *s, const OraclesSessionOptions *o);
/* session_soundtrack.c: the player's soundtrack opened for the game and armed, once the guest's other hooks are, a session
 * without one, or that cannot arm it, playing the game's music; its mix given to the host; switched with the game's
 * music (F4), the choice stored, or as Display's Music now has it, from the pause; faded in again after the host cut the sound; closed. */
void oracles_session_soundtrack_start(session *s, const OraclesSessionOptions *o, unsigned rate_hz);
void oracles_session_soundtrack_configure(session *s, oracles_host_run_config *config);
void oracles_session_soundtrack_toggle(session *s);
void oracles_session_soundtrack_follow_setting(session *s);
void oracles_session_soundtrack_cleared(session *s);
void oracles_session_soundtrack_stop(session *s);
/* session_achievements.c: the game's identity taken from the image as read, where the session may have achievements;
 * the client started once the core exists, logged in with the account kept and asking for the game; the frame's
 * evaluation, after the frame; the pause's idle; a state loaded; a cheat turned on, which suspends them for the
 * session; the reason they are suspended (NULL while they run) and the account's unlocks not yet acknowledged, for
 * the interface; the end. */
typedef struct OraclesSessionAchievements OraclesSessionAchievements;
void oracles_session_achievements_hash(session *s, const OraclesSessionOptions *o);
void oracles_session_achievements_start(session *s, const OraclesSessionOptions *o);
void oracles_session_achievements_frame(session *s);
void oracles_session_achievements_idle(void *opaque);
void oracles_session_achievements_reset(session *s);
void oracles_session_achievements_cheats(session *s);
const char *oracles_session_achievements_suspension(const session *s);
unsigned oracles_session_achievements_pending(const session *s);
void oracles_session_achievements_stop(session *s);
#ifdef ORACLES_RETROACHIEVEMENTS
/* The game's achievements for the pause's list, made now (NULL before its set is loaded); why they stopped for the
 * session (OraclesAchievementsSuspension). */
const OraclesAchievementsList *oracles_session_achievements_list(session *s);
int oracles_session_achievements_suspended(const session *s);
#endif
/* F5 and F7: 1 when done; otherwise 0, and *message says why, shortly (the pause menu shows it). */
int oracles_session_save_state(session *s, char *message, size_t capacity);
int oracles_session_load_state(session *s, char *message, size_t capacity);
/* The pause's Load state: F7's, but a savestate taken with other Display settings that a game started again with them
 * loads changes the settings to them (stored) and asks for that (s->state_restart): 1 then too. */
int oracles_session_load_state_or_restart(session *s, char *message, size_t capacity);
/* Whether the compact text plays in the language of code `language` (NULL: English (US)): not in Japanese, whose words
 * the layout cannot cut, nor in Chinese and Korean, whose characters are drawn a cell at a time
 * (oracles_language_compact_text): they keep the classic text. */
int oracles_session_compact_language(const char *language);
/* Whether the host's wide box lays out the language's texts: not Chinese's nor Korean's (oracles_language_wide_box). */
int oracles_session_wide_box_language(const char *language);

#endif
