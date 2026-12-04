/* The mouse cursor over the game (sdl_input.c), without SDL: hidden once the mouse has stayed still a while in play,
 * shown again by its first move or button, and in the pause menu, which it clicks, and back on the home screen.
 * Host-only: nothing of it reaches the game. */
#ifndef ORACLES_CURSOR_IDLE_H
#define ORACLES_CURSOR_IDLE_H

#include <stdint.h>

#define ORACLES_CURSOR_IDLE_NS UINT64_C(2000000000)

typedef struct OraclesCursorIdle {
    uint64_t since_ns;   /* the mouse's last move, button or wheel, or the game's start or resume */
    int armed;           /* the cursor hides in play: from the start on a desktop; where a finger points, from a mouse's first move,
                          * button or wheel */
    int hidden;
} OraclesCursorIdle;

/* The game starts or resumes at `now_ns`: the wait counts from there.  1 when the cursor is to be shown again. */
static inline int oracles_cursor_idle_play(OraclesCursorIdle *c, uint64_t now_ns)
{
    const int was = c->hidden;
    c->since_ns = now_ns;
    c->hidden = 0;
    return was;
}

/* The mouse moved, or a button of it or its wheel, in play, seen at `now_ns`.  1 when the cursor is to be shown again. */
static inline int oracles_cursor_idle_moved(OraclesCursorIdle *c, uint64_t now_ns)
{
    c->armed = 1;
    return oracles_cursor_idle_play(c, now_ns);
}

/* A pen's move or touch at `now_ns`, which SDL gives as a mouse's: the cursor shown again as a mouse shows it where it
 * hides, but a pen does not make it hide where a finger points (Android's pen keeps its own pointer).  1 when the cursor
 * is to be shown again. */
static inline int oracles_cursor_idle_pen(OraclesCursorIdle *c, uint64_t now_ns)
{
    return c->armed ? oracles_cursor_idle_moved(c, now_ns) : 0;
}

/* The pause menu or the home screen, which the mouse clicks: shown, and no wait until the game resumes.  1 when the
 * cursor is to be shown again. */
static inline int oracles_cursor_idle_shown(OraclesCursorIdle *c)
{
    const int was = c->hidden;
    c->hidden = 0;
    return was;
}

/* Whether the wait runs, which only then asks the time (oracles_cursor_idle_due). */
static inline int oracles_cursor_idle_counting(const OraclesCursorIdle *c) { return c->armed && !c->hidden; }

/* In play at `now_ns`: 1 when the cursor is to be hidden now, the mouse still since ORACLES_CURSOR_IDLE_NS. */
static inline int oracles_cursor_idle_due(OraclesCursorIdle *c, uint64_t now_ns)
{
    if (!oracles_cursor_idle_counting(c) || now_ns < c->since_ns || now_ns - c->since_ns < ORACLES_CURSOR_IDLE_NS) return 0;
    c->hidden = 1;
    return 1;
}

#endif
