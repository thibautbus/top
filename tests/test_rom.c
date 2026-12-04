/* ROM identification and SHA-1, without any ROM. */
#include "rom.h"
#include "sha1.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

static void write_header(uint8_t *rom, const char *title)
{
    memset(rom + 0x134, 0, 16);
    memcpy(rom + 0x134, title, strlen(title));
    rom[0x143] = 0xc0;
    rom[0x147] = 0x1b;
    rom[0x148] = 0x05;
    rom[0x149] = 0x02;
}

int main(void)
{
    char hex[41];
    oracles_sha1_hex((const uint8_t *)"", 0, hex);
    CHECK(strcmp(hex, "da39a3ee5e6b4b0d3255bfef95601890afd80709") == 0);
    oracles_sha1_hex((const uint8_t *)"abc", 3, hex);
    CHECK(strcmp(hex, "a9993e364706816aba3e25717850c26c9cd0d89d") == 0);
    oracles_sha1_hex((const uint8_t *)"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, hex);
    CHECK(strcmp(hex, "84983e441c3bd26ebaae4aa1f95129e5e54670f1") == 0);

    const size_t size = 1024u * 1024u;
    uint8_t *rom = calloc(size, 1);
    OraclesRomInfo info;
    char error[128];

    write_header(rom, "ZELDA NAYRU");
    CHECK(oracles_rom_identify(rom, size, &info, error, sizeof error) == 0);
    CHECK(info.game == ORACLES_GAME_AGES);
    CHECK(info.known == 0);
    CHECK(info.revision == ORACLES_ROM_REVISION_UNKNOWN);
    CHECK(strcmp(info.title, "ZELDA NAYRU") == 0);

    write_header(rom, "ZELDA DIN");
    CHECK(oracles_rom_identify(rom, size, &info, error, sizeof error) == 0);
    CHECK(info.game == ORACLES_GAME_SEASONS);
    CHECK(info.revision == ORACLES_ROM_REVISION_UNKNOWN);

    write_header(rom, "ZELDA DIN");
    CHECK(oracles_rom_identify(rom, size - 1, &info, error, sizeof error) == -1); /* not a power of two */
    CHECK(oracles_rom_identify(rom, size / 2, &info, error, sizeof error) == -1); /* too small */

    write_header(rom, "TETRIS");
    CHECK(oracles_rom_identify(rom, size, &info, error, sizeof error) == -1);

    write_header(rom, "ZELDA NAYRU");
    rom[0x147] = 0x03; /* MBC1 */
    CHECK(oracles_rom_identify(rom, size, &info, error, sizeof error) == -1);

    CHECK(oracles_rom_identify(rom, 0x100, &info, error, sizeof error) == -1);

    /* Both games in one image, whatever built it: an Ages ROM the port does not know, Faithful. */
    write_header(rom, "ZELDA CROSS");
    CHECK(oracles_rom_identify(rom, size, &info, error, sizeof error) == 0);
    CHECK(info.game == ORACLES_GAME_AGES);
    CHECK(info.known == 0);
    CHECK(oracles_rom_is_combined(&info));
    CHECK(oracles_rom_combined_language(&info) == NULL);
    CHECK(!oracles_rom_is_original(&info));
    write_header(rom, "ZELDA NAYRU");
    CHECK(oracles_rom_identify(rom, size, &info, error, sizeof error) == 0);
    CHECK(!oracles_rom_is_combined(&info));
    write_header(rom, "ZELDA CROSS");
    rom[0x147] = 0x03;
    CHECK(oracles_rom_identify(rom, size, &info, error, sizeof error) == -1);

    /* The release's five images, by their SHA-1: recognised, each its language, no profile of their own. */
    static const struct { const char *sha1; const char *language; } releases[] = {
        { "7b5289ed5b1f02d3743152b47eecec86e72b37d6", "English" }, { "5fde9b85387f2f349fc50955de71d42daed30a6e", "French" },
        { "26743dfcccf75e7777f6c09a2ac21f4c685f755b", "German" }, { "5875cee249861c08a49695e9bd7f3c58c51274e1", "Spanish" },
        { "7c1ac9752a9441143b9c0f82e037f9f8cc29ce9e", "Italian" } };
    for (size_t i = 0; i < sizeof releases / sizeof releases[0]; i++) {
        OraclesRomInfo known = { 0 };
        CHECK(oracles_rom_known(releases[i].sha1, &known) == 0);
        CHECK(known.game == ORACLES_GAME_AGES && known.known);
        CHECK(known.revision == ORACLES_ROM_REVISION_COMBINED_1_6_EN + (OraclesRomRevision)i);
        CHECK(oracles_rom_is_combined(&known));
        CHECK(oracles_rom_combined_language(&known) && strcmp(oracles_rom_combined_language(&known), releases[i].language) == 0);
        CHECK(!oracles_rom_is_original(&known));
    }
    /* Release 1.5's five images: not recognised, an image of both games as any other version, named as that release and by
     * their language. */
    static const char *const older[] = { "9158458fe61ccba2ed35d4ce7e567865a2accd4a", "1406167e50fb4c023c07c4577dd4aee26bda9c75",
                                         "55df7c3449b7b6b8d9eddc4676f82dbe37d85b91", "8ef71e0daadc15939fd4db89bf92a9ab28f89ab9",
                                         "679d616ef28c9f6608b85efade8536ba1f42d5c7" };
    static const char *const older_languages[] = { "English", "French", "German", "Spanish", "Italian" };
    for (size_t i = 0; i < sizeof older / sizeof older[0]; i++) {
        OraclesRomInfo former = { 0 };
        CHECK(oracles_rom_known(older[i], &former) == -1 && !former.known && former.revision == ORACLES_ROM_REVISION_UNKNOWN);
        /* As oracles_rom_identify leaves it: its header's game and title, its SHA-1. */
        former.game = ORACLES_GAME_AGES;
        memcpy(former.title, "ZELDA CROSS", 12);
        snprintf(former.sha1, sizeof former.sha1, "%s", older[i]);
        CHECK(oracles_rom_combined_older(&former) && strcmp(oracles_rom_combined_older(&former), "1.5") == 0);
        CHECK(oracles_rom_combined_older_language(&former) && strcmp(oracles_rom_combined_older_language(&former), older_languages[i]) == 0);
        CHECK(oracles_rom_is_combined(&former) && oracles_rom_combined_language(&former) == NULL && !oracles_rom_is_original(&former));
    }
    /* No other image is: a recognised one, the release's included, nor another image of both games. */
    OraclesRomInfo current = { 0 };
    CHECK(oracles_rom_known("7b5289ed5b1f02d3743152b47eecec86e72b37d6", &current) == 0);
    snprintf(current.sha1, sizeof current.sha1, "%s", "7b5289ed5b1f02d3743152b47eecec86e72b37d6");
    CHECK(oracles_rom_combined_older(&current) == NULL && oracles_rom_combined_older_language(&current) == NULL);
    write_header(rom, "ZELDA CROSS");
    CHECK(oracles_rom_identify(rom, size, &info, error, sizeof error) == 0 && oracles_rom_combined_older(&info) == NULL);
    CHECK(oracles_rom_combined_older(NULL) == NULL);
    OraclesRomInfo other = { 0 };
    CHECK(oracles_rom_known("880374fb978b18af4aa529e2e32f7ffb4d7dd2f4", &other) == 0);
    CHECK(!oracles_rom_is_combined(&other) && oracles_rom_combined_language(&other) == NULL && oracles_rom_combined_older(&other) == NULL);

    free(rom);
    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("test_rom: ok\n");
    return 0;
}
