/* The turbo's key: Hold and Toggle, the keyboard's and the controller's, the pause and the focus lost; its log's lines;
 * its mark's place in Faithful's margin. */
#include "turbo.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

static void hold(void)
{
    OraclesTurbo t = { 0, 0, 0 };
    CHECK(!oracles_turbo_running(&t));
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    CHECK(oracles_turbo_running(&t));
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 0);
    CHECK(!oracles_turbo_running(&t));
    /* The keyboard's and the controller's: running while either holds it. */
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    oracles_turbo_key(&t, ORACLES_TURBO_PAD, 1);
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 0);
    CHECK(oracles_turbo_running(&t));
    oracles_turbo_key(&t, ORACLES_TURBO_PAD, 0);
    CHECK(!oracles_turbo_running(&t));
    /* Held across the pause: stopped there, and its release after it starts nothing. */
    oracles_turbo_key(&t, ORACLES_TURBO_PAD, 1);
    oracles_turbo_stop(&t);
    CHECK(!oracles_turbo_running(&t));
    oracles_turbo_key(&t, ORACLES_TURBO_PAD, 0);
    CHECK(!oracles_turbo_running(&t));
    /* The window loses the focus: the hold ends, the key's release never coming. */
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    oracles_turbo_unfocused(&t);
    CHECK(!oracles_turbo_running(&t));
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    CHECK(oracles_turbo_running(&t));
}

static void toggle(void)
{
    OraclesTurbo t = { 0, 0, 0 };
    oracles_turbo_set_mode(&t, 1);
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    CHECK(oracles_turbo_running(&t));
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 0);
    CHECK(oracles_turbo_running(&t));   /* one press on */
    oracles_turbo_key(&t, ORACLES_TURBO_PAD, 1);
    oracles_turbo_key(&t, ORACLES_TURBO_PAD, 0);
    CHECK(!oracles_turbo_running(&t));   /* one off, from either device */
    /* A key down twice without its release (a key repeat, a second key event) is one press. */
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    CHECK(oracles_turbo_running(&t));
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 0);
    /* The pause stops it: the game resumes at its speed. */
    oracles_turbo_stop(&t);
    CHECK(!oracles_turbo_running(&t));
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    CHECK(oracles_turbo_running(&t));
    /* The focus lost keeps a toggle on: the game plays on unfocused, as asked. */
    oracles_turbo_unfocused(&t);
    CHECK(oracles_turbo_running(&t));
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    CHECK(!oracles_turbo_running(&t));
    /* The mode changed from the pause: the turbo stopped. */
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 0);
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    oracles_turbo_set_mode(&t, 0);
    CHECK(!oracles_turbo_running(&t));
    oracles_turbo_set_mode(&t, 0);
    CHECK(!t.toggle);
}

/* A presentation as the session's turbo_frames logs it: x4's four frames while the turbo runs, else one. */
static uint32_t present(OraclesTurboLog *log, const OraclesTurbo *t, uint32_t frame, FILE *out)
{
    const unsigned frames = oracles_turbo_running(t) ? 4u : 1u;
    oracles_turbo_log_presentation(log, oracles_turbo_running(t), frame, frames, out);
    return frame + frames;
}

/* The log's lines from the presentations and the stops the session reports, in the order it reports them (its calls
 * themselves, at the pause and at the run's end, are not run here): one line at each change, the same however the
 * turbo stopped, the key, the pause (at the frame it opened on, the next presentation's), the focus lost, the window
 * closed with it on; none twice. */
static void log_lines(void)
{
    FILE *out = tmpfile();
    CHECK(out != NULL);
    if (!out) return;
    OraclesTurbo t = { 0, 0, 0 };
    OraclesTurboLog log = { 0, 0 };
    oracles_turbo_set_mode(&t, 1);
    uint32_t frame = present(&log, &t, 3709u, out);
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 0);
    frame = present(&log, &t, frame, out);
    frame = present(&log, &t, frame, out);
    oracles_turbo_stop(&t);   /* the pause */
    oracles_turbo_log_stopped(&log, out);
    oracles_turbo_log_stopped(&log, out);
    frame = present(&log, &t, frame, out);
    oracles_turbo_key(&t, ORACLES_TURBO_PAD, 1);
    oracles_turbo_key(&t, ORACLES_TURBO_PAD, 0);
    frame = present(&log, &t, frame, out);
    oracles_turbo_key(&t, ORACLES_TURBO_PAD, 1);
    frame = present(&log, &t, frame, out);
    oracles_turbo_log_stopped(&log, out);
    oracles_turbo_set_mode(&t, 0);
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    frame = present(&log, &t, frame, out);
    oracles_turbo_unfocused(&t);
    frame = present(&log, &t, frame, out);
    oracles_turbo_key(&t, ORACLES_TURBO_KEYBOARD, 1);
    frame = present(&log, &t, frame, out);
    oracles_turbo_log_stopped(&log, out);   /* the window closed */
    oracles_turbo_log_stopped(&log, out);
    char text[512];
    rewind(out);
    const size_t n = fread(text, 1, sizeof text - 1u, out);
    text[n] = 0;
    fclose(out);
    const int said = !strcmp(text, "oracles: turbo on at frame 3710\n"
                                   "oracles: turbo off at frame 3718\n"
                                   "oracles: turbo on at frame 3719\n"
                                   "oracles: turbo off at frame 3723\n"
                                   "oracles: turbo on at frame 3724\n"
                                   "oracles: turbo off at frame 3728\n"
                                   "oracles: turbo on at frame 3729\n"
                                   "oracles: turbo off at frame 3733\n");
    CHECK(said);
    if (!said) fprintf(stderr, "%s", text);
}

/* Faithful's margin: in 1080p fullscreen at 7x (a picture of 1120 x 1008, a margin of 36) the mark at 2 screen pixels a
 * pixel, centred over the picture and in the margin, x2's 19 wide and x4's 25; from a margin of 30 on, the largest
 * scale leaving 8 pixels; at 640x480 (a margin of 24) and without a margin, none: it stays in the picture. */
static void margin(void)
{
    int at[3] = { 0, 0, 0 };
    CHECK(oracles_turbo_margin_place(400.0f, 36.0f, 1120.0f, 25u, at) && at[0] == 935 && at[1] == 7 && at[2] == 2);
    CHECK(oracles_turbo_margin_place(400.0f, 36.0f, 1120.0f, 19u, at) && at[0] == 941 && at[1] == 7 && at[2] == 2);
    CHECK(oracles_turbo_margin_place(0.0f, 30.0f, 100.0f, 19u, at) && at[0] == 31 && at[1] == 4 && at[2] == 2);
    CHECK(oracles_turbo_margin_place(10.0f, 60.0f, 200.0f, 25u, at) && at[0] == 60 && at[1] == 8 && at[2] == 4);
    CHECK(!oracles_turbo_margin_place(80.0f, 24.0f, 480.0f, 19u, at));
    CHECK(!oracles_turbo_margin_place(80.0f, 29.9f, 480.0f, 19u, at));
    CHECK(!oracles_turbo_margin_place(0.0f, 0.0f, 1920.0f, 25u, at));
}

int main(void)
{
    hold();
    toggle();
    log_lines();
    margin();
    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("test_launcher_turbo: ok\n");
    return 0;
}
