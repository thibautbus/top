#include "turbo.h"

void oracles_turbo_set_mode(OraclesTurbo *t, int toggle)
{
    if ((t->toggle != 0) == (toggle != 0)) return;
    t->toggle = toggle != 0;
    oracles_turbo_stop(t);
}

void oracles_turbo_key(OraclesTurbo *t, unsigned device, int pressed)
{
    if (!pressed) { t->held &= ~device; return; }
    if (t->held & device) return;
    t->held |= device;
    if (t->toggle) t->on = !t->on;
}

void oracles_turbo_unfocused(OraclesTurbo *t) { t->held = 0; }

void oracles_turbo_stop(OraclesTurbo *t)
{
    t->held = 0;
    t->on = 0;
}

int oracles_turbo_running(const OraclesTurbo *t) { return t->toggle ? t->on : t->held != 0; }

static void say(OraclesTurboLog *log, int on, uint32_t frame, FILE *out)
{
    if ((log->on != 0) == (on != 0)) return;
    log->on = on != 0;
    fprintf(out, "oracles: turbo %s at frame %u\n", on ? "on" : "off", frame);
}

void oracles_turbo_log_presentation(OraclesTurboLog *log, int running, uint32_t frame, unsigned frames, FILE *out)
{
    say(log, running, frame, out);
    log->next_frame = frame + frames;
}

void oracles_turbo_log_stopped(OraclesTurboLog *log, FILE *out) { say(log, 0, log->next_frame, out); }

/* To the nearest whole number, halves up. */
static int nearest(float v)
{
    const float t = v + 0.5f;
    const int i = (int)t;
    return (float)i > t ? i - 1 : i;
}

int oracles_turbo_margin_place(float x, float y, float w, unsigned mark_w, int out[3])
{
    if (!(y >= (float)ORACLES_TURBO_MARGIN_MIN) || !mark_w) return 0;
    const int scale = (int)((y - 8.0f) / 11.0f);   /* y - 8 is at least 22: its whole part is its floor */
    out[0] = nearest(x + (w - (float)(mark_w * (unsigned)scale)) / 2.0f);
    out[1] = nearest((y - 11.0f * (float)scale) / 2.0f);
    out[2] = scale;
    return 1;
}
