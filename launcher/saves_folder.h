/* Settings' Saves folder: where each game's playthrough is kept, beside its ROM (a fan game's beside its patch) as
 * always, or in one folder chosen for every game.  A playthrough is the files beside its save, NAME.sav, under the
 * names the launcher has always given them, so that another emulator finds the save there by the ROM's name: the save
 * itself (the cartridge's battery), its savestate (F5, F7), and the game with mods' save, savestate and mods' storage.
 * When the folder changes, each game's files are copied into the new place as one whole, never moved: the old place
 * keeps them.  Where the new place has that game's files already, the more recent play wins, a game's date being its
 * newest file's (a savestate or a game with mods leaves the save as it was): the same files are taken as copied; older
 * ones there go to its Backups folder first, under their name and the time; newer ones there are kept, and so are
 * files of the same date that differ, the old place's left as they are. */
#ifndef ORACLES_LAUNCHER_SAVES_FOLDER_H
#define ORACLES_LAUNCHER_SAVES_FOLDER_H

#include <stddef.h>
#include <time.h>

/* The extensions of a playthrough's files: ".sav", ".state", ".mods.sav", ".mods.state", ".mods.store". */
#define ORACLES_SAVES_FILES 5
extern const char *const oracles_saves_extensions[ORACLES_SAVES_FILES];

/* Whether `folder` is a folder there now (a drive unplugged, a share gone: not). */
int oracles_saves_folder_there(const char *folder);

/* Whether two paths are the same file as written, whichever separator they use. */
int oracles_saves_same_path(const char *a, const char *b);
/* Whether two paths would be one file on a file system that ignores the case (Windows', macOS', a USB stick's): the
 * same, the case not counted, which two games' saves must not be. */
int oracles_saves_same_name(const char *a, const char *b);

/* What a change of folder did, by game: those whose files are in the new place now (`copied`, copied or already the
 * same there), of them those whose older files there went to its Backups first (`backed`); those whose newer files
 * there were kept (`kept`), the first one's save name and the two dates, there and here; those whose files there have
 * the same date as here but differ, kept too (`tied`, the first one's save name and that date); two games whose saves
 * would take one name there (that name); or the file whose copy failed and why (`too_long` when a file of the change
 * would be longer than Windows takes, refused before any is written), and when undoing the change could not
 * put a file back (`stranded`, the first one's path, which the log names with the others).  `plan` and `planned` hold
 * what it did, for oracles_saves_undo, until oracles_saves_release. */
typedef struct OraclesSavesCopy {
    unsigned copied, backed, kept, tied;
    char kept_name[256];
    time_t kept_there, kept_here;
    char tied_name[256];
    time_t tied_date;
    char clash[256];
    char failed[256], error[256];
    int too_long;
    unsigned stranded;
    char stranded_path[512];
    void *plan;
    unsigned planned;
} OraclesSavesCopy;

/* The `count` games' playthroughs moved in thought from their saves `from[i]` to `to[i]` (each a NAME.sav path, its
 * other files beside it), each game's files as one whole: a pair given twice (two games playing one file) counts
 * once; two games whose saves would be one file at the new place refuse the change (`clash`, nothing written); a game
 * without files at the old place, or whose old place is the new one, is left as it is.  Temporary files a change cut
 * short left at either place (NAME.ext.part) are removed, and a game the new place holds part of, with the same bytes
 * (the copies a change cut short had named), gets its other files.  Then every copy is written
 * under a temporary name (NAME.ext.part) beside its destination and dated as its original; only once they all are
 * complete do the older files go to the new place's Backups ("NAME YYYY-MM-DD HH-MM.ext" at the local time `now`, never
 * over another) and the copies take their names.  1 when every game is in place; 0 at a failure, the change undone:
 * its temporary files and copies removed, the files sent to Backups put back, a Backups folder it made removed,
 * nothing else written, the originals untouched (`stranded` counts what could not go back).  Release the result
 * after, either way. */
int oracles_saves_copy(const char *const *from, const char *const *to, unsigned count, time_t now, OraclesSavesCopy *result);
/* A change that went through undone as a failure undoes it (its caller could not keep it: settings.txt not written). */
void oracles_saves_undo(OraclesSavesCopy *result);
void oracles_saves_release(OraclesSavesCopy *result);

/* A backup's path in the Backups folder `folder`: `name` with `stamp` (" YYYY-MM-DD HH-MM") and, from `n` 2 on, " (n)"
 * before its extension, joined with the folder's own separator.  0 when it does not fit. */
int oracles_saves_backup_name(const char *folder, const char *name, const char *stamp, int n, char *out, size_t capacity);

#endif
