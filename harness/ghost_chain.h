/* Ghost chain: at a frame of the replay, the live state is run by a ghost of
 * its own into the room beside it in a direction, then from the state that
 * run settled in into the room beside that one in the next direction, and so
 * on, as the Enhanced view chains a run from a room it has toward a room two
 * or more away.  Each run's room is held against the room beside the one the
 * run started from (a map of sixteen rooms a row); the live instance is only
 * read. */
#ifndef ORACLES_GHOST_CHAIN_H
#define ORACLES_GHOST_CHAIN_H

#include "ghost.h"

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OraclesGhostChain OraclesGhostChain;

/* `spec` is FRAME:DIRECTIONS, FRAME a frame number, the directions in turn as u, r, d and l, eight at most; NULL
 * when it is not one, or without memory.  A chain that never ran (its frame not reached) says so on stderr at its stop. */
OraclesGhostChain *oracles_ghost_chain_start(const uint8_t *rom, size_t rom_size, OraclesCore *live, OraclesGuest *guest, const char *spec);
void oracles_ghost_chain_frame_end(OraclesGhostChain *chain, uint32_t frame);
/* The figures as key=value lines (ghost_chain.*), for tools/check_routes.py. */
void oracles_ghost_chain_summary(const OraclesGhostChain *chain, FILE *out);
void oracles_ghost_chain_stop(OraclesGhostChain *chain);

#ifdef __cplusplus
}
#endif

#endif
