/* A game session's pause menu (pause.h): what it reads of the running game, and the settings it changes there,
 * applied at once or from the frame the game resumes on. */
#include "session_internal.h"

#include "home_choices.h"
#include "home_input.h"
#include "filter_preview.h"
#include "hotkeys_session.h"
#include "sdl_filter.h"
#include "view.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

static int pause_save(void *opaque, char *message, size_t capacity) { return oracles_session_save_state(opaque, message, capacity); }
static int pause_load(void *opaque, char *message, size_t capacity) { return oracles_session_load_state_or_restart(opaque, message, capacity); }

static void pause_state_time(void *opaque, char *out, size_t capacity)
{
    const session *s = opaque;
    struct stat file;
    const struct tm *local = stat(s->state_path, &file) == 0 ? localtime(&file.st_mtime) : NULL;
    if (!local || !strftime(out, capacity, "%H:%M", local)) { if (capacity) out[0] = 0; }
}

/* The item hotkeys' keys and buttons, and the two keys that bind from a button, handed to the backend while the
 * hotkeys are on; in `cycle`, the two keys that change A's item alone; none otherwise, as when they were never on. */
void oracles_session_hotkey_keys(session *s, OraclesHotkeysMode mode)
{
    const int slots = mode != ORACLES_HOTKEYS_OFF && mode != ORACLES_HOTKEYS_CYCLE;
    const oracles_settings *prefs = s->settings;
    for (unsigned i = 0; i < ORACLES_HOTKEY_SLOTS; i++) {
        const int on = slots || (mode == ORACLES_HOTKEYS_CYCLE && (i == ORACLES_HOTKEY_CYCLE_PREVIOUS || i == ORACLES_HOTKEY_CYCLE_NEXT));
        s->sdl.hotkey_key_names[i] = on ? prefs->hotkey_key_names[i] : NULL;
        s->sdl.hotkey_pad_names[i] = on ? prefs->hotkey_pad_names[i] : NULL;
    }
    s->sdl.hotkey_bind_b = slots ? prefs->hotkey_bind_b : NULL;
    s->sdl.hotkey_bind_a = slots ? prefs->hotkey_bind_a : NULL;
}

/* Controls or Display changed the settings: the keys, the touch vibration, the colour correction, vsync, the scaling, the status bar's width,
 * the large menus, the text size and the screen margin apply at once, the swim's hold, the text speed, the rooms never visited and the item hotkeys from the frame the game resumes on (the item
 * hotkeys turned off once their policy is at rest), the rest at the next Play (the window: pause_window_chosen).  The
 * colour correction, the swim's hold and the item hotkeys apply when the pause changed them: --colour-correction,
 * --swim-hold, --text-speed and --item-hotkeys hold until then; --screen-margin holds for the run. */
/* The frame's move given again to the presenter, as it takes a frame's: the band, Link's layer, the rects held still and
 * the floating panels as the view now has them. */
static void move_again(session *s)
{
    oracles_host_video_subpixel sub;
    const int moved = oracles_session_view_subpixel(s->view, &sub) && sub.band_top + sub.band_height <= oracles_enhanced_view_height(s->view);
    oracles_sdl_backend_pause_subpixel(&s->backend, moved ? &sub : NULL);
}

static int pause_settings_changed(void *opaque)
{
    session *s = opaque;
    OraclesSessionApplied applied = { s->colour_setting, s->sdl.fill, s->view ? oracles_enhanced_view_hud(s->view) : -1, s->sdl.screen_margin,
                                      s->view && oracles_compat_text_size(s->profile) ? (int)oracles_enhanced_view_text_size(s->view) : -1,
                                      s->swim_setting, s->hotkeys_game, s->hotkeys_setting, s->text_speed_setting, s->vsync_setting,
                                      s->view ? s->menus_large : -1, s->view && !s->unvisited_option ? oracles_enhanced_view_unvisited_hidden(s->view) : -1,
                                      oracles_settings_filter_index(oracles_sdl_filter_name()), s->view ? s->settings_hud_panel : -1,
                                      s->view ? s->settings_hud_look[0] : -1, s->view ? s->settings_hud_look[1] : -1,
                                      s->view ? s->settings_hud_look[2] : -1, s->view ? s->settings_hud_look[3] : -1,
                                      s->view && !s->screen_edge_option ? oracles_enhanced_view_screen_edge(s->view) : -1 };
    const unsigned changed = oracles_session_settings_changed(s->settings, s->screen_margin_option, s->text_size_option, &applied);
    if (changed & ORACLES_SESSION_CHANGED_FILTER) {   /* the image behind the pause at once, through the renderer made again if need be */
        SDL_Window *window;
        SDL_Renderer *renderer;
        SDL_Texture *frame;
        int width, height;
        oracles_sdl_backend_pause_view(&s->backend, &window, &renderer, &frame, &width, &height);
        if (!oracles_filter_apply(renderer, applied.filter)) fprintf(stderr, "oracles: no renderer for the filter %s\n", oracles_settings_filter_names[applied.filter]);
        else if (oracles_sdl_filter_index() != applied.filter) {   /* none for it: the filter in force kept, and stored */
            s->settings->filter = oracles_sdl_filter_index();
            oracles_settings_store(s->settings);
        }
    }
    if (changed & ORACLES_SESSION_CHANGED_COLOUR) {
        s->colour_applied = s->colour_setting = applied.colour;
        oracles_core_set_colour_correction(s->core, s->colour_applied);
        fprintf(stderr, "oracles: colour correction %s\n", s->colour_applied ? "on" : "off");
    }
    if (changed & ORACLES_SESSION_CHANGED_FILL) {
        s->sdl.fill = applied.fill;
        oracles_sdl_backend_set_fill(&s->backend, s->sdl.fill);
        fprintf(stderr, "oracles: scaling %s\n", s->sdl.fill ? "fill" : "sharp");
    }
    if (changed & ORACLES_SESSION_CHANGED_HUD) {
        const int floating = oracles_enhanced_view_hud(s->view) == ORACLES_ENHANCED_HUD_FLOATING || applied.hud == ORACLES_ENHANCED_HUD_FLOATING;
        oracles_enhanced_view_set_hud(s->view, applied.hud);
        oracles_enhanced_view_set_floating_neutral(s->view, applied.hud_panel);
        s->settings_hud_panel = applied.hud_panel;
        oracles_enhanced_view_set_floating_look(s->view, (unsigned)applied.hud_layout, (unsigned)applied.hud_opacity, (unsigned)applied.hud_size,
                                                (unsigned)applied.hud_corner);
        s->settings_hud_look[0] = applied.hud_layout; s->settings_hud_look[1] = applied.hud_opacity;
        s->settings_hud_look[2] = applied.hud_size; s->settings_hud_look[3] = applied.hud_corner;
        if (oracles_enhanced_view_redraw_hud(s->view)) {   /* the pause's image of a world frame, its bar laid out again at once */
            const uint32_t *pixels = oracles_enhanced_view_surface(s->view);
            if (s->mod) pixels = oracles_mod_session_screen(s->mod, pixels, oracles_enhanced_view_width(s->view), oracles_enhanced_view_height(s->view));
            oracles_sdl_backend_pause_pixels(&s->backend, pixels);
            if (floating) {
                /* To or from floating the frame was composed again: the band has another height and the camera another
                 * fraction, Link and the box another place; the frame's whole move given again, as the presenter takes a frame's. */
                move_again(s);
                uint32_t box[4], reserve = 0;
                int bottom = 0;
                unsigned size = 0;
                const int enlarged = oracles_enhanced_view_text_box_enlarged(s->view, box, &bottom, &reserve, &size);
                oracles_sdl_backend_pause_box(&s->backend, enlarged ? box : NULL, bottom, reserve, size);
            }
        }
        fprintf(stderr, "oracles: status bar %s\n", oracles_settings_hud_names[applied.hud >= 0 && applied.hud < ORACLES_SETTINGS_HUDS ? applied.hud : 0]);
    }
    if (changed & ORACLES_SESSION_CHANGED_MENUS) {
        s->menus_large = applied.menus_large;
        oracles_enhanced_view_set_large_menus(s->view, s->menus_large);
        uint32_t crop[4];   /* the pause's image of a framed screen shown alone, or at the view's scale, at once */
        oracles_sdl_backend_pause_crop(&s->backend, s->menus_large && oracles_enhanced_view_framed_crop(s->view, crop) ? crop : NULL);
        fprintf(stderr, "oracles: menus %s\n", s->menus_large ? "large" : "at the view's scale");
    }
    if (changed & ORACLES_SESSION_CHANGED_UNVISITED) {   /* the image behind the pause stays as it was composed: the game resuming shows it */
        oracles_enhanced_view_set_unvisited_hidden(s->view, applied.unvisited_hidden);
        fprintf(stderr, "oracles: unvisited rooms %s\n", applied.unvisited_hidden == ORACLES_ENHANCED_UNVISITED_DUNGEONS ? "dungeons"
                                                         : applied.unvisited_hidden == ORACLES_ENHANCED_UNVISITED_VISITED ? "visited"
                                                         : applied.unvisited_hidden ? "hidden" : "shown");
    }
    if (changed & ORACLES_SESSION_CHANGED_SCREEN_EDGE) {   /* the same: the game resuming shows it */
        oracles_enhanced_view_set_screen_edge(s->view, applied.screen_edge);
        fprintf(stderr, "oracles: screen edge %s\n", applied.screen_edge == ORACLES_ENHANCED_SCREEN_EDGE_DIM ? "dim" : applied.screen_edge ? "outline" : "off");
    }
    if (changed & ORACLES_SESSION_CHANGED_TEXT_SIZE) {
        oracles_enhanced_view_set_text_size(s->view, (unsigned)applied.text_size);
        if (oracles_enhanced_view_redraw_text_box(s->view)) {   /* the pause's image of a world frame, its box at the new size at once */
            const uint32_t *pixels = oracles_enhanced_view_surface(s->view);
            if (s->mod) pixels = oracles_mod_session_screen(s->mod, pixels, oracles_enhanced_view_width(s->view), oracles_enhanced_view_height(s->view));
            oracles_sdl_backend_pause_pixels(&s->backend, pixels);
            if (oracles_enhanced_view_hud(s->view) == ORACLES_ENHANCED_HUD_FLOATING) move_again(s);   /* the panels drawn again with it, in their layer */
            else {
                const uint32_t (*fixed)[4] = NULL;
                const unsigned count = oracles_enhanced_view_subpixel_fixed(s->view, &fixed);
                oracles_sdl_backend_pause_fixed(&s->backend, fixed, count);
            }
        }
        uint32_t box[4], reserve = 0;   /* the pause's image of the box the presenter enlarges, at once */
        int bottom = 0;
        unsigned size = 0;
        const int enlarged = oracles_enhanced_view_text_box_enlarged(s->view, box, &bottom, &reserve, &size);
        oracles_sdl_backend_pause_box(&s->backend, enlarged ? box : NULL, bottom, reserve, size);
        fprintf(stderr, "oracles: text size %s\n", applied.text_size == 2 ? "very large" : applied.text_size ? "large" : "normal");
    }
    if (changed & ORACLES_SESSION_CHANGED_MARGIN) {
        s->sdl.screen_margin = applied.margin;
        fprintf(stderr, "oracles: screen margin %s\n", oracles_screen_margin_names[applied.margin]);
        oracles_sdl_backend_set_screen_margin(&s->backend, applied.margin);
    }
    if (changed & ORACLES_SESSION_CHANGED_VSYNC) {
        s->vsync_setting = applied.vsync;
        s->vsync = s->settings->vsync;   /* --vsync's gives way */
        int on = 0, display_paces = 0;
        oracles_session_pacing(s->vsync, s->display_hz, &on, &display_paces);
        fprintf(stderr, "oracles: vsync %s (setting %s, display %u Hz)\n", on ? "on" : "off", s->vsync, s->display_hz);
        /* On again on a display the host paces: vsync back, should the host have turned it off for frames it made late. */
        if (on != s->sdl.vsync || (on && !display_paces)) {
            s->sdl.vsync = on;
            oracles_sdl_backend_set_vsync(&s->backend, on);
        }
        if (display_paces != s->display_paces) {
            s->display_paces = display_paces;
            s->paces_changed = 1;
        }
        s->present_waits = on && !display_paces;
        s->waits_changed = 1;
    }
    if (changed & ORACLES_SESSION_CHANGED_SWIM) {
        s->swim_setting = s->swim_next = applied.swim_hold;
        s->swim_pending = 1;
    }
    if (changed & ORACLES_SESSION_CHANGED_TEXT_SPEED) {
        s->text_speed_setting = s->text_speed_next = applied.text_instant;
        s->text_speed_pending = 1;
    }
    if (changed & ORACLES_SESSION_CHANGED_HOTKEYS) {
        s->hotkeys_setting = applied.hotkeys;
        s->hotkeys_next = (OraclesHotkeysMode)applied.hotkeys;
        s->hotkeys_pending = 1;
        oracles_session_hotkey_keys(s, s->hotkeys_next);   /* off: the slots' keys do nothing from now on */
    }
    s->sdl.touch_vibration = s->settings->touch_vibration;   /* Controls' Touch vibration, from the pause too */
    if (s->settings->flashes != s->flashes_setting) {          /* and the flashes, at once, over --flashes */
        s->flashes_setting = s->settings->flashes;
        s->sdl.flashes = s->flashes_setting;
    }
    if (s->settings->sound_console != s->sound_setting) {      /* and Display › Advanced's Sound, at once, over --sound */
        s->sound_setting = s->settings->sound_console;
        oracles_core_set_clean_sound(s->core, s->sound_setting != 1);
    }
    s->sdl.turbo_toggle = s->settings->turbo_toggle;          /* and Turbo's Hold or Toggle, and its x2 or x4 */
    s->turbo_speed = s->settings->turbo_speed;
    oracles_sdl_backend_rebind(&s->backend, &s->sdl);   /* s->sdl's names are the settings' own */
    return s->sdl.screen_margin;
}

void oracles_session_turbo_unmark(session *s)
{
    if (!s->turbo_mark) return;
    s->turbo_mark = 0;
    if (!s->view) {
        oracles_sdl_backend_turbo_margin(&s->backend, 0u);   /* nor in the margin over the pause */
        if (s->turbo_unmarked) oracles_sdl_backend_pause_pixels(&s->backend, s->turbo_unmarked);
        return;
    }
    oracles_enhanced_view_set_turbo_mark(s->view, 0u);
    if (!oracles_enhanced_view_lift_turbo_mark(s->view)) return;
    const uint32_t *pixels = oracles_enhanced_view_surface(s->view);
    if (s->mod) pixels = oracles_mod_session_screen(s->mod, pixels, oracles_enhanced_view_width(s->view), oracles_enhanced_view_height(s->view));
    oracles_sdl_backend_pause_pixels(&s->backend, pixels);
    if (oracles_enhanced_view_hud(s->view) == ORACLES_ENHANCED_HUD_FLOATING) move_again(s);   /* its panel out of the panels' layer too */
}

/* The game's cheats as the pause's Cheats shows them: those the next frame begins with. */
static unsigned pause_cheats(const session *s) { return s->cheats_pending ? s->cheats_next : s->cheats; }

/* Cheats changed them, from the running game's (--cheats' perhaps): from the frame the game resumes on, the first
 * after the pause. */
static void pause_cheats_changed(void *opaque, unsigned cheats)
{
    session *s = opaque;
    if (!s->pause_cheats) return;
    s->cheats_next = cheats;
    s->cheats_pending = cheats != s->cheats;
}

/* Window chosen from the pause (window_scale=): applied at once, whatever the settings held before, since F11 and
 * --fullscreen change the window without them. */
static void pause_window_chosen(void *opaque, int window)
{
    session *s = opaque;
    if (s->window_setting < 0) return;
    s->window_setting = s->window_line = window;
    oracles_session_apply_window(s, window);
}

void oracles_session_started(void *opaque)
{
    session *s = opaque;
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *frame;
    int width, height;
    oracles_sdl_backend_pause_view(&s->backend, &window, &renderer, &frame, &width, &height);
    oracles_pause_prepare(s->pause, renderer);
}

/* The game's image under the pause: its last frame as it was shown. */
static int pause_game_image(void *opaque, SDL_Renderer *renderer, const SDL_FRect *image)
{
    session *s = opaque;
    (void)renderer;
    return oracles_sdl_backend_pause_image(&s->backend, image);
}

static int pause_game_inset(void *opaque, SDL_Renderer *renderer, const SDL_FRect *image, int filtered)
{
    session *s = opaque;
    (void)renderer;
    return oracles_sdl_backend_pause_image_as(&s->backend, image, filtered);
}

static void pause_game_size(void *opaque, int *width, int *height)
{
    session *s = opaque;
    oracles_sdl_backend_pause_size(&s->backend, width, height);
}

/* The running game's language keeps the game's text box and the classic text: 1 Chinese, 2 Korean, 0 neither. */
static int text_cjk(const session *s)
{
    OraclesLanguage language;
    if (!s->options || !s->options->language || oracles_language_parse(s->options->language, &language) != 0 || oracles_language_wide_box(language))
        return 0;
    return oracles_language_chinese(language) ? 1 : 2;
}

/* The window as window_scale= counts it, F11's toggle included; -2 for none; its size in *w x *h. */
static int window_now(const session *s, SDL_Window *window, int *w, int *h)
{
    *w = *h = 0;
    if (!window || s->window_setting < 0) return s->window_setting;
    const OraclesEnhancedSize surface = oracles_session_window_surface(s);
    SDL_GetWindowSizeInPixels(window, w, h);
    const unsigned scale = s->window_setting > 0 ? oracles_home_fitting_scale(window, (unsigned)s->window_setting, surface) : 0u;
    return oracles_session_window_now(s->window_setting, scale, (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0, *w, *h,
                                      (int)surface.width, (int)surface.height);
}

/* Display's windows that would take Display from the pause, as oracles_session_apply_window opens them. */
static unsigned windows_refused(const session *s, SDL_Window *window)
{
    if (s->window_setting < 0 || !window) return 0;
    const OraclesEnhancedSize surface = oracles_session_window_surface(s);
    unsigned scales[3];
    for (unsigned v = 0; v < 3; v++) scales[v] = oracles_home_fitting_scale(window, v + 2u, surface);
    return oracles_session_windows_refused(scales, (int)surface.width, (int)surface.height, s->settings->aspect);
}

int oracles_session_present_waits_now(void *opaque)
{
    session *s = opaque;
    if (!s->waits_changed) return -1;
    s->waits_changed = 0;
    return s->present_waits;
}

/* After the pause: whether the display paces the frames from now on, vsync turned on or off there on a display of about
 * 60 Hz; -1 when it stays. */
int oracles_session_display_paces_now(void *opaque)
{
    session *s = opaque;
    if (!s->paces_changed) return -1;
    s->paces_changed = 0;
    fprintf(stderr, "oracles: %s\n", s->display_paces ? "the display paces the frames from here" : "the host paces the frames at 59.7275 Hz from here");
    return s->display_paces;
}

oracles_host_pause_result oracles_session_pause(void *opaque)
{
    session *s = opaque;
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *frame;
    int width, height;
    oracles_sdl_backend_pause_view(&s->backend, &window, &renderer, &frame, &width, &height);
    oracles_sdl_backend_hold(&s->backend, 1);
    oracles_turbo_log_stopped(&s->turbo, stderr);   /* the hold stopped it: said as the key's stop is */
    oracles_session_turbo_unmark(s);
    /* The world alone behind the menu: the floating panels taken off the pause's picture, and left out of it while the
     * pause lasts, whatever it composes again (Display's settings, a load). */
    const int panels_lifted = s->view && oracles_enhanced_view_hide_floating(s->view, 1);
    if (panels_lifted) {
        const uint32_t *pixels = oracles_enhanced_view_surface(s->view);
        if (s->mod) pixels = oracles_mod_session_screen(s->mod, pixels, oracles_enhanced_view_width(s->view), oracles_enhanced_view_height(s->view));
        oracles_sdl_backend_pause_pixels(&s->backend, pixels);
        move_again(s);
    }
    const oracles_sdl_menu_source source = oracles_sdl_backend_menu_source(&s->backend);
    const int device = oracles_home_menu_device((int)source);
    /* F11 and --fullscreen change the window without the settings: the pause's Window shows the window the game has. */
    int window_w, window_h;
    const int window_shown = window_now(s, window, &window_w, &window_h);
#ifdef ORACLES_RETROACHIEVEMENTS
    const OraclesAchievementsList *achievements = oracles_session_achievements_list(s);   /* NULL before the game's set is loaded */
#endif
    const OraclesPauseSession services = { s, pause_save, pause_load, pause_state_time, pause_settings_changed, pause_cheats_changed,
                                           pause_window_chosen, (int)oracles_core_kind(s->core), s->ghosts, device, pause_cheats(s),
                                           s->pause_cheats, pause_game_image, pause_game_inset, s->swim_setting >= 0, s->hotkeys_game >= 0, window_shown, window_w,
                                           window_h, windows_refused(s, window), s->text_speed_setting >= 0, pause_game_size,
                                           oracles_home_menu_by_key((int)source), s->achievements ? oracles_session_achievements_idle : NULL
#ifdef ORACLES_RETROACHIEVEMENTS
                                           , achievements != NULL, oracles_session_achievements_suspended(s), achievements
#else
                                           , 0, 0, NULL
#endif
                                           , text_cjk(s)
                                         };
    OraclesPauseResult result = oracles_pause_run(s->pause, window, renderer, frame, width, height, &services);
    if (result == ORACLES_PAUSE_RESUME && s->state_restart) result = ORACLES_PAUSE_QUIT;   /* the game starts again for its savestate */
    if (s->view) oracles_enhanced_view_hide_floating(s->view, 0);   /* the next composition draws them again */
    /* A pause that ends the session: its last picture kept with them, as the game showed it. */
    if (panels_lifted && result != ORACLES_PAUSE_RESUME) oracles_enhanced_view_redraw_hud(s->view);
    if (result == ORACLES_PAUSE_RESUME) oracles_sdl_backend_hold(&s->backend, 0);   /* a pause that ends the session is past the last present */
    if (result == ORACLES_PAUSE_WINDOW_CLOSED) oracles_sdl_backend_set_window_closed(&s->backend);
    return result == ORACLES_PAUSE_RESUME ? ORACLES_HOST_PAUSE_RESUME : ORACLES_HOST_PAUSE_QUIT;
}
