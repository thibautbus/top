/* The turbo's key in a game, without SDL: the game at twice its speed (oracles_host_run_config's turbo_frames) while the
 * key is held (Hold, the default), or from one press to the next (Toggle); the keyboard's key and the controller's
 * button each count.  The turbo stops at the pause, at the session's end (each session starts without it), and a hold
 * ends when the window loses the focus; a key held across any of them starts nothing until it is pressed again. */
#ifndef ORACLES_TURBO_H
#define ORACLES_TURBO_H

#define ORACLES_TURBO_KEYBOARD 1u
#define ORACLES_TURBO_PAD 2u

typedef struct OraclesTurbo {
    int toggle;       /* settings.txt's turbo=toggle */
    unsigned held;    /* the devices whose key is down since it was pressed: ORACLES_TURBO_KEYBOARD, ORACLES_TURBO_PAD */
    int on;           /* Toggle's: on since a press */
} OraclesTurbo;

/* Hold (0) or Toggle (1); a change stops the turbo. */
void oracles_turbo_set_mode(OraclesTurbo *turbo, int toggle);
/* The key of `device` pressed or released (no key repeat). */
void oracles_turbo_key(OraclesTurbo *turbo, unsigned device, int pressed);
/* The window lost the focus: the keys' holds end, the key up never coming. */
void oracles_turbo_unfocused(OraclesTurbo *turbo);
/* The pause: off, every hold forgotten. */
void oracles_turbo_stop(OraclesTurbo *turbo);
/* Whether the game runs at twice its speed. */
int oracles_turbo_running(const OraclesTurbo *turbo);

#endif
