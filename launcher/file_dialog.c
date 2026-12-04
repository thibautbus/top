#include "file_dialog.h"

#include "path_separator.h"

#include <SDL3/SDL.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <errno.h>
#include <unistd.h>
#endif

#ifdef __ANDROID__
#include <jni.h>
#endif

/* `from` percent-decoded into `out`: a '%' and two hexadecimal digits are their byte, anything else stays as it is. */
static void decode(const char *from, char *out, size_t capacity)
{
    size_t n = 0;
    for (const char *p = from; *p && n + 1 < capacity; p++) {
        if (p[0] == '%' && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2])) {
            const char hex[3] = { p[1], p[2], 0 };
            out[n++] = (char)strtol(hex, NULL, 16);
            p += 2;
        } else {
            out[n++] = *p;
        }
    }
    out[n] = 0;
}

/* A dialog's request, then its answer, carried by the event SDL's queue brings back to the launcher's loop. */
typedef struct dialog_answer {
    OraclesDialogKind kind;
    int game;
    OraclesDialogResult result;
    char *path;
} dialog_answer;

static Uint32 answer_event;   /* registered by the first dialog, on the launcher's thread */

#ifdef __ANDROID__
/* The name Android's picker shows for `uri` (OraclesActivity.displayName), into `name`; else the URI's last segment,
 * percent-decoded, after its last '/' or ':'.  Never empty, never a path. */
static void display_name(const char *uri, char *name, size_t capacity)
{
    name[0] = 0;
    JNIEnv *env = SDL_GetAndroidJNIEnv();
    jobject activity = SDL_GetAndroidActivity();
    if (env && activity) {
        jclass class = (*env)->GetObjectClass(env, activity);
        jmethodID method = (*env)->GetStaticMethodID(env, class, "displayName", "(Ljava/lang/String;)Ljava/lang/String;");
        jstring argument = (*env)->NewStringUTF(env, uri);
        jstring shown = method && argument ? (*env)->CallStaticObjectMethod(env, class, method, argument) : NULL;
        if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
        if (shown) {
            const char *text = (*env)->GetStringUTFChars(env, shown, NULL);
            if (text) { snprintf(name, capacity, "%s", text); (*env)->ReleaseStringUTFChars(env, shown, text); }
            (*env)->DeleteLocalRef(env, shown);
        }
        if (argument) (*env)->DeleteLocalRef(env, argument);
        (*env)->DeleteLocalRef(env, class);
        (*env)->DeleteLocalRef(env, activity);
    }
    if (!name[0]) {
        const char *segment = strrchr(uri, '/');
        decode(segment ? segment + 1 : uri, name, capacity);
        const char *last = strrchr(name, '/');
        if (!last) last = strrchr(name, ':');
        if (last) memmove(name, last + 1, strlen(last + 1) + 1);
    }
    for (char *p = name; *p; p++) if (*p == '/' || *p == '\\') *p = '_';
    if (!name[0] || !strcmp(name, ".") || !strcmp(name, "..")) snprintf(name, capacity, "chosen");
}

/* Android's picker answers a content:// URI, which the engine's fopen cannot open: the file is copied into the
 * application's folder on the shared storage (Android/data/<package>/files/roms or patches), where its save then goes
 * too, beside it, reachable over USB (oracles_dialog_store_copy).  On the launcher's thread, as the answer is read, not on
 * Android's interface thread, which a slow document would hold; at most MAX_COPY bytes, a ROM or a patch being far
 * smaller.  1 with the copy's path, else 0 with SDL's reason. */
#define MAX_COPY (16 * 1024 * 1024)

static int local_copy(const char *uri, OraclesDialogKind kind, char *path, size_t capacity, int *fresh)
{
    const char *base = SDL_GetAndroidExternalStoragePath();
    if (!base) return 0;
    char name[256], folder[1024];
    display_name(uri, name, sizeof name);
    /* A patch goes to patches, a fan translation's too (Kaxus's for Polish, Kl3b1nh0's for Brazilian Portuguese, the
     * Chinese one, Herrero and team's for Korean: a .bps or an .ips, or the zip they give it in); a ROM to roms. */
    const size_t named = strlen(name);
    const int patch_named = named > 4 && (!SDL_strcasecmp(name + named - 4, ".bps") || !SDL_strcasecmp(name + named - 4, ".ips")
                                          || !SDL_strcasecmp(name + named - 4, ".zip"));
    const int edition = kind >= ORACLES_DIALOG_PL_ROM && kind <= ORACLES_DIALOG_KO_ROM;
    snprintf(folder, sizeof folder, "%s/%s", base, kind == ORACLES_DIALOG_PATCH || (edition && patch_named) ? "patches" : "roms");
    SDL_IOStream *in = SDL_IOFromFile(uri, "rb");
    if (!in) return 0;
    const Sint64 length = SDL_GetIOSize(in);
    if (length < 0 || length > MAX_COPY) {
        SDL_CloseIO(in);
        return SDL_SetError("%s is larger than %d MiB, no ROM or patch", name, MAX_COPY / (1024 * 1024)), 0;
    }
    size_t size = 0;
    void *data = SDL_LoadFile_IO(in, &size, true);
    if (!data) return 0;
    const int ok = oracles_dialog_store_copy(folder, name, data, size, path, capacity, fresh);
    SDL_free(data);
    return ok;
}
#endif

/* SDL's answer, on the thread the system gave it on: a list of paths, an empty one (or an empty path, from zenity)
 * when the player cancelled, NULL when no dialog could open. */
static void SDLCALL answered(void *userdata, const char *const *files, int filter)
{
    (void)filter;
    dialog_answer *answer = userdata;
    if (!files) {
        answer->result = ORACLES_DIALOG_UNAVAILABLE;
        SDL_Log("no file dialog: %s", SDL_GetError());
    } else if (!files[0] || !files[0][0]) {
        answer->result = ORACLES_DIALOG_CANCELLED;
    } else {
        answer->result = ORACLES_DIALOG_CHOSEN;
        answer->path = SDL_strdup(files[0]);   /* Android's content:// URI copied when the answer is read */
    }
    SDL_Event e;
    SDL_zero(e);
    e.type = answer_event;
    e.user.data1 = answer;
    if (!SDL_PushEvent(&e)) { SDL_free(answer->path); SDL_free(answer); }
}

/* Each kind's title and filters; an export's are Android's document picker's own. */
static const struct {
    const char *title;
    SDL_DialogFileFilter filters[2];
} kinds[] = {
    { "Choose ROM", { { "Game Boy Color ROM", "gbc;gb;zip" }, { "All files", "*" } } },
    { "Choose patch", { { "BPS patch", "bps;zip" }, { "All files", "*" } } },
    { "Choose European ROM", { { "Game Boy Color ROM", "gbc;gb;zip" }, { "All files", "*" } } },
    { "Import save", { { "Game Boy save", "sav;srm" }, { "All files", "*" } } },
    { "Export save", { { "Game Boy save", "sav;srm" }, { "All files", "*" } } },
    { "Export save with mods", { { "Game Boy save", "sav;srm" }, { "All files", "*" } } },
    { "Choose Japanese ROM", { { "Game Boy Color ROM", "gbc;gb;zip" }, { "All files", "*" } } },
    { "Choose Polish ROM or patch", { { "ROM or BPS patch", "gbc;gb;bps;zip" }, { "All files", "*" } } },
    { "Choose Brazilian Portuguese ROM or patch", { { "ROM or IPS patch", "gbc;gb;ips;zip" }, { "All files", "*" } } },
    { "Choose Simplified Chinese ROM or patch", { { "ROM or BPS patch", "gbc;gb;bps;zip" }, { "All files", "*" } } },
    { "Choose Traditional Chinese ROM or patch", { { "ROM or BPS patch", "gbc;gb;bps;zip" }, { "All files", "*" } } },
    { "Choose Korean ROM or patch", { { "ROM or IPS patch", "gbc;gb;ips;zip" }, { "All files", "*" } } },
    { "Choose saves folder", { { "All files", "*" }, { "All files", "*" } } },   /* a folder's: no filter */
};
_Static_assert(sizeof kinds / sizeof kinds[0] == ORACLES_DIALOG_SAVES_FOLDER + 1, "a title and filters for each dialog's kind");

void oracles_choose_file(struct SDL_Window *window, OraclesDialogKind kind, const char *folder, int game)
{
    if (!answer_event) answer_event = SDL_RegisterEvents(1);
    dialog_answer *answer = SDL_calloc(1, sizeof *answer);
    if (!answer) return;
    answer->kind = kind;
    answer->game = game;
    /* The folder with a separator after it: zenity opens in it rather than on a file of that name. */
    char location[4200] = "";
    if (folder && folder[0]) {
        const size_t length = strlen(folder);
        const int separated = folder[length - 1] == '/' || folder[length - 1] == '\\';
        snprintf(location, sizeof location, "%s%s", folder, separated ? "" : "/");
    }
    const SDL_PropertiesID properties = SDL_CreateProperties();
    SDL_SetPointerProperty(properties, SDL_PROP_FILE_DIALOG_FILTERS_POINTER, (void *)kinds[kind].filters);
#ifdef __APPLE__
    /* A pattern "*" makes macOS's panel take any file: there the kind's filter alone, as osascript had it. */
    SDL_SetNumberProperty(properties, SDL_PROP_FILE_DIALOG_NFILTERS_NUMBER, 1);
#else
    SDL_SetNumberProperty(properties, SDL_PROP_FILE_DIALOG_NFILTERS_NUMBER, 2);
#endif
    SDL_SetPointerProperty(properties, SDL_PROP_FILE_DIALOG_WINDOW_POINTER, window);   /* modal over the launcher */
    if (location[0]) SDL_SetStringProperty(properties, SDL_PROP_FILE_DIALOG_LOCATION_STRING, location);
    SDL_SetStringProperty(properties, SDL_PROP_FILE_DIALOG_TITLE_STRING, kinds[kind].title);
    if (answer_event) SDL_ShowFileDialogWithProperties(SDL_FILEDIALOG_OPENFILE, answered, answer, properties);
    else answered(answer, NULL, -1);
    SDL_DestroyProperties(properties);
}

void oracles_choose_folder(struct SDL_Window *window, OraclesDialogKind kind, const char *folder)
{
    if (!answer_event) answer_event = SDL_RegisterEvents(1);
    dialog_answer *answer = SDL_calloc(1, sizeof *answer);
    if (!answer) return;
    answer->kind = kind;
    answer->game = -1;
    const SDL_PropertiesID properties = SDL_CreateProperties();
    SDL_SetPointerProperty(properties, SDL_PROP_FILE_DIALOG_WINDOW_POINTER, window);   /* modal over the launcher */
    if (folder && folder[0]) SDL_SetStringProperty(properties, SDL_PROP_FILE_DIALOG_LOCATION_STRING, folder);
    SDL_SetStringProperty(properties, SDL_PROP_FILE_DIALOG_TITLE_STRING, kinds[kind].title);
    if (answer_event) SDL_ShowFileDialogWithProperties(SDL_FILEDIALOG_OPENFOLDER, answered, answer, properties);
    else answered(answer, NULL, -1);
    SDL_DestroyProperties(properties);
}

int oracles_dialog_answer(const union SDL_Event *event, OraclesDialogResult *result, OraclesDialogKind *kind, int *game,
                          char *path, size_t capacity, int *copied)
{
    if (!answer_event || event->type != answer_event) return 0;
    dialog_answer *answer = event->user.data1;
    *result = answer->result;
    *kind = answer->kind;
    *game = answer->game;
    *copied = 0;
    snprintf(path, capacity, "%s", answer->path ? answer->path : "");
#ifdef __ANDROID__
    /* A save is read where it is, and a copy of one written there: neither is copied in. */
    const int in_place = answer->kind == ORACLES_DIALOG_SAVE || answer->kind == ORACLES_DIALOG_EXPORT || answer->kind == ORACLES_DIALOG_EXPORT_MODS
                         || answer->kind == ORACLES_DIALOG_SAVES_FOLDER;
    if (*result == ORACLES_DIALOG_CHOSEN && !in_place && strncmp(path, "content://", 10) == 0 && !local_copy(answer->path, answer->kind, path, capacity, copied)) {
        SDL_Log("%s cannot be copied into the application's folder: %s", answer->path, SDL_GetError());
        *result = ORACLES_DIALOG_FAILED;
        path[0] = 0;
    }
#endif
    SDL_free(answer->path);
    SDL_free(answer);
    return 1;
}

#ifdef __ANDROID__
static int export_game;   /* the game of the document picker open, one at a time as every dialog, and its kind */
static OraclesDialogKind export_kind = ORACLES_DIALOG_EXPORT;

/* OraclesActivity's answer for the document it asked the picker to make (createDocument): its content:// address, or
 * NULL when the player cancelled; on Android's interface thread, pushed to the launcher's as a dialog's answer. */
JNIEXPORT void JNICALL Java_org_theoraclesproject_OraclesActivity_nativeDocumentCreated(JNIEnv *env, jclass class, jstring uri);
JNIEXPORT void JNICALL Java_org_theoraclesproject_OraclesActivity_nativeDocumentCreated(JNIEnv *env, jclass class, jstring uri)
{
    (void)class;
    dialog_answer *answer = SDL_calloc(1, sizeof *answer);
    if (!answer) return;
    answer->kind = export_kind;
    answer->game = export_game;
    const char *chars = uri ? (*env)->GetStringUTFChars(env, uri, NULL) : NULL;
    const char *const files[2] = { chars ? chars : "", NULL };
    answered(answer, files, -1);
    if (chars) (*env)->ReleaseStringUTFChars(env, uri, chars);
}
#endif

void oracles_choose_export(const char *name, OraclesDialogKind kind, int game)
{
    if (!answer_event) answer_event = SDL_RegisterEvents(1);
    dialog_answer *answer = SDL_calloc(1, sizeof *answer);
    if (!answer) return;
    answer->kind = kind;
    answer->game = game;
    int started = 0;
#ifdef __ANDROID__
    JNIEnv *env = SDL_GetAndroidJNIEnv();
    jobject activity = SDL_GetAndroidActivity();
    if (answer_event && env && activity) {
        jclass class = (*env)->GetObjectClass(env, activity);
        jmethodID method = (*env)->GetStaticMethodID(env, class, "createDocument", "(Ljava/lang/String;)Z");
        jstring argument = (*env)->NewStringUTF(env, name);
        export_game = game;
        export_kind = kind;
        started = method && argument && (*env)->CallStaticBooleanMethod(env, class, method, argument);
        if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); started = 0; }
        if (argument) (*env)->DeleteLocalRef(env, argument);
        (*env)->DeleteLocalRef(env, class);
        (*env)->DeleteLocalRef(env, activity);
    }
#else
    (void)name;
#endif
    if (started) SDL_free(answer);   /* the activity answers (nativeDocumentCreated) */
    else answered(answer, NULL, -1);
}

/* A path's folder from the shared storage's root: "/storage/emulated/0/Download/save.sav" is in Download. */
static void path_folder(const char *path, char *folder, size_t capacity)
{
    if (!strncmp(path, "/storage/emulated/", 18) && strchr(path + 18, '/')) path = strchr(path + 18, '/') + 1;
    while (*path == '/') path++;
    const char *slash = strrchr(path, '/');
    snprintf(folder, capacity, "%.*s", slash ? (int)(slash - path) : 0, path);
}

void oracles_dialog_uri_folder(const char *uri, char *folder, size_t capacity)
{
    folder[0] = 0;
    char id[1024];
    /* A third-party picker's "file:///storage/emulated/0/Download/save.sav": its path. */
    if (!strncmp(uri, "file://", 7)) {
        decode(uri + 7, id, sizeof id);
        path_folder(id, folder, capacity);
        return;
    }
    if (strncmp(uri, "content://", 10)) return;
    /* The document's identifier, the address's last segment decoded. */
    decode(strrchr(uri, '/') + 1, id, sizeof id);
    const char *authority = uri + 10;
    const size_t authority_length = strcspn(authority, "/");
    const char *colon = strchr(id, ':');
    /* The downloads' "raw:/storage/emulated/0/Download/save.sav": the path. */
    if (!strncmp(id, "raw:/", 5)) {
        path_folder(id + 4, folder, capacity);
        return;
    }
    /* A storage's "primary:Download/save.sav" is in Download, "primary:save.sav" at the storage's root, which it names
     * none. */
    if (colon && strchr(colon + 1, '/')) {
        const char *slash = strrchr(colon + 1, '/');
        snprintf(folder, capacity, "%.*s", (int)(slash - colon - 1), colon + 1);
        return;
    }
    /* The downloads' other documents ("msf:33", "33") are in Download; another provider's (a cloud drive's, the
     * media's) say no folder. */
    static const char downloads[] = "com.android.providers.downloads.documents";
    if (authority_length == sizeof downloads - 1 && !strncmp(authority, downloads, authority_length)) snprintf(folder, capacity, "Download");
}

void oracles_dialog_describe(const char *path, char *name, size_t name_capacity, char *folder, size_t folder_capacity)
{
#ifdef __ANDROID__
    if (!strncmp(path, "content://", 10) || !strncmp(path, "file://", 7)) {
        display_name(path, name, name_capacity);
        oracles_dialog_uri_folder(path, folder, folder_capacity);
        return;
    }
#endif
    const char *slash = strrchr(path, '/'), *backslash = strrchr(path, '\\');
    if (backslash && (!slash || backslash > slash)) slash = backslash;
    snprintf(name, name_capacity, "%s", slash ? slash + 1 : path);
    snprintf(folder, folder_capacity, "%.*s", slash ? (int)(slash - path) : 0, path);
}

/* folder/name (with the folder's own separator), or with " (2)"... before the extension: the first that is free or holds
 * these very bytes. */
static void numbered(const char *folder, const char *name, int n, char *out, size_t capacity)
{
    const char separator = oracles_path_separator(folder);
    if (n == 1) { snprintf(out, capacity, "%s%c%s", folder, separator, name); return; }
    const char *dot = strrchr(name, '.');
    if (!dot || dot == name) dot = name + strlen(name);
    snprintf(out, capacity, "%s%c%.*s (%d)%s", folder, separator, (int)(dot - name), name, n, dot);
}

static int holds(const char *path, const void *data, size_t size)
{
    size_t length = 0;
    void *there = SDL_LoadFile(path, &length);
    const int same = there && length == size && memcmp(there, data, size) == 0;
    SDL_free(there);
    return same;
}

int oracles_dialog_store_copy(const char *folder, const char *name, const void *data, size_t size, char *path, size_t capacity,
                              int *fresh)
{
    *fresh = 0;
    if (!SDL_CreateDirectory(folder)) return 0;
    char candidate[4096], partial[4200];
    for (int n = 1; n < 100; n++) {
        numbered(folder, name, n, candidate, sizeof candidate);
        SDL_PathInfo info;
        if (SDL_GetPathInfo(candidate, &info)) {
            if (info.type == SDL_PATHTYPE_FILE && holds(candidate, data, size)) { snprintf(path, capacity, "%s", candidate); return 1; }
            continue;   /* another file of that name, a save perhaps: never written over */
        }
        /* Written beside it then renamed: a copy cut short (a full storage) leaves no half file under the name. */
        snprintf(partial, sizeof partial, "%s.partial", candidate);
        if (!SDL_SaveFile(partial, data, size) || !SDL_RenamePath(partial, candidate)) {
            /* The reason the copy failed, which removing the partial file would write over; and the folder's own
             * refusal, which Android's SDL_SaveFile does not say (a path it cannot open there is looked for among the
             * application's assets, whose error it leaves). */
            char reason[512];
            snprintf(reason, sizeof reason, "%s", SDL_GetError());
#ifndef _WIN32
            if (access(folder, W_OK | X_OK) != 0) {
                const size_t length = strlen(reason);
                snprintf(reason + length, sizeof reason - length, " (%s: %s)", folder, strerror(errno));
            }
#endif
            SDL_RemovePath(partial);
            return SDL_SetError("%s", reason), 0;
        }
        snprintf(path, capacity, "%s", candidate);
        *fresh = 1;
        return 1;
    }
    return SDL_SetError("no free name for %s in %s", name, folder), 0;
}

int oracles_open_folder(const char *folder, char *error, size_t capacity)
{
    /* A file URL: the path's bytes outside the unreserved set percent-encoded, a Windows drive after a slash. */
    char url[8192];
    size_t n = (size_t)snprintf(url, sizeof url, "file://%s", folder[0] == '/' ? "" : "/");
    static const char hex[] = "0123456789ABCDEF";
    for (const unsigned char *p = (const unsigned char *)folder; *p && n + 4 < sizeof url; p++) {
        const unsigned char c = *p == '\\' ? '/' : *p;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || strchr("-._~/:", c)) url[n++] = (char)c;
        else { url[n++] = '%'; url[n++] = hex[c >> 4]; url[n++] = hex[c & 15]; }
    }
    url[n] = 0;
    if (SDL_OpenURL(url)) return 0;
    snprintf(error, capacity, "%s", SDL_GetError());
    return -1;
}
