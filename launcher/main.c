/* The Oracles Project launcher: the home screen, or a game straight from the command line.
 *
 *   the-oracles-project [game options]             the home screen
 *   the-oracles-project --play ages|seasons [game options] [--scale N] [--fullscreen] [--frames N] [--screenshot PATH.ppm]
 *   the-oracles-project --rom PATH [--save PATH] [--scale N] [--fullscreen]
 *                       [--colour-correction on|off] [--vsync auto|on|off] [--camera 1|2]
 *                       [--mute] [--frames N] [--no-window]
 *                       [--screenshot PATH.ppm] [--record ROUTE] [--play ROUTE] [--continuous-transitions] [--continuous-swim] [--item-hotkeys=off|use|equip]
 *                       [--continuous-diagonal] [--continuous-steps] [--continuous-line]
 *                       [--swim-hold] [--cheats LIST] [--text classic|compact] [--text-speed classic|instant] [--advance-shop]
 *                       [--zoom-out]
 *   the-oracles-project --launcher-screenshot PATH.ppm [--launcher-size WxH] [--launcher-input up,down,...]
 *
 * With --rom the game starts at once, as the harness, the routes and the
 * tests run it; --save, --frames, --no-window, --screenshot and --play need
 * it.  Without, the home screen opens (--record then records the first game
 * it starts), and the game options given
 * there (a view, the transitions, the item hotkeys) win over Display's and
 * the settings' choices for the games it starts.  --play ages or seasons, without
 * --rom, starts that game as the home screen's Start game does, its ROM, save,
 * settings and pause menu included, for a desktop shortcut or a frontend: the
 * launcher ends with the game, and --frames and --screenshot hold for it.
 * The game itself is session.c.
 *
 * Player choices (colour correction, vsync, the Enhanced camera profile,
 * keys, controller buttons, each game's ROM, the profile, the launcher
 * window) live in settings.txt under the per-user settings directory; the
 * file is written with every setting so that it can be edited.  An option on
 * the command line holds for its run alone: the file changes when
 * it is edited, by Display and Controls, and by F2 in game. */
#include "filter_preview.h"
#include "sdl_filter.h"
#include "backends.h"
#include "home.h"
#include "home_choices.h"
#include "home_games.h"
#include "portable.h"
#include "session.h"
#include "settings.h"
#include "update_check.h"

/* SDL's entry point where a platform needs one (Windows: the command line in UTF-8; Android: the activity calls it). */
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_cpuinfo.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_messagebox.h>
#include <SDL3/SDL_stdinc.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(__linux__) && !defined(__ANDROID__)
#include <unistd.h>
#endif

#ifdef __ANDROID__
#include <SDL3/SDL_system.h>
#include <android/log.h>
#include <jni.h>
#include <pthread.h>
#include <stdint.h>
#include <unistd.h>

/* Android keeps no process's standard error: each line the launcher writes there (a session's report, a refusal) goes
 * to the system's log instead, tagged "the-oracles-project" (adb logcat -s the-oracles-project), and to a file in the
 * application's folder on the shared storage, beside the ROMs and reachable over USB, so that a player can send a
 * session's report without a computer: the-oracles-project.log for this run, the one before kept as
 * the-oracles-project.previous.log. */
static char log_path[1024];

static void *forward_stderr(void *opaque)
{
    FILE *in = fdopen((int)(intptr_t)opaque, "r");
    FILE *file = log_path[0] ? fopen(log_path, "w") : NULL;
    char line[1024];
    while (in && fgets(line, sizeof line, in)) {
        __android_log_write(ANDROID_LOG_INFO, "the-oracles-project", line);
        if (file) { fputs(line, file); fflush(file); }   /* a line at a time: the file holds what was said if the system ends the process */
    }
    if (file) fclose(file);
    return NULL;
}

static void log_stderr(void)
{
    const char *base = SDL_GetAndroidExternalStoragePath();
    char dir[sizeof log_path];
    if (base && snprintf(dir, sizeof dir, "%s/", base) < (int)sizeof dir && !oracles_log_rotate(dir, (unsigned long)getpid(), log_path, sizeof log_path))
        log_path[0] = 0;
    int pipes[2];
    if (pipe(pipes) != 0) return;
    dup2(pipes[1], STDERR_FILENO);
    close(pipes[1]);
    setvbuf(stderr, NULL, _IOLBF, 0);
    pthread_t thread;
    if (pthread_create(&thread, NULL, forward_stderr, (void *)(intptr_t)pipes[0]) == 0) pthread_detach(thread);
}

/* A line of the Android activity's (OraclesActivity) for the log: the Java runtime's standard error is a copy of the
 * process's taken before the redirection above, so that its lines would not reach the log. */
JNIEXPORT void JNICALL Java_org_theoraclesproject_OraclesActivity_nativeLog(JNIEnv *env, jclass class, jstring line);
JNIEXPORT void JNICALL Java_org_theoraclesproject_OraclesActivity_nativeLog(JNIEnv *env, jclass class, jstring line)
{
    (void)class;
    const char *chars = line ? (*env)->GetStringUTFChars(env, line, NULL) : NULL;
    if (!chars) return;
    fprintf(stderr, "%s\n", chars);
    (*env)->ReleaseStringUTFChars(env, line, chars);
}
#endif

/* Whether log_stderr moved the standard error, to the log file or a console: SDL's own log then follows it. */
static int log_moved;
#if defined(_WIN32) || defined(__APPLE__)
static int log_to_file;   /* moved to the log file, where no one reads it as it comes */
#endif

#if defined(_WIN32) || defined(__APPLE__)
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#ifdef _WIN32
/* The console of the program that started the launcher, where it can be read: a window shown, or a pseudo console's
 * (Windows Terminal's, whose window is never shown); not one made without a window, or hidden (a program started
 * hidden that runs the launcher). */
static int console_shown(void)
{
    HWND window = GetConsoleWindow();
    char name[32];
    return window && (IsWindowVisible(window) || (GetClassNameA(window, name, sizeof name) && !strcmp(name, "PseudoConsoleWindow")));
}
#endif

/* Started from Explorer or the Finder, the launcher's standard error reaches no one: on Windows the executable opens no
 * console window (the windows subsystem), and the Finder gives a program /dev/null.  It then goes to
 * the-oracles-project.log in the folder of the player's data, beside settings.txt, the run before kept as
 * the-oracles-project.previous.log, unbuffered so that a crash leaves the lines before it.  Started from a terminal, or
 * with its standard error redirected (the tests), it stays there, as on Linux: on Windows, the console of the Command
 * Prompt or PowerShell that started it, its standard input too (--achievements-login's password), so that --help and a
 * refused option are seen there. */
static void log_stderr(void)
{
#ifdef _WIN32
    if (GetFileType(GetStdHandle(STD_ERROR_HANDLE)) != FILE_TYPE_UNKNOWN) return;   /* a file, a pipe or NUL */
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        if (console_shown()) {
            if (freopen("CONOUT$", "w", stderr)) setvbuf(stderr, NULL, _IONBF, 0);
            /* The standard handle too: a program of the windows subsystem has none, and the password's echo is turned off
             * on it (session_achievements.c). */
            if (freopen("CONIN$", "r", stdin)) SetStdHandle(STD_INPUT_HANDLE, (HANDLE)_get_osfhandle(_fileno(stdin)));
            log_moved = 1;
            return;
        }
        FreeConsole();
    }
    const unsigned long id = GetCurrentProcessId();
#else
    struct stat status;
    if (isatty(STDERR_FILENO) || (fstat(STDERR_FILENO, &status) == 0 && !S_ISCHR(status.st_mode))) return;
    const unsigned long id = (unsigned long)getpid();
#endif
    /* The folder without its portable tidying, which load_settings does once the log is open and so writes in it. */
    char dir[ORACLES_SETTINGS_PATH_LENGTH - 16], path[ORACLES_SETTINGS_PATH_LENGTH];
    const int rotated = oracles_sdl_user_dir(dir, sizeof dir) ? oracles_log_rotate(dir, id, path, sizeof path) : 0;
    if (!rotated || !freopen(path, "w", stderr)) return;
    setvbuf(stderr, NULL, _IONBF, 0);   /* the Windows C library has no line buffering */
    log_moved = log_to_file = 1;
    if (rotated == 2) fprintf(stderr, "oracles: %s" ORACLES_LOG_FILE " cannot be kept as the previous run's (another launcher writing it?): this run's log is %s\n", dir, path);
}
#endif

/* Whether why --play's game did not start is shown in a window too: where no one reads the standard error as it comes,
 * the log file's on Windows and macOS (a shortcut, a frontend), on Linux one that is not a terminal (a .desktop entry, a
 * frontend), but for SDL's drivers that show nothing (offscreen, dummy: the tests'). */
static int refusal_in_window(void)
{
#if defined(__linux__) && !defined(__ANDROID__)
    const char *driver = getenv("SDL_VIDEO_DRIVER");
    return !isatty(STDERR_FILENO) && !(driver && (!strcmp(driver, "offscreen") || !strcmp(driver, "dummy")));
#elif defined(_WIN32) || defined(__APPLE__)
    return log_to_file;
#else
    return 0;
#endif
}

#define SCREENSHOT_WIDTH 1920
#define SCREENSHOT_HEIGHT 1080

static int usage(void)
{
    fprintf(stderr, "usage: the-oracles-project [--rom PATH [--patch PATCH.bps [--joined-rom PATH]] | --play ages|seasons] [--save PATH] [--scale N] [--fullscreen] [--colour-correction on|off]\n"
                    "                           [--vsync auto|on|off] [--camera 1|2] [--mute] [--frames N] [--no-window] [--screenshot PATH.ppm]\n"
                    "                           [--record ROUTE] [--play ROUTE] [--diagnostics] [--native-renderer] [--enhanced] [--neighbours off|static (static)] [--continuous-transitions]\n"
                    "                           [--continuous-swim]   (the continuous transitions with Link swimming at the surface too; implies --continuous-transitions)\n"
                    "                           [--continuous-diagonal]   (the continuous transitions with a diagonal held carrying Link across their axis too; implies --continuous-transitions)\n"
                    "                           [--continuous-steps]   (the continuous transitions with Link taking a step a frame as the keys give it; implies --continuous-transitions)\n"
                    "                           [--continuous-line]   (a scroll starts at the line between two rooms, Link stands anywhere in a room and stops where the keys leave him; implies --continuous-steps)\n"
                    "                           [--swim-hold]   (swimming, a direction held swims at full speed where the game wants A tapped with the flippers, the direction with Ages' mermaid suit)\n"
                    "                           [--cheats no-damage,ammo,rupees]   (Ages, Seasons and their fan games: Link loses no heart, seeds and bombs are not used up, buying costs nothing;\n"
                    "                           a mod's prices still apply; an empty list for none)\n"
                    "                           [--text classic|compact]   (Enhanced, the Oracles and their fan games: the text box's lines in the font's own widths, at the game's pace)\n"
                    "                           [--text-box standard|wide]   (Enhanced, Ages, Seasons and the fan games: the game's box, or a wider one drawn by the port, 192 pixels of text)\n"
                    "                           [--text-size normal|large|xlarge]   (Enhanced: the text box three halves as large, in whole screen pixels, or twice)\n"
                    "                           [--text-speed classic|instant]   (the text letter by letter at the file screen's speed, or each line whole; A still turns the page)\n"
                    "                           [--advance-shop]   (Ages, Seasons and Oracles Combined: the shop the game keeps for the Game Boy Advance opened, the Color's palettes kept)\n"
                    "                           [--flashes original|soft]   (the game's flashes as they are, or softened: the picture brightens and darkens more slowly\n"
                    "                           and flashes less often, in both profiles; the game itself unchanged)\n");
    fprintf(stderr, "                           [--zoom-out]   (Enhanced drawn back, 480x270 or 480x360 in 4:3, three rooms across outdoors; --fullscreen --scale 4 fills 1920x1080; --view far)\n"
                    "                           [--view near|medium|far]   (Enhanced: how much of the world it shows, in the screen's shape)\n"
                    "                           [--core sameboy|mgba]   (the core: Accurate, the reference, or Fast, lighter)\n");
    fprintf(stderr, "                           [--sound clean|console]   (Accurate: the sound without the console's pops when a game turns a sound off and on, or with them)\n"
                    "                           [--soundtrack DIR]   (Ages and Seasons: the MP3 files of DIR in place of the game's songs, mus_overworld.mp3 and the others)\n"
                    "                           [--aspect auto|16:9|4:3]   (the view's shape: the screen's, or the one named)\n"
                    "                           [--screen-margin off|auto|small|large]   (the band of the screen kept to, for this run: the whole screen,\n"
                    "                           clear of a cutout Android reports above or below, or 24 or 48 dp clear at the top and the bottom)\n");
    fprintf(stderr, "                           [--unvisited-rooms shown|hidden|dungeons|visited]   (Enhanced: every room around Link drawn, or in a dungeon his room alone, as in\n"
                    "                           the game, and with hidden the rooms he has never entered kept dark elsewhere, as on the game's map; with visited those\n"
                    "                           kept dark everywhere, dungeons included, as the dungeon's map fills in)\n");
    fprintf(stderr, "                           [--screen-edge off|dim|outline]   (Enhanced: the screen in play marked, the rooms around it dimmed or a faint line around it)\n"
                    "                           [--ghosts auto|1|2]   (Enhanced: the ghosts preparing the rooms around at once, for this run; auto: two on four processor threads or more)\n"
                    "                           [--mods DIR]...   (a mod in Lua, run during the game, --mods repeated for up to 8; its conversations hold the keys and draw over the screen)\n"
                    "                           [--start-at-house NAME]   (with --mods: every file of the save starts in front of the house NAME, or MOD/NAME)\n"
                    "                           [--language en|en-eu|fr|de|it|es|ja|pl|pt-br|zh-cn|zh-tw|ko [--eu-rom FILE|DIR] [--language-pack FILE]]   (Ages or Seasons in a\n"
                    "                           language of the European ROM, its English or its official translations, in Japanese (ja) from the Japanese ROM, in Polish (pl),\n"
                    "                           Kaxus's fan translation, from the Polish ROM or its patch, in Brazilian Portuguese (pt-br), Kl3b1nh0's fan translation 1.0,\n"
                    "                           from the Brazilian Portuguese ROM or its patch, in Chinese, simplified (zh-cn) or traditional (zh-tw), the Chinese fan\n"
                    "                           translation, from the Chinese ROM or its patch with the Japanese ROM beside it, or in Korean (ko), Herrero and team's\n"
                    "                           fan translation, from the Korean ROM or its patch, which --eu-rom then names, a file or a directory where it is found;\n"
                    "                           its pack read, or written once extracted;\n"
                    "                           a fan game with --patch: its texts that are the US game's, the European ROM being its Oracle's; not in Japanese nor in a fan\n"
                    "                           translation)\n"
                    "                           [--item-hotkeys=off|use|equip]   (item hotkeys: four keys that use or equip an item without the menu, for this run; the slots and the keys are remembered)\n"
                    "                           [--pretend-slow]   (each game in Enhanced counts as one that ran slowly: the home screen suggests a lighter quality)\n"
                    "       --patch: a fan game, the BPS patch applied to --rom in memory at each start; its save beside the patch\n"
                    "       --joined-rom: with --patch, a ROM joined after --rom before the patch applies (Oracles Combined: --rom Ages' European ROM,\n"
                    "       --joined-rom Seasons')\n"
                    "       --play ages|seasons, without --rom: the game as the home screen's Start game starts it (its ROM, save, Display, Controls,\n"
                    "       pause menu), the launcher ending with it; --scale and --fullscreen for this run, --frames and --screenshot too\n"
                    "       without --rom, the home screen opens; the game options apply to the games it starts, --record to the first,\n"
                    "       --language-pack to none: each game keeps its pack beside settings.txt\n");
    fprintf(stderr, "       the-oracles-project --launcher-screenshot PATH.ppm [--launcher-size WxH] [--launcher-input up,down,left,right,ok,back,slow,key,pad,android,moonrise,combined,mods,import,imported,reminder,notice,play,seasons]\n"
                    "                           [--launcher-frame GAME.ppm]\n"
                    "                           (the home screen drawn offscreen, 1920x1080 by default, and written as a PPM, Display's sizes those\n"
                    "                           of a screen that size; with a game's image\n"
                    "                           from --screenshot, the pause menu over it, as the game's window shows it, the image taken at its size:\n"
                    "                           twice the view's, or four times, where the floating panels stand at half or three quarters of the\n"
                    "                           game's scale, the pause then drawn over an image that large; slow: the return from a\n"
                    "                           game that ran slowly, its toast suggesting something lighter; key, pad: the device used last,\n"
                    "                           which the key hints follow; android: the screens as Android has them; moonrise, combined: over the\n"
                    "                           game's image, the pause of that fan game rather than Ages'; reminder: over the game's\n"
                    "                           image, the reminder that names the menu's key in place of the pause; play: the pause of a game --play\n"
                    "                           started, Quit game in place of Quit to launcher; seasons: Seasons' pause rather than Ages')\n");
    return 2;
}

typedef struct launcher_options {
    int window_given;                /* --scale or --fullscreen: the window of the games the home screen starts */
    const char *screenshot, *inputs, *frame;
    int width, height;
    const char *update_source;       /* --update-check-url: the update check's answer read from a file, or asked of another address */
    const char *achievements_login;  /* --achievements-login: the RetroAchievements account to log in, for the developer */
    OraclesHomeCommand game;         /* --play ages|seasons without --rom: the game started as the home screen would */
} launcher_options;

/* --play's game, whatever the case of its letters: ORACLES_HOME_STAY for none. */
static OraclesHomeCommand play_game(const char *name)
{
    return !SDL_strcasecmp(name, "ages") ? ORACLES_HOME_START_AGES : !SDL_strcasecmp(name, "seasons") ? ORACLES_HOME_START_SEASONS : ORACLES_HOME_STAY;
}

/* Returns 0 when the arguments are understood. */
static int parse(int argc, char **argv, OraclesSessionOptions *o, launcher_options *l)
{
    for (int i = 1; i < argc; i++) {
        const int more = i + 1 < argc;
        if (!strcmp(argv[i], "--rom") && more) o->rom_path = argv[++i];
        else if (!strcmp(argv[i], "--patch") && more) o->patch_path = argv[++i];
        else if (!strcmp(argv[i], "--joined-rom") && more) o->joined_path = argv[++i];
        else if (!strcmp(argv[i], "--save") && more) o->save_path = argv[++i];
        else if (!strcmp(argv[i], "--scale") && more) { o->sdl.scale = (unsigned)strtoul(argv[++i], NULL, 10); l->window_given = 1; }
        else if (!strcmp(argv[i], "--fullscreen")) { o->sdl.fullscreen = 1; l->window_given = 1; }
        else if (!strcmp(argv[i], "--colour-correction") && more) o->colour_option = argv[++i];
        else if (!strcmp(argv[i], "--vsync") && more) o->vsync_option = argv[++i];
        else if (!strcmp(argv[i], "--camera") && more) {
            const char *camera = argv[++i];
            if (strcmp(camera, "1") != 0 && strcmp(camera, "2") != 0) return 1;
            o->camera_profile = atoi(camera);
        }
        else if (!strcmp(argv[i], "--mute")) o->mute = 1;
        else if (!strcmp(argv[i], "--frames") && more) o->frames = (uint32_t)strtoul(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--no-window")) o->no_window = 1;
        else if (!strcmp(argv[i], "--pretend-slow")) o->pretend_slow = 1;
        else if (!strcmp(argv[i], "--screenshot") && more) o->screenshot = argv[++i];
        else if (!strcmp(argv[i], "--record") && more) o->record_path = argv[++i];
        else if (!strcmp(argv[i], "--play") && more) o->play_path = argv[++i];
        else if (!strcmp(argv[i], "--diagnostics")) o->diagnostics = 1;
        else if (!strcmp(argv[i], "--native-renderer")) o->native_renderer = 1;
        else if (!strcmp(argv[i], "--enhanced")) o->enhanced = 1;
        else if (!strcmp(argv[i], "--neighbours") && more) {
            /* The objects of the neighbouring rooms: off, or their state of apparition. */
            const char *level = argv[++i];
            if (!strcmp(level, "static")) { o->neighbour_objects = 1; o->enhanced = 1; }
            else if (!strcmp(level, "off")) o->neighbour_objects = 0;
            else return 1;
        }
        else if (!strcmp(argv[i], "--continuous-transitions")) { o->continuous_transitions = 1; o->enhanced = 1; }
        else if (!strcmp(argv[i], "--continuous-swim")) { o->continuous_swim = o->continuous_transitions = 1; o->enhanced = 1; }
        else if (!strcmp(argv[i], "--continuous-diagonal")) { o->continuous_diagonal = o->continuous_transitions = 1; o->enhanced = 1; }
        else if (!strcmp(argv[i], "--continuous-steps")) { o->continuous_steps = o->continuous_transitions = 1; o->enhanced = 1; }
        else if (!strcmp(argv[i], "--continuous-line")) { o->continuous_line = o->continuous_steps = o->continuous_transitions = 1; o->enhanced = 1; }
        else if (!strcmp(argv[i], "--swim-hold")) o->swim_hold = 1;
        else if (!strcmp(argv[i], "--advance-shop")) o->advance_shop = 1;
        else if (!strcmp(argv[i], "--cheats") && more) {
            if (oracles_cheats_parse(argv[++i], NULL, &o->cheats) != 0) return 1;
            o->cheats_given = 1;
        }
        else if (!strcmp(argv[i], "--text") && more) {
            const char *text = argv[++i];
            o->compact_text = !strcmp(text, "classic") ? 1 : !strcmp(text, "compact") ? 2 : 0;
            if (!o->compact_text) return 1;
        }
        else if (!strcmp(argv[i], "--text-speed") && more) {
            const char *speed = argv[++i];
            o->text_instant = !strcmp(speed, "classic") ? 1 : !strcmp(speed, "instant") ? 2 : 0;
            if (!o->text_instant) return 1;
        }
        else if (!strcmp(argv[i], "--flashes") && more) {
            const char *flashes = argv[++i];
            o->flashes = !strcmp(flashes, "original") ? 1 : !strcmp(flashes, "soft") ? 2 : 0;
            if (!o->flashes) return 1;
        }
        else if (!strcmp(argv[i], "--text-size") && more) {
            const char *size = argv[++i];
            o->text_size = !strcmp(size, "normal") ? 1 : !strcmp(size, "large") ? 2 : !strcmp(size, "xlarge") ? 3 : 0;
            if (!o->text_size) return 1;
        }
        else if (!strcmp(argv[i], "--screen-edge") && more) {
            const char *edge = argv[++i];
            o->screen_edge = !strcmp(edge, "off") ? 1 : !strcmp(edge, "dim") ? 2 : !strcmp(edge, "outline") ? 3 : 0;
            if (!o->screen_edge) return 1;
        }
        else if (!strcmp(argv[i], "--unvisited-rooms") && more) {
            const char *rooms = argv[++i];
            o->unvisited_hidden = !strcmp(rooms, "shown") ? 1 : !strcmp(rooms, "hidden") ? 2 : !strcmp(rooms, "dungeons") ? 3 : !strcmp(rooms, "visited") ? 4 : 0;
            if (!o->unvisited_hidden) return 1;
        }
        else if (!strcmp(argv[i], "--text-box") && more) {
            const char *box = argv[++i];
            o->text_box_wide = !strcmp(box, "standard") ? 1 : !strcmp(box, "wide") ? 2 : 0;
            if (!o->text_box_wide) return 1;
        }
        else if (!strcmp(argv[i], "--zoom-out")) { o->zoom_out = 1; o->enhanced = 1; o->view = 3; }
        else if (!strcmp(argv[i], "--view") && more) {
            const char *name = argv[++i];
            o->view = !strcmp(name, "near") ? 1 : !strcmp(name, "medium") ? 2 : !strcmp(name, "far") ? 3 : 0;
            if (!o->view) return 1;
            o->enhanced = 1;
        }
        else if (!strcmp(argv[i], "--core") && more) {
            const char *name = argv[++i];
            o->core = 0;
            for (int c = 0; c < 2; c++) if (!strcmp(name, oracles_settings_core_names[c])) o->core = c + 1;
            if (!o->core) return 1;
        }
        else if (!strcmp(argv[i], "--sound") && more) {
            const char *name = argv[++i];
            o->sound = !strcmp(name, "clean") ? 1 : !strcmp(name, "console") ? 2 : 0;
            if (!o->sound) return 1;
        }
        else if (!strcmp(argv[i], "--soundtrack") && more) o->soundtrack_dir = argv[++i];
        else if (!strcmp(argv[i], "--ghosts") && more) {
            const char *name = argv[++i];
            o->ghosts = !strcmp(name, "auto") ? 1 : !strcmp(name, "1") ? 2 : !strcmp(name, "2") ? 3 : 0;
            if (!o->ghosts) return 1;
        }
        else if (!strcmp(argv[i], "--aspect") && more) {
            const char *name = argv[++i];
            o->aspect = 0;
            for (int a = 0; a < 3; a++) if (!strcmp(name, oracles_settings_aspect_names[a])) o->aspect = a + 1;
            if (!o->aspect) return 1;
        }
        else if (!strcmp(argv[i], "--screen-margin") && more) {
            const char *name = argv[++i];
            o->screen_margin = 0;
            for (int m = 0; m < ORACLES_SCREEN_MARGINS; m++) if (!strcmp(name, oracles_screen_margin_names[m])) o->screen_margin = m + 1;
            if (!o->screen_margin) return 1;
        }
        else if (!strcmp(argv[i], "--mods") && i + 1 < argc) { if (o->mods_count == 8u) return 1; o->mods_dirs[o->mods_count++] = argv[++i]; }
        else if (!strcmp(argv[i], "--start-at-house") && more) o->start_house = argv[++i];
        else if (!strcmp(argv[i], "--language") && more) o->language = argv[++i];
        else if (!strcmp(argv[i], "--eu-rom") && more) o->eu_rom_path = argv[++i];
        else if (!strcmp(argv[i], "--language-pack") && more) o->language_pack = argv[++i];
        else if (!strncmp(argv[i], "--item-hotkeys=", 15)) o->hotkeys_option = argv[i] + 15;
        else if (!strcmp(argv[i], "--launcher-screenshot") && more) l->screenshot = argv[++i];
        else if (!strcmp(argv[i], "--launcher-size") && more) { if (sscanf(argv[++i], "%dx%d", &l->width, &l->height) != 2) return 1; }
        else if (!strcmp(argv[i], "--launcher-input") && more) l->inputs = argv[++i];
        else if (!strcmp(argv[i], "--launcher-frame") && more) l->frame = argv[++i];
        else if (!strcmp(argv[i], "--update-check-url") && more) l->update_source = argv[++i];   /* for the tests: not in the usage */
        /* RetroAchievements, for the developer until the launcher has their pages: not in the usage. */
        else if (!strcmp(argv[i], "--achievements-login") && more) l->achievements_login = argv[++i];
        else if (!strcmp(argv[i], "--achievements-offline") && more) o->achievements_offline = argv[++i];
        else return 1;
    }
    /* --play names a route to replay with --rom, a game without it. */
    if (o->play_path && !o->rom_path) {
        l->game = play_game(o->play_path);
        if (l->game == ORACLES_HOME_STAY) {
            fprintf(stderr, "oracles: --play %s: the game is ages or seasons (a route replays with --rom)\n", o->play_path);
            return 1;
        }
        o->play_path = NULL;
    } else if (o->play_path && play_game(o->play_path) != ORACLES_HOME_STAY) {
        fprintf(stderr, "oracles: --play %s starts the game the launcher has chosen for it: not with --rom\n", o->play_path);
        return 1;
    }
    if (o->sdl.scale == 0 || o->sdl.scale > 16) return 1;
    if (o->colour_option && strcmp(o->colour_option, "on") != 0 && strcmp(o->colour_option, "off") != 0) return 1;
    if (o->vsync_option && strcmp(o->vsync_option, "on") != 0 && strcmp(o->vsync_option, "off") != 0 && strcmp(o->vsync_option, "auto") != 0) return 1;
    if (o->start_house && (!o->mods_count || o->play_path)) return 1;
    if (o->hotkeys_option && strcmp(o->hotkeys_option, "off") != 0 && strcmp(o->hotkeys_option, "use") != 0 && strcmp(o->hotkeys_option, "equip") != 0) return 1;
    if (l->width <= 0 || l->height <= 0 || l->width > 16384 || l->height > 16384) return 1;
    /* Without a window there is no home screen, and a save, a route to play, a frame count or a screenshot belong to
     * the game --rom starts: the home screen's games have their own save and no end.  The view and gameplay options
     * stay, and --record records the first game the home screen starts.  The one game --play starts ends the launcher:
     * a frame count and a screenshot hold for it. */
    if (!o->rom_path && (o->no_window || o->save_path || o->patch_path || ((o->frames || o->screenshot) && l->game == ORACLES_HOME_STAY))) return 1;
    if (o->joined_path && !o->patch_path) return 1;
    /* The update check is the home screen's: a game --rom or --play starts asks nothing. */
    if ((o->rom_path || l->game != ORACLES_HOME_STAY) && l->update_source) return 1;
    if (l->achievements_login && (o->rom_path || o->no_window || l->screenshot || l->game != ORACLES_HOME_STAY)) return 1;
    if (l->game != ORACLES_HOME_STAY && l->screenshot) return 1;
    return 0;
}

/* Remembered choices: defaults, then the settings file.  The command line's --colour-correction, --vsync and --camera
 * are in the session's options: they hold for the games of this run and are never written. */
static void load_settings(oracles_settings *prefs, const OraclesSessionOptions *o)
{
    memset(prefs, 0, sizeof *prefs);
    oracles_settings_defaults(prefs);
    if (!o->no_window) {
        char dir[ORACLES_SETTINGS_PATH_LENGTH - 16];
        if (oracles_sdl_settings_dir(dir, sizeof dir)) snprintf(prefs->path, sizeof prefs->path, "%ssettings.txt", dir);
        /* A ROM's or a patch's path is read against the executable's folder when relative, and written relative to it
         * in the portable mode, where the folder may move. */
        const char *exe_dir = SDL_GetBasePath();
        if (oracles_portable_available(exe_dir)) snprintf(prefs->exe_dir, sizeof prefs->exe_dir, "%s", exe_dir);
        prefs->paths_relative = oracles_user_dir_chosen() == ORACLES_USER_DIR_PORTABLE;
#ifdef __ANDROID__
        /* The mods in the application's folder on the shared storage, beside the ROMs' copies, reachable over USB:
         * settings.txt's folder is private. */
        const char *shared = SDL_GetAndroidExternalStoragePath();
        if (shared && prefs->path[0]) snprintf(prefs->mods_path, sizeof prefs->mods_path, "%s/mods", shared);
#endif
    }
    oracles_settings_load(prefs);
    oracles_sdl_log_start(log_moved);
    oracles_sdl_filter_start(oracles_settings_filter_names[prefs->filter]);
    oracles_filter_preview_files(prefs);
    oracles_home_resolve_menu_pad(prefs);
    /* A first opening takes the device's quality: what weighs on it set for it, Display's Quality to change. */
    if (prefs->first_run) {
        const OraclesQuality quality = oracles_settings_default_quality(oracles_sdl_fullscreen_only(), SDL_GetNumLogicalCPUCores(), SDL_GetSystemRAM());
        oracles_settings_apply_quality(prefs, quality);
        fprintf(stderr, "oracles: a first opening: the %s quality, for %d processor threads and %d MB\n", oracles_settings_quality_names[quality],
                SDL_GetNumLogicalCPUCores(), SDL_GetSystemRAM());
    }
}

int main(int argc, char **argv)
{
#if defined(__ANDROID__) || defined(_WIN32) || defined(__APPLE__)
    log_stderr();
#endif
#if defined(__linux__) && !defined(__ANDROID__)
    /* X11 first on a Wayland desktop that has XWayland, as SDL 2 had it: SDL 3 would take Wayland where the compositor
     * has fifo-v1, and there a window that does not ask for the display's pixel density is drawn at one pixel a point
     * and stretched by the compositor, text and pixels blurred at 125 % or 150 %.  Elsewhere SDL chooses, a console
     * without X or Wayland (KMSDRM) included; SDL_VIDEO_DRIVER in the environment still chooses. */
    if (getenv("WAYLAND_DISPLAY") && getenv("DISPLAY")) SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "x11,wayland");
#endif
#ifdef __ANDROID__
    /* Landscape either way up: SDL would otherwise let a resizable window follow the device, portrait on a phone. */
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    /* Back is the launcher's Escape (SDLK_AC_BACK), not the end of the activity. */
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
#endif
    OraclesSessionOptions options;
    oracles_session_defaults(&options);
    launcher_options launcher = { 0, NULL, NULL, NULL, SCREENSHOT_WIDTH, SCREENSHOT_HEIGHT, NULL, NULL, ORACLES_HOME_STAY };
    if (parse(argc, argv, &options, &launcher) != 0) return usage();
    /* The settings are allocated: they hold a path per game. */
    oracles_settings *prefs = malloc(sizeof *prefs);
    if (!prefs) { fprintf(stderr, "oracles: out of memory\n"); return 1; }
    load_settings(prefs, &options);
    static OraclesHomeGames games;   /* with a refused path per game: kept off the stack */
    games.settings = prefs;
    games.options = &options;
#ifdef ORACLES_RETROACHIEVEMENTS
    games.achievements_on = prefs->achievements;
#endif
    games.window_from_command_line = launcher.window_given;
    OraclesHomeHost host;
    oracles_home_games_host(&games, &host);
    int status;
    if (launcher.achievements_login) status = oracles_session_achievements_login(prefs, launcher.achievements_login, options.achievements_offline);
    else if (launcher.screenshot) {
        /* A capture reads the settings (the games' ROMs) and never writes them, and asks for no update but the answer
         * --update-check-url gives, waited for so that the capture shows it. */
        if (launcher.update_source && prefs->update_check) {
            oracles_update_check_start(launcher.update_source, ORACLES_PRODUCT_VERSION);
            oracles_update_check_wait(ORACLES_UPDATE_TIMEOUT_MS + 2000);
        } else if (launcher.update_source) fprintf(stderr, "oracles: update check: off (update_check=off)\n");
        char error[256];
        status = oracles_home_screenshot(&host, launcher.screenshot, launcher.width, launcher.height, launcher.inputs, launcher.frame, error, sizeof error);
        if (status) fprintf(stderr, "oracles: %s\n", error);
    } else if (options.rom_path) {
        oracles_settings_store(prefs); /* also writes the defaults the first time, so they can be edited */
        if (options.enhanced && !options.no_window) {   /* the view's shape, and the screen far fits to */
            options.screen_4_3 = oracles_session_view_4_3(&options, prefs, NULL);
            oracles_session_far_screen(&options, prefs, NULL, &options.screen_w, &options.screen_h, &options.screen_margin_lines);
        }
        OraclesSessionResult result;
        status = oracles_session_run(&options, prefs, &result);
    } else if (launcher.game != ORACLES_HOME_STAY) {
        /* The home screen's game without it, and without the update check, whose answer no screen would show. */
        oracles_settings_store(prefs);
        char error[512];
        status = oracles_home_play(&host, launcher.game, &prefs->launcher_width, &prefs->launcher_height, error, sizeof error);
        /* The standard error says why already (SDL's failure, without a reason here). */
        if (status && refusal_in_window())
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The Oracles Project", error[0] ? error : "The game did not start: the log says why.", NULL);
        oracles_settings_store(prefs);
    } else {
        oracles_settings_store(prefs);
        /* Asked once a run, in the background: the home screen never waits for it. */
        if (prefs->update_check) oracles_update_check_start(launcher.update_source ? launcher.update_source : oracles_update_default_url(), ORACLES_PRODUCT_VERSION);
        else fprintf(stderr, "oracles: update check: off (update_check=off)\n");
        status = oracles_home_run(&host, &prefs->launcher_width, &prefs->launcher_height);
        oracles_settings_store(prefs);
    }
    free(prefs);
    return status;
}
