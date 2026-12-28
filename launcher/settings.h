/* What the launcher remembers from one run to the next, in settings.txt under
 * the per-user settings directory: the display choices, the keys and the
 * controller buttons, the item hotkeys, and for the home screen
 * each game's ROM, European ROM and language, item hotkeys' mode and active mods, Display's profile,
 * transitions and window, and the launcher window's size. */
#ifndef ORACLES_LAUNCHER_SETTINGS_H
#define ORACLES_LAUNCHER_SETTINGS_H

#include "backends.h"
#include "hotkey_lines.h"
#include "item_hotkeys.h"
#include "portable.h"
#include "touch_controls.h"
#include "ui_controls_nav.h"

#include <stdint.h>

#define ORACLES_SETTINGS_NAME_LENGTH 32
#define ORACLES_SETTINGS_PATH_LENGTH 4096
/* The mods a game plays together (ORACLES_MOD_SET_MAX), and a mod's name: its folder's, a-z, 0-9, - and _. */
#define ORACLES_SETTINGS_MODS_MAX 8
#define ORACLES_SETTINGS_MOD_NAME 64
#define ORACLES_SETTINGS_MODS_LENGTH (ORACLES_SETTINGS_MODS_MAX * ORACLES_SETTINGS_MOD_NAME)
/* The unknown keys kept, at most this many bytes and lines (oracles_settings.unknown). */
#define ORACLES_SETTINGS_UNKNOWN_LENGTH 16384
#define ORACLES_SETTINGS_UNKNOWN_LINES 128
/* The games Cartridge's Advance Shop is kept for: Ages, Seasons (ORACLES_SETTINGS_AGES, _SEASONS), then Oracles Combined. */
#define ORACLES_SETTINGS_SHOP_GAMES 3
#define ORACLES_SETTINGS_SHOP_COMBINED 2

/* The games of the home screen's entries, in settings.txt's order. */
typedef enum OraclesSettingsGame {
    ORACLES_SETTINGS_AGES,
    ORACLES_SETTINGS_SEASONS,
    ORACLES_SETTINGS_GAMES
} OraclesSettingsGame;

/* The Enhanced view's shape: the screen's, nearer 4:3 or 16:9 (auto), or the one named whatever the screen. */
typedef enum OraclesAspect {
    ORACLES_ASPECT_AUTO,
    ORACLES_ASPECT_16_9,
    ORACLES_ASPECT_4_3
} OraclesAspect;
/* Their names in settings.txt and on the command line: "auto", "16:9", "4:3". */
extern const char *const oracles_settings_aspect_names[3];
extern const char *const oracles_settings_filter_names[8];   /* filter=, by the value of oracles_settings.filter */
int oracles_settings_filter_index(const char *name);          /* its index, 0 (off) for a name it does not have */
#define ORACLES_SETTINGS_HUDS 4
extern const char *const oracles_settings_hud_names[ORACLES_SETTINGS_HUDS];   /* hud=, by the value of oracles_settings.hud */
/* The cores' names in settings.txt and on the command line, by OraclesCoreKind: "sameboy", "mgba". */
extern const char *const oracles_settings_core_names[2];

/* Display's Quality: a profile sets at once what weighs on the device, the view's level, the core and the neighbour
 * workers; Custom when the three match none.  Low: near, Fast, auto; Medium: medium, Fast, auto; High: far, Fast,
 * auto; Max: far, Accurate, two. */
typedef enum OraclesQuality {
    ORACLES_QUALITY_LOW,
    ORACLES_QUALITY_MEDIUM,
    ORACLES_QUALITY_HIGH,
    ORACLES_QUALITY_MAX,
    ORACLES_QUALITY_CUSTOM
} OraclesQuality;
#define ORACLES_QUALITIES 4   /* the profiles, Custom left out */
/* Their names in settings.txt: "low", "medium", "high", "max", "custom". */
extern const char *const oracles_settings_quality_names[5];
/* The languages' codes in settings.txt (language.h's), in the order of Cartridge's Language row: "en", "en-eu", "fr",
 * "de", "it", "es"; then "ja", Japanese, from an Oracle's Japanese ROM (jp_rom_<game>=), "pl", Polish, Kaxus's fan
 * translation, from an Oracle's Polish ROM or its patch (pl_rom_<game>=), "pt-br", Brazilian Portuguese, Kl3b1nh0's fan
 * translation, from an Oracle's Brazilian Portuguese ROM or its patch (pt_br_rom_<game>=), "zh-cn" and "zh-tw", Chinese,
 * simplified and traditional, the Chinese fan translation, from an Oracle's Chinese ROM or the translation's patch on its
 * Japanese ROM (zh_cn_rom_<game>=, zh_tw_rom_<game>=), and "ko", Korean, Herrero and team's fan translation, from an Oracle's
 * Korean ROM or its patch (ko_rom_<game>=), which a fan game does not play in. */
#define ORACLES_SETTINGS_LANGUAGES 12
#define ORACLES_SETTINGS_EUROPEAN_LANGUAGES 6   /* English (US) and the European ROM's: the row's, and a fan game's */
#define ORACLES_SETTINGS_JAPANESE 6
#define ORACLES_SETTINGS_POLISH 7
#define ORACLES_SETTINGS_PORTUGUESE_BR 8
#define ORACLES_SETTINGS_CHINESE_SIMPLIFIED 9
#define ORACLES_SETTINGS_CHINESE_TRADITIONAL 10
#define ORACLES_SETTINGS_KOREAN 11
extern const char *const oracles_settings_language_names[ORACLES_SETTINGS_LANGUAGES];



typedef struct oracles_settings {
    char path[ORACLES_SETTINGS_PATH_LENGTH];   /* empty when no settings directory is available */
    char mods_path[ORACLES_SETTINGS_PATH_LENGTH];   /* the mods folder where it is not beside settings.txt (Android's, on the
                                                     * shared storage), else empty */
    char exe_dir[ORACLES_SETTINGS_PATH_LENGTH];     /* the executable's folder, with its separator, which a ROM's or a patch's
                                                     * path written relative is read against; empty where there is none */
    int paths_relative;           /* the portable mode: a ROM's or a patch's path below exe_dir written relative to it, so
                                   * that the folder may move (a USB stick under another drive letter) */
    int colour_correction;        /* on by default */
    char vsync[8];                /* auto, on, off */
    int camera;                   /* the Enhanced camera profile: 1 or 2 */
    int link_phase;               /* link_phase=1: Link drawn in phase on a diagonal walk (a trial, written only when on) */
    int achievements;             /* achievements=on: RetroAchievements in a build that has them (written only when on) */
    int achievements_sound;       /* achievements_sound=on|off: the unlock's sound, Achievements' Unlock sound; on by default,
                                   * read and written only in a build that has them (written only when off) */
    int subpixel_camera;          /* subpixel_camera=: the Enhanced camera to the 256th of a pixel (Camera's Smooth), 1 or 0 once
                                   * set either way, -1 absent: the platform's default (oracles_settings_subpixel_camera) */
    char key_names[ORACLES_BINDINGS][ORACLES_SETTINGS_NAME_LENGTH];
    char pad_names[4][ORACLES_SETTINGS_NAME_LENGTH];
    char menu_pad[ORACLES_SETTINGS_NAME_LENGTH];   /* menu_pad=: the controller's Escape in a game, Guide's too (leftstick by default; a
                                                    * trigger, lefttrigger or righttrigger, too; empty: Guide alone) */
    /* Item hotkeys: the key and the button of each slot, the two keys that bind from a button, and the slots of each
     * game (0 ages, 1 seasons, 2 Oracles Combined's, both its halves').  With --rom the mode holds for the run that asks for it (deliberately:
     * a command line speaks for its own run); the home screen remembers each game's (item_hotkeys_<game>=off|use, Controls' Off or On; equip,
     * which only the command line offers, reads too). */
    char hotkey_key_names[ORACLES_HOTKEY_SLOTS][ORACLES_SETTINGS_NAME_LENGTH];
    char hotkey_pad_names[ORACLES_HOTKEY_SLOTS][ORACLES_SETTINGS_NAME_LENGTH];
    char hotkey_bind_b[ORACLES_SETTINGS_NAME_LENGTH], hotkey_bind_a[ORACLES_SETTINGS_NAME_LENGTH];
    OraclesHotkeySlot hotkeys[ORACLES_HOTKEY_GAMES][ORACLES_HOTKEY_SLOTS];
    /* The turbo, the game at twice or four times its speed in every game, whatever the item hotkeys: key_turbo= (Tab by
     * default), pad_turbo= (rightstick, the right stick's click; a trigger, lefttrigger or righttrigger, too), empty for none; turbo=hold|toggle, the key held (the
     * default) or pressed once to start and once to stop; turbo_speed=2|4, x2 (the default) or x4. */
    char turbo_key[ORACLES_SETTINGS_NAME_LENGTH], turbo_pad[ORACLES_SETTINGS_NAME_LENGTH];
    int turbo_toggle;
    unsigned turbo_speed;
    /* rom_ages=, rom_seasons=: the ROM a game starts from, set by dropping it on the home screen or by hand; empty: none. */
    char rom[ORACLES_SETTINGS_GAMES][ORACLES_SETTINGS_PATH_LENGTH];
    /* patch_kinomi=, patch_moonrise=, patch_temple=: the BPS patch of each fan game, which plays from its Oracle's ROM
     * (Gifts of Kinomi and Moonrise Regalia from rom_ages, Temple of Seasons from rom_seasons): an Oracle's ROM is chosen
     * once, for the Oracle and for every game made on it; empty: none. */
    char patch[ORACLES_HOME_FAN_GAMES][ORACLES_SETTINGS_PATH_LENGTH];   /* by ORACLES_HOME_FAN_*, the key oracles_home_fan_games' */
    /* eu_rom_ages=, eu_rom_seasons=: the European ROM of each Oracle (Cartridge's European ROM), whose English and
     * official translations the game plays in; empty: none.  language_ages=, language_seasons=: the language each
     * Oracle plays in, an index of oracles_settings_language_names (en by default), which needs that ROM recognized. */
    char eu_rom[ORACLES_SETTINGS_GAMES][ORACLES_SETTINGS_PATH_LENGTH];
    int language[ORACLES_SETTINGS_GAMES];
    /* jp_rom_ages=, jp_rom_seasons=: the Japanese ROM of each Oracle, whose Japanese the game plays in with
     * language_<game>=ja; empty: none.  Cartridge › Editions' Japanese ROM. */
    char jp_rom[ORACLES_SETTINGS_GAMES][ORACLES_SETTINGS_PATH_LENGTH];
    /* pl_rom_ages=, pl_rom_seasons=: the Polish ROM of each Oracle, or Kaxus's patch that makes it of the US ROM (a .bps,
     * or a zip of one), whose Polish the game plays in with language_<game>=pl; empty: none.  Cartridge › Editions' Polish
     * ROM or patch. */
    char pl_rom[ORACLES_SETTINGS_GAMES][ORACLES_SETTINGS_PATH_LENGTH];
    /* pt_br_rom_ages=, pt_br_rom_seasons=: the Brazilian Portuguese ROM of each Oracle, or Kl3b1nh0's patch 1.0 that
     * makes it of the US ROM (an .ips, or the zip E4T gives it in), whose Brazilian Portuguese the game plays in with
     * language_<game>=pt-br; empty: none.  Cartridge › Editions' Brazilian Portuguese ROM or patch. */
    char pt_br_rom[ORACLES_SETTINGS_GAMES][ORACLES_SETTINGS_PATH_LENGTH];
    /* zh_cn_rom_ages=, zh_cn_rom_seasons=, zh_tw_rom_ages=, zh_tw_rom_seasons=: the simplified and the traditional Chinese
     * ROM of each Oracle, or the Chinese translation's patch that makes it of the Japanese ROM (jp_rom_<game>=; a .bps, or a
     * zip of one), whose Chinese the game plays in with language_<game>=zh-cn or zh-tw; empty: none.  Cartridge ›
     * Editions' Simplified and Traditional Chinese ROM or patch. */
    char zh_cn_rom[ORACLES_SETTINGS_GAMES][ORACLES_SETTINGS_PATH_LENGTH];
    char zh_tw_rom[ORACLES_SETTINGS_GAMES][ORACLES_SETTINGS_PATH_LENGTH];
    /* ko_rom_ages=, ko_rom_seasons=: the Korean ROM of each Oracle, or Herrero and team's patch that makes it of the US ROM (an
     * .ips, or a zip of one), whose Korean the game plays in with language_<game>=ko; empty: none.  Cartridge ›
     * Editions' Korean ROM or patch. */
    char ko_rom[ORACLES_SETTINGS_GAMES][ORACLES_SETTINGS_PATH_LENGTH];
    /* language_kinomi=, language_moonrise=, language_temple=: the language each fan game plays in, its texts that are its
     * Oracle's in a language of its Oracle's European ROM (eu_rom_ages or eu_rom_seasons), its own in its
     * English; en by default.  Read and written back as they are, and applied only with the home screen's fan game
     * languages on (OraclesHomeGames), which the launcher leaves off: from the home screen, a fan game starts in English. */
    int fan_language[ORACLES_HOME_FAN_GAMES];
    /* Display's profile and transitions, for every game the home screen starts: profile=faithful|
     * enhanced (enhanced by default: the view drawn back), transitions=off|on (on by default: they come with Enhanced). */
    OraclesProfile profile;
    int transitions;
    int swim_hold;                /* swim_hold=off|on: swimming strokes from a direction held, where the game wants a button tapped (A
                                   * with the flippers, A held too; the direction with Ages' mermaid suit);
                                   * off by default, in either profile, for every game the home screen starts: Controls' Swimming,
                                   * Tap or Hold */
    int compact_text;             /* text=classic|compact: the text box's lines in the font's own widths, in Enhanced alone; classic by
                                   * default, for every game the home screen starts that qualifies it (Ages and Seasons) */
    int text_size;                /* text_size=normal|large|xlarge (0, 1, 2): the text box larger where the view holds it, three halves in
                                   * whole screen pixels (large) or twice as large (xlarge), the next size down elsewhere, in Enhanced;
                                   * normal by default; it applies at once, from the pause too */
    int text_instant;             /* text_speed=classic|instant: the text box's lines letter by letter at the file screen's speed, or each
                                   * whole, as a press of A at its start shows it; classic by default, in either profile, for every game
                                   * the home screen starts; it applies when the game resumes, from the pause too */
    int text_box_wide;            /* text_box=standard|wide: the game's box, or the host's wide box (192 pixels of text, the texts laid out
                                   * again for it, classic or compact), in Enhanced alone; standard by default, Ages and Seasons */
    int view;                     /* view=near|medium|far, Display's View in Enhanced: an OraclesEnhancedLevel, far by default */
    int core;                     /* an OraclesCoreKind: core=sameboy|mgba, Display's Core; -1 until the player chooses one, the build's default
                                   * (ORACLES_DEFAULT_CORE) then playing, and the file holding no core= line */
    int sound_console;            /* sound=clean|console: on Accurate (SameBoy), the sound mixed without the pops the console makes
                                   * when a game turns a channel off and on between two notes (clean, 0), or with them (console, 1);
                                   * -1 until the player chooses, clean then playing and the file holding no sound= line, so that
                                   * another default can come; Fast (mGBA) has no such pops either way */
    int soundtrack;               /* soundtrack=on|off: the songs of the soundtrack folder in place of the game's, off by default (Display's Music, F4 in a game) */
    int menus_large;              /* menus=large|view: the game's menus, its map and its cutscenes, which the Enhanced view shows
                                   * framed, at their own largest whole scale (large) or the view's (view); large on Android */
    int hud;                      /* hud=original|full|wide|floating, 0 to 3 as OraclesEnhancedHud: the status bar in Enhanced as the
                                   * game draws it, dark beside it (original), full width, beside it its own background (full, the
                                   * default), or laid out on that background, hearts left and items right (wide); it applies at once,
                                   * from the pause too; or floating, no band, its blocks in panels over the world, which uses the
                                   * whole height (floating) */
    int hud_panel;                /* hud_panel=bar|neutral: the panels of the bar floating in its own colour, its edge darker (bar, 0, the
                                   * default), or light grey (neutral, 1); written when neutral */
    /* Floating's look, the drawing alone, never the inputs; each written when not its default: */
    int hud_layout;               /* hud_layout=bayx|abxy: the pad's buttons as drawn, B below and A right (bayx, 0, the default), or A
                                   * below and B right (abxy, 1) */
    int hud_opacity;              /* hud_opacity=60|80|100: the panels' opacity in percent, 80 the default */
    int hud_size;                 /* hud_size=normal|medium|small: the panels at the game's scale (normal, 0, the default), at half of
                                   * it where the screen shows the view twice or more, as the near view has them (small, 1), or at
                                   * three quarters of it from two and a half times, as small where that rounds to its pixels (medium,
                                   * 2: added after small, which keeps its value) */
    int hud_corner;               /* hud_corner=left|right: B, A and the item hotkeys at the bottom left (left, 0, the default) or the
                                   * bottom right (right, 1), but under the hearts while the touch controls show */
    int ghosts;                   /* ghosts=auto|1|2: the ghosts that prepare the rooms around, each on its own thread; 0 (auto, the
                                   * default) two on a device of four processor threads or more, else one; Display's Neighbour
                                   * workers, in its Advanced rows */
    int aspect;                   /* an OraclesAspect: aspect=auto|16:9|4:3, the view's shape: the screen's (auto, the default), or the one named; not in Display */
    int unvisited_hidden;         /* unvisited_rooms=shown|hidden|dungeons|visited, in Enhanced: every room around Link drawn (shown); in
                                   * a dungeon the room he is in alone, as the game shows it, every room shown elsewhere (dungeons, the
                                   * default), or the rooms he has never entered kept dark there as the game's map keeps them (hidden); or
                                   * those kept dark everywhere, a dungeon's rooms he has entered shown (visited):
                                   * ORACLES_ENHANCED_UNVISITED_*; a value the launcher does not know is the default.  Shown read from a
                                   * file without unvisited_rooms_default=, which every store writes, was the default before: dungeons. */
    int unvisited_old_shown;      /* while settings.txt is read: 1 shown read, 2 unvisited_rooms_default= read */
    int screen_edge;              /* screen_edge=off|dim|outline, in Enhanced: the screen in play marked, the rooms around it dimmed or an
                                   * outline just outside it (ORACLES_ENHANCED_SCREEN_EDGE_*); off, the default, and a value the launcher
                                   * does not know, none */
    int far_fixed;                /* far=screen|fixed: the far view fitted to the screen where its size fills it badly (screen, the default;
                                   * compositor.h, oracles_enhanced_far_fitting), or at its size whatever the screen (fixed); not in Display */
    OraclesHotkeysMode item_hotkeys[ORACLES_HOTKEY_GAMES];   /* item_hotkeys_<game>=off|use (equip reads too); item_hotkeys_combined= for Oracles Combined */
    /* mods_ages=, mods_seasons=: the mods the game's Mods page made active, their names in order and separated by
     * commas, eight at most; empty: none.  The Mods page's Play starts the game with them. */
    char mods[ORACLES_SETTINGS_GAMES][ORACLES_SETTINGS_MODS_LENGTH];
    /* cheats_ages=, cheats_seasons=: the cheats each Oracle plays with, their names separated by commas (no-damage, ammo,
     * rupees), a mask of OraclesGuestCheat; empty, none, by default.  cheats_kinomi=, cheats_moonrise=, cheats_temple=:
     * each fan game's, its own, not its Oracle's. */
    unsigned cheats[ORACLES_SETTINGS_GAMES];
    unsigned fan_cheats[ORACLES_HOME_FAN_GAMES];
    /* advance_shop_ages=, advance_shop_seasons=, advance_shop_combined=off|on: Cartridge's Advance Shop, the shop the game
     * keeps for the Game Boy Advance opened from power on (0 Ages, 1 Seasons, 2 Oracles Combined); off by default. */
    int advance_shop[ORACLES_SETTINGS_SHOP_GAMES];
    int launcher_width, launcher_height;                      /* launcher_window=WxH: the home screen's window as the player left it */
    int window_scale;             /* window_scale=2|3|4|full, Display's window for the games the home screen starts: 2 to 4, 0 fullscreen (the default) */
    int scaling_fill;             /* scaling=sharp|fill, Display's Scaling: the game in fullscreen at its largest whole scale (sharp, the
                                   * default), or filling the screen in its proportions (fill); a window keeps its whole scales */
    int filter;                   /* filter=off|scanlines|crt|lcd|smooth|xbr|hq2x|omniscale (oracles_settings_filter_names): the
                                   * game's picture drawn through a shader on SDL's GPU renderer, which only a shader takes (smooth
                                   * is the usual renderer's bilinear sampling); off by default */
    int screen_margin;            /* an OraclesScreenMargin: screen_margin=off|auto|small|large, the band of the screen the game, the
                                   * touch controls and the launcher's pages keep to (oracles_touch_band); off, the whole screen, by
                                   * default; a value the launcher does not know is off */
    int flashes;                  /* flashes=original|soft: the game's flashes as they are (the default), or softened by the presenter
                                   * (flashes.h), in either profile; Display › Picture's Flashes */
    int touch_vibration;          /* touch_vibration=on|off: on Android, a short tick of the touch feedback as a finger presses a
                                   * touch control, a button or a direction added on the d-pad (oracles_touch_sdl_tick); on by
                                   * default, as the system's touch feedback setting allows; not in Controls */
    /* menu_tip=, the reminder over each game started that names the key opening the menu: the games it was shown over, 0
     * to 9 (0 by default), or off (ORACLES_TIP_OFF) once the menu was opened by its key or after ten.  hotkeys_tip=, the
     * line under the pause menu of Ages, Seasons or Oracles Combined while their item hotkeys are off: the pause menus it was shown in, 0 to
     * 2, or off once they were turned on or after three.  Controls' Reset to defaults brings both back.  The 1.3 versions'
     * menu_toast= is read and dropped: the reminder shows again to those who saw its toast. */
    int menu_tip, hotkeys_tip;
    int update_check;             /* update_check=on|off: when the home screen opens, one request to GitHub for the latest release
                                   * (update_check.h); on by default, off asks nothing */
    int pause_unfocused;          /* pause_unfocused=on|off: a game the home screen started opens its pause menu when its window
                                   * loses the focus, on the desktops; on by default */
    /* saves_folder=: the folder of every game's save and savestates (saves_folder.h), the games the home screen starts;
     * empty, the default: each beside its ROM, a fan game's beside its patch.  Written as a ROM's path is, relative in the
     * portable mode below the executable's folder.  Settings' Saves folder; never on Android. */
    char saves_folder[ORACLES_SETTINGS_PATH_LENGTH];
    int quality_hint;             /* quality_hint=low|medium|high|max|custom: the quality a game that ran slowly was last suggested to leave,
                                   * -1 none: the suggestion is made once a quality, until the view, the core or the workers change */
    int first_run;                /* no settings.txt was read: the first opening, which takes the device's profile */
    /* The lines of settings.txt whose key this version does not know (a later version's, a test build's), as they were,
     * each after the name of the known key read before it ("" at the file's start), "name\tline\n": written back after
     * that key, or at the file's end when it is not written. */
    char unknown[ORACLES_SETTINGS_UNKNOWN_LENGTH];
} oracles_settings;

void oracles_settings_defaults(oracles_settings *settings);
void oracles_settings_load(oracles_settings *settings);
/* Writes every setting through a temporary file renamed over settings.txt, the unknown keys read kept after the key they
 * followed: 1 when done; 0 leaves the file as it was. */
int oracles_settings_store(const oracles_settings *settings);
/* 1 once after settings.txt could not be written (read-only, its folder not writable), with the home screen's line
 * saying so in `message`; 0 until a write fails again after one went through.  The log says it at the failure. */
int oracles_settings_unwritten(char *message, size_t capacity);
/* The core the games run on: the one chosen, else the build's default. */
int oracles_settings_core(const oracles_settings *settings);
/* The sub-pixel camera on (1) or off (0) for a game whose view the screen shows at the whole scale `scale` (Display ›
 * Advanced's Camera, Smooth or Pixel): the player's choice, else the platform's default. */
int oracles_settings_subpixel_camera(const oracles_settings *settings, unsigned scale);
/* That default, whatever the Quality: on on the desktops (Windows, macOS, Linux); where the game is only fullscreen
 * (Android), on from ORACLES_SETTINGS_SUBPIXEL_SCALE times on, off under it. */
#define ORACLES_SETTINGS_SUBPIXEL_SCALE 3u
int oracles_settings_default_subpixel_camera(int fullscreen_only, unsigned scale);
/* The whole scale from which this platform's default is on: 0 on the desktops (every scale), ORACLES_SETTINGS_SUBPIXEL_SCALE
 * on Android. */
unsigned oracles_settings_subpixel_default_from(void);
/* The profile the view's level, the core the games run on and the neighbour workers make: Custom when none. */
OraclesQuality oracles_settings_quality(const oracles_settings *settings);
/* The same for a session's own: its view's level (an OraclesEnhancedLevel), its core (an OraclesCoreKind) and its
 * workers (0 auto, 1, 2), the command line's over the settings'.  The Low quality leaves a neighbour's objects frozen. */
OraclesQuality oracles_settings_quality_of(int view, int core, int ghosts);
/* Sets the view's level, the core and the neighbour workers of `quality` (Custom changes nothing).  The core is
 * written only when it is not the build's default, the player having chosen none: a later build keeps its own. */
void oracles_settings_apply_quality(oracles_settings *settings, OraclesQuality quality);
/* The profile a first opening takes: Max on a desktop; where the window is always fullscreen (Android), High on a
 * device of 8 processor threads and 6 GB or more (`ram_mb` as SDL_GetSystemRAM gives it), Medium otherwise. */
OraclesQuality oracles_settings_default_quality(int fullscreen_only, int processor_threads, int ram_mb);
/* Whether vsync=auto presents each frame at a refresh of the display, whole on the screen: on a desktop when the display
 * refreshes at 59 to 61 Hz, or at 100 Hz or more, where a frame waits for the next refresh 10 ms at most and the
 * frames the display shows once more than the others go by fast (oracles_settings_display_paces says who paces the
 * frames then); between them, as at 75 Hz, a frame in four would stay twice as long, and auto leaves the tearing to
 * that stutter; never on Android (`android`), whose system composes the frames itself, where presenting in step with
 * the display only adds latency. */
int oracles_settings_auto_vsync(unsigned display_hz, int android);
/* Whether, under vsync, a display of `display_hz` paces the frames: at 59 to 61 Hz, close enough to the Game Boy's
 * 59.7275 Hz for the audio rate control to absorb the difference, and at a rate SDL does not know (0), the host
 * watching that the presentation waits.  On a faster display the host paces the frames at 59.7275 Hz, and vsync only
 * shows each of them at the display's next refresh, whole, instead of torn across it (where waiting for its refresh
 * slows the game, the host turns vsync off). */
int oracles_settings_display_paces(unsigned display_hz);
/* Whether a display of `display_hz` refreshes slower than the game, under 59 Hz, as a television at 50 Hz: waiting
 * for its refresh could only slow the game, by a sixth at 50 Hz, more than the audio rate control absorbs, and vsync
 * stays off there whatever the setting, the host pacing. */
int oracles_settings_display_slower(unsigned display_hz);
/* The profile just lighter than `quality`, the one a game that ran slowly is suggested: Custom for Low and Custom. */
OraclesQuality oracles_settings_lighter_quality(OraclesQuality quality);
/* A game ran slowly when it played in Enhanced (`enhanced`) for a minute at least, ORACLES_SLOW_FRAMES of its `frames`,
 * with more than 2 % of them `late`: the home screen then suggests something lighter. */
#define ORACLES_SLOW_FRAMES 3584u   /* a minute at 59.7275 Hz */
int oracles_settings_ran_slowly(int enhanced, uint32_t frames, uint32_t late);
/* What a game that ran slowly suggests: 1 with *quality, the profile just lighter than the settings', or under Custom,
 * *quality Custom, with *view, the view's level just nearer than the settings'; 0 when nothing is lighter (Low, Custom
 * in the near view). */
int oracles_settings_lighter(const oracles_settings *settings, OraclesQuality *quality, int *view);
/* After a game of `frames` frames, `late` of them late: 1 when the home screen suggests something lighter, the game
 * having run slowly at a quality with something lighter, which quality_hint does not hold and then holds; 0 otherwise. */
int oracles_settings_slow_hint(oracles_settings *settings, int enhanced, uint32_t frames, uint32_t late);
/* Display's rows that make the quality were `view`, `core` (oracles_settings_core's) and `ghosts` before a change:
 * quality_hint is forgotten when they differ now, another quality picked or Custom changed by hand, for a game that runs
 * slowly to suggest again. */
void oracles_settings_quality_changed(oracles_settings *settings, int view, int core, int ghosts);
/* The names of settings.txt: "faithful", "enhanced", and the games' "ages", "seasons". */
const char *oracles_settings_profile_name(OraclesProfile profile);
const char *oracles_settings_game_name(OraclesSettingsGame game);
/* off, use or equip, as the policy names them; NULL or anything else is off. */
OraclesHotkeysMode oracles_settings_hotkeys_mode(const char *text);
/* The generated tables that name the items of a game's hotkey slots (0 ages, 1 seasons, 2 Oracles Combined's). */
const OraclesGuestTables *oracles_settings_hotkey_tables(unsigned game);

/* A mods_<game>= list: its names, in their order (at most `capacity`); whether it has `name`; and `name` made active
 * or not, the names kept in order: 0 when a ninth mod would be active, the list then unchanged. */
size_t oracles_settings_mod_names(const char *list, char names[][ORACLES_SETTINGS_MOD_NAME], size_t capacity);
int oracles_settings_mod_active(const char *list, const char *name);
int oracles_settings_mod_set(char list[ORACLES_SETTINGS_MODS_LENGTH], const char *name, int on);
/* A ROM's or a patch's path as settings.txt keeps it: below `base` (with its separator), the rest of it, relative;
 * elsewhere, or with `base` empty, as it is.  Below a Windows `base`, the case does not count and \ and / are the
 * same; below another, \ is a character of a name. */
void oracles_settings_path_written(const char *base, const char *path, char *out, size_t capacity);
/* A ROM's or a patch's path read from settings.txt: a relative one joined to `base` when it is not empty, else as it
 * is. */
void oracles_settings_path_read(const char *base, const char *value, char *out, size_t capacity);
/* How many of the ROMs, European ROMs and patches chosen, and Settings' Saves folder, are outside the folder `exe_dir`:
 * the games, and their saves, that stay where they are when the portable mode is turned on. */
unsigned oracles_settings_games_outside(const oracles_settings *settings, const char *exe_dir);
/* After oracles_portable_switch (portable.h) gave `result`: on COPIED and NOTHING_TO_COPY, the folder of the next
 * launches, `next_dir`, holds what the launcher holds, and settings.txt is written there at once, its ROMs' paths as the
 * mode writes them, so that the rest of the run writes there too; on KEPT, the other folder's own data takes over at
 * the next launch, and nothing changes until then. */
void oracles_settings_portable_turned(oracles_settings *settings, int on, OraclesPortableResult result, const char *next_dir);
/* The mods folder, one folder per mod: mods_path when set, else mods beside settings.txt; empty when there is no
 * settings directory. */
void oracles_settings_mods_folder(const oracles_settings *settings, char *out, size_t capacity);
/* The folder of a game's own songs, soundtrack/ages or soundtrack/seasons beside the mods folder; empty as it is. */
void oracles_settings_soundtrack_folder(const oracles_settings *settings, OraclesSettingsGame game, char *out, size_t capacity);
/* RetroAchievements' files beside settings.txt: `name` is achievements.txt (the account's name and token, never a
 * password), achievements-pending.txt (the unlocks not yet acknowledged) or achievement-badges (the badges' images);
 * empty when there is no settings directory. */
void oracles_settings_achievements_path(const oracles_settings *settings, const char *name, char *out, size_t capacity);
/* The last picture of the last game played, which Display's Filter previews: last-picture.png (`title` 0) and the name of
 * its game, last-picture.txt (1), beside settings.txt; empty when there is no settings directory. */
void oracles_settings_last_picture(const oracles_settings *settings, int title, char *out, size_t capacity);
/* The language pack of game `g` for `language` (an index of oracles_settings_language_names), extracted from its
 * European ROM at its first game in a language and read after: language-ages.pack or language-seasons.pack beside
 * settings.txt; for a language of a ROM of its own (Japanese, a fan translation), from that ROM, a pack named by its code:
 * language-ages-ja.pack, language-seasons-pt-br.pack, language-ages-zh-cn.pack; empty when there is no settings
 * directory. */
void oracles_settings_language_pack(const oracles_settings *settings, OraclesSettingsGame g, int language, char *out, size_t capacity);
/* The language pack of fan game `f` (ORACLES_HOME_FAN_*), made at its first game in a language from its Oracle's:
 * language-kinomi.pack, language-moonrise.pack or language-temple.pack beside settings.txt; empty when there is no
 * settings directory. */
void oracles_settings_fan_language_pack(const oracles_settings *settings, unsigned f, char *out, size_t capacity);

#endif
