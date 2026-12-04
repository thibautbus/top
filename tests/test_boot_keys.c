/* Keys held while the boot ROM shows its logo change nothing for a Game Boy Color game, on either core
 * (oracles_core_set_keys): SameBoy's free boot ROM would choose a palette with them and run the game in the Game Boy's
 * mode, which the Oracle games refuse.
 *
 * Without an argument, a synthetic cartridge whose program, once the boot ROM hands over, stores A and a marker in WRAM,
 * then reads the directions and the buttons over and over.  For each CGB flag of a Color game, each key and a few
 * combinations held from power on: the hand-over at the same frame, A as a Game Boy Color leaves it ($11), every frame of
 * the logo and the palettes the same as with no key, and the keys still held read by the game just after.  A Game Boy
 * game keeps the console's choice of a palette.  Keys set once, before a state of the logo is loaded, wait for the
 * hand-over again.  With `roms`: Ages and Seasons found by their SHA-1 in $ORACLES_ROM_DIR
 * (skipped, exit 77, without them), left, two combinations and every key held until the boot ROM hands over, then
 * released: the game in Color mode (hGameboyType) and every frame until it has started the same as with no key. */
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

enum { MAX_FRAMES = 400, AFTER = 5, ROM_FRAMES = 240 };

static const unsigned held[] = {
    ORACLES_KEY_LEFT, ORACLES_KEY_RIGHT, ORACLES_KEY_UP, ORACLES_KEY_DOWN, ORACLES_KEY_A, ORACLES_KEY_B,
    ORACLES_KEY_SELECT, ORACLES_KEY_START, ORACLES_KEY_LEFT | ORACLES_KEY_A, ORACLES_KEY_UP | ORACLES_KEY_B,
    ORACLES_KEY_DOWN | ORACLES_KEY_A | ORACLES_KEY_B, ORACLES_KEY_RIGHT | ORACLES_KEY_START, 0xffu,
};
#define HELD_COUNT (sizeof held / sizeof held[0])
static const unsigned game_held[] = { ORACLES_KEY_LEFT, ORACLES_KEY_UP | ORACLES_KEY_B, ORACLES_KEY_RIGHT | ORACLES_KEY_START, 0xffu };

/* At $150: ld ($c000),a; ld a,$5a; ld ($c001),a; then forever: ld a,$20; ldh ($00),a; ldh a,($00); ld ($c002),a;
 * ld a,$10; ldh ($00),a; ldh a,($00); ld ($c003),a; jr back. */
static const uint8_t program[] = {
    0xea, 0x00, 0xc0, 0x3e, 0x5a, 0xea, 0x01, 0xc0,
    0x3e, 0x20, 0xe0, 0x00, 0xf0, 0x00, 0xea, 0x02, 0xc0,
    0x3e, 0x10, 0xe0, 0x00, 0xf0, 0x00, 0xea, 0x03, 0xc0, 0x18, (uint8_t)-20,
};

static uint8_t synthetic[0x8000];

static void make_cartridge(uint8_t cgb_flag)
{
    memset(synthetic, 0, sizeof synthetic);
    synthetic[0x100] = 0x00; synthetic[0x101] = 0xc3; synthetic[0x102] = 0x50; synthetic[0x103] = 0x01;
    for (int i = 0x104; i < 0x134; i++) synthetic[i] = (uint8_t)(0x11u * (unsigned)(i & 7));
    memcpy(&synthetic[0x134], "BOOT KEYS", 9);
    synthetic[0x143] = cgb_flag;
    memcpy(&synthetic[0x150], program, sizeof program);
}

static uint64_t frame_hash(const OraclesCore *core)
{
    const uint32_t *pixels = oracles_core_pixels(core);
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < ORACLES_SCREEN_PIXELS; i++) h = (h ^ pixels[i]) * 1099511628211ull;
    return h;
}

/* The keys the program reads: opposite directions as both cores give them to a game reading the directions alone. */
static unsigned read_keys(unsigned keys)
{
    if (keys & ORACLES_KEY_RIGHT) keys &= ~(unsigned)ORACLES_KEY_LEFT;
    if (keys & ORACLES_KEY_UP) keys &= ~(unsigned)ORACLES_KEY_DOWN;
    return keys;
}

typedef struct boot_run {
    int handed_over;                /* the frame the cartridge's program started in, -1 if never */
    uint8_t a;                      /* A at the hand-over */
    unsigned keys_read;             /* the keys the program read AFTER frames later */
    uint8_t palettes[0x80];         /* the background and object palettes then */
    uint64_t frames[MAX_FRAMES];    /* each frame's image until the hand-over */
} boot_run;

static boot_run run;

/* Boots the synthetic cartridge on `kind`, `keys` held throughout. */
static void boot(OraclesCoreKind kind, unsigned keys)
{
    memset(&run, 0, sizeof run);
    run.handed_over = -1;
    OraclesCoreOptions options = { 0 };
    options.kind = kind;
    OraclesCore *core = oracles_core_create(synthetic, sizeof synthetic, &options);
    CHECK(core != NULL);
    if (!core) return;
    uint8_t *wram = oracles_core_memory(core, ORACLES_CORE_WRAM, NULL, NULL);
    for (int frame = 0; frame < MAX_FRAMES && (run.handed_over < 0 || frame <= run.handed_over + AFTER); frame++) {
        oracles_core_set_keys(core, keys);
        oracles_core_run_frame(core);
        if (run.handed_over < 0) run.frames[frame] = frame_hash(core);
        if (run.handed_over < 0 && wram[1] == 0x5a) { run.handed_over = frame; run.a = wram[0]; }
    }
    run.keys_read = (~wram[2] & 0x0fu) | (~wram[3] & 0x0fu) << 4;
    memcpy(run.palettes, oracles_core_memory(core, ORACLES_CORE_BG_PALETTES, NULL, NULL), 0x40);
    memcpy(run.palettes + 0x40, oracles_core_memory(core, ORACLES_CORE_OBJ_PALETTES, NULL, NULL), 0x40);
    oracles_core_destroy(core);
}

static void synthetic_boots(OraclesCoreKind kind, uint8_t cgb_flag)
{
    make_cartridge(cgb_flag);
    boot(kind, 0);
    static boot_run none;
    none = run;
    CHECK(none.handed_over >= 60 && none.a == 0x11 && none.keys_read == 0);
    printf("test_boot_keys: %s, CGB flag $%02x: the cartridge's program starts in frame %d\n",
           oracles_core_kind_version(kind), cgb_flag, none.handed_over);
    for (size_t k = 0; k < HELD_COUNT; k++) {
        if (!(cgb_flag & 0x80u) && held[k] != ORACLES_KEY_LEFT) continue;
        boot(kind, held[k]);
        const int same_logo = run.handed_over == none.handed_over && none.handed_over >= 0
                              && memcmp(run.frames, none.frames, sizeof run.frames) == 0;
        const int same_palettes = memcmp(run.palettes, none.palettes, sizeof run.palettes) == 0;
        if (cgb_flag & 0x80u) {
            if (run.a != 0x11 || !same_logo || !same_palettes || run.keys_read != read_keys(held[k]))
                fprintf(stderr, "FAIL %s, CGB flag $%02x, keys $%02x held: A $%02x, handed over in frame %d, logo %s, palettes %s, "
                        "keys read $%02x\n", oracles_core_kind_version(kind), cgb_flag, held[k], run.a, run.handed_over,
                        same_logo ? "same" : "changed", same_palettes ? "same" : "changed", run.keys_read);
            CHECK(run.a == 0x11);
            CHECK(same_logo);
            CHECK(same_palettes);
            CHECK(run.keys_read == read_keys(held[k]));
        } else if (held[k] == ORACLES_KEY_LEFT) {
            CHECK(run.a == 0x11 && run.handed_over >= 60);
            CHECK(!same_palettes);   /* a Game Boy game: the palette the console chooses for left */
        }
    }
}

/* Left held once and never set again (a caller may hold its keys so): kept from the boot ROM, given to the game; a state
 * of the logo loaded after the hand-over, the boot ROM again without them and the game with them. */
static void state_in_logo(OraclesCoreKind kind)
{
    make_cartridge(0xc0);
    synthetic[0x147] = 0x03; synthetic[0x149] = 0x02;   /* MBC1, 8 KiB of RAM: mGBA saves a state with the RAM */
    OraclesCoreOptions options = { 0 };
    options.kind = kind;
    options.no_video = 1;
    OraclesCore *core = oracles_core_create(synthetic, sizeof synthetic, &options);
    CHECK(core != NULL);
    if (!core) return;
    const size_t size = oracles_core_state_size(core);
    uint8_t *state = malloc(size);
    uint8_t *wram = oracles_core_memory(core, ORACLES_CORE_WRAM, NULL, NULL);
    CHECK(state != NULL);
    oracles_core_set_keys(core, ORACLES_KEY_LEFT);
    int saved = -1;
    for (int round = 0; round < 2 && state; round++) {
        if (round) {
            CHECK(saved == 10 && oracles_core_load_state(core, state, size) == 0);
            CHECK(wram[1] != 0x5a);
        }
        for (int frame = round ? saved : 0; frame < 300; frame++) {
            if (!round && frame == 10 && oracles_core_save_state(core, state, size) == 0) saved = frame;
            oracles_core_run_frame(core);
        }
        CHECK(wram[1] == 0x5a && wram[0] == 0x11);
        CHECK((~wram[2] & 0x0fu) == ORACLES_KEY_LEFT);
    }
    free(state);
    oracles_core_destroy(core);
}

/* ---- the games ------------------------------------------------------------------------------------------------- */

static uint8_t *find_rom(const char *dir, OraclesRomRevision revision, size_t *size)
{
    char error[128];
    uint8_t *found = NULL;
    DIR *listing = opendir(dir);
    struct dirent *entry;
    while (listing && !found && (entry = readdir(listing))) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || strcmp(entry->d_name + n - 4, ".gbc")) continue;
        char path[1024];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        uint8_t *data = oracles_rom_read_file(path, size, error, sizeof error);
        OraclesRomInfo info;
        if (data && oracles_rom_identify(data, *size, &info, error, sizeof error) == 0 && info.known && info.revision == revision)
            found = data;
        else free(data);
    }
    if (listing) closedir(listing);
    return found;
}

static uint64_t game_frames[ROM_FRAMES];

/* Boots the game on `kind`, `keys` held until frame `release`: its hGameboyType at the end, each frame's image kept. */
static uint8_t boot_game(const uint8_t *rom, size_t size, OraclesCoreKind kind, unsigned keys, int release)
{
    char error[128];
    OraclesRomInfo info;
    if (oracles_rom_identify(rom, size, &info, error, sizeof error) != 0) { failures++; return 0; }
    const OraclesCompatProfile *profile = oracles_compat_find(&info);
    OraclesCoreOptions options = { 0 };
    options.kind = kind;
    OraclesCore *core = oracles_core_create(rom, size, &options);
    CHECK(core && profile);
    if (!core || !profile) { oracles_core_destroy(core); return 0; }
    OraclesGuest *guest = oracles_guest_attach(core, profile);
    CHECK(guest != NULL);
    for (int frame = 0; frame < ROM_FRAMES; frame++) {
        oracles_core_set_keys(core, frame < release ? keys : 0);
        oracles_core_run_frame(core);
        game_frames[frame] = frame_hash(core);
    }
    const uint8_t type = guest ? oracles_guest_read8(guest, oracles_compat_guest_tables(profile)->gameboy_type) : 0;
    oracles_guest_detach(guest);
    oracles_core_destroy(core);
    return type;
}

static int games(void)
{
    const char *dir = getenv("ORACLES_ROM_DIR");
    if (!dir || !*dir) { puts("test_boot_keys roms: skipped (ORACLES_ROM_DIR is not set)"); return 77; }
    static const OraclesRomRevision revisions[] = { ORACLES_ROM_REVISION_AGES_US, ORACLES_ROM_REVISION_SEASONS_US };
    static const OraclesCoreKind kinds[] = { ORACLES_CORE_SAMEBOY, ORACLES_CORE_MGBA };
    static uint64_t none[ROM_FRAMES];
    int found = 0;
    for (size_t r = 0; r < sizeof revisions / sizeof revisions[0]; r++) {
        size_t size = 0;
        uint8_t *rom = find_rom(dir, revisions[r], &size);
        if (!rom) continue;
        found++;
        for (size_t c = 0; c < sizeof kinds / sizeof kinds[0]; c++) {
            make_cartridge(0xc0);
            boot(kinds[c], 0);
            const int release = run.handed_over;   /* the frame the boot ROM hands over in */
            CHECK(release >= 60);
            const uint8_t type = boot_game(rom, size, kinds[c], 0, 0);
            memcpy(none, game_frames, sizeof none);
            CHECK(type == 0x01);
            for (size_t k = 0; k < sizeof game_held / sizeof game_held[0]; k++) {
                const uint8_t held_type = boot_game(rom, size, kinds[c], game_held[k], release);
                const int same = memcmp(game_frames, none, sizeof none) == 0;
                printf("test_boot_keys roms: %s, %s, keys $%02x held until frame %d: hGameboyType $%02x, frames %s\n",
                       r ? "Seasons" : "Ages", oracles_core_kind_version(kinds[c]), game_held[k], release, held_type,
                       same ? "the same" : "changed");
                CHECK(held_type == 0x01);
                CHECK(same);
            }
        }
        free(rom);
    }
    if (!found) { puts("test_boot_keys roms: skipped (no Ages or Seasons US ROM in ORACLES_ROM_DIR)"); return 77; }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "roms")) {
        const int result = games();
        if (result == 77) return 77;
    } else {
        static const OraclesCoreKind kinds[] = { ORACLES_CORE_SAMEBOY, ORACLES_CORE_MGBA };
        for (size_t c = 0; c < sizeof kinds / sizeof kinds[0]; c++) {
            synthetic_boots(kinds[c], 0xc0);   /* Game Boy Color only, as the Oracle games and their fan games */
            synthetic_boots(kinds[c], 0x80);   /* enhanced for it, playable on a Game Boy */
            synthetic_boots(kinds[c], 0x00);   /* a Game Boy game */
            state_in_logo(kinds[c]);
        }
    }
    if (failures) { fprintf(stderr, "test_boot_keys: %d failure(s)\n", failures); return 1; }
    puts("test_boot_keys: ok");
    return 0;
}
