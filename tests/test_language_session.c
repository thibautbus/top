/* A session's language (language_session.c), on the user's ROMs found by their SHA-1 in $ORACLES_ROM_DIR (skipped, exit
 * 77, without them): English gives no session; a pack is extracted from the European ROM found in a directory, whatever
 * the case of its extension, and written; read back; a pack of another fingerprint or of another game is extracted again
 * when the European ROM is given and refused without it; without the European ROM or its pack, or on another ROM, the
 * language is refused, with the loader's reason for a European ROM it refuses (a zip of two ROMs, a zip cut short); a
 * pack that cannot be written serves all the same, and the session says so.  The compact text's layout: English (US)
 * composed laid out, a language's identity with the layout's, the European ROM refused.  Oracles Combined, without its
 * ROMs: a language refused, its own laid out.  Japanese from the Japanese ROM; Polish from Kaxus's patch of the
 * directory, applied to the US ROM, or the Polish ROM it makes, the same pack either way, every text in Polish; the
 * patch of the other game, or one cut short or damaged, refused with the reason.  Brazilian Portuguese the same from
 * Kl3b1nh0's IPS patch 1.0, found in a directory, given itself, in the zip E4T gives it in, or the ROM it makes.  Chinese
 * from the Chinese translation's patch beside the Japanese ROM, given itself, or the ROM it makes: the same pack; the patch
 * without the Japanese ROM, or the other variant's absence, said; laid out, refused at the composition.  Korean from
 * Herrero and team's IPS patch found in a directory, given itself, or the ROM it makes: the same pack, its glyphs in the
 * language's last three banks; the other game's patch, or one damaged, said; laid out, refused at the composition. */
#include "bps.h"
#include "ips.h"
#include "language_internal.h"
#include "language_session.h"
#include "sha1.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define make_dir(path) _mkdir(path)
#else
#define make_dir(path) mkdir(path, 0777)
#endif

static int failures;

/* What the composition of Ages in simplified Chinese serves (oracles_language_session_report). */
#define ZH_AGES_COMPOSED "2824 texts composed, 0 kept in English, 0 it lacks, 54 graphics composed"

#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

typedef struct rom_file { uint8_t *data; size_t size; } rom_file;

/* The ROM of `revision` in `dir`, or an empty one. */
static rom_file find(const char *dir, OraclesRomRevision revision)
{
    rom_file found = { NULL, 0 };
    DIR *listing = opendir(dir);
    struct dirent *entry;
    while (listing && !found.data && (entry = readdir(listing))) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || (strcmp(entry->d_name + n - 4, ".gbc") && strcmp(entry->d_name + n - 4, ".GBC"))) continue;
        char path[1024], error[128];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        size_t size = 0;
        uint8_t *data = oracles_rom_read_file(path, &size, error, sizeof error);
        OraclesRomInfo info;
        if (data && oracles_rom_identify(data, size, &info, error, sizeof error) == 0 && info.known && info.revision == revision) found = (rom_file){ data, size };
        else free(data);
    }
    if (listing) closedir(listing);
    return found;
}

static int write_file(const char *path, const uint8_t *data, size_t size)
{
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    const int written = fwrite(data, 1, size, f) == size;
    return (fclose(f) == 0) & written;
}

/* A zip of two stored ROMs of one byte, as the loader refuses it. */
static size_t two_rom_zip(uint8_t *out)
{
    static const char *const names[2] = { "a.gbc", "b.gbc" };
    size_t at = 0, local[2];
    const uint32_t crc = 0xe8b7be43u;   /* of "a" */
#define U16(v) do { out[at++] = (uint8_t)(v); out[at++] = (uint8_t)((v) >> 8); } while (0)
#define U32(v) do { U16((uint32_t)(v) & 0xffffu); U16((uint32_t)(v) >> 16); } while (0)
    for (int i = 0; i < 2; i++) {
        local[i] = at;
        U32(0x04034b50u); U16(20); U16(0); U16(0); U16(0); U16(0); U32(crc); U32(1); U32(1); U16(5); U16(0);
        memcpy(out + at, names[i], 5); at += 5;
        out[at++] = 'a';
    }
    const size_t directory = at;
    for (int i = 0; i < 2; i++) {
        U32(0x02014b50u); U16(20); U16(20); U16(0); U16(0); U16(0); U16(0); U32(crc); U32(1); U32(1); U16(5); U16(0); U16(0); U16(0); U16(0);
        U32(0); U32(local[i]);
        memcpy(out + at, names[i], 5); at += 5;
    }
    const size_t directory_size = at - directory;
    U32(0x06054b50u); U16(0); U16(0); U16(2); U16(2); U32(directory_size); U32(directory); U16(0);
#undef U16
#undef U32
    return at;
}

/* A zip of `count` stored files, `names[i]` holding data[i]; its size, 0 past `capacity`. */
static size_t stored_zip(uint8_t *out, size_t capacity, const char *const *names, const uint8_t *const *data, const size_t *sizes, unsigned count)
{
    size_t at = 0, local[4], need = 22;
    for (unsigned i = 0; i < count; i++) need += 30u + 46u + 2u * strlen(names[i]) + sizes[i];
    if (count > 4u || need > capacity) return 0;
#define U16(v) do { out[at++] = (uint8_t)(v); out[at++] = (uint8_t)((v) >> 8); } while (0)
#define U32(v) do { U16((uint32_t)(v) & 0xffffu); U16((uint32_t)(v) >> 16); } while (0)
    for (unsigned i = 0; i < count; i++) {
        const size_t n = strlen(names[i]);
        local[i] = at;
        U32(0x04034b50u); U16(20); U16(0); U16(0); U16(0); U16(0); U32(oracles_crc32(data[i], sizes[i])); U32(sizes[i]); U32(sizes[i]); U16(n); U16(0);
        memcpy(out + at, names[i], n); at += n;
        memcpy(out + at, data[i], sizes[i]); at += sizes[i];
    }
    const size_t directory = at;
    for (unsigned i = 0; i < count; i++) {
        const size_t n = strlen(names[i]);
        U32(0x02014b50u); U16(20); U16(20); U16(0); U16(0); U16(0); U16(0); U32(oracles_crc32(data[i], sizes[i])); U32(sizes[i]); U32(sizes[i]);
        U16(n); U16(0); U16(0); U16(0); U16(0); U32(0); U32(local[i]);
        memcpy(out + at, names[i], n); at += n;
    }
    const size_t directory_size = at - directory;
    U32(0x06054b50u); U16(0); U16(0); U16(count); U16(count); U32(directory_size); U32(directory); U16(0);
#undef U16
#undef U32
    return at;
}

/* The session's report, where it says where its pack came from. */
static const char *report(const OraclesLanguageSession *session)
{
    static char text[4096];
    text[0] = 0;
    FILE *f = session ? tmpfile() : NULL;
    if (!f) return text;
    oracles_language_session_report(session, NULL, "", f);
    rewind(f);
    const size_t n = fread(text, 1, sizeof text - 1u, f);
    text[n] = 0;
    fclose(f);
    return text;
}

/* Starts Ages in French: the European ROM `european`, the pack `pack`; 0 or -1, the session in *session. */
static int start(OraclesLanguageSession **session, const char *european, const char *pack, const OraclesRomInfo *info, const rom_file *us,
                 char *error, size_t capacity)
{
    error[0] = 0;
    return oracles_language_session_start(session, "fr", european, pack, NULL, info, us->data, us->size, error, capacity);
}

int main(int argc, char **argv)
{
    const char *work = argc > 1 ? argv[1] : ".";
    char error[1024];
    OraclesLanguageSession *session = (OraclesLanguageSession *)&failures;
    OraclesRomInfo none = { 0 };
    /* English (US) is the cartridge's own: no session, whatever is given. */
    CHECK(oracles_language_session_start(&session, "en", NULL, NULL, NULL, &none, NULL, 0, error, sizeof error) == 0 && session == NULL);
    CHECK(oracles_language_session_start(&session, "klingon", NULL, NULL, NULL, &none, NULL, 0, error, sizeof error) == -1 && session == NULL);
    /* Oracles Combined holds its own language: no pack's is composed into it; its own texts are laid out, in it. */
    {
        OraclesRomInfo combined;
        CHECK(oracles_rom_known("5fde9b85387f2f349fc50955de71d42daed30a6e", &combined) == 0);
        OraclesLanguage own = ORACLES_LANGUAGE_COUNT;
        CHECK(oracles_language_image_own(&combined, &own) == 1 && own == ORACLES_LANGUAGE_FRENCH && oracles_language_image_own(&none, &own) == 0);
        session = (OraclesLanguageSession *)&failures;
        CHECK(oracles_language_session_start(&session, "de", "/nowhere", NULL, NULL, &combined, NULL, 0, error, sizeof error) == -1 && session == NULL);
        CHECK(strstr(error, "Oracles Combined") && strstr(error, " fr,"));
        const OraclesLanguageLayout layout = { 128u, 0, 0u, NULL };
        CHECK(oracles_language_session_lay_out(&session, &combined, &layout, error, sizeof error) == 0 && session);
        CHECK(!oracles_language_session_translated(session) && !strncmp(oracles_language_session_identity(session), "text-compact@", 13));
        oracles_language_session_stop(session);
        session = NULL;
    }

    const char *dir = getenv("ORACLES_ROM_DIR");
    rom_file ages = { NULL, 0 }, ages_eu = { NULL, 0 }, seasons = { NULL, 0 }, seasons_eu = { NULL, 0 };
    if (dir && *dir) {
        ages = find(dir, ORACLES_ROM_REVISION_AGES_US);
        ages_eu = find(dir, ORACLES_ROM_REVISION_AGES_EU);
        seasons = find(dir, ORACLES_ROM_REVISION_SEASONS_US);
        seasons_eu = find(dir, ORACLES_ROM_REVISION_SEASONS_EU);
    }
    if (!ages.data || !ages_eu.data || !seasons.data || !seasons_eu.data) {
        printf("language-session: no US and European ROMs of both games in ORACLES_ROM_DIR: the ROMs' part skipped\n");
        free(ages.data); free(ages_eu.data); free(seasons.data); free(seasons_eu.data);
        if (failures) fprintf(stderr, "%d failure(s)\n", failures);
        return failures ? 1 : 77;
    }
    OraclesRomInfo info, eu_info;
    CHECK(oracles_rom_identify(ages.data, ages.size, &info, error, sizeof error) == 0);
    CHECK(oracles_rom_identify(ages_eu.data, ages_eu.size, &eu_info, error, sizeof error) == 0);
    char eu_dir[1024], empty[1024], pack[1100], eu_path[1100], unwritable[1100];
    snprintf(eu_dir, sizeof eu_dir, "%s/language-session-eu", work);
    snprintf(empty, sizeof empty, "%s/language-session-empty", work);
    snprintf(pack, sizeof pack, "%s/language-session-ages.pack", work);
    snprintf(eu_path, sizeof eu_path, "%s/AGES EU.GBC", eu_dir);
    snprintf(unwritable, sizeof unwritable, "%s/language-session-none/ages.pack", work);
    make_dir(eu_dir);
    make_dir(empty);
    CHECK(write_file(eu_path, ages_eu.data, ages_eu.size));
    remove(pack);
    /* English (US) on the US ROM, with all a language needs: no session, the image stays the ROM. */
    CHECK(oracles_language_session_start(&session, "en", eu_dir, pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session == NULL);

    /* Neither the European ROM nor a pack; a directory without the European ROM; another ROM than the US one. */
    CHECK(start(&session, NULL, pack, &info, &ages, error, sizeof error) == -1 && session == NULL && strstr(error, "needs the European ROM"));
    CHECK(start(&session, empty, pack, &info, &ages, error, sizeof error) == -1 && strstr(error, "no European ROM"));
    /* A European ROM the loader refuses, given or in the directory given: its reason, the file named in a directory. */
    char refused_dir[1024], two_path[1100], cut_path[1100];
    snprintf(refused_dir, sizeof refused_dir, "%s/language-session-refused", work);
    snprintf(two_path, sizeof two_path, "%s/two.zip", refused_dir);
    snprintf(cut_path, sizeof cut_path, "%s/cut.ZIP", refused_dir);
    make_dir(refused_dir);
    uint8_t two[256];
    static const uint8_t cut[8] = { 'P', 'K', 3, 4 };
    CHECK(write_file(two_path, two, two_rom_zip(two)) && write_file(cut_path, cut, sizeof cut));
    CHECK(start(&session, two_path, pack, &info, &ages, error, sizeof error) == -1 && strstr(error, "no European ROM")
          && strstr(error, "the zip file holds several ROMs"));
    CHECK(start(&session, refused_dir, pack, &info, &ages, error, sizeof error) == -1
          && strstr(error, "two.zip: the zip file holds several ROMs") && strstr(error, "cut.ZIP: the zip file is damaged (no directory)"));
    remove(two_path);
    remove(cut_path);
    remove(refused_dir);
    CHECK(start(&session, eu_dir, pack, &eu_info, &ages_eu, error, sizeof error) == -1 && strstr(error, "US ROM of Ages or Seasons"));

    /* Extracted from the European ROM found in the directory (GBC in capitals), written; then read back. */
    CHECK(start(&session, eu_dir, pack, &info, &ages, error, sizeof error) == 0 && session != NULL);
    CHECK(strstr(report(session), "extracted from") && strstr(report(session), "written to") && !oracles_language_session_note(session)[0]);
    char identity[128];
    snprintf(identity, sizeof identity, "%s", oracles_language_session_identity(session));
    CHECK(!strncmp(identity, "language-fr@", 12) && strlen(identity) == 52u);
    oracles_language_session_stop(session);
    CHECK(start(&session, NULL, pack, &info, &ages, error, sizeof error) == 0 && session != NULL && strstr(report(session), "read from"));
    CHECK(!strcmp(oracles_language_session_identity(session), identity));   /* the same pack: a state taken with one loads with the other */
    oracles_language_session_stop(session);

    /* Another pack (a text changed, its fingerprint the same): another savestate identity. */
    OraclesLanguagePack *changed = oracles_language_pack_read(pack, error, sizeof error);
    CHECK(changed != NULL);
    if (changed) {
        changed->bytes[changed->texts[ORACLES_LANGUAGE_FRENCH][0].at] ^= 0x01u;
        CHECK(oracles_language_pack_write(changed, pack, error, sizeof error) == 0);
        oracles_language_pack_free(changed);
    }
    CHECK(start(&session, NULL, pack, &info, &ages, error, sizeof error) == 0 && session != NULL);
    CHECK(strcmp(oracles_language_session_identity(session), identity) != 0 && !strncmp(oracles_language_session_identity(session), "language-fr@", 12));
    oracles_language_session_stop(session);

    /* A pack of another fingerprint: refused without the European ROM, extracted again with it, and rewritten. */
    OraclesLanguagePack *stale = oracles_language_pack_read(pack, error, sizeof error);
    CHECK(stale != NULL);
    if (stale) {
        stale->fingerprint[0] = stale->fingerprint[0] == '0' ? '1' : '0';
        CHECK(oracles_language_pack_write(stale, pack, error, sizeof error) == 0);
        oracles_language_pack_free(stale);
    }
    CHECK(start(&session, NULL, pack, &info, &ages, error, sizeof error) == -1 && strstr(error, "another version"));
    CHECK(start(&session, eu_dir, pack, &info, &ages, error, sizeof error) == 0 && session != NULL);
    CHECK(strstr(report(session), "extracted from") && strstr(report(session), "another version"));
    oracles_language_session_stop(session);
    OraclesLanguagePack *again = oracles_language_pack_read(pack, error, sizeof error);
    CHECK(again != NULL);
    oracles_language_pack_free(again);

    /* The pack of another game: refused without the European ROM, extracted again with it. */
    OraclesLanguagePack *other = oracles_language_pack_extract(seasons_eu.data, seasons_eu.size, seasons.data, seasons.size, error, sizeof error);
    CHECK(other != NULL && oracles_language_pack_write(other, pack, error, sizeof error) == 0);
    oracles_language_pack_free(other);
    CHECK(start(&session, NULL, pack, &info, &ages, error, sizeof error) == -1 && strstr(error, "another game"));
    CHECK(start(&session, eu_dir, pack, &info, &ages, error, sizeof error) == 0 && session != NULL && strstr(report(session), "extracted from"));
    oracles_language_session_stop(session);

    /* A pack that cannot be written: the session plays with the pack in memory, and says so. */
    CHECK(start(&session, eu_path, unwritable, &info, &ages, error, sizeof error) == 0 && session != NULL);
    CHECK(strstr(oracles_language_session_note(session), "could not be written") && strstr(report(session), "not written to"));
    oracles_language_session_stop(session);

    /* The compact text's layout: English (US) gets a session of its own, its index served in "en"; a language keeps
     * its pack's identity and adds the layout's; the European ROM, which no layout plays on, is refused. */
    session = NULL;
    const OraclesLanguageLayout compact = { 128, 0, 0, NULL }, classic_wide = { 192, 1, 0, NULL }, compact_wide = { 192, 0, 0, NULL }, three = { 192, 0, 3, NULL };
    CHECK(oracles_language_session_lay_out(&session, &info, &compact, error, sizeof error) == 0 && session != NULL);
    CHECK(!strncmp(oracles_language_session_identity(session), "text-compact@", 13) && strlen(oracles_language_session_identity(session)) == 53u);
    uint8_t *image = malloc(ages.size);
    size_t size = ages.size;
    if (image) memcpy(image, ages.data, ages.size);
    CHECK(image && oracles_language_session_compose(session, &image, &size, error, sizeof error) == 0 && size == 2u * ages.size);
    CHECK(image && !memcmp(image + (size_t)ORACLES_IMAGE_LANGUAGE_BANK * 0x4000u + ORACLES_LANGUAGE_INDEX_CODE, "en\0", 3));
    CHECK(oracles_language_session_composed(session)->laid_out > 1000u && strstr(report(session), "compact text: the en texts laid out again"));
    free(image);
    oracles_language_session_stop(session);
    CHECK(start(&session, NULL, pack, &info, &ages, error, sizeof error) == 0 && session != NULL);
    snprintf(identity, sizeof identity, "%s", oracles_language_session_identity(session));
    CHECK(oracles_language_session_lay_out(&session, &info, &compact, error, sizeof error) == 0);
    CHECK(!strncmp(oracles_language_session_identity(session), identity, strlen(identity)) && strstr(oracles_language_session_identity(session), ",text-compact@"));
    /* The wide box's layouts: the mode, the width and the lines in the layout's name, each apart from the language's. */
    CHECK(oracles_language_session_lay_out(&session, &info, &classic_wide, error, sizeof error) == 0);
    CHECK(!strcmp(oracles_language_session_language_identity(session), identity) && !strncmp(oracles_language_session_layout_identity(session), "text-classic-192x2@", 19));
    char classic_name[96];
    snprintf(classic_name, sizeof classic_name, "%s", oracles_language_session_layout_identity(session));
    CHECK(oracles_language_session_lay_out(&session, &info, &compact_wide, error, sizeof error) == 0);
    CHECK(!strncmp(oracles_language_session_layout_identity(session), "text-compact-192x2@", 19) && strcmp(classic_name + 19, oracles_language_session_layout_identity(session) + 19) != 0);
    CHECK(strstr(oracles_language_session_identity(session), ",text-compact-192x2@") && !strncmp(oracles_language_session_identity(session), identity, strlen(identity)));
    CHECK(oracles_language_session_lay_out(&session, &info, &three, error, sizeof error) == -1);   /* three lines: not laid out yet */
    oracles_language_session_stop(session);
    /* Classic in the wide box, English (US): the US texts laid out at the fixed advance. */
    session = NULL;
    CHECK(oracles_language_session_lay_out(&session, &info, &classic_wide, error, sizeof error) == 0 && session != NULL);
    image = malloc(ages.size);
    size = ages.size;
    if (image) memcpy(image, ages.data, ages.size);
    CHECK(image && oracles_language_session_compose(session, &image, &size, error, sizeof error) == 0);
    CHECK(oracles_language_session_composed(session)->laid_out > 1000u && strstr(report(session), "classic text: the en texts laid out again on 192 pixels"));
    CHECK(oracles_language_session_composed(session)->boxes_laid_out < oracles_language_session_composed(session)->boxes);
    free(image);
    oracles_language_session_stop(session);
    session = NULL;
    CHECK(oracles_language_session_lay_out(&session, &eu_info, &compact, error, sizeof error) == -1 && session == NULL);
    /* A fan game made on Ages is laid out in its English alone, its kept texts its own. */
    OraclesRomInfo fan_info = info;
    fan_info.revision = ORACLES_ROM_REVISION_MOONRISE_1_0_6;
    CHECK(!oracles_rom_is_original(&fan_info) && oracles_language_session_lay_out(&session, &fan_info, &compact, error, sizeof error) == 0 && session != NULL);
    snprintf(identity, sizeof identity, "%s", oracles_language_session_identity(session));
    oracles_language_session_stop(session);
    session = NULL;
    /* And for the wide box, classic and compact, each layout its own identity. */
    CHECK(oracles_language_session_lay_out(&session, &fan_info, &classic_wide, error, sizeof error) == 0 && session != NULL
          && strstr(oracles_language_session_identity(session), "text-classic-192x2@") && strcmp(identity, oracles_language_session_identity(session)) != 0);
    oracles_language_session_stop(session);
    session = NULL;
    CHECK(oracles_language_session_lay_out(&session, &fan_info, &compact_wide, error, sizeof error) == 0 && session != NULL
          && strstr(oracles_language_session_identity(session), "text-compact-192x2@"));
    oracles_language_session_stop(session);
    session = NULL;
    CHECK(oracles_language_session_lay_out(&session, &info, &compact, error, sizeof error) == 0 && strcmp(identity, oracles_language_session_identity(session)) != 0);
    oracles_language_session_stop(session);
    CHECK(start(&session, NULL, pack, &info, &ages, error, sizeof error) == 0 && session != NULL);
    CHECK(oracles_language_session_lay_out(&session, &fan_info, &compact, error, sizeof error) == -1 && strstr(error, "English alone"));
    oracles_language_session_stop(session);

    /* Japanese, from the Japanese ROM found in the directory given beside the European one: a pack of its own; without
     * the Japanese ROM, said; a pack of the European ROM's languages given, extracted again; a fan game, refused. */
    rom_file ages_jp = find(dir, ORACLES_ROM_REVISION_AGES_JP);
    if (ages_jp.data) {
        char jp_path[1100], jp_pack[1100];
        snprintf(jp_path, sizeof jp_path, "%s/ages-jp.gbc", eu_dir);
        snprintf(jp_pack, sizeof jp_pack, "%s/language-session-ages-ja.pack", work);
        remove(jp_pack);
        CHECK(write_file(jp_path, ages_jp.data, ages_jp.size));
        session = NULL;
        CHECK(oracles_language_session_start(&session, "ja", empty, jp_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "no Japanese ROM of Oracle of Ages"));
        CHECK(oracles_language_session_start(&session, "ja", NULL, jp_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "needs the Japanese ROM"));
        CHECK(oracles_language_session_start(&session, "ja", eu_dir, jp_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session);
        CHECK(strstr(report(session), "pack of the Japanese ROM") && strstr(report(session), "extracted from") && strstr(report(session), "ages-jp.gbc"));
        CHECK(!strncmp(oracles_language_session_identity(session), "language-ja@", 12));
        image = malloc(ages.size);
        size = ages.size;
        if (image) memcpy(image, ages.data, ages.size);
        CHECK(image && oracles_language_session_compose(session, &image, &size, error, sizeof error) == 0);
        CHECK(image && !memcmp(image + (size_t)ORACLES_IMAGE_LANGUAGE_BANK * 0x4000u + ORACLES_LANGUAGE_INDEX_CODE, "ja\0", 3));
        free(image);
        oracles_language_session_stop(session);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "ja", NULL, jp_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session
              && strstr(report(session), "read from"));
        oracles_language_session_stop(session);
        session = NULL;
        CHECK(start(&session, NULL, jp_pack, &info, &ages, error, sizeof error) == -1 && strstr(error, "holds other languages than fr"));
        CHECK(oracles_language_session_start(&session, "ja", eu_dir, pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session
              && strstr(report(session), "holds other languages than ja"));
        oracles_language_session_stop(session);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "ja", eu_dir, NULL, NULL, &fan_info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "not on a fan game"));
        remove(jp_path);
        remove(jp_pack);
        free(ages_jp.data);
    } else printf("language-session: no Japanese ROM of Ages in ORACLES_ROM_DIR: the Japanese part skipped\n");

    /* Polish, from Kaxus's patch found in a directory, given itself, or the Polish ROM it makes: the same pack; the
     * patch of the other game, one cut short or damaged, or no patch, said; a fan game, refused. */
    rom_file patch = { NULL, 0 }, seasons_patch = { NULL, 0 };
    DIR *listing = opendir(dir);
    for (struct dirent *entry; listing && (entry = readdir(listing));) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || strcmp(entry->d_name + n - 4, ".bps")) continue;
        char path[1100], sha1[41];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        size_t patch_size = 0;
        uint8_t *data = oracles_bps_read_file(path, &patch_size, error, sizeof error);
        if (data) oracles_sha1_hex(data, patch_size, sha1);
        const OraclesGame game = data ? oracles_language_patch_game(sha1, ORACLES_LANGUAGE_POLISH) : ORACLES_GAME_UNKNOWN;
        if (game == ORACLES_GAME_AGES && !patch.data) patch = (rom_file){ data, patch_size };
        else if (game == ORACLES_GAME_SEASONS && !seasons_patch.data) seasons_patch = (rom_file){ data, patch_size };
        else free(data);
    }
    if (listing) closedir(listing);
    if (patch.data && seasons_patch.data) {
        char pl_dir[1100], pl_path[1200], pl_rom[1200], other_dir[1100], other_path[1200], kaxus_path[1200], pl_pack[1100], digest[64];
        snprintf(pl_dir, sizeof pl_dir, "%s/language-session-pl", work);
        snprintf(pl_path, sizeof pl_path, "%s/Oracle of Ages - Patch PL.BPS", pl_dir);
        snprintf(pl_rom, sizeof pl_rom, "%s/ages-pl.gbc", work);
        snprintf(other_dir, sizeof other_dir, "%s/language-session-pl-other", work);
        snprintf(other_path, sizeof other_path, "%s/seasons.bps", other_dir);
        snprintf(kaxus_path, sizeof kaxus_path, "%s/kaxus-seasons.bps", other_dir);
        snprintf(pl_pack, sizeof pl_pack, "%s/language-session-ages-pl.pack", work);
        make_dir(pl_dir);
        make_dir(other_dir);
        remove(pl_pack);
        CHECK(write_file(pl_path, patch.data, patch.size) && write_file(other_path, seasons_patch.data, seasons_patch.size));
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pl", NULL, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "needs the Polish ROM of Oracle of Ages or its patch"));
        CHECK(oracles_language_session_start(&session, "pl", empty, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "no Polish ROM of Oracle of Ages nor its patch"));
        CHECK(oracles_language_session_start(&session, "pl", other_dir, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "no Polish ROM of Oracle of Ages nor its patch")
              && strstr(error, "seasons.bps: this is Kaxus's patch of Oracle of Seasons, not of Oracle of Ages"));
        CHECK(oracles_language_session_start(&session, "pl", other_path, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "this is Kaxus's patch of Oracle of Seasons, not of Oracle of Ages"));
        /* The patch cut short, or a byte of it changed: not Kaxus's, said with its SHA-1 given itself; in a directory, among
         * other games' patches, not named, Kaxus's patch of the other game alone. */
        CHECK(write_file(other_path, patch.data, patch.size / 2u));
        CHECK(oracles_language_session_start(&session, "pl", other_path, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "not Kaxus's patch of Oracle of Ages: damaged, cut short or another patch (SHA-1 "));
        patch.data[patch.size / 2u] ^= 0x01u;
        CHECK(write_file(other_path, patch.data, patch.size));
        patch.data[patch.size / 2u] ^= 0x01u;
        CHECK(oracles_language_session_start(&session, "pl", other_dir, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "no Polish ROM of Oracle of Ages nor its patch there") && !strstr(error, "seasons.bps"));
        CHECK(write_file(kaxus_path, seasons_patch.data, seasons_patch.size));
        CHECK(oracles_language_session_start(&session, "pl", other_dir, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "nor its patch there: kaxus-seasons.bps: this is Kaxus's patch of Oracle of Seasons, not of Oracle of Ages")
              && !strstr(error, "not Kaxus's"));
        remove(kaxus_path);
        CHECK(oracles_language_session_start(&session, "pl", pl_dir, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session);
        CHECK(strstr(report(session), "pack of the Polish ROM 58da91d033bec3a11670dcfb07ac2d7c1b357aa6") && strstr(report(session), "Patch PL.BPS"));
        snprintf(digest, sizeof digest, "%s", session ? oracles_language_session_identity(session) : "");
        CHECK(!strncmp(digest, "language-pl@", 12));
        image = malloc(ages.size);
        size = ages.size;
        if (image) memcpy(image, ages.data, ages.size);
        CHECK(image && session && oracles_language_session_compose(session, &image, &size, error, sizeof error) == 0);
        CHECK(image && !memcmp(image + (size_t)ORACLES_IMAGE_LANGUAGE_BANK * 0x4000u + ORACLES_LANGUAGE_INDEX_CODE, "pl\0", 3));
        /* Every text in Polish, the lines its corrections mend among them: none kept in English, none missing. */
        CHECK(strstr(report(session), " texts composed, 0 kept in English, 0 it lacks,"));
        free(image);
        oracles_language_session_stop(session);
        /* The patch itself, then the Polish ROM it makes: the same pack, extracted again each time. */
        remove(pl_pack);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pl", pl_path, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session
              && !strcmp(oracles_language_session_identity(session), digest));
        oracles_language_session_stop(session);
        size_t made_size = 0;
        uint8_t *made = oracles_bps_apply(ages.data, ages.size, patch.data, patch.size, &made_size, error, sizeof error);
        CHECK(made && write_file(pl_rom, made, made_size));
        free(made);
        remove(pl_pack);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pl", pl_rom, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session
              && !strcmp(oracles_language_session_identity(session), digest) && strstr(report(session), "ages-pl.gbc"));
        oracles_language_session_stop(session);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pl", NULL, pl_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session
              && strstr(report(session), "read from") && !strcmp(oracles_language_session_identity(session), digest));
        oracles_language_session_stop(session);
        /* The European pack holds other languages: Polish extracted again over it. */
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pl", pl_dir, pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session
              && strstr(report(session), "holds other languages than pl"));
        oracles_language_session_stop(session);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pl", pl_dir, NULL, NULL, &fan_info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "--language pl plays on the US ROM of Ages or Seasons, not on a fan game"));
        remove(pl_path);
        remove(pl_rom);
        remove(pl_pack);
        remove(other_path);
        remove(pl_dir);
        remove(other_dir);
    } else printf("language-session: no Polish patches of Kaxus in ORACLES_ROM_DIR: the Polish part skipped\n");

    /* Brazilian Portuguese, from Kl3b1nh0's IPS patch found in a directory, given itself, in E4T's zip with its readme,
     * or the ROM it makes: the same pack; the other game's patch, one cut short or damaged, or Kaxus's, said; Ages with
     * every text too; a fan game, refused. */
    rom_file ips = { NULL, 0 }, ages_ips = { NULL, 0 };
    listing = opendir(dir);
    for (struct dirent *entry; listing && (entry = readdir(listing));) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || strcmp(entry->d_name + n - 4, ".ips")) continue;
        char path[1100], sha1[41];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        size_t patch_size = 0;
        uint8_t *data = oracles_bps_read_file(path, &patch_size, error, sizeof error);
        if (data) oracles_sha1_hex(data, patch_size, sha1);
        const OraclesGame game = data ? oracles_language_patch_game(sha1, ORACLES_LANGUAGE_PORTUGUESE_BR) : ORACLES_GAME_UNKNOWN;
        if (game == ORACLES_GAME_SEASONS && !ips.data) ips = (rom_file){ data, patch_size };
        else if (game == ORACLES_GAME_AGES && !ages_ips.data) ages_ips = (rom_file){ data, patch_size };
        else free(data);
    }
    if (listing) closedir(listing);
    if (ips.data && ages_ips.data && patch.data) {
        OraclesRomInfo seasons_info;
        CHECK(oracles_rom_identify(seasons.data, seasons.size, &seasons_info, error, sizeof error) == 0);
        char pt_dir[1100], pt_path[1200], pt_zip[1200], pt_rom[1200], other_dir[1100], other_path[1200], pt_pack[1100], digest[64];
        snprintf(pt_dir, sizeof pt_dir, "%s/language-session-pt-br", work);
        snprintf(pt_path, sizeof pt_path, "%s/Oracle of Seasons PT-BR v1.0.IPS", pt_dir);
        snprintf(pt_zip, sizeof pt_zip, "%s/Oracle_of_Seasons_PT-BR_v1.0.zip", work);
        snprintf(pt_rom, sizeof pt_rom, "%s/seasons-pt-br.gbc", work);
        snprintf(other_dir, sizeof other_dir, "%s/language-session-pt-br-other", work);
        snprintf(other_path, sizeof other_path, "%s/other.ips", other_dir);
        snprintf(pt_pack, sizeof pt_pack, "%s/language-session-seasons-pt-br.pack", work);
        make_dir(pt_dir);
        make_dir(other_dir);
        remove(pt_pack);
        CHECK(write_file(pt_path, ips.data, ips.size) && write_file(other_path, ages_ips.data, ages_ips.size));
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pt-br", NULL, pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == -1
              && strstr(error, "needs the Brazilian Portuguese ROM of Oracle of Seasons or its patch"));
        CHECK(oracles_language_session_start(&session, "pt-br", empty, pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == -1
              && strstr(error, "no Brazilian Portuguese ROM of Oracle of Seasons nor its patch"));
        CHECK(oracles_language_session_start(&session, "pt-br", other_dir, pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == -1
              && strstr(error, "other.ips: this is Kl3b1nh0's patch 1.0 (E4T) of Oracle of Ages, not of Oracle of Seasons"));
        /* Cut short, a byte changed, or Kaxus's patch: not Kl3b1nh0's patch 1.0, said with its SHA-1 given itself. */
        CHECK(write_file(other_path, ips.data, ips.size / 2u));
        CHECK(oracles_language_session_start(&session, "pt-br", other_path, pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == -1
              && strstr(error, "not Kl3b1nh0's patch 1.0 (E4T) of Oracle of Seasons: damaged, cut short or another patch (SHA-1 "));
        ips.data[ips.size / 2u] ^= 0x01u;
        CHECK(write_file(other_path, ips.data, ips.size));
        ips.data[ips.size / 2u] ^= 0x01u;
        CHECK(oracles_language_session_start(&session, "pt-br", other_path, pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == -1
              && strstr(error, "not Kl3b1nh0's patch 1.0 (E4T) of Oracle of Seasons"));
        CHECK(oracles_language_session_start(&session, "pt-br", other_dir, pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == -1
              && strstr(error, "no Brazilian Portuguese ROM of Oracle of Seasons nor its patch there") && !strstr(error, "other.ips"));
        CHECK(write_file(other_path, patch.data, patch.size));
        CHECK(oracles_language_session_start(&session, "pt-br", other_path, pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == -1
              && strstr(error, "not Kl3b1nh0's patch 1.0 (E4T) of Oracle of Seasons"));
        /* Found in a directory, whatever the case of its extension. */
        CHECK(oracles_language_session_start(&session, "pt-br", pt_dir, pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == 0 && session);
        CHECK(strstr(report(session), "pack of the Brazilian Portuguese ROM bac4adff8dd769ba734b22d3584a15cbe7969686") && strstr(report(session), "PT-BR v1.0.IPS"));
        snprintf(digest, sizeof digest, "%s", session ? oracles_language_session_identity(session) : "");
        CHECK(!strncmp(digest, "language-pt-br@", 15));
        image = malloc(seasons.size);
        size = seasons.size;
        if (image) memcpy(image, seasons.data, seasons.size);
        CHECK(image && session && oracles_language_session_compose(session, &image, &size, error, sizeof error) == 0);
        CHECK(image && !memcmp(image + (size_t)ORACLES_IMAGE_LANGUAGE_BANK * 0x4000u + ORACLES_LANGUAGE_INDEX_CODE, "pt-br\0", 6));
        CHECK(strstr(report(session), "language pt-br, from the pack of the Brazilian Portuguese ROM")
              && strstr(report(session), "1885 texts composed, 0 kept in English, 0 it lacks, 37 graphics composed"));
        free(image);
        oracles_language_session_stop(session);
        /* The patch itself, E4T's zip, then the ROM it makes: the same pack, extracted again each time. */
        const char *const names[2] = { "Oracle of Seasons PT-BR v1.0.ips", "LEIA-ME.txt" };
        const uint8_t *const files[2] = { ips.data, (const uint8_t *)"Leia-me" };
        const size_t sizes[2] = { ips.size, 7 };
        const size_t zip_capacity = ips.size + 1024u;
        uint8_t *zip = malloc(zip_capacity);
        const size_t zip_size = zip ? stored_zip(zip, zip_capacity, names, files, sizes, 2) : 0;
        CHECK(zip_size && write_file(pt_zip, zip, zip_size));
        free(zip);
        const char *const sources[2] = { pt_path, pt_zip };
        for (int k = 0; k < 2; k++) {
            remove(pt_pack);
            session = NULL;
            CHECK(oracles_language_session_start(&session, "pt-br", sources[k], pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == 0
                  && session && !strcmp(oracles_language_session_identity(session), digest));
            oracles_language_session_stop(session);
        }
        size_t made_size = 0;
        uint8_t *made = oracles_ips_apply(seasons.data, seasons.size, ips.data, ips.size, &made_size, error, sizeof error);
        CHECK(made && write_file(pt_rom, made, made_size));
        free(made);
        remove(pt_pack);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pt-br", pt_rom, pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == 0 && session
              && !strcmp(oracles_language_session_identity(session), digest) && strstr(report(session), "seasons-pt-br.gbc"));
        oracles_language_session_stop(session);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pt-br", NULL, pt_pack, NULL, &seasons_info, seasons.data, seasons.size, error, sizeof error) == 0 && session
              && strstr(report(session), "read from") && !strcmp(oracles_language_session_identity(session), digest));
        oracles_language_session_stop(session);
        /* Ages, from its patch in the other directory: every text, none in English. */
        CHECK(write_file(other_path, ages_ips.data, ages_ips.size));
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pt-br", other_dir, NULL, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session);
        image = malloc(ages.size);
        size = ages.size;
        if (image) memcpy(image, ages.data, ages.size);
        CHECK(image && session && oracles_language_session_compose(session, &image, &size, error, sizeof error) == 0);
        CHECK(strstr(report(session), "2824 texts composed, 0 kept in English, 0 it lacks"));
        free(image);
        oracles_language_session_stop(session);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "pt-br", pt_dir, NULL, NULL, &fan_info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "--language pt-br plays on the US ROM of Ages or Seasons, not on a fan game"));
        remove(pt_path);
        remove(pt_zip);
        remove(pt_rom);
        remove(pt_pack);
        remove(other_path);
        remove(pt_dir);
        remove(other_dir);
    } else printf("language-session: no Brazilian Portuguese patches of Kl3b1nh0 or Polish patch in ORACLES_ROM_DIR: the Brazilian Portuguese part skipped\n");
    free(ips.data);
    free(ages_ips.data);
    free(patch.data);
    free(seasons_patch.data);

    /* Chinese, the Chinese fan translation: from its simplified patch found beside the Japanese ROM, the patch given itself,
     * the patch alone on the Japanese ROM named elsewhere, or the ROM it makes: the same pack, its glyphs of two bytes in the language's last two banks, which the index names;
     * the patch without the Japanese ROM beside it, or a directory without the traditional patch, said; the compact text
     * and the wide box refused at the composition; a fan game, refused. */
    rom_file zh_patch = { NULL, 0 };
    rom_file ages_jp2 = find(dir, ORACLES_ROM_REVISION_AGES_JP);
    listing = opendir(dir);
    for (struct dirent *entry; listing && (entry = readdir(listing));) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || strcmp(entry->d_name + n - 4, ".bps")) continue;
        char path[1100], sha1[41];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        size_t patch_size = 0;
        uint8_t *data = oracles_bps_read_file(path, &patch_size, error, sizeof error);
        if (data) oracles_sha1_hex(data, patch_size, sha1);
        if (data && !zh_patch.data && oracles_language_patch_game(sha1, ORACLES_LANGUAGE_CHINESE_SIMPLIFIED) == ORACLES_GAME_AGES) zh_patch = (rom_file){ data, patch_size };
        else free(data);
    }
    if (listing) closedir(listing);
    if (zh_patch.data && ages_jp2.data) {
        char zh_dir[1100], zh_bps[1200], zh_jp[1200], alone_dir[1100], alone_bps[1200], zh_rom[1200], zh_pack[1100], digest[64];
        snprintf(zh_dir, sizeof zh_dir, "%s/language-session-zh", work);
        snprintf(zh_bps, sizeof zh_bps, "%s/OoA_JP_to_ZHCN.bps", zh_dir);
        snprintf(zh_jp, sizeof zh_jp, "%s/ages-jp.gbc", zh_dir);
        snprintf(alone_dir, sizeof alone_dir, "%s/language-session-zh-alone", work);
        snprintf(alone_bps, sizeof alone_bps, "%s/OoA_JP_to_ZHCN.bps", alone_dir);
        snprintf(zh_rom, sizeof zh_rom, "%s/ages-zh-cn.gbc", work);
        snprintf(zh_pack, sizeof zh_pack, "%s/language-session-ages-zh-cn.pack", work);
        make_dir(zh_dir);
        make_dir(alone_dir);
        remove(zh_pack);
        CHECK(write_file(zh_bps, zh_patch.data, zh_patch.size) && write_file(zh_jp, ages_jp2.data, ages_jp2.size) && write_file(alone_bps, zh_patch.data, zh_patch.size));
        session = NULL;
        CHECK(oracles_language_session_start(&session, "zh-cn", NULL, zh_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "needs the Simplified Chinese ROM of Oracle of Ages (the Chinese fan translation) or its patch"));
        CHECK(oracles_language_session_start(&session, "zh-cn", alone_dir, zh_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "applies to the Japanese ROM of Oracle of Ages, which is not beside it"));
        CHECK(oracles_language_session_start(&session, "zh-tw", zh_dir, zh_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "no Traditional Chinese ROM of Oracle of Ages (the Chinese fan translation) nor its patch there"));
        CHECK(oracles_language_session_start(&session, "zh-cn", zh_dir, zh_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session);
        CHECK(strstr(report(session), "pack of the Simplified Chinese ROM 9ad2cb57f01395ff853f00fba4b8848e32449576") && strstr(report(session), "OoA_JP_to_ZHCN.bps"));
        snprintf(digest, sizeof digest, "%s", session ? oracles_language_session_identity(session) : "");
        CHECK(!strncmp(digest, "language-zh-cn@", 15));
        size_t made_size = 0;
        uint8_t *made = oracles_bps_apply(ages_jp2.data, ages_jp2.size, zh_patch.data, zh_patch.size, &made_size, error, sizeof error);
        CHECK(made && write_file(zh_rom, made, made_size));
        image = malloc(ages.size);
        size = ages.size;
        if (image) memcpy(image, ages.data, ages.size);
        CHECK(image && session && oracles_language_session_compose(session, &image, &size, error, sizeof error) == 0);
        const uint8_t *index = image ? image + (size_t)ORACLES_IMAGE_LANGUAGE_BANK * 0x4000u : NULL;
        CHECK(index && !memcmp(index + ORACLES_LANGUAGE_INDEX_CODE, "zh-cn\0", 6) && index[ORACLES_LANGUAGE_INDEX_WIDE_FONT] == 0x7eu && index[ORACLES_LANGUAGE_INDEX_WIDE_SCHEME] == ORACLES_TEXT_WIDE_CHINESE);
        CHECK(made && image && size == ORACLES_IMAGE_SIZE && !memcmp(image + 0x7eu * 0x4000u, made + 0x40u * 0x4000u, oracles_language_wide_font_bytes(ORACLES_TEXT_WIDE_CHINESE)));
        CHECK(strstr(report(session), "language zh-cn, from the pack of the Simplified Chinese ROM") && strstr(report(session), ZH_AGES_COMPOSED));
        free(image);
        oracles_language_session_stop(session);
        /* The patch given itself, then the ROM it makes: the same pack. */
        const char *const sources[2] = { zh_bps, zh_rom };
        for (int k = 0; k < 2; k++) {
            remove(zh_pack);
            session = NULL;
            CHECK(oracles_language_session_start(&session, "zh-cn", sources[k], zh_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0
                  && session && !strcmp(oracles_language_session_identity(session), digest));
            oracles_language_session_stop(session);
        }
        /* The patch alone in its folder, on the Japanese ROM the launcher names (base_path): the same pack; another file
         * named there refused; a patched ROM needs none, base_path not read. */
        remove(zh_pack);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "zh-cn", alone_bps, zh_pack, zh_jp, &info, ages.data, ages.size, error, sizeof error) == 0
              && session && !strcmp(oracles_language_session_identity(session), digest));
        oracles_language_session_stop(session);
        remove(zh_pack);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "zh-cn", alone_bps, zh_pack, zh_rom, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "is not the Japanese ROM of Oracle of Ages, which the patch") && !session);
        CHECK(oracles_language_session_start(&session, "zh-cn", zh_rom, zh_pack, alone_dir, &info, ages.data, ages.size, error, sizeof error) == 0
              && session && !strcmp(oracles_language_session_identity(session), digest));
        oracles_language_session_stop(session);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "zh-cn", NULL, zh_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session
              && strstr(report(session), "read from") && !strcmp(oracles_language_session_identity(session), digest));
        /* Laid out for the compact text or the wide box: refused, the game's box kept. */
        const OraclesLanguageLayout compact_layout = { 128u, 0, 0u, NULL };
        CHECK(session && oracles_language_session_lay_out(&session, &info, &compact_layout, error, sizeof error) == 0);
        image = malloc(ages.size);
        size = ages.size;
        if (image) memcpy(image, ages.data, ages.size);
        CHECK(image && session && oracles_language_session_compose(session, &image, &size, error, sizeof error) == -1 && strstr(error, "keep the game's box"));
        free(image);
        oracles_language_session_stop(session);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "zh-cn", zh_dir, NULL, NULL, &fan_info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "--language zh-cn plays on the US ROM of Ages or Seasons, not on a fan game"));
        free(made);
        remove(zh_bps);
        remove(zh_jp);
        remove(alone_bps);
        remove(zh_rom);
        remove(zh_pack);
        remove(zh_dir);
        remove(alone_dir);
    } else printf("language-session: no Chinese patch of Ages or Japanese ROM of Ages in ORACLES_ROM_DIR: the Chinese part skipped\n");
    free(zh_patch.data);
    free(ages_jp2.data);

    /* Korean, Herrero and team's fan translation: from its patch found in a directory, given itself, or the ROM it makes: the same
     * pack, its syllables' glyphs in banks $7d-$7f, which the index names; the other game's patch, or one damaged, said;
     * the compact text and the wide box refused at the composition; a fan game, refused. */
    rom_file ko_patch = { NULL, 0 }, ko_seasons_patch = { NULL, 0 };
    listing = opendir(dir);
    for (struct dirent *entry; listing && (entry = readdir(listing));) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || strcmp(entry->d_name + n - 4, ".ips")) continue;
        char path[1100], sha1[41];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        size_t patch_size = 0;
        uint8_t *data = oracles_bps_read_file(path, &patch_size, error, sizeof error);
        if (data) oracles_sha1_hex(data, patch_size, sha1);
        const OraclesGame game = data ? oracles_language_patch_game(sha1, ORACLES_LANGUAGE_KOREAN) : ORACLES_GAME_UNKNOWN;
        if (game == ORACLES_GAME_AGES && !ko_patch.data) ko_patch = (rom_file){ data, patch_size };
        else if (game == ORACLES_GAME_SEASONS && !ko_seasons_patch.data) ko_seasons_patch = (rom_file){ data, patch_size };
        else free(data);
    }
    if (listing) closedir(listing);
    if (ko_patch.data && ko_seasons_patch.data && ages.data) {
        char ko_dir[1100], ko_ips[1200], other_dir[1100], other_ips[1200], ko_rom[1200], ko_pack[1100], digest[64];
        snprintf(ko_dir, sizeof ko_dir, "%s/language-session-ko", work);
        snprintf(ko_ips, sizeof ko_ips, "%s/Ages_Korean_1.02.IPS", ko_dir);
        snprintf(other_dir, sizeof other_dir, "%s/language-session-ko-other", work);
        snprintf(other_ips, sizeof other_ips, "%s/other.ips", other_dir);
        snprintf(ko_rom, sizeof ko_rom, "%s/ages-ko.gbc", work);
        snprintf(ko_pack, sizeof ko_pack, "%s/language-session-ages-ko.pack", work);
        make_dir(ko_dir);
        make_dir(other_dir);
        remove(ko_pack);
        CHECK(write_file(ko_ips, ko_patch.data, ko_patch.size) && write_file(other_ips, ko_seasons_patch.data, ko_seasons_patch.size));
        session = NULL;
        CHECK(oracles_language_session_start(&session, "ko", NULL, ko_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "needs the Korean ROM of Oracle of Ages (Herrero and team's fan translation) or its patch"));
        CHECK(oracles_language_session_start(&session, "ko", other_dir, ko_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "other.ips: this is Herrero and team's patch (1.02 for Ages, 1.00 for Seasons) of Oracle of Seasons, not of Oracle of Ages"));
        ko_patch.data[ko_patch.size / 2u] ^= 0x01u;
        CHECK(write_file(other_ips, ko_patch.data, ko_patch.size));
        ko_patch.data[ko_patch.size / 2u] ^= 0x01u;
        CHECK(oracles_language_session_start(&session, "ko", other_ips, ko_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "not Herrero and team's patch (1.02 for Ages, 1.00 for Seasons) of Oracle of Ages: damaged, cut short or another patch (SHA-1 "));
        CHECK(oracles_language_session_start(&session, "ko", ko_dir, ko_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session);
        CHECK(strstr(report(session), "pack of the Korean ROM 425348bf21203b6e59c2f9829f2e1ce21b4f4825") && strstr(report(session), "Ages_Korean_1.02.IPS"));
        snprintf(digest, sizeof digest, "%s", session ? oracles_language_session_identity(session) : "");
        CHECK(!strncmp(digest, "language-ko@", 12));
        size_t made_size = 0;
        uint8_t *made = oracles_ips_apply(ages.data, ages.size, ko_patch.data, ko_patch.size, &made_size, error, sizeof error);
        CHECK(made && write_file(ko_rom, made, made_size));
        image = malloc(ages.size);
        size = ages.size;
        if (image) memcpy(image, ages.data, ages.size);
        CHECK(image && session && oracles_language_session_compose(session, &image, &size, error, sizeof error) == 0);
        const uint8_t *index = image ? image + (size_t)ORACLES_IMAGE_LANGUAGE_BANK * 0x4000u : NULL;
        CHECK(index && !memcmp(index + ORACLES_LANGUAGE_INDEX_CODE, "ko\0", 3) && index[ORACLES_LANGUAGE_INDEX_WIDE_FONT] == 0x7du
              && index[ORACLES_LANGUAGE_INDEX_WIDE_SCHEME] == ORACLES_TEXT_WIDE_KOREAN);
        /* The syllable 더 (81 ec): the glyph of lead $81's cell $ec in the Korean ROM's bank $48. */
        const size_t glyph = (size_t)oracles_text_wide_glyph(ORACLES_TEXT_WIDE_KOREAN, 0x81, 0xec) * ORACLES_TEXT_WIDE_GLYPH_BYTES;
        CHECK(made && image && size == ORACLES_IMAGE_SIZE && !memcmp(image + 0x7du * 0x4000u + glyph, made + 0x48u * 0x4000u + (0x100u + 0xecu) * 16u, 16));
        CHECK(strstr(report(session), "language ko, from the pack of the Korean ROM") && strstr(report(session), "2824 texts composed, 0 kept in English, 0 it lacks, 49 graphics composed"));
        free(image);
        oracles_language_session_stop(session);
        /* The patch given itself, then the ROM it makes: the same pack. */
        const char *const sources[2] = { ko_ips, ko_rom };
        for (int k = 0; k < 2; k++) {
            remove(ko_pack);
            session = NULL;
            CHECK(oracles_language_session_start(&session, "ko", sources[k], ko_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0
                  && session && !strcmp(oracles_language_session_identity(session), digest));
            oracles_language_session_stop(session);
        }
        session = NULL;
        CHECK(oracles_language_session_start(&session, "ko", NULL, ko_pack, NULL, &info, ages.data, ages.size, error, sizeof error) == 0 && session
              && strstr(report(session), "read from") && !strcmp(oracles_language_session_identity(session), digest));
        /* Laid out for the compact text or the wide box: refused, the game's box kept. */
        const OraclesLanguageLayout compact_layout = { 128u, 0, 0u, NULL };
        CHECK(session && oracles_language_session_lay_out(&session, &info, &compact_layout, error, sizeof error) == 0);
        image = malloc(ages.size);
        size = ages.size;
        if (image) memcpy(image, ages.data, ages.size);
        CHECK(image && session && oracles_language_session_compose(session, &image, &size, error, sizeof error) == -1 && strstr(error, "the ko texts keep the game's box"));
        free(image);
        oracles_language_session_stop(session);
        session = NULL;
        CHECK(oracles_language_session_start(&session, "ko", ko_dir, NULL, NULL, &fan_info, ages.data, ages.size, error, sizeof error) == -1
              && strstr(error, "--language ko plays on the US ROM of Ages or Seasons, not on a fan game"));
        free(made);
        remove(ko_ips);
        remove(other_ips);
        remove(ko_rom);
        remove(ko_pack);
        remove(ko_dir);
        remove(other_dir);
    } else printf("language-session: no Korean patches of Herrero or US ROM of Ages in ORACLES_ROM_DIR: the Korean part skipped\n");
    free(ko_patch.data);
    free(ko_seasons_patch.data);

    remove(pack);
    remove(eu_path);
    free(ages.data); free(ages_eu.data); free(seasons.data); free(seasons_eu.data);
    if (failures) fprintf(stderr, "%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
