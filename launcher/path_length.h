/* Windows' limits on a path's length, which a program meets unless its manifest says it handles long paths (this one's
 * does not): MAX_PATH, 260 UTF-16 units with the terminating null, for a file; 12 fewer for a folder made.  A saves
 * folder that plays may still be too long for a file a little longer than its saves, such as a backup in its Backups:
 * the launcher looks before it writes, and says so rather than show Windows' "path not found". */
#ifndef ORACLES_LAUNCHER_PATH_LENGTH_H
#define ORACLES_LAUNCHER_PATH_LENGTH_H

#include <stddef.h>
#include <string.h>

#define ORACLES_PATH_WINDOWS_FILE 259
#define ORACLES_PATH_WINDOWS_FOLDER 247

/* Whether the limits apply: on Windows; elsewhere only where a test builds with ORACLES_PATH_WINDOWS_LIMITS=1. */
#ifndef ORACLES_PATH_WINDOWS_LIMITS
#ifdef _WIN32
#define ORACLES_PATH_WINDOWS_LIMITS 1
#else
#define ORACLES_PATH_WINDOWS_LIMITS 0
#endif
#endif

/* The UTF-16 units a UTF-8 path takes on Windows: one a character, two past U+FFFF. */
static inline size_t oracles_path_windows_units(const char *path)
{
    size_t units = 0;
    for (const unsigned char *p = (const unsigned char *)path; *p; p++)
        if ((*p & 0xC0u) != 0x80u) units += *p >= 0xF0u ? 2u : 1u;
    return units;
}

/* Whether Windows refuses `path` for its length: a file's, or with `folder` a folder's to make.  Never one written
 * past the limits ("\\?\"). */
static inline int oracles_path_windows_too_long(const char *path, int folder)
{
    if (!strncmp(path, "\\\\?\\", 4)) return 0;
    return oracles_path_windows_units(path) > (folder ? ORACLES_PATH_WINDOWS_FOLDER : ORACLES_PATH_WINDOWS_FILE);
}

/* The same where the limits apply; never elsewhere. */
static inline int oracles_path_too_long(const char *path, int folder)
{
#if ORACLES_PATH_WINDOWS_LIMITS
    return oracles_path_windows_too_long(path, folder);
#else
    (void)path;
    (void)folder;
    return 0;
#endif
}

#endif
