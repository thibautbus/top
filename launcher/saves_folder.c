#include "saves_folder.h"

#include "path_length.h"
#include "path_separator.h"

#include <SDL3/SDL.h>

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <utime.h>

const char *const oracles_saves_extensions[ORACLES_SAVES_FILES] = { ".sav", ".state", ".mods.sav", ".mods.state", ".mods.store" };

int oracles_saves_folder_there(const char *folder)
{
    SDL_PathInfo info;
    return folder && folder[0] && SDL_GetPathInfo(folder, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

static int same(const char *a, const char *b, int fold)
{
    for (;; a++, b++) {
        const int ca = *a == '\\' ? '/' : fold ? tolower((unsigned char)*a) : *a, cb = *b == '\\' ? '/' : fold ? tolower((unsigned char)*b) : *b;
        if (ca != cb) return 0;
        if (!ca) return 1;
    }
}

int oracles_saves_same_path(const char *a, const char *b) { return same(a, b, 0); }

int oracles_saves_same_name(const char *a, const char *b) { return same(a, b, 1); }

/* `save` with `extension` in place of its ".sav". */
static void beside(const char *save, const char *extension, char *out, size_t capacity)
{
    const size_t length = strlen(save);
    const size_t stem = length >= 4 && !strcmp(save + length - 4, ".sav") ? length - 4 : length;
    snprintf(out, capacity, "%.*s%s", (int)stem, save, extension);
}

static const char *name_of(const char *path) { return oracles_path_name(path); }

#define PATH 4300

/* One game's files at one place: which of the five there are (a mask), each one's time, and the game's date, its
 * newest file's: F5 writes the savestate alone, a game with mods its own files, the save staying as it was. */
typedef struct place {
    char paths[ORACLES_SAVES_FILES][PATH];
    unsigned there;
    SDL_Time times[ORACLES_SAVES_FILES];
    SDL_Time date;
} place;

static void look(const char *save, place *p)
{
    memset(p, 0, sizeof *p);
    for (unsigned e = 0; e < ORACLES_SAVES_FILES; e++) {
        beside(save, oracles_saves_extensions[e], p->paths[e], sizeof p->paths[e]);
        /* A temporary copy a change cut short left (NAME.ext.part, this change's names only): never a save, removed. */
        char part[PATH + 8];
        snprintf(part, sizeof part, "%s.part", p->paths[e]);
        SDL_PathInfo info;
        if (SDL_GetPathInfo(part, &info) && info.type == SDL_PATHTYPE_FILE && SDL_RemovePath(part)) fprintf(stderr, "oracles: %s, left by a copy cut short, removed\n", part);
        if (!SDL_GetPathInfo(p->paths[e], &info) || info.type != SDL_PATHTYPE_FILE) continue;
        p->there |= 1u << e;
        p->times[e] = info.modify_time;
        if (info.modify_time > p->date) p->date = info.modify_time;
    }
}

/* Whether two files hold the same bytes. */
static int same_bytes(const char *a, const char *b)
{
    size_t na = 0, nb = 0;
    void *da = SDL_LoadFile(a, &na), *db = da ? SDL_LoadFile(b, &nb) : NULL;
    const int equal = da && db && na == nb && !memcmp(da, db, na);
    SDL_free(da);
    SDL_free(db);
    return equal;
}

/* Whether each of `part`'s files is `whole`'s with the same bytes: the same play, or (`part` with fewer files) the
 * beginning of a copy a change cut short. */
static int part_of(const place *part, const place *whole)
{
    if (part->there & ~whole->there) return 0;
    for (unsigned e = 0; e < ORACLES_SAVES_FILES; e++)
        if ((part->there >> e & 1u) && !same_bytes(part->paths[e], whole->paths[e])) return 0;
    return 1;
}

/* `from` written whole to `to` (NAME.ext.part), dated `when` as `from` is: 1, or 0 with SDL's reason in `error`,
 * nothing of it left. */
static int write_part(const char *from, const char *to, SDL_Time when, char *error, size_t capacity)
{
    size_t size = 0;
    void *data = SDL_LoadFile(from, &size);
    if (!data) { snprintf(error, capacity, "%s", SDL_GetError()); return 0; }
    SDL_IOStream *out = SDL_IOFromFile(to, "wb");
    int ok = out != NULL;
    if (ok) ok = SDL_WriteIO(out, data, size) == size && SDL_FlushIO(out);
    if (out && !SDL_CloseIO(out)) ok = 0;
    SDL_free(data);
    if (!ok) {
        snprintf(error, capacity, "%s", SDL_GetError());
        SDL_RemovePath(to);
        return 0;
    }
    /* The page dates a save by its file, and the next change compares the dates: the copy keeps the original's. */
    struct utimbuf times;
    times.actime = times.modtime = (time_t)SDL_NS_TO_SECONDS(when);
    if (utime(to, &times) != 0) fprintf(stderr, "oracles: %s keeps the time of its copy, not of %s\n", to, from);
    return 1;
}

int oracles_saves_backup_name(const char *folder, const char *name, const char *stamp, int n, char *out, size_t capacity)
{
    const char *dot = strrchr(name, '.');
    if (!dot || dot == name) dot = name + strlen(name);
    char number[16] = "";
    if (n > 1) snprintf(number, sizeof number, " (%d)", n);
    const int written = snprintf(out, capacity, "%s%c%.*s%s%s%s", folder, oracles_path_separator(folder), (int)(dot - name), name, stamp, number, dot);
    return written > 0 && (size_t)written < capacity;
}

/* A backup's time, " YYYY-MM-DD HH-MM" at the local time `now`. */
static void backup_stamp(time_t now, char *out, size_t capacity)
{
    const struct tm *local = localtime(&now);
    out[0] = 0;
    if (local) strftime(out, capacity, " %Y-%m-%d %H-%M", local);
}

/* The first free name in `folder` for a backup of `name` at the local time `now`: "NAME YYYY-MM-DD HH-MM.ext", then
 * " (2)"... before the extension.  0 when none is found free, or a name cannot be looked up. */
static int backup_path(const char *folder, const char *name, time_t now, char *out, size_t capacity)
{
    char stamp[32];
    backup_stamp(now, stamp, sizeof stamp);
    for (int n = 1; n < 1000; n++) {
        if (!oracles_saves_backup_name(folder, name, stamp, n, out, capacity)) return 0;
        struct stat info;
        if (stat(out, &info) == 0) continue;
        return errno == ENOENT;
    }
    return 0;
}

/* What a game's change does. */
enum { LEAVE, COPY, REPLACE };

typedef struct game_plan {
    int action;
    unsigned copies;                /* `here`'s files to copy: all, or those a change cut short did not */
    place here, there;
    unsigned parts, moved, named;   /* what this change has done so far, to undo: masks of `there`'s files */
    int made_backups;               /* its Backups folder made by this change */
    char backups_folder[PATH];
    char backups[ORACLES_SAVES_FILES][PATH];
} game_plan;

static void part_path(const char *path, char *out, size_t capacity) { snprintf(out, capacity, "%s.part", path); }

/* Everything the change did, undone: its copies and its temporary files removed (the originals still hold them), the
 * files sent to Backups put back, then the Backups folders it made removed, once every game's files are back; what
 * cannot go back counted, and logged. */
static void undo(OraclesSavesCopy *result)
{
    game_plan *plans = result->plan;
    for (unsigned i = 0; plans && i < result->planned; i++) {
        game_plan *g = &plans[i];
        char part[PATH + 8];
        for (unsigned e = 0; e < ORACLES_SAVES_FILES; e++) {
            if (g->named >> e & 1u) SDL_RemovePath(g->there.paths[e]);
            if (g->parts >> e & 1u && !(g->named >> e & 1u)) { part_path(g->there.paths[e], part, sizeof part); SDL_RemovePath(part); }
        }
        for (unsigned e = 0; e < ORACLES_SAVES_FILES; e++) {
            if (!(g->moved >> e & 1u) || SDL_RenamePath(g->backups[e], g->there.paths[e])) continue;
            fprintf(stderr, "oracles: %s could not go back to %s: %s\n", g->backups[e], g->there.paths[e], SDL_GetError());
            if (!result->stranded++) snprintf(result->stranded_path, sizeof result->stranded_path, "%.*s", (int)sizeof result->stranded_path - 1, g->backups[e]);
        }
        g->parts = g->moved = g->named = 0;
    }
    for (unsigned i = 0; plans && i < result->planned; i++) {
        game_plan *g = &plans[i];
        if (g->made_backups) SDL_RemovePath(g->backups_folder);   /* removed only when it is empty */
        g->made_backups = 0;
    }
}

void oracles_saves_undo(OraclesSavesCopy *result)
{
    undo(result);
    fprintf(stderr, "oracles: the saves' copy undone\n");
}

void oracles_saves_release(OraclesSavesCopy *result)
{
    SDL_free(result->plan);
    result->plan = NULL;
    result->planned = 0;
}

static int failed(OraclesSavesCopy *result, const char *file, const char *what)
{
    snprintf(result->failed, sizeof result->failed, "%.*s", (int)sizeof result->failed - 1, name_of(file));
    fprintf(stderr, "oracles: %s %s: %s\n", file, what, result->error);
    undo(result);
    return 0;
}

/* Whether the first backup's name of `name` in `folder` at `now` is longer than Windows takes. */
static int backup_path_long(const char *folder, const char *name, time_t now, char *out, size_t capacity)
{
    char stamp[32];
    backup_stamp(now, stamp, sizeof stamp);
    return oracles_saves_backup_name(folder, name, stamp, 1, out, capacity) && oracles_path_too_long(out, 0);
}

/* The change refused, nothing written: `path` (a folder with `folder`), for `file` at the new place, longer than Windows
 * takes. */
static int too_long(OraclesSavesCopy *result, const char *file, const char *path, int folder)
{
    result->too_long = 1;
    snprintf(result->error, sizeof result->error, "its path is too long for Windows");
    fprintf(stderr, "oracles: %s would need %s, %u characters, more than the %d Windows takes\n", file, path,
            (unsigned)oracles_path_windows_units(path), folder ? ORACLES_PATH_WINDOWS_FOLDER : ORACLES_PATH_WINDOWS_FILE);
    return failed(result, file, "not copied");
}

int oracles_saves_copy(const char *const *from, const char *const *to, unsigned count, time_t now, OraclesSavesCopy *result)
{
    memset(result, 0, sizeof *result);
    for (unsigned i = 0; i < count; i++)
        for (unsigned j = i + 1u; j < count; j++)
            if (oracles_saves_same_name(to[i], to[j]) && !oracles_saves_same_path(from[i], from[j])) {
                snprintf(result->clash, sizeof result->clash, "%.*s", (int)sizeof result->clash - 1, name_of(to[i]));
                return 0;
            }
    game_plan *plans = SDL_calloc(count ? count : 1u, sizeof *plans);
    if (!plans) { snprintf(result->error, sizeof result->error, "out of memory"); return 0; }
    result->plan = plans;
    result->planned = count;
    /* Each game's place: nothing to do, a copy, or a copy over older files there, which go to Backups first. */
    for (unsigned i = 0; i < count; i++) {
        game_plan *g = &plans[i];
        int twice = 0;   /* two games playing one file: one copy */
        for (unsigned j = 0; j < i && !twice; j++) twice = oracles_saves_same_path(from[i], from[j]) && oracles_saves_same_path(to[i], to[j]);
        if (twice || oracles_saves_same_path(from[i], to[i])) continue;
        look(from[i], &g->here);
        look(to[i], &g->there);
        if (!g->here.there) continue;
        g->copies = g->here.there;
        if (!g->there.there) { g->action = COPY; continue; }
        if (part_of(&g->there, &g->here)) {
            if (g->there.there == g->here.there) { result->copied++; continue; }
            /* A copy cut short: the files it did not name yet. */
            g->copies &= ~g->there.there;
            g->action = COPY;
            fprintf(stderr, "oracles: %s holds part of %s, the same: its other files copied\n", to[i], from[i]);
            continue;
        }
        if (g->there.date == g->here.date) {
            if (!result->tied++) {
                snprintf(result->tied_name, sizeof result->tied_name, "%.*s", (int)sizeof result->tied_name - 1, name_of(to[i]));
                result->tied_date = (time_t)SDL_NS_TO_SECONDS(g->there.date);
            }
            fprintf(stderr, "oracles: %s and %s have the same date but differ: both kept\n", to[i], from[i]);
            continue;
        }
        if (g->there.date > g->here.date) {
            if (!result->kept++) {
                snprintf(result->kept_name, sizeof result->kept_name, "%.*s", (int)sizeof result->kept_name - 1, name_of(to[i]));
                result->kept_there = (time_t)SDL_NS_TO_SECONDS(g->there.date);
                result->kept_here = (time_t)SDL_NS_TO_SECONDS(g->here.date);
            }
            fprintf(stderr, "oracles: %s is newer than %s: kept, with its files\n", to[i], from[i]);
            continue;
        }
        g->action = REPLACE;
    }
    /* No file of the change longer than Windows takes (the copies' temporary names, Backups and the backups in it):
     * refused before any is written, rather than undone at Windows' "path not found". */
    for (unsigned i = 0; i < count; i++) {
        game_plan *g = &plans[i];
        if (g->action == LEAVE) continue;
        char path[PATH + 64];
        for (unsigned e = 0; e < ORACLES_SAVES_FILES; e++) {
            part_path(g->there.paths[e], path, sizeof path);
            if ((g->copies >> e & 1u) && oracles_path_too_long(path, 0)) return too_long(result, g->there.paths[e], path, 0);
        }
        if (g->action != REPLACE) continue;
        const char *name = name_of(g->there.paths[0]);
        snprintf(path, sizeof path, "%.*sBackups", (int)(name - g->there.paths[0]), g->there.paths[0]);
        if (oracles_path_too_long(path, 1)) return too_long(result, g->there.paths[0], path, 1);
        for (unsigned e = 0; e < ORACLES_SAVES_FILES; e++) {
            char backup[PATH + 64];
            if ((g->there.there >> e & 1u) && backup_path_long(path, name_of(g->there.paths[e]), now, backup, sizeof backup))
                return too_long(result, g->there.paths[e], backup, 0);
        }
    }
    /* Every copy written whole under its temporary name, dated, first. */
    for (unsigned i = 0; i < count; i++) {
        game_plan *g = &plans[i];
        for (unsigned e = 0; g->action != LEAVE && e < ORACLES_SAVES_FILES; e++) {
            if (!(g->copies >> e & 1u)) continue;
            char part[PATH + 8];
            part_path(g->there.paths[e], part, sizeof part);
            if (!write_part(g->here.paths[e], part, g->here.times[e], result->error, sizeof result->error))
                return failed(result, g->here.paths[e], "not copied");
            g->parts |= 1u << e;
        }
    }
    /* Then the older files to Backups. */
    for (unsigned i = 0; i < count; i++) {
        game_plan *g = &plans[i];
        if (g->action != REPLACE) continue;
        const char *name = name_of(g->there.paths[0]);
        snprintf(g->backups_folder, sizeof g->backups_folder, "%.*sBackups", (int)(name - g->there.paths[0]), g->there.paths[0]);
        g->made_backups = !oracles_saves_folder_there(g->backups_folder);
        if (!SDL_CreateDirectory(g->backups_folder)) {
            g->made_backups = 0;
            snprintf(result->error, sizeof result->error, "%s", SDL_GetError());
            return failed(result, g->backups_folder, "cannot be made");
        }
        for (unsigned e = 0; e < ORACLES_SAVES_FILES; e++) {
            if (!(g->there.there >> e & 1u)) continue;
            if (!backup_path(g->backups_folder, name_of(g->there.paths[e]), now, g->backups[e], sizeof g->backups[e])) {
                snprintf(result->error, sizeof result->error, "no free name in Backups");
                return failed(result, g->there.paths[e], "cannot go to Backups");
            }
            if (!SDL_RenamePath(g->there.paths[e], g->backups[e])) {
                /* A numbered backup's name, longer than the first one looked at. */
                result->too_long = oracles_path_too_long(g->backups[e], 0);
                snprintf(result->error, sizeof result->error, "%s", result->too_long ? "its path is too long for Windows" : SDL_GetError());
                return failed(result, g->there.paths[e], "cannot go to Backups");
            }
            g->moved |= 1u << e;
            fprintf(stderr, "oracles: %s older than %s: moved to %s\n", g->there.paths[e], from[i], g->backups[e]);
        }
    }
    /* Then the copies under their names. */
    for (unsigned i = 0; i < count; i++) {
        game_plan *g = &plans[i];
        for (unsigned e = 0; e < ORACLES_SAVES_FILES; e++) {
            if (!(g->parts >> e & 1u)) continue;
            char part[PATH + 8];
            part_path(g->there.paths[e], part, sizeof part);
            if (!SDL_RenamePath(part, g->there.paths[e])) {
                snprintf(result->error, sizeof result->error, "%s", SDL_GetError());
                return failed(result, g->there.paths[e], "cannot be written");
            }
            g->named |= 1u << e;
            fprintf(stderr, "oracles: %s copied to %s\n", g->here.paths[e], g->there.paths[e]);
        }
        if (g->action == LEAVE) continue;
        result->copied++;
        if (g->action == REPLACE) result->backed++;
    }
    return 1;
}
