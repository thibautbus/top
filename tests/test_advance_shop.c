/* The Advance Shop (guest.h): begin's write of hGameboyType answered $fe.
 *
 * Without an argument: the value given for each value the game writes, and begin's write found from the entry in
 * synthetic images, the US games' begin and Oracles Combined's, and refused where the entry is not `nop / jp`, the
 * write is missing, or there twice.  With `roms`: the user's ROMs found by their SHA-1 in $ORACLES_ROM_DIR (skipped,
 * exit 77, without any), Ages and Seasons, and Oracles Combined made of the two European ROMs and a patch of its 1.6
 * there, booted on both cores: $fe in hGameboyType with the option on, written once; $01 with it off, or armed then
 * turned off before the power on, nothing written; a fan game's profile refuses it.  In Ages and Seasons, the room's
 * own code that opens the shop's door, found by its bytes (the one such routine of bank 4) and called from a few
 * instructions written in WRAM (`di / ld a,4 / ld ($2000),a / call <routine> / jr $`), the door's tile cleared first:
 * it writes the door's tile with $fe and leaves it as it was with $01. */
#include "bps.h"
#include "core.h"
#include "guest.h"
#include "profile.h"
#include "rom.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

static const uint8_t us_begin[] = { 0x00, 0xf3, 0xfe, 0x11, 0x3e, 0x00, 0x20, 0x07, 0x3c, 0xcb, 0x40, 0x28, 0x02, 0x3e, 0xff, 0xe0, 0x96, 0x3e, 0x37, 0xe0, 0x94 };
static const uint8_t combined_begin[] = { 0x00, 0xf3, 0xfe, 0x11, 0x3e, 0x00, 0x20, 0x13, 0x3c, 0xcb, 0x40, 0x28, 0x04, 0x3e, 0xff, 0x18, 0x0a, 0xfa, 0xf9,
                                          0x3f, 0xb7, 0x3e, 0x01, 0x28, 0x02, 0x3e, 0xfe, 0xe0, 0x96, 0x3e, 0x37, 0xe0, 0x94 };

static void image_with(uint8_t *rom, const uint8_t *begin, size_t length)
{
    memset(rom, 0, 0x8000u);
    rom[0x100] = 0x00; rom[0x101] = 0xc3; rom[0x102] = 0x50; rom[0x103] = 0x01;
    memcpy(rom + 0x150, begin, length);
}

static void pure(void)
{
    CHECK(oracles_guest_advance_shop_value(0x01) == 0xfe && oracles_guest_advance_shop_value(0xff) == 0xfe);
    CHECK(oracles_guest_advance_shop_value(0x00) == 0x00 && oracles_guest_advance_shop_value(0xfe) == 0xfe);
    const OraclesCompatProfile *ages = NULL, *seasons = NULL;
    OraclesRomInfo info = { 0 };
    info.known = 1;
    info.revision = ORACLES_ROM_REVISION_AGES_US; info.game = ORACLES_GAME_AGES;
    ages = oracles_compat_find(&info);
    info.revision = ORACLES_ROM_REVISION_SEASONS_US; info.game = ORACLES_GAME_SEASONS;
    seasons = oracles_compat_find(&info);
    CHECK(ages && seasons && oracles_compat_advance_shop(ages) && oracles_compat_advance_shop(seasons));
    if (!ages) return;
    const OraclesGuestTables *t = oracles_compat_guest_tables(ages);
    uint8_t *rom = malloc(0x8000u);
    if (!rom) { failures++; return; }
    image_with(rom, us_begin, sizeof us_begin);
    CHECK(oracles_guest_find_gameboy_type_write(t, rom, 0x8000u) == 0x15fu);
    image_with(rom, combined_begin, sizeof combined_begin);
    CHECK(oracles_guest_find_gameboy_type_write(t, rom, 0x8000u) == 0x16bu);
    image_with(rom, us_begin, sizeof us_begin);
    rom[0x100] = 0xc3;   /* no `nop` before the jump */
    CHECK(oracles_guest_find_gameboy_type_write(t, rom, 0x8000u) == 0);
    image_with(rom, us_begin, sizeof us_begin);
    rom[0x15f] = 0xea;   /* ld (nn),a: no ldh */
    CHECK(oracles_guest_find_gameboy_type_write(t, rom, 0x8000u) == 0);
    image_with(rom, us_begin, sizeof us_begin);
    rom[0x170] = 0xe0; rom[0x171] = 0x96;   /* written twice */
    CHECK(oracles_guest_find_gameboy_type_write(t, rom, 0x8000u) == 0);
    image_with(rom, us_begin, sizeof us_begin);
    CHECK(oracles_guest_find_gameboy_type_write(t, rom, 0x100u) == 0 && oracles_guest_find_gameboy_type_write(t, NULL, 0x8000u) == 0);
    free(rom);
}

typedef struct rom_file { uint8_t *data; size_t size; } rom_file;

static int identified(const uint8_t *data, size_t size, OraclesRomRevision revision)
{
    char error[128];
    OraclesRomInfo info;
    return data && oracles_rom_identify(data, size, &info, error, sizeof error) == 0 && info.known && info.revision == revision;
}

static int combined(const uint8_t *data, size_t size, OraclesRomRevision release)
{
    char error[128];
    OraclesRomInfo info;
    return data && oracles_rom_identify(data, size, &info, error, sizeof error) == 0 && info.known && oracles_rom_combined_revision(info.revision, NULL)
           && !strcmp(oracles_rom_combined_version(info.revision), oracles_rom_combined_version(release));
}

/* A .gbc of `revision` in `dir`; or with `base` and `joined`, a .bps applied to the two joined that makes Oracles
 * Combined in the release of `revision`, whatever its language; or with `base` alone, a .bps applied to it that makes
 * `revision`.  Empty when there is none. */
static rom_file find(const char *dir, OraclesRomRevision revision, const rom_file *base, const rom_file *joined)
{
    rom_file found = { NULL, 0 };
    char error[128];
    size_t joined_size = 0;
    uint8_t *pair = base && joined ? oracles_bps_join(base->data, base->size, joined->data, joined->size, &joined_size, error, sizeof error) : NULL;
    DIR *listing = opendir(dir);
    struct dirent *entry;
    while (listing && !found.data && (entry = readdir(listing))) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || strcmp(entry->d_name + n - 4, base ? ".bps" : ".gbc")) continue;
        char path[1024];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        size_t size = 0, patched = 0;
        uint8_t *data = oracles_rom_read_file(path, &size, error, sizeof error);
        if (base && data) {
            uint8_t *image = pair ? oracles_bps_apply(pair, joined_size, data, size, &patched, error, sizeof error)
                                  : oracles_bps_apply(base->data, base->size, data, size, &patched, error, sizeof error);
            free(data);
            data = image;
            size = patched;
        }
        if (joined ? combined(data, size, revision) : identified(data, size, revision)) found = (rom_file){ data, size };
        else free(data);
    }
    if (listing) closedir(listing);
    free(pair);
    return found;
}

/* The shop's door: `ldh a,(<hGameboyType) / rlca / ret nc / ld hl,wRoomLayout+n / ld (hl),<tile> / ret`, the one such
 * routine of bank 4 (Ages' tileReplacement_group1Map58, Seasons' tileReplacement_group0Mapc5); 0 for none or several. */
static uint16_t door_routine(const rom_file *rom, uint8_t gameboy_type)
{
    const size_t start = 4u * 0x4000u;
    uint16_t found = 0;
    unsigned count = 0;
    for (size_t i = start; rom->size >= start + 0x4000u && i + 10u <= start + 0x4000u; i++) {
        const uint8_t *p = rom->data + i;
        if (p[0] == 0xf0 && p[1] == gameboy_type && p[2] == 0x07 && p[3] == 0xd0 && p[4] == 0x21 && p[7] == 0x36 && p[9] == 0xc9) {
            found = (uint16_t)(0x4000u + (i - start));
            count++;
        }
    }
    return count == 1u ? found : 0;
}

/* Runs the door's routine at once from WRAM, interrupts off, the game left stuck after: 1 when it wrote the door, 0
 * when it left the layout as it was. */
static int door_opened(const rom_file *rom, OraclesCore *core, OraclesGuest *guest, const OraclesGuestTables *t, uint16_t routine)
{
    const uint8_t *code = rom->data + 4u * 0x4000u + (routine - 0x4000u);
    const uint16_t door = (uint16_t)(code[5] | code[6] << 8);
    CHECK(door >= t->room_layout.addr && door < t->room_layout.addr + 0xb0u && door >= 0xc000u && door < 0xd000u);
    if (door < 0xc000u || door >= 0xd000u) return -1;
    uint8_t *wram = oracles_guest_wram_writable(guest, 0);
    static const uint16_t at = 0xc800u;
    const uint8_t call[] = { 0xf3, 0x3e, 0x04, 0xea, 0x00, 0x20, 0xcd, (uint8_t)routine, (uint8_t)(routine >> 8), 0x18, 0xfe };
    wram[door - 0xc000u] = 0x00;
    memcpy(wram + (at - 0xc000u), call, sizeof call);
    OraclesCoreRegisters r = oracles_core_registers(core);
    r.pc = at;
    oracles_core_set_registers(core, &r);
    oracles_core_run_frame(core);
    const uint8_t tile = wram[door - 0xc000u];
    CHECK(tile == 0x00 || tile == code[8]);
    return tile == code[8];
}

/* Boots `rom` on `kind` with the option `on` (-1: armed, then turned off before the power on; 0: never asked): the
 * byte begin left, and what the guest wrote; with `door`, whether the shop's door then opens (-1 when not run). */
static uint8_t boot(const rom_file *rom, OraclesCoreKind kind, int on, unsigned *writes, int *refused, int *door)
{
    char error[128];
    OraclesRomInfo info;
    *writes = 0;
    *refused = 0;
    if (door) *door = -1;
    if (oracles_rom_identify(rom->data, rom->size, &info, error, sizeof error) != 0) { failures++; return 0; }
    const OraclesCompatProfile *profile = oracles_compat_find(&info);
    OraclesCoreOptions options = { 0 };
    options.no_video = 1;
    options.kind = kind;
    OraclesCore *core = oracles_core_create(rom->data, rom->size, &options);
    CHECK(core && profile);
    if (!core || !profile) { oracles_core_destroy(core); return 0; }
    OraclesGuest *guest = oracles_guest_attach(core, profile);
    CHECK(guest != NULL);
    if (on) *refused = oracles_guest_set_advance_shop(guest, 1) != 0;
    if (on < 0) CHECK(oracles_guest_set_advance_shop(guest, 0) == 0 && !oracles_guest_advance_shop(guest));
    for (int f = 0; f < 300; f++) oracles_core_run_frame(core);
    const uint8_t value = oracles_guest_read8(guest, oracles_compat_guest_tables(profile)->gameboy_type);
    *writes = oracles_guest_advance_shop_writes(guest);
    if (door) {
        const OraclesGuestTables *t = oracles_compat_guest_tables(profile);
        const uint16_t routine = door_routine(rom, (uint8_t)t->gameboy_type.addr);
        CHECK(routine != 0);
        if (routine) *door = door_opened(rom, core, guest, t, routine);
    }
    oracles_guest_detach(guest);
    oracles_core_destroy(core);
    return value;
}

/* `door`: the game's own door routine run after each boot (Ages and Seasons; Oracles Combined's halves are not in
 * bank 4 alone). */
static void check_rom(const char *name, const rom_file *rom, int door)
{
    for (int k = 0; k < 2; k++) {
        const OraclesCoreKind kind = k ? ORACLES_CORE_MGBA : ORACLES_CORE_SAMEBOY;
        unsigned writes = 0;
        int refused = 0, open = -1, closed = -1, armed_off = -1;
        CHECK(boot(rom, kind, 1, &writes, &refused, door ? &open : NULL) == 0xfe && writes == 1u && !refused);
        CHECK(boot(rom, kind, 0, &writes, &refused, door ? &closed : NULL) == 0x01 && writes == 0u);
        CHECK(boot(rom, kind, -1, &writes, &refused, door ? &armed_off : NULL) == 0x01 && writes == 0u && !refused);
        if (door) CHECK(open == 1 && closed == 0 && armed_off == 0);
        printf("advance-shop-roms: %s on %s: $fe with the option on, $01 without%s\n", name, k ? "mGBA" : "SameBoy",
               door ? "; the shop's door opens with $fe, stays closed with $01" : "");
    }
}

static int roms(void)
{
    const char *dir = getenv("ORACLES_ROM_DIR");
    if (!dir || !*dir) { printf("advance-shop-roms: ORACLES_ROM_DIR is not set: skipped\n"); return 77; }
    unsigned checked = 0;
    rom_file ages = find(dir, ORACLES_ROM_REVISION_AGES_US, NULL, NULL), seasons = find(dir, ORACLES_ROM_REVISION_SEASONS_US, NULL, NULL);
    if (ages.data) { check_rom("Oracle of Ages", &ages, 1); checked++; }
    if (seasons.data) { check_rom("Oracle of Seasons", &seasons, 1); checked++; }
    rom_file ages_eu = find(dir, ORACLES_ROM_REVISION_AGES_EU, NULL, NULL), seasons_eu = find(dir, ORACLES_ROM_REVISION_SEASONS_EU, NULL, NULL);
    const struct { OraclesRomRevision release; const char *name; } releases[] = {
        { ORACLES_ROM_REVISION_COMBINED_1_6_EN, "Oracles Combined 1.6" }, { ORACLES_ROM_REVISION_COMBINED_1_5_EN, "Oracles Combined 1.5" } };
    for (size_t r = 0; r < sizeof releases / sizeof releases[0]; r++) {
        rom_file both = ages_eu.data && seasons_eu.data ? find(dir, releases[r].release, &ages_eu, &seasons_eu) : (rom_file){ NULL, 0 };
        if (both.data) { check_rom(releases[r].name, &both, 0); checked++; }
        else printf("advance-shop-roms: no %s (the European ROMs and a patch of its) in %s: not checked\n", releases[r].name, dir);
        free(both.data);
    }
    rom_file moonrise = ages.data ? find(dir, ORACLES_ROM_REVISION_MOONRISE_1_0_6, &ages, NULL) : (rom_file){ NULL, 0 };
    if (moonrise.data) {
        unsigned writes = 0;
        int refused = 0;
        CHECK(boot(&moonrise, ORACLES_CORE_SAMEBOY, 1, &writes, &refused, NULL) == 0x01 && writes == 0u && refused);
        printf("advance-shop-roms: Moonrise Regalia refuses it\n");
    }
    free(ages.data); free(seasons.data); free(ages_eu.data); free(seasons_eu.data); free(moonrise.data);
    if (!failures && !checked) { printf("advance-shop-roms: no game in %s: skipped\n", dir); return 77; }
    return 0;
}

int main(int argc, char **argv)
{
    int status = 0;
    if (argc > 1 && !strcmp(argv[1], "roms")) status = roms();
    else pure();
    if (failures) fprintf(stderr, "%d failure(s)\n", failures);
    return failures ? 1 : status;
}
