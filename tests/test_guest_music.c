/* The songs of the game's sound driver as the guest reads them (guest_music.c), on the user's ROMs and on both cores: Ages
 * and Seasons found by their SHA-1 in $ORACLES_ROM_DIR (skipped, exit 77, without them), from power on through the title
 * screen, Start pressed there, to the file screen.  Beside the same game without it: every frame's WRAM and HRAM the same;
 * with every song replaced, silence wherever no effect sounds, and the effects heard; the song a loaded state plays read
 * from the driver; the game's music back at once when nothing is replaced. */
#include "core.h"
#include "guest.h"
#include "guest_tables.h"
#include "profile.h"
#include "rom.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

enum { RATE = 48000, FRAMES = 3000, SETTLED = 20, QUIET = 400, LOUD = 1500 };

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

/* The next frame's distance between its lowest and highest sample: none for silence, whatever its level. */
static int run_range(OraclesCore *core, unsigned keys)
{
    static int16_t samples[2 * RATE];
    oracles_core_set_keys(core, keys);
    oracles_core_run_frame(core);
    const size_t count = oracles_core_take_audio(core, samples, sizeof samples / sizeof *samples);
    int low = 0, high = 0;
    for (size_t i = 0; i < count; i += 2) {
        if (!i || samples[i] < low) low = samples[i];
        if (!i || samples[i] > high) high = samples[i];
    }
    return high - low;
}

static int same_state(OraclesCore *a, OraclesCore *b)
{
    static const OraclesCoreRegion regions[] = { ORACLES_CORE_WRAM, ORACLES_CORE_HRAM };
    for (unsigned i = 0; i < 2u; i++) {
        size_t size = 0;
        const uint8_t *x = oracles_core_memory(a, regions[i], &size, NULL), *y = oracles_core_memory(b, regions[i], NULL, NULL);
        if (!x || !y || memcmp(x, y, size)) return 0;
    }
    return 1;
}

static void follow(const uint8_t *rom, size_t size, OraclesCoreKind kind, const char *game)
{
    char error[128];
    OraclesRomInfo info;
    CHECK(oracles_rom_identify(rom, size, &info, error, sizeof error) == 0);
    const OraclesCompatProfile *profile = oracles_compat_find(&info);
    const OraclesGuestTables *tables = oracles_compat_guest_tables(profile);
    const OraclesCoreOptions options = { RATE, 0, kind, 0 };
    OraclesCore *plain = oracles_core_create(rom, size, &options), *replaced = oracles_core_create(rom, size, &options);
    OraclesGuest *guest = replaced ? oracles_guest_attach(replaced, profile) : NULL;
    CHECK(plain && guest);
    if (!plain || !guest) return;
    static uint8_t songs[256];
    memset(songs, 1, sizeof songs);
    CHECK(oracles_guest_arm_music(guest) == 0);
    oracles_guest_replace_songs(guest, songs);

    unsigned differ = 0, music_frames = 0, quiet = 0, leaks = 0, effects = 0, effects_heard = 0, seen = 0, since_effect = 0, since_song = 0;
    uint8_t heard[256] = { 0 }, last = 0;
    OraclesGuestMusic music;
    for (unsigned frame = 0; frame < FRAMES; frame++) {
        const unsigned keys = frame > 1200 && frame % 240u < 6u ? ORACLES_KEY_START : 0u;
        const int with = run_range(plain, keys), without = run_range(replaced, keys);
        if (!same_state(plain, replaced)) differ++;
        oracles_guest_music(guest, &music);
        const uint8_t *channels = oracles_guest_ptr(guest, tables->channels_enabled, 8);
        const int effect = channels[2] || channels[3] || channels[5] || channels[7];
        since_effect = effect ? 0u : since_effect + 1u;
        since_song = music.song && music.song == last ? since_song + 1u : 0u;
        last = music.song;
        if (music.song && !heard[music.song]) { heard[music.song] = 1; seen++; printf("  %s, core %d, frame %u: %s\n", game, (int)kind, frame, tables->sound_names[music.song]); }
        if (effect) { effects++; if (without > QUIET) effects_heard++; }
        if (!music.playing || since_song < SETTLED || since_effect < SETTLED) continue;
        if (with > LOUD) music_frames++;
        if (without <= QUIET) quiet++; else leaks++;
    }
    printf("  %s, core %d: %u songs, music heard in %u frames of the game's, %u quiet and %u not with it replaced; an effect heard in %u of %u\n",
           game, (int)kind, seen, music_frames, quiet, leaks, effects_heard, effects);
    CHECK(differ == 0);
    CHECK(seen >= 2 && music_frames > 300 && leaks == 0);
    CHECK(effects > 0 && effects_heard > 0);

    /* A state loaded in a game that never saw its song start. */
    oracles_guest_music(guest, &music);
    CHECK(music.song != 0 && music.playing);
    const size_t state_size = oracles_core_state_size(replaced);
    uint8_t *state = malloc(state_size);
    CHECK(state && oracles_core_save_state(replaced, state, state_size) == 0);
    OraclesCore *loaded = oracles_core_create(rom, size, &options);
    OraclesGuest *late = loaded ? oracles_guest_attach(loaded, profile) : NULL;
    CHECK(late && oracles_guest_arm_music(late) == 0);
    if (late && state) {
        OraclesGuestMusic read;
        for (unsigned i = 0; i < 100u; i++) run_range(loaded, 0);
        CHECK(oracles_core_load_state(loaded, state, state_size) == 0);
        oracles_guest_reset_execution_state(late);
        for (unsigned i = 0; i < 3u; i++) run_range(loaded, 0);
        oracles_guest_music(late, &read);
        CHECK(read.song == music.song);
    }
    /* The game's music again. */
    oracles_guest_replace_songs(guest, NULL);
    int loudest = 0;
    for (unsigned i = 0; i < 120u; i++) { const int range = run_range(replaced, 0); if (range > loudest) loudest = range; }
    CHECK(loudest > LOUD);
    free(state);
    oracles_guest_detach(guest);
    if (late) oracles_guest_detach(late);
    oracles_core_destroy(plain);
    oracles_core_destroy(replaced);
    if (loaded) oracles_core_destroy(loaded);
}

int main(void)
{
    const char *dir = getenv("ORACLES_ROM_DIR");
    if (!dir || !*dir) { puts("test_guest_music: skipped (ORACLES_ROM_DIR is not set)"); return 77; }
    static const OraclesRomRevision revisions[] = { ORACLES_ROM_REVISION_AGES_US, ORACLES_ROM_REVISION_SEASONS_US };
    int found = 0;
    for (unsigned r = 0; r < 2u; r++) {
        size_t size = 0;
        uint8_t *rom = find_rom(dir, revisions[r], &size);
        if (!rom) continue;
        found++;
        follow(rom, size, ORACLES_CORE_SAMEBOY, r ? "Seasons" : "Ages");
        follow(rom, size, ORACLES_CORE_MGBA, r ? "Seasons" : "Ages");
        free(rom);
    }
    if (!found) { puts("test_guest_music: skipped (no Ages or Seasons US ROM in ORACLES_ROM_DIR)"); return 77; }
    if (failures) { fprintf(stderr, "test_guest_music: %d failure(s)\n", failures); return 1; }
    puts("test_guest_music: ok");
    return 0;
}
