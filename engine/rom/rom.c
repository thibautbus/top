#include "rom.h"
#include "sha1.h"
#include "zip.h"
#include "../game/profiles/moonrise-regalia/identity.h"
#include "../game/profiles/temple-of-seasons/identity.h"
#include "../game/profiles/gifts-of-kinomi/identity.h"
#include "../game/profiles/oracles-combined/ages/identity.h"
#include "../game/profiles/oracles-combined-1.5/ages/identity.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Authenticated images; each fan game's exact identity is generated from its manifest. */
static const struct {
    const char *sha1;
    OraclesGame game;
    OraclesRomRevision revision;
} known_roms[] = {
    { "880374fb978b18af4aa529e2e32f7ffb4d7dd2f4", ORACLES_GAME_AGES, ORACLES_ROM_REVISION_AGES_US },
    { "ba1268290fb2b1b70505d2d7b5825fc8a4816a4b", ORACLES_GAME_SEASONS, ORACLES_ROM_REVISION_SEASONS_US },
    { ORACLES_MOONRISE_SHA1, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_MOONRISE_1_0_6 },
    { ORACLES_TEMPLE_SHA1, ORACLES_GAME_SEASONS, ORACLES_ROM_REVISION_TEMPLE_1_073 },
    { ORACLES_KINOMI_SHA1, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_KINOMI_1_1_2 },
    { "9f2dff3c46406839f839a8d535353dfc1e3e8670", ORACLES_GAME_AGES, ORACLES_ROM_REVISION_AGES_EU },
    { "360b9408e569ba826212eac1ebea1b09573cb48c", ORACLES_GAME_SEASONS, ORACLES_ROM_REVISION_SEASONS_EU },
    { ORACLES_COMBINED_AGES_SHA1_EN, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_COMBINED_1_6_EN },
    { ORACLES_COMBINED_AGES_SHA1_FR, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_COMBINED_1_6_FR },
    { ORACLES_COMBINED_AGES_SHA1_DE, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_COMBINED_1_6_DE },
    { ORACLES_COMBINED_AGES_SHA1_ES, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_COMBINED_1_6_ES },
    { ORACLES_COMBINED_AGES_SHA1_IT, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_COMBINED_1_6_IT },
    { ORACLES_COMBINED_1_5_AGES_SHA1_EN, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_COMBINED_1_5_EN },
    { ORACLES_COMBINED_1_5_AGES_SHA1_FR, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_COMBINED_1_5_FR },
    { ORACLES_COMBINED_1_5_AGES_SHA1_DE, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_COMBINED_1_5_DE },
    { ORACLES_COMBINED_1_5_AGES_SHA1_ES, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_COMBINED_1_5_ES },
    { ORACLES_COMBINED_1_5_AGES_SHA1_IT, ORACLES_GAME_AGES, ORACLES_ROM_REVISION_COMBINED_1_5_IT },
    { "596aa066ccee9fae71643576f7526baa22d26d6d", ORACLES_GAME_AGES, ORACLES_ROM_REVISION_AGES_JP },
    { "08bf49d7e225c695f64d38131cb720decb84b663", ORACLES_GAME_SEASONS, ORACLES_ROM_REVISION_SEASONS_JP },
    { "58da91d033bec3a11670dcfb07ac2d7c1b357aa6", ORACLES_GAME_AGES, ORACLES_ROM_REVISION_AGES_PL },
    { "0255e2c5d4b8eb2ec192d6dbe4d0cd5bc10b5e56", ORACLES_GAME_SEASONS, ORACLES_ROM_REVISION_SEASONS_PL },
    { "73b405634120a4ffe596b02b7df1a3d63d583afa", ORACLES_GAME_AGES, ORACLES_ROM_REVISION_AGES_PT_BR },
    { "bac4adff8dd769ba734b22d3584a15cbe7969686", ORACLES_GAME_SEASONS, ORACLES_ROM_REVISION_SEASONS_PT_BR },
    { "9ad2cb57f01395ff853f00fba4b8848e32449576", ORACLES_GAME_AGES, ORACLES_ROM_REVISION_AGES_ZH_CN },
    { "e00a0ec7f79f966b2c0b5c71d3c82f88a274eed2", ORACLES_GAME_AGES, ORACLES_ROM_REVISION_AGES_ZH_TW },
    { "43d19765a8af501ea7eae9e7c2997dfe86a8c55e", ORACLES_GAME_SEASONS, ORACLES_ROM_REVISION_SEASONS_ZH_CN },
    { "cb52d028203b99240b29c709a9f323531653670e", ORACLES_GAME_SEASONS, ORACLES_ROM_REVISION_SEASONS_ZH_TW },
    { "425348bf21203b6e59c2f9829f2e1ce21b4f4825", ORACLES_GAME_AGES, ORACLES_ROM_REVISION_AGES_KO },
    { "61fa26c42ed067b87d22926e4c561faa3e0046e9", ORACLES_GAME_SEASONS, ORACLES_ROM_REVISION_SEASONS_KO },
};

#define COMBINED_TITLE "ZELDA CROSS"
static const char *const combined_languages[] = { "English", "French", "German", "Spanish", "Italian" };

/* Oracles Combined's releases recognised, the newest first: each one's five images, in combined_languages' order from
 * its first revision. */
static const struct {
    const char *version;
    OraclesRomRevision first;
} combined_releases[] = {
    { "1.6", ORACLES_ROM_REVISION_COMBINED_1_6_EN },
    { "1.5", ORACLES_ROM_REVISION_COMBINED_1_5_EN },
};
_Static_assert(ORACLES_ROM_REVISION_COMBINED_1_6_IT - ORACLES_ROM_REVISION_COMBINED_1_6_EN == 4
               && ORACLES_ROM_REVISION_COMBINED_1_5_IT - ORACLES_ROM_REVISION_COMBINED_1_5_EN == 4, "a release's images in combined_languages' order");

#define HEADER_TITLE 0x134u
#define HEADER_CGB_FLAG 0x143u
#define HEADER_CART_TYPE 0x147u
#define HEADER_ROM_SIZE 0x148u
#define HEADER_RAM_SIZE 0x149u
#define MIN_ROM_SIZE (1024u * 1024u)
#define MAX_ROM_SIZE (8u * 1024u * 1024u)

static void set_error(char *error, size_t capacity, const char *message)
{
    if (error && capacity) snprintf(error, capacity, "%s", message);
}

uint8_t *oracles_rom_read_file(const char *path, size_t *size, char *error, size_t error_capacity)
{
    return oracles_zip_read_file(path, ORACLES_ZIP_ROM, MAX_ROM_SIZE, size, error, error_capacity);
}

const char *oracles_game_name(OraclesGame game)
{
    switch (game) {
        case ORACLES_GAME_AGES: return "Oracle of Ages";
        case ORACLES_GAME_SEASONS: return "Oracle of Seasons";
        default: return "unknown";
    }
}

int oracles_rom_known(const char *sha1, OraclesRomInfo *info)
{
    for (size_t i = 0; i < sizeof known_roms / sizeof known_roms[0]; i++) {
        if (strcmp(sha1, known_roms[i].sha1) == 0) {
            info->game = known_roms[i].game;
            info->revision = known_roms[i].revision;
            info->known = 1;
            return 0;
        }
    }
    return -1;
}

int oracles_rom_identify(const uint8_t *rom, size_t size, OraclesRomInfo *info, char *error, size_t error_capacity)
{
    memset(info, 0, sizeof *info);
    info->size = size;
    if (size < 0x150u) { set_error(error, error_capacity, "the file is too small to be a Game Boy ROM"); return -1; }
    memcpy(info->title, rom + HEADER_TITLE, 11);
    info->title[11] = 0;
    oracles_sha1_hex(rom, size, info->sha1);

    if (oracles_rom_known(info->sha1, info) == 0) return 0;

    if (strncmp(info->title, "ZELDA NAYRU", 11) == 0 || strncmp(info->title, COMBINED_TITLE, 11) == 0) info->game = ORACLES_GAME_AGES;
    else if (strncmp(info->title, "ZELDA DIN", 9) == 0) info->game = ORACLES_GAME_SEASONS;
    else { set_error(error, error_capacity, "the header title is not that of an Oracle game"); return -1; }
    if (!(rom[HEADER_CGB_FLAG] & 0x80u)) { set_error(error, error_capacity, "the header has no Game Boy Color flag"); return -1; }
    /* MBC5 with RAM and battery, with or without rumble; the RAM size is the core's business. */
    if (rom[HEADER_CART_TYPE] != 0x1bu && rom[HEADER_CART_TYPE] != 0x1eu) { set_error(error, error_capacity, "the cartridge type is not MBC5 with battery"); return -1; }
    if (size < MIN_ROM_SIZE || size > MAX_ROM_SIZE || (size & (size - 1)) != 0) {
        set_error(error, error_capacity, "the ROM size is not a power of two between 1 and 8 MiB");
        return -1;
    }
    (void)HEADER_ROM_SIZE; /* an extended image may declare a larger size; the file size is what counts */
    (void)HEADER_RAM_SIZE;
    return 0;
}

int oracles_rom_is_combined(const OraclesRomInfo *info)
{
    return info && (strncmp(info->title, COMBINED_TITLE, 11) == 0 || oracles_rom_combined_language(info));
}

/* The place of `revision`'s release in combined_releases, its language's in *language; -1 for any other revision. */
static int combined_release(OraclesRomRevision revision, unsigned *language)
{
    const unsigned languages = sizeof combined_languages / sizeof combined_languages[0];
    for (size_t r = 0; r < sizeof combined_releases / sizeof combined_releases[0]; r++)
        if (revision >= combined_releases[r].first && revision < combined_releases[r].first + languages) {
            if (language) *language = (unsigned)(revision - combined_releases[r].first);
            return (int)r;
        }
    return -1;
}

int oracles_rom_combined_revision(OraclesRomRevision revision, unsigned *language) { return combined_release(revision, language) >= 0; }

const char *oracles_rom_combined_version(OraclesRomRevision revision)
{
    const int r = combined_release(revision, NULL);
    return r >= 0 ? combined_releases[r].version : NULL;
}

int oracles_rom_combined_deprecated(OraclesRomRevision revision) { return combined_release(revision, NULL) > 0; }

const char *oracles_rom_combined_language(const OraclesRomInfo *info)
{
    unsigned language;
    return info && info->known && oracles_rom_combined_revision(info->revision, &language) ? combined_languages[language] : NULL;
}

int oracles_rom_is_original(const OraclesRomInfo *info)
{
    return info && info->known
        && (info->revision == ORACLES_ROM_REVISION_AGES_US || info->revision == ORACLES_ROM_REVISION_SEASONS_US);
}
