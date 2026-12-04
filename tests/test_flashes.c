/* Soft flashes (engine/host/flashes.c) on series of pictures, counted on what the screen shows: a picture of every
 * pixel blended over the one shown by the weight given, each channel rounded to 8 bits, as a render target does.
 * Play and the game's slow fades are shown as they are; a cut to white becomes a ramp, its last step within the slope;
 * the game's white flashes over a scene, and square waves of every level, swing and period that flash at 6 to 15 Hz,
 * keep at most six transitions within 60 pictures and no second of more than three flashes, which they have as they
 * are, a window placed and sized anew now and then too; a window of another size never leaves the picture shown stuck;
 * the game's screen shown alone, its borders wider, darkens the window at the slope; a reset shows the next picture as
 * it is; the luminance of a picture, a pixel in 16. */
#include "flashes.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

enum { W = 40, H = 40, N = W * H };

static uint8_t level_of(float luminance)
{
    const double c = luminance <= 0.0031308 ? 12.92 * luminance : 1.055 * pow(luminance, 1.0 / 2.4) - 0.055;
    const long v = lround(c * 255.0);
    return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
}

static void gray(uint32_t *out, float luminance)
{
    const uint32_t c = level_of(luminance);
    for (int i = 0; i < N; i++) out[i] = 0xff000000u | c << 16 | c << 8 | c;
}

/* A contrasted picture of the game: near white, light, dark and black pixels. */
static void scene(uint32_t *out)
{
    srand(3);
    for (int i = 0; i < N; i++) {
        const int r = rand() % 100;
        const uint32_t c = r < 35 ? 248u : r < 60 ? 168u : r < 85 ? 88u : 8u;
        out[i] = 0xff000000u | c << 16 | c << 8 | c;
    }
}

/* The screen: every pixel of the picture shown, blended as the presenter does; counted as it is and through the soft
 * flashes. */
typedef struct run {
    OraclesFlashes flashes;
    uint32_t screen[N];
    int started;
    uint32_t at;
    OraclesFlashCount raw, soft;
    float most_moved;
    unsigned blended;
} run;

static void feed(run *r, const uint32_t *picture)
{
    OraclesFlashesPlace whole;
    oracles_flashes_place_whole(&whole, W, H);
    const float weight = oracles_flashes_step(&r->flashes, picture, W * sizeof(uint32_t), &whole);
    const unsigned k = (unsigned)lroundf(weight * 255.0f);
    const float before = oracles_flashes_luminance(r->screen, W, H, W * sizeof(uint32_t));
    for (int i = 0; i < N; i++) {
        uint32_t out = 0xff000000u;
        for (unsigned shift = 0; shift < 24u; shift += 8u) {
            const unsigned s = (r->screen[i] >> shift) & 0xffu, n = (picture[i] >> shift) & 0xffu;
            out |= (r->started ? (s * (255u - k) + n * k + 127u) / 255u : n) << shift;
        }
        r->screen[i] = out;
    }
    const float after = oracles_flashes_luminance(r->screen, W, H, W * sizeof(uint32_t));
    /* The shadow is the screen. */
    CHECK(fabsf(after - oracles_flashes_shown(&r->flashes)) < 1e-4f);
    if (r->started && fabsf(powf(after, 1 / 2.2f) - powf(before, 1 / 2.2f)) > r->most_moved)
        r->most_moved = fabsf(powf(after, 1 / 2.2f) - powf(before, 1 / 2.2f));
    if (k < 255u) r->blended++;
    oracles_flash_count_step(&r->raw, r->at, oracles_flashes_luminance(picture, W, H, W * sizeof(uint32_t)));
    oracles_flash_count_step(&r->soft, r->at, after);
    r->at++;
    r->started = 1;
}

static run *start(void)
{
    run *r = calloc(1, sizeof *r);
    if (!r) exit(2);
    return r;
}

static void finish(run *r)
{
    oracles_flash_count_end(&r->raw);
    oracles_flash_count_end(&r->soft);
    oracles_flashes_release(&r->flashes);
}

static uint32_t a[N], b[N];

static void play_and_fades(void)
{
    run *r = start();
    srand(7);
    float g = 0.5f;
    for (int i = 0; i < 600; i++) {
        g += ((float)(rand() % 21) - 10.0f) / 1000.0f;
        if (g < 0.2f) g = 0.2f;
        if (g > 0.8f) g = 0.8f;
        gray(a, powf(g, 2.2f));
        feed(r, a);
        CHECK(memcmp(r->screen, a, sizeof a) == 0);
    }
    /* A door's fade to white and back, 0.032 a picture. */
    for (; g < 1.0f; g += 0.032f) { gray(a, powf(g < 1.0f ? g : 1.0f, 2.2f)); feed(r, a); }
    for (; g > 0.4f; g -= 0.032f) { gray(a, powf(g, 2.2f)); feed(r, a); }
    finish(r);
    CHECK(r->blended == 0);
    free(r);
}

static void cut_to_white(void)
{
    run *r = start();
    scene(a);
    gray(b, 1.0f);
    for (int i = 0; i < 30; i++) feed(r, a);
    for (int i = 0; i < 40; i++) feed(r, b);
    for (int i = 0; i < 40; i++) feed(r, a);
    finish(r);
    CHECK(r->raw.big_steps == 2);
    CHECK(r->soft.steps == 0);
    CHECK(r->most_moved <= ORACLES_FLASHES_SLOPE + 1e-4f);
    CHECK(r->blended >= 10);
    CHECK(memcmp(r->screen, a, sizeof a) == 0);
    free(r);
}

static void game_flashing(void)
{
    run *r = start();
    scene(a);
    gray(b, 1.0f);
    for (int i = 0; i < 60; i++) feed(r, a);
    /* Two pictures white, two not, for two seconds (15 Hz), then four white, one not (12 a second). */
    for (int i = 0; i < 120; i++) feed(r, i % 4 < 2 ? b : a);
    for (int i = 0; i < 120; i++) feed(r, i % 5 < 4 ? b : a);
    for (int i = 0; i < 60; i++) feed(r, a);
    finish(r);
    CHECK(r->raw.bad_seconds >= 3);
    CHECK(r->soft.bad_seconds == 0);
    CHECK(r->soft.most_per_window <= 6);
    CHECK(r->soft.steps == 0);
    free(r);
}

/* Square waves between `low` and `low + swing`, half a period each, after a second of `low`. */
static int square(float low, float swing, int period, unsigned *raw_bad)
{
    run *r = start();
    gray(a, low);
    gray(b, low + swing);
    for (int t = 0; t < 360; t++) feed(r, t < 60 || (t % period) >= period / 2 ? a : b);
    finish(r);
    const int kept = r->soft.bad_seconds == 0 && r->soft.most_per_window <= 6 && r->soft.steps == 0;
    *raw_bad += r->raw.bad_seconds;
    free(r);
    return kept;
}

static void square_waves(void)
{
    unsigned failed = 0, waves = 0, raw_bad = 0;
    static const int periods[4] = { 4, 6, 8, 10 };
    for (int p = 0; p < 4; p++)
        for (int low = 0; low <= 80; low += 4)
            for (int swing = 11; swing <= 60; swing += 7) {
                if (low + swing > 100) continue;
                waves++;
                if (!square((float)low / 100.0f, (float)swing / 100.0f, periods[p], &raw_bad)) failed++;
            }
    CHECK(failed == 0);
    CHECK(raw_bad > waves);
    /* Two that went through a band of a transition's width. */
    CHECK(square(0.313f, 0.144f, 4, &raw_bad));
    CHECK(square(0.33f, 0.6f, 6, &raw_bad) && square(0.33f, 0.6f, 4, &raw_bad));
    if (failed) fprintf(stderr, "%u of %u square waves keep flashing\n", failed, waves);
}

static void palette_pulse(void)
{
    run *r = start();
    gray(a, 0.15f);
    for (int i = 0; i < 60; i++) feed(r, a);
    /* Between 0.15 and 0.36, 17 pictures a period, for three seconds: slower than the slope stops. */
    for (int i = 0; i < 180; i++) {
        const float phase = (float)(i % 17) / 17.0f;
        gray(a, 0.15f + 0.21f * (phase < 0.5f ? 2.0f * phase : 2.0f - 2.0f * phase));
        feed(r, a);
    }
    gray(a, 0.15f);
    for (int i = 0; i < 60; i++) feed(r, a);
    finish(r);
    CHECK(r->raw.bad_seconds >= 1);
    CHECK(r->soft.bad_seconds == 0);
    CHECK(r->soft.most_per_window <= 6);
    CHECK(memcmp(r->screen, a, sizeof a) == 0);
    free(r);
}

/* A dark room lit by a torch in every third column of samples, at 480 x 360, and in every column of them in the part
 * 160 x 144 at (120, 100): a shadow read again by the nearest sample takes the torches alone, brighter than the room
 * shown, and the part brighter still. */
static uint32_t room[480 * 360];
static void torch_room(void)
{
    for (int y = 0; y < 360; y++)
        for (int x = 0; x < 480; x++) {
            const int part = x >= 120 && x < 280 && y >= 100 && y < 244;
            room[y * 480 + x] = x % 12 == 2 || (part && x % 4 == 2) ? 0xffffffe0u : 0xff101010u;
        }
}

/* Another window (a picture of another size): the shadow a gray as bright as the window shown, the new picture blended
 * over it, never a picture shown stuck on the old one. */
static void other_size(void)
{
    OraclesFlashes f;
    memset(&f, 0, sizeof f);
    OraclesFlashesPlace at;
    torch_room();
    oracles_flashes_place_whole(&at, 480, 360);
    for (int i = 0; i < 60; i++) CHECK(oracles_flashes_step(&f, room, 480 * sizeof(uint32_t), &at) == 1.0f);
    /* The part of it 160 x 144 at (120, 100), a window of its own size. */
    oracles_flashes_place_whole(&at, 160, 144);
    at.part_x = 120; at.part_y = 100;
    int whole = 0;
    for (int i = 0; i < 600; i++) whole += oracles_flashes_step(&f, room, 480 * sizeof(uint32_t), &at) == 1.0f;
    CHECK(whole > 500);
    oracles_flashes_reset(&f);
    gray(b, 1.0f);
    oracles_flashes_place_whole(&at, W, H);
    CHECK(oracles_flashes_step(&f, b, W * sizeof(uint32_t), &at) == 1.0f);
    CHECK(oracles_flashes_shown(&f) > 0.99f);
    oracles_flashes_release(&f);
}

/* The game's screen shown alone in a window of 640 x 480 (the menus large): the frame as bright as the world, the
 * window darker for its wider black borders, reached at the slope. */
static void framed(void)
{
    OraclesFlashes f;
    memset(&f, 0, sizeof f);
    static uint32_t world[480 * 270];
    for (int i = 0; i < 480 * 270; i++) world[i] = 0xffb0b0b0u;
    OraclesFlashesPlace at = { 640, 480, 0.0f, 60.0f, 640.0f, 360.0f, 0, 0, 480, 270 };
    for (int i = 0; i < 10; i++) oracles_flashes_step(&f, world, 480 * sizeof(uint32_t), &at);
    const float before = oracles_flashes_shown(&f);
    at = (OraclesFlashesPlace){ 640, 480, 140.0f, 24.0f, 360.0f, 432.0f, 160, 63, 160, 144 };
    float last = before, most = 0.0f;
    int frames = 0;
    for (int i = 0; i < 40; i++) {
        if (oracles_flashes_step(&f, world, 480 * sizeof(uint32_t), &at) < 1.0f) frames++;
        const float now = oracles_flashes_shown(&f);
        if (fabsf(powf(now, 1 / 2.2f) - powf(last, 1 / 2.2f)) > most) most = fabsf(powf(now, 1 / 2.2f) - powf(last, 1 / 2.2f));
        last = now;
    }
    CHECK(fabsf(powf(before, 1 / 2.2f) - powf(last, 1 / 2.2f)) > 2.0f * ORACLES_FLASHES_SLOPE);
    CHECK(most <= ORACLES_FLASHES_SLOPE + 1e-4f);
    CHECK(frames >= 2 && frames < 40);
    oracles_flashes_release(&f);
}

/* Flashing pictures of random levels and paces, placed and sized anew now and then: at most six transitions within
 * 60 pictures of what the shadow shows. */
static void fuzz(void)
{
    static uint32_t picture[64 * 64];
    OraclesFlashes f;
    memset(&f, 0, sizeof f);
    unsigned most = 0, bad = 0;
    srand(11);
    for (int series = 0; series < 1500; series++) {
        oracles_flashes_reset(&f);
        OraclesFlashCount c = { 0 };
        const int period = 2 + rand() % 20, duty = 1 + rand() % (period - 1);
        const float low = (float)(rand() % 1000) / 1000.0f, high = (float)(rand() % 1000) / 1000.0f;
        OraclesFlashesPlace at;
        oracles_flashes_place_whole(&at, 64, 64);
        for (int t = 0; t < 300; t++) {
            const float l = rand() % 7 ? (t % period < duty ? high : low) : (float)(rand() % 1000) / 1000.0f;
            gray(a, l);
            for (int i = 0; i < 64 * 64; i++) picture[i] = (i / 64) % 2 ? a[0] : 0xff000000u | (0xffffffu - (a[0] & 0xffffffu));
            if (rand() % 3) for (int i = 0; i < 64 * 64; i++) picture[i] = a[0];
            if (rand() % 25 == 0) {   /* another place, or another window */
                const uint32_t ww = 32u + (uint32_t)(rand() % 64), wh = 32u + (uint32_t)(rand() % 64);
                at = (OraclesFlashesPlace){ ww, wh, (float)(rand() % 16), (float)(rand() % 16), (float)(16 + rand() % 48), (float)(16 + rand() % 48), 0, 0,
                                            (uint32_t)(16 + rand() % 48), (uint32_t)(16 + rand() % 48) };
            }
            oracles_flashes_step(&f, picture, 64 * sizeof(uint32_t), &at);
            oracles_flash_count_step(&c, (uint32_t)t, oracles_flashes_shown(&f));
        }
        oracles_flash_count_end(&c);
        if (c.most_per_window > most) most = c.most_per_window;
        bad += c.bad_seconds;
    }
    CHECK(most <= 6 && bad == 0);
    if (most > 6) fprintf(stderr, "fuzz: %u transitions within 60 pictures, %u bad seconds\n", most, bad);
    oracles_flashes_release(&f);
}

static void luminance(void)
{
    enum { LW = 10, LH = 7, PITCH = 12 };
    uint32_t pixels[LH * PITCH];
    for (int i = 0; i < LH * PITCH; i++) pixels[i] = 0xffffffffu;
    CHECK(fabsf(oracles_flashes_luminance(pixels, LW, LH, PITCH * sizeof *pixels) - 1.0f) < 1e-5f);
    /* Only the middle of each 4 x 4 block is read: the others black, the mean stays white. */
    for (int y = 0; y < LH; y++)
        for (int x = 0; x < PITCH; x++)
            if (x % 4 != 2 || y % 4 != 2 || x >= LW) pixels[y * PITCH + x] = 0xff000000u;
    CHECK(fabsf(oracles_flashes_luminance(pixels, LW, LH, PITCH * sizeof *pixels) - 1.0f) < 1e-5f);
    for (int i = 0; i < LH * PITCH; i++) pixels[i] = 0xff808080u;
    CHECK(fabsf(oracles_flashes_luminance(pixels, LW, LH, PITCH * sizeof *pixels) - 0.2158605f) < 1e-4f);
    for (int i = 0; i < LH * PITCH; i++) pixels[i] = 0xff00ff00u;
    CHECK(fabsf(oracles_flashes_luminance(pixels, LW, LH, PITCH * sizeof *pixels) - 0.7152f) < 1e-4f);
    CHECK(oracles_flashes_luminance(NULL, LW, LH, PITCH * sizeof *pixels) == 0.0f);
    const uint32_t one = 0xffffffffu;
    CHECK(fabsf(oracles_flashes_luminance(&one, 1, 1, sizeof one) - 1.0f) < 1e-5f);
}

int main(void)
{
    play_and_fades();
    cut_to_white();
    game_flashing();
    square_waves();
    palette_pulse();
    other_size();
    framed();
    fuzz();
    luminance();
    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("flashes: ok\n");
    return 0;
}
