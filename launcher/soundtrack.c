/* The player's soundtrack (soundtrack.h): dr_mp3 decodes, a voice a file playing, the songs' own and those fading out. */
#include "soundtrack.h"

#include "dr_mp3.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VOICES 3u               /* the song's, and two fading out */
#define BLOCK_FRAMES 1024u      /* decoded at once */
#define SEEK_SECONDS 2u         /* a seek point every so often: a loop goes back without decoding the file from its start */
#define SEEK_POINTS_MAX 1024u
#define CUT_MS 40u              /* a song that gives way */
#define TAIL_MS 1500u           /* a file's end under its loop's start */
#define RISE_MS 10u             /* a loop that goes back into the file's middle: what rings there must not click in */
#define GAIN_MS 10u             /* the volume's whole range, against clicks */
#define PATH_LENGTH 4200

typedef struct track {
    drmp3_seek_point *seek;
    drmp3_uint32 seek_count;
    double loop_from, loop_to;   /* seconds; loop_to 0: the whole file */
} track;

/* A file playing: four of its frames around the point it is at, for the interpolation. */
typedef struct voice {
    drmp3 mp3;
    int open, ended;
    float block[BLOCK_FRAMES * 2];
    size_t at, count;
    float around[4][2];
    double fraction, step;       /* between around[1] and around[2]; the file's frames an output frame */
    uint64_t frame, loop_to;     /* the file's frame at around[1]; where the loop turns, UINT64_MAX without one */
    float gain, fade;            /* the fade out, a frame's part of it; below 0 a rise to 1; 0 for none */
} voice;

struct OraclesSoundtrack {
    char dir[PATH_LENGTH - 256];
    const char *const *names;
    unsigned rate_hz, count;
    uint8_t songs[ORACLES_SOUNDTRACK_SONGS];
    track tracks[ORACLES_SOUNDTRACK_SONGS];
    voice voices[VOICES];
    float volume;                /* soundtrack.txt's */
    uint8_t song;                /* playing; 0: none */
    unsigned starts;
    int held;
    float gain, target;
};

static void song_path(const OraclesSoundtrack *s, unsigned song, char *out, size_t capacity)
{
    snprintf(out, capacity, "%s/%s.mp3", s->dir, s->names[song]);
}

static void voice_close(voice *v)
{
    if (v->open) drmp3_uninit(&v->mp3);
    v->open = 0;
}

/* The file's next frame, silence past its end. */
static void next_frame(voice *v, float out[2])
{
    if (v->at >= v->count && !v->ended) {
        v->at = 0;
        v->count = (size_t)drmp3_read_pcm_frames_f32(&v->mp3, BLOCK_FRAMES, v->block);
        if (!v->count) v->ended = 1;
    }
    if (v->at >= v->count) { out[0] = out[1] = 0.0f; return; }
    const unsigned channels = v->mp3.channels;
    out[0] = v->block[v->at * channels];
    out[1] = v->block[v->at * channels + (channels > 1u ? 1u : 0u)];
    v->at++;
}

static int voice_open(OraclesSoundtrack *s, voice *v, unsigned song, double from)
{
    char path[PATH_LENGTH];
    const track *t = &s->tracks[song];
    voice_close(v);
    song_path(s, song, path, sizeof path);
    if (!drmp3_init_file(&v->mp3, path, NULL)) return 0;
    v->open = 1;
    v->ended = 0;
    v->at = v->count = 0;
    v->fraction = 0.0;
    v->step = (double)v->mp3.sampleRate / s->rate_hz;
    v->gain = 1.0f;
    v->fade = 0.0f;
    v->frame = (uint64_t)(from * v->mp3.sampleRate + 0.5);
    v->loop_to = t->loop_to > 0.0 ? (uint64_t)(t->loop_to * v->mp3.sampleRate + 0.5) : UINT64_MAX;
    if (t->seek_count) drmp3_bind_seek_table(&v->mp3, t->seek_count, t->seek);
    if (v->frame && !drmp3_seek_to_pcm_frame(&v->mp3, v->frame)) { voice_close(v); return 0; }
    v->around[0][0] = v->around[0][1] = 0.0f;
    for (unsigned i = 1; i < 4u; i++) next_frame(v, v->around[i]);
    return 1;
}

/* The song's voice left to fade out over `ms`, in the place of the quieter of the two that do. */
static void release(OraclesSoundtrack *s, unsigned ms)
{
    if (!s->voices[0].open) return;
    unsigned to = 1;
    for (unsigned i = 1; i < VOICES; i++) {
        if (!s->voices[i].open) { to = i; break; }
        if (s->voices[i].gain < s->voices[to].gain) to = i;
    }
    voice_close(&s->voices[to]);
    s->voices[to] = s->voices[0];
    /* dr_mp3 keeps no pointer into its own structure but the file's: a decoder may be moved. */
    s->voices[0].open = 0;
    s->voices[to].fade = 1000.0f / ((float)ms * (float)s->rate_hz);
}

static void voice_mix(voice *v, float out[2])
{
    const float x = (float)v->fraction;
    for (unsigned side = 0; side < 2u; side++) {   /* the cubic through the four (Catmull-Rom) */
        const float a = v->around[0][side], b = v->around[1][side], c = v->around[2][side], d = v->around[3][side];
        out[side] += v->gain * (b + 0.5f * x * (c - a + x * (2.0f * a - 5.0f * b + 4.0f * c - d + x * (3.0f * (b - c) + d - a))));
    }
    v->fraction += v->step;
    while (v->fraction >= 1.0) {
        v->fraction -= 1.0;
        memmove(v->around[0], v->around[1], 3u * sizeof v->around[0]);
        next_frame(v, v->around[3]);
        v->frame++;
    }
    if (v->fade > 0.0f) {
        v->gain -= v->fade;
        if (v->gain <= 0.0f) voice_close(v);
    } else if (v->fade < 0.0f) {
        v->gain -= v->fade;
        if (v->gain >= 1.0f) { v->gain = 1.0f; v->fade = 0.0f; }
    }
}

void oracles_soundtrack_follow(OraclesSoundtrack *s, const OraclesSoundtrackState *state)
{
    s->held = state->held;
    s->target = state->held || state->silent ? 0.0f : state->volume * s->volume;
    const uint8_t song = s->songs[state->song] ? state->song : 0u;
    if (state->held || (song == s->song && (!song || state->starts == s->starts))) return;
    release(s, CUT_MS);
    s->song = song;
    s->starts = state->starts;
    if (song && !voice_open(s, &s->voices[0], song, 0.0)) fprintf(stderr, "oracles: soundtrack: %s.mp3 can no longer be read\n", s->names[song]);
    if (song) s->gain = s->target;   /* a song starts at its volume */
}

static int16_t clipped(float value)
{
    return value >= 32767.0f ? 32767 : value <= -32768.0f ? -32768 : (int16_t)lrintf(value);
}

void oracles_soundtrack_mix(OraclesSoundtrack *s, int16_t *samples, size_t count)
{
    const float ramp = 1000.0f / ((float)GAIN_MS * (float)s->rate_hz);
    for (size_t i = 0; i + 1u < count; i += 2u) {
        if (s->gain < s->target) s->gain = s->gain + ramp < s->target ? s->gain + ramp : s->target;
        else if (s->gain > s->target) s->gain = s->gain - ramp > s->target ? s->gain - ramp : s->target;
        if (s->held && s->gain <= 0.0f) return;   /* the voices wait where they are */
        voice *v = &s->voices[0];
        if (v->open && (v->frame >= v->loop_to || v->ended)) {
            const double from = v->loop_to != UINT64_MAX ? s->tracks[s->song].loop_from : 0.0;
            const int empty = v->ended && v->frame == 0;
            release(s, TAIL_MS);
            if (!empty && voice_open(s, v, s->song, from) && from > 0.0) {
                v->gain = 0.0f;
                v->fade = -1000.0f / ((float)RISE_MS * (float)s->rate_hz);
            }
        }
        float out[2] = { 0.0f, 0.0f };
        for (unsigned n = 0; n < VOICES; n++) if (s->voices[n].open) voice_mix(&s->voices[n], out);
        for (unsigned side = 0; side < 2u; side++) samples[i + side] = clipped((float)samples[i + side] + out[side] * s->gain * 32768.0f);
    }
}

void oracles_soundtrack_cleared(OraclesSoundtrack *s) { s->gain = 0.0f; }

/* ---- the folder ---------------------------------------------------------------- */

static int song_named(const char *const *names, const char *name)
{
    for (unsigned i = 1; i < ORACLES_SOUNDTRACK_SONGS; i++) if (names[i][0] && !strcmp(names[i], name)) return (int)i;
    return -1;
}

/* The file of `song`, when there is one: its seek points, taken once. */
static int track_read(OraclesSoundtrack *s, unsigned song)
{
    char path[PATH_LENGTH];
    song_path(s, song, path, sizeof path);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fclose(f);
    drmp3 mp3;
    if (!drmp3_init_file(&mp3, path, NULL)) { fprintf(stderr, "oracles: soundtrack: %s is not an MP3 file\n", path); return 0; }
    const uint64_t frames = drmp3_get_pcm_frame_count(&mp3);
    track *t = &s->tracks[song];
    if (frames) {
        const uint64_t points = frames / ((uint64_t)mp3.sampleRate * SEEK_SECONDS) + 1u;
        t->seek_count = points < SEEK_POINTS_MAX ? (drmp3_uint32)points : SEEK_POINTS_MAX;
        t->seek = malloc(t->seek_count * sizeof *t->seek);
        if (!t->seek || !drmp3_calculate_seek_points(&mp3, &t->seek_count, t->seek)) t->seek_count = 0;
    } else fprintf(stderr, "oracles: soundtrack: %s has no sound\n", path);
    drmp3_uninit(&mp3);
    return frames != 0;
}

static void notes_read(OraclesSoundtrack *s)
{
    char path[PATH_LENGTH], line[256];
    snprintf(path, sizeof path, "%s/soundtrack.txt", s->dir);
    FILE *f = fopen(path, "rb");
    if (!f) return;
    for (unsigned number = 1; fgets(line, sizeof line, f); number++) {
        char name[64], end;
        float percent;
        double from, to;
        const size_t blank = strspn(line, " \t\r\n");
        if (!line[blank] || line[blank] == '#') continue;
        if (sscanf(line, " volume %f %c", &percent, &end) == 1 && percent >= 0.0f && percent <= 400.0f) { s->volume = percent / 100.0f; continue; }
        const int song = sscanf(line, " loop %63s %lf %lf %c", name, &from, &to, &end) == 3 && from >= 0.0 && to >= from + 1.0 ? song_named(s->names, name) : -1;
        if (song < 0) { fprintf(stderr, "oracles: soundtrack: %s, line %u: not a volume nor a loop of a song\n", path, number); continue; }
        s->tracks[song].loop_from = from;
        s->tracks[song].loop_to = to;
    }
    fclose(f);
}

OraclesSoundtrack *oracles_soundtrack_open(const char *dir, const char *const *names, unsigned rate_hz)
{
    OraclesSoundtrack *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    if (!rate_hz || strlen(dir) >= sizeof s->dir) { free(s); return NULL; }
    snprintf(s->dir, sizeof s->dir, "%s", dir);
    s->names = names;
    s->rate_hz = rate_hz;
    s->volume = 1.0f;
    for (unsigned i = 1; i < ORACLES_SOUNDTRACK_SONGS; i++)
        if (!strncmp(names[i], "mus_", 4) && track_read(s, i)) { s->songs[i] = 1; s->count++; }
    if (!s->count) { oracles_soundtrack_close(s); return NULL; }
    notes_read(s);
    return s;
}

void oracles_soundtrack_close(OraclesSoundtrack *s)
{
    if (!s) return;
    for (unsigned i = 0; i < VOICES; i++) voice_close(&s->voices[i]);
    for (unsigned i = 0; i < ORACLES_SOUNDTRACK_SONGS; i++) free(s->tracks[i].seek);
    free(s);
}

unsigned oracles_soundtrack_count(const OraclesSoundtrack *s) { return s->count; }
const uint8_t *oracles_soundtrack_songs(const OraclesSoundtrack *s) { return s->songs; }
