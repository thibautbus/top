#include "home_choices.h"

#include "backends.h"
#include "guest.h"
#include "guest_tables.h"
#include "safe_area.h"
#include "touch_controls.h"
#include "ui_controls_nav.h"
#include "ui_page_nav.h"

#include <SDL3/SDL.h>

#include <stdio.h>
#include <string.h>

const OraclesRomRevision oracles_home_fan_revisions[ORACLES_HOME_FAN_GAMES] = {
    [ORACLES_HOME_FAN_KINOMI] = ORACLES_ROM_REVISION_KINOMI_1_1_2, [ORACLES_HOME_FAN_MOONRISE] = ORACLES_ROM_REVISION_MOONRISE_1_0_6,
    [ORACLES_HOME_FAN_COMBINED] = ORACLES_ROM_REVISION_COMBINED_1_6_EN, [ORACLES_HOME_FAN_TEMPLE] = ORACLES_ROM_REVISION_TEMPLE_1_073 };

unsigned oracles_home_refusals(OraclesGame family, OraclesRomRevision revision)
{
    const OraclesRomInfo info = { .game = family, .revision = revision, .known = 1 };
    const OraclesCompatProfile *profile = oracles_compat_find(&info);
    return (oracles_compat_host_text_box(profile) ? 0u : ORACLES_HOME_REFUSES_TEXT_BOX) | (oracles_compat_text_size(profile) ? 0u : ORACLES_HOME_REFUSES_TEXT_SIZE)
           | (oracles_compat_swim_hold(profile) ? 0u : ORACLES_HOME_REFUSES_SWIM_HOLD)
           | (oracles_compat_item_hotkeys(profile) ? 0u : ORACLES_HOME_REFUSES_HOTKEYS) | (oracles_compat_cheats(profile) ? 0u : ORACLES_HOME_REFUSES_CHEATS)
           | (oracles_compat_text_instant(profile) ? 0u : ORACLES_HOME_REFUSES_TEXT_SPEED)
           | (oracles_compat_advance_shop(profile) ? 0u : ORACLES_HOME_REFUSES_ADVANCE_SHOP);
}

unsigned oracles_home_cheats(const oracles_settings *settings, int game)
{
    const OraclesHomeFanGame *fan = oracles_home_fan_game(game);
    if (fan) return settings->fan_cheats[fan - oracles_home_fan_games];
    return settings->cheats[game == ORACLES_HOME_GAME_SEASONS ? ORACLES_SETTINGS_SEASONS : ORACLES_SETTINGS_AGES];
}

void oracles_home_store_advance_shop(const OraclesHomeNav *nav, oracles_settings *prefs)
{
    for (int g = 0; g < ORACLES_HOME_GAMES; g++) {
        const OraclesHomeGame *game = &nav->games[g];
        const OraclesHomeFanGame *fan = oracles_home_fan_game(g);
        if (game->refuses & ORACLES_HOME_REFUSES_ADVANCE_SHOP) continue;
        if (!fan) prefs->advance_shop[g == ORACLES_HOME_GAME_SEASONS ? ORACLES_SETTINGS_SEASONS : ORACLES_SETTINGS_AGES] = game->advance_shop;
        else if (fan->joined) prefs->advance_shop[ORACLES_SETTINGS_SHOP_COMBINED] = game->advance_shop;
    }
}

void oracles_home_store_cheats(const OraclesHomeNav *nav, oracles_settings *prefs)
{
    for (int g = 0; g < ORACLES_HOME_GAMES; g++) {
        if (!(nav->cheats_changed & 1u << g)) continue;
        const OraclesHomeFanGame *fan = oracles_home_fan_game(g);
        if (fan) prefs->fan_cheats[fan - oracles_home_fan_games] = nav->games[g].cheats;
        else prefs->cheats[g == ORACLES_HOME_GAME_SEASONS ? ORACLES_SETTINGS_SEASONS : ORACLES_SETTINGS_AGES] = nav->games[g].cheats;
    }
}

/* Room left on the display for the window's frame and title bar, which its usable area does not count. */
#define WINDOW_FRAME 64

/* Display's choices from the settings, and the size of the display the sizes are shown for: the window's, as Play
 * reduces the window on it. */
void oracles_home_inspect_display(const oracles_settings *settings, OraclesHomeDisplay *display, struct SDL_Window *window)
{
    display->profile = settings->profile;
    display->transitions = settings->transitions;
    display->hud = settings->hud;
    display->hud_panel = settings->hud_panel;
    display->hud_layout = settings->hud_layout;
    display->hud_opacity = settings->hud_opacity;
    display->hud_size = settings->hud_size;
    display->hud_corner = settings->hud_corner;
    display->text = settings->compact_text;
    display->text_box = settings->text_box_wide;
    display->text_size = settings->text_size;
    display->text_speed = settings->text_instant;
    display->text_fixed = display->text_box_fixed = display->text_size_fixed = 0;
    display->view = settings->view;
    display->aspect = settings->aspect;
    display->far_fixed = settings->far_fixed;
    display->menus = settings->menus_large;
    display->unvisited = settings->unvisited_hidden;
    display->screen_edge = settings->screen_edge;
    display->filter = settings->filter >= 0 && settings->filter < ORACLES_DISPLAY_FILTERS ? settings->filter : 0;
    display->filter_shown = -1;
    display->flashes = settings->flashes != 0;
    display->sound = settings->sound_console == 1;
    display->music = settings->soundtrack;
    display->music_none = 0;
    display->unvisited_fixed = display->screen_edge_fixed = 0;
    display->core = oracles_settings_core(settings);
    display->window = settings->window_scale ? settings->window_scale - 2 : 3;
    display->window_w = display->window_h = display->window_chosen = 0;
    display->windows_refused = 0;
    display->colour = settings->colour_correction;
    display->vsync = !strcmp(settings->vsync, "on") ? 1 : !strcmp(settings->vsync, "off") ? 2 : 0;
    display->workers = settings->ghosts;
    display->scaling = settings->scaling_fill;
    display->camera = settings->subpixel_camera;
    display->camera_from = (int)oracles_settings_subpixel_default_from();
    display->margin = settings->screen_margin;
    display->margin_fixed = 0;
    display->cores = SDL_GetNumLogicalCPUCores();   /* as the session counts them for Auto */
    display->fullscreen_only = oracles_sdl_fullscreen_only();
    oracles_home_inspect_screen(display, window);
}

void oracles_home_inspect_screen(OraclesHomeDisplay *display, struct SDL_Window *window)
{
    /* Without a window (a capture drawn offscreen), a 1080p screen. */
    SDL_Rect usable;
    const SDL_DisplayID index = window ? SDL_GetDisplayForWindow(window) : 0;
    const SDL_DisplayMode *mode = index ? SDL_GetDesktopDisplayMode(index) : NULL;
    if (mode && SDL_GetDisplayUsableBounds(index, &usable)) {
        /* In pixels, as the game's window is sized: SDL gives points on a Retina display; the frame is counted in
         * points of the launcher (oracles_sdl_point_scale). */
        const float ratio = oracles_sdl_pixel_ratio(window), frame = WINDOW_FRAME * oracles_sdl_point_scale(window);
        display->screen_w = (int)((float)mode->w * ratio + 0.5f);
        display->screen_h = (int)((float)mode->h * ratio + 0.5f);
        display->room_w = (int)((float)usable.w * ratio + 0.5f);
        display->room_h = (int)(((float)usable.h - frame) * ratio + 0.5f);   /* as fitting_scale reduces the window at Play */
    } else {
        display->screen_w = 1920;
        display->screen_h = 1080;
        display->room_w = 1920;
        display->room_h = 1080 - WINDOW_FRAME;
    }
    /* The band each screen margin leaves the game on this screen, fullscreen (oracles_touch_band). */
    for (int m = 0; m < ORACLES_SCREEN_MARGINS; m++) {
        OraclesTouchEdges edges;
        oracles_safe_area_edges(window, m, &edges);
        const OraclesTouchBox band = oracles_touch_band(display->screen_w, display->screen_h, &edges);
        display->margin_lines[m] = display->screen_h - (int)band.h;
    }
}

/* Controls' names from the settings, each game's slots by their items' names, and Swimming. */
void oracles_home_inspect_controls(const oracles_settings *settings, OraclesHomeControls *c)
{
    for (int i = 0; i < ORACLES_HOME_BUTTONS; i++) snprintf(c->keys[i], sizeof c->keys[i], "%s", settings->key_names[i]);
    for (int i = 0; i < ORACLES_HOME_PAD_BUTTONS; i++) snprintf(c->pads[i], sizeof c->pads[i], "%s", settings->pad_names[i]);
    for (int i = 0; i < ORACLES_HOME_SLOTS; i++) {
        snprintf(c->hotkey_keys[i], sizeof c->hotkey_keys[i], "%s", settings->hotkey_key_names[i]);
        snprintf(c->hotkey_pads[i], sizeof c->hotkey_pads[i], "%s", settings->hotkey_pad_names[i]);
    }
    snprintf(c->menu_pad, sizeof c->menu_pad, "%s", settings->menu_pad);
    snprintf(c->hotkey_keys[ORACLES_HOME_SLOTS], sizeof c->hotkey_keys[0], "%s", settings->hotkey_bind_b);
    snprintf(c->hotkey_keys[ORACLES_HOME_SLOTS + 1], sizeof c->hotkey_keys[0], "%s", settings->hotkey_bind_a);
    snprintf(c->turbo_key, sizeof c->turbo_key, "%s", settings->turbo_key);
    snprintf(c->turbo_pad, sizeof c->turbo_pad, "%s", settings->turbo_pad);
    c->turbo_toggle = settings->turbo_toggle;
    c->turbo_speed = settings->turbo_speed == 4u ? 4 : 2;
    c->swim_hold = settings->swim_hold;
    c->touch_vibration = settings->touch_vibration;
    c->menu_tip = settings->menu_tip;
    c->hotkeys_tip = settings->hotkeys_tip;
    for (unsigned g = 0; g < ORACLES_HOTKEY_GAMES; g++) {
        const OraclesGuestTables *tables = oracles_settings_hotkey_tables(g);
        for (int i = 0; i < ORACLES_HOME_SLOTS; i++) {
            const OraclesHotkeySlot *slot = &settings->hotkeys[g][i];
            const char *name = slot->set && slot->item < ORACLES_GUEST_ITEM_LABELS ? tables->item_names[slot->item] : NULL;
            snprintf(c->items[g][i], sizeof c->items[g][i], "%s", name ? name : "");
        }
    }
}

void oracles_home_resolve_menu_pad(oracles_settings *settings)
{
    int button, axis;
    if (!oracles_sdl_menu_input(settings->menu_pad, &button, &axis)) {
        fprintf(stderr, "oracles: unknown controller button '%s' for the menu; using %s\n", settings->menu_pad, oracles_controls_default_menu_pad);
        snprintf(settings->menu_pad, sizeof settings->menu_pad, "%s", oracles_controls_default_menu_pad);
    }
    OraclesHomeControls controls;
    oracles_home_inspect_controls(settings, &controls);
    if (settings->menu_pad[0] && !oracles_controls_menu_free(&controls, settings->menu_pad)) {
        fprintf(stderr, "oracles: menu_pad=%s is Guide, or a button the game, the d-pad or an item hotkey slot has, and stays so: Guide alone opens the menu\n",
                settings->menu_pad);
        settings->menu_pad[0] = 0;
    }
}

void oracles_home_store_controls(const OraclesHomeControls *c, oracles_settings *settings)
{
    for (int i = 0; i < ORACLES_HOME_BUTTONS; i++) snprintf(settings->key_names[i], sizeof settings->key_names[i], "%s", c->keys[i]);
    for (int i = 0; i < ORACLES_HOME_PAD_BUTTONS; i++) snprintf(settings->pad_names[i], sizeof settings->pad_names[i], "%s", c->pads[i]);
    for (int i = 0; i < ORACLES_HOME_SLOTS; i++) {
        snprintf(settings->hotkey_key_names[i], sizeof settings->hotkey_key_names[i], "%s", c->hotkey_keys[i]);
        snprintf(settings->hotkey_pad_names[i], sizeof settings->hotkey_pad_names[i], "%s", c->hotkey_pads[i]);
    }
    snprintf(settings->menu_pad, sizeof settings->menu_pad, "%s", c->menu_pad);
    snprintf(settings->hotkey_bind_b, sizeof settings->hotkey_bind_b, "%s", c->hotkey_keys[ORACLES_HOME_SLOTS]);
    snprintf(settings->hotkey_bind_a, sizeof settings->hotkey_bind_a, "%s", c->hotkey_keys[ORACLES_HOME_SLOTS + 1]);
    snprintf(settings->turbo_key, sizeof settings->turbo_key, "%s", c->turbo_key);
    snprintf(settings->turbo_pad, sizeof settings->turbo_pad, "%s", c->turbo_pad);
    settings->turbo_toggle = c->turbo_toggle;   /* a running game takes it at once, from its pause too */
    settings->turbo_speed = c->turbo_speed == 4 ? 4u : 2u;   /* and its speed */
    settings->swim_hold = c->swim_hold;   /* a game started next takes it; a running one keeps its own */
    settings->touch_vibration = c->touch_vibration;   /* a running game takes it at once, from its pause too */
    settings->menu_tip = c->menu_tip;
    settings->hotkeys_tip = c->hotkeys_tip;
}

int oracles_home_portable_shown(const char *forced, const char *exe_dir)
{
#ifdef __APPLE__
    (void)forced;
    (void)exe_dir;
    return 0;
#else
    return !(forced && forced[0]) && exe_dir && exe_dir[0] && oracles_portable_available(exe_dir);
#endif
}

int oracles_home_portable_status(OraclesPortableResult result)
{
    switch (result) {
        case ORACLES_PORTABLE_COPIED: return ORACLES_PORTABLE_STATUS_COPIED;
        case ORACLES_PORTABLE_NOTHING_TO_COPY:
        case ORACLES_PORTABLE_UNCHANGED: return ORACLES_PORTABLE_STATUS_MOVED;
        case ORACLES_PORTABLE_KEPT: return ORACLES_PORTABLE_STATUS_KEPT;
        case ORACLES_PORTABLE_READ_ONLY: return ORACLES_PORTABLE_STATUS_READ_ONLY;
        case ORACLES_PORTABLE_COPY_FAILED:
        case ORACLES_PORTABLE_UNAVAILABLE: break;
    }
    return ORACLES_PORTABLE_STATUS_FAILED;
}

void oracles_home_store_display(const OraclesHomeDisplay *display, int in_game, oracles_settings *prefs)
{
    const int view = prefs->view, core = oracles_settings_core(prefs), ghosts = prefs->ghosts;
    prefs->profile = display->profile;
    prefs->transitions = display->transitions;
    prefs->hud_panel = display->hud_panel;
    prefs->hud_layout = display->hud_layout;
    prefs->hud_opacity = display->hud_opacity;
    prefs->hud_size = display->hud_size;
    prefs->hud_corner = display->hud_corner;
    prefs->hud = display->hud;   /* a running game takes it at once (the pause's settings_changed) */
    /* The text a game lays its texts out for at its start: the next Play's, from the pause too; never --text's. */
    if (!display->text_fixed) prefs->compact_text = display->text;
    if (!display->text_box_fixed) prefs->text_box_wide = display->text_box;
    /* Text size: a running game takes it at once (the pause's settings_changed); never --text-size's. */
    if (!display->text_size_fixed) prefs->text_size = display->text_size;
    prefs->text_instant = display->text_speed;   /* a running game takes it when it resumes (the pause's settings_changed) */
    prefs->view = display->view;
    prefs->menus_large = display->menus;   /* a running game takes it at once (the pause's settings_changed) */
    if (!in_game) prefs->far_fixed = display->far_fixed;   /* the view's size: the next Play's, never the pause's */
    prefs->filter = display->filter;   /* a running game takes it at once (the pause's settings_changed) */
    prefs->flashes = display->flashes;   /* and the flashes */
    /* Sound is written once the player chooses one other than Clean, the default, as Core is; a running game takes it at once. */
    if (prefs->sound_console >= 0 || display->sound) prefs->sound_console = display->sound;
    prefs->soundtrack = display->music;   /* a running game takes it at once (the pause's settings_changed) */
    if (!display->unvisited_fixed) prefs->unvisited_hidden = display->unvisited;   /* a running game takes it when it resumes; never --unvisited-rooms' */
    if (!display->screen_edge_fixed) prefs->screen_edge = display->screen_edge;   /* the same; never --screen-edge's */
    /* The core is stored once the player chooses one other than the playing default; a game's core is its own, perhaps
     * --core's, never stored. */
    if (!in_game && (prefs->core >= 0 || display->core != oracles_settings_core(prefs))) prefs->core = display->core;
    /* So are the workers: a game's are perhaps --ghosts', for its run alone. */
    if (!in_game) prefs->ghosts = display->workers;
    oracles_settings_quality_changed(prefs, view, core, ghosts);
    static const char *const vsync_names[3] = { "auto", "on", "off" };
    /* From the pause, only once Window is chosen: the row shows the window F11 or --fullscreen left, which hold till then. */
    if ((!in_game || display->window_chosen) && display->window >= 0) prefs->window_scale = display->window < 3 ? display->window + 2 : 0;
    prefs->colour_correction = display->colour;
    prefs->scaling_fill = display->scaling;
    prefs->subpixel_camera = display->camera;   /* absent until chosen; a running game takes it at once (oracles_session_follow_subpixel) */
    if (!display->margin_fixed) prefs->screen_margin = display->margin;   /* never --screen-margin's */
    snprintf(prefs->vsync, sizeof prefs->vsync, "%s", vsync_names[display->vsync]);
}

/* The largest whole scale, up to the one asked for, at which the surface's window fits the display. */
unsigned oracles_home_fitting_scale(struct SDL_Window *window, unsigned wanted, OraclesEnhancedSize surface)
{
    SDL_Rect usable;
    const SDL_DisplayID display = SDL_GetDisplayForWindow(window);
    if (!display || !SDL_GetDisplayUsableBounds(display, &usable)) return wanted;
    unsigned scale = wanted;
    /* The usable area in pixels, as the window is sized (points on a Retina display), less the window's frame. */
    const float ratio = oracles_sdl_pixel_ratio(window), frame = WINDOW_FRAME * oracles_sdl_point_scale(window);
    const int room_w = (int)((float)usable.w * ratio + 0.5f), room_h = (int)(((float)usable.h - frame) * ratio + 0.5f);
    while (scale > 1u && ((int)(scale * surface.width) > room_w || (int)(scale * surface.height) > room_h)) scale--;
    return scale;
}

void oracles_home_game_window(const oracles_settings *settings, int window_scale, struct SDL_Window *window, OraclesEnhancedSize surface,
                              int *fullscreen, unsigned *scale)
{
    *fullscreen = window_scale == 0 || oracles_sdl_fullscreen_only();
    *scale = oracles_home_fitting_scale(window, window_scale > 0 ? (unsigned)window_scale : 4u, surface);
    if (!*fullscreen && settings->scaling_fill) {
        OraclesHomeDisplay display;
        oracles_home_inspect_display(settings, &display, window);
        *fullscreen = oracles_display_one_size_for(&display, (int)surface.width, (int)surface.height);
    }
}
