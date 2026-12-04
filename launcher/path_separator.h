/* A path's separators, '/' or '\' whichever it is written with: its last name, and the separator a name is joined to a
 * folder with, so that a path keeps one kind (a folder Windows' dialog gives, written with '\', and its files too). */
#ifndef ORACLES_LAUNCHER_PATH_SEPARATOR_H
#define ORACLES_LAUNCHER_PATH_SEPARATOR_H

#include <string.h>

/* The name after the path's last separator; the whole path without one. */
static inline const char *oracles_path_name(const char *path)
{
    const char *slash = strrchr(path, '/'), *backslash = strrchr(path, '\\');
    if (backslash && (!slash || backslash > slash)) slash = backslash;
    return slash ? slash + 1 : path;
}

/* The folder's own separator: '\' when it is written with '\' and no '/', else '/' (every absolute path on Linux,
 * macOS and Android). */
static inline char oracles_path_separator(const char *folder)
{
    return strchr(folder, '\\') && !strchr(folder, '/') ? '\\' : '/';
}

#endif
