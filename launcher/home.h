/* The launcher's home screen in its window: `the-oracles-project` without --rom opens
 * it.
 *
 * The window opens 16:9, resizable down to 960x540; the scene follows its
 * size, and its shape the layout (ui_layout.h), 16:9 or 4:3.  Cartridge opens the game's page (ui_page.h).  Keyboard: arrows, Enter or Space, Escape or Backspace; controller:
 * d-pad, A, B; mouse: hover and click.  F11 toggles fullscreen.  The loop
 * waits for events, and draws only while something changes or moves.
 *
 * What the screen does with the games goes through the host: the ROMs'
 * state, a file dropped on the window, a game started in the same window. */
#ifndef ORACLES_LAUNCHER_HOME_H
#define ORACLES_LAUNCHER_HOME_H

#include "ui_draw.h"
#include "ui_home_nav.h"

#include <stddef.h>

struct SDL_Window;
struct SDL_Renderer;

#define ORACLES_HOME_DEFAULT_WIDTH 1280
#define ORACLES_HOME_DEFAULT_HEIGHT 720
#define ORACLES_HOME_MIN_WIDTH 960
#define ORACLES_HOME_MIN_HEIGHT 540

typedef struct OraclesHomeHost {
    void *opaque;
    /* The games' ROMs as they are now, into nav->games, and Display's screen, the one `window` is on (NULL: a 1080p
     * screen, for a capture drawn offscreen): at the start, after a drop, after a session and when the window moves to
     * another display. */
    void (*refresh)(void *opaque, OraclesHomeNav *nav, struct SDL_Window *window);
    /* The games' files alone as they are now, into nav->games, a file unchanged not read again: when the window gets
     * the focus back.  NULL: the whole refresh instead. */
    void (*refresh_files)(void *opaque, OraclesHomeNav *nav);
    /* A file dropped on the window, with the game whose page is open (ORACLES_HOME_GAME_*), for which it is a ROM (a fan
     * game's base ROM, or its patch), or -1: the entry it was given to, or -1; *message is what to show. NULL: drops are
     * ignored. */
    int (*drop)(void *opaque, const char *path, int page_game, char *message, size_t capacity);
    /* The choices of the game's page changed: the host writes them. */
    void (*store)(void *opaque, const OraclesHomeNav *nav);
    /* The game's page: the system's file dialog for game `game` (ORACLES_HOME_GAME_*: a fan game's base ROM is the Ages
     * ROM, the same setting) or for a fan game's patch, opened, and its answer (an OraclesDialogKind, an
     * OraclesDialogResult, the path chosen and whether it is a copy made for it, to remove if refused), which comes
     * later; and the folder of its save. */
    void (*choose_rom)(void *opaque, int game, struct SDL_Window *window);
    void (*choose_patch)(void *opaque, int game, struct SDL_Window *window);
    void (*choose_eu_rom)(void *opaque, int game, struct SDL_Window *window);   /* an Oracle's European ROM */
    /* An Oracle's Japanese ROM (`edition` 1), Polish source (2), Brazilian Portuguese source (3), simplified (4) or
     * traditional (5) Chinese source or Korean source (6), Cartridge › Editions'. */
    void (*choose_edition)(void *opaque, int game, int edition, struct SDL_Window *window);
    void (*file_chosen)(void *opaque, int game, int kind, int result, const char *path, int copied, char *message, size_t capacity);
    void (*open_folder)(void *opaque, int game, char *message, size_t capacity);
    /* Cartridge's Save row (ui_page_nav.h): the system's dialog for a save to import into game `game` (`kind`, an
     * OraclesDialogKind, ORACLES_DIALOG_SAVE), or on Android the document picker for a copy of its save
     * (ORACLES_DIALOG_EXPORT), or of its game with mods' save (ORACLES_DIALOG_EXPORT_MODS, Mods' Save row), each
     * answering later (save_chosen, which sets nav->save_flow: the import's confirmation, or the row's status), 1; 0 when
     * the file to copy is no longer there, no dialog opened; and the import confirmed. */
    int (*choose_save)(void *opaque, int game, int kind, struct SDL_Window *window);
    void (*save_chosen)(void *opaque, int game, int kind, int result, const char *path, OraclesHomeNav *nav);
    void (*replace_save)(void *opaque, int game, OraclesHomeNav *nav);
    /* Mods: the mods folder read into nav->mods and nav->mods_folder, with each Oracle's active mods, and whether each
     * Oracle's game with mods has its save (nav->games[].mods_save) (the refresh reads them too), when the page opens; the
     * folder in the system's file manager, made when it is not there. */
    void (*read_mods)(void *opaque, OraclesHomeNav *nav);
    void (*open_mods)(void *opaque, char *message, size_t capacity);
    /* Settings' Portable mode turned `on` or off by oracles_portable_switch (portable.h), which gave `result` (an
     * OraclesPortableResult) and `next_dir`, the folder of the next launches: the settings follow it
     * (oracles_settings_portable_turned), and nav's row shows the switch and how it went.  The refresh reads the row's
     * switch, and the games outside the launcher's folder. */
    void (*portable_turned)(void *opaque, OraclesHomeNav *nav, int on, int result, const char *next_dir);
    /* Settings' Saves folder: the system's dialog for a folder, opened, its answer coming later; and the folder changed to
     * `folder` (an OraclesDialogResult `result` for the dialog's answer; Default gives ORACLES_DIALOG_CHOSEN and an empty
     * folder, beside each ROM): each game's saves copied into the new place, settings.txt written once they all are, and
     * nav's row saying how it went (launcher/saves_folder.h).  The refresh reads the row's folder. */
    void (*choose_saves)(void *opaque, struct SDL_Window *window);
    void (*saves_moved)(void *opaque, OraclesHomeNav *nav, int result, const char *folder);
    /* Plays the game in the launcher's window until the player leaves it, the pause menu drawn with `draw`; the pauses
     * start from `nav`'s device used last (a controller's: the first game's toast) and leave theirs there.  Returns
     * 1 when the window was closed meanwhile (the launcher then ends too), 2 when the same game is to start again at once
     * (its savestate's Display chosen in the pause), 3 when it did not start or stopped on an error, else 0; *message is
     * what to show, empty when all went well; *slow,
     * 1 when the game ran slowly and the home screen suggests something lighter (nav->slow). */
    int (*start)(void *opaque, OraclesHomeCommand game, OraclesHomeNav *nav, struct SDL_Window *window, struct SDL_Renderer *renderer,
                 OraclesUiDraw *draw, char *message, size_t capacity, int *slow);
    /* Why `game` would not start though its files are there (Settings' Saves folder gone, its save another game's), in
     * `message`, 1; 0 when it would.  Nothing said on the standard error.  The game's start asks it first. */
    int (*start_refused)(void *opaque, OraclesHomeCommand game, char *message, size_t capacity);
    /* A build with RetroAchievements (ui_achievements.h), NULL otherwise: the login's name and password sent (1, 0 when
     * no client starts), its answer looked for (1 in with the account's name in `user`, 0 the name or the password
     * refused, -1 no answer, -2 not yet) or given up (no answer kept), the account forgotten (nav's account read again). */
    int (*achievements_login)(void *opaque, const char *user, const char *password);
    int (*achievements_answer)(void *opaque, char *user, size_t capacity);
    void (*achievements_cancel)(void *opaque);
    void (*achievements_logout)(void *opaque, OraclesHomeNav *nav);
    /* Their page's list, called by the home screen's loop: loaded while the page is open (nav->achievements), never
     * waited for; 1 when what the page shows changed. */
    int (*achievements_list)(void *opaque, OraclesHomeNav *nav);
} OraclesHomeHost;

/* Runs the home screen until Exit or the window is closed.  *width and *height
 * are the window's size in, and the size the player left it at out. Returns
 * the process's exit status. */
int oracles_home_run(const OraclesHomeHost *host, int *width, int *height);
/* --play: `game` (ORACLES_HOME_START_AGES or _SEASONS) started at once in the launcher's window, as Start game starts it
 * from the home screen, its pause's Quit game and the window closed ending the launcher; refused before any window
 * where the home screen grays Start game, or where the game would not start (start_refused).  Returns 0, or 1 with why
 * the game did not start, or stopped, in `error`, which the standard error says already. */
int oracles_home_play(const OraclesHomeHost *host, OraclesHomeCommand game, int *width, int *height, char *error, size_t capacity);

/* Draws the home screen at rest (with `frame`, a binary PPM of a game's image, the pause menu over it, Ages paused in
 * Display's profile), in `width` x `height` pixels, after the
 * navigation `inputs` (a comma-separated list of up, down, left, right, ok,
 * back, and slow, the return from a game that ran slowly, key and pad, the device used last, android, the screens as
 * Android has them; NULL or empty: the default state), and writes it as a binary PPM.
 * It draws offscreen with SDL's software renderer: no display is needed.
 * Returns 0, or 1 with the reason in *error. */
int oracles_home_screenshot(const OraclesHomeHost *host, const char *path, int width, int height, const char *inputs,
                            const char *frame, char *error, size_t capacity);

#endif
