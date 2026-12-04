#include "ghost_chain.h"

#include "guest.h"
#include "profile.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CHAIN_MAX 8u
#define CHAIN_PRERUN_FRAMES 240u   /* the view's GHOST_PRERUN_FRAMES */
#define CHAIN_SETTLE_FRAMES 160u   /* the view's GHOST_SETTLE_FRAMES */

struct OraclesGhostChain {
    OraclesCore *live;
    OraclesGuest *guest;
    OraclesGhost *ghost;
    uint32_t at;
    OraclesGhostDirection directions[CHAIN_MAX];
    unsigned count;
    int ran, chained;   /* the frame reached; the live state saved and the chain run from it */
    unsigned runs, wrong_room, prerun_frames, unprimeable;
    char rooms[CHAIN_MAX * 6u + 1u];
};

OraclesGhostChain *oracles_ghost_chain_start(const uint8_t *rom, size_t rom_size, OraclesCore *live, OraclesGuest *guest, const char *spec)
{
    char *end = NULL;
    if (!spec || !isdigit((unsigned char)spec[0]) || !guest) return NULL;
    errno = 0;
    const unsigned long at = strtoul(spec, &end, 10);
    if (errno || at > UINT32_MAX || *end != ':') return NULL;
    OraclesGhostChain *c = calloc(1, sizeof *c);
    if (!c) return NULL;
    for (const char *d = end + 1; *d; d++) {
        const char *at_letter = strchr("urdl", *d);
        if (!at_letter || c->count == CHAIN_MAX) { free(c); return NULL; }
        c->directions[c->count++] = (OraclesGhostDirection)(at_letter - "urdl");
    }
    c->ghost = c->count ? oracles_ghost_create(rom, rom_size, oracles_guest_profile(guest), oracles_core_kind(live)) : NULL;
    if (!c->ghost) { free(c); return NULL; }
    c->live = live;
    c->guest = guest;
    c->at = (uint32_t)at;
    return c;
}

/* The room beside `room` toward `direction`, on a map of sixteen rooms a row. */
static uint8_t beside(uint8_t room, OraclesGhostDirection direction)
{
    static const int steps[4] = { -16, 1, 16, -1 };
    return (uint8_t)(room + steps[direction]);
}

void oracles_ghost_chain_frame_end(OraclesGhostChain *c, uint32_t frame)
{
    if (!c || c->ran || frame != c->at) return;
    c->ran = 1;
    const size_t size = oracles_core_state_size(c->live);
    uint8_t *state = malloc(size);
    OraclesGhostResult *result = malloc(sizeof *result);
    if (!state || !result || oracles_core_save_state(c->live, state, size) != 0) { free(state); free(result); return; }
    c->chained = 1;
    const OraclesGuestTables *t = oracles_guest_tables(c->guest);
    uint8_t group = oracles_guest_read8(c->guest, t->active_group), room = oracles_guest_read8(c->guest, t->active_room);
    oracles_ghost_set_prerun(c->ghost, CHAIN_PRERUN_FRAMES);
    oracles_ghost_set_capture(c->ghost, 1);
    oracles_ghost_set_held_season(c->ghost, oracles_compat_seasons_rules(oracles_guest_profile(c->guest)) ? oracles_guest_read8(c->guest, t->room_state_modifier) : -1);
    for (unsigned k = 0; k < c->count; k++) {
        if (oracles_ghost_run_ex(c->ghost, state, size, c->directions[k], 1, NULL, CHAIN_SETTLE_FRAMES, result) != 1
            || oracles_ghost_settled_state(c->ghost, state, size) != size) break;
        c->runs++;
        c->prerun_frames += result->prerun_frames;
        c->unprimeable += !result->settled_primeable;
        if (result->group != group || result->room != beside(room, c->directions[k])) c->wrong_room++;
        const size_t used = strlen(c->rooms);
        snprintf(c->rooms + used, sizeof c->rooms - used, "%s%x:%02x", used ? "," : "", result->group, result->room);
        group = result->group;
        room = result->room;
    }
    free(state);
    free(result);
}

void oracles_ghost_chain_summary(const OraclesGhostChain *c, FILE *out)
{
    if (!c || !out) return;
    fprintf(out, "ghost_chain.runs=%u\nghost_chain.wrong_room=%u\nghost_chain.prerun_frames=%u\nghost_chain.unprimeable=%u\nghost_chain.rooms=%s\n", c->runs,
            c->wrong_room, c->prerun_frames, c->unprimeable, c->rooms[0] ? c->rooms : "-");
}

void oracles_ghost_chain_stop(OraclesGhostChain *c)
{
    if (!c) return;
    if (!c->chained)
        fprintf(stderr, "harness: --ghost-chain ran nothing: %s\n", c->ran ? "the live state could not be saved" : "the replay ended before its frame");
    oracles_ghost_destroy(c->ghost);
    free(c);
}
