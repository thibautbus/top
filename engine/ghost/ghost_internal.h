/* State and internals shared by the ghost's three files: the run itself
 * (ghost.c), the cache key and the read trace (ghost_key.c), and the tables
 * read from the ROM at creation (ghost_data.c).  Not a public interface: the
 * host sees ghost.h alone. */
#ifndef ORACLES_GHOST_INTERNAL_H
#define ORACLES_GHOST_INTERNAL_H

#include "ghost.h"

#include "object_animation.h"

#include "guest_struct_offsets.h"
#include "oracles_rom.h"
#include "ppu.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#define WRAM_BANK0_BASE 0xc000u
#define WRAM_BANKED_BASE 0xd000u
#define FORCED_TRANSITION 0x80u   /* bit 7 of wScreenTransitionDirection (screenTransitionState2) */
#define TRANSITION_DEST_TIMEWARP 6u   /* wWarpTransition's low nibble while a time warp arrives (Ages; Seasons' 6 is another) */
#define NORMAL_PLAY_SCROLL_MODE 0x01u
#define TRANSITION_STATE_IDLE 0x02u
#define GAME_STATE_PLAYING 0x02u
#define SPECIALOBJECT_MINECART 0x0au  /* constants/common/specialObjects.s */
#define CUTSCENE_INGAME 0x01u     /* cutsceneIndices.s: 0 loading a room, 1 in game; higher values are cutscenes */
#define WARP_DEST_SET 0x80u       /* bit 7 of wWarpDestGroup: a warp is set (checkForUnderwaterTransition, link.s) */
#define LEVEL_CHANGE_WARP_TRANSITION2 0x03u   /* the wWarpTransition2 it sets, wWarpTransition 0 */

struct OraclesGhost {
    OraclesCore *core;
    OraclesGuest *guest;
    OraclesObjects *objects;            /* the room's objects and their creation numbers */
    OraclesSprites *sprites;            /* their sprites, tagged by object */
    int capture;                        /* freeze the objects of the room entered and keep their sprites */
    int no_probe;                       /* the capture's probe left out (oracles_ghost_set_probe) */
    int frozen;                         /* wDisabledObjects raised for the capture */
    uint8_t prior_disabled_objects;
    uint8_t prior_visible[2];           /* Link's and his companion's, cleared while the capture runs */
    /* the capture's probe (probe_animation) */
    int probing;
    unsigned probe_updates;
    OraclesObjectAnimation probe_last[ORACLES_OBJECT_RECORDS];
    uint8_t probe_ok[ORACLES_OBJECT_RECORDS];
    uint8_t probe_restarted[ORACLES_OBJECT_RECORDS];   /* its first update set again the animation it plays */
    size_t state_size;
    /* the run in progress */
    int active;
    int initialized;
    int settle, settled;
    const char *last_reason;            /* why the last begin found its state not primeable */
    int settle_pending;                 /* the transition is over; the render waits for the next vblank's DMA */
    int warp_tiles_guarded;             /* wDisableWarpTiles raised for the run, restored before the settled state is kept */
    int primed;                         /* the forced transition is set; before that, a pre-run */
    int hold_request;                   /* Seasons: the season a run starts in and keeps across areas, -1 none (oracles_ghost_set_held_season) */
    int job_hold;                       /* the request's, copied under the mutex */
    int run_hold;                       /* the run's: a season, -1 none, ORACLES_GHOST_HOLD_OWN the ghost's at priming */
    int primed_hold;                    /* the season the primed run holds, -1 none */
    int level_request;                  /* Ages: the group a run crosses the sea's surface to before priming, -1 none (oracles_ghost_set_level_change) */
    int job_level;                      /* the request's, copied under the mutex */
    int run_level;                      /* the run's */
    int shop_request, job_shop, run_shop;   /* the Advance Shop cheat answered in the runs (oracles_ghost_set_advance_shop): the request's, the job's, the run's */
    int release_request;                /* a run lets go of what holds its state (oracles_ghost_set_release) */
    int job_release;                    /* the request's, copied under the mutex */
    int run_release;                    /* the run's */
    const OraclesCompatProfile *half_pending;   /* a switch of halves asked during the run in flight, made by the worker after it */
    const uint8_t *half_rom;
    size_t half_rom_size;
    atomic_int half_failed;             /* the ghost could not follow the game to its other half: no run (written on its thread) */
    int await_group;                    /* the group the run primes in once its warp has taken it there, -1 any */
    OraclesGhostRooms rooms;            /* its half's rooms (oracles_ghost_rooms_read) */
    unsigned primed_at;                 /* frames run when it was */
    unsigned prerun_max;                /* frames a pre-run may take, 0: a state that cannot be primed is refused */
    OraclesGhostDirection direction;
    uint8_t prior_warp_tiles;
    uint8_t primed_bg_palettes[64];     /* w2TilesetBgPalettes when the run primed: the room left's, which the objects of the room entered may copy */
    int have_primed_bg_palettes;
    unsigned settled_frame;
    uint8_t *settled_state;
    size_t settled_size;
    uint32_t *colours;                  /* the run's own copy of the caller's table, or NULL for raw */
    uint32_t *colours_copy;             /* the buffer behind it */
    uint32_t *job_colours_copy;         /* the table of the request in flight, copied under the mutex */
    unsigned frames_run;
    OraclesGhostResult *result;
    uint32_t *full_frame;               /* 160x144 scratch for the terrain render */
    /* read trace */
    int tracing;
    uint32_t *read_counts;
    uint32_t *load_counts;              /* every read of the run, from its priming on (oracles_ghost_set_trace_load) */
    uint32_t reads_this_run;
    uint8_t seen[65536u / 8u];   /* addresses already listed in the run */
    uint16_t layout_start, layout_end, stacks_start, stacks_end;
    uint16_t trace_stack_start, trace_stack_top;   /* the stack of the thread that entered the substitutions (0: any) */
    int in_substitutions;                          /* between the entry and the return of applyAllTileSubstitutions */
    int in_object_gfx;                             /* inside its load of object graphics (Subrosia), which reads no tile state */
    int in_object_window;                          /* from the entry of the room's initializeRoom to the capture: the objects' reads */
    unsigned object_code_depth;                    /* inside the code of the room's own objects (ORACLES_EVENT_ROOM_OBJECTS_CODE), nested calls counted */
    uint8_t object_watch[65536u / 8u];             /* the addresses of the objects' watch, a bit each */
    uint16_t entry_side_address;                   /* wScreenTransitionDirection, 0 when the profile has none in WRAM bank 0 */
    int in_random_placement;                       /* inside the room list's opcode that places enemies at random (ORACLES_EVENT_RANDOM_PLACEMENT) */
    /* worker */
    pthread_t thread;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    int thread_started, quit;
    int job_pending, job_done;
    uint8_t *job_state;
    size_t job_size;
    OraclesGhostDirection job_direction;
    int job_settle;
    int job_has_colours;
    unsigned job_max_frames;
    OraclesGhostResult job_result;
    int job_return;
};

/* ghost_key.c */
void oracles_ghost_on_read(void *opaque, uint16_t address, uint16_t sp);
void oracles_ghost_trace_stack_of_entry(OraclesGhost *g);
/* ghost.c: whether a symbol is in WRAM bank 0, where the ghost writes.  ghost_probe.c: the capture's probe, which asks
 * of each interaction and part whether its own code advances its animation, a step an update; an update of the objects
 * during it. */
int oracles_ghost_bank0_symbol(OraclesGuestSym sym);
void oracles_ghost_probe_animation(OraclesGhost *g, OraclesGhostResult *result);
void oracles_ghost_probe_update(OraclesGhost *g);

/* ghost_data.c */
void oracles_ghost_find_fixed_seasons(OraclesGhostRooms *rooms, const OraclesCompatProfile *profile, const uint8_t *rom, size_t rom_size);
void oracles_ghost_find_open_water_rooms(OraclesGhostRooms *rooms, const OraclesCompatProfile *profile, const uint8_t *rom, size_t rom_size);
void oracles_ghost_find_map_rooms(OraclesGhostRooms *rooms, const OraclesCompatProfile *profile, const uint8_t *rom, size_t rom_size);
void oracles_ghost_find_self_routed_rooms(OraclesGhostRooms *rooms, const OraclesCompatProfile *profile, const uint8_t *rom, size_t rom_size);

#endif
