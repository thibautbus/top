/* The clean sound, without any ROM: a synthetic cartridge whose program writes the sound registers the test leaves in
 * HRAM (a count at $ff80, then register and value pairs from $ff82), at the start of the next frame.  Two SameBoy cores
 * run the same writes, one clean (the default), one with the console's sound.  Channel 1 plays a note at volume 1, its
 * DAC turned off for a frame (NR12 = $01), then the note again (NR12 = $19, NR14 = $87), as the game ends a text: the
 * console's DAC jumps by thousands in that gap, the clean mix stays within the note.  Their states stay equal byte for
 * byte; a program on the wave channel alone sounds the same in both, but for the pop the console makes when a note
 * starts again.  With no note heard, the console pops by thousands where the clean mix stays silent: a square's DAC
 * turned on, its channel stopped, then NR51 and NR50 changed around it; the wave's DAC turned on again after its last
 * sample, $0, $1 or $F; the sound turned off and on (NR52) before it.  A waveform rewritten while the wave plays, its DAC
 * off for a moment, sounds as the console's, with no click of its own.  Switched from the console's sound to the clean
 * one in the middle of a game, a square note decayed to volume 0 with its DAC on, the clean mix then sounds as one clean
 * from the start when that DAC is turned off.  mGBA has no such choice and is left alone. */
#include "core.h"
#include "core_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

enum { RATE = 48000, PROGRAM_FROM = 300, MAX_WRITES = 40 };

typedef struct { uint8_t reg, value; } SoundWrite;

static int16_t samples[ORACLES_CORE_AUDIO_FRAMES * 2];

/* The writes, for the program to make at the start of the next frame. */
static void post(OraclesCore *core, const SoundWrite *writes, unsigned count)
{
    size_t size = 0;
    uint8_t *hram = oracles_core_memory(core, ORACLES_CORE_HRAM, &size, NULL);
    CHECK(hram != NULL && size >= 2u + 2u * MAX_WRITES && count && count <= MAX_WRITES);
    if (!hram || size < 2u + 2u * MAX_WRITES || !count || count > MAX_WRITES) return;
    for (unsigned i = 0; i < count; i++) {
        hram[2 + 2 * i] = writes[i].reg;
        hram[3 + 2 * i] = writes[i].value;
    }
    hram[0] = (uint8_t)count;
}

/* Runs `frames` frames, then takes their audio into `out` (when given, `capacity` values): its loudest sample. */
static int run_peak(OraclesCore *core, unsigned frames, int16_t *out, size_t capacity, size_t *taken)
{
    for (unsigned i = 0; i < frames; i++) oracles_core_run_frame(core);
    const size_t count = oracles_core_take_audio(core, samples, sizeof samples / sizeof *samples);
    if (out) {
        CHECK(*taken + count <= capacity);
        if (*taken + count <= capacity) memcpy(out + *taken, samples, count * sizeof *samples);
        *taken += count;
    }
    int peak = 0;
    for (size_t i = 0; i < count; i++) {
        const int v = samples[i] < 0 ? -samples[i] : samples[i];
        if (v > peak) peak = v;
    }
    return peak;
}

/* Two cores of `kind` run alike to the program's loop, the first as created (clean), the second told the console's
 * sound; then the first's state loaded into both, for the clock SameBoy's states keep from
 * the time of their creation. */
static int create_pair(OraclesCoreKind kind, const uint8_t *rom, size_t size, OraclesCore *pair[2])
{
    const OraclesCoreOptions options = { RATE, 0, kind, 0 };
    pair[0] = oracles_core_create(rom, size, &options);
    pair[1] = oracles_core_create(rom, size, &options);
    CHECK(pair[0] != NULL && pair[1] != NULL);
    if (!pair[0] || !pair[1]) return 0;
    const int expected = kind == ORACLES_CORE_MGBA ? -1 : 0;
    CHECK(oracles_core_set_clean_sound(pair[1], 0) == expected);
    for (unsigned i = 0; i < PROGRAM_FROM; i++) { oracles_core_run_frame(pair[0]); oracles_core_run_frame(pair[1]); }
    const size_t state_size = oracles_core_state_size(pair[0]);
    uint8_t *state = malloc(state_size);
    int loaded = state && oracles_core_save_state(pair[0], state, state_size) == 0;
    for (unsigned i = 0; i < 2 && loaded; i++) loaded = oracles_core_load_state(pair[i], state, state_size) == 0;
    free(state);
    CHECK(loaded);
    for (unsigned i = 0; i < 2; i++) oracles_core_take_audio(pair[i], samples, sizeof samples / sizeof *samples);
    return loaded;
}

static int states_equal(OraclesCore *a, OraclesCore *b)
{
    const size_t size = oracles_core_state_size(a);
    if (size != oracles_core_state_size(b)) return 0;
    uint8_t *one = malloc(size), *two = malloc(size);
    if (one) memset(one, 0x00, size);   /* each buffer its own bytes: a state must write every byte it holds */
    if (two) memset(two, 0xff, size);
    const int equal = one && two && oracles_core_save_state(a, one, size) == 0 && oracles_core_save_state(b, two, size) == 0
                      && !memcmp(one, two, size);
    free(one);
    free(two);
    return equal;
}

static const SoundWrite tone[] = { { 0x11, 0x80 }, { 0x12, 0xf0 }, { 0x13, 0x00 }, { 0x14, 0x87 } };
static const SoundWrite dac_off[] = { { 0x12, 0x01 } };
static const SoundWrite note[] = { { 0x12, 0x19 }, { 0x14, 0x87 } };

typedef struct { int tone, note, gap; } NotePeaks;

/* The full tone; silence; a note at volume 1, its first frame; then its gap of a frame and the first frame of the note
 * again: the loudest sample of each. */
static NotePeaks play_note(OraclesCore *core)
{
    NotePeaks peaks;
    post(core, tone, sizeof tone / sizeof *tone);
    run_peak(core, 10, NULL, 0, NULL);
    peaks.tone = run_peak(core, 4, NULL, 0, NULL);
    post(core, dac_off, 1);
    run_peak(core, 30, NULL, 0, NULL);
    post(core, note, 2);
    peaks.note = run_peak(core, 1, NULL, 0, NULL);
    post(core, dac_off, 1);
    peaks.gap = run_peak(core, 1, NULL, 0, NULL);
    post(core, note, 2);
    const int again = run_peak(core, 1, NULL, 0, NULL);
    if (again > peaks.gap) peaks.gap = again;
    return peaks;
}

static void check_note(const uint8_t *rom, size_t size)
{
    OraclesCore *pair[2];
    if (create_pair(ORACLES_CORE_SAMEBOY, rom, size, pair)) {
        const NotePeaks c = play_note(pair[0]), k = play_note(pair[1]);
        printf("clean: tone %d, note %d, its gap %d; console: tone %d, note %d, its gap %d\n", c.tone, c.note, c.gap, k.tone, k.note, k.gap);
        CHECK(c.tone > 1000 && k.tone > 1000);
        CHECK(c.note > 0 && c.note < c.tone / 4);
        CHECK(c.gap <= c.tone / 8 && c.gap <= c.note);
        CHECK(k.gap > 3000 && k.gap > c.gap * 5);
        CHECK(states_equal(pair[0], pair[1]));
    }
    oracles_core_destroy(pair[0]);
    oracles_core_destroy(pair[1]);
}

/* A wave program as the game plays its music (audio.s, setWaveform): NR30 cleared at each silence and to load a
 * waveform, the channel restarted as soon as its DAC is on, then the note's volume and frequency. */
enum { WAVE_FRAMES = 60, WAVE_NOTE = 15, WAVE_REST = 8, WAVE_AGAIN = 10 };
static int16_t wave_heard[2][(WAVE_FRAMES + 8) * (RATE / 50) * 2];
static size_t wave_frame[2][WAVE_FRAMES + 1];

static void play_wave(OraclesCore *core, int16_t *out, size_t capacity, size_t *frame_start)
{
    static const uint8_t waveform[16] = { 0x89, 0xab, 0xcd, 0xef, 0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10, 0x01, 0x23, 0x45, 0x67 };
    SoundWrite load[24];
    unsigned n = 0;
    load[n++] = (SoundWrite){ 0x1a, 0x00 };
    for (unsigned i = 0; i < 16; i++) load[n++] = (SoundWrite){ (uint8_t)(0x30 + i), waveform[i] };
    load[n++] = (SoundWrite){ 0x1a, 0x80 };
    load[n++] = (SoundWrite){ 0x1e, 0x80 };
    load[n++] = (SoundWrite){ 0x1c, 0x20 };
    load[n++] = (SoundWrite){ 0x1d, 0x00 };
    load[n++] = (SoundWrite){ 0x1e, 0x86 };
    static const SoundWrite rest[] = { { 0x1a, 0x00 } };
    static const SoundWrite again[] = { { 0x1a, 0x80 }, { 0x1e, 0x80 }, { 0x1c, 0x40 }, { 0x1d, 0x80 }, { 0x1e, 0x86 } };
    size_t taken = 0;
    for (unsigned frame = 0; frame < WAVE_FRAMES; frame++) {
        if (frame % WAVE_NOTE == 0) post(core, load, n);
        else if (frame % WAVE_NOTE == WAVE_REST) post(core, rest, 1);
        else if (frame % WAVE_NOTE == WAVE_AGAIN) post(core, again, sizeof again / sizeof *again);
        frame_start[frame] = taken;
        run_peak(core, 1, out, capacity, &taken);
    }
    frame_start[WAVE_FRAMES] = taken;
}

/* The wave channel keeps the console's model: the two mixes differ only by the pop the console's DAC makes when a note
 * starts again, which the clean mix leaves out and the high-pass has brought back to nothing two frames later. */
static void check_wave(const uint8_t *rom, size_t size)
{
    OraclesCore *pair[2];
    if (create_pair(ORACLES_CORE_SAMEBOY, rom, size, pair)) {
        const size_t capacity = sizeof wave_heard[0] / sizeof *wave_heard[0];
        play_wave(pair[0], wave_heard[0], capacity, wave_frame[0]);
        play_wave(pair[1], wave_heard[1], capacity, wave_frame[1]);
        int peak = 0, apart = 0, starts_louder = 0, start_clean = 0, start_console = 0;
        CHECK(!memcmp(wave_frame[0], wave_frame[1], sizeof wave_frame[0]));
        for (unsigned frame = 0; frame < WAVE_FRAMES; frame++) {
            const unsigned in_note = frame % WAVE_NOTE;
            const int start = in_note == 0 || in_note == WAVE_AGAIN, settling = in_note == 1 || in_note == WAVE_AGAIN + 1;
            int frame_apart = 0, clean_peak = 0, console_peak = 0;
            for (size_t i = wave_frame[0][frame]; i < wave_frame[0][frame + 1] && i < capacity; i++) {
                const int d = abs(wave_heard[0][i] - wave_heard[1][i]);
                if (d > frame_apart) frame_apart = d;
                if (abs(wave_heard[0][i]) > clean_peak) clean_peak = abs(wave_heard[0][i]);
                if (abs(wave_heard[1][i]) > console_peak) console_peak = abs(wave_heard[1][i]);
            }
            if (clean_peak > peak) peak = clean_peak;
            if (start) {
                if (clean_peak > console_peak) starts_louder++;
                if (frame == WAVE_AGAIN) { start_clean = clean_peak; start_console = console_peak; }
            }
            else if (!settling && frame_apart > apart) apart = frame_apart;
        }
        printf("wave alone: loudest %d, a note started again %d clean, %d console, the mixes apart by %d at most once settled\n",
               peak, start_clean, start_console, apart);
        CHECK(peak > 1000);
        CHECK(apart <= 4);
        CHECK(starts_louder == 0);
        CHECK(states_equal(pair[0], pair[1]));
    }
    oracles_core_destroy(pair[0]);
    oracles_core_destroy(pair[1]);
}

/* The pops with no note heard: a channel stopped, its DAC turned on, or the mix changed around it.  A step: the writes,
 * then the frames run, measured or not. */
typedef struct { const SoundWrite *writes; unsigned count, frames; int measured; } SilentStep;
#define STEP(writes, frames, measured) { writes, sizeof writes / sizeof *writes, frames, measured }

static const SoundWrite square_off[] = { { 0x12, 0x01 } };
static const SoundWrite square_on[] = { { 0x12, 0x19 } };
static const SoundWrite pan_away[] = { { 0x25, 0xee } };
static const SoundWrite pan_back[] = { { 0x25, 0xff } };
static const SoundWrite quieter[] = { { 0x24, 0x33 } };
static const SoundWrite wave_off[] = { { 0x1a, 0x00 } };
static const SoundWrite wave_on[] = { { 0x1a, 0x80 } };
static const SoundWrite power_off[] = { { 0x26, 0x00 } };
static const SoundWrite power_on[] = { { 0x26, 0x80 } };
/* The wave channel playing a waveform of one sample repeated (the quartet $00, $11, $77 or $FF), at full volume. */
static SoundWrite wave_play[22];

static void set_wave_play(uint8_t quartet)
{
    unsigned n = 0;
    wave_play[n++] = (SoundWrite){ 0x1a, 0x00 };
    for (unsigned i = 0; i < 16; i++) wave_play[n++] = (SoundWrite){ (uint8_t)(0x30 + i), quartet };
    wave_play[n++] = (SoundWrite){ 0x1a, 0x80 };
    wave_play[n++] = (SoundWrite){ 0x1c, 0x20 };
    wave_play[n++] = (SoundWrite){ 0x1d, 0x00 };
    wave_play[n++] = (SoundWrite){ 0x1e, 0x86 };
}

/* The loudest sample of the measured steps' frames. */
static int run_steps(OraclesCore *core, const SilentStep *steps, unsigned count)
{
    int peak = 0;
    for (unsigned i = 0; i < count; i++) {
        post(core, steps[i].writes, steps[i].count);
        const int p = run_peak(core, steps[i].frames, NULL, 0, NULL);
        if (steps[i].measured && p > peak) peak = p;
    }
    return peak;
}

static void check_silent(const char *what, const uint8_t *rom, size_t size, const SilentStep *steps, unsigned count, int console_at_least)
{
    OraclesCore *pair[2];
    if (create_pair(ORACLES_CORE_SAMEBOY, rom, size, pair)) {
        const int clean = run_steps(pair[0], steps, count), console = run_steps(pair[1], steps, count);
        printf("%s: clean %d, console %d\n", what, clean, console);
        CHECK(clean <= 16);
        CHECK(console >= console_at_least);
        CHECK(states_equal(pair[0], pair[1]));
    }
    oracles_core_destroy(pair[0]);
    oracles_core_destroy(pair[1]);
}

static void check_silences(const uint8_t *rom, size_t size)
{
    /* Channel 1 stopped, its DAC off then on without a note; then panned away and back, then the volume lowered. */
    const SilentStep square[] = { STEP(square_off, 30, 0), STEP(square_on, 3, 1) };
    check_silent("square's DAC on, the channel stopped", rom, size, square, sizeof square / sizeof *square, 3000);
    const SilentStep pan[] = { STEP(square_off, 30, 0), STEP(square_on, 30, 0), STEP(pan_away, 30, 1), STEP(pan_back, 3, 1) };
    check_silent("NR51, a DAC on and the channel stopped", rom, size, pan, sizeof pan / sizeof *pan, 1500);
    const SilentStep volume[] = { STEP(square_off, 30, 0), STEP(square_on, 30, 0), STEP(quieter, 3, 1) };
    check_silent("NR50, the same", rom, size, volume, sizeof volume / sizeof *volume, 1000);
    /* The wave channel's last sample $0, $1 or $F, its DAC turned off, then on again without a note. */
    static const uint8_t quartets[] = { 0x00, 0x11, 0xff };
    for (unsigned q = 0; q < 3; q++) {
        set_wave_play(quartets[q]);
        const SilentStep wave[] = { STEP(wave_play, 10, 0), STEP(wave_off, 10, 0), STEP(wave_on, 3, 1) };
        char what[64];
        snprintf(what, sizeof what, "wave's DAC on again, its last sample %u", quartets[q] & 0xfu);
        check_silent(what, rom, size, wave, sizeof wave / sizeof *wave, 3000);
    }
    /* The sound turned off (NR52) while the wave played, on again (NR50 and NR51 left cleared), then the wave's DAC on
     * without a note. */
    set_wave_play(0x11);
    const SilentStep power[] = { STEP(wave_play, 10, 0), STEP(power_off, 10, 0), STEP(power_on, 10, 0), STEP(wave_on, 3, 1) };
    check_silent("NR52 off and on, then the wave's DAC", rom, size, power, sizeof power / sizeof *power, 3000);
}

/* A waveform rewritten while the wave channel plays, as setWaveform does (audio.s): NR30 cleared, the wave RAM
 * written, the DAC on again and the channel restarted at once.  The DAC is off for a moment only, which the console's
 * discharge barely dips: the clean mix must dip the same, with no click of its own.  Measured as the two mixes apart,
 * from the frame of the rewrite, the note playing on long before. */
enum { REWRITE_FRAMES = 3 };
static int16_t rewrite_heard[2][(REWRITE_FRAMES + 2) * (RATE / 50) * 2];

static void check_rewrite(const uint8_t *rom, size_t size, uint8_t playing, const char *what)
{
    static const uint8_t waveform[16] = { 0x89, 0xab, 0xcd, 0xef, 0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10, 0x01, 0x23, 0x45, 0x67 };
    SoundWrite rewrite[24];
    unsigned n = 0;
    rewrite[n++] = (SoundWrite){ 0x1a, 0x00 };
    for (unsigned i = 0; i < 16; i++) rewrite[n++] = (SoundWrite){ (uint8_t)(0x30 + i), waveform[i] };
    rewrite[n++] = (SoundWrite){ 0x1a, 0x80 };
    rewrite[n++] = (SoundWrite){ 0x1e, 0x80 };
    rewrite[n++] = (SoundWrite){ 0x1c, 0x20 };
    rewrite[n++] = (SoundWrite){ 0x1d, 0x00 };
    rewrite[n++] = (SoundWrite){ 0x1e, 0x86 };
    OraclesCore *pair[2];
    if (create_pair(ORACLES_CORE_SAMEBOY, rom, size, pair)) {
        set_wave_play(playing);
        size_t taken[2] = { 0, 0 };
        const size_t capacity = sizeof rewrite_heard[0] / sizeof *rewrite_heard[0];
        for (unsigned c = 0; c < 2; c++) {
            post(pair[c], wave_play, sizeof wave_play / sizeof *wave_play);
            run_peak(pair[c], 30, NULL, 0, NULL);
            post(pair[c], rewrite, n);
            run_peak(pair[c], REWRITE_FRAMES, rewrite_heard[c], capacity, &taken[c]);
        }
        int apart = 0, loudest = 0;
        CHECK(taken[0] == taken[1] && taken[0] > 0);
        for (size_t i = 0; i < taken[0] && i < taken[1]; i++) {
            if (abs(rewrite_heard[0][i] - rewrite_heard[1][i]) > apart) apart = abs(rewrite_heard[0][i] - rewrite_heard[1][i]);
            if (abs(rewrite_heard[1][i]) > loudest) loudest = abs(rewrite_heard[1][i]);
        }
        printf("waveform rewritten while %s plays: the mixes apart by %d (console's loudest %d)\n", what, apart, loudest);
        CHECK(loudest > 1000);
        CHECK(apart <= 16);
        CHECK(states_equal(pair[0], pair[1]));
    }
    oracles_core_destroy(pair[0]);
    oracles_core_destroy(pair[1]);
}

/* Switched from the console's sound to the clean one while channel 1's note has decayed to volume 0, its DAC on (the
 * pause, whose fade in hides the moment of the switch): turning that DAC off later is as silent as in a core clean from
 * the start, the switch having moved the silent channel's output to the clean mix's level, not kept the console's. */
static void check_switch(const uint8_t *rom, size_t size)
{
    static const SoundWrite decay[] = { { 0x11, 0x80 }, { 0x12, 0xf1 }, { 0x13, 0x00 }, { 0x14, 0x87 } };
    static const SoundWrite off[] = { { 0x12, 0x00 } };
    OraclesCore *pair[2];
    if (create_pair(ORACLES_CORE_SAMEBOY, rom, size, pair)) {
        int heard[2], decayed[2];
        for (unsigned c = 0; c < 2; c++) {
            post(pair[c], decay, sizeof decay / sizeof *decay);
            run_peak(pair[c], 40, NULL, 0, NULL);   /* the note heard, then at volume 0 */
        }
        CHECK(oracles_core_set_clean_sound(pair[1], 1) == 0);
        for (unsigned c = 0; c < 2; c++) {
            decayed[c] = run_peak(pair[c], 30, NULL, 0, NULL);   /* the switch, faded in by the host, then settled */
            post(pair[c], off, 1);
            heard[c] = run_peak(pair[c], 3, NULL, 0, NULL);
        }
        printf("switched to clean, a decayed note's DAC then off: %d, clean from the start %d (settled %d, %d)\n", heard[1], heard[0], decayed[1],
               decayed[0]);
        CHECK(heard[0] <= 16);
        CHECK(heard[1] <= heard[0] + 16);
        CHECK(states_equal(pair[0], pair[1]));
    }
    oracles_core_destroy(pair[0]);
    oracles_core_destroy(pair[1]);
}

/* mGBA has no such choice: told either, it plays the same. */
static void check_mgba(const uint8_t *rom, size_t size)
{
    OraclesCore *pair[2];
    if (create_pair(ORACLES_CORE_MGBA, rom, size, pair)) {
        CHECK(oracles_core_set_clean_sound(pair[0], 1) == -1);
        const NotePeaks a = play_note(pair[0]), b = play_note(pair[1]);
        printf("mgba: tone %d, note %d, its gap %d\n", a.tone, a.note, a.gap);
        CHECK(a.tone > 1000 && a.tone == b.tone && a.note == b.note && a.gap == b.gap);
        CHECK(states_equal(pair[0], pair[1]));
    }
    oracles_core_destroy(pair[0]);
    oracles_core_destroy(pair[1]);
}

int main(void)
{
    const size_t size = 0x8000u;
    uint8_t *rom = calloc(size, 1);
    if (!rom) return 1;
    static const uint8_t entry[] = { 0xc3, 0x50, 0x01 };   /* jp $0150 */
    /* NR52 on, NR50 at full volume, NR51 every channel on both sides, $ff80 cleared; then, for ever: wait for a count at
     * $ff80, write its register and value pairs from $ff82 (ld (c),a), clear it. */
    static const uint8_t program[] = {
        0x3e, 0x80, 0xe0, 0x26, 0x3e, 0x77, 0xe0, 0x24, 0x3e, 0xff, 0xe0, 0x25, 0xaf, 0xe0, 0x80,
        0xf0, 0x80, 0xa7, 0x28, 0xfb, 0x47, 0x21, 0x82, 0xff,
        0x2a, 0x4f, 0x2a, 0xe2, 0x05, 0x20, 0xf9,
        0xaf, 0xe0, 0x80, 0x18, 0xeb,
    };
    memcpy(rom + 0x100, entry, sizeof entry);
    memcpy(rom + 0x150, program, sizeof program);
    rom[0x143] = 0xc0;
    rom[0x147] = 0x1b; rom[0x149] = 0x02;   /* MBC5 with cartridge RAM, which mGBA's states need */
    check_note(rom, size);
    check_wave(rom, size);
    check_silences(rom, size);
    check_rewrite(rom, size, 0x00, "a sample $0");
    check_rewrite(rom, size, 0x11, "a sample $1");
    check_rewrite(rom, size, 0x77, "a sample $7");
    check_switch(rom, size);
    check_mgba(rom, size);
    free(rom);
    if (failures) return 1;
    puts("test_clean_sound: ok");
    return 0;
}
