/* The turbo's key in a game, without SDL: the game at twice its speed (oracles_host_run_config's turbo_frames) while the
 * key is held (Hold, the default), or from one press to the next (Toggle); the keyboard's key and the controller's
 * button each count.  The turbo stops at the pause, at the session's end (each session starts without it), and a hold
 * ends when the window loses the focus; a key held across any of them starts nothing until it is pressed again. */
#ifndef ORACLES_TURBO_H
#define ORACLES_TURBO_H

#include <stdint.h>
#include <stdio.h>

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

/* The turbo as the log tells it, "oracles: turbo on|off at frame N", one line at each change however it came: the key,
 * the focus lost, the pause, the session's end. */
typedef struct OraclesTurboLog {
    int on;              /* as the last line said */
    uint32_t next_frame; /* the frame after the last presentation */
} OraclesTurboLog;
/* A presentation from `frame` of `frames` frames, the turbo `running` or not. */
void oracles_turbo_log_presentation(OraclesTurboLog *log, int running, uint32_t frame, unsigned frames, FILE *out);
/* The turbo stopped between two presentations (the pause, the session's end): off at the frame the next would begin
 * with, nothing when it was off already. */
void oracles_turbo_log_stopped(OraclesTurboLog *log, FILE *out);

/* Faithful's picture framed in a black margin: the mark in the margin above it, where that is at least
 * ORACLES_TURBO_MARGIN_MIN screen pixels high, rather than in the picture under its status bar.  For a picture whose
 * top left is at (`x`, `y`) and `w` wide on the screen, `y` the margin, and the mark `mark_w` of its pixels wide (11
 * high): 1 and in out[] its left, its top and its scale, the most screen pixels a pixel of it that leaves the margin 8
 * of them besides, centred over the picture and in the margin; 0 where the margin is thinner. */
#define ORACLES_TURBO_MARGIN_MIN 30
int oracles_turbo_margin_place(float x, float y, float w, unsigned mark_w, int out[3]);

#endif
