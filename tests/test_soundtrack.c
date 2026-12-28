/* The player's soundtrack (launcher/soundtrack.c), on MP3 files of silence made here: its folder read, a song without a
 * file, a file that is no MP3 and an effect's left out; soundtrack.txt's lines; the game's sound untouched by a silent
 * song that starts, loops for longer than its file, starts again, is held, cleared, and gives way.  What a song sounds
 * like needs a file that sounds, which the repository has not. */
#include "soundtrack.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

enum { RATE = 48000, FRAME = 804 * 2 };

static const char *names[ORACLES_SOUNDTRACK_SONGS];

/* `frames` frames of 128 kb/s, 44.1 kHz stereo, their side information zero: silence. */
static void write_silence(const char *path, unsigned frames)
{
    uint8_t frame[417] = { 0xff, 0xfb, 0x90, 0x00 };
    FILE *f = fopen(path, "wb");
    CHECK(f != NULL);
    if (!f) return;
    for (unsigned i = 0; i < frames; i++) CHECK(fwrite(frame, 1, sizeof frame, f) == sizeof frame);
    fclose(f);
}

static void write_text(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");
    CHECK(f != NULL);
    if (!f) return;
    fputs(text, f);
    fclose(f);
}

/* `count` game frames of a sound of its own, mixed in `state`: 1 when every sample is as it was. */
static int unchanged(OraclesSoundtrack *s, const OraclesSoundtrackState *state, unsigned count)
{
    static int16_t samples[FRAME], before[FRAME];
    for (unsigned n = 0; n < count; n++) {
        for (unsigned i = 0; i < FRAME; i++) before[i] = samples[i] = (int16_t)(i * 37u + n);
        oracles_soundtrack_follow(s, state);
        oracles_soundtrack_mix(s, samples, FRAME);
        if (memcmp(samples, before, sizeof samples)) return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    char path[1024];
    const char *dir = argc > 1 ? argv[1] : ".";
    for (unsigned i = 0; i < ORACLES_SOUNDTRACK_SONGS; i++) names[i] = "";
    names[1] = "mus_test_one"; names[2] = "mus_test_two"; names[3] = "mus_test_none"; names[4] = "mus_test_bad"; names[5] = "snd_test_effect";
    CHECK(oracles_soundtrack_open("no-such-folder", names, RATE) == NULL);
    snprintf(path, sizeof path, "%s/mus_test_one.mp3", dir); write_silence(path, 100);   /* 2.6 s */
    snprintf(path, sizeof path, "%s/mus_test_two.mp3", dir); write_silence(path, 100);
    snprintf(path, sizeof path, "%s/snd_test_effect.mp3", dir); write_silence(path, 10);
    snprintf(path, sizeof path, "%s/mus_test_bad.mp3", dir); write_text(path, "not an MP3 file");
    snprintf(path, sizeof path, "%s/soundtrack.txt", dir);
    write_text(path, "# a comment\n\nvolume 50\nloop mus_test_one 0.5 2.0\nloop mus_nothing 0 5\nloop mus_test_two 3 1\nvolume loud\n");
    OraclesSoundtrack *s = oracles_soundtrack_open(dir, names, RATE);
    CHECK(s != NULL);
    if (!s) return 1;
    const uint8_t *songs = oracles_soundtrack_songs(s);
    CHECK(oracles_soundtrack_count(s) == 2);
    CHECK(songs[1] && songs[2] && !songs[3] && !songs[4] && !songs[5]);
    OraclesSoundtrackState state = { 0, 0, 0, 1.0f, 0 };
    CHECK(unchanged(s, &state, 10));
    state.song = 1; state.starts = 1;
    CHECK(unchanged(s, &state, 600));     /* ten seconds: its loop, over and over */
    state.starts = 2;                     /* again from its start */
    CHECK(unchanged(s, &state, 10));
    state.held = 1;
    CHECK(unchanged(s, &state, 10));
    state.held = 0; state.volume = 0.25f;
    CHECK(unchanged(s, &state, 10));
    state.silent = 1;                     /* the game's music for a while, and back */
    CHECK(unchanged(s, &state, 300));
    state.silent = 0;
    CHECK(unchanged(s, &state, 10));
    oracles_soundtrack_cleared(s);
    state.song = 2; state.starts = 3;     /* the whole file, over and over */
    CHECK(unchanged(s, &state, 600));
    state.song = 3; state.starts = 4;     /* the game's own */
    CHECK(unchanged(s, &state, 10));
    oracles_soundtrack_close(s);
    if (failures) { fprintf(stderr, "test_soundtrack: %d failure(s)\n", failures); return 1; }
    puts("test_soundtrack: ok");
    return 0;
}
