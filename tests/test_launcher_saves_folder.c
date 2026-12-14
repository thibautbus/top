/* Settings' Saves folder (saves_folder.h), on files in the folder the test's argument names, emptied first: two paths
 * the same file as written, or one name for a file system that ignores the case; a folder there or not; a game's
 * playthrough copied as one whole, its times kept, no temporary file left; where the new place has that game's files,
 * the same ones taken as copied, older ones sent to its Backups first and newer ones kept, never one file of each; a
 * folder and back, ending on the play made in the folder; a game's date its newest file's (a savestate, a game with
 * mods), the same date with other bytes keeping both; a pair given twice copied once; the same place copying nothing;
 * two games whose saves would take one name, the case not counted, refused before any copy; a copy that fails while
 * writing, after sending files to Backups or after naming copies, undoing all it did, no Backups folder left; a change
 * undone after it went through; a backup's name, with the folder's own separator; Windows' limits on a path's length,
 * which this test builds with on every system: a change that would write a file longer, refused before any is. */
#include "path_length.h"
#include "saves_folder.h"

#include <SDL3/SDL.h>

#include <stdio.h>
#include <string.h>
#include <utime.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

#define T0 1700000000   /* 14 Nov 2023 */
#define NOW 1800000000

static void put(const char *folder, const char *name, const char *text, time_t when)
{
    char path[1100];
    snprintf(path, sizeof path, "%s/%s", folder, name);
    CHECK(SDL_SaveFile(path, text, strlen(text)));
    struct utimbuf times = { when, when };
    CHECK(utime(path, &times) == 0);
}

static int holds(const char *folder, const char *name, const char *text)
{
    char path[1100];
    snprintf(path, sizeof path, "%s/%s", folder, name);
    size_t length = 0;
    void *there = SDL_LoadFile(path, &length);
    const int same = there && length == strlen(text) && !memcmp(there, text, length);
    SDL_free(there);
    return same;
}

static int there(const char *folder, const char *name)
{
    char path[1100];
    snprintf(path, sizeof path, "%s/%s", folder, name);
    return SDL_GetPathInfo(path, NULL);
}

static time_t date(const char *folder, const char *name)
{
    char path[1100];
    snprintf(path, sizeof path, "%s/%s", folder, name);
    SDL_PathInfo info;
    return SDL_GetPathInfo(path, &info) ? (time_t)SDL_NS_TO_SECONDS(info.modify_time) : 0;
}

static unsigned files_in(const char *folder)
{
    int count = 0;
    char **names = SDL_GlobDirectory(folder, NULL, 0, &count);
    SDL_free(names);
    return (unsigned)count;
}

static SDL_EnumerationResult SDLCALL removed(void *userdata, const char *dirname, const char *fname)
{
    (void)userdata;
    char path[2048];
    snprintf(path, sizeof path, "%s%s", dirname, fname);
    SDL_PathInfo info;
    if (SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY) SDL_EnumerateDirectory(path, removed, NULL);
    SDL_RemovePath(path);
    return SDL_ENUM_CONTINUE;
}

/* A clean folder `name` under `root`, into `out`. */
static void fresh(const char *root, const char *name, char *out, size_t capacity)
{
    snprintf(out, capacity, "%s/%s", root, name);
    SDL_EnumerateDirectory(out, removed, NULL);
    SDL_RemovePath(out);
    CHECK(SDL_CreateDirectory(out));
}

/* One game moved from `from`/NAME.sav to `to`/NAME.sav. */
static int move_one(const char *from, const char *to, const char *name, OraclesSavesCopy *copy)
{
    char a[1100], b[1100];
    snprintf(a, sizeof a, "%s/%s.sav", from, name);
    snprintf(b, sizeof b, "%s/%s.sav", to, name);
    const char *const f[1] = { a }, *const t[1] = { b };
    const int ok = oracles_saves_copy(f, t, 1, NOW, copy);
    oracles_saves_release(copy);
    return ok;
}

static void paths(void)
{
    CHECK(oracles_saves_same_path("D:\\Games\\saves/Ages.sav", "D:/Games/saves\\Ages.sav"));
    CHECK(!oracles_saves_same_path("/media/sam/saves/Ages.sav", "/media/sam/saves/Seasons.sav"));
    CHECK(!oracles_saves_same_path("/media/sam/saves/Ages.sav", "/media/sam/saves/Ages.sav.bak"));
    /* The same file as written; one name where the case does not count, on every system. */
    CHECK(!oracles_saves_same_path("D:\\Games\\AGES.sav", "d:\\games\\ages.SAV") && oracles_saves_same_name("D:\\Games\\AGES.sav", "d:/games/ages.SAV"));
    CHECK(!oracles_saves_same_name("/media/sam/AGES.sav", "/media/sam/Seasons.sav"));
    CHECK(!strcmp(oracles_saves_extensions[0], ".sav") && !strcmp(oracles_saves_extensions[1], ".state") && !strcmp(oracles_saves_extensions[4], ".mods.store"));
    /* A backup's name in Backups, joined with that folder's own separator: Windows' '\\', else '/'. */
    char backup[256];
    CHECK(oracles_saves_backup_name("D:\\Games\\saves\\Backups", "Ages.mods.sav", " 2026-11-27 10-05", 1, backup, sizeof backup)
          && !strcmp(backup, "D:\\Games\\saves\\Backups\\Ages.mods 2026-11-27 10-05.sav"));
    CHECK(oracles_saves_backup_name("D:\\Games\\saves\\Backups", "Ages.sav", " 2026-11-27 10-05", 2, backup, sizeof backup)
          && !strcmp(backup, "D:\\Games\\saves\\Backups\\Ages 2026-11-27 10-05 (2).sav"));
    CHECK(oracles_saves_backup_name("/media/sam/saves/Backups", "Ages.state", " 2026-11-27 10-05", 1, backup, sizeof backup)
          && !strcmp(backup, "/media/sam/saves/Backups/Ages 2026-11-27 10-05.state"));
    CHECK(!oracles_saves_backup_name("/media/sam/saves/Backups", "Ages.state", " 2026-11-27 10-05", 1, backup, 20));
}

static void copies(const char *root)
{
    char roms[512], saves[512];
    OraclesSavesCopy copy;
    fresh(root, "roms", roms, sizeof roms);
    fresh(root, "saves", saves, sizeof saves);
    CHECK(oracles_saves_folder_there(saves) && !oracles_saves_folder_there("") && !oracles_saves_folder_there(NULL));
    put(roms, "Ages.gbc", "rom", T0);
    char rom[600];
    snprintf(rom, sizeof rom, "%s/Ages.gbc", roms);
    CHECK(!oracles_saves_folder_there(rom));

    /* Into an empty place: the game's three files, their times kept, no temporary file. */
    put(roms, "Ages.sav", "ages", T0);
    put(roms, "Ages.state", "ages state", T0 + 5);
    put(roms, "Ages.mods.sav", "ages mods", T0 + 9);
    CHECK(move_one(roms, saves, "Ages", &copy) && copy.copied == 1u && !copy.backed && !copy.kept);
    CHECK(holds(saves, "Ages.sav", "ages") && holds(saves, "Ages.state", "ages state") && holds(saves, "Ages.mods.sav", "ages mods"));
    CHECK(date(saves, "Ages.sav") == T0 && date(saves, "Ages.state") == T0 + 5 && files_in(saves) == 3u);
    CHECK(holds(roms, "Ages.sav", "ages"));
    /* Again: the same files there, taken as copied, nothing moved. */
    CHECK(move_one(roms, saves, "Ages", &copy) && copy.copied == 1u && !copy.backed && !copy.kept && files_in(saves) == 3u);

    /* A newer save there alone (another emulator's): kept with nothing of the old place beside it, no savestate. */
    char only[512];
    fresh(root, "only", only, sizeof only);
    put(only, "Ages.sav", "retroarch, later", T0 + 3600);
    CHECK(move_one(roms, only, "Ages", &copy) && copy.kept == 1u && !copy.copied && !strcmp(copy.kept_name, "Ages.sav"));
    CHECK(copy.kept_there == T0 + 3600 && copy.kept_here == T0 + 9);   /* the newest file here: its game with mods' save */
    CHECK(holds(only, "Ages.sav", "retroarch, later") && !there(only, "Ages.state") && !there(only, "Ages.mods.sav") && files_in(only) == 1u);

    /* An older play there: its files to its Backups, under their names and the time, then the game's copied whole. */
    char older[512], backups[600];
    fresh(root, "older", older, sizeof older);
    put(older, "Ages.sav", "older play", T0 - 3600);
    put(older, "Ages.mods.state", "older mods state", T0 - 3600);
    CHECK(move_one(roms, older, "Ages", &copy) && copy.copied == 1u && copy.backed == 1u && !copy.kept);
    CHECK(holds(older, "Ages.sav", "ages") && holds(older, "Ages.state", "ages state") && !there(older, "Ages.mods.state"));
    snprintf(backups, sizeof backups, "%s/Backups", older);
    CHECK(files_in(backups) == 2u);
    const struct tm *local = localtime(&(time_t){ NOW });
    char stamped[64];
    strftime(stamped, sizeof stamped, "Ages %Y-%m-%d %H-%M.sav", local);
    CHECK(holds(backups, stamped, "older play"));
    strftime(stamped, sizeof stamped, "Ages.mods %Y-%m-%d %H-%M.state", local);
    CHECK(holds(backups, stamped, "older mods state"));

    /* A folder and back: the play made in the folder ends beside the ROM, the one from before in Backups there. */
    put(saves, "Ages.sav", "played in the folder", T0 + 7200);
    CHECK(move_one(saves, roms, "Ages", &copy) && copy.copied == 1u && copy.backed == 1u);
    CHECK(holds(roms, "Ages.sav", "played in the folder") && date(roms, "Ages.sav") == T0 + 7200);
    snprintf(backups, sizeof backups, "%s/Backups", roms);
    strftime(stamped, sizeof stamped, "Ages %Y-%m-%d %H-%M.sav", local);
    CHECK(holds(backups, stamped, "ages"));

    /* The same place, spelled with the other separator: nothing to copy. */
    char a[1100], b[1100];
    snprintf(a, sizeof a, "%s/Ages.sav", roms);
    snprintf(b, sizeof b, "%s\\Ages.sav", roms);
    const char *const same_from[1] = { a }, *const same_to[1] = { b };
    CHECK(oracles_saves_copy(same_from, same_to, 1, NOW, &copy) && !copy.copied && !copy.kept && !copy.backed);
    oracles_saves_release(&copy);
}

/* Two games whose saves would be Ages.sav and ages.sav in one folder: refused before any copy, on every system. */
static void clash(const char *root)
{
    char one[512], two[512], target[512], fa[1100], fb[1100], ta[1100], tb[1100];
    OraclesSavesCopy copy;
    fresh(root, "clash-one", one, sizeof one);
    fresh(root, "clash-two", two, sizeof two);
    fresh(root, "clash-target", target, sizeof target);
    put(one, "Ages.sav", "ages", T0);
    put(two, "ages.sav", "a fan game named ages", T0);
    snprintf(fa, sizeof fa, "%s/Ages.sav", one);
    snprintf(fb, sizeof fb, "%s/ages.sav", two);
    snprintf(ta, sizeof ta, "%s/Ages.sav", target);
    snprintf(tb, sizeof tb, "%s/ages.sav", target);
    const char *const f[2] = { fa, fb }, *const t[2] = { ta, tb };
    CHECK(!oracles_saves_copy(f, t, 2, NOW, &copy) && !strcmp(copy.clash, "Ages.sav") && !copy.copied && files_in(target) == 0u);
    oracles_saves_release(&copy);
}

/* A copy that fails while writing its temporary files, at the second game (its folder gone): the first game's
 * temporary files removed, its older files there left in place, nothing sent to Backups; the originals untouched. */
static void half_way(const char *root)
{
    char here[512], target[512], gone[512], fa[1100], fb[1100], ta[1100], tb[1100];
    OraclesSavesCopy copy;
    fresh(root, "half-here", here, sizeof here);
    fresh(root, "half-target", target, sizeof target);
    snprintf(gone, sizeof gone, "%s/unplugged", root);
    put(here, "Ages.sav", "ages", T0);
    put(here, "Ages.state", "ages state", T0);
    put(here, "Moonrise.sav", "moonrise", T0);
    put(target, "Ages.sav", "older there", T0 - 60);
    snprintf(fa, sizeof fa, "%s/Ages.sav", here);
    snprintf(fb, sizeof fb, "%s/Moonrise.sav", here);
    snprintf(ta, sizeof ta, "%s/Ages.sav", target);
    snprintf(tb, sizeof tb, "%s/Moonrise.sav", gone);
    const char *const f[2] = { fa, fb }, *const t[2] = { ta, tb };
    CHECK(!oracles_saves_copy(f, t, 2, NOW, &copy) && !strcmp(copy.failed, "Moonrise.sav") && copy.error[0] && !copy.stranded);
    oracles_saves_release(&copy);
    CHECK(holds(target, "Ages.sav", "older there") && date(target, "Ages.sav") == T0 - 60 && !there(target, "Ages.state"));
    CHECK(!there(target, "Ages.sav.part") && !there(target, "Ages.state.part") && !there(target, "Backups") && files_in(target) == 1u);
    CHECK(holds(here, "Ages.sav", "ages") && holds(here, "Moonrise.sav", "moonrise") && !oracles_saves_folder_there(gone));
}

/* The game's date is its newest file's: a newer savestate there keeps that play though its save is older; a newer
 * game with mods here wins over an older one there; F5 alone played in a folder comes back; the same date with other
 * bytes keeps both. */
static void dates(const char *root)
{
    char here[512], there_[512];
    OraclesSavesCopy copy;
    fresh(root, "dates-here", here, sizeof here);
    fresh(root, "dates-there", there_, sizeof there_);
    put(here, "Ages.sav", "save", T0 + 100);
    put(there_, "Ages.sav", "older save", T0);
    put(there_, "Ages.state", "newer savestate", T0 + 200);
    CHECK(move_one(here, there_, "Ages", &copy) && copy.kept == 1u && copy.kept_there == T0 + 200 && copy.kept_here == T0 + 100 && !copy.copied);
    CHECK(holds(there_, "Ages.sav", "older save") && holds(there_, "Ages.state", "newer savestate"));

    fresh(root, "dates-here", here, sizeof here);
    fresh(root, "dates-there", there_, sizeof there_);
    put(here, "Ages.sav", "save", T0);
    put(here, "Ages.mods.sav", "newer mods", T0 + 300);
    put(there_, "Ages.sav", "other save", T0 + 100);
    CHECK(move_one(here, there_, "Ages", &copy) && copy.copied == 1u && copy.backed == 1u && !copy.kept);
    CHECK(holds(there_, "Ages.sav", "save") && holds(there_, "Ages.mods.sav", "newer mods") && date(there_, "Ages.mods.sav") == T0 + 300);

    /* Only F5 in a folder, then back: the savestate's play comes back with its save. */
    fresh(root, "dates-here", here, sizeof here);
    fresh(root, "dates-there", there_, sizeof there_);
    put(here, "Ages.sav", "save", T0);
    put(here, "Ages.state", "state", T0);
    CHECK(move_one(here, there_, "Ages", &copy) && copy.copied == 1u);
    put(there_, "Ages.state", "state after F5", T0 + 500);
    CHECK(move_one(there_, here, "Ages", &copy) && copy.copied == 1u && copy.backed == 1u);
    CHECK(holds(here, "Ages.state", "state after F5") && holds(here, "Ages.sav", "save"));

    /* The same date, other bytes: both kept, said as such. */
    fresh(root, "dates-here", here, sizeof here);
    fresh(root, "dates-there", there_, sizeof there_);
    put(here, "Ages.sav", "this play", T0);
    put(there_, "Ages.sav", "that play", T0);
    CHECK(move_one(here, there_, "Ages", &copy) && copy.tied == 1u && !copy.kept && !copy.copied && !strcmp(copy.tied_name, "Ages.sav") && copy.tied_date == T0);
    CHECK(holds(here, "Ages.sav", "this play") && holds(there_, "Ages.sav", "that play") && !there(there_, "Backups"));
}

/* Two games playing one file (a patch chosen for two fan games): one copy, no failure. */
static void twice(const char *root)
{
    char here[512], target[512], from[1100], to[1100];
    OraclesSavesCopy copy;
    fresh(root, "twice-here", here, sizeof here);
    fresh(root, "twice-target", target, sizeof target);
    put(here, "Moonrise.sav", "moonrise", T0);
    snprintf(from, sizeof from, "%s/Moonrise.sav", here);
    snprintf(to, sizeof to, "%s/Moonrise.sav", target);
    const char *const f[2] = { from, from }, *const t[2] = { to, to };
    CHECK(oracles_saves_copy(f, t, 2, NOW, &copy) && copy.copied == 1u && !copy.clash[0] && holds(target, "Moonrise.sav", "moonrise"));
    oracles_saves_release(&copy);
}

/* A change that fails after sending the first game's older files to Backups (the second's Backups is a file), or after
 * naming the first game's copies (the second's save is a folder): every file back where it was, no copy, no temporary
 * file, no Backups folder left; and a change that went through, undone by its caller. */
static void undone(const char *root)
{
    char one[512], two[512], here[512], fa[1100], fb[1100], ta[1100], tb[1100], path[1100];
    OraclesSavesCopy copy;
    for (int stage = 0; stage < 3; stage++) {
        fresh(root, "undo-here", here, sizeof here);
        fresh(root, "undo-one", one, sizeof one);
        fresh(root, "undo-two", two, sizeof two);
        put(here, "Ages.sav", "ages", T0 + 100);
        put(here, "Ages.state", "ages state", T0 + 100);
        put(here, "Moonrise.sav", "moonrise", T0 + 100);
        put(one, "Ages.sav", "older ages", T0);
        if (stage == 0) {
            put(two, "Moonrise.sav", "older moonrise", T0);
            put(two, "Backups", "a file in the way", T0);
        } else if (stage == 1) {
            snprintf(path, sizeof path, "%s/Moonrise.sav", two);
            CHECK(SDL_CreateDirectory(path));
        }
        snprintf(fa, sizeof fa, "%s/Ages.sav", here);
        snprintf(fb, sizeof fb, "%s/Moonrise.sav", here);
        snprintf(ta, sizeof ta, "%s/Ages.sav", one);
        snprintf(tb, sizeof tb, "%s/Moonrise.sav", two);
        const char *const f[2] = { fa, fb }, *const t[2] = { ta, tb };
        const int ok = oracles_saves_copy(f, t, 2, NOW, &copy);
        if (stage == 2) {
            CHECK(ok && copy.backed == 1u && holds(one, "Ages.sav", "ages") && there(one, "Backups"));
            oracles_saves_undo(&copy);
        } else {
            CHECK(!ok && copy.failed[0] && !copy.stranded);
        }
        oracles_saves_release(&copy);
        CHECK(holds(one, "Ages.sav", "older ages") && date(one, "Ages.sav") == T0 && !there(one, "Ages.state") && !there(one, "Backups"));
        CHECK(!there(one, "Ages.sav.part") && !there(one, "Ages.state.part") && files_in(one) == 1u && !copy.stranded);
        CHECK(!there(two, "Moonrise.sav.part"));
        if (stage == 0) CHECK(holds(two, "Moonrise.sav", "older moonrise") && holds(two, "Backups", "a file in the way") && files_in(two) == 2u);
        else if (stage == 1) CHECK(files_in(two) == 1u);
        else CHECK(files_in(two) == 0u);
        CHECK(holds(here, "Ages.sav", "ages") && holds(here, "Moonrise.sav", "moonrise"));
    }
}

/* Two games replaced in one folder, then a failure at a third: both games' files back, the one Backups folder the
 * change made removed. */
static void undone_two(const char *root)
{
    char here[512], one[512], two[512], fa[1100], fb[1100], fc[1100], ta[1100], tb[1100], tc[1100], path[1100];
    OraclesSavesCopy copy;
    fresh(root, "two-here", here, sizeof here);
    fresh(root, "two-one", one, sizeof one);
    fresh(root, "two-two", two, sizeof two);
    put(here, "Ages.sav", "ages", T0 + 100);
    put(here, "Seasons.sav", "seasons", T0 + 100);
    put(here, "Moonrise.sav", "moonrise", T0 + 100);
    put(one, "Ages.sav", "older ages", T0);
    put(one, "Seasons.sav", "older seasons", T0);
    snprintf(path, sizeof path, "%s/Moonrise.sav", two);
    CHECK(SDL_CreateDirectory(path));   /* its copy cannot take its name */
    snprintf(fa, sizeof fa, "%s/Ages.sav", here);
    snprintf(fb, sizeof fb, "%s/Seasons.sav", here);
    snprintf(fc, sizeof fc, "%s/Moonrise.sav", here);
    snprintf(ta, sizeof ta, "%s/Ages.sav", one);
    snprintf(tb, sizeof tb, "%s/Seasons.sav", one);
    snprintf(tc, sizeof tc, "%s/Moonrise.sav", two);
    const char *const f[3] = { fa, fb, fc }, *const t[3] = { ta, tb, tc };
    CHECK(!oracles_saves_copy(f, t, 3, NOW, &copy) && !copy.stranded);
    oracles_saves_release(&copy);
    CHECK(holds(one, "Ages.sav", "older ages") && holds(one, "Seasons.sav", "older seasons") && !there(one, "Backups") && files_in(one) == 2u);
    CHECK(files_in(two) == 1u);
}

/* A change cut short while naming its copies: the game's save named there, its savestate not, a temporary file left.
 * The next change removes the temporary file and copies the savestate, the save there the same as here. */
static void cut_short(const char *root)
{
    char here[512], target[512];
    OraclesSavesCopy copy;
    fresh(root, "cut-here", here, sizeof here);
    fresh(root, "cut-target", target, sizeof target);
    put(here, "Ages.sav", "ages", T0);
    put(here, "Ages.state", "ages state", T0 + 10);
    put(target, "Ages.sav", "ages", T0);
    put(target, "Ages.state.part", "half a sav", T0 + 99);
    put(target, "Ages.mods.sav.part", "half a mods save", T0 + 99);
    CHECK(move_one(here, target, "Ages", &copy) && copy.copied == 1u && !copy.tied && !copy.kept && !copy.backed);
    CHECK(holds(target, "Ages.sav", "ages") && holds(target, "Ages.state", "ages state") && date(target, "Ages.state") == T0 + 10);
    CHECK(!there(target, "Ages.state.part") && !there(target, "Ages.mods.sav.part") && files_in(target) == 2u);
    /* A part there that differs is no copy cut short: the dates decide, as for any play. */
    put(target, "Ages.state", "another state", T0 + 5);
    CHECK(move_one(here, target, "Ages", &copy) && copy.backed == 1u && holds(target, "Ages.state", "ages state"));
}

/* `root`/`name` and a folder in it, `length` characters long all told; 0 when `root` is already too long for it. */
static int folder_of(const char *root, const char *name, size_t length, char *out, size_t capacity)
{
    char base[512];
    fresh(root, name, base, sizeof base);
    const size_t have = strlen(base) + 1u;
    if (have + 1u > length || length - have > 255u) return 0;
    char padding[256];
    memset(padding, 'p', length - have);
    padding[length - have] = 0;
    snprintf(out, capacity, "%s/%s", base, padding);
    /* Windows itself refuses a folder past 247 characters. */
    if (!SDL_CreateDirectory(out)) {
        fprintf(stderr, "skipped: no folder of %zu characters here\n", length);
        return 0;
    }
    return 1;
}

static void windows_lengths(const char *root)
{
    char path[300];
    CHECK(oracles_path_windows_units("C:\\Zo\xc3\xa9 \xe6\x97\xa5\xf0\x9f\x98\x80") == 10u);
    memset(path, 'a', 259);
    path[259] = 0;
    CHECK(!oracles_path_windows_too_long(path, 0) && oracles_path_windows_too_long(path, 1) && oracles_path_too_long(path, 1));
    path[247] = 0;
    CHECK(!oracles_path_windows_too_long(path, 1));
    memset(path, 'a', 299);
    path[299] = 0;
    memcpy(path, "\\\\?\\", 4);
    CHECK(!oracles_path_windows_too_long(path, 0));

    /* A folder of 230 characters: its saves fit and are copied there, but the backup of an older save in its Backups
     * would not, "Backups/NAME YYYY-MM-DD HH-MM.sav" adding 34. */
    char here[512], target[512];
    OraclesSavesCopy copy;
    fresh(root, "long-here", here, sizeof here);
    if (!folder_of(root, "long-target", 230u, target, sizeof target)) {
        fprintf(stderr, "skipped: %s too long for the path-length checks\n", root);
        return;
    }
    put(here, "Ages.sav", "ages", T0 + 100);
    CHECK(move_one(here, target, "Ages", &copy) && copy.copied == 1u && !copy.too_long && holds(target, "Ages.sav", "ages"));
    put(target, "Ages.sav", "older ages", T0);
    CHECK(!move_one(here, target, "Ages", &copy) && copy.too_long && !strcmp(copy.failed, "Ages.sav") && !copy.stranded);
    CHECK(holds(target, "Ages.sav", "older ages") && !there(target, "Backups") && !there(target, "Ages.sav.part") && files_in(target) == 1u);
    /* One of 250: no room for a copy's temporary name. */
    if (!folder_of(root, "longer-target", 250u, target, sizeof target)) return;
    CHECK(!move_one(here, target, "Ages", &copy) && copy.too_long && files_in(target) == 0u);
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: %s FOLDER\n", argv[0]); return 2; }
    SDL_EnumerateDirectory(argv[1], removed, NULL);
    SDL_CreateDirectory(argv[1]);
    paths();
    copies(argv[1]);
    clash(argv[1]);
    half_way(argv[1]);
    dates(argv[1]);
    twice(argv[1]);
    undone(argv[1]);
    undone_two(argv[1]);
    cut_short(argv[1]);
    windows_lengths(argv[1]);
    if (failures) fprintf(stderr, "%d failure(s)\n", failures);
    else printf("saves folder: all checks passed\n");
    return failures != 0;
}
