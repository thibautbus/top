#include "settings.h"

#include "core.h"
#include "floating.h"

#include "hotkey_lines.h"
#include "guest_tables.h"
#include "portable.h"

#include <SDL3/SDL.h>

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const pad_setting_names[4] = { "a", "b", "select", "start" };
/* Under the left hand that already holds Z (B) and X (A); on a controller, the buttons the launcher did not use. */
/* The defaults are Controls' (ui_controls_nav.c): its Reset to defaults and a new file agree. */

static const char *const game_names[ORACLES_SETTINGS_GAMES] = { "ages", "seasons" };
static const char *const shop_names[ORACLES_SETTINGS_SHOP_GAMES] = { "ages", "seasons", "combined" };   /* advance_shop_<name>= */
static const char *const profile_names[ORACLES_PROFILES] = { "faithful", "enhanced" };
static const char *const view_names[3] = { "near", "medium", "far" };   /* OraclesEnhancedLevel's order */
const char *const oracles_settings_core_names[2] = { "sameboy", "mgba" };   /* OraclesCoreKind's order */
const char *const oracles_settings_quality_names[5] = { "low", "medium", "high", "max", "custom" };   /* OraclesQuality's order */
const char *const oracles_settings_language_names[ORACLES_SETTINGS_LANGUAGES] = { "en", "en-eu", "fr", "de", "it", "es", "ja", "pl", "pt-br",
                                                                                         "zh-cn", "zh-tw", "ko" };

/* Each profile's view's level (an OraclesEnhancedLevel), core (an OraclesCoreKind) and neighbour workers (0 auto). */
static const struct { int view, core, ghosts; } qualities[ORACLES_QUALITIES] = {
    { 0, ORACLES_CORE_MGBA, 0 },      /* Low: near */
    { 1, ORACLES_CORE_MGBA, 0 },      /* Medium */
    { 2, ORACLES_CORE_MGBA, 0 },      /* High: far */
    { 2, ORACLES_CORE_SAMEBOY, 2 },   /* Max */
};

static int default_core(void)
{
#ifdef ORACLES_DEFAULT_CORE_KIND
    return ORACLES_DEFAULT_CORE_KIND;
#else
    return ORACLES_CORE_SAMEBOY;   /* a build that names none, as the tests' */
#endif
}

OraclesQuality oracles_settings_quality_of(int view, int core, int ghosts)
{
    for (int q = 0; q < ORACLES_QUALITIES; q++)
        if (view == qualities[q].view && core == qualities[q].core && ghosts == qualities[q].ghosts) return (OraclesQuality)q;
    return ORACLES_QUALITY_CUSTOM;
}

OraclesQuality oracles_settings_quality(const oracles_settings *s)
{
    return oracles_settings_quality_of(s->view, oracles_settings_core(s), s->ghosts);
}

void oracles_settings_apply_quality(oracles_settings *s, OraclesQuality quality)
{
    if (quality < ORACLES_QUALITY_LOW || quality >= ORACLES_QUALITY_CUSTOM) return;
    s->view = qualities[quality].view;
    s->ghosts = qualities[quality].ghosts;
    s->core = s->core < 0 && qualities[quality].core == default_core() ? -1 : qualities[quality].core;
}

OraclesQuality oracles_settings_default_quality(int fullscreen_only, int processor_threads, int ram_mb)
{
    if (!fullscreen_only) return ORACLES_QUALITY_MAX;
    return processor_threads >= 8 && ram_mb >= 6 * 1024 - 512 ? ORACLES_QUALITY_HIGH : ORACLES_QUALITY_MEDIUM;   /* "6 GB" devices report a little less */
}

int oracles_settings_auto_vsync(unsigned display_hz, int android)
{
    return !android && ((display_hz >= 59u && display_hz <= 61u) || display_hz >= 100u);
}

int oracles_settings_display_paces(unsigned display_hz)
{
    return display_hz == 0u || (display_hz >= 59u && display_hz <= 61u);
}

int oracles_settings_display_slower(unsigned display_hz)
{
    return display_hz != 0u && display_hz < 59u;
}

OraclesQuality oracles_settings_lighter_quality(OraclesQuality quality)
{
    return quality > ORACLES_QUALITY_LOW && quality < ORACLES_QUALITY_CUSTOM ? (OraclesQuality)(quality - 1) : ORACLES_QUALITY_CUSTOM;
}

int oracles_settings_ran_slowly(int enhanced, uint32_t frames, uint32_t late)
{
    return enhanced && frames >= ORACLES_SLOW_FRAMES && (uint64_t)late * 50u > frames;
}

int oracles_settings_lighter(const oracles_settings *s, OraclesQuality *quality, int *view)
{
    *quality = oracles_settings_quality(s);
    *view = s->view;
    if (*quality != ORACLES_QUALITY_CUSTOM) {
        *quality = oracles_settings_lighter_quality(*quality);
        return *quality != ORACLES_QUALITY_CUSTOM;
    }
    if (s->view <= 0 || s->view > 2) return 0;
    *view = s->view - 1;
    return 1;
}

int oracles_settings_slow_hint(oracles_settings *s, int enhanced, uint32_t frames, uint32_t late)
{
    OraclesQuality lighter;
    int view;
    const OraclesQuality quality = oracles_settings_quality(s);
    if (!oracles_settings_ran_slowly(enhanced, frames, late) || !oracles_settings_lighter(s, &lighter, &view) || s->quality_hint == (int)quality) return 0;
    s->quality_hint = (int)quality;
    return 1;
}

void oracles_settings_quality_changed(oracles_settings *s, int view, int core, int ghosts)
{
    if (s->view != view || oracles_settings_core(s) != core || s->ghosts != ghosts) s->quality_hint = -1;
}

int oracles_settings_core(const oracles_settings *s)
{
    if (s->core == ORACLES_CORE_SAMEBOY || s->core == ORACLES_CORE_MGBA) return s->core;
    return default_core();
}

int oracles_settings_default_subpixel_camera(int fullscreen_only, unsigned scale)
{
    return !fullscreen_only || scale >= ORACLES_SETTINGS_SUBPIXEL_SCALE;
}

unsigned oracles_settings_subpixel_default_from(void)
{
#ifdef __ANDROID__
    return ORACLES_SETTINGS_SUBPIXEL_SCALE;
#else
    return 0u;
#endif
}

int oracles_settings_subpixel_camera(const oracles_settings *s, unsigned scale)
{
    if (s->subpixel_camera >= 0) return s->subpixel_camera != 0;
#ifdef __ANDROID__
    return oracles_settings_default_subpixel_camera(1, scale);
#else
    return oracles_settings_default_subpixel_camera(0, scale);
#endif
}

const char *const oracles_settings_aspect_names[3] = { "auto", "16:9", "4:3" };   /* ORACLES_ASPECT_AUTO's order */
const char *const oracles_settings_filter_names[8] = { "off", "scanlines", "crt", "lcd", "smooth", "xbr", "hq2x", "omniscale" };
const char *const oracles_settings_hud_names[ORACLES_SETTINGS_HUDS] = { "original", "full", "wide", "floating" };
int oracles_settings_filter_index(const char *name)
{
    for (int f = 1; f < 8; f++) if (name && !strcmp(name, oracles_settings_filter_names[f])) return f;
    return 0;
}
/* The launcher window at its first opening. */
#define LAUNCHER_WIDTH 1280
#define LAUNCHER_HEIGHT 720
/* A line holds a path of the full length after its name. */
#define LINE_LENGTH (ORACLES_SETTINGS_PATH_LENGTH + 64)

static void copy_name(char *out, const char *value) { snprintf(out, ORACLES_SETTINGS_NAME_LENGTH, "%s", value); }

/* A mod's name as its folder gives it. */
static int mod_name_ok(const char *name, size_t length)
{
    if (!length || length >= ORACLES_SETTINGS_MOD_NAME) return 0;
    for (size_t i = 0; i < length; i++)
        if (!((name[i] >= 'a' && name[i] <= 'z') || (name[i] >= '0' && name[i] <= '9') || name[i] == '-' || name[i] == '_')) return 0;
    return 1;
}

static int by_name(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }

/* The names of `text` (any order, any repeat, names that are none dropped), sorted, once each: its first eight. */
static size_t parse_mods(const char *text, char names[ORACLES_SETTINGS_MODS_MAX][ORACLES_SETTINGS_MOD_NAME])
{
    size_t count = 0;
    while (*text) {
        const size_t length = strcspn(text, ",");
        if (mod_name_ok(text, length)) {
            int known = 0;
            for (size_t i = 0; i < count; i++) known |= strlen(names[i]) == length && !strncmp(names[i], text, length);
            if (!known && count < ORACLES_SETTINGS_MODS_MAX) snprintf(names[count++], ORACLES_SETTINGS_MOD_NAME, "%.*s", (int)length, text);
        }
        text += length + (text[length] == ',');
    }
    if (count) qsort(names, count, sizeof names[0], by_name);
    return count;
}

static void join_mods(char list[ORACLES_SETTINGS_MODS_LENGTH], char names[][ORACLES_SETTINGS_MOD_NAME], size_t count)
{
    list[0] = 0;
    for (size_t i = 0; i < count; i++) {
        if (i) strcat(list, ",");
        strcat(list, names[i]);
    }
}

/* A cheats_<game>= list; a later version's (a cheat this one does not know): the cheats it knows. */
static unsigned cheats_value(const char *name, const char *value, const char *word)
{
    unsigned cheats = 0;
    if (oracles_cheats_parse(word, NULL, &cheats) != 0) fprintf(stderr, "oracles: %s=%s names a cheat this version does not know; it is dropped\n", name, value);
    return cheats;
}

size_t oracles_settings_mod_names(const char *list, char names[][ORACLES_SETTINGS_MOD_NAME], size_t capacity)
{
    char all[ORACLES_SETTINGS_MODS_MAX][ORACLES_SETTINGS_MOD_NAME];
    const size_t count = parse_mods(list, all);
    for (size_t i = 0; i < count && i < capacity; i++) memcpy(names[i], all[i], sizeof all[i]);
    return count < capacity ? count : capacity;
}

int oracles_settings_mod_active(const char *list, const char *name)
{
    char names[ORACLES_SETTINGS_MODS_MAX][ORACLES_SETTINGS_MOD_NAME];
    const size_t count = oracles_settings_mod_names(list, names, ORACLES_SETTINGS_MODS_MAX);
    for (size_t i = 0; i < count; i++) if (!strcmp(names[i], name)) return 1;
    return 0;
}

int oracles_settings_mod_set(char list[ORACLES_SETTINGS_MODS_LENGTH], const char *name, int on)
{
    char names[ORACLES_SETTINGS_MODS_MAX][ORACLES_SETTINGS_MOD_NAME];
    size_t count = parse_mods(list, names), at = 0;
    while (at < count && strcmp(names[at], name) != 0) at++;
    if (on && at == count) {
        if (count == ORACLES_SETTINGS_MODS_MAX) return 0;
        if (!mod_name_ok(name, strlen(name))) return 1;
        snprintf(names[count++], ORACLES_SETTINGS_MOD_NAME, "%s", name);
        qsort(names, count, sizeof names[0], by_name);
    } else if (!on && at < count) {
        memmove(names[at], names[at + 1], (count - at - 1) * sizeof names[0]);
        count--;
    }
    join_mods(list, names, count);
    return 1;
}

/* "C:\..." or "\\server\share\...": a Windows path, whose case does not matter and where \ separates as / does. */
static int windows_path(const char *path)
{
    return (isalpha((unsigned char)path[0]) && path[1] == ':') || (path[0] == '\\' && path[1] == '\\');
}

static int path_separator(char c, int windows) { return c == '/' || (windows && c == '\\'); }

void oracles_settings_path_written(const char *base, const char *path, char *out, size_t capacity)
{
    const size_t length = strlen(base);
    const int windows = windows_path(base);
    size_t i = 0;
    if (length && path_separator(base[length - 1], windows))
        for (; i < length && path[i]; i++) {
            const char a = base[i], b = path[i];
            if (path_separator(a, windows) && path_separator(b, windows)) continue;
            if (a != b && !(windows && tolower((unsigned char)a) == tolower((unsigned char)b))) break;
        }
    snprintf(out, capacity, "%s", length && i == length && path[i] && !path_separator(path[i], windows) ? path + length : path);
}

void oracles_settings_path_read(const char *base, const char *value, char *out, size_t capacity)
{
    const int absolute = !value[0] || value[0] == '/' || windows_path(value) || (windows_path(base) && value[0] == '\\');
    if (absolute || !base[0]) snprintf(out, capacity, "%s", value);
    else snprintf(out, capacity, "%s%s", base, value);
}

unsigned oracles_settings_games_outside(const oracles_settings *s, const char *exe_dir)
{
    const char *paths[ORACLES_SETTINGS_GAMES * 8 + ORACLES_HOME_FAN_GAMES + 1];
    unsigned count = 0, outside = 0;
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) {
        paths[count++] = s->rom[g];
        paths[count++] = s->eu_rom[g];
        paths[count++] = s->jp_rom[g];
        paths[count++] = s->pl_rom[g];
        paths[count++] = s->pt_br_rom[g];
        paths[count++] = s->zh_cn_rom[g];
        paths[count++] = s->zh_tw_rom[g];
        paths[count++] = s->ko_rom[g];
    }
    for (unsigned f = 0; f < ORACLES_HOME_FAN_GAMES; f++) paths[count++] = s->patch[f];
    char saves[ORACLES_SETTINGS_PATH_LENGTH + 4];   /* Settings' Saves folder, its saves a file in it */
    if (s->saves_folder[0]) {
        snprintf(saves, sizeof saves, "%s/x", s->saves_folder);
        paths[count++] = saves;
    }
    char written[ORACLES_SETTINGS_PATH_LENGTH];
    for (unsigned i = 0; i < count; i++) {
        if (!paths[i][0]) continue;
        oracles_settings_path_written(exe_dir, paths[i], written, sizeof written);
        outside += !strcmp(written, paths[i]);
    }
    return outside;
}

void oracles_settings_portable_turned(oracles_settings *s, int on, OraclesPortableResult result, const char *next_dir)
{
    if ((result != ORACLES_PORTABLE_COPIED && result != ORACLES_PORTABLE_NOTHING_TO_COPY) || !next_dir[0]) return;
    snprintf(s->path, sizeof s->path, "%ssettings.txt", next_dir);
    s->paths_relative = on;
    oracles_settings_store(s);
}

/* `name` beside settings.txt; empty when there is no settings directory. */
static void beside(const oracles_settings *s, const char *name, char *out, size_t capacity)
{
    const char *slash = strrchr(s->path, '/'), *backslash = strrchr(s->path, '\\');
    if (backslash && (!slash || backslash > slash)) slash = backslash;
    if (!s->path[0] || !slash) { if (capacity) out[0] = 0; return; }
    snprintf(out, capacity, "%.*s%s", (int)(slash - s->path + 1), s->path, name);
}

void oracles_settings_mods_folder(const oracles_settings *s, char *out, size_t capacity)
{
    if (s->mods_path[0]) snprintf(out, capacity, "%s", s->mods_path);
    else beside(s, "mods", out, capacity);
}

void oracles_settings_soundtrack_folder(const oracles_settings *s, OraclesSettingsGame game, char *out, size_t capacity)
{
    const char *name = game == ORACLES_SETTINGS_SEASONS ? "soundtrack/seasons" : "soundtrack/ages";
    const size_t mods = strlen(s->mods_path);
    if (mods >= 4u) snprintf(out, capacity, "%.*s%s", (int)(mods - 4u), s->mods_path, name);   /* .../mods: Android's shared storage */
    else beside(s, name, out, capacity);
}

void oracles_settings_achievements_path(const oracles_settings *s, const char *name, char *out, size_t capacity)
{
    beside(s, name, out, capacity);
}

void oracles_settings_last_picture(const oracles_settings *s, int title, char *out, size_t capacity)
{
    beside(s, title ? "last-picture.txt" : "last-picture.png", out, capacity);
}

void oracles_settings_language_pack(const oracles_settings *s, OraclesSettingsGame g, int language, char *out, size_t capacity)
{
    char name[48];
    const int own = language >= ORACLES_SETTINGS_JAPANESE && language < ORACLES_SETTINGS_LANGUAGES;
    snprintf(name, sizeof name, "language-%s%s%s.pack", game_names[g], own ? "-" : "", own ? oracles_settings_language_names[language] : "");
    beside(s, name, out, capacity);
}

void oracles_settings_fan_language_pack(const oracles_settings *s, unsigned f, char *out, size_t capacity)
{
    char name[32];
    snprintf(name, sizeof name, "language-%s.pack", oracles_home_fan_games[f].key);
    beside(s, name, out, capacity);
}

const char *oracles_settings_profile_name(OraclesProfile profile) { return profile_names[profile]; }
const char *oracles_settings_game_name(OraclesSettingsGame game) { return game_names[game]; }

extern const OraclesGuestTables oracles_guest_tables_combined_ages_en;

const OraclesGuestTables *oracles_settings_hotkey_tables(unsigned game)
{
    /* Oracles Combined's items are named alike in its halves and its languages (TREASURE_*): its first half's English table. */
    return game == ORACLES_HOTKEY_GAME_COMBINED ? &oracles_guest_tables_combined_ages_en : game == 1u ? &oracles_guest_tables_seasons : &oracles_guest_tables_ages;
}

void oracles_settings_defaults(oracles_settings *s)
{
    s->colour_correction = 1;   /* SameBoy's rendering, close to an original screen */
    snprintf(s->vsync, sizeof s->vsync, "auto");
    s->camera = 2;
    for (unsigned i = 0; i < ORACLES_BINDINGS; i++) copy_name(s->key_names[i], oracles_controls_default_keys[i]);
    for (unsigned i = 0; i < 4; i++) copy_name(s->pad_names[i], oracles_controls_default_pads[i]);
    copy_name(s->menu_pad, oracles_controls_default_menu_pad);
    for (unsigned i = 0; i < ORACLES_HOTKEY_SLOTS; i++) {
        copy_name(s->hotkey_key_names[i], oracles_controls_default_hotkey_keys[i]);
        copy_name(s->hotkey_pad_names[i], oracles_controls_default_hotkey_pads[i]);
    }
    copy_name(s->hotkey_bind_b, oracles_controls_default_hotkey_keys[ORACLES_HOTKEY_SLOTS]);
    copy_name(s->hotkey_bind_a, oracles_controls_default_hotkey_keys[ORACLES_HOTKEY_SLOTS + 1]);
    copy_name(s->turbo_key, oracles_controls_default_turbo_key);
    copy_name(s->turbo_pad, oracles_controls_default_turbo_pad);
    s->turbo_toggle = 0;
    s->turbo_speed = 2u;
    memset(s->hotkeys, 0, sizeof s->hotkeys);
    memset(s->rom, 0, sizeof s->rom);
    memset(s->patch, 0, sizeof s->patch);
    memset(s->eu_rom, 0, sizeof s->eu_rom);
    memset(s->jp_rom, 0, sizeof s->jp_rom);
    memset(s->pl_rom, 0, sizeof s->pl_rom);
    memset(s->pt_br_rom, 0, sizeof s->pt_br_rom);
    memset(s->zh_cn_rom, 0, sizeof s->zh_cn_rom);
    memset(s->zh_tw_rom, 0, sizeof s->zh_tw_rom);
    memset(s->ko_rom, 0, sizeof s->ko_rom);
    memset(s->language, 0, sizeof s->language);   /* English, the US ROM's own */
    memset(s->fan_language, 0, sizeof s->fan_language);
    memset(s->mods, 0, sizeof s->mods);
    s->mods_path[0] = 0;   /* beside settings.txt, until Android's shared storage names it */
    s->exe_dir[0] = 0;   /* paths as they are, until the launcher names the executable's folder */
    s->paths_relative = 0;
    memset(s->cheats, 0, sizeof s->cheats);   /* the game as it plays */
    memset(s->fan_cheats, 0, sizeof s->fan_cheats);
    memset(s->advance_shop, 0, sizeof s->advance_shop);   /* the shop closed, as on a Game Boy Color */
    /* A first opening plays Enhanced, the view drawn back with the continuous transitions it carries, fullscreen. */
    s->profile = ORACLES_PROFILE_ENHANCED;
    s->transitions = 1;
    s->swim_hold = 0;   /* the game's own taps */
    s->compact_text = 0;   /* the game's own fixed width */
    s->text_box_wide = 0;  /* the game's own box */
    s->text_size = 0;   /* the game's own size */
    s->text_instant = 0;   /* the game's own pace */
    s->view = 2;   /* far: the view drawn back, as Enhanced was before the levels */
    s->aspect = ORACLES_ASPECT_AUTO;
    s->far_fixed = 0;   /* fitted to the screen */
    s->unvisited_hidden = 2;   /* dungeons: the room in play alone in a dungeon, every room around shown elsewhere */
    s->unvisited_old_shown = 0;
    s->screen_edge = 0;        /* off */
    s->ghosts = 0;   /* auto */
    s->hud = 1;   /* full: the bar across the whole view, not a strip between two dark bands */
    s->hud_panel = 0;   /* floating, the panels in the bar's colour */
    s->hud_layout = 0;   /* bayx */
    s->hud_opacity = 80;
    s->hud_size = 0;
    s->hud_corner = 0;   /* left */
#ifdef __ANDROID__
    s->menus_large = 1;   /* a small screen: the framed core at the view's scale, often 1 or 2, is hard to read */
#else
    s->menus_large = 0;
#endif
    /* No core chosen: the build's default plays, and is not written, so that a build with another default (an update
     * of the application, a build on the other core) plays its own. */
    s->core = -1;
    s->sound_console = -1;   /* not chosen: clean plays, and is not written, so that another default can come */
    s->achievements_sound = 1;
    s->subpixel_camera = -1;   /* not chosen: the platform's default, not written, so that another default can come */
    for (unsigned g = 0; g < ORACLES_HOTKEY_GAMES; g++) s->item_hotkeys[g] = ORACLES_HOTKEYS_OFF;
    s->launcher_width = LAUNCHER_WIDTH;
    s->launcher_height = LAUNCHER_HEIGHT;
    s->window_scale = 0;   /* fullscreen; --rom keeps its own scale, 4 */
    s->scaling_fill = 0;   /* sharp, Android included */
    s->filter = 0;   /* off */
    s->screen_margin = ORACLES_SCREEN_MARGIN_OFF;
    s->touch_vibration = 1;
    s->flashes = 0;   /* original */
    s->quality_hint = -1;
    s->menu_tip = s->hotkeys_tip = 0;
    s->update_check = 1;
    s->pause_unfocused = 1;
    s->saves_folder[0] = 0;   /* beside each ROM */
    s->first_run = 0;
}

/* `rom_<game>=`, `patch_<fan game>=`, `eu_rom_<game>=`, `language_<game>=`, `language_<fan game>=`, `profile=`, `transitions=`, `swim_hold=`, `text=`, `text_box=`, `text_size=`, `text_speed=`, `view=`, `aspect=`, `far=`, `unvisited_rooms=`, `screen_edge=`, `ghosts=`, `menus=`, `hud=`, `hud_panel=`, `hud_layout=`, `hud_opacity=`, `hud_size=`, `hud_corner=`, `core=`, `item_hotkeys_<game>=`, `mods_<game>=`, `cheats_<game>=`, `cheats_<fan game>=`, `advance_shop_<game>=`, `window_scale=`, `scaling=`, `filter=`, `screen_margin=`, `flashes=`, `touch_vibration=`, `quality_hint=`, `menu_tip=`, `hotkeys_tip=`, `menu_toast=`, `update_check=`, `pause_unfocused=`, `saves_folder=`, `turbo=`, `turbo_speed=` and `launcher_window=`: 1 when the
 * line was one of them.  `value` is the line's after its =, without the spaces around it (the paths'), `word` the same in lower
 * case (the other keys'): `update_check = OFF` reads as update_check=off.  A value the launcher does not know leaves the
 * key's default. */
static const char *const text_size_names[3] = { "normal", "large", "xlarge" };

/* A tip's count (menu_tip=, hotkeys_tip=): off, or the times it was shown, under `most`; on reads as 0, and a count
 * that reaches `most` as off. */
static int load_tip(const char *word, int most, int *out)
{
    char *end = NULL;
    const long count = strtol(word, &end, 10);
    if (!strcmp(word, "off")) *out = ORACLES_TIP_OFF;
    else if (!strcmp(word, "on")) *out = 0;
    else if (end != word && !*end && count >= 0) *out = count < most ? (int)count : ORACLES_TIP_OFF;
    return 1;
}

static int load_launcher(oracles_settings *s, const char *name, const char *value, const char *word)
{
    if (!strcmp(name, "profile")) {
        for (unsigned p = 0; p < ORACLES_PROFILES; p++) if (!strcmp(word, profile_names[p])) s->profile = (OraclesProfile)p;
        return 1;
    }
    if (!strcmp(name, "transitions")) {
        if (!strcmp(word, "on") || !strcmp(word, "off")) s->transitions = !strcmp(word, "on");
        return 1;
    }
    if (!strcmp(name, "swim_hold")) {
        if (!strcmp(word, "on") || !strcmp(word, "off")) s->swim_hold = !strcmp(word, "on");
        return 1;
    }
    if (!strcmp(name, "text")) {
        if (!strcmp(word, "classic") || !strcmp(word, "compact")) s->compact_text = !strcmp(word, "compact");
        return 1;
    }
    if (!strcmp(name, "text_size")) {
        for (int size = 0; size < 3; size++) if (!strcmp(word, text_size_names[size])) s->text_size = size;
        return 1;
    }
    if (!strcmp(name, "text_speed")) {
        if (!strcmp(word, "classic") || !strcmp(word, "instant")) s->text_instant = !strcmp(word, "instant");
        return 1;
    }
    if (!strcmp(name, "text_box")) {
        if (!strcmp(word, "standard") || !strcmp(word, "wide")) s->text_box_wide = !strcmp(word, "wide");
        return 1;
    }
    if (!strcmp(name, "view")) {
        for (int v = 0; v < 3; v++) if (!strcmp(word, view_names[v])) s->view = v;
        return 1;
    }
    if (!strcmp(name, "core")) {
        for (int c = 0; c < 2; c++) if (!strcmp(word, oracles_settings_core_names[c])) s->core = c;
        return 1;
    }
    if (!strcmp(name, "sound")) {
        if (!strcmp(word, "clean") || !strcmp(word, "console")) s->sound_console = !strcmp(word, "console");
        return 1;
    }
    if (!strcmp(name, "soundtrack")) {
        if (!strcmp(word, "on") || !strcmp(word, "off")) s->soundtrack = !strcmp(word, "on");
        return 1;
    }
    if (!strcmp(name, "menus")) {
        if (!strcmp(word, "large") || !strcmp(word, "view")) s->menus_large = !strcmp(word, "large");
        return 1;
    }
    if (!strcmp(name, "hud_panel")) {
        if (!strcmp(word, "bar") || !strcmp(word, "neutral")) s->hud_panel = !strcmp(word, "neutral");
        return 1;
    }
    if (!strcmp(name, "hud_layout")) {
        if (!strcmp(word, "bayx") || !strcmp(word, "abxy")) s->hud_layout = !strcmp(word, "abxy");
        return 1;
    }
    if (!strcmp(name, "hud_opacity")) {
        if (!strcmp(word, "60") || !strcmp(word, "80") || !strcmp(word, "100")) s->hud_opacity = atoi(word);
        return 1;
    }
    if (!strcmp(name, "hud_size")) {
        if (!strcmp(word, "normal") || !strcmp(word, "medium") || !strcmp(word, "small"))
            s->hud_size = !strcmp(word, "small") ? ORACLES_FLOATING_SMALL : !strcmp(word, "medium") ? ORACLES_FLOATING_MEDIUM : ORACLES_FLOATING_NORMAL;
        return 1;
    }
    if (!strcmp(name, "hud_corner")) {
        if (!strcmp(word, "left") || !strcmp(word, "right")) s->hud_corner = !strcmp(word, "right");
        return 1;
    }
    if (!strcmp(name, "hud")) {
        for (int i = 0; i < ORACLES_SETTINGS_HUDS; i++) if (!strcmp(word, oracles_settings_hud_names[i])) s->hud = i;
        return 1;
    }
    if (!strcmp(name, "menu_tip")) return load_tip(word, ORACLES_MENU_TIPS, &s->menu_tip);
    if (!strcmp(name, "hotkeys_tip")) return load_tip(word, ORACLES_HOTKEYS_TIPS, &s->hotkeys_tip);
    if (!strcmp(name, "menu_toast")) return 1;   /* 1.3's toast, shown once: dropped, the reminder due again */
    if (!strcmp(name, "update_check")) {
        if (!strcmp(word, "on") || !strcmp(word, "off")) s->update_check = !strcmp(word, "on");
        return 1;
    }
    if (!strcmp(name, "turbo")) {
        if (!strcmp(word, "hold") || !strcmp(word, "toggle")) s->turbo_toggle = !strcmp(word, "toggle");
        return 1;
    }
    if (!strcmp(name, "turbo_speed")) {
        if (!strcmp(word, "2") || !strcmp(word, "4")) s->turbo_speed = word[0] == '4' ? 4u : 2u;
        return 1;
    }
    if (!strcmp(name, "pause_unfocused")) {
        if (!strcmp(word, "on") || !strcmp(word, "off")) s->pause_unfocused = !strcmp(word, "on");
        return 1;
    }
    if (!strcmp(name, "saves_folder")) {
        /* "." is the executable's folder itself, as the portable mode writes it. */
        const size_t base = strlen(s->exe_dir);
        if (!strcmp(value, ".") && base > 1u) snprintf(s->saves_folder, sizeof s->saves_folder, "%.*s", (int)(base - 1u), s->exe_dir);
        else oracles_settings_path_read(s->exe_dir, value, s->saves_folder, sizeof s->saves_folder);
        return 1;
    }
    if (!strcmp(name, "touch_vibration")) {
        if (!strcmp(word, "on") || !strcmp(word, "off")) s->touch_vibration = !strcmp(word, "on");
        return 1;
    }
    if (!strcmp(name, "flashes")) {
        if (!strcmp(word, "original") || !strcmp(word, "soft")) s->flashes = !strcmp(word, "soft");
        return 1;
    }
    if (!strcmp(name, "ghosts")) {
        if (!strcmp(word, "auto") || !strcmp(word, "1") || !strcmp(word, "2")) s->ghosts = !strcmp(word, "auto") ? 0 : word[0] - '0';
        return 1;
    }
    if (!strcmp(name, "aspect")) {
        for (int a = 0; a < 3; a++) if (!strcmp(word, oracles_settings_aspect_names[a])) s->aspect = a;
        return 1;
    }
    if (!strcmp(name, "far")) {
        if (!strcmp(word, "screen") || !strcmp(word, "fixed")) s->far_fixed = !strcmp(word, "fixed");
        return 1;
    }
    if (!strcmp(name, "unvisited_rooms")) {
        if (!strcmp(word, "shown") || !strcmp(word, "hidden") || !strcmp(word, "dungeons") || !strcmp(word, "visited"))
            s->unvisited_hidden = !strcmp(word, "hidden") ? 1 : !strcmp(word, "dungeons") ? 2 : !strcmp(word, "visited") ? 3 : 0;
        else s->unvisited_hidden = 2;
        if (s->unvisited_old_shown != 2) s->unvisited_old_shown = s->unvisited_hidden == 0;
        return 1;
    }
    if (!strcmp(name, "unvisited_rooms_default")) { s->unvisited_old_shown = 2; return 1; }
    if (!strcmp(name, "screen_edge")) {
        s->screen_edge = !strcmp(word, "dim") ? 1 : !strcmp(word, "outline") ? 2 : 0;
        return 1;
    }
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) {
        char expected[32];
        snprintf(expected, sizeof expected, "rom_%s", game_names[g]);
        if (!strcmp(name, expected)) { oracles_settings_path_read(s->exe_dir, value, s->rom[g], sizeof s->rom[g]); return 1; }
        snprintf(expected, sizeof expected, "eu_rom_%s", game_names[g]);
        if (!strcmp(name, expected)) { oracles_settings_path_read(s->exe_dir, value, s->eu_rom[g], sizeof s->eu_rom[g]); return 1; }
        snprintf(expected, sizeof expected, "jp_rom_%s", game_names[g]);
        if (!strcmp(name, expected)) { oracles_settings_path_read(s->exe_dir, value, s->jp_rom[g], sizeof s->jp_rom[g]); return 1; }
        snprintf(expected, sizeof expected, "pl_rom_%s", game_names[g]);
        if (!strcmp(name, expected)) { oracles_settings_path_read(s->exe_dir, value, s->pl_rom[g], sizeof s->pl_rom[g]); return 1; }
        snprintf(expected, sizeof expected, "pt_br_rom_%s", game_names[g]);
        if (!strcmp(name, expected)) { oracles_settings_path_read(s->exe_dir, value, s->pt_br_rom[g], sizeof s->pt_br_rom[g]); return 1; }
        snprintf(expected, sizeof expected, "zh_cn_rom_%s", game_names[g]);
        if (!strcmp(name, expected)) { oracles_settings_path_read(s->exe_dir, value, s->zh_cn_rom[g], sizeof s->zh_cn_rom[g]); return 1; }
        snprintf(expected, sizeof expected, "zh_tw_rom_%s", game_names[g]);
        if (!strcmp(name, expected)) { oracles_settings_path_read(s->exe_dir, value, s->zh_tw_rom[g], sizeof s->zh_tw_rom[g]); return 1; }
        snprintf(expected, sizeof expected, "ko_rom_%s", game_names[g]);
        if (!strcmp(name, expected)) { oracles_settings_path_read(s->exe_dir, value, s->ko_rom[g], sizeof s->ko_rom[g]); return 1; }
        snprintf(expected, sizeof expected, "language_%s", game_names[g]);
        if (!strcmp(name, expected)) {
            for (int l = 0; l < ORACLES_SETTINGS_LANGUAGES; l++) if (!strcmp(word, oracles_settings_language_names[l])) s->language[g] = l;
            return 1;
        }
        snprintf(expected, sizeof expected, "mods_%s", game_names[g]);
        if (!strcmp(name, expected)) {
            char names[ORACLES_SETTINGS_MODS_MAX][ORACLES_SETTINGS_MOD_NAME];
            join_mods(s->mods[g], names, parse_mods(word, names));
            return 1;
        }
        snprintf(expected, sizeof expected, "cheats_%s", game_names[g]);
        if (!strcmp(name, expected)) { s->cheats[g] = cheats_value(name, value, word); return 1; }
        snprintf(expected, sizeof expected, "item_hotkeys_%s", game_names[g]);
        if (!strcmp(name, expected)) {
            if (!strcmp(word, "off") || !strcmp(word, "use") || !strcmp(word, "equip")) s->item_hotkeys[g] = oracles_settings_hotkeys_mode(word);
            return 1;
        }
    }
    for (unsigned g = 0; g < ORACLES_SETTINGS_SHOP_GAMES; g++) {
        char expected[32];
        snprintf(expected, sizeof expected, "advance_shop_%s", shop_names[g]);
        if (strcmp(name, expected)) continue;
        if (!strcmp(word, "on") || !strcmp(word, "off")) s->advance_shop[g] = !strcmp(word, "on");
        return 1;
    }
    if (!strcmp(name, "item_hotkeys_combined")) {
        if (!strcmp(word, "off") || !strcmp(word, "use") || !strcmp(word, "equip")) s->item_hotkeys[ORACLES_HOTKEY_GAME_COMBINED] = oracles_settings_hotkeys_mode(word);
        return 1;
    }
    for (unsigned f = 0; f < ORACLES_HOME_FAN_GAMES; f++) {
        char expected[32];
        snprintf(expected, sizeof expected, "patch_%s", oracles_home_fan_games[f].key);
        if (!strcmp(name, expected)) { oracles_settings_path_read(s->exe_dir, value, s->patch[f], sizeof s->patch[f]); return 1; }
        snprintf(expected, sizeof expected, "language_%s", oracles_home_fan_games[f].key);
        if (!oracles_home_fan_games[f].joined && !strcmp(name, expected)) {
            for (int l = 0; l < ORACLES_SETTINGS_EUROPEAN_LANGUAGES; l++) if (!strcmp(word, oracles_settings_language_names[l])) s->fan_language[f] = l;
            return 1;
        }
        snprintf(expected, sizeof expected, "cheats_%s", oracles_home_fan_games[f].key);
        if (!strcmp(name, expected)) { s->fan_cheats[f] = cheats_value(name, value, word); return 1; }
    }
    if (!strcmp(name, "window_scale")) {
        if (!strcmp(word, "full")) s->window_scale = 0;
        else if (!strcmp(word, "2") || !strcmp(word, "3") || !strcmp(word, "4")) s->window_scale = atoi(word);
        return 1;
    }
    if (!strcmp(name, "scaling")) {
        if (!strcmp(word, "sharp") || !strcmp(word, "fill")) s->scaling_fill = !strcmp(word, "fill");
        return 1;
    }
    if (!strcmp(name, "filter")) {
        s->filter = oracles_settings_filter_index(word);   /* unknown: off */
        return 1;
    }
    if (!strcmp(name, "screen_margin")) {
        s->screen_margin = ORACLES_SCREEN_MARGIN_OFF;   /* unknown: off, the whole screen */
        for (int m = 0; m < ORACLES_SCREEN_MARGINS; m++) if (!strcmp(word, oracles_screen_margin_names[m])) s->screen_margin = m;
        return 1;
    }
    if (!strcmp(name, "quality_hint")) {
        for (int q = 0; q <= ORACLES_QUALITY_CUSTOM; q++) if (!strcmp(word, oracles_settings_quality_names[q])) s->quality_hint = q;
        return 1;
    }
    if (strcmp(name, "launcher_window") != 0) return 0;
    int width = 0, height = 0;
    if (sscanf(word, "%dx%d", &width, &height) == 2 && width > 0 && height > 0) { s->launcher_width = width; s->launcher_height = height; }
    return 1;
}

OraclesHotkeysMode oracles_settings_hotkeys_mode(const char *text)
{
    if (text && !strcmp(text, "use")) return ORACLES_HOTKEYS_USE;
    if (text && !strcmp(text, "equip")) return ORACLES_HOTKEYS_EQUIP;
    return ORACLES_HOTKEYS_OFF;
}

/* `prefix<suffix>=value`: 1 when the line was that name.  An empty value is a key or a button left without one
 * (Controls gives a key taken by another cell away); a name SDL does not know is the backend's to report. */
static int load_name(const char *name, const char *value, const char *prefix, const char *suffix, char *out)
{
    char expected[ORACLES_SETTINGS_NAME_LENGTH * 2];
    snprintf(expected, sizeof expected, "%s%s", prefix, suffix);
    if (strcmp(name, expected) != 0) return 0;
    copy_name(out, value);
    return 1;
}

/* `text` without the spaces and tabs at its ends, in place. */
static char *trim(char *text)
{
    while (*text == ' ' || *text == '\t') text++;
    size_t length = strlen(text);
    while (length && (text[length - 1] == ' ' || text[length - 1] == '\t')) text[--length] = 0;
    return text;
}

static void lower(char *text)
{
    for (; *text; text++) if (*text >= 'A' && *text <= 'Z') *text = (char)(*text - 'A' + 'a');
}

/* A line whose key this version does not know, kept as it was after the known key `after`. */
static void keep_unknown(oracles_settings *s, const char *after, const char *line)
{
    size_t used = strlen(s->unknown), lines = 0;
    for (const char *p = s->unknown; *p; p++) lines += *p == '\n';
    const size_t length = strlen(after) + strlen(line) + 2;
    if (lines >= ORACLES_SETTINGS_UNKNOWN_LINES || used + length >= sizeof s->unknown) {
        fprintf(stderr, "oracles: settings.txt: too many keys this version does not know; %s is dropped\n", line);
        return;
    }
    snprintf(s->unknown + used, sizeof s->unknown - used, "%s\t%s\n", after, line);
}

static int same_key_name(const char *a, const char *b)
{
    if (!a[0] || !b[0]) return 0;
    for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    return *a == *b;
}

/* A file of a version before the turbo, its key or its button not named in it: Tab or the right stick's click where
 * another action already has it (the game's buttons, an item hotkey's slot or bind key, the menu's button, as the player
 * set them) is left to that action, the turbo without one; Controls gives it one. */
static void turbo_defaults_free(oracles_settings *s, unsigned read)
{
    int taken = 0;
    for (unsigned i = 0; i < ORACLES_BINDINGS; i++) taken |= same_key_name(s->key_names[i], s->turbo_key);
    for (unsigned i = 0; i < ORACLES_HOTKEY_SLOTS; i++) taken |= same_key_name(s->hotkey_key_names[i], s->turbo_key);
    taken |= same_key_name(s->hotkey_bind_b, s->turbo_key) || same_key_name(s->hotkey_bind_a, s->turbo_key);
    if (!(read & 1u) && taken) s->turbo_key[0] = 0;
    taken = same_key_name(s->menu_pad, s->turbo_pad);
    for (unsigned i = 0; i < 4u; i++) taken |= same_key_name(s->pad_names[i], s->turbo_pad);
    for (unsigned i = 0; i < ORACLES_HOTKEY_SLOTS; i++) taken |= same_key_name(s->hotkey_pad_names[i], s->turbo_pad);
    if (!(read & 2u) && taken) s->turbo_pad[0] = 0;
}

void oracles_settings_load(oracles_settings *s)
{
    if (!s->path[0]) return;
    FILE *f = fopen(s->path, "r");
    if (!f) { s->first_run = 1; return; }
    s->unknown[0] = 0;
    char line[LINE_LENGTH], kept[LINE_LENGTH], trimmed[LINE_LENGTH], word[LINE_LENGTH], after[64] = "";
    unsigned turbo_read = 0;   /* key_turbo= (1) and pad_turbo= (2) read */
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *equals = strchr(line, '=');
        if (!equals || line[strspn(line, " \t")] == '#') continue;
        snprintf(kept, sizeof kept, "%s", line);
        *equals = 0;
        char *name = trim(line);
        lower(name);
        snprintf(trimmed, sizeof trimmed, "%s", equals + 1);
        const char *value = trim(trimmed);
        snprintf(word, sizeof word, "%s", value);
        lower(word);
        int known = 1;
        if (!strcmp(name, "colour_correction")) s->colour_correction = atoi(word) != 0;
        else if (!strcmp(name, "vsync")) { if (!strcmp(word, "on") || !strcmp(word, "off") || !strcmp(word, "auto")) snprintf(s->vsync, sizeof s->vsync, "%.4s", word); }
        else if (!strcmp(name, "camera")) s->camera = atoi(word) == 1 ? 1 : 2;
        else if (!strcmp(name, "link_phase")) s->link_phase = atoi(word) != 0;
        else if (!strcmp(name, "achievements")) s->achievements = !strcmp(word, "on");
#ifdef ORACLES_RETROACHIEVEMENTS
        else if (!strcmp(name, "achievements_sound")) s->achievements_sound = strcmp(word, "off") != 0;
#endif
        else if (!strcmp(name, "subpixel_camera")) s->subpixel_camera = atoi(word) != 0;   /* set either way */
        else if (load_launcher(s, name, value, word)) {}
        else if (load_name(name, value, "key_hotkey_bind_", "b", s->hotkey_bind_b) || load_name(name, value, "key_hotkey_bind_", "a", s->hotkey_bind_a)) {}
        else if (load_name(name, value, "key_", "turbo", s->turbo_key)) turbo_read |= 1;
        else if (load_name(name, value, "pad_", "turbo", s->turbo_pad)) turbo_read |= 2;
        else {
            unsigned game = 0, n = 0;
            OraclesHotkeySlot slot;
            known = 0;
            if (oracles_hotkey_line_parse(name, value, &game, &n, &slot)) { s->hotkeys[game][n] = slot; known = 1; }
            for (unsigned i = 0; !known && i < ORACLES_BINDINGS; i++) known = load_name(name, value, "key_", oracles_sdl_binding_names[i], s->key_names[i]);
            for (unsigned i = 0; !known && i < 4; i++) known = load_name(name, value, "pad_", pad_setting_names[i], s->pad_names[i]);
            if (!known) known = load_name(name, value, "menu_", "pad", s->menu_pad);
            for (unsigned i = 0; !known && i < ORACLES_HOTKEY_SLOTS; i++) {
                const char digit[2] = { (char)('1' + i), 0 };
                known = load_name(name, value, "key_hotkey", digit, s->hotkey_key_names[i]) || load_name(name, value, "pad_hotkey", digit, s->hotkey_pad_names[i]);
            }
        }
        if (known) snprintf(after, sizeof after, "%s", name);
        else keep_unknown(s, after, kept);
    }
    fclose(f);
    turbo_defaults_free(s, turbo_read);
    /* Shown was the default of a file written without unvisited_rooms_default=: read as the default it now is. */
    if (s->unvisited_old_shown == 1) s->unvisited_hidden = 2;
    s->unvisited_old_shown = 0;
}

/* settings.txt as it is written: after each key's line, the unknown lines read after that key (oracles_settings.unknown). */
typedef struct writer {
    FILE *f;
    const oracles_settings *s;
    unsigned char placed[ORACLES_SETTINGS_UNKNOWN_LINES];
} writer;

/* The unknown lines kept after the key `name` (`length` characters; "" for the file's start), not yet written; NULL: all
 * of them that are left, at the file's end. */
static void place(writer *w, const char *name, size_t length)
{
    unsigned index = 0;
    for (const char *entry = w->s->unknown; *entry && index < ORACLES_SETTINGS_UNKNOWN_LINES; index++) {
        const size_t end = strcspn(entry, "\n"), tab = strcspn(entry, "\t");
        if (tab < end && !w->placed[index] && (!name || (tab == length && !strncmp(entry, name, length)))) {
            fprintf(w->f, "%.*s\n", (int)(end - tab - 1), entry + tab + 1);
            w->placed[index] = 1;
        }
        entry += end + (entry[end] == '\n');
    }
}

static void put(writer *w, const char *format, ...)
{
    char text[LINE_LENGTH * 2];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    for (const char *line = text; *line;) {
        const size_t length = strcspn(line, "\n");
        fprintf(w->f, "%.*s\n", (int)length, line);
        const char *equals = memchr(line, '=', length);
        if (line[0] != '#' && equals) place(w, line, (size_t)(equals - line));
        line += length + (line[length] == '\n');
    }
}

static void put_tip(writer *w, const char *name, int count)
{
    if (count < 0) put(w, "%s=off\n", name);
    else put(w, "%s=%d\n", name, count);
}

/* A folder's path as written: relative to the executable's folder in the portable mode, that folder itself ".". */
static const char *written_folder(const oracles_settings *s, const char *folder, char *out, size_t capacity)
{
    if (!folder[0] || !s->paths_relative || !s->exe_dir[0]) { snprintf(out, capacity, "%s", folder); return out; }
    /* A file in it, its name then dropped: the folder below the executable's, or the executable's own. */
    char inside[ORACLES_SETTINGS_PATH_LENGTH + 4];
    const size_t length = strlen(folder);
    const int separated = folder[length - 1] == '/' || folder[length - 1] == '\\';
    snprintf(inside, sizeof inside, "%s%sx", folder, separated ? "" : (strchr(s->exe_dir, '\\') ? "\\" : "/"));
    char written[ORACLES_SETTINGS_PATH_LENGTH + 4];
    oracles_settings_path_written(s->exe_dir, inside, written, sizeof written);
    if (!strcmp(written, inside)) { snprintf(out, capacity, "%s", folder); return out; }
    const size_t kept = strlen(written) - 1u;   /* without the "x" */
    if (kept == 0u) snprintf(out, capacity, ".");
    else snprintf(out, capacity, "%.*s", (int)(kept - 1u), written);   /* without its separator */
    return out;
}

/* A ROM's or a patch's path as written: relative to the executable's folder in the portable mode. */
static const char *written_path(const oracles_settings *s, const char *path, char *out, size_t capacity)
{
    oracles_settings_path_written(s->paths_relative ? s->exe_dir : "", path, out, capacity);
    return out;
}

/* Whether settings.txt was not written last time: 0 written, 1 not and not said on the home screen yet, 2 said. */
static SDL_AtomicInt unwritten;

static int store_failed(const oracles_settings *s, const char *reason)
{
    if (SDL_CompareAndSwapAtomicInt(&unwritten, 0, 1))
        fprintf(stderr, "oracles: %s cannot be written (%s): the settings changed from now on are lost when the game closes\n", s->path, reason);
    return 0;
}

int oracles_settings_unwritten(char *message, size_t capacity)
{
    if (!SDL_CompareAndSwapAtomicInt(&unwritten, 1, 2)) return 0;
    if (capacity) snprintf(message, capacity, "Settings cannot be saved: settings.txt cannot be written. Changes last until you quit.");
    return 1;
}

int oracles_settings_store(const oracles_settings *s)
{
    if (!s->path[0]) return 0;
    /* Through a temporary file, as the SRAM: a write cut short (a full disk, the machine stopping) leaves the settings
     * as they were rather than half a file. */
    char temporary[sizeof s->path + 8];
    snprintf(temporary, sizeof temporary, "%s.tmp", s->path);
    FILE *f = fopen(temporary, "w");
    if (!f) return store_failed(s, strerror(errno));
    writer w = { f, s, { 0 } };
    put(&w, "# The Oracles Project settings. Key names are SDL key names (Right, X, Return, Space, F1...);\n"
               "# pad names are SDL game controller buttons (a, b, x, y, back, start, leftshoulder...); an empty name is none.\n");
    place(&w, "", 0);
    put(&w, "colour_correction=%d\n", s->colour_correction ? 1 : 0);
    put(&w, "vsync=%s\n", s->vsync);
    put(&w, "camera=%d\n", s->camera);
    if (s->link_phase) put(&w, "link_phase=1\n");
    if (s->achievements) put(&w, "achievements=on\n");
#ifdef ORACLES_RETROACHIEVEMENTS
    if (!s->achievements_sound) put(&w, "achievements_sound=off\n");
#endif
    if (s->subpixel_camera >= 0) put(&w, "subpixel_camera=%d\n", s->subpixel_camera != 0);
    put(&w, "# The home screen: each game's ROM (Cartridge's Choose ROM, or a file dropped on the window) and its item hotkeys\n"
               "# (off|use, Controls' Off or On, for the games the home screen starts; equip as --item-hotkeys=equip), and the\n"
               "# launcher window's size.\n");
    static const char *const hotkey_names[3] = { "off", "use", "equip" };
    char kept[ORACLES_SETTINGS_PATH_LENGTH];
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) put(&w, "rom_%s=%s\n", game_names[g], written_path(s, s->rom[g], kept, sizeof kept));
    put(&w, "# Each fan game's BPS patch (Cartridge's Choose patch), applied to its Oracle's ROM: Gifts of Kinomi's to\n"
               "# rom_ages, Moonrise Regalia's to rom_ages, Temple of Seasons' to rom_seasons; Oracles Combined's to eu_rom_ages\n"
               "# and eu_rom_seasons joined.\n");
    for (unsigned g = 0; g < ORACLES_HOME_FAN_GAMES; g++) put(&w, "patch_%s=%s\n", oracles_home_fan_games[g].key, written_path(s, s->patch[g], kept, sizeof kept));
    put(&w, "# Each Oracle's European ROM (Cartridge's European ROM), whose English and official translations it plays in, its\n"
               "# Japanese ROM, whose Japanese it plays in, its Polish ROM or Kaxus's patch, whose Polish it plays in, its\n"
               "# Brazilian Portuguese ROM or Kl3b1nh0's patch, whose Brazilian Portuguese it plays in, its simplified and\n"
               "# traditional Chinese ROM or the Chinese fan translation's patch, applied to its Japanese ROM, whose Chinese it plays\n"
               "# in, its Korean ROM or Herrero and team's patch, whose Korean it plays in, and its language: en (English (US), the\n"
               "# US ROM's own), en-eu (English (EU), the European ROM's), fr, de, it or es, which need the European ROM, ja, which\n"
               "# needs the Japanese ROM, pl, pt-br, zh-cn, zh-tw or ko, which need that translation's ROM or patch (zh-cn and\n"
               "# zh-tw's patch the Japanese ROM too).\n");
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) put(&w, "eu_rom_%s=%s\n", game_names[g], written_path(s, s->eu_rom[g], kept, sizeof kept));
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) put(&w, "jp_rom_%s=%s\n", game_names[g], written_path(s, s->jp_rom[g], kept, sizeof kept));
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) put(&w, "pl_rom_%s=%s\n", game_names[g], written_path(s, s->pl_rom[g], kept, sizeof kept));
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) put(&w, "pt_br_rom_%s=%s\n", game_names[g], written_path(s, s->pt_br_rom[g], kept, sizeof kept));
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) put(&w, "zh_cn_rom_%s=%s\n", game_names[g], written_path(s, s->zh_cn_rom[g], kept, sizeof kept));
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) put(&w, "zh_tw_rom_%s=%s\n", game_names[g], written_path(s, s->zh_tw_rom[g], kept, sizeof kept));
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) put(&w, "ko_rom_%s=%s\n", game_names[g], written_path(s, s->ko_rom[g], kept, sizeof kept));
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++)
        put(&w, "language_%s=%s\n", game_names[g],
                oracles_settings_language_names[s->language[g] > 0 && s->language[g] < ORACLES_SETTINGS_LANGUAGES ? s->language[g] : 0]);
    put(&w, "# Each fan game's language: its texts that are its Oracle's in the translation of its Oracle's European ROM, its\n"
               "# own in English; en, en-eu, fr, de, it or es.  Oracles Combined's is its patch's.\n");
    for (unsigned g = 0; g < ORACLES_HOME_FAN_GAMES; g++)
        if (!oracles_home_fan_games[g].joined)
            put(&w, "language_%s=%s\n", oracles_home_fan_games[g].key,
                    oracles_settings_language_names[s->fan_language[g] > 0 && s->fan_language[g] < ORACLES_SETTINGS_EUROPEAN_LANGUAGES ? s->fan_language[g] : 0]);
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) put(&w, "item_hotkeys_%s=%s\n", game_names[g], hotkey_names[s->item_hotkeys[g]]);
    put(&w, "item_hotkeys_combined=%s\n", hotkey_names[s->item_hotkeys[ORACLES_HOTKEY_GAME_COMBINED]]);
    put(&w, "# Each game's active mods (its Mods page), the names of their folders in the mods folder beside this file.\n");
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) put(&w, "mods_%s=%s\n", game_names[g], s->mods[g]);
    put(&w, "# Each game's cheats, in both profiles: no-damage (Link loses no heart), ammo (seeds, bombs and Bombchus are not\n"
               "# used up) and rupees (buying costs nothing; a mod's prices still apply), separated by commas; empty for none.\n");
    for (unsigned g = 0; g < ORACLES_SETTINGS_GAMES; g++) {
        char names[64];
        put(&w, "cheats_%s=%s\n", game_names[g], oracles_cheats_format(s->cheats[g], NULL, names, sizeof names));
    }
    put(&w, "# Each fan game's own cheats, not its Oracle's.\n");
    for (unsigned g = 0; g < ORACLES_HOME_FAN_GAMES; g++) {
        char names[64];
        put(&w, "cheats_%s=%s\n", oracles_home_fan_games[g].key, oracles_cheats_format(s->fan_cheats[g], NULL, names, sizeof names));
    }
    put(&w, "# Each game's Advance Shop (its Cartridge), off|on: the shop the game keeps for the Game Boy Advance opened from\n"
               "# power on, the Game Boy Color's colours kept.\n");
    for (unsigned g = 0; g < ORACLES_SETTINGS_SHOP_GAMES; g++) put(&w, "advance_shop_%s=%s\n", shop_names[g], s->advance_shop[g] ? "on" : "off");
    put(&w, "# Display, for the games the home screen starts: the profile (faithful or enhanced), the view in enhanced (near,\n"
               "# medium or far, how much of the world it shows, in the screen's shape), the continuous transitions (off|on, in\n"
               "# enhanced only), and the window, 2, 3 or 4 times its surface or full (the screen); enhanced, far, on and full at\n"
               "# the first opening.\n");
    put(&w, "profile=%s\n", profile_names[s->profile]);
    put(&w, "view=%s\n", view_names[s->view >= 0 && s->view < 3 ? s->view : 2]);
    put(&w, "# The core the games run on: sameboy (Accurate, the reference) or mgba (Fast, lighter, for small devices);\n"
               "# a savestate loads only on the core it was taken on.  Without a core= line, the application's default (%s).\n",
            oracles_settings_core_names[oracles_settings_core(s)]);
    if (s->core == ORACLES_CORE_SAMEBOY || s->core == ORACLES_CORE_MGBA) put(&w, "core=%s\n", oracles_settings_core_names[s->core]);
    put(&w, "# The sound on sameboy: clean (without the pops the console makes when a game turns a sound off and on between\n"
               "# two notes) or console (with them, as the Game Boy Color plays); mgba has no such pops either way.  Without a\n"
               "# sound= line, clean.\n");
    if (s->sound_console == 0 || s->sound_console == 1) put(&w, "sound=%s\n", s->sound_console ? "console" : "clean");
    put(&w, "# The songs of soundtrack/ages and soundtrack/seasons, beside this file, in place of the game's (mus_overworld.mp3,\n"
               "# ...): on or off, as Display's Music and F4 in a game set it.\n");
    put(&w, "soundtrack=%s\n", s->soundtrack ? "on" : "off");
    put(&w, "# The game's menus, its map and its cutscenes in Enhanced: large (at their own largest whole scale, as Faithful\n"
               "# shows them) or view (framed at the view's scale).\n");
    put(&w, "menus=%s\n", s->menus_large ? "large" : "view");
    put(&w, "# The status bar in Enhanced: original (as the game draws it, dark beside it), full (across the whole view,\n"
               "# beside it its own background, which follows the game's colours) or wide (on that background, the hearts\n"
               "# and the money at the left corner, the items at the right).\n");
    put(&w, "hud=%s\n", oracles_settings_hud_names[s->hud >= 0 && s->hud < ORACLES_SETTINGS_HUDS ? s->hud : 1]);
    if (s->hud_panel) put(&w, "hud_panel=neutral\n");
    if (s->hud_layout) put(&w, "hud_layout=abxy\n");
    if (s->hud_opacity == 60 || s->hud_opacity == 100) put(&w, "hud_opacity=%d\n", s->hud_opacity);
    if (s->hud_size == ORACLES_FLOATING_SMALL || s->hud_size == ORACLES_FLOATING_MEDIUM)
        put(&w, "hud_size=%s\n", s->hud_size == ORACLES_FLOATING_SMALL ? "small" : "medium");
    if (s->hud_corner) put(&w, "hud_corner=right\n");
    put(&w, "# The view's shape: auto (the screen's, nearer 4:3 or 16:9), 16:9 or 4:3, whatever the screen.\n");
    put(&w, "aspect=%s\n", oracles_settings_aspect_names[s->aspect >= 0 && s->aspect < 3 ? s->aspect : 0]);
    put(&w, "# The far view: screen (fitted to a screen its size fills badly, 426x320 on 1280x960 and 412x360 on 1240x1080,\n"
               "# three times, with aspect=auto) or fixed (480x270 or 480x360, whatever the screen).\n");
    put(&w, "far=%s\n", s->far_fixed ? "fixed" : "screen");
    put(&w, "# The rooms around Link in enhanced: dungeons (in a dungeon, the room he is in alone, as in the game; every room\n"
               "# shown elsewhere), hidden (the same in a dungeon; elsewhere the rooms he has never entered kept dark until he\n"
               "# enters them, as on the game's map), visited (those kept dark everywhere, dungeons included, as the dungeon's\n"
               "# map fills in) or shown (every room).  unvisited_rooms_default= names the default the file was written under:\n"
               "# without it, shown, the default before, reads as dungeons.\n");
    put(&w, "unvisited_rooms=%s\n", s->unvisited_hidden == 3 ? "visited" : s->unvisited_hidden == 2 ? "dungeons" : s->unvisited_hidden == 1 ? "hidden" : "shown");
    put(&w, "unvisited_rooms_default=dungeons\n");
    put(&w, "# The screen in play marked in enhanced, to see where the next scroll starts: off, dim (the rooms around it\n"
               "# dimmed) or outline (a faint line just outside it).\n");
    put(&w, "screen_edge=%s\n", s->screen_edge == 1 ? "dim" : s->screen_edge == 2 ? "outline" : "off");
    put(&w, "# The ghosts that prepare the rooms around in Enhanced, each on its own processor core: auto (two on a device of\n"
               "# four processor threads or more), 1 or 2. Two fill the view faster after a warp or a load.\n");
    if (s->ghosts == 1 || s->ghosts == 2) put(&w, "ghosts=%d\n", s->ghosts); else put(&w, "ghosts=auto\n");
    if (s->quality_hint >= 0 && s->quality_hint <= ORACLES_QUALITY_CUSTOM) {
        put(&w, "# The quality a game that ran slowly was last suggested to leave: the suggestion is made once a quality, until\n"
                   "# the view, the core or the ghosts change.\n");
        put(&w, "quality_hint=%s\n", oracles_settings_quality_names[s->quality_hint]);
    }
    put(&w, "transitions=%s\n", s->transitions ? "on" : "off");
    put(&w, "# Swimming: off (a stroke for each tap, of A with the flippers, of a direction with Ages' mermaid suit, as the\n"
               "# game plays) or on (a direction held swims as the best tapping does, A held too with the flippers), in both profiles.\n");
    put(&w, "swim_hold=%s\n", s->swim_hold ? "on" : "off");
    put(&w, "# The text box: classic (the game's fixed width) or compact (its lines in the font's own widths, at the game's\n"
               "# pace), in enhanced on Ages, Seasons and the fan games; from the home screen only, the pause showing it greyed.\n");
    put(&w, "text=%s\n", s->compact_text ? "compact" : "classic");
    put(&w, "# The text box: standard (the game's) or wide (192 pixels of text, drawn by the port, the texts laid out again\n"
               "# for it, classic or compact), in enhanced on Ages, Seasons and the fan games; from the home screen only, the\n"
               "# pause showing it greyed.\n");
    put(&w, "text_box=%s\n", s->text_box_wide ? "wide" : "standard");
    put(&w, "# The text box's size: normal, large (three halves, in whole screen pixels) or xlarge (twice as large), where the\n"
               "# view holds it, else the next size down, in enhanced; at once, from the pause too.\n");
    put(&w, "text_size=%s\n", text_size_names[s->text_size >= 0 && s->text_size < 3 ? s->text_size : 0]);
    put(&w, "# The text's speed: classic (letter by letter, at the speed chosen on the file screen) or instant (each line\n"
               "# whole; A still turns the page), in both profiles; from the pause too, when the game resumes.\n");
    put(&w, "text_speed=%s\n", s->text_instant ? "instant" : "classic");
    if (s->window_scale) put(&w, "window_scale=%d\n", s->window_scale); else put(&w, "window_scale=full\n");
    put(&w, "# The game in fullscreen: sharp (its largest whole scale, every pixel exact) or fill (the whole screen in its\n"
               "# proportions, sampled for pixel art); a window keeps its whole scales.\n");
    put(&w, "scaling=%s\n", s->scaling_fill ? "fill" : "sharp");
    put(&w, "# Display's Filter, the game's picture drawn through it: off, scanlines, crt, lcd, smooth (bilinear), xbr, hq2x\n"
               "# or omniscale; smooth draws with the usual renderer, the others with the GPU renderer (Vulkan, or Metal on macOS).\n");
    put(&w, "filter=%s\n", oracles_settings_filter_names[s->filter >= 0 && s->filter < 8 ? s->filter : 0]);
    put(&w, "# The band of the screen the game and the launcher keep to: off (the whole screen), auto (clear of a notch or a\n"
               "# curved edge Android reports above or below), small or large (24 or 48 dp clear at the top and at the bottom,\n"
               "# for a screen whose edges hide part of the picture, auto's too where it is larger).\n");
    put(&w, "screen_margin=%s\n", oracles_screen_margin_names[s->screen_margin >= 0 && s->screen_margin < ORACLES_SCREEN_MARGINS ? s->screen_margin : 0]);
    put(&w, "# The game's flashes: original (as the game draws them) or soft (the picture brightens and darkens more slowly,\n"
               "# and flashes less often, as the screen shows it; the game itself is unchanged), in both profiles; at the next Play.\n");
    put(&w, "flashes=%s\n", s->flashes ? "soft" : "original");
    put(&w, "# The touch controls on Android: on (a short vibration as a finger presses a button or adds a direction on the\n"
               "# d-pad, when the system's touch feedback is on) or off (none).\n");
    put(&w, "touch_vibration=%s\n", s->touch_vibration ? "on" : "off");
    put(&w, "# The update check: on (when the home screen opens, one anonymous request to GitHub for the latest release, which\n"
               "# the home screen names when it is newer; nothing is sent but the request) or off (no request).\n");
    put(&w, "update_check=%s\n", s->update_check ? "on" : "off");
    put(&w, "# A game's window losing the focus (another window chosen, Alt-Tab), on Windows, macOS and Linux: on (the game opens\n"
               "# its pause menu) or off (it keeps playing).\n");
    put(&w, "pause_unfocused=%s\n", s->pause_unfocused ? "on" : "off");
    put(&w, "# The folder of every game's save and savestates (Settings' Saves folder), under the names they have beside the\n"
               "# ROM; empty: each beside its ROM, a fan game's beside its patch.\n");
    put(&w, "saves_folder=%s\n", written_folder(s, s->saves_folder, kept, sizeof kept));
    put(&w, "launcher_window=%dx%d\n", s->launcher_width, s->launcher_height);
    for (unsigned i = 0; i < ORACLES_BINDINGS; i++) put(&w, "key_%s=%s\n", oracles_sdl_binding_names[i], s->key_names[i]);
    for (unsigned i = 0; i < 4; i++) put(&w, "pad_%s=%s\n", pad_setting_names[i], s->pad_names[i]);
    put(&w, "# The controller's Escape in a game, the pause menu, as Guide is too: a button, or lefttrigger or righttrigger;\n"
               "# one the game's buttons or the item hotkeys have stays theirs; empty: Guide alone.\n");
    put(&w, "menu_pad=%s\n", s->menu_pad);
    put(&w, "# The reminder over each game started that names the key opening the menu: the games it was shown over (0 to 9),\n"
               "# or off once the menu was opened by its key; Controls' Reset to defaults brings it back.\n");
    put_tip(&w, "menu_tip", s->menu_tip);
    put(&w, "# The line under the pause menu of Ages, Seasons or Oracles Combined while their item hotkeys are off: the pause menus it was shown\n"
               "# in (0 to 2), or off once they were turned on; Reset to defaults brings it back.\n");
    put_tip(&w, "hotkeys_tip", s->hotkeys_tip);
    put(&w, "# Item hotkeys (--item-hotkeys=use|equip, for the run that asks): a key per slot; held with the bind keys it takes the item of B or of A,\n"
               "# and in the inventory it takes the item under the cursor. A slot is <b|a>:<item>:<variant or -->, in the ROM's own identifiers.\n");
    for (unsigned i = 0; i < ORACLES_HOTKEY_SLOTS; i++) put(&w, "key_hotkey%u=%s\n", i + 1u, s->hotkey_key_names[i]);
    put(&w, "key_hotkey_bind_b=%s\nkey_hotkey_bind_a=%s\n", s->hotkey_bind_b, s->hotkey_bind_a);
    for (unsigned i = 0; i < ORACLES_HOTKEY_SLOTS; i++) put(&w, "pad_hotkey%u=%s\n", i + 1u, s->hotkey_pad_names[i]);
    put(&w, "# The turbo, the game at twice or four times its speed, in every game: its key and its controller's button, or\n"
               "# lefttrigger or righttrigger (empty: none), hold (while held) or toggle (one press on, one off), and its speed, 2 or 4.\n");
    put(&w, "key_turbo=%s\npad_turbo=%s\nturbo=%s\nturbo_speed=%u\n", s->turbo_key, s->turbo_pad, s->turbo_toggle ? "toggle" : "hold",
        s->turbo_speed == 4u ? 4u : 2u);
    for (unsigned game = 0; game < ORACLES_HOTKEY_GAMES; game++)
        for (unsigned i = 0; i < ORACLES_HOTKEY_SLOTS; i++) {
            char line[64];
            /* The item's name above its line, from the generated tables; an identifier they do not know (a modified ROM) stays bare. */
            const OraclesHotkeySlot *slot = &s->hotkeys[game][i];
            const OraclesGuestTables *tables = oracles_settings_hotkey_tables(game);
            if (slot->set && slot->item < ORACLES_GUEST_ITEM_LABELS && tables->item_names[slot->item] && tables->item_names[slot->item][0])
                put(&w, "# %s\n", tables->item_names[slot->item]);
            if (oracles_hotkey_line_format(line, sizeof line, game, i, slot)) put(&w, "%s\n", line);
        }
    place(&w, NULL, 0);
    const int written = !ferror(f) && fflush(f) == 0;
    if (fclose(f) != 0 || !written) { remove(temporary); return store_failed(s, "its temporary file cannot be written"); }
    /* Renamed over settings.txt in one step, which is never missing meanwhile: SDL replaces the file on Windows too
     * (MoveFileEx), where rename does not. */
    if (SDL_RenamePath(temporary, s->path)) {
        if (SDL_SetAtomicInt(&unwritten, 0)) fprintf(stderr, "oracles: %s written again\n", s->path);
        return 1;
    }
    char reason[256];
    snprintf(reason, sizeof reason, "%s", SDL_GetError());
    remove(temporary);
    return store_failed(s, reason);
}
