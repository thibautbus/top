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
