#include "language_session.h"

#include "bps.h"
#include "ips.h"
#include "sha1.h"
#include "zip.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ORIGIN_LENGTH 2200
#define LAID_PAGES_MAX 16384u   /* the pages laid out again whose place is kept: above those of a language */

struct OraclesLanguageSession {
    OraclesLanguage language;
    OraclesLanguagePack *pack;       /* NULL for English (US), laid out again */
    char sha1[41];                   /* the image's, as read */
    OraclesLanguageLayout layout;    /* the texts' layout: a width of 0 without it */
    OraclesLanguagePages pages;      /* where the pages it laid out lie in the image composed */
    char origin[ORIGIN_LENGTH];      /* where the pack came from, for the report */
    char note[ORIGIN_LENGTH];        /* what the player is told: the pack could not be written */
    char language_identity[64];      /* language-CODE@SHA1, the pack's digest */
    char layout_identity[80];        /* text-compact@SHA1 or text-MODE-WIDTHxLINES@SHA1, the layout's */
    char identity[160];              /* the two, the language's first */
    OraclesLanguageReport composed;
};

static uint8_t *find_rom(const char *path, OraclesGame game, OraclesLanguage language, const uint8_t *us, size_t us_size, size_t *size, char *found,
                         size_t capacity, char *refused, size_t refused_capacity);

/* The ROM of `game` that `language` comes from as the patch at `path` (a .bps or an .ips, or a zip of one) makes it of
 * the US ROM `us` of the game: Kaxus's Polish patch (BPS) or Kl3b1nh0's Brazilian Portuguese patch 1.0 (IPS), by its
 * SHA-1, applied in memory, or Herrero and team's Korean patch (IPS); or of the game's Japanese ROM, `us` when given, else found
 * beside the patch: the Chinese translation's (BPS).  NULL with the reason in `refused`: another patch (the other game's, or one damaged, cut
 * short or not that one), or that patch not making it.  A patch found in a directory (`alone` 0) that is not the
 * language's at all gives no reason: a ROM folder holds other games' patches. */
static uint8_t *patched_rom(const char *path, OraclesGame game, OraclesLanguage language, const uint8_t *us, size_t us_size, size_t *size, int alone,
                            char *refused, size_t refused_capacity)
{
    char error[256] = "", sha1[41];
    size_t patch_size = 0;
    const char *name = oracles_language_patch_name(language);
    uint8_t *patch = oracles_bps_read_file(path, &patch_size, refused, refused_capacity);
    if (!patch) return NULL;
    oracles_sha1_hex(patch, patch_size, sha1);
    const OraclesGame patched = oracles_language_patch_game(sha1, language);
    if (patched != game) {
        free(patch);
        if (patched != ORACLES_GAME_UNKNOWN) snprintf(refused, refused_capacity, "this is %s of %s, not of %s", name, oracles_game_name(patched), oracles_game_name(game));
        else if (alone) snprintf(refused, refused_capacity, "not %s of %s: damaged, cut short or another patch (SHA-1 %s)", name, oracles_game_name(game), sha1);
        return NULL;
    }
    uint8_t *japanese = NULL;
    if (oracles_language_patch_base(language) == ORACLES_LANGUAGE_JAPANESE && !us) {
        char directory[1100], found[1100], why[512];
        snprintf(directory, sizeof directory, "%s", path);
        char *slash = strrchr(directory, '/'), *backslash = strrchr(directory, '\\');
        if (backslash && (!slash || backslash > slash)) slash = backslash;
        if (slash) *slash = 0;
        else snprintf(directory, sizeof directory, ".");
        japanese = find_rom(directory, game, ORACLES_LANGUAGE_JAPANESE, NULL, 0, &us_size, found, sizeof found, why, sizeof why);
        if (!japanese) {
            free(patch);
            snprintf(refused, refused_capacity, "%s applies to the Japanese ROM of %s, which is not beside it", name, oracles_game_name(game));
            return NULL;
        }
        us = japanese;
    }
    uint8_t *image = !us ? NULL
                   : oracles_language_patch_ips(language) ? oracles_ips_apply(us, us_size, patch, patch_size, size, error, sizeof error)
                                                          : oracles_bps_apply(us, us_size, patch, patch_size, size, error, sizeof error);
    free(patch);
    free(japanese);
    OraclesRomInfo info;
    if (image && oracles_rom_identify(image, *size, &info, error, sizeof error) == 0 && oracles_language_source_game_of(&info, language) == game) return image;
    if (image && !error[0]) snprintf(error, sizeof error, "it makes the image of SHA-1 %s", info.sha1);
    free(image);
    snprintf(refused, refused_capacity, "the patch does not make the %s ROM of %s of this %s ROM%s%s", oracles_language_name(language), oracles_game_name(game),
             oracles_language_patch_base(language) == ORACLES_LANGUAGE_JAPANESE ? "Japanese" : "US", error[0] ? ": " : "", error);
    return NULL;
}

/* The image of `path` when it is the ROM of `game` that `language` comes from, its European, Japanese, Polish or
 * Brazilian Portuguese ROM, or its US ROM (`language` English), or for a language that comes from a patch the patch
 * that makes it of the US ROM `us` (patched_rom, `alone` as there); NULL otherwise, with the loader's reason in
 * `refused` when it cannot read the file (a zip it refuses), patched_rom's for a patch, empty for another ROM. */
static uint8_t *rom_at(const char *path, OraclesGame game, OraclesLanguage language, const uint8_t *us, size_t us_size, size_t *size, int alone,
                       char *refused, size_t refused_capacity)
{
    char error[128];
    refused[0] = 0;
    if (oracles_language_patch_name(language) && oracles_zip_is_patch_file(path) == 1)
        return patched_rom(path, game, language, us, us_size, size, alone, refused, refused_capacity);
    uint8_t *data = oracles_rom_read_file(path, size, refused, refused_capacity);
    OraclesRomInfo info;
    if (data && oracles_rom_identify(data, *size, &info, error, sizeof error) == 0
        && (language == ORACLES_LANGUAGE_ENGLISH ? oracles_rom_is_original(&info) && info.game == game : oracles_language_source_game_of(&info, language) == game))
        return data;
    free(data);
    return NULL;
}

/* Whether a file's name ends with `extension` (".gbc"), in any case. */
static int has_extension(const char *name, const char *extension)
{
    const size_t n = strlen(name), e = strlen(extension);
    if (n <= e) return 0;
    for (size_t i = 0; i < e; i++)
        if (tolower((unsigned char)name[n - e + i]) != extension[i]) return 0;
    return 1;
}

/* The ROM of `game` that `language` comes from (rom_at): `path` itself, or the first file of the directory `path` that is
 * it, a ROM before a patch.  Without it, `refused` says why the loader refused the file, or names each file of the
 * directory it refused with a reason, and why: a patch not the language's at all is none there. */
static uint8_t *find_rom(const char *path, OraclesGame game, OraclesLanguage language, const uint8_t *us, size_t us_size, size_t *size, char *found,
                         size_t capacity, char *refused, size_t refused_capacity)
{
    DIR *listing = opendir(path);
    if (!listing) {
        snprintf(found, capacity, "%s", path);
        return rom_at(path, game, language, us, us_size, size, 1, refused, refused_capacity);
    }
    uint8_t *data = NULL;
    struct dirent *entry;
    refused[0] = 0;
    /* A directory's ROMs first, then (for a language that comes from a patch) its patches: the patched ROM is the same
     * image, read without the US ROM's work. */
    const int patched = oracles_language_patch_name(language) != NULL;
    const char *patch_extension = oracles_language_patch_ips(language) ? ".ips" : ".bps";
    for (int patches = 0; !data && patches <= patched; patches++) {
        rewinddir(listing);
        while (!data && (entry = readdir(listing))) {
            const int zip = has_extension(entry->d_name, ".zip");
            if (patches ? !zip && !has_extension(entry->d_name, patch_extension) : !zip && !has_extension(entry->d_name, ".gbc") && !has_extension(entry->d_name, ".gb"))
                continue;
            if ((size_t)snprintf(found, capacity, "%s/%s", path, entry->d_name) >= capacity) continue;   /* a path past its room names no file */
            /* A zip goes with the ROMs or with the patches, as it holds one or the other. */
            if (zip && patched && (oracles_zip_is_patch_file(found) == 1) != patches) continue;
            char why[256];
            data = rom_at(found, game, language, us, us_size, size, 0, why, sizeof why);
            const size_t used = strlen(refused);
            if (!data && why[0] && used < refused_capacity)
                snprintf(refused + used, refused_capacity - used, "%s%s: %s", used ? "; " : "", entry->d_name, why);
        }
    }
    closedir(listing);
    return data;
}

/* The US ROM a fan game is made on: the file `base` its patch applies to, else the first in the directory `european`
 * names, or holds the European ROM; NULL with the reason. */
static uint8_t *find_us(const char *base, const char *european, OraclesGame game, size_t *size, char *error, size_t capacity)
{
    if (base) return oracles_rom_read_file(base, size, error, capacity);
    char directory[1100], found[1100];
    snprintf(directory, sizeof directory, "%s", european);
    DIR *listing = opendir(directory);
    if (listing) closedir(listing);
    else {
        char *slash = strrchr(directory, '/'), *backslash = strrchr(directory, '\\');
        if (backslash && (!slash || backslash > slash)) slash = backslash;
        if (slash) *slash = 0;
        else snprintf(directory, sizeof directory, ".");
    }
    char refused[512];
    uint8_t *data = find_rom(directory, game, ORACLES_LANGUAGE_ENGLISH, NULL, 0, size, found, sizeof found, refused, sizeof refused);
    if (!data) snprintf(error, capacity, "a fan game's language needs the US ROM of %s it is made on, with its patch (--patch) or beside its European ROM",
                        oracles_game_name(game));
    return data;
}

static int refuse(OraclesLanguageSession *session, char *error, size_t capacity, const char *message)
{
    if (message) snprintf(error, capacity, "%s", message);
    oracles_language_session_stop(session);
    return -1;
}

/* The pack of the game `info` names from its European ROM's bytes: the game's own for an original, derived for a fan
 * game from the game's pack and its US ROM (find_us); NULL with the reason. */
static OraclesLanguagePack *extract(const uint8_t *european, size_t european_size, const char *european_path, const char *base_path,
                                    const OraclesRomInfo *info, const uint8_t *rom, size_t rom_size, char *error, size_t capacity)
{
    if (oracles_rom_is_original(info)) return oracles_language_pack_extract(european, european_size, rom, rom_size, error, capacity);
    size_t us_size = 0;
    uint8_t *us = find_us(base_path, european_path, info->game, &us_size, error, capacity);
    if (!us) return NULL;
    OraclesLanguagePack *base = oracles_language_pack_extract(european, european_size, us, us_size, error, capacity);
    OraclesLanguagePack *pack = base ? oracles_language_pack_derive(base, us, us_size, rom, rom_size, error, capacity) : NULL;
    oracles_language_pack_free(base);
    free(us);
    return pack;
}

int oracles_language_session_start(OraclesLanguageSession **out, const char *code, const char *european, const char *pack_path,
                                   const char *base_path, const OraclesRomInfo *info, const uint8_t *rom, size_t rom_size, char *error,
                                   size_t capacity)
{
    *out = NULL;
    OraclesLanguage language;
    if (oracles_language_parse(code, &language) != 0) {
        snprintf(error, capacity, "--language %s: not a language (en, en-eu, fr, de, it, es, ja, pl, pt-br, zh-cn, zh-tw, ko)", code);
        return -1;
    }
    if (language == ORACLES_LANGUAGE_ENGLISH) return 0;
    /* Japanese and the fan translations come from a ROM of their own, made on the US ROM's code. */
    const int own_edition = language >= ORACLES_LANGUAGE_EUROPEAN_END, patched = oracles_language_patch_name(language) != NULL;
    const char *edition = own_edition ? oracles_language_name(language) : "European";
    const char *version = oracles_language_chinese(language) ? " (the Chinese fan translation)"
                        : language == ORACLES_LANGUAGE_KOREAN ? " (Herrero and team's fan translation)" : "";
    const OraclesCompatProfile *profile = oracles_compat_find(info);
    OraclesLanguage own;
    if (oracles_language_image_own(info, &own)) {
        snprintf(error, capacity, "--language %s: this image of Oracles Combined is in %s, the language its patch gives it, and takes no other", code,
                 oracles_language_code(own));
        return -1;
    }
    if (!oracles_compat_language_bank(profile)) {
        snprintf(error, capacity, "--language %s plays on the US ROM of Ages or Seasons, or a fan game made on it, which this ROM is not", code);
        return -1;
    }
    if (own_edition && !oracles_rom_is_original(info)) {
        snprintf(error, capacity, "--language %s plays on the US ROM of Ages or Seasons, not on a fan game", code);
        return -1;
    }
    const char *name = oracles_compat_name(profile);
    OraclesLanguageSession *session = calloc(1, sizeof *session);
    if (!session) { snprintf(error, capacity, "out of memory"); return -1; }
    session->language = language;
    snprintf(session->sha1, sizeof session->sha1, "%s", info->sha1);
    char reason[512] = "";
    FILE *existing = pack_path ? fopen(pack_path, "rb") : NULL;
    if (existing) {
        fclose(existing);
        session->pack = oracles_language_pack_read(pack_path, reason, sizeof reason);
        if (session->pack && (oracles_language_pack_game(session->pack) != info->game || strcmp(oracles_language_pack_image(session->pack), info->sha1) != 0)) {
            oracles_language_pack_free(session->pack);
            session->pack = NULL;
            snprintf(reason, sizeof reason, "%s is the language pack of another game", pack_path);
        }
        if (session->pack && !oracles_language_pack_count(session->pack, language)) {
            oracles_language_pack_free(session->pack);
            session->pack = NULL;
            snprintf(reason, sizeof reason, "%s holds other languages than %s", pack_path, code);
        }
        if (session->pack) snprintf(session->origin, sizeof session->origin, "read from %s", pack_path);
        else if (!european) return refuse(session, error, capacity, reason);
    }
    if (!session->pack) {
        if (!european) {
            snprintf(error, capacity, "--language %s needs the %s ROM of %s%s%s (--eu-rom) or the language pack of %s (--language-pack)", code, edition,
                     oracles_game_name(info->game), version, patched ? " or its patch" : "", name);
            return refuse(session, error, capacity, NULL);
        }
        char found[1100];
        size_t size = 0;
        char refused[512];
        /* The Chinese translation's patch applies to the Japanese ROM: `base_path`'s when given, else the one beside it; a
         * patched ROM, or a directory, needs none. */
        const uint8_t *base = rom;
        size_t base_size = rom_size;
        uint8_t *japanese = NULL;
        if (patched && oracles_language_patch_base(language) == ORACLES_LANGUAGE_JAPANESE) {
            base = NULL;
            base_size = 0;
            if (base_path && oracles_zip_is_patch_file(european) == 1) {
                japanese = rom_at(base_path, info->game, ORACLES_LANGUAGE_JAPANESE, NULL, 0, &base_size, 1, refused, sizeof refused);
                if (!japanese) {
                    snprintf(error, capacity, "--language %s: %s is not the Japanese ROM of %s, which the patch%s applies to%s%s", code, base_path,
                             oracles_game_name(info->game), version, refused[0] ? ": " : "", refused);
                    return refuse(session, error, capacity, NULL);
                }
                base = japanese;
            }
        }
        uint8_t *data = find_rom(european, info->game, language, base, base_size, &size, found, sizeof found, refused, sizeof refused);
        free(japanese);
        if (!data) {
            snprintf(error, capacity, "--eu-rom %s: no %s ROM of %s%s%s there%s%s", european, edition, oracles_game_name(info->game), version,
                     patched ? " nor its patch" : "", refused[0] ? ": " : "", refused);
            return refuse(session, error, capacity, NULL);
        }
        session->pack = extract(data, size, found, base_path, info, rom, rom_size, error, capacity);
        free(data);
        if (!session->pack) return refuse(session, error, capacity, NULL);
        snprintf(session->origin, sizeof session->origin, "extracted from %s%s%s%s", found, reason[0] ? " (" : "", reason, reason[0] ? ")" : "");
        /* The pack is in memory: one that cannot be written is extracted again at the next start, and said. */
        char written[512] = "";
        if (pack_path && oracles_language_pack_write(session->pack, pack_path, written, sizeof written) != 0)
            snprintf(session->note, sizeof session->note, "The language pack could not be written (%s): it is extracted again at each start.", written);
        if (pack_path) {
            const size_t used = strlen(session->origin);
            snprintf(session->origin + used, sizeof session->origin - used, session->note[0] ? ", not written to %s" : ", written to %s", pack_path);
        }
    }
    /* A savestate holds the addresses of the language's text being shown (w7TextAddress, w7ActiveBank): it loads with
     * the same pack only. */
    char digest[41];
    oracles_language_pack_digest(session->pack, digest);
    snprintf(session->language_identity, sizeof session->language_identity, "language-%s@%s", code, digest);
    snprintf(session->identity, sizeof session->identity, "%s", session->language_identity);
    *out = session;
    return 0;
}

int oracles_language_session_lay_out(OraclesLanguageSession **session, const OraclesRomInfo *info, const OraclesLanguageLayout *layout, char *error,
                                     size_t capacity)
{
    if (!layout->width || layout->width % 8u || layout->width > 256u || (layout->lines && layout->lines != 2u)) {
        snprintf(error, capacity, "the texts cannot be laid out on %u pixels a line and %u lines a box", layout->width, layout->lines ? layout->lines : 2u);
        return -1;
    }
    const OraclesCompatProfile *profile = oracles_compat_find(info);
    if (!profile || !oracles_compat_language_bank(profile)) {
        snprintf(error, capacity, "the compact text lays out the texts of the US ROM of Ages or Seasons, or of a fan game made on it");
        return -1;
    }
    if (!oracles_rom_is_original(info) && *session) {
        snprintf(error, capacity, "the compact text lays out a fan game's texts in its English alone, not in a language");
        return -1;
    }
    if (!*session) {
        if (!(*session = calloc(1, sizeof **session))) { snprintf(error, capacity, "out of memory"); return -1; }
        (*session)->language = ORACLES_LANGUAGE_ENGLISH;
        oracles_language_image_own(info, &(*session)->language);   /* an image of its own language lays out its own texts */
        snprintf((*session)->sha1, sizeof (*session)->sha1, "%s", info->sha1);
    }
    OraclesLanguageSession *s = *session;
    s->layout = *layout;
    if (!s->pages.ranges) {
        s->pages.capacity = LAID_PAGES_MAX;
        if (!(s->pages.ranges = calloc(2u * LAID_PAGES_MAX, sizeof *s->pages.ranges))) { snprintf(error, capacity, "out of memory"); return -1; }
    }
    s->layout.pages = &s->pages;
    /* A savestate holds the address of a text laid out again: it loads with the same layout only.  The compact text in
     * the game's box keeps the name its states were taken with. */
    oracles_language_layout_word(&s->layout, info->revision, s->layout_identity, sizeof s->layout_identity);
    snprintf(s->identity, sizeof s->identity, "%s%s%s", s->language_identity, s->language_identity[0] ? "," : "", s->layout_identity);
    return 0;
}

void oracles_language_layout_word(const OraclesLanguageLayout *layout, OraclesRomRevision revision, char *out, size_t capacity)
{
    char digest[41];
    oracles_language_layout_digest(layout, revision, digest);
    const unsigned lines = layout->lines ? layout->lines : 2u;
    if (!layout->fixed && layout->width == 128u && lines == 2u) snprintf(out, capacity, "text-compact@%s", digest);
    else snprintf(out, capacity, "text-%s-%ux%u@%s", layout->fixed ? "classic" : "compact", layout->width, lines, digest);
}

int oracles_language_session_compose(OraclesLanguageSession *session, uint8_t **rom, size_t *rom_size, char *error, size_t capacity)
{
    uint8_t *image = NULL;
    size_t size = 0;
    const OraclesLanguageLayout *layout = session->layout.width ? &session->layout : NULL;
    const int status = session->pack ? oracles_language_compose(session->pack, session->language, *rom, *rom_size, layout, &image, &size, &session->composed, error, capacity)
                                     : oracles_language_compose_english(session->sha1, *rom, *rom_size, layout, &image, &size, &session->composed, error, capacity);
    if (status != 0) return -1;
    free(*rom);
    *rom = image;
    *rom_size = size;
    return 0;
}

int oracles_language_session_attach(OraclesLanguageSession *session, OraclesGuest *guest, char *error, size_t capacity)
{
    if (!guest || oracles_guest_arm_language(guest) != 0 || strcmp(oracles_guest_language(guest), oracles_language_code(session->language)) != 0) {
        snprintf(error, capacity, "the language cannot be served: the text's hook cannot be armed");
        return -1;
    }
    return 0;
}

const char *oracles_language_session_identity(const OraclesLanguageSession *session) { return session ? session->identity : ""; }

const char *oracles_language_session_language_identity(const OraclesLanguageSession *session) { return session ? session->language_identity : ""; }

const char *oracles_language_session_layout_identity(const OraclesLanguageSession *session) { return session ? session->layout_identity : ""; }

const uint32_t *oracles_language_session_laid_pages(const OraclesLanguageSession *session, unsigned *count)
{
    *count = session && session->pages.ranges ? session->pages.count : 0u;
    return *count ? session->pages.ranges : NULL;
}

const char *oracles_language_session_note(const OraclesLanguageSession *session) { return session ? session->note : ""; }

void oracles_language_session_report(const OraclesLanguageSession *session, const OraclesGuest *guest, const char *prefix, FILE *out)
{
    if (!session) return;
    unsigned served = 0, english = 0, missing = 0;
    oracles_guest_language_counts(guest, &served, &english, &missing);
    const OraclesLanguageReport *c = &session->composed;
    if (session->pack)
        fprintf(out, "%slanguage %s, from the pack of the %s ROM %s, %s: %u texts composed, %u kept in English, %u it lacks, "
                     "%u graphics composed; the game looked up %u texts in the language, %u kept in English, %u it lacks\n",
                prefix, oracles_language_code(session->language),
                session->language >= ORACLES_LANGUAGE_EUROPEAN_END ? oracles_language_name(session->language) : "European",
                oracles_language_pack_source(session->pack), session->origin,
                c->served, c->english, c->missing, c->graphics, served, english, missing);
    if (session->layout.width)
        fprintf(out, "%s%s text: the %s texts laid out again on %u pixels a line, %u of them, %u kept by their table or a call, %u that did not "
                     "hold; %u boxes for the game's %u; the game looked up %u texts laid out again\n",
                prefix, session->layout.fixed ? "classic" : "compact", oracles_language_code(session->language), session->layout.width, c->laid_out, c->layout_kept, c->layout_failed, c->boxes_laid_out,
                c->boxes, oracles_guest_language_laid_out(guest));
    if (session->pages.overflowed)
        fprintf(out, "%s%u pages laid out again past the %u whose place is kept: the wide box centres them as kept pages\n", prefix, session->pages.overflowed, LAID_PAGES_MAX);
}

unsigned oracles_language_session_graphics(const OraclesLanguageSession *session) { return session ? session->composed.graphics : 0; }

const OraclesLanguageReport *oracles_language_session_composed(const OraclesLanguageSession *session) { return session ? &session->composed : NULL; }

int oracles_language_session_translated(const OraclesLanguageSession *session) { return session && session->pack; }

void oracles_language_session_stop(OraclesLanguageSession *session)
{
    if (!session) return;
    oracles_language_pack_free(session->pack);
    free(session->pages.ranges);
    free(session);
}
