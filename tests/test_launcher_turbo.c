/* The turbo's key: Hold and Toggle, the keyboard's and the controller's, the pause and the focus lost. */
#include "turbo.h"

#include <stdio.h>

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

int main(void)
{
    hold();
    toggle();
    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("test_launcher_turbo: ok\n");
    return 0;
}
