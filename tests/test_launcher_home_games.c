/* Oracles Combined as the home screen's host finds it, on the user's ROMs found in ORACLES_ROM_DIR (skipped without
 * them): its base, the European ROMs of Ages and Seasons, each on its row, with what is missing or wrong; a ROM chosen
 * or dropped on its page filed as the European ROM of its game, or refused; its patch dropped on the home screen found
 * to be its own on the two joined; another made for other ROMs refused; its image recognised, and built again when
 * Seasons' European ROM alone changes; a patch of release 1.5, when the folder has one, its image recognised as that older
 * release, in every profile, on its page and dropped as Ages' ROM as 1.6's is, and the patch of 1.6 put in its place under
 * the same name keeping the game's save, item hotkeys and language, read again at the focus back without the rest.  An Oracle's editions: its Japanese ROM and Kaxus's patch chosen, dropped and
 * removed, and the command line's --eu-rom taken for Japanese or Polish only when it is that language's source.  Before
 * them, ROMs or not, Settings' Saves folder as the host changes it: each game's saves copied into the folder chosen and
 * kept beside their files, settings.txt then naming it; back beside each ROM, the files already there kept, said in the
 * row; a folder not there, or two games whose saves would take one name there, changing nothing; the folder gone, no game
 * started and no import written, another folder refused, Default back beside each ROM without a copy. */
#include "home_games.h"
#include "saves_folder.h"

#include <SDL3/SDL.h>
#include "bps.h"
#include "file_dialog.h"
#include "language.h"
#include "rom.h"
#include "sha1.h"
#include "ui_home_nav.h"
#include "ui_page_nav.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <utime.h>

static int failures;

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); failures++; } } while (0)

typedef struct found_files {
    char eu_ages[1024], eu_seasons[1024], us_seasons[1024], combined[1024], other[1024], older[1024];
    char us_ages[1024], jp_ages[1024], jp_seasons[1024], pl_ages[1024], pl_seasons[1024];   /* the editions' test: Kaxus's patches, found by name */
    char pt_ages[1024], pt_seasons[1024];   /* Kl3b1nh0's patches 1.0, found by their SHA-1 */
    char zh_cn_ages[1024], ko_ages[1024];   /* the Chinese translation's patch and Herrero and team's, the same */
} found_files;

static OraclesRomRevision revision_of(const char *path)
{
    char error[160];
    size_t size = 0;
    uint8_t *data = oracles_rom_read_file(path, &size, error, sizeof error);
    OraclesRomInfo info;
    const OraclesRomRevision revision = data && oracles_rom_identify(data, size, &info, error, sizeof error) == 0 ? info.revision : ORACLES_ROM_REVISION_UNKNOWN;
    free(data);
    return revision;
}

static void find_files(const char *dir, found_files *f)
{
    memset(f, 0, sizeof *f);
    DIR *listing = opendir(dir);
    struct dirent *entry;
    while (listing && (entry = readdir(listing))) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || strcmp(entry->d_name + n - 4, ".gbc")) continue;
        char path[1024];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        const OraclesRomRevision revision = revision_of(path);
        char *into = revision == ORACLES_ROM_REVISION_AGES_EU ? f->eu_ages : revision == ORACLES_ROM_REVISION_SEASONS_EU ? f->eu_seasons
                     : revision == ORACLES_ROM_REVISION_SEASONS_US ? f->us_seasons : revision == ORACLES_ROM_REVISION_AGES_US ? f->us_ages
                     : revision == ORACLES_ROM_REVISION_AGES_JP ? f->jp_ages : revision == ORACLES_ROM_REVISION_SEASONS_JP ? f->jp_seasons : NULL;
        if (into) snprintf(into, sizeof f->eu_ages, "%s", path);
    }
    if (listing) closedir(listing);
    listing = opendir(dir);
    while (listing && (entry = readdir(listing)))
        if (!strcmp(entry->d_name, "Oracle of Ages - Patch PL.bps")) snprintf(f->pl_ages, sizeof f->pl_ages, "%s/%s", dir, entry->d_name);
        else if (!strcmp(entry->d_name, "Oracle of Seasons - Patch PL.bps")) snprintf(f->pl_seasons, sizeof f->pl_seasons, "%s/%s", dir, entry->d_name);
    if (listing) closedir(listing);
    /* Kl3b1nh0's patches, by their SHA-1; Ages' Chinese and Korean ones too. */
    listing = opendir(dir);
    while (listing && (entry = readdir(listing))) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || (strcmp(entry->d_name + n - 4, ".ips") && strcmp(entry->d_name + n - 4, ".bps"))) continue;
        char path[1024], error[160], sha1[41];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        size_t size = 0;
        uint8_t *patch = oracles_bps_read_file(path, &size, error, sizeof error);
        if (patch) oracles_sha1_hex(patch, size, sha1);
        const OraclesGame game = patch ? oracles_language_patch_game(sha1, ORACLES_LANGUAGE_PORTUGUESE_BR) : ORACLES_GAME_UNKNOWN;
        if (patch && oracles_language_patch_game(sha1, ORACLES_LANGUAGE_CHINESE_SIMPLIFIED) == ORACLES_GAME_AGES) snprintf(f->zh_cn_ages, sizeof f->zh_cn_ages, "%s", path);
        if (patch && oracles_language_patch_game(sha1, ORACLES_LANGUAGE_KOREAN) == ORACLES_GAME_AGES) snprintf(f->ko_ages, sizeof f->ko_ages, "%s", path);
        free(patch);
        if (game != ORACLES_GAME_UNKNOWN) snprintf(game == ORACLES_GAME_AGES ? f->pt_ages : f->pt_seasons, sizeof f->pt_ages, "%s", path);
    }
    if (listing) closedir(listing);
    /* The English patch of Oracles Combined 1.6: the one whose image of the two joined is it; another, made for other
     * ROMs. */
    listing = f->eu_ages[0] && f->eu_seasons[0] ? opendir(dir) : NULL;
    while (listing && (entry = readdir(listing))) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || strcmp(entry->d_name + n - 4, ".bps")) continue;
        char path[1024], error[160];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        size_t size = 0;
        uint8_t *image = oracles_bps_apply_joined_files(f->eu_ages, f->eu_seasons, path, &size, error, sizeof error);
        OraclesRomInfo info;
        const int identified = image && oracles_rom_identify(image, size, &info, error, sizeof error) == 0;
        if (identified && info.revision == ORACLES_ROM_REVISION_COMBINED_1_6_EN) snprintf(f->combined, sizeof f->combined, "%s", path);
        else if (identified && info.revision == ORACLES_ROM_REVISION_COMBINED_1_5_EN) snprintf(f->older, sizeof f->older, "%s", path);
        else if (!image && !strcmp(error, oracles_bps_other_base)) snprintf(f->other, sizeof f->other, "%s", path);
        free(image);
    }
    if (listing) closedir(listing);
}

static int copy_file(const char *from, const char *to)
{
    char error[160];
    size_t size = 0;
    uint8_t *data = oracles_rom_read_file(from, &size, error, sizeof error);
    FILE *out = data ? fopen(to, "wb") : NULL;
    const int copied = out && fwrite(data, 1, size, out) == size;
    if (out) fclose(out);
    free(data);
    return copied;
}

static OraclesHomeGames games;
static oracles_settings settings;
static OraclesHomeHost host;
static OraclesHomeNav nav;

static const OraclesHomeGame *refresh(void)
{
    oracles_home_init(&nav);
    host.refresh(host.opaque, &nav, NULL);
    return &nav.games[ORACLES_HOME_GAME_COMBINED];
}

static void put(const char *path, const char *text)
{
    FILE *out = fopen(path, "wb");
    CHECK(out && fputs(text, out) >= 0);
    if (out) fclose(out);
}

static int holds(const char *path, const char *text)
{
    char got[128] = "";
    FILE *in = fopen(path, "rb");
    const size_t n = in ? fread(got, 1, sizeof got - 1, in) : 0;
    if (in) fclose(in);
    got[n] = 0;
    return in && !strcmp(got, text);
}

/* Whether the file has `line` (its "\n" a "\r\n" too, as Windows writes settings.txt). */
static int file_has(const char *path, const char *line)
{
    char text[65536] = "";
    FILE *in = fopen(path, "rb");
    size_t n = in ? fread(text, 1, sizeof text - 1, in) : 0;
    if (in) fclose(in);
    size_t kept = 0;
    for (size_t i = 0; i < n; i++) if (text[i] != '\r') text[kept++] = text[i];
    text[kept] = 0;
    return strstr(text, line) != NULL;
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

/* `path` dated `seconds` after now. */
static void later(const char *path, int seconds)
{
    struct utimbuf times;
    times.actime = times.modtime = time(NULL) + seconds;
    CHECK(utime(path, &times) == 0);
}

static unsigned files_in(const char *folder)
{
    int count = 0;
    char **names = SDL_GlobDirectory(folder, NULL, 0, &count);
    SDL_free(names);
    return (unsigned)count;
}

static void saves_folder(const char *work)
{
    char roms[1024], folder[1100], gone[1100], path[1300], line[1300], message[256];
    snprintf(roms, sizeof roms, "%s/saves-roms", work);
    snprintf(folder, sizeof folder, "%s/saves-chosen", work);
    snprintf(gone, sizeof gone, "%s/saves-unplugged", work);
    SDL_EnumerateDirectory(roms, removed, NULL);
    SDL_EnumerateDirectory(folder, removed, NULL);
    SDL_CreateDirectory(roms);
    SDL_CreateDirectory(folder);
    oracles_settings_defaults(&settings);
    snprintf(settings.path, sizeof settings.path, "%s/settings.txt", work);
    memset(&games, 0, sizeof games);
    games.settings = &settings;
    oracles_home_games_host(&games, &host);
    snprintf(settings.rom[ORACLES_SETTINGS_AGES], sizeof settings.rom[0], "%s/Ages.gbc", roms);
    snprintf(settings.patch[ORACLES_HOME_FAN_MOONRISE], sizeof settings.patch[0], "%s/Moonrise.bps", roms);
    snprintf(path, sizeof path, "%s/Ages.sav", roms); put(path, "ages");
    snprintf(path, sizeof path, "%s/Ages.state", roms); put(path, "ages state");
    snprintf(path, sizeof path, "%s/Moonrise.sav", roms); put(path, "moonrise");
    refresh();
    CHECK(nav.saves_shown && nav.saves_live && !nav.saves_folder[0] && !nav.saves_missing && !nav.games[ORACLES_HOME_GAME_AGES].save_in_folder);
    oracles_home_games_save_path(&games, ORACLES_HOME_GAME_AGES, path, sizeof path);
    snprintf(line, sizeof line, "%s/Ages.sav", roms);
    CHECK(!strcmp(path, line));

    /* A folder chosen: every save copied there, kept beside its file; settings.txt names it. */
    host.saves_moved(host.opaque, &nav, ORACLES_DIALOG_CHOSEN, folder);
    CHECK(!strcmp(settings.saves_folder, folder) && nav.saves_tone == ORACLES_TONE_OK && strstr(nav.saves_status, "copied here"));
    snprintf(line, sizeof line, "saves_folder=%s\n", folder);
    CHECK(file_has(settings.path, line));
    snprintf(path, sizeof path, "%s/Ages.sav", folder); CHECK(holds(path, "ages"));
    snprintf(path, sizeof path, "%s/Ages.state", folder); CHECK(holds(path, "ages state"));
    snprintf(path, sizeof path, "%s/Moonrise.sav", folder); CHECK(holds(path, "moonrise"));
    snprintf(path, sizeof path, "%s/Ages.sav", roms); CHECK(holds(path, "ages"));
    oracles_home_games_save_path(&games, ORACLES_HOME_GAME_MOONRISE, path, sizeof path);
    snprintf(line, sizeof line, "%s/Moonrise.sav", folder);
    CHECK(!strcmp(path, line));
    refresh();
    CHECK(!strcmp(nav.saves_folder, folder) && !nav.saves_missing && nav.games[ORACLES_HOME_GAME_AGES].save_in_folder);

    /* Played there meanwhile, then back beside each ROM: the play made there ends beside the ROM, its savestate with
     * it, the older files beside the ROM in Backups there; Moonrise Regalia's, the same, taken as copied. */
    snprintf(path, sizeof path, "%s/Ages.sav", folder); put(path, "ages played in the folder"); later(path, 120);
    host.saves_moved(host.opaque, &nav, ORACLES_DIALOG_CHOSEN, "");
    CHECK(!settings.saves_folder[0] && nav.saves_tone == ORACLES_TONE_OK && strstr(nav.saves_status, "went to Backups"));
    snprintf(path, sizeof path, "%s/Ages.sav", roms); CHECK(holds(path, "ages played in the folder"));
    snprintf(path, sizeof path, "%s/Ages.state", roms); CHECK(holds(path, "ages state"));
    snprintf(path, sizeof path, "%s/Backups", roms); CHECK(files_in(path) == 2u);
    snprintf(path, sizeof path, "%s/Ages.sav", folder); CHECK(holds(path, "ages played in the folder"));
    CHECK(file_has(settings.path, "saves_folder=\n"));

    /* A newer play there (another emulator's): kept, its date and the older one's said, in the warning's tone. */
    snprintf(path, sizeof path, "%s/Moonrise.sav", folder); put(path, "moonrise played elsewhere"); later(path, 600);
    host.saves_moved(host.opaque, &nav, ORACLES_DIALOG_CHOSEN, folder);
    CHECK(!strcmp(settings.saves_folder, folder) && nav.saves_tone == ORACLES_TONE_WARN && strstr(nav.saves_status, "Moonrise.sav here is newer (")
          && strstr(nav.saves_status, "kept"));
    CHECK(holds(path, "moonrise played elsewhere"));
    snprintf(path, sizeof path, "%s/Moonrise.sav", roms); CHECK(holds(path, "moonrise"));
    snprintf(path, sizeof path, "%s/Backups", folder); CHECK(files_in(path) == 0u);
    host.saves_moved(host.opaque, &nav, ORACLES_DIALOG_CHOSEN, "");
    CHECK(!settings.saves_folder[0]);
    snprintf(path, sizeof path, "%s/Moonrise.sav", roms); CHECK(holds(path, "moonrise played elsewhere"));

    /* settings.txt that cannot be written: the copy undone, the folder unchanged, the row says why. */
    char lone[1100];
    snprintf(lone, sizeof lone, "%s/saves-lone", work);
    SDL_EnumerateDirectory(lone, removed, NULL);
    SDL_CreateDirectory(lone);
    char kept_path[sizeof settings.path];
    snprintf(kept_path, sizeof kept_path, "%s", settings.path);
    snprintf(settings.path, sizeof settings.path, "%s/no-such-folder/settings.txt", work);
    host.saves_moved(host.opaque, &nav, ORACLES_DIALOG_CHOSEN, lone);
    CHECK(!settings.saves_folder[0] && nav.saves_tone == ORACLES_TONE_ERROR && strstr(nav.saves_status, "settings.txt cannot be written")
          && strstr(nav.saves_status, "nothing changed") && files_in(lone) == 0u);
    snprintf(settings.path, sizeof settings.path, "%s", kept_path);

    /* A folder that is not there, or two games of one name there, the case not counted: nothing changes. */
    host.saves_moved(host.opaque, &nav, ORACLES_DIALOG_CHOSEN, gone);
    CHECK(!settings.saves_folder[0] && nav.saves_tone == ORACLES_TONE_ERROR && strstr(nav.saves_status, "nothing changed"));
    snprintf(settings.patch[ORACLES_HOME_FAN_KINOMI], sizeof settings.patch[0], "%s/other/ages.bps", roms);
    host.saves_moved(host.opaque, &nav, ORACLES_DIALOG_CHOSEN, folder);
    CHECK(!settings.saves_folder[0] && nav.saves_tone == ORACLES_TONE_ERROR && strstr(nav.saves_status, "Ages.sav") && strstr(nav.saves_status, "Nothing changed"));
    /* Set by hand all the same: neither game starts, each named. */
    snprintf(settings.saves_folder, sizeof settings.saves_folder, "%s", folder);
    int clash_slow = 0;
    message[0] = 0;
    CHECK(host.start(host.opaque, ORACLES_HOME_START_KINOMI, &nav, NULL, NULL, NULL, message, sizeof message, &clash_slow) == 3);
    CHECK(strstr(message, "Gifts of Kinomi") && strstr(message, "Oracle of Ages") && strstr(message, "share one save") && strstr(message, "did not start"));
    settings.saves_folder[0] = 0;
    /* Cancelled: nothing said. */
    nav.saves_status[0] = 0;
    host.saves_moved(host.opaque, &nav, ORACLES_DIALOG_CANCELLED, "");
    CHECK(!nav.saves_status[0]);
    settings.patch[ORACLES_HOME_FAN_KINOMI][0] = 0;

    /* The folder gone (a drive unplugged): said on the row, no game started, the import refused, nothing made there. */
    snprintf(settings.saves_folder, sizeof settings.saves_folder, "%s", gone);
    refresh();
    OraclesTone tone;
    CHECK(nav.saves_missing && oracles_about_saves_status(&nav, &tone) && tone == ORACLES_TONE_ERROR);
    int slow = 0;
    message[0] = 0;
    CHECK(host.start(host.opaque, ORACLES_HOME_START_AGES, &nav, NULL, NULL, NULL, message, sizeof message, &slow) == 3 && strstr(message, "did not start"));
    nav.save_flow.state = ORACLES_SAVE_FLOW_CONFIRM;
    games.import.game = ORACLES_HOME_GAME_AGES;
    host.replace_save(host.opaque, ORACLES_HOME_GAME_AGES, &nav);
    CHECK(nav.save_flow.state == ORACLES_SAVE_FLOW_REFUSED && strstr(nav.save_flow.text, "not there"));
    CHECK(!oracles_saves_folder_there(gone));
    host.saves_moved(host.opaque, &nav, ORACLES_DIALOG_CHOSEN, folder);
    CHECK(!strcmp(settings.saves_folder, gone) && strstr(nav.saves_status, "plug its drive in"));
    /* Default all the same: back beside each ROM, nothing copied, said in the warning's tone. */
    host.saves_moved(host.opaque, &nav, ORACLES_DIALOG_CHOSEN, "");
    CHECK(!settings.saves_folder[0] && nav.saves_tone == ORACLES_TONE_WARN && strstr(nav.saves_status, "nothing copied"));
    CHECK(!oracles_saves_folder_there(gone) && file_has(settings.path, "saves_folder=\n"));
}

/* A ROM dropped or chosen while Settings' Saves folder is set: the save beside it copied there, the toast saying so; a
 * newer one there kept, the toast saying so. */
static void saves_adopted(const char *work, const char *rom)
{
    char roms[1024], folder[1100], seasons[1300], path[1300], message[256];
    snprintf(roms, sizeof roms, "%s/adopt-roms", work);
    snprintf(folder, sizeof folder, "%s/adopt-folder", work);
    SDL_EnumerateDirectory(roms, removed, NULL);
    SDL_EnumerateDirectory(folder, removed, NULL);
    SDL_CreateDirectory(roms);
    SDL_CreateDirectory(folder);
    oracles_settings_defaults(&settings);
    snprintf(settings.path, sizeof settings.path, "%s/settings.txt", work);
    memset(&games, 0, sizeof games);
    games.settings = &settings;
    oracles_home_games_host(&games, &host);
    snprintf(settings.saves_folder, sizeof settings.saves_folder, "%s", folder);
    snprintf(seasons, sizeof seasons, "%s/Seasons.gbc", roms);
    CHECK(copy_file(rom, seasons));
    snprintf(path, sizeof path, "%s/Seasons.sav", roms); put(path, "seasons beside");
    message[0] = 0;
    CHECK(host.drop(host.opaque, seasons, -1, message, sizeof message) == ORACLES_HOME_SEASONS);
    CHECK(strstr(message, "Oracle of Seasons ROM set") && strstr(message, "Its save copied to the saves folder"));
    snprintf(path, sizeof path, "%s/Seasons.sav", folder); CHECK(holds(path, "seasons beside"));
    /* Played in the folder since: chosen again, the newer one there kept. */
    put(path, "seasons in the folder"); later(path, 600);
    message[0] = 0;
    host.file_chosen(host.opaque, ORACLES_HOME_GAME_SEASONS, ORACLES_DIALOG_ROM, ORACLES_DIALOG_CHOSEN, seasons, 0, message, sizeof message);
    CHECK(strstr(message, "Seasons.sav is newer") && strstr(message, "kept") && holds(path, "seasons in the folder"));

    /* Its save named as Ages' there (ages.sav, Ages.sav): nothing copied, Ages' untouched, the toast names the clash. */
    char other[1100], lower[1300];
    snprintf(other, sizeof other, "%s/other", roms);
    SDL_CreateDirectory(other);
    snprintf(settings.rom[ORACLES_SETTINGS_AGES], sizeof settings.rom[0], "%s/Ages.gbc", roms);
    snprintf(path, sizeof path, "%s/Ages.sav", folder); put(path, "ages in the folder");
    snprintf(lower, sizeof lower, "%s/ages.gbc", other);
    CHECK(copy_file(rom, lower));
    snprintf(path, sizeof path, "%s/ages.sav", other); put(path, "seasons named ages"); later(path, 900);
    message[0] = 0;
    host.file_chosen(host.opaque, ORACLES_HOME_GAME_SEASONS, ORACLES_DIALOG_ROM, ORACLES_DIALOG_CHOSEN, lower, 0, message, sizeof message);
    CHECK(strstr(message, "nothing copied") && strstr(message, "Oracle of Ages") && !strcmp(settings.rom[ORACLES_SETTINGS_SEASONS], lower));
    snprintf(path, sizeof path, "%s/Ages.sav", folder); CHECK(holds(path, "ages in the folder"));
    snprintf(path, sizeof path, "%s/Backups", folder); CHECK(files_in(path) == 0u);
    settings.rom[ORACLES_SETTINGS_AGES][0] = 0;

    /* A game played with mods alone (its .mods files, no save): brought all the same. */
    snprintf(path, sizeof path, "%s/Seasons.sav", roms); remove(path);
    snprintf(path, sizeof path, "%s/Seasons.sav", folder); remove(path);
    snprintf(path, sizeof path, "%s/Seasons.mods.sav", roms); put(path, "seasons with mods");
    message[0] = 0;
    host.file_chosen(host.opaque, ORACLES_HOME_GAME_SEASONS, ORACLES_DIALOG_ROM, ORACLES_DIALOG_CHOSEN, seasons, 0, message, sizeof message);
    CHECK(strstr(message, "Its save copied to the saves folder"));
    snprintf(path, sizeof path, "%s/Seasons.mods.sav", folder); CHECK(holds(path, "seasons with mods"));

    /* The folder not there: nothing copied, the toast says so, for that game too. */
    snprintf(settings.saves_folder, sizeof settings.saves_folder, "%s/unplugged", work);
    message[0] = 0;
    host.file_chosen(host.opaque, ORACLES_HOME_GAME_SEASONS, ORACLES_DIALOG_ROM, ORACLES_DIALOG_CHOSEN, seasons, 0, message, sizeof message);
    CHECK(strstr(message, "The saves folder is not there") && strstr(message, "choose the file again"));
    settings.saves_folder[0] = 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: oracles-test-launcher-home-games WORK_DIR\n"); return 2; }
    saves_folder(argv[1]);
    /* The release the page recommends is the newest the ROM table knows. */
    CHECK(!strcmp(oracles_home_combined_release, oracles_rom_combined_version(ORACLES_ROM_REVISION_COMBINED_1_6_EN))
          && !oracles_rom_combined_deprecated(ORACLES_ROM_REVISION_COMBINED_1_6_EN) && oracles_rom_combined_deprecated(ORACLES_ROM_REVISION_COMBINED_1_5_EN));
    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    const char *dir = getenv("ORACLES_ROM_DIR");
    if (!dir || !*dir) { printf("home-games: ORACLES_ROM_DIR is not set: its saves folder checked, the rest skipped\n"); return 0; }
    found_files f;
    find_files(dir, &f);
    if (f.us_seasons[0]) saves_adopted(argv[1], f.us_seasons);
    if (!f.eu_ages[0] || !f.eu_seasons[0] || !f.us_seasons[0]) {
        printf("home-games: no European ROMs of Ages and Seasons and US ROM of Seasons in %s: skipped\n", dir);
        return 77;
    }
    oracles_settings_defaults(&settings);
    snprintf(settings.path, sizeof settings.path, "%s/settings.txt", argv[1]);
    memset(&games, 0, sizeof games);
    games.settings = &settings;
    oracles_home_games_host(&games, &host);
    char state[ORACLES_HOME_STATE_LENGTH], message[256];

    /* Its base: what is missing, then what is wrong, Ages' first. */
    const OraclesHomeGame *game = refresh();
    CHECK(game->rom == ORACLES_ROM_NONE && !strcmp(game->rom_reason, "No European ROM of Oracle of Ages chosen") && !game->usable);
    CHECK(game->joined[0].state == ORACLES_ROM_NONE && game->joined[1].state == ORACLES_ROM_NONE && !game->joined[0].file[0]);
    snprintf(settings.eu_rom[ORACLES_SETTINGS_AGES], sizeof settings.eu_rom[0], "%s", f.eu_ages);
    game = refresh();
    CHECK(game->rom == ORACLES_ROM_NONE && !strcmp(game->rom_reason, "No European ROM of Oracle of Seasons chosen"));
    /* Each on its row: Ages' recognized, with its file's name, Seasons' missing. */
    CHECK(game->joined[0].state == ORACLES_ROM_ORIGINAL && !strcmp(game->joined[0].file, strrchr(f.eu_ages, '/') + 1)
          && game->joined[1].state == ORACLES_ROM_NONE);
    oracles_home_state(&nav, ORACLES_HOME_HERO_COMBINED, state);
    CHECK(!strcmp(state, "ROM not found"));
    snprintf(settings.eu_rom[ORACLES_SETTINGS_SEASONS], sizeof settings.eu_rom[0], "%s", f.us_seasons);
    game = refresh();
    CHECK(game->rom == ORACLES_ROM_UNRECOGNISED && !strcmp(game->rom_reason, "Not the European ROM of Oracle of Seasons") && !game->usable);
    CHECK(game->joined[0].state == ORACLES_ROM_ORIGINAL && game->joined[1].state == ORACLES_ROM_UNRECOGNISED
          && !strcmp(game->joined[1].file, strrchr(f.us_seasons, '/') + 1));
    oracles_home_state(&nav, ORACLES_HOME_HERO_COMBINED, state);
    CHECK(!strcmp(state, "European ROM refused"));
    settings.eu_rom[ORACLES_SETTINGS_SEASONS][0] = 0;

    /* Seasons' row's dialog, a European ROM's: another ROM refused with a toast, nothing kept. */
    message[0] = 0;
    host.file_chosen(host.opaque, ORACLES_HOME_GAME_COMBINED, ORACLES_DIALOG_EU_ROM, ORACLES_DIALOG_CHOSEN, f.us_seasons, 0, message, sizeof message);
    CHECK(!strcmp(message, "Refused: Oracles Combined is made of the European ROMs of Ages and Seasons") && !settings.eu_rom[ORACLES_SETTINGS_SEASONS][0]);

    /* A ROM chosen on its page: the US ROM of Seasons refused with a toast, the European ROM kept as Seasons'. */
    message[0] = 0;
    host.file_chosen(host.opaque, ORACLES_HOME_GAME_COMBINED, ORACLES_DIALOG_ROM, ORACLES_DIALOG_CHOSEN, f.us_seasons, 0, message, sizeof message);
    CHECK(!strcmp(message, "Refused: Oracles Combined is made of the European ROMs of Ages and Seasons") && !settings.eu_rom[ORACLES_SETTINGS_SEASONS][0]);
    message[0] = 0;
    host.file_chosen(host.opaque, ORACLES_HOME_GAME_COMBINED, ORACLES_DIALOG_ROM, ORACLES_DIALOG_CHOSEN, f.eu_seasons, 0, message, sizeof message);
    CHECK(!strcmp(message, "Oracle of Seasons European ROM set") && !strcmp(settings.eu_rom[ORACLES_SETTINGS_SEASONS], f.eu_seasons));
    /* Dropped on its page, the same. */
    message[0] = 0;
    CHECK(host.drop(host.opaque, f.us_seasons, ORACLES_HOME_GAME_COMBINED, message, sizeof message) == -1);
    CHECK(!strcmp(message, "Refused: Oracles Combined is made of the European ROMs of Ages and Seasons")
          && !strcmp(settings.eu_rom[ORACLES_SETTINGS_SEASONS], f.eu_seasons));
    game = refresh();
    CHECK(game->rom == ORACLES_ROM_ORIGINAL && game->patch == ORACLES_ROM_NONE && !game->usable);
    oracles_home_state(&nav, ORACLES_HOME_HERO_COMBINED, state);
    CHECK(!strcmp(state, "Patch not found"));

    if (!f.combined[0]) {
        printf("home-games: no English patch of Oracles Combined 1.6 in %s: its image not checked, and an Oracle's editions skipped\n", dir);
        return failures ? 1 : 0;
    }
    /* Its patch dropped on the home screen: Oracles Combined's, made of the two joined. */
    message[0] = 0;
    CHECK(host.drop(host.opaque, f.combined, -1, message, sizeof message) == ORACLES_HOME_FAN);
    CHECK(!strcmp(message, "Oracles Combined patch set") && !strcmp(settings.patch[ORACLES_HOME_FAN_COMBINED], f.combined));
    game = refresh();
    CHECK(game->image == ORACLES_ROM_ORIGINAL && game->image_language && !strcmp(game->image_language, "English") && game->usable);
    CHECK(!strcmp(games.joined_found.path, f.eu_seasons));
    /* A patch made for other ROMs: refused, saying which it needs. */
    if (f.other[0]) {
        snprintf(settings.patch[ORACLES_HOME_FAN_COMBINED], sizeof settings.patch[0], "%s", f.other);
        game = refresh();
        CHECK(game->image == ORACLES_ROM_REFUSED && !strcmp(game->image_reason, "this patch is not made for the European ROMs of Ages and Seasons"));
        oracles_home_state(&nav, ORACLES_HOME_HERO_COMBINED, state);
        CHECK(!strcmp(state, "Patch refused"));
        snprintf(settings.patch[ORACLES_HOME_FAN_COMBINED], sizeof settings.patch[0], "%s", f.combined);
        game = refresh();
        CHECK(game->image == ORACLES_ROM_ORIGINAL);
    }
    /* The English patch of release 1.5: its image recognised as that older release, in every profile, its line saying so;
     * built and dropped on the home screen, it is Ages' ROM, named as 1.6's image is. */
    if (f.older[0]) {
        char text[ORACLES_HOME_TEXT_LENGTH], built[1100], error[160], save[1300], save_before[1300];
        OraclesTone tone;
        snprintf(settings.patch[ORACLES_HOME_FAN_COMBINED], sizeof settings.patch[0], "%s", f.older);
        for (int again = 0; again < 2; again++) {   /* read, then kept while the files are the same */
            game = refresh();
            CHECK(game->image == ORACLES_ROM_ORIGINAL && game->usable && game->image_older && !strcmp(game->image_older, "1.5"));
            CHECK(game->image_language && !strcmp(game->image_language, "English"));
            oracles_page_image_status(game, text, sizeof text, &tone);
            CHECK(!strcmp(text, "Oracles Combined v1.5 \xc2\xb7 English: older release, 1.6 recommended") && tone == ORACLES_TONE_WARN);
            CHECK(oracles_page_profile(game, ORACLES_PROFILE_ENHANCED) == ORACLES_PROFILE_ENHANCED);
        }
        size_t size = 0;
        uint8_t *image = oracles_bps_apply_joined_files(f.eu_ages, f.eu_seasons, f.older, &size, error, sizeof error);
        snprintf(built, sizeof built, "%s/combined-older.gbc", argv[1]);
        FILE *out = image ? fopen(built, "wb") : NULL;
        CHECK(out && fwrite(image, 1, size, out) == size);
        if (out) fclose(out);
        free(image);
        message[0] = 0;
        CHECK(host.drop(host.opaque, built, -1, message, sizeof message) == ORACLES_HOME_AGES);
        CHECK(!strcmp(message, "Oracle of Ages ROM set: Oracles Combined, Faithful only; see Fan games"));
        refresh();
        const OraclesHomeGame *ages = &nav.games[ORACLES_HOME_GAME_AGES];
        CHECK(ages->rom == ORACLES_ROM_UNRECOGNISED && ages->usable && ages->combined);
        oracles_page_rom_status(ages, text, sizeof text, &tone);
        CHECK(!strcmp(text, "Oracles Combined image, Faithful only; see Fan games") && tone == ORACLES_TONE_WARN);
        settings.rom[ORACLES_SETTINGS_AGES][0] = 0;
        remove(built);
        /* Release 1.6's patch put in place of 1.5's, under the same name: the same game, its save, its item hotkeys and
         * its language kept, its image now the newest release's. */
        char same_name[1100];
        snprintf(same_name, sizeof same_name, "%s/Oracles Combined (EN).bps", argv[1]);
        CHECK(copy_file(f.older, same_name));
        snprintf(settings.patch[ORACLES_HOME_FAN_COMBINED], sizeof settings.patch[0], "%s", same_name);
        settings.item_hotkeys[oracles_home_hotkey_slots(ORACLES_HOME_GAME_COMBINED)] = ORACLES_HOTKEYS_USE;
        game = refresh();
        CHECK(game->image == ORACLES_ROM_ORIGINAL && game->image_older && game->hotkeys == ORACLES_HOTKEYS_USE);
        oracles_home_games_save_path(&games, ORACLES_HOME_GAME_COMBINED, save_before, sizeof save_before);
        CHECK(copy_file(f.combined, same_name));
        struct utimbuf replaced = { 1100000000, 1100000000 };
        CHECK(utime(same_name, &replaced) == 0);
        /* Read again as the window gets the focus back: the games' files alone, the rest of the page as it was. */
        nav.display.filter_shown = 3;
        nav.display.window_chosen = 1;
        nav.mods[ORACLES_HOME_GAME_AGES].count = 1;
        host.refresh_files(host.opaque, &nav);
        CHECK(nav.games[ORACLES_HOME_GAME_COMBINED].image == ORACLES_ROM_ORIGINAL && !nav.games[ORACLES_HOME_GAME_COMBINED].image_older);
        CHECK(nav.display.filter_shown == 3 && nav.display.window_chosen == 1 && nav.mods[ORACLES_HOME_GAME_AGES].count == 1);
        game = refresh();
        oracles_home_games_save_path(&games, ORACLES_HOME_GAME_COMBINED, save, sizeof save);
        CHECK(game->image == ORACLES_ROM_ORIGINAL && !game->image_older && game->usable && game->hotkeys == ORACLES_HOTKEYS_USE);
        CHECK(game->image_language && !strcmp(game->image_language, "English") && !strcmp(save, save_before) && strstr(save, "Oracles Combined (EN)"));
        oracles_page_image_status(game, text, sizeof text, &tone);
        CHECK(!strcmp(text, "Patched image recognized: Oracles Combined v1.6 \xc2\xb7 English") && tone == ORACLES_TONE_OK);
        settings.item_hotkeys[oracles_home_hotkey_slots(ORACLES_HOME_GAME_COMBINED)] = ORACLES_HOTKEYS_OFF;
        remove(same_name);
        snprintf(settings.patch[ORACLES_HOME_FAN_COMBINED], sizeof settings.patch[0], "%s", f.combined);
        game = refresh();
        CHECK(game->image == ORACLES_ROM_ORIGINAL && !game->image_older);
    }
    /* Seasons' European ROM alone changed (another copy of it): the image is built again with it. */
    char copy[1100];
    snprintf(copy, sizeof copy, "%s/seasons-eu-copy.gbc", argv[1]);
    CHECK(copy_file(f.eu_seasons, copy));
    snprintf(settings.eu_rom[ORACLES_SETTINGS_SEASONS], sizeof settings.eu_rom[0], "%s", copy);
    game = refresh();
    CHECK(game->image == ORACLES_ROM_ORIGINAL && game->usable && !strcmp(games.joined_found.path, copy));
    /* The same file changed in place into another ROM (dated otherwise, the second it was copied in being the same):
     * read again, refused. */
    CHECK(copy_file(f.us_seasons, copy));
    struct utimbuf dated = { 1000000000, 1000000000 };
    CHECK(utime(copy, &dated) == 0);
    game = refresh();
    CHECK(game->rom == ORACLES_ROM_UNRECOGNISED && !game->usable);
    remove(copy);

    /* Cartridge › Editions of Ages: its Japanese ROM and Kaxus's patch chosen in their dialogs, kept and recognized,
     * another file said not to be the game's and setting the language back to English; removed on the page and stored,
     * gone from settings.txt with the language they gave. */
    if (f.us_ages[0] && f.jp_ages[0] && f.jp_seasons[0] && f.pl_ages[0]) {
        snprintf(settings.rom[ORACLES_SETTINGS_AGES], sizeof settings.rom[0], "%s", f.us_ages);
        host.file_chosen(host.opaque, ORACLES_HOME_GAME_AGES, ORACLES_DIALOG_JP_ROM, ORACLES_DIALOG_CHOSEN, f.jp_ages, 0, message, sizeof message);
        host.file_chosen(host.opaque, ORACLES_HOME_GAME_AGES, ORACLES_DIALOG_PL_ROM, ORACLES_DIALOG_CHOSEN, f.pl_ages, 0, message, sizeof message);
        CHECK(!strcmp(settings.jp_rom[ORACLES_SETTINGS_AGES], f.jp_ages) && !strcmp(settings.pl_rom[ORACLES_SETTINGS_AGES], f.pl_ages));
        /* --eu-rom without --language, Ages in Japanese or Polish: taken when it is that language's ROM or patch, by its
         * SHA-1 (copies elsewhere); a European ROM, the other language's source or the other game's, set aside for
         * jp_rom_ages= or pl_rom_ages=, and nothing without them. */
        char jp_copy[1100], pl_copy[1100];
        snprintf(jp_copy, sizeof jp_copy, "%s/ages-jp-copy.gbc", argv[1]);
        snprintf(pl_copy, sizeof pl_copy, "%s/ages-pl-copy.bps", argv[1]);
        CHECK(copy_file(f.jp_ages, jp_copy) && copy_file(f.pl_ages, pl_copy));
        const char *const jp_set = settings.jp_rom[ORACLES_SETTINGS_AGES], *const pl_set = settings.pl_rom[ORACLES_SETTINGS_AGES];
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, NULL) == jp_set);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, jp_copy) == jp_copy);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, f.eu_ages) == jp_set);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, pl_copy) == jp_set);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, f.jp_seasons) == jp_set);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_POLISH, NULL) == pl_set);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_POLISH, pl_copy) == pl_copy);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_POLISH, f.eu_ages) == pl_set);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_POLISH, jp_copy) == pl_set);
        settings.jp_rom[ORACLES_SETTINGS_AGES][0] = 0;
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, f.eu_ages) == NULL);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, jp_copy) == jp_copy);
        snprintf(settings.jp_rom[ORACLES_SETTINGS_AGES], sizeof settings.jp_rom[0], "%s", f.jp_ages);
        /* The Polish ROM Kaxus's patch makes, given as a .gbc: Polish's source, not Japanese's. */
        char pl_gbc[1100], refused[160];
        snprintf(pl_gbc, sizeof pl_gbc, "%s/ages-pl.gbc", argv[1]);
        size_t us_size = 0, patch_size = 0, made_size = 0;
        uint8_t *us = oracles_rom_read_file(f.us_ages, &us_size, refused, sizeof refused);
        uint8_t *patch = oracles_bps_read_file(f.pl_ages, &patch_size, refused, sizeof refused);
        uint8_t *made = us && patch ? oracles_bps_apply(us, us_size, patch, patch_size, &made_size, refused, sizeof refused) : NULL;
        FILE *out = made ? fopen(pl_gbc, "wb") : NULL;
        CHECK(out && fwrite(made, 1, made_size, out) == made_size);
        if (out) fclose(out);
        free(us);
        free(patch);
        free(made);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_POLISH, pl_gbc) == pl_gbc);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, pl_gbc) == jp_set);
        /* Start game's decision: the session's source and language, a European ROM set aside, --language with --eu-rom
         * left as given; another file in settings.txt, or none, said and played in English. */
        char note[ORACLES_HOME_TEXT_LENGTH + 128] = "";
        OraclesSessionOptions o = { .eu_rom_path = f.eu_ages };
        oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, 1, &o, note, sizeof note);
        CHECK(o.eu_rom_path == jp_set && o.language && !strcmp(o.language, "ja") && !note[0]);
        o = (OraclesSessionOptions){ .eu_rom_path = jp_copy };
        oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, 1, &o, note, sizeof note);
        CHECK(o.eu_rom_path == jp_copy && o.language && !strcmp(o.language, "ja") && !note[0]);
        o = (OraclesSessionOptions){ .eu_rom_path = f.eu_ages };
        oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_POLISH, 1, &o, note, sizeof note);
        CHECK(o.eu_rom_path == pl_set && o.language && !strcmp(o.language, "pl") && !note[0]);
        o = (OraclesSessionOptions){ .eu_rom_path = pl_gbc };
        oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_POLISH, 1, &o, note, sizeof note);
        CHECK(o.eu_rom_path == pl_gbc && o.language && !strcmp(o.language, "pl") && !note[0]);
        o = (OraclesSessionOptions){ .language = "ja", .eu_rom_path = f.eu_ages };
        oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, 1, &o, note, sizeof note);
        CHECK(o.eu_rom_path == f.eu_ages && !strcmp(o.language, "ja"));
        o = (OraclesSessionOptions){ .language = "ja" };
        oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, 1, &o, note, sizeof note);
        CHECK(o.eu_rom_path == jp_set && o.language && !strcmp(o.language, "ja"));
        o = (OraclesSessionOptions){ .eu_rom_path = f.eu_ages };
        oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, 0, 1, &o, note, sizeof note);
        CHECK(o.eu_rom_path == f.eu_ages && !o.language);
        oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_JAPANESE, 0, &o, note, sizeof note);
        CHECK(o.eu_rom_path == jp_set && !o.language && !note[0]);
        char pl_kept[ORACLES_SETTINGS_PATH_LENGTH];
        snprintf(pl_kept, sizeof pl_kept, "%s", settings.pl_rom[ORACLES_SETTINGS_AGES]);
        snprintf(settings.pl_rom[ORACLES_SETTINGS_AGES], sizeof settings.pl_rom[0], "%s", f.jp_ages);
        o = (OraclesSessionOptions){ .eu_rom_path = f.eu_ages };
        oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_POLISH, 1, &o, note, sizeof note);
        CHECK(o.eu_rom_path == pl_set && !o.language && strstr(note, "is not the Polish ROM of Oracle of Ages nor its patch: the game played in English."));
        settings.pl_rom[ORACLES_SETTINGS_AGES][0] = 0;
        o = (OraclesSessionOptions){ .eu_rom_path = f.eu_ages };
        oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_POLISH, 1, &o, note, sizeof note);
        CHECK(!o.eu_rom_path && !o.language && !strncmp(note, "No Polish ROM of Oracle of Ages: the game played in English.", 60));
        snprintf(settings.pl_rom[ORACLES_SETTINGS_AGES], sizeof settings.pl_rom[0], "%s", pl_kept);
        /* Seasons alike: its Japanese ROM and Kaxus's patch of it taken, Ages' set aside, nothing in its settings. */
        if (f.pl_seasons[0]) {
            CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_JAPANESE, f.jp_seasons) == f.jp_seasons);
            CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_JAPANESE, f.jp_ages) == NULL);
            CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_POLISH, f.pl_seasons) == f.pl_seasons);
            CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_POLISH, f.pl_ages) == NULL);
            CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_POLISH, f.eu_seasons) == NULL);
            o = (OraclesSessionOptions){ .eu_rom_path = f.pl_seasons };
            oracles_home_own_language(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_POLISH, 1, &o, note, sizeof note);
            CHECK(o.eu_rom_path == f.pl_seasons && o.language && !strcmp(o.language, "pl") && !note[0]);
            o = (OraclesSessionOptions){ .eu_rom_path = f.pl_ages };
            oracles_home_own_language(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_POLISH, 1, &o, note, sizeof note);
            CHECK(!o.eu_rom_path && !o.language && !strncmp(note, "No Polish ROM of Oracle of Seasons", 34));
        } else printf("home-games: no Kaxus's patch of Seasons in %s: Seasons' editions skipped\n", dir);
        /* The Chinese translation's patch applies to the Japanese ROM of Cartridge › Editions, wherever the files
         * are: the session takes it as the patch's base; without it, the game plays in English and says why.  Herrero and team's
         * patch applies to the US ROM, with no base. */
        if (f.zh_cn_ages[0] && f.ko_ages[0]) {
            snprintf(settings.zh_cn_rom[ORACLES_SETTINGS_AGES], sizeof settings.zh_cn_rom[0], "%s", f.zh_cn_ages);
            snprintf(settings.ko_rom[ORACLES_SETTINGS_AGES], sizeof settings.ko_rom[0], "%s", f.ko_ages);
            o = (OraclesSessionOptions){ 0 };
            oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_CHINESE_SIMPLIFIED, 1, &o, note, sizeof note);
            CHECK(o.eu_rom_path == settings.zh_cn_rom[ORACLES_SETTINGS_AGES] && o.language && !strcmp(o.language, "zh-cn") && !note[0]
                  && o.language_base == jp_set);
            char jp_kept[ORACLES_SETTINGS_PATH_LENGTH];
            snprintf(jp_kept, sizeof jp_kept, "%s", jp_set);
            settings.jp_rom[ORACLES_SETTINGS_AGES][0] = 0;
            o = (OraclesSessionOptions){ 0 };
            oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_CHINESE_SIMPLIFIED, 1, &o, note, sizeof note);
            CHECK(!o.language && !o.language_base && strstr(note, "patch of Oracle of Ages applies to its Japanese ROM, not chosen or not recognized: the game played in English."));
            snprintf(settings.jp_rom[ORACLES_SETTINGS_AGES], sizeof settings.jp_rom[0], "%s", jp_kept);
            o = (OraclesSessionOptions){ 0 };
            oracles_home_own_language(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_KOREAN, 1, &o, note, sizeof note);
            CHECK(o.eu_rom_path == settings.ko_rom[ORACLES_SETTINGS_AGES] && o.language && !strcmp(o.language, "ko") && !note[0] && !o.language_base);
            /* The Korean patch is no Chinese source. */
            CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_AGES, ORACLES_SETTINGS_CHINESE_TRADITIONAL, f.ko_ages) == NULL);
            /* Another Japanese ROM with Chinese from the patch chosen: back to English (US). */
            settings.language[ORACLES_SETTINGS_AGES] = ORACLES_SETTINGS_CHINESE_SIMPLIFIED;
            host.file_chosen(host.opaque, ORACLES_HOME_GAME_AGES, ORACLES_DIALOG_JP_ROM, ORACLES_DIALOG_CHOSEN, f.jp_seasons, 0, message, sizeof message);
            CHECK(settings.language[ORACLES_SETTINGS_AGES] == 0);
            host.file_chosen(host.opaque, ORACLES_HOME_GAME_AGES, ORACLES_DIALOG_JP_ROM, ORACLES_DIALOG_CHOSEN, jp_kept, 0, message, sizeof message);
            /* Korean chosen from its dialog: kept, Korean kept. */
            settings.language[ORACLES_SETTINGS_AGES] = ORACLES_SETTINGS_KOREAN;
            host.file_chosen(host.opaque, ORACLES_HOME_GAME_AGES, ORACLES_DIALOG_KO_ROM, ORACLES_DIALOG_CHOSEN, f.ko_ages, 0, message, sizeof message);
            CHECK(!strcmp(settings.ko_rom[ORACLES_SETTINGS_AGES], f.ko_ages) && settings.language[ORACLES_SETTINGS_AGES] == ORACLES_SETTINGS_KOREAN);
            settings.language[ORACLES_SETTINGS_AGES] = 0;
            settings.zh_cn_rom[ORACLES_SETTINGS_AGES][0] = settings.ko_rom[ORACLES_SETTINGS_AGES][0] = 0;
        } else printf("home-games: no Chinese or Korean patch of Ages in %s: their sources skipped\n", dir);
        remove(pl_gbc);
        oracles_home_files_forget(&games.files);
        remove(jp_copy);
        remove(pl_copy);
        settings.language[ORACLES_SETTINGS_AGES] = ORACLES_SETTINGS_JAPANESE;
        refresh();
        OraclesHomeGame *ages = &nav.games[ORACLES_HOME_GAME_AGES];
        CHECK(ages->editions[0].state == ORACLES_ROM_ORIGINAL && ages->editions[1].state == ORACLES_ROM_ORIGINAL && ages->editions[1].patch == 1);
        CHECK(!strcmp(ages->editions[0].file, strrchr(f.jp_ages, '/') + 1) && oracles_page_language(&nav, ages) == ORACLES_PAGE_JAPANESE);
        nav.entry = ORACLES_HOME_AGES;
        OraclesHomeItem items[ORACLES_HOME_MAX_ITEMS];
        oracles_home_items(&nav, items);
        CHECK(items[1].note && !strcmp(items[1].note, "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e"));
        /* Seasons' Japanese ROM for Ages: not its own, Japanese back to English. */
        host.file_chosen(host.opaque, ORACLES_HOME_GAME_AGES, ORACLES_DIALOG_JP_ROM, ORACLES_DIALOG_CHOSEN, f.jp_seasons, 0, message, sizeof message);
        refresh();
        CHECK(ages->editions[0].state == ORACLES_ROM_UNRECOGNISED && settings.language[ORACLES_SETTINGS_AGES] == 0);
        /* Polski chosen, then its source removed on Cartridge › Editions: the setting and the language go when stored. */
        settings.language[ORACLES_SETTINGS_AGES] = ORACLES_SETTINGS_POLISH;
        refresh();
        nav.entry = ORACLES_HOME_AGES;
        nav.screen = ORACLES_SCREEN_GAME;
        nav.editions = 1;
        nav.row = ORACLES_ROW_PL_ROM;
        nav.eu_action = 1;
        CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && ages->language == 0);
        host.store(host.opaque, &nav);
        CHECK(!settings.pl_rom[ORACLES_SETTINGS_AGES][0] && settings.language[ORACLES_SETTINGS_AGES] == 0 && settings.jp_rom[ORACLES_SETTINGS_AGES][0]);
        /* Japanese chosen without its source (written by hand, or the file not chosen yet): kept when stored, the game
         * in English meanwhile, Japanese back with the source. */
        settings.jp_rom[ORACLES_SETTINGS_AGES][0] = 0;
        settings.language[ORACLES_SETTINGS_AGES] = ORACLES_SETTINGS_JAPANESE;
        refresh();
        CHECK(ages->editions[0].state == ORACLES_ROM_NONE && oracles_page_language(&nav, ages) == 0);
        host.store(host.opaque, &nav);
        CHECK(settings.language[ORACLES_SETTINGS_AGES] == ORACLES_SETTINGS_JAPANESE);
        /* Dropped on Ages' page, Cartridge's or Cartridge › Editions': the Japanese ROM goes to its Japanese ROM, never to
         * rom_ages=, a toast saying so; and Japanese comes back with it. */
        message[0] = 0;
        CHECK(host.drop(host.opaque, f.jp_ages, ORACLES_HOME_GAME_AGES, message, sizeof message) == -1);
        CHECK(!strcmp(settings.rom[ORACLES_SETTINGS_AGES], f.us_ages) && !strcmp(settings.jp_rom[ORACLES_SETTINGS_AGES], f.jp_ages));
        CHECK(!strcmp(message, "Oracle of Ages Japanese ROM set in Cartridge \xe2\x80\xba Editions"));
        refresh();
        CHECK(oracles_page_language(&nav, ages) == ORACLES_PAGE_JAPANESE);
        /* Kaxus's patch dropped on the home screen: Ages' Polish source, the home screen then on Ages. */
        message[0] = 0;
        CHECK(host.drop(host.opaque, f.pl_ages, -1, message, sizeof message) == ORACLES_HOME_AGES);
        CHECK(!strcmp(settings.pl_rom[ORACLES_SETTINGS_AGES], f.pl_ages) && !strcmp(message, "Oracle of Ages Polish ROM or patch set in Cartridge \xe2\x80\xba Editions"));
        CHECK(!strcmp(settings.rom[ORACLES_SETTINGS_AGES], f.us_ages));
        /* Seasons' Japanese ROM dropped on Ages' page: Seasons' Japanese ROM, Ages' untouched. */
        CHECK(host.drop(host.opaque, f.jp_seasons, ORACLES_HOME_GAME_AGES, message, sizeof message) == -1);
        CHECK(!strcmp(settings.jp_rom[ORACLES_SETTINGS_SEASONS], f.jp_seasons) && !strcmp(settings.jp_rom[ORACLES_SETTINGS_AGES], f.jp_ages));
        CHECK(!strcmp(settings.rom[ORACLES_SETTINGS_AGES], f.us_ages) && !settings.rom[ORACLES_SETTINGS_SEASONS][0]);
        CHECK(!strcmp(message, "Oracle of Seasons Japanese ROM set in Cartridge \xe2\x80\xba Editions: it plays with the US ROM, still to choose"));
        /* Choose ROM… given the Japanese ROM: never Ages' ROM, filed in Cartridge › Editions, the toast saying so. */
        settings.jp_rom[ORACLES_SETTINGS_AGES][0] = 0;
        message[0] = 0;
        host.file_chosen(host.opaque, ORACLES_HOME_GAME_AGES, ORACLES_DIALOG_ROM, ORACLES_DIALOG_CHOSEN, f.jp_ages, 0, message, sizeof message);
        CHECK(!strcmp(settings.rom[ORACLES_SETTINGS_AGES], f.us_ages) && !strcmp(settings.jp_rom[ORACLES_SETTINGS_AGES], f.jp_ages));
        CHECK(!strcmp(message, "Oracle of Ages Japanese ROM set in Cartridge \xe2\x80\xba Editions"));
        /* Seasons' European ROM dropped on Ages' page: Seasons' European ROM, a toast saying so, Ages' untouched. */
        settings.eu_rom[ORACLES_SETTINGS_AGES][0] = settings.eu_rom[ORACLES_SETTINGS_SEASONS][0] = 0;
        message[0] = 0;
        CHECK(host.drop(host.opaque, f.eu_seasons, ORACLES_HOME_GAME_AGES, message, sizeof message) == -1);
        CHECK(!strcmp(settings.eu_rom[ORACLES_SETTINGS_SEASONS], f.eu_seasons) && !settings.eu_rom[ORACLES_SETTINGS_AGES][0]);
        CHECK(!strcmp(message, "Oracle of Seasons European ROM set"));
        message[0] = 0;
        CHECK(host.drop(host.opaque, f.eu_ages, ORACLES_HOME_GAME_AGES, message, sizeof message) == -1 && !message[0]);
        CHECK(!strcmp(settings.eu_rom[ORACLES_SETTINGS_AGES], f.eu_ages));
        settings.eu_rom[ORACLES_SETTINGS_AGES][0] = settings.eu_rom[ORACLES_SETTINGS_SEASONS][0] = 0;
        settings.rom[ORACLES_SETTINGS_AGES][0] = settings.jp_rom[ORACLES_SETTINGS_AGES][0] = settings.pl_rom[ORACLES_SETTINGS_AGES][0] = 0;
        settings.jp_rom[ORACLES_SETTINGS_SEASONS][0] = 0;
        settings.language[ORACLES_SETTINGS_AGES] = 0;
    } else {
        printf("home-games: no US ROM of Ages, Japanese ROMs of Ages and Seasons or Kaxus's patch of Ages in %s: the editions skipped\n", dir);
    }

    /* Cartridge › Editions' Brazilian Portuguese source of Seasons: Kl3b1nh0's patch chosen in its dialog, kept and
     * recognized, Brazilian Portuguese then shown and played; the command line's --eu-rom taken for it only when it is that
     * patch; Ages' patch dropped on the home screen filed as Ages' source, and given to Choose ROM… never Ages' ROM;
     * removed on the page and stored, gone with the language it gave. */
    if (f.us_ages[0] && f.us_seasons[0] && f.pt_ages[0] && f.pt_seasons[0]) {
        snprintf(settings.rom[ORACLES_SETTINGS_AGES], sizeof settings.rom[0], "%s", f.us_ages);
        snprintf(settings.rom[ORACLES_SETTINGS_SEASONS], sizeof settings.rom[0], "%s", f.us_seasons);
        message[0] = 0;
        host.file_chosen(host.opaque, ORACLES_HOME_GAME_SEASONS, ORACLES_DIALOG_PT_BR_ROM, ORACLES_DIALOG_CHOSEN, f.pt_seasons, 0, message, sizeof message);
        CHECK(!strcmp(settings.pt_br_rom[ORACLES_SETTINGS_SEASONS], f.pt_seasons) && !settings.pt_br_rom[ORACLES_SETTINGS_AGES][0] && !message[0]);
        settings.language[ORACLES_SETTINGS_SEASONS] = ORACLES_SETTINGS_PORTUGUESE_BR;
        refresh();
        OraclesHomeGame *seasons = &nav.games[ORACLES_HOME_GAME_SEASONS];
        CHECK(seasons->editions[2].state == ORACLES_ROM_ORIGINAL && seasons->editions[2].patch == 1 && seasons->editions[1].state == ORACLES_ROM_NONE);
        CHECK(oracles_page_language(&nav, seasons) == ORACLES_PAGE_PORTUGUESE_BR && oracles_page_language_visible(seasons, ORACLES_PAGE_PORTUGUESE_BR));
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_PORTUGUESE_BR, NULL) == settings.pt_br_rom[ORACLES_SETTINGS_SEASONS]);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_PORTUGUESE_BR, f.pt_ages) == settings.pt_br_rom[ORACLES_SETTINGS_SEASONS]);
        CHECK(oracles_home_own_source(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_PORTUGUESE_BR, f.us_seasons) == settings.pt_br_rom[ORACLES_SETTINGS_SEASONS]);
        OraclesSessionOptions o = { .eu_rom_path = f.pt_seasons };
        char note[ORACLES_HOME_TEXT_LENGTH + 128];
        oracles_home_own_language(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_PORTUGUESE_BR, 1, &o, note, sizeof note);
        CHECK(o.eu_rom_path == f.pt_seasons && o.language && !strcmp(o.language, "pt-br") && !note[0]);
        o = (OraclesSessionOptions){ .eu_rom_path = f.pt_ages };
        settings.pt_br_rom[ORACLES_SETTINGS_SEASONS][0] = 0;
        oracles_home_own_language(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_PORTUGUESE_BR, 1, &o, note, sizeof note);
        CHECK(!o.eu_rom_path && !o.language && !strncmp(note, "No Brazilian Portuguese ROM of Oracle of Seasons: the game played in English.", 77));
        snprintf(settings.pt_br_rom[ORACLES_SETTINGS_SEASONS], sizeof settings.pt_br_rom[0], "%s", f.pt_ages);
        o = (OraclesSessionOptions){ 0 };
        oracles_home_own_language(&games, ORACLES_SETTINGS_SEASONS, ORACLES_SETTINGS_PORTUGUESE_BR, 1, &o, note, sizeof note);
        CHECK(!o.language && strstr(note, "is not the Brazilian Portuguese ROM of Oracle of Seasons nor its patch: the game played in English."));
        refresh();
        CHECK(seasons->editions[2].state == ORACLES_ROM_UNRECOGNISED && oracles_page_language(&nav, seasons) == 0
              && !oracles_page_language_available(seasons, ORACLES_PAGE_PORTUGUESE_BR));
        /* An IPS patch that is not Kl3b1nh0's 1.0 (another translation, a later version: here its own, a byte changed),
         * dropped on the home screen or an Oracle's page: refused naming the version the port reads, nothing kept. */
        char other_ips[1100];
        snprintf(other_ips, sizeof other_ips, "%s/other-translation.ips", argv[1]);
        size_t ips_size = 0;
        uint8_t *ips = oracles_rom_read_file(f.pt_seasons, &ips_size, message, sizeof message);
        FILE *out = ips ? fopen(other_ips, "wb") : NULL;
        if (ips) ips[ips_size / 2u] ^= 0x01u;
        CHECK(out && fwrite(ips, 1, ips_size, out) == ips_size);
        if (out) fclose(out);
        free(ips);
        message[0] = 0;
        CHECK(host.drop(host.opaque, other_ips, -1, message, sizeof message) == -1
              && !strcmp(message, "Refused: not Kl3b1nh0's patch 1.0 (E4T) nor Herrero and team's of Oracle of Ages or Oracle of Seasons."));
        message[0] = 0;
        CHECK(host.drop(host.opaque, other_ips, ORACLES_HOME_GAME_SEASONS, message, sizeof message) == -1
              && !strcmp(message, "Refused: not Kl3b1nh0's patch 1.0 (E4T) nor Herrero and team's of Oracle of Seasons."));
        CHECK(!strcmp(settings.pt_br_rom[ORACLES_SETTINGS_SEASONS], f.pt_ages) && !strcmp(settings.rom[ORACLES_SETTINGS_SEASONS], f.us_seasons));
        remove(other_ips);
        /* A BPS patch whose checksums hold but that makes none of the games nor a translation from the ROMs chosen (one
         * byte of a one-byte ROM), dropped on the home screen and on an Oracle's page: the toast says so, nothing kept. */
        char other_bps[1100];
        snprintf(other_bps, sizeof other_bps, "%s/other-game.bps", argv[1]);
        uint8_t bps[32] = { 'B', 'P', 'S', '1', 0x81, 0x81, 0x80, 0x81, 'x' };
        size_t bps_size = 9;
        const uint8_t one_source = 'a', one_target = 'x';
        const uint32_t sums[2] = { oracles_crc32(&one_source, 1), oracles_crc32(&one_target, 1) };
        for (int k = 0; k < 2; k++)
            for (int b = 0; b < 4; b++) bps[bps_size++] = (uint8_t)(sums[k] >> (8 * b));
        const uint32_t own = oracles_crc32(bps, bps_size);
        for (int b = 0; b < 4; b++) bps[bps_size++] = (uint8_t)(own >> (8 * b));
        out = fopen(other_bps, "wb");
        CHECK(out && fwrite(bps, 1, bps_size, out) == bps_size);
        if (out) fclose(out);
        char bps_error[160];
        CHECK(oracles_bps_check(bps, bps_size, bps_error, sizeof bps_error) == 0);
        static const char none[] = "This patch makes none of the supported games or translations from the ROMs chosen: drop a fan game's on its page";
        message[0] = 0;
        CHECK(host.drop(host.opaque, other_bps, -1, message, sizeof message) == ORACLES_HOME_FAN && !strcmp(message, none));
        message[0] = 0;
        CHECK(host.drop(host.opaque, other_bps, ORACLES_HOME_GAME_SEASONS, message, sizeof message) == -1 && !strcmp(message, none));
        for (unsigned p = 0; p < ORACLES_HOME_FAN_GAMES; p++) CHECK(strcmp(settings.patch[p], other_bps) != 0);
        CHECK(!strcmp(settings.rom[ORACLES_SETTINGS_SEASONS], f.us_seasons) && !strcmp(settings.pt_br_rom[ORACLES_SETTINGS_SEASONS], f.pt_ages));
        remove(other_bps);
        oracles_home_files_forget(&games.files);
        /* Ages' patch dropped on the home screen: Ages' source, the home screen then on Ages; to Choose ROM…, the same. */
        message[0] = 0;
        CHECK(host.drop(host.opaque, f.pt_ages, -1, message, sizeof message) == ORACLES_HOME_AGES);
        CHECK(!strcmp(settings.pt_br_rom[ORACLES_SETTINGS_AGES], f.pt_ages)
              && !strcmp(message, "Oracle of Ages Brazilian Portuguese ROM or patch set in Cartridge \xe2\x80\xba Editions"));
        settings.pt_br_rom[ORACLES_SETTINGS_AGES][0] = 0;
        host.file_chosen(host.opaque, ORACLES_HOME_GAME_AGES, ORACLES_DIALOG_ROM, ORACLES_DIALOG_CHOSEN, f.pt_ages, 0, message, sizeof message);
        CHECK(!strcmp(settings.rom[ORACLES_SETTINGS_AGES], f.us_ages) && !strcmp(settings.pt_br_rom[ORACLES_SETTINGS_AGES], f.pt_ages));
        /* Brazilian Portuguese chosen, then its source removed on Cartridge › Editions: the setting and the language go. */
        settings.language[ORACLES_SETTINGS_AGES] = ORACLES_SETTINGS_PORTUGUESE_BR;
        refresh();
        OraclesHomeGame *ages = &nav.games[ORACLES_HOME_GAME_AGES];
        CHECK(oracles_page_language(&nav, ages) == ORACLES_PAGE_PORTUGUESE_BR);
        nav.entry = ORACLES_HOME_AGES;
        nav.screen = ORACLES_SCREEN_GAME;
        nav.editions = 1;
        nav.row = ORACLES_ROW_PT_BR_ROM;
        nav.eu_action = 1;
        CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && ages->language == 0);
        host.store(host.opaque, &nav);
        CHECK(!settings.pt_br_rom[ORACLES_SETTINGS_AGES][0] && settings.language[ORACLES_SETTINGS_AGES] == 0);
        settings.rom[ORACLES_SETTINGS_AGES][0] = settings.rom[ORACLES_SETTINGS_SEASONS][0] = settings.pt_br_rom[ORACLES_SETTINGS_SEASONS][0] = 0;
        settings.language[ORACLES_SETTINGS_SEASONS] = 0;
        nav.editions = 0;
        nav.screen = ORACLES_SCREEN_HOME;
    } else printf("home-games: no US ROMs or Kl3b1nh0's patches in %s: the Brazilian Portuguese editions skipped\n", dir);
    oracles_home_files_forget(&games.files);
    if (!f.older[0]) printf("home-games: no patch of Oracles Combined 1.5 in %s: an older release's image not checked\n", dir);
    printf("home-games: Oracles Combined's base, its ROMs chosen and dropped, its patch and its image, and an Oracle's editions checked\n");
    if (failures) fprintf(stderr, "%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
