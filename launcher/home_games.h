/* The games behind the home screen: each entry's ROM from settings.txt and
 * what the launcher finds there (an original, an unrecognised ROM, refused
 * with the loader's reason), its save and its date, Display's and Controls'
 * choices kept in settings.txt; each fan game's patch, applied to its
 * Oracle's ROM in memory, the image it makes identified, its save beside the
 * patch; a ROM or a patch chosen in the
 * system's dialog, or dropped on the window, identified by engine/rom and
 * filed under its game, or refused: then shown under its game with the
 * reason and not kept; an Oracle's European ROM, chosen or dropped, kept
 * and recognized by its SHA-1, and the language its game plays in; the
 * folder of its save; and the session Start game or Play plays in the
 * launcher's window, in that language. */
#ifndef ORACLES_LAUNCHER_HOME_GAMES_H
#define ORACLES_LAUNCHER_HOME_GAMES_H

#include "home.h"
#include "home_files.h"
#include "save.h"
#include "session.h"
#include "settings.h"

#include <time.h>

/* What a file was found to be, with the file as it was then: its path (empty: nothing found yet), size and
 * modification time. */
typedef struct OraclesHomeFound {
    char path[ORACLES_SETTINGS_PATH_LENGTH];
    long long size, modified;
    OraclesRomState state;
    char reason[ORACLES_HOME_TEXT_LENGTH];
    int combined;            /* a ROM: an image of both games (oracles_rom_is_combined) */
    const char *language;    /* a fan game's image, recognised: its language when its patch comes in several (Oracles Combined's) */
    const char *older;       /* a ROM or a fan game's image, unrecognised: the older release of Oracles Combined it is, or NULL */
} OraclesHomeFound;

typedef struct OraclesHomeGames {
    oracles_settings *settings;
    /* The command line's session options: an option given there wins over the pages' choices. */
    const OraclesSessionOptions *options;
    int window_from_command_line;    /* --scale or --fullscreen given: Display's window does not apply */
    int route_recorded;              /* --record given to the home screen: its first session wrote the route */
    /* The fan games' languages (nav->fan_languages): their Language row, their language read from settings.txt, its
     * share counted and the game started in it.  The launcher leaves them off: a fan game starts in English. */
    int fan_languages;
    char hotkeys_failed[ORACLES_SETTINGS_GAMES][ORACLES_SETTINGS_PATH_LENGTH];   /* the ROM the item hotkeys could not attach to */
    /* A ROM chosen or dropped for a game and refused: shown on the game's page with the reason (the
     * layout reference's frame 1j), and not kept in settings.txt; a ROM accepted for the game replaces it. */
    struct {
        char path[ORACLES_SETTINGS_PATH_LENGTH];
        char reason[ORACLES_HOME_TEXT_LENGTH];
    } refused[ORACLES_SETTINGS_GAMES];
    /* A patch chosen or dropped for a fan game and refused (not a BPS patch, damaged): the same, by fan game. */
    struct {
        char path[ORACLES_SETTINGS_PATH_LENGTH];
        char reason[ORACLES_HOME_TEXT_LENGTH];
    } refused_patch[ORACLES_HOME_FAN_GAMES];
    /* What a ROM or a patch taken while Settings' Saves folder is set did with the save beside it (copied there, or a
     * newer one there kept), for the toast; empty when nothing. */
    char saves_note[ORACLES_HOME_TEXT_LENGTH];
    /* What each file was found to be, kept while it is the same: a refresh, at each return to the home screen and each
     * pause, reads none again.  Each Oracle's ROM and European ROM; each fan game's patch, and the image it makes of its
     * Oracle's ROM (kept with that ROM, and forgotten with the patch). */
    OraclesHomeFound rom_found[ORACLES_SETTINGS_GAMES], eu_found[ORACLES_SETTINGS_GAMES];
    /* Each Oracle's Japanese ROM, its Polish ROM or patch, its Brazilian Portuguese ROM or patch. */
    OraclesHomeFound edition_found[ORACLES_HOME_OWN_EDITIONS][ORACLES_SETTINGS_GAMES];
    OraclesHomeFound patch_found[ORACLES_HOME_FAN_GAMES], image_found[ORACLES_HOME_FAN_GAMES];
    OraclesHomeFound joined_found;   /* Seasons' European ROM, which Oracles Combined's image is kept with too */
    /* The files a refresh, and the choice or the drop before it, read: each once, forgotten at its end. */
    OraclesHomeFiles files;
    /* Each Oracle's text box font, read with its original ROM (rom_found), for Display › Text's preview. */
    OraclesHomeFont rom_font[ORACLES_SETTINGS_GAMES];
    /* A save chosen to import, read and checked, set to English for an Oracle: for the game whose page chose it, while
     * its confirmation is open there. */
    struct {
        int game, english;
        size_t size;                                 /* the game's save's: Oracles Combined's 32 KiB, else 8 */
        uint8_t data[ORACLES_SAVE_COMBINED_SIZE];
    } import;
    /* A game to start again with its savestate's Display, the savestate loaded at its start, what changed, and the
     * choices as they were before, put back if it is refused after all. */
    int state_restart;
    char state_notice[192];
    OraclesStateDisplay state_previous;
#ifdef ORACLES_RETROACHIEVEMENTS
    /* RetroAchievements' login on its way, and with the developer's offline answers (--achievements-offline) the account
     * logged in and their On or Off, kept in memory alone (settings.txt's achievements= at first). */
    struct OraclesAchievementsHomeLogin *achievements_login;
    /* The list of the game the page shows, while it is open. */
    struct OraclesAchievementsLoad *achievements_load;
    int achievements_load_game;
    char achievements_user[ORACLES_HOME_ACCOUNT_LENGTH];
    int achievements_on;
#endif
} OraclesHomeGames;

/* The host of the home screen for these games. */
void oracles_home_games_host(OraclesHomeGames *games, OraclesHomeHost *host);
/* The Save row's part of it (home_save.c): Open folder, Import save… and Export save…. */
void oracles_home_save_host(OraclesHomeGames *games, OraclesHomeHost *host);
/* The file Oracle `g` plays from in `own`, its Japanese, Polish or Brazilian Portuguese settings index: `given` (the
 * command line's --eu-rom) when it is that language's ROM of the game, or for a fan translation the patch that makes it,
 * by its SHA-1; else what settings.txt's jp_rom_<game>=, pl_rom_<game>= or pt_br_rom_<game>= names; NULL without it. */
const char *oracles_home_own_source(OraclesHomeGames *games, OraclesSettingsGame g, int own, const char *given);
/* The session's language and its source for Oracle `g` in `own`, its Japanese, Polish or Brazilian Portuguese settings
 * index (0: none, left as it is), unless the command line gave both --language and --eu-rom: the file
 * oracles_home_own_source says, a --eu-rom that is not it set aside on stderr; `o->language` that language when the file
 * is its source and the ROM `recognized`, else NULL with what the player is told in `note` (empty otherwise). */
void oracles_home_own_language(OraclesHomeGames *games, OraclesSettingsGame g, int own, int recognized, OraclesSessionOptions *o, char *note,
                               size_t capacity);
/* The save of game `game` (ORACLES_HOME_GAME_*), beside its ROM or a fan game's patch, or in Settings' Saves folder;
 * empty without that file. */
void oracles_home_games_save_path(const OraclesHomeGames *games, int game, char *path, size_t capacity);
/* Settings' Saves folder (launcher/saves_folder.h): the folder chosen, empty for beside each ROM, always on Android; and
 * whether it is chosen but not there now (a drive unplugged), when no game starts and no save is written. */
const char *oracles_home_games_saves_folder(const OraclesHomeGames *games);
int oracles_home_games_saves_missing(const OraclesHomeGames *games);

/* "21 Sep 2026": a date as the home screen shows it, in English whatever the locale. */
void oracles_home_format_date(time_t when, char *out, size_t capacity);

#endif
