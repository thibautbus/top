/* Internal header of the Enhanced view (view.h is the public one): the cache
 * entry, the view's state and the functions its source files share.  The
 * view is split by concern: view.c (mode choice, composition, savestate,
 * accessors), view_cache.c (the terrain cache and its key), view_map.c (which
 * rooms are neighbours), view_ghost.c (the ghost's runs and their results),
 * view_schedule.c (which room the ghost runs next),
 * view_render.c (the neighbours' pixels, the fade, the large rooms),
 * view_overlay.c (the sprites drawn beyond the game's window), view_poses.c (a
 * neighbour's objects animated in place), view_hud.c (the HUD band). */
#ifndef ORACLES_ENHANCED_VIEW_INTERNAL_H
#define ORACLES_ENHANCED_VIEW_INTERNAL_H

#include "view.h"

#include "ghost.h"
#include "objects.h"
#include "sprites.h"
#include "object_sprites.h"
#include "object_animation.h"
#include "ppu.h"
#include "guest_struct_offsets.h"
#include "text_box.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SUB_LAYER_SIZE ORACLES_ENHANCED_SUBPIXEL_LAYER_PITCH           /* the largest drawing of Link and what he holds the sub-pixel camera draws apart */
#define SUB_MADE_PIXELS 1024u   /* his pixels the edge overlay draws without the OAM in a frame, at most: four sprites of 8x16 and more */

#define IO_LCDC 0x40u
#define IO_SCY 0x42u
#define IO_SCX 0x43u
#define IO_WY 0x4au
#define IO_WX 0x4bu
#define SMALL_ROOM_W 160
#define LARGE_ROOM_W 240u            /* LARGE_ROOM_WIDTH * 16 */
#define LARGE_ROOM_H 176u            /* LARGE_ROOM_HEIGHT * 16 */
#define BORDER_COLOUR 0xff101010u    /* the framed core's border, and the HUD band's gutters beside the bar centred */
#define ENTRY_ANIMATION_IMAGES 192u   /* images of a neighbour's animation kept to match the live tiles */
#define TEXT_BOX_ROWS (LARGE_ROOM_H / 8u)   /* the cells of the largest room, where a text box is looked for */
#define TEXT_BOX_COLS (LARGE_ROOM_W / 8u)
#define BOX_UNDER_LINES 128u   /* the band kept under a text box twice as large */
#define LOOP_RECORD_TAG "LOOP"
#define LOOP_RECORD_SIZE 12u         /* the tag, the loops' columns and rows (int32, little-endian) */
#define SIZE_RECORD_TAG "SIZE"
#define SIZE_RECORD_SIZE 8u          /* the tag, the surface's width and height (uint16, little-endian) */
#define OFFSET_RECORD_TAG "SHOW"
#define OFFSET_RECORD_SIZE 12u       /* the tag, the camera's whole offsets across and down (int32, little-endian; OFFSET_NONE: none) */
#define BAND_RECORD_TAG "BAND"
#define BAND_RECORD_SIZE 8u          /* the tag, the world band's first line and height (uint16, little-endian), floating alone */
#define OFFSET_NONE INT32_MIN
#define SCROLL_RECORD_TAG "SCRL"       /* the observer in a scroll (view_state.c, ORACLES_ENHANCED_SCROLL_STATE_SIZE) */
#define INTERAC_ERA_OR_SEASON_INFO 0xe0u   /* constants/common/interactions.s: the blurb shown at the top of the screen on entering an area */
#define GHOST_SETTLE_FRAMES 160u     /* a load (4 frames) and a scroll (about 45) with margin */
#define GHOST_BLIND_SETTLE_FRAMES 320u   /* a pre-run primes as soon as play looks normal, while an arrival (the time travel's) still holds the transition back */
#define GHOST_PRERUN_FRAMES 240u     /* a room load and its fade-in, run ahead by the ghost */
#define SIDES 2u                     /* left, right */
/* The room, its four neighbours, the two beyond left and right, the four
 * diagonals and the second ring: 21 rooms, 25 with the drawn-back
 * view's corners; twice that, for Ages' sea is computed on its
 * other side before a dive or a return to the surface, and room to spare
 * for the four directions of a room the game routes itself.  An entry is 268
 * KiB, its settled state aside: the view allocates as many as its size fills
 * (view->slot_count), and SLOTS bounds them, for the arrays that hold a
 * composition's sources. */
#define SLOTS 56u
#define EV_LANES 2u                  /* ghosts at most, each with a run in flight */
#define NORMAL_SLOTS 48u
#define DUNGEON_DRAWN 12u            /* the rooms of a dungeon drawn around a large room, held for the frame after */
#define PLAN_ROOMS 25u               /* the rooms a plan wants at most */
#define SEA_LEVEL_GROUPS 2u          /* the sea under a group of the surface is two groups on (checkForUnderwaterTransition) */
#define FAILED_RETRY_FRAMES 300u     /* a run that failed is tried again after five seconds */
#define ENTRY_READS 64u
#define ENTRY_OBJECT_READS ORACLES_GHOST_OBJECT_READS
#define OBJECT_REFRESH_QUIET 60u     /* frames of the live game in play before a room is run again for its story */
#define OBJECT_REFRESH_BURST 3u      /* refreshes for a room's objects (and terrains) in a row before it waits FAILED_RETRY_FRAMES */
#define TERRAIN_STALE_FRAMES (2u * FAILED_RETRY_FRAMES)   /* a terrain kept out of date longer than this goes black until delivered */
#define DROP_LOG 16u
#define TILE_DATA_BYTES 0x1800u      /* $8000-$97ff of a VRAM bank: the tiles */
#define MAP_OFFSET 0x1800u           /* $9800-$9fff: the maps */
#define ANIMATION_STEPS_MAX 4u      /* the game's animation steps taken at once by the neighbours: more is a load, not play */
#define EXIT_MARGIN 16u              /* the pixels of a large room's objects kept past its edges, as the game draws a sprite across one */
#define EXIT_W (LARGE_ROOM_W + 2u * EXIT_MARGIN)
#define EXIT_H (LARGE_ROOM_H + 2u * EXIT_MARGIN)
#define LARGE_OBJECT_FRAMES 3u      /* drawings kept: the OAM on screen lags wOam by a frame or two */
#define LARGE_OBJECT_SPRITES 256u   /* sprites of the objects of one drawing: 64 objects queued at most, of a few sprites each */
#define SCROLL_PACE_MAX 1000u       /* the paces a scroll's streams ran at, in percent of the game's, counted up to this */

/* The frames of a scroll whose animation the view runs, from its first
 * frozen frame to the one where the game's counter runs out (view_scroll.c). */
typedef struct EvScrollClock {
    unsigned load_frames;    /* the fewest frames a scroll's load has taken before it moved, SCROLL_LOAD_FRAMES at most */
    int started;             /* a scroll has begun since the view started or loaded a state: load_frames holds */
    unsigned elapsed;        /* frames since the freeze */
    unsigned expected;       /* the frame the plan lands on, counted from the freeze */
    unsigned landed_at;      /* the frame it landed on, the counter run out; 0: not yet */
    int seen_counter;        /* its first step seen: its length is known */
    unsigned first_step;     /* the frames from the freeze to that first step */
    unsigned first_counter;  /* the counter at it, whole until its first row is drawn */
    unsigned per_step;       /* the frames a step takes, 1 with the step doubled, 2 without */
    int continuous;          /* the continuous transitions on: Link walks during the load, and the streams run */
} EvScrollClock;

/* An object of a neighbour animated in place (view_poses.c): its animation as captured and as stepped since, its
 * record, the pixel a puddle lowers it by, its own sprites among its tag's entries in the two frames captured and the
 * pose those entries show (as the capture drew them: a pose or two past the captured one for an object the game
 * animated while the ghost settled), and the pose the entry's last render drew. */
typedef struct ev_pose {
    uint8_t kind, slot, record, lower, own[2];
    uint8_t hidden[2];                   /* the frame kept, the one before: the object hidden there, its entries kept */
    uint8_t flicker;                     /* one frame kept: the object drawn one frame in two all the same */
    OraclesObjectAnimation captured, now;
    uint16_t shown[2];
    uint16_t drawn;
} ev_pose;

/* A room of a dungeon drawn around a large room, and its place in the world. */
typedef struct ev_dungeon_place {
    uint8_t group, room;
    int32_t left, top;
} ev_dungeon_place;

/* What a list of such rooms was drawn under, and what the frame draws under: the list holds while the epoch and the
 * loops of the camera's world are the same, and the reference room too unless the frame follows the list's at once
 * (a scroll's end changes it; frames shown otherwise, a map or the framed core, may hide a change that is no scroll). */
typedef struct ev_dungeon_frame {
    uint64_t epoch;
    int loop_cols, loop_rows;
    uint32_t frame;
    uint8_t ref_group, ref_room;
} ev_dungeon_frame;
int ev_dungeon_list_holds(const ev_dungeon_frame *list, const ev_dungeon_frame *now);

/* The frame's places that a room held from the list may not take: the room in play's, and during a scroll the room it
 * enters (`arriving`), by index and by place. */
typedef struct ev_dungeon_scene {
    uint8_t group, room;
    int32_t left, top;
    int arriving;
    uint8_t arrival_room;
    int32_t arrival_left, arrival_top;
} ev_dungeon_scene;
/* Whether a room of the list is drawn again at its place: of the reference group, not a room or a place of the scene,
 * not kept dark, its terrain current (`stale`: a run again asked for a byte it read, or its terrain out of date). */
int ev_dungeon_place_kept(const ev_dungeon_scene *scene, const ev_dungeon_place *place, int hidden, int stale);

/* One room's terrain in the cache. */
typedef struct entry {
    int used;
    uint8_t group, room;
    int valid;                       /* terrain ready, under the bytes it read */
    int failed;                      /* the ghost could not settle it: black, tried again later */
    uint32_t failed_at;
    int retry_when_link_moves;       /* the ghost warped instead (a door under Link), or its capture was no terrain: try again once he has moved */
    int retry_after_fade;            /* its capture was a fade the live game was showing too: try again as well once that fade is over */
    int link_x, link_y;
    uint32_t last_use;
    /* what the ghost delivered */
    uint32_t game_area[ORACLES_GHOST_AREA_WIDTH * ORACLES_GHOST_AREA_HEIGHT];   /* rendered once by the ghost, frozen */
    int game_area_pipeline;          /* the colour pipeline it was rendered in (ev_refresh_colours) */
    uint8_t layout[ORACLES_GHOST_LAYOUT_BYTES];
    uint8_t bg_map[ORACLES_GHOST_MAP_BYTES];
    uint8_t regs3[6];
    uint8_t used_tiles[2u * 384u / 8u];   /* the tiles its map draws with, a bit each (bank * 384 + tile): set with the map */
    uint8_t tileset_gfx, tileset_palette, tileset_unique_gfx;
    /* Its tile animation, advanced by the view from the game's data while it
     * is cached: `tiles` is animated in place, and `animation_version`
     * counts the copies written into them, for the render's key. */
    OraclesAnimationState animation;
    unsigned animation_version;
    uint64_t live_base_hash;           /* the key of its last render, its animation aside */
    uint8_t own_animated[2u * 384u / 8u];   /* the tiles its own animation has written: no longer the ghost's */
    /* The images its animation can put in each tile it writes (tile, ROM
     * offset of the 16 bytes): where the live room shows one of them on that
     * tile, it is the same element, and the neighbour takes the live tile to
     * stay in step with the room across the edge (the sea of Seasons). */
    uint16_t image_tiles[ENTRY_ANIMATION_IMAGES];
    uint32_t image_sources[ENTRY_ANIMATION_IMAGES];
    unsigned image_count;
    uint32_t align_key;                /* the live room its streams were matched against */
    OraclesAnimationFollow follow;     /* its streams that run the same loop as the live room's, which they follow */
    uint8_t base_bg_palettes[64];       /* the palettes its load gave (w2TilesetBgPalettes), which a fade departs from */
    int8_t palette_offset;              /* the offset the game keeps on it, a dark room's (-16) */
    int season_dependent;               /* a Seasons overworld room: its season is the live one while the game is in its area */
    int refresh;                        /* valid, still drawn, but run again: the live season changed under it, or an enemy of its room died */
    int refresh_season;                 /* that refresh is a season change: its terrain differs from the live one until it is delivered */
    unsigned refresh_failures;          /* runs of the refresh that failed: at the second, the old terrain is no longer drawn */
    uint32_t accepted_at;               /* the view's frame when its last result was accepted */
    uint32_t render_wanted_at;          /* 1 + the frame its own animation first wanted a render the frame's budget put off; 0: none waiting */
    uint32_t render_put_off_at;         /* the last frame that render was put off */
    int near;                           /* last wanted near its reference room, not in the second ring: evicted after the others */
    int rerun;                          /* valid and drawn, its settled state not a start for the rooms beyond: run again from the live state */
    uint32_t rerun_at;                  /* when a chained run last asked for that */
    int not_a_start;                    /* valid, but its settled state refused to prime a run (a scene its entry starts disables the transitions): no parent until delivered again */
    int waits_start;                    /* its parent's state is no start (ev_wait_for_start): it waits for another parent, settled for the band's fill, that parent run again at the pace of a failure */
    uint32_t waits_since;               /* since when */
    unsigned waits_parent, waits_ref;   /* that parent and the reference room then, group << 8 | room: the mark holds for them alone */
    int corner_asked;                   /* a corner beyond it asked for that, and it has not held for the key since (view_schedule.c) */
    int strict_parent;                  /* a run from a parent judged with other rooms' visited bits aside read one of them: its parents judged on the whole key until it is delivered */
    int settled_primeable;              /* its settled state was in normal play when kept: a run from it primes at once, without a pre-run that may go to another room */
    uint8_t season;                     /* the season it was loaded in */
    uint8_t collisions[ORACLES_GHOST_LAYOUT_BYTES];
    uint8_t tiles[2u * ORACLES_GHOST_TILE_BYTES];   /* its own tile data: tileset, unique graphics, one animation frame */
    uint8_t bg_palettes[64];         /* its own background palettes */
    /* Its objects, captured frozen where the game creates them: the
     * OAM of the settled frame, the sprites tagged by object, the object
     * records that say which of them may be shown, and the sprite palettes. */
    uint8_t oam[160];
    OraclesSpriteTag tags[ORACLES_SPRITE_TAGS];
    unsigned tag_count;
    uint8_t oam_before[160];         /* the frame drawn before, shown on odd frames: what the game draws one frame in two flickers as it does */
    OraclesSpriteTag tags_before[ORACLES_SPRITE_TAGS];
    unsigned tag_count_before;
    OraclesObjectRecord objects[ORACLES_OBJECT_RECORDS];
    unsigned object_count;
    /* The live wEnemiesKilledList its run started from (a parent's, for a
     * room chained from it): what its objects, and those of the rooms
     * chained from it, hold for.  Keyed on the live game's list, not on the
     * one the ghost's run went through, which inserts the rooms it crosses:
     * a room's own entry may leave it on the way. */
    uint8_t killed_list[16];
    uint8_t obj_palettes[64];
    /* Its objects animated in place (view_poses.c); back to their captured poses when a transition enters its room,
     * the render that shows them so taking a render of the frame's budget kept for it; the first frame it was shown
     * behind its poses, plus one. */
    ev_pose poses[ORACLES_OBJECT_RECORDS];
    unsigned pose_count;
    int poses_reset;
    uint32_t pose_lag_since;
    int16_t camera_x, camera_y;      /* the game's camera when the ghost settled: the registers' origin in the room */
    int large;                       /* a 240x176 room */
    uint8_t beyond_drawn[ORACLES_OBJECT_RECORDS];   /* a large room's: by record, whether its render drew sprites of it past the ghost's window */
    uint8_t pose_drawn[ORACLES_OBJECT_RECORDS];     /* by record, whether its last render drew it (its OAM or past its window), */
    uint16_t drawn_pose[ORACLES_OBJECT_RECORDS];    /* and in which pose */
    /* A room whose transitions the game routes itself: the entry
     * holds the room the ghost loaded leaving `routed_from` in `routed_dir`,
     * which is not the grid's neighbour and changes with the live state.
     * Keyed by that pair and not by the room, several directions leading to
     * the same room (the Lost Woods sends Link back to its entrance). */
    int routed;
    uint8_t routed_from;
    uint8_t routed_dir;
    /* The routing key of the routine that routes `routed_from`, as the live game
     * had it when the ghost was asked (oracles_ghost_routing_key_ranges): the
     * answer holds while it keeps these values; length 0, the routine has no
     * account and the answer goes with the transition that asks it again. */
    uint8_t routing_key[ORACLES_GHOST_ROUTING_KEY_BYTES];
    uint8_t routing_key_len;
    uint8_t *settled_state;          /* normal play in this room: the source of its own neighbours */
    size_t settled_size;
    /* invalidation: the bytes of the cache key its substitutions read, with their values then */
    uint16_t read_addr[ENTRY_READS];
    uint8_t read_value[ENTRY_READS];
    unsigned read_count;
    uint8_t key_snapshot[ORACLES_GHOST_KEY_BYTES]; /* the whole key when it was requested: a room beyond is chained from it only while unchanged */
    size_t key_len;
    /* The bytes of the key its objects read (the result's object_reads), with
     * the live values the run stood for: its objects hold while they keep
     * them, its terrain stays drawn while they are run again. */
    uint16_t object_read_addr[ENTRY_OBJECT_READS];
    uint8_t object_read_value[ENTRY_OBJECT_READS];
    unsigned object_read_count;
    int refresh_objects;                /* the refresh is its objects': two failed runs drop them, never its terrain */
    int not_a_start_apart;              /* that mark was found while it was not beside the room in play: lifted once it is (ev_lift_parent_marks) */
    int refresh_terrain;                /* the refresh is for a key byte its terrain read: drawn as it was until the run delivers */
    uint32_t terrain_refresh_at;        /* the view's frame its last such refresh was asked */
    unsigned terrain_refresh_burst;     /* those asked within FAILED_RETRY_FRAMES of the one before, in a row */
    uint32_t terrain_stale_since;       /* the frame its terrain first went out of date since it last held, 0: it holds */
    uint32_t objects_refresh_at;        /* the view's frame its last such refresh started */
    unsigned objects_refresh_burst;     /* those started within FAILED_RETRY_FRAMES of the one before, in a row */
    int refresh_story;                  /* that refresh is for a byte its objects read, not for the side it was entered by */
    int entry_side_read;                /* its objects read the side it was entered by (the result's entry_side_read)... */
    uint8_t entered_side;               /* ...which was this direction of its run */
    /* the view's own render of the room from its map, tiles and palettes: the whole room (240x176 for a large one) */
    uint32_t live_area[LARGE_ROOM_W * LARGE_ROOM_H];
    uint64_t live_tiles_hash;
    uint64_t live_inputs;              /* what that render read: rendered again only when it changes */
    /* The tiles and the rest (palettes, objects) that render was drawn with: the
     * next one draws again only the lines whose tiles have changed since. */
    uint8_t rendered_tiles[2u * ORACLES_GHOST_TILE_BYTES];
    uint64_t rendered_rest;
    uint8_t rendered_oam[160];         /* and its objects' OAM: an entry changed since, a pose, draws its lines again */
    int live_valid;
    int in_flight;                     /* a run of its room is under way in one of the ghosts (ev_lane) */
    int queued;                        /* or waits for the thread's ghost, busy when it was asked */
    uint32_t run_serial;               /* that run's: its result is this entry's only while the serials agree */
} entry;

/* A drawing of the game in a large room: every object's sprites, built, and the wOam it wrote. */
typedef struct large_object_frame {
    uint8_t oam[160];
    OraclesObjectSprite sprites[LARGE_OBJECT_SPRITES];
    unsigned count;
    uint64_t entries;                /* the OAM entries its sprites account for (bit per entry) */
    uint8_t group, room;             /* the room it was drawn in */
    int16_t camera_x, camera_y;      /* the game's camera the objects were placed by */
    uint8_t object_of[LARGE_OBJECT_SPRITES];   /* each sprite's object, kind << 4 | slot, 0xff for a shadow (none named) */
    uint8_t place_key[64], place[64][6];   /* each object drawn (kind << 4 | slot), and its yh, xh, zh, block's address and flags then */
    unsigned place_count;
    uint32_t kept_at;                /* the view's frame count when kept: the composition after it shows its wOam next */
    int valid;
} large_object_frame;

/* An object of a large room a scroll leaves, as the game last drew it in its window: its sprites at their place in
 * the world, with the tiles and the palette they were drawn with. */
#define EXIT_SEEN_SPRITES 16u
typedef struct exit_seen_sprite {
    int32_t x, y;
    uint8_t tile, attr, height;
    uint8_t data[32];
    uint8_t palette[8];
} exit_seen_sprite;
typedef struct exit_seen_object {
    uint8_t key;                     /* kind << 4 | slot */
    uint8_t judged, moved;
    unsigned count;                  /* sprites, by their rank among the object's entries */
    uint16_t valid;                  /* those seen on the LCD at least once */
    uint8_t place[6];                /* for one seen past the window: yh, xh, zh, its block's address, its flags, then */
    uint16_t block_before;           /* the block its fields held on the frame before, the pose the OAM shown may hold */
    exit_seen_sprite sprites[EXIT_SEEN_SPRITES];
} exit_seen_object;

/* The objects of a large room a scroll left, kept: their sprites in the room
 * (the game's screen with its camera at the room's corner, the margin added),
 * drawn again each frame of the scroll with the tiles and palettes the game
 * shows them with, then held. */
typedef struct exit_sprite { int16_t x, y; uint8_t tile, attr, object, own; } exit_sprite;   /* own: not a shadow */
typedef struct exit_layer {
    uint32_t area[EXIT_W * EXIT_H];  /* their pixels at the room's place, its margin around, RGB555, VANISH_NONE elsewhere */
    uint8_t owner[EXIT_W * EXIT_H];  /* the object of each, an index into keys; bit 7: behind the background's colours */
    exit_sprite sprites[LARGE_OBJECT_SPRITES];
    unsigned sprite_count, height;
    uint8_t keys[ORACLES_OBJECT_RECORDS];        /* kind << 4 | slot */
    uint8_t ids[ORACLES_OBJECT_RECORDS];         /* each one's object id as kept: its slot taken by another is not followed */
    uint16_t blocks_before[ORACLES_OBJECT_RECORDS];   /* the block each one's fields held on the frame before */
    uint8_t record_of[ORACLES_OBJECT_RECORDS];   /* each one's record in records, 0xff when none */
    OraclesObjectRecord records[ORACLES_OBJECT_RECORDS];   /* the room's objects at the last frame of play */
    unsigned count, record_count;
    int active;
    int frozen;                      /* taken again as the scroll froze them, the game's drawing of it on screen */
    int entry_drawn, terrain_drawn;  /* the composition under way drew the room's entry, its terrain alone */
    large_object_frame drawing;      /* the drawing they were kept from */
    uint32_t first;                  /* the view's frame of the first composition out of the scroll; 0: the scroll goes on */
    uint32_t fade_from;              /* the frame their fade out started; 0: none */
    uint8_t group, room;
    int32_t left, top;               /* the world place of area's top left, the margin's */
    uint64_t epoch;
} exit_layer;

/* A drawing of the game (the return of drawAllSprites, objects drawn): the
 * wOam it wrote, and the area blurb among its objects, its place and state
 * with the camera the objects were placed by. */
#define BLURB_DRAWINGS 4u           /* drawings kept: the OAM on screen lags wOam by a frame, more through a room's load */
typedef struct blurb_drawing {
    uint8_t oam[160];
    int valid, there;
    uint8_t x, y, state;
    int camera_x, camera_y;
} blurb_drawing;
#define BLURB_COVER_W 32u           /* the blurb's box: four columns of 8x16 sprites */
#define BLURB_COVER_H 16u

/* A source of the band, as the edge overlay finds what lies under a sprite's pixel: its place and size in the world,
 * and, when it was drawn from a map, the tiles and maps, and the registers, its pixel (x, y) the frame's (x, y + 16). */
typedef struct band_background {
    int32_t left, top;
    unsigned width, height;
    int absent;                      /* nothing drawn there, the sources below seen through */
    int drawn;
    OraclesPpuMaps maps;
    OraclesPpuRegs regs;
} band_background;

#define HOTBAR_ICON_VARIANTS 8u   /* no variant, then the seeds 0 to 4 or the songs 1 to 3 */
#define HOTBAR_PICTURE_W ORACLES_HOTBAR_GAME_PICTURE_WIDTH   /* an item in the game's look: its sprites and the tiles beside them */

struct OraclesEnhancedView {
    OraclesCore *core;
    OraclesGuest *guest;
    OraclesEnhancedCamera *camera;
    OraclesEnhancedObserver observer;
    OraclesEnhancedObservation observation;   /* of the last composed frame */
    uint32_t frame;
    int framed_only;
    OraclesGhostRooms rooms;         /* the rooms of the half the guest is in (oracles_ghost_rooms_read), the view's own: a ghost
                                      * follows a switch after its run, on its thread */
    int passage_loaded;              /* a state was loaded between two halves: the core framed until the passage ends */
    int half_cache_check;            /* the first composition after a switch counts the rooms still held (half_cache_kept) */
    unsigned half_cache_kept;
    unsigned half_switches, half_ghosts_moved, half_ghosts_made;   /* an image of two games: the guest's switches followed, the ghosts moved for them, and made again */
    OraclesEnhancedBlack black;      /* view_black.c */
    struct { uint8_t group, room; uint32_t since; } black_runs[32];   /* the places black now, and since when */
    uint32_t drawn_places[8];        /* the rooms of the reference's group the last composition drew at their place on the grid, a bit each */
    unsigned black_run_count;
    /* The black by kind (view_black.c): the rooms' episodes under way, the edge's, the ripple's, the lone room's and the rest's, since
     * when (0 none, else the frame plus one), and the frame the band's last fill began. */
    struct { uint8_t group, room, kind, in_transition; uint32_t since; } black_episodes[32];
    unsigned black_episode_count;
    uint32_t black_place_since[4];
    uint8_t black_place_transition[4];
    uint32_t black_cold_from;
    int black_have_ref, black_loaded;
    int since_load;                  /* a state was loaded, the band not filled since in play: a text box does not wait for it */
    int scroll_loaded;               /* a state saved in a scroll was loaded, and that scroll goes on: pre-runs play its end (view_ghost.c) */
    uint32_t load_frame;             /* the view's frame of that load */
    int release_live;                /* the runs from the live state close the box (oracles_ghost_set_release) */
    uint8_t black_ref_group, black_ref_room;
    char black_log[512];
    OraclesEnhancedSize size;        /* the surface's, a level's in a shape (oracles_enhanced_view_size), chosen before the first composition */
    unsigned band_top, band_height;  /* its world band's first line and height: under the HUD band, or the whole surface floating */
    unsigned band_states_dropped;    /* savestates loaded under the other band, their camera started again from Link */
    unsigned shown_width, shown_height;   /* the part of the band the last composition showed, centred (oracles_enhanced_camera_shown) */
    int chain_routed_idle;           /* the run order's last pass, with nothing else to run: a room the game routes itself may be a parent (drawn-back view) */
    int objects_refresh_deferred;    /* the band's pass left a room run again for its objects alone for after its black rooms */
    int defer_objects_refresh;       /* while that pass runs */
    uint32_t *surface;               /* size.width by size.height, allocated for the view's size */
    /* the ghost and its jobs */
    OraclesGhost *ghost;
    uint8_t *snapshot;
    size_t state_size;
    unsigned sync_budget;
    int neighbour_objects;           /* draw the objects a neighbour captured */
    OraclesSprites *live_sprites;    /* the live instance's sprites, tagged by object, while the objects are drawn */
    OraclesObjects *live_objects;    /* the live instance's objects and their creation numbers */
    /* The objects that fade in on entry (view_objects.c) */
    uint8_t appear_seen[4][16];
    uint32_t appear_first[4][16];    /* the view's frame each became visible on */
    int appear_active, appear_ready, appear_ended;
    uint32_t appear_end_frame;
    uint8_t appear_group, appear_room;
    unsigned fade_frames, faded_objects;   /* frames that drew a fade, objects that started one */
    unsigned faded_entry_drawn;      /* with the harness's check: of them, those a large room's entry drew past the ghost's window */
    unsigned objects_outdated;       /* cached rooms whose objects were dropped: an enemy of theirs killed, or back, since the capture */
    unsigned objects_story_refreshes;   /* cached rooms run again for their objects: a byte of the key they read changed in the live game */
    unsigned objects_story_dropped;     /* of those, the rooms whose objects were dropped after two failed runs, their terrain kept */
    unsigned objects_stale_frames;      /* frames the band met a neighbour whose objects no longer held for the story, until run again */
    unsigned objects_stale_any_frames;  /* the same, its capture drawing a sprite of them or not */
    unsigned terrain_refreshes;         /* cached rooms run again, still drawn, for a byte of the key their terrain read */
    unsigned terrain_stale_frames;      /* frames the band met such a room before its run again delivered (the room in play aside) */
    unsigned left_stale_frames;         /* frames the room a scroll left was drawn from an entry run again for its terrain, over its image */
    unsigned side_stale_frames;         /* frames the band drew a room's people as the game creates them for Link coming from another side */
    unsigned self_beside_frames;        /* frames the band drew a large room's room in play beside itself while the game drove no scroll */
    unsigned left_image_frames, left_image_run, left_image_longest;   /* frames the room left was drawn from its image out of a transition in place of an entry the cache could draw; the run under way, the longest */
    unsigned terrain_given_up;          /* of those, rooms dropped to black, their terrain kept out of date for TERRAIN_STALE_FRAMES */
    unsigned objects_side_refreshes;    /* cached rooms run again for their objects: entered by another side than the room in play would */
    unsigned objects_refresh_put_off;   /* such runs whose result was not taken, not counted failed: the live game held as they came back */
    unsigned live_quiet;                /* frames in a row the live game was in play, a run able to start from it (no text, menu or scene) */
    unsigned refresh_given_up;       /* rooms run again whose old terrain was dropped after two failed runs */
    unsigned parents_run_for_kills;  /* parents run again from the live state before chaining: an enemy killed since their run */
    /* The hand-off, measured on the data rather than on the composed pixels:
     * each object a capture showed, followed from the entry to its live twin's
     * first visible frame (view_objects.c). */
    struct { uint8_t kind, slot, checked; OraclesObjectRecord shown; int32_t box_left, box_top, box_right, box_bottom; } handoff[48];
    unsigned handoff_count;
    int handoff_armed;
    unsigned handoff_shown, handoff_jumps, handoff_hole_frames, handoff_unseen;
    unsigned handoff_orphans;        /* objects a room's capture showed that the room, entered, had none of (view_objects.c) */
    /* The image of the room a scroll left (design, 6.2.2): its terrain and its
     * objects as the game last drew them in normal play, shown frozen while the
     * room stays in the band, instead of its capture of apparition. */
    uint32_t left_area[ORACLES_GHOST_AREA_WIDTH * ORACLES_GHOST_AREA_HEIGHT];
    int left_valid;
    uint8_t left_group, left_room;
    /* The side the game entered the room in play by, its scroll's direction
     * plus one (0: not by a scroll, a warp or a load); and the room left's. */
    uint8_t ref_entered_side, left_entered_side;
    int32_t left_left, left_top;
    uint64_t left_epoch;
    int left_pipeline;
    /* What its objects were drawn from (the capture's source_* fields). */
    OraclesPpuRegs left_render_regs;
    uint8_t left_oam[160], left_obj_palettes[64];
    OraclesSpriteTag left_tags[ORACLES_SPRITE_TAGS];
    unsigned left_tag_count;
    OraclesObjectRecord left_objects[ORACLES_OBJECT_RECORDS];
    unsigned left_object_count;
    /* The objects of the room a scroll left that its capture does not show
     * where the game last drew them, which fade out (view_objects.c): their
     * pixels in the image of that room, RGB555, VANISH_NONE elsewhere, at the
     * room's place. */
    uint32_t vanish_area[ORACLES_GHOST_AREA_WIDTH * ORACLES_GHOST_AREA_HEIGHT];
    int vanish_active;
    uint32_t vanish_first;           /* the view's frame the fade started on, the first out of the scroll; 0: the scroll goes on */
    int32_t vanish_left, vanish_top;
    uint64_t vanish_epoch;
    unsigned fade_out_frames, faded_out_objects;   /* frames that drew a fade out, objects that started one */
    /* A large room has no image (its capture is its terrain): the objects a
     * scroll out of it freezes are kept (view_objects.c); the room before it
     * fading out while the next scroll's is kept. */
    exit_layer exits[2];             /* the last scroll's, the one before */
    int exit_kept;                   /* kept for the scroll under way */
    OraclesObjectRecord large_records[ORACLES_OBJECT_RECORDS];   /* the live objects at the last frame of play in a large room */
    unsigned large_record_count;
    uint8_t large_record_group, large_record_room;
    /* With the harness's check: the people of a large room a scroll leaves, as
     * the game last drew them in its window, and as the band showed those past
     * it at the last frame of play (ev_overlay_large_objects). */
    exit_seen_object exit_seen[ORACLES_OBJECT_RECORDS];
    unsigned exit_seen_count;
    exit_seen_object exit_beyond[ORACLES_OBJECT_RECORDS], exit_beyond_next[ORACLES_OBJECT_RECORDS];
    unsigned exit_beyond_count, exit_beyond_next_count;
    uint32_t exit_beyond_next_at;    /* the frame the overlay drew those of exit_beyond_next */
    uint8_t exit_beyond_next_oam[160], exit_beyond_oam[160];   /* the OAM of the drawing it drew them from */
    int32_t exit_beyond_next_dx, exit_beyond_next_dy, exit_beyond_dx, exit_beyond_dy;   /* the room's place of them less the window's */
    int exit_beyond_shifted;         /* the game's own drawing of the scroll on screen: they stand in the room's place */
    int exit_seen_scroll;            /* the scroll they were seen in goes on; -1: a state loaded during it, not judged */
    unsigned large_exit_people;      /* objects judged beyond the window in the band during such a scroll */
    unsigned large_exit_beyond;      /* of them, those already beyond the window as it started */
    unsigned large_exit_moved;       /* and of those, the ones the scroll's first frame moved, not judged */
    unsigned large_exit_missing;     /* frames one of them lacked there (found at fewer than nine tenths of its pixels) */
    int was_in_transition;
    /* The room a scrolling transition started in, and the direction it
     * scrolled: what the arrival teaches about a room the game may route. */
    int scroll_from_valid, scroll_saw_scroll;
    uint8_t scroll_from_group, scroll_from_room, scroll_dir_seen;
    int pending;                     /* a ghost run in flight */
    unsigned pending_slot;
    uint8_t pending_group, pending_room;
    unsigned pending_generation;
    int pending_pipeline;            /* the colour pipeline the run renders in */
    int pending_chained;             /* from a parent's settled state */
    int pending_beside;              /* from a room beside it, a cutscene holding the game (view_schedule.c, run_from_beside), or from a parent judged with other rooms' visited bits aside: its reads checked on delivery */
    int pending_visits;              /* that parent judged so (view_schedule.c, run_from_parent) */
    uint8_t pending_killed_list[16]; /* the live wEnemiesKilledList the pending run stands for */
    uint8_t pending_key[ORACLES_GHOST_KEY_BYTES];   /* the live key when the pending run started: the values its objects stand for */
    size_t pending_key_len;
    unsigned pending_parent;
    uint8_t pending_parent_room;
    int pending_blind;               /* a pre-run while a room loads: the result lands beside the room the ghost primed in */
    int pending_routed;              /* a direction asked from a room the game routes itself: whatever room comes back is the answer */
    uint8_t pending_routed_from;
    OraclesGhostDirection pending_dir;
    /* the blind pre-runs of the current load: one per direction */
    uint64_t blind_epoch;
    uint8_t blind_room, blind_mask;
    unsigned blind_results, blind_dropped;
    uint32_t pending_parent_accepted; /* the parent's accepted_at when its settled state was taken: another ghost may deliver it again meanwhile */
    uint32_t pending_serial;         /* the run's serial, given to its entry (entry.run_serial) */
    uint32_t run_serials;            /* the last serial given */
    OraclesGhostResult *job;         /* the result of the run in flight */
    /* The ghosts, each with its run in flight: the fields above from `ghost`
     * to `job` are those of the lane being served (ev_lane_serve), lane 0's
     * between two services.  One lane when the ghost is synchronous. */
    struct ev_lane {
        OraclesGhost *ghost;
        OraclesGhostResult *job;
        int pending;
        unsigned pending_slot;
        uint8_t pending_group, pending_room;
        unsigned pending_generation;
        int pending_pipeline;
        int pending_chained, pending_beside, pending_visits;
        uint8_t pending_killed_list[16];
        uint8_t pending_key[ORACLES_GHOST_KEY_BYTES];
        size_t pending_key_len;
        unsigned pending_parent;
        uint8_t pending_parent_room;
        uint32_t pending_parent_accepted, pending_serial;
        int pending_blind, pending_routed;
        uint8_t pending_routed_from;
        OraclesGhostDirection pending_dir;
    } lanes[EV_LANES];
    unsigned lane_count, lane_now;
    const OraclesCompatProfile *rom_profile;   /* for a ghost created later (oracles_enhanced_view_set_ghosts) */
    OraclesCoreKind ghost_core;
    unsigned generation;             /* bumped when every entry must go: the colour pipeline, a savestate load */
    /* the cache */
    entry *slots;                    /* slot_count of them, allocated for the view's size */
    unsigned slot_count;             /* NORMAL_SLOTS, or SLOTS in the drawn-back view */
    int shown[4];                    /* a neighbour's terrain shown this frame, by the game's direction (0 up, 1 right, 2 down, 3 left) */
    unsigned shown_slot[4];
    unsigned requested, completed, failed, stale, chained, refreshed, live_renders;
    unsigned busy_refused;           /* requests the thread's ghost refused, still running a run of its own: no failure */
    int ghost_busy;                  /* the ghost of the lane scheduled is busy or refused one this frame: its order waits for the next */
    unsigned live_lines_kept;        /* lines of those renders not drawn again, their tiles unchanged */
    unsigned live_renders_kept;      /* renders the key asked for whose inputs had not changed: not made */
    unsigned season_rejected;        /* results of a room of the live area in another season than the live one (Seasons): not kept */
    unsigned beside_refused;         /* results run from a room beside, a byte they read no longer the live one: not kept */
    unsigned plain_renders;          /* results refused as no terrain (oracles_enhanced_capture_blank): a fade caught, the LCD off */
    unsigned live_diff_max;          /* 8x8 blocks of non-animated tiles a live render differs from the ghost's render by, at most: none if right */
    char plain_log[256];             /* "group:room" of each, space separated, as far as it fits */
    /* The reference room's collisions, sampled in normal play (during a
     * transition the game's buffer already holds the destination's): an
     * interior opens onto a room beside it when both share free edge cells. */
    uint8_t ref_collisions[ORACLES_GHOST_LAYOUT_BYTES];
    int have_ref_collisions;
    uint8_t ref_collisions_group, ref_collisions_room;
    uint8_t ref_openings;            /* a dungeon's large room: the sides it opens on, a bit by direction, sampled with them */
    /* The room the last scrolling transition came from: connected to the
     * reference room by that very fact, before the ghost has run it. */
    int32_t view_left, view_top;     /* the world band of the last composition, for the run order */
    /* The tiles the live VRAM animates: those seen changing from one frame
     * of normal play to the next since the tileset was loaded (the water,
     * the flowers, the torches), one bit per tile and bank. */
    uint8_t live_tiles_prev[2u * ORACLES_GHOST_TILE_BYTES];
    int have_live_tiles_prev;
    uint8_t animated[2u * 384u / 8u];
    uint64_t live_tiles_hash;          /* this frame's hash of the live tile data of both banks, hashed once for every neighbour's render */
    int have_live_tiles_hash;
    uint8_t tile_changes[2u * 384u];   /* times each tile was seen changing: an animation cycles, a load (a font, a room's unique graphics) changes once */
    /* The ROM, kept for the neighbours' animation data (the launcher frees its own copy early): the whole image, which
     * the ghosts run, and the half of it the game's banks are relative to (oracles_rom.h), which the view reads; the
     * image itself but for a half based past its start. */
    uint8_t *image;
    size_t image_size;
    const uint8_t *rom;
    size_t rom_size;
    unsigned animation_renders;       /* this frame's renders for a neighbour's own animation alone, its objects' poses included */
    /* A neighbour's objects animated in place (view_poses.c): off in the Low quality, the harness's check of the
     * renders, the live game's updates of its objects since the last composition, where the last OAM composed put
     * each pose's sprites, and the counts. */
    int poses_off, pose_verify;
    unsigned object_updates;
    uint8_t pose_at[ORACLES_OBJECT_RECORDS], pose_count_at[ORACLES_OBJECT_RECORDS];
    OraclesEnhancedPoseCounts poses;
    unsigned render_wait_max;         /* the most frames in a row a neighbour's own-animation render waited, the frame it was made past the budget counted */
    unsigned renders_forced;          /* such renders made past the frame's budget, having waited RENDER_WAIT_LIMIT frames */
    unsigned image_live_tiles;        /* tiles a neighbour of another animation took live, the live room showing one of its images */
    unsigned obj_palettes_retaken;    /* sprite palettes of the rooms delivered that the ghost took again from the room's own */
    unsigned streams_matched;         /* neighbour streams matched with a live stream of the same loop */
    unsigned streams_followed;        /* frames a matched stream was moved to its live twin's step (the view's own step not landing there) */
    unsigned own_animation_copies;    /* copies written into a neighbour's tiles by its own animation */
    unsigned other_animation_copies;  /* of those, into a neighbour whose tileset or animation is not the live room's */
    unsigned curtain_frames;          /* frames the curtain of a warp was extended over the band */
    unsigned waiting_frames;          /* frames an existing overworld neighbour in view was still black */
    unsigned dungeon_neighbour_frames;   /* frames of normal play in a dungeon's large room with a room it opens onto drawn beside it */
    unsigned dungeon_dark_frames;     /* those with one kept dark, never visited */
    unsigned dungeon_waiting_frames;  /* frames of normal play in a dungeon's large room with a room it opens onto in view and not drawn yet */
    unsigned dungeon_neighbours_max;  /* the most such rooms drawn in one frame */
    unsigned dungeon_sides;           /* the sides of the room in play where the last composition drew one, a bit by direction */
    /* The rooms never visited kept dark (view_black.c): the rooms of the reference's group the last composition drew so,
     * in that epoch, and those drawn so now; the rooms fading in since, from the frame each was shown. */
    int unvisited_mode;               /* the setting, ORACLES_ENHANCED_UNVISITED_* */
    int unvisited_hidden;             /* kept dark where Link is now: everywhere (Hidden outside, Visited), or in a dungeon */
    int room_only;                    /* in a dungeon, Dungeons or Hidden: the room in play alone, every other dark, cut straight, none fading in */
    unsigned room_only_frames;        /* frames of normal play composed so, in the world band */
    unsigned room_only_lit_frames;    /* those showing a pixel outside the room in play, the game's window aside, other than the band's black */
    unsigned room_only_lit_max;       /* the most such pixels in one frame */
    unsigned room_only_bare_frames;   /* those leaving a pixel of the room in play that the band shows uncovered by its picture */
    unsigned room_only_scroll_frames; /* frames of a scroll in play composed so, in the world band */
    unsigned room_only_scroll_lit_frames;   /* those showing a pixel outside the room left and the room entered, the game's window aside */
    unsigned room_only_scroll_lit_max;      /* the most such pixels in one frame */
    int unvisited_hard;               /* their edge toward the rooms drawn in clear cut hard (the Low quality) */
    int dark_check;                   /* the harness's check of the rooms kept dark past their edge, and of the rooms dropped in view */
    int screen_edge;                  /* the screen in play marked, ORACLES_ENHANCED_SCREEN_EDGE_* (oracles_enhanced_view_set_screen_edge) */
    int edge_gliding;                 /* a scroll with the continuous transitions under way, the mark sliding (ev_screen_edge_place) */
    int32_t edge_glide;               /* its place along the scroll's axis */
    int edge_horizontal;              /* that axis the band's columns */
    EvScrollClock edge_clock;         /* the scroll's frames still to come */
    int have_edge_mark;               /* the mark of the frame before, for its step */
    int32_t edge_mark_left, edge_mark_top;
    int32_t edge_end_left, edge_end_top;  /* the game's window at the end of that scroll */
    unsigned edge_step_max;           /* the most the mark moved in one frame of a scroll between two small rooms */
    unsigned edge_link_out_frames;    /* the frames of such scrolls with Link not wholly inside it along their axis */
    unsigned edge_window_now;         /* the window's pixels the last composition's mark changed (OraclesEnhancedCompose) */
    unsigned edge_window_pixels;      /* and their sum over the run, the frames of a sliding mark apart */
    unsigned edge_glide_window_pixels;
    unsigned dark_lit;                /* the rooms the last composition kept dark and showed in clear past their edge */
    unsigned dark_stray;              /* and those it lit on a side where nothing in clear stands beyond */
    int have_hidden_places;
    uint8_t hidden_group;
    uint64_t hidden_epoch;
    uint32_t hidden_places[8], hidden_now[8];
    uint32_t shown_places[8], shown_now[8];   /* the rooms of that group the last composition, and the one under way, drew in clear or fading in */
    uint32_t referenced[8];           /* the rooms of that group that were the reference in that epoch */
    unsigned hidden_count;            /* the rooms drawn dark by the composition under way */
    struct { uint8_t room; uint32_t since; } reveals[8];
    unsigned reveal_count;
    uint32_t bare_places[8], bare_now[8];   /* the rooms of that group the last composition, and the one under way, laid dark with no pixels yet */
    struct { uint8_t room; uint32_t since; } edge_fades[8];   /* the rooms kept dark whose edge comes in since their pixels came, from that frame */
    unsigned edge_fade_count;
    unsigned edge_fades_counted;      /* edges that came in so */
    unsigned hidden_frames;           /* world frames with a room kept dark */
    unsigned hidden_rooms_max;        /* the most rooms kept dark in one frame */
    unsigned reveal_fades;            /* rooms that faded in, once visited */
    unsigned unvisited_reference;     /* frames of normal play, the first after a transition aside, whose reference room was not visited */
    uint32_t unvisited_reference_first;   /* the first of them, plus one; 0 none */
    uint8_t unvisited_reference_group, unvisited_reference_room;
    unsigned reference_settled;       /* compositions of normal play in a row, the last one's included */
    unsigned routed_delivered;        /* answers that were not the grid's neighbour: what the game routes itself */
    /* Learned from the ghost's own answers: a candidate room whose direction
     * came back as another room than the grid's neighbour.  A room of
     * mapTransitionGroupTable routes only under the game's own condition
     * (Ages' forest scrambler stops once the forest is unscrambled), which
     * the host does not read: it asks, and believes the answer. */
    uint8_t routes_elsewhere[8][256];   /* by room: a bit by direction; in a dungeon's groups, the directions whose
                                         * run from the room came back as another room than the layout's (ev_note_dungeon_answer) */
    unsigned plain_shown_frames;      /* frames a neighbour holding a fade's palettes was drawn in the band */
    unsigned text_box_frames;         /* frames a text box was moved to the middle of the band */
    unsigned text_box_trail;          /* compositions left where the box is still the box after the game's text flag fell */
    unsigned host_text_box_trail;     /* the same for the box the host draws */
    uint32_t host_text_box[ORACLES_TEXT_BOX_WIDTH_MAX * ORACLES_TEXT_BOX_HEIGHT_MAX];   /* the box the host drew last */
    OraclesTextBoxModel host_text_box_model;   /* and what it drew it from */
    OraclesTextBoxSource host_text_box_source;
    int host_text_box_drawn;
    unsigned wide_pixels, wide_lines;    /* the box the host draws in the surface (oracles_enhanced_view_set_text_box), 0 for the core's */
    int wide_shown;                      /* the last composition drew it, at (wide_x, wide_y) in the surface */
    int32_t wide_x, wide_y;
    OraclesEnhancedHostTextBox wide_box;
    unsigned wide_frames_world, wide_frames_framed;   /* compositions that drew it, by mode */
    unsigned wide_uncovered;             /* compositions of a text whose box the host could not draw: the core's shown */
    unsigned wide_scale;                 /* the scale the last composition drew the host's box at */
    unsigned text_size;                  /* Text size: ORACLES_ENHANCED_TEXT_* */
    int large_menus;                     /* the framed core shown alone (menus=large): its box enlarged by the presenter, at every size */
    int enlarged_noted, enlarged_bottom; /* the box at its size at enlarged_rect in the surface, which the presenter enlarges with Large */
    int enlarged_framed;                 /* over the framed core: XLARGE the presenter's too with the large menus */
    unsigned enlarged_width;             /* the width its scale is chosen for (box_scale, framed_scale) */
    int32_t enlarged_rect[4], enlarged_src[2];   /* (x, y, w, h); the core image's pixels it shows, the game's box */
    int enlarged_from_core;
    unsigned scaled_trail;               /* the frames after a text, the game's box read without the host's lines */
    int scaled_shown;                    /* the last composition drew the game's box from the core's image at twice its size, */
    int32_t scaled_x, scaled_y, scaled_src_x, scaled_src_y;   /* at (x, y) in the surface, from (src_x, src_y) in the core's image, */
    unsigned scaled_w, scaled_h;         /* that many pixels of it */
    unsigned scaled_frames_world, scaled_frames_framed;   /* compositions that drew a box twice as large, by mode */
    int above;                           /* the box to draw above all in the world band: 1 the core's enlarged, 2 the host's */
    OraclesEnhancedHostTextBox above_box;
    unsigned above_scale, above_size[2];
    int above_lower;                     /* the game drew its box in the lower half of its screen */
    int32_t above_source[2], above_at[2];   /* the core image's pixels it enlarges; its top-left in the surface */
    /* The last world frame's box, for a change of Text size from the pause (oracles_enhanced_view_redraw_text_box): its
     * cells and its place, and the band under every size it can take there, before the box was drawn. */
    int box_kept;
    uint8_t box_cells[TEXT_BOX_ROWS][TEXT_BOX_COLS];
    unsigned box_rows, box_cols;
    int32_t box_camera_x, box_dx, box_dy;
    int box_rect[4];
    int box_wide;
    OraclesEnhancedHostTextBox box_host;
    int32_t box_under_x, box_under_y;
    unsigned box_under_w, box_under_h;
    uint32_t box_under[ORACLES_ENHANCED_MAX_WIDTH * BOX_UNDER_LINES];
    unsigned box_fixed_from;             /* the sub-pixel camera's rects held still before the box's, the last of them as it stood */
    uint32_t box_fixed_last[4];
    uint32_t curtain_colour;          /* its colour, read in the core's image while the window still shows it */
    int curtain_colour_valid;
    uint8_t animated_tileset_gfx;    /* the tileset the counts above were seen under */
    unsigned tiles_settling;         /* frames of play left after a load, where a change is the room's graphics and not an animation */
    /* The game's palette fade as displayed: the live palettes against the
     * tileset's base palettes, the offset the palette thread has applied
     * so far, to apply to the other rooms. */
    int fade_effective;
    /* A scene's tint (ev_track_scene_tint): the palettes a cutscene shows
     * instead of the room's own (the night of Nayru's possession), as a
     * colour transform from the palettes the room's load gives to those, to
     * apply to the other rooms.  `tint_changed`: the palettes it changed;
     * `tint_slots`: those the transform explains. */
    int scene_tint;
    int transition_mix;                /* the palette thread mixes the palettes of a scroll's two rooms, or left their mix on screen */
    unsigned transition_mix_room;      /* the room (group << 8 | room) it mixes in */
    uint32_t tint_fade_at;             /* the last frame with a fade, a scroll or that mix */
    OraclesTintMemory tint_memories[ORACLES_TINT_MEMORIES];   /* by room, its own palettes a tint was taken from, kept while the scene lasts */
    uint32_t tint_epoch;               /* the observation's epoch they were kept in */
    uint8_t tint_slots, tint_changed;
    uint8_t tint_reference[64], tint_scene[64];
    int32_t tint_coefficients[12];     /* by output channel: red, green, blue and a constant, in 1/1024 */
    uint64_t tint_key;
    unsigned scene_tint_frames;        /* frames composed under a scene's tint */
    uint32_t scene_tint_first, scene_tint_last;
    /* The hotbar of the item hotkeys (view_hotbar.c). */
    int hotbar_shown;
    int hotbar_hooked;               /* the bar's reload of its icons hooked for the hotbar */
    int hotbar_look;                 /* OraclesHotbarLook laid out with the bar, this frame */
    unsigned hud_top;                /* the surface's line where the status bar stands this frame: 0, or the framed drawn-back surface's centred image's */
    OraclesEnhancedHotbar hotbar;
    unsigned hotbar_refusals_seen[ORACLES_ENHANCED_HOTBAR_SLOTS];
    uint32_t hotbar_refused_until[ORACLES_ENHANCED_HOTBAR_SLOTS];
    struct { uint8_t item, variant; unsigned frames; int verified, pictured; } hotbar_on_button[2];   /* how long B and A have held the same item */
    uint16_t (*hotbar_icons)[HOTBAR_ICON_VARIANTS][256];                      /* by item and variant (0: none); NULL until the first capture */
    uint8_t hotbar_have_icon[ORACLES_GUEST_ITEM_LABELS][HOTBAR_ICON_VARIANTS];
    uint8_t hotbar_icon_sought[ORACLES_GUEST_ITEM_LABELS][HOTBAR_ICON_VARIANTS];   /* looked for in the ROM's tables since the last change */
    uint8_t hotbar_icon_found_once[ORACLES_GUEST_ITEM_LABELS][HOTBAR_ICON_VARIANTS];   /* found there at least once: the distinct icons counted */
    int hotbar_icons_stale;                                                   /* giveTreasure ran: an item may have changed level, and icon */
    unsigned hotbar_icons_captured, hotbar_icons_shown, hotbar_icons_decoded;   /* decoded: distinct icons found in the ROM's tables */
    unsigned hotbar_icons_refound;   /* icons found again after the bar reloaded its icons or a treasure was given */
    /* What the harness checks: each icon against the core's own image, and the surface
     * outside the four slots before and after they are drawn. */
    int hotbar_verify;
    int8_t hotbar_icon_origin[ORACLES_GUEST_ITEM_LABELS][HOTBAR_ICON_VARIANTS][2];   /* where the icon's corner stands from the sprites' left edge, and from the top line */
    /* found in the ROM's tables: the columns the bar moves the sprites, and what it draws beside them (mode, treasure);
     * a captured icon has mode $ff, nothing beside it */
    uint8_t hotbar_icon_display[ORACLES_GUEST_ITEM_LABELS][HOTBAR_ICON_VARIANTS][3];
    unsigned hotbar_pictures_checked, hotbar_picture_wrong;   /* the game's look against the bar's B or A, item on it */
    unsigned hotbar_icons_checked, hotbar_icon_wrong, hotbar_outside_gutters;
    int hotbar_drawn;                /* the frame just composed drew it */
    int hotbar_framed;               /* this frame shows the core's image framed (a menu, a cutscene), a room's load apart */
    int void_shown;                  /* this frame's game image one colour, the whole surface that colour (oracles_enhanced_compose_void) */
    unsigned hotbar_fade_checked;     /* frames of a fade or a flash its icons were checked against the bar's own */
    OraclesEnhancedBarLayout bar_shown_layout;   /* the status bar's layout last shown (ev_status_bar_shown) */
    /* The status bar drawn full width (hud=full, and laid out): the gutters' colours of the last composition, line by
     * line, the world frames that filled a line at least, and the lines of those frames left to the border. */
    int hud;                         /* OraclesEnhancedHud */
    uint32_t hud_fill[2u * ORACLES_ENHANCED_HUD_HEIGHT];
    unsigned hud_frames, hud_lines_kept;
    /* The status bar laid out (hud=wide, view_hud.c): the last composition's blocks, the layout last laid out, whether
     * the tightened B and A are known (Biggoron's sword frames them either way), and the world frames counted. */
    int hud_laid;
    OraclesEnhancedHudPlace hud_place;
    OraclesEnhancedBarLayout hud_layout;
    int hud_tight_known, hud_tight;
    unsigned hud_wide_frames, hud_wide_centred, hud_wide_one_row;
    unsigned hud_layout_frames[ORACLES_ENHANCED_BAR_BIGGORON + 1u], hud_layout_shown[ORACLES_ENHANCED_BAR_BIGGORON + 1u];
    /* The status bar floating (hud=floating, view_floating.c): the panels the last composition drew, each block's fade
     * (FLOATING_FADE steps, by kind and the pad's slot), the rectangles the touch controls take, and the frames counted:
     * those with panels, with the whole bar in one, with the pad's tiles, with a panel faded for a text. */
    uint32_t floating_rects[ORACLES_ENHANCED_FLOATING_PANELS][4];
    unsigned floating_shown[ORACLES_ENHANCED_FLOATING_PANELS];       /* each panel's share drawn, of 256 */
    int32_t floating_sources[ORACLES_ENHANCED_FLOATING_PANELS][6];   /* the bar's block each shows whole, x, y, w, h, and where (w 0: none) */
    unsigned floating_count;
    uint8_t floating_fade[10];
    int32_t floating_avoid[4][4];
    unsigned floating_avoid_count;
    int floating_neutral;
    /* Their look (oracles_enhanced_view_set_floating_look): the pad drawn ABXY, the opacity in percent (0: the default 80),
     * B and A and the pad at the bottom-right; their size, ORACLES_FLOATING_NORMAL, _SMALL or _MEDIUM. */
    int floating_abxy, floating_right;
    unsigned turbo_mark;             /* oracles_enhanced_view_set_turbo_mark's speed, 0 none */
    /* The mark the last composition drew: 0 none, 1 in the surface, 2 in the panels' layer (its rect the drawn one at
     * turbo_drawn_index); the pixels it covered there, x, y, w, h, to lift it again. */
    int turbo_drawn;
    int floating_hidden;             /* oracles_enhanced_view_hide_floating */
    unsigned turbo_drawn_index;
    int32_t turbo_rect[4];
#define ORACLES_ENHANCED_TURBO_UNDER 275u
    uint32_t turbo_under[ORACLES_ENHANCED_TURBO_UNDER];
    unsigned floating_size;
    unsigned floating_opacity;
    uint32_t *floating_layer;        /* with the sub-pixel camera: the panels apart, premultiplied, the size of the surface */
    uint32_t floating_layer_w, floating_layer_h;   /* or twice it at half the game's scale, four thirds of it at three quarters */
    int floating_layered;            /* this frame's panels are in it, each within its rect of floating_drawn (x, y, w, h) */
    uint32_t floating_drawn[ORACLES_ENHANCED_FLOATING_PANELS][4];
    uint8_t floating_drawn_anchor[ORACLES_ENHANCED_FLOATING_PANELS];
    unsigned floating_drawn_count;
    unsigned floating_quarters;      /* a pixel of the panels in quarters of the game's (oracles_floating_quarters): 2, 3, or 4 */
    float floating_screen_scale;     /* the scale the screen shows the view at (0: unknown, as twice); under twice, the near view's panels B and A alone, in the surface */
    unsigned hud_recomposed;         /* frames composed again for a change of the status bar from the pause */
    unsigned floating_frames, floating_whole_frames, floating_pad_frames, floating_faded_frames;
    unsigned floating_label_frames;   /* a tile with an item's label for its picture */
    unsigned floating_blurb_frames;   /* compositions whose panels left the area blurb's pixels to it */
    unsigned floating_blurb_pixels;   /* the panels' pixels left so, all of them */
    int floating_put_half;            /* a panel being drawn at half the game's scale: */
    int32_t floating_put_rect[4];     /* its rectangle in the layer */
    float floating_put_at[4];         /* and its place on the surface (oracles_floating_surface_place) */
    unsigned floating_put_cut;        /* the panels' pixels left to the blurb in this drawing */
    /* The last composition's panels as it drew them, for its text box drawn again (ev_floating_again): what it read of
     * the bar and the hotbar, each block's fade as it left it, and the surface under the panels before them (none when
     * they are in the layer). */
    struct ev_floating_frame *floating_frame;
    uint8_t floating_fade_kept[10];
    uint32_t *floating_under;
    size_t floating_under_size;
    int floating_under_kept;
    /* The Maku tree stands in the reference room (an INTERAC_MAKU_TREE, $87, both games), sampled in normal play
     * and in an arrival that is not a scroll; ref_maku_arrival: set by that arrival, which may still undo it. */
    int ref_maku, ref_maku_arrival;
    int maku_pending;            /* the frame waits for the tree's first update, shown as the load's (ev_maku_pending) */
    unsigned maku_pending_run;   /* the frames of that wait so far, counted up to ORACLES_ENHANCED_MAKU_WAIT + 1 */
    uint8_t ref_maku_group, ref_maku_room;
    int have_view;
    unsigned faded_run;   /* the frames washed out by a fade running up to the last one composed, counted up to ORACLES_ENHANCED_SETTLE_RUN (oracles_enhanced_camera_unseen) */
    int framed_load;                 /* the last composition framed a room's load: not enlarged with the large menus */
    int enlarged_before;             /* the composition before it was framed and not a load's: enlarged with the large menus */
    /* A room's load under the world's HUD band (view_mode.c): whether the last composition drew one, the place of the
     * game area in the surface (the last world frame's, or the load's), whether a place is held, and the frames counted. */
    int load_band, load_area_held;
    int32_t load_area_left, load_area_top;
    unsigned load_band_frames, load_blank_frames;
    int have_last_ref, have_came_from;
    uint8_t last_ref_group, last_ref_room, came_from_room;
    uint64_t last_ref_epoch;
    OraclesGhostDirection came_from_dir;    /* from the reference room toward it */
    unsigned last_scroll_dir;               /* the direction of the last scroll seen, the game's */
    int have_last_scroll_dir;
    /* which key bytes dropped entries, and how often: the invalidation in figures */
    uint16_t drop_addr[DROP_LOG];
    unsigned drop_count[DROP_LOG];
    unsigned drops;
    /* the coarse list (oracles_ghost_key_coarse_ranges) as last seen in normal play, and the caches it threw */
    uint8_t coarse[ORACLES_GHOST_COARSE_BYTES];
    size_t coarse_len;
    unsigned coarse_drops;
    unsigned failure_reasons[5];
    char failure_log[512];           /* the wrong rooms: "from>expected=got" */
    /* the cache key of the live instance */
    OraclesGhostKeyRange key[ORACLES_GHOST_KEY_RANGES];
    unsigned key_count;
    /* the colour table of the live pipeline, for the renders */
    uint32_t colours[ORACLES_PPU_COLOURS];
    int colours_pipeline;
    /* the identity table: a render through it holds RGB555 colours, for the
     * captures the compose fades and converts itself (compositor.h) */
    uint32_t raw_colours[ORACLES_PPU_COLOURS];
    /* a large room: its whole terrain from the live BG map, rendered each frame */
    uint32_t strip[LARGE_ROOM_W * ORACLES_PPU_HEIGHT];
    uint32_t strip_raw[LARGE_ROOM_W * LARGE_ROOM_H];      /* the whole room, 240x176, RGB555 */
    uint32_t strip_area[LARGE_ROOM_W * LARGE_ROOM_H];     /* the same in the live pipeline */
    int strip_valid;
    /* The last whole render of a large room in normal play: the room being
     * left during a scroll (the live map is then rewritten row by row). */
    uint32_t large_capture[LARGE_ROOM_W * LARGE_ROOM_H];
    int large_capture_valid;
    int32_t large_capture_left, large_capture_top;
    uint64_t large_capture_epoch;
    int large_capture_pipeline;
    uint8_t large_capture_group, large_capture_room;
    /* The room left by the last scroll, as Link left it, drawn at its place
     * in the same epoch until the ghost's room stands there, a room it opens
     * onto (ev_dungeon_neighbour). */
    uint32_t large_prev[LARGE_ROOM_W * LARGE_ROOM_H];
    int large_prev_valid;
    uint8_t large_prev_group, large_prev_room;
    int large_prev_drawn;            /* the composition under way drew the ghost's room there */
    /* The rooms of a dungeon the band drew around a large room the frame before, at their places: one the room in play
     * no longer opens onto (a scroll's end made a side room of the room left a corner) stays drawn there while the band
     * shows it, instead of leaving black at once. */
    ev_dungeon_place dungeon_drawn[DUNGEON_DRAWN];
    unsigned dungeon_drawn_count;
    ev_dungeon_frame dungeon_drawn_under;
    unsigned dungeon_held_frames;    /* world frames that drew one so */
    unsigned dungeon_held_cleared;   /* the list dropped as a direction of the dungeon was found to lead elsewhere */
    unsigned dungeon_held_veiled;    /* world frames that drew one so under a veil (Unvisited rooms) */
    uint32_t popup_frame[ORACLES_PPU_WIDTH * ORACLES_PPU_HEIGHT];   /* the LCD frame rendered again by the software PPU: without the blurb's sprites, those that appear, or a text box */
    blurb_drawing blurb_drawings[BLURB_DRAWINGS];
    unsigned blurb_drawings_head;
    uint64_t blurb_mask;             /* this frame's OAM entries that are the blurb's (bit per entry) */
    unsigned link_unshown_frames;    /* scroll frames with Link to draw, none of him on the screen nor drawn past its edge */
    unsigned link_built_frames;      /* scroll frames he was drawn from his fields, the game writing none of his sprites */
    unsigned link_chained_frames;    /* of them, frames that chain two scrolls (ob->scroll_chained) */
    unsigned link_chained_unshown;   /* and of those, frames none of his pixels landed in the band */
    unsigned link_chained_pixels;    /* the pixels of him drawn so this frame */
    unsigned link_left_line_frames;  /* frames his left column was drawn from the hidden column x 0, Link on the room's left line */
    band_background backgrounds[SLOTS + 4u];   /* this composition's sources, in its order (the first on top) */
    band_background window_background;   /* and the core's window: the live VRAM, SCX and SCY those the frame was drawn with,
                                          * LCDC, WY and WX the game's committed ones (wGfxRegs3) */
    unsigned background_count;
    unsigned sprite_hidden_pixels;   /* pixels of sprites past the window's edge left under a background with priority */
    unsigned sprite_hidden_frames;   /* frames with some */
    int edge_link_made;              /* this frame's edge overlay drew sprites of his the OAM does not hold (a column, or all of him) */
    int edge_link_built;             /* all of him, from his fields */
    int link_drawn;                  /* this frame's Link: 0 none, 1 from the OAM, 2 built from his fields; at link_drawn_x, _y of the game area, his sprites' top left */
    int link_drawn_x, link_drawn_y;
    /* The objects of a large room beyond the game's window: at each drawing
     * of the game in a large room, every object's
     * sprites built from its fields and the game's data, kept with the wOam
     * the game wrote, to be found again by the OAM on screen. */
    large_object_frame large_objects[LARGE_OBJECT_FRAMES];
    unsigned large_objects_head;
    unsigned animation_steps;        /* the game's animation steps since the last composition (updateAnimations' entries) */
    int animation_steps_counted;     /* its hook is armed: the count stands for the steps */
    unsigned large_objects_first;    /* hOamTail / 4 at the entry of the drawing under way */
    unsigned large_objects_drawn;    /* objects the game drew since the entry of drawAllSprites */
    uint64_t large_objects_entries;  /* this composition's: the OAM entries the large room's overlay draws, which the edge overlay leaves */
    int large_objects_listening;
    void *run_plan;                  /* the plan of the ghost's runs, rebuilt each frame (view_ghost.c) */
    void *sea_plan;                  /* Ages: the plan of the same place on the other side of the sea, run when the first has nothing to run */
    int level_change;                /* the group a run from the live state crosses the sea's surface to first, -1 none */
    uint8_t keep_group, keep[PLAN_ROOMS];   /* the other plan's rooms, which a slot taken for this one does not take */
    unsigned keep_count;
    unsigned sea_runs;               /* runs started across the sea's surface, ahead of a dive or a return to it */
    unsigned large_object_sprites_drawn;   /* sprites drawn beyond the window, over the run */
    unsigned large_object_frames_unmatched;  /* compositions in a large room whose OAM on screen matched no drawing kept */
    uint32_t large_entry_shown_at;   /* the frame the large room's entry was last drawn in its place, a scroll into it just ended */
    int large_entry_camera_x, large_entry_camera_y;   /* its ghost's window in the room, where its objects stand */
    const entry *large_entry_drawn;     /* that entry, for its objects' records, valid in the composition that drew it */
    int large_after_scroll;          /* a scroll into the large room in play ended, and no drawing kept has matched the OAM on screen since */
    unsigned large_scroll_people_frames;   /* with the harness's check: frames of it with objects beyond the window in the drawing the game just made */
    unsigned large_scroll_people_missing;  /* of them, frames with one not found at its place in the band */
    unsigned large_entry_beyond_people;    /* with the harness's check: people beyond the game's window at a scroll's end, standing as the entry captured them */
    unsigned large_entry_beyond_missing;   /* of them, those the entry's render, shown through the scroll, lacks */
    unsigned large_entry_beyond_moved;     /* and those the entry drew past the window that the game draws elsewhere or in another pose, not judged otherwise */
    uint8_t entry_extra_keys[ORACLES_OBJECT_RECORDS];   /* with the harness's check: the objects (kind << 4 | slot) the entry shown at a scroll's end drew past the ghost's window */
    uint8_t entry_extra_seen[ORACLES_OBJECT_RECORDS];   /* and whether a drawing of the game has had them since */
    unsigned entry_extra_count;
    uint32_t entry_extra_since;
    uint8_t entry_extra_group, entry_extra_room;
    unsigned large_entry_extra;      /* of those, the objects no drawing of the game had in the frames after: drawn by the entry, absent from the game */
    unsigned entry_extra_drawings;   /* the game's drawings of that room kept since */
    uint8_t entry_keys[ORACLES_OBJECT_RECORDS];   /* ev_entry_live_key: the live object paired with each of an entry's, for one frame */
    const void *entry_keys_of;
    uint32_t entry_keys_at;
    /* The room a transition enters, and the pose each of its live objects took when the game created it in the
     * scroll (by live object, kind and slot; 0 not yet): by record of that entry, the pose its render draws instead
     * of its capture's (0: the capture's), ev_entry_live_poses. */
    const entry *entry_poses_of;
    int entry_poses_active;
    uint8_t entry_poses_group, entry_poses_room;
    uint16_t entry_created_pose[4][16];
    uint16_t entry_live_pose[ORACLES_OBJECT_RECORDS];
    uint8_t entry_live_lower[ORACLES_OBJECT_RECORDS];     /* and where: a puddle's pixel lower or not, as the capture */
    uint8_t entry_live_own[2][ORACLES_OBJECT_RECORDS];    /* the own entries of its capture's pose in the frame kept and the one before */
    uint8_t entry_live_before[ORACLES_OBJECT_RECORDS];    /* whether the frame kept before draws it, as the capture does */
    unsigned entry_live_count;                            /* how many records take a created pose */
    /* The entered room's OAM as last composed with those poses (compose): where each tag's entries
     * stand in it and how many, for the frame kept (0) and the one before (1); `created_tags_of` NULL when no tag moved. */
    const entry *created_tags_of;
    uint8_t created_tag_first[2][ORACLES_SPRITE_TAGS], created_tag_count[2][ORACLES_SPRITE_TAGS];
    /* A render of that room's entry whose records changed pose since the last (by record), for the composition to
     * count those it showed (ev_entry_count_switches). */
    const entry *pose_switch_entry;
    uint8_t pose_switched[ORACLES_OBJECT_RECORDS];
    unsigned large_entry_pose_switches;   /* the frames one of them was in the band shown */
    /* With the harness's check, through a transition into a small room: by record of its entry, whether a person it
     * drew past the game's window has been judged, and found in another pose than its live twin's (ev_check_small_entry_poses). */
    uint8_t small_judged[ORACLES_OBJECT_RECORDS], small_wrong[ORACLES_OBJECT_RECORDS], small_unjudged[ORACLES_OBJECT_RECORDS];
    uint16_t small_drawn[ORACLES_OBJECT_RECORDS];   /* by record, the pose its render last showed past the window */
    int small_scroll_judged, small_scroll_wrong;
    unsigned small_entry_scrolls;        /* transitions into a small room with such a person */
    unsigned small_entry_people;         /* the persons judged, once a transition */
    unsigned small_entry_pose_wrong;     /* of them, those drawn in another pose than the game holds them in */
    unsigned small_entry_wrong_scrolls;  /* the transitions with one at least */
    unsigned small_entry_wrong_frames;   /* the frames that showed one */
    unsigned small_entry_pose_switches;  /* the frames a person shown past the window changed pose in the entry's render */
    unsigned small_entry_pose_unjudged;  /* the persons, once a transition, its render drew in neither pose */
    unsigned large_entry_edge_sprites;     /* with the harness's check: sprites of a large room's entry across the ghost's window's edge, at its renders */
    unsigned large_entry_edge_object_pixels;   /* the pixels of objects past that edge, the ghost's OAM rendered again by the PPU shifted onto them */
    unsigned large_entry_edge_object_wrong;    /* of them, those the entry's render does not show */
    unsigned large_entry_edge_background_wrong;   /* and the background's pixels there that differ */
    unsigned large_entry_people;     /* objects a large room's entry drew, looked for at their place in the room (check_large_entry_people) */
    unsigned large_entry_people_off; /* of them, those not found there */
    unsigned large_entry_off_renders; /* renders with one at least */
    int blurb_built_x;               /* its x when the OAM on screen was built */
    uint8_t blurb_built_y;           /* and its y */
    int blurb_built_camera_x;        /* the camera that OAM placed it by */
    int blurb_shown;                 /* the OAM on screen holds the blurb: built while it was there */
    int blurb_cover_on;              /* the blurb drawn apart this composition, on the surface: */
    int32_t blurb_cover_x, blurb_cover_y;   /* the top left of its box of BLURB_COVER_W x BLURB_COVER_H */
    uint32_t blurb_cover[BLURB_COVER_H];    /* its pixels drawn, a bit a column of the box */
    uint32_t blurb_colour[BLURB_COVER_H][BLURB_COVER_W];   /* and their colours */
    int large_was_in_scroll;         /* the last composition, a world one, was inside a large room's scroll */
    int large_room_bare;             /* this composition draws nothing of the large room past the game's window (its scroll's end without its entry) */
    uint64_t large_scroll_epoch;     /* its epoch */
    int32_t large_prev_left, large_prev_top;
    uint64_t large_prev_epoch;
    int large_prev_pipeline;
    /* scratch for the live renders of the neighbours */
    uint8_t hybrid_vram[0x4000];
    uint32_t hybrid_frame[ORACLES_PPU_WIDTH * ORACLES_PPU_HEIGHT];
    /* the room Link is in, rendered from the live VRAM before a scroll: what
     * the game's window leaves behind during the scroll, when the cache has
     * no entry for that room yet */
    uint32_t source_area[ORACLES_GHOST_AREA_WIDTH * ORACLES_GHOST_AREA_HEIGHT];   /* read through ev_source_area */
    /* drawn when it is read: the capture keeps the inputs of its render (the VRAM and the BG palettes in
     * source_vram and source_palettes) */
    int source_area_pending;
    OraclesPpuRegs source_render_regs;
    uint8_t source_oam[160], source_obj_palettes[64];
    OraclesSpriteTag source_tags[ORACLES_SPRITE_TAGS];   /* the tags of its objects' sprites in source_oam */
    unsigned source_tag_count;
    OraclesObjectRecord source_objects[ORACLES_OBJECT_RECORDS];
    unsigned source_object_count;
    int source_valid;
    uint8_t source_group, source_room;
    int32_t source_left, source_top;
    uint64_t source_epoch;
    int source_pipeline;
    unsigned uncovered;              /* world-band pixels without a source in the last composed frame */
    unsigned uncovered_edges;        /* and the sides of the part shown whose edge had some (OraclesEnhancedCompose) */
    /* The rooms the last world frame drew in clear, by their place in the world, and its epoch: one of them the next
     * frame no longer draws, leaving its place shown black, was dropped in view (oracles_enhanced_view_rooms_dropped). */
    struct { int32_t left, top, width, height; } drawn_rects[SLOTS + 4u];
    unsigned drawn_rect_count;
    int drawn_rects_valid;
    uint64_t drawn_rects_epoch;
    unsigned rooms_dropped_frames, rooms_dropped_max;
    char rooms_dropped_list[160];
    unsigned off_camera_frames;      /* frames the game drew its area elsewhere than its camera: framed */
    unsigned world_off_camera_frames;   /* world frames a cutscene drew elsewhere than its camera (oracles_enhanced_view_world_off_camera_frames) */
    unsigned wave_frames;            /* frames the game scrolled its area line by line (under water, the strange force): shown in the band, waves and all */
    unsigned sway_frames;            /* of those, frames of a room shown whole, its waves held (oracles_enhanced_view_sway_frames) */
    int32_t sway;                    /* this frame's part common to the lines taken off, without the game's sine */
    int wave_held;                   /* this frame's waves held to the room shown whole: the core's image drawn again (ev_sway_window) */
    int16_t held_shift[ORACLES_ENHANCED_AREA_HEIGHT];   /* their scroll across, line by line, from the game's sine */
    const int16_t *shown_shift;      /* the shifts the band shows this frame: line_shift or held_shift */
    int waves_continued;             /* this frame's waves drawn through a scroll the game stopped them for */
    unsigned continued_wave_frames;
    uint32_t sway_window[ORACLES_PPU_WIDTH * ORACLES_PPU_HEIGHT];   /* the core's image, its background drawn again without it */
    unsigned shake_frames;           /* frames the game shook its screen (updateScreenShake): shown in the band, shaken whole */
    unsigned shake_history;          /* bit n: the shake under way n + 1 observations ago (the image on screen shows the registers of a logic run one or more observations before) */
    int16_t line_shift[ORACLES_ENHANCED_AREA_HEIGHT], line_shift_y[ORACLES_ENHANCED_AREA_HEIGHT];   /* this frame's per-line scroll, less the camera's */
    int have_wave;
    int wave_lines;                  /* the lines' scrolls differ (the waves, the strange force), where a shake moves them all alike */
    /* The tile animation of a scroll, run by the view alone (view_scroll.c). */
    int scroll_decided, scroll_running;
    OraclesScrollAnimation scroll;
    EvScrollClock scroll_clock;
    unsigned scroll_gap_last, scroll_tiles_off_last, scroll_version;
    int scroll_wrote;                /* the view's streams have written an image this scroll */
    uint8_t play_tileset_gfx, play_tileset_animation;   /* the live room's in normal play, before the scroll loads the next */
    int have_play_tileset;
    int shown_active;                /* this frame draws the live tileset with the view's tiles */
    uint8_t scroll_images[2u * TILE_DATA_BYTES];   /* the images the view's streams wrote, in their tiles */
    uint8_t scroll_begin_tiles[2u * TILE_DATA_BYTES];   /* the live tile data when the scroll froze the animation */
    uint8_t shown_tiles[2u * TILE_DATA_BYTES];     /* the live tile data, the tiles the streams wrote taken from those images */
    uint8_t scroll_touched[2u * 384u / 8u], shown_animated[2u * 384u / 8u];
    uint8_t scroll_game_wrote[2u * 384u / 8u];   /* tiles the game has written since the freeze: its own again */
    uint32_t scroll_frame[ORACLES_PPU_WIDTH * ORACLES_PPU_HEIGHT];
    uint32_t scroll_window[ORACLES_PPU_WIDTH * ORACLES_PPU_HEIGHT];
    uint8_t source_vram[0x4000], left_vram[0x4000];            /* the VRAM of both banks, tiles and maps, the captures were drawn from */
    OraclesPpuRegs source_regs, left_regs;
    uint8_t source_palettes[64], left_palettes[64];
    uint32_t source_shown[ORACLES_GHOST_AREA_WIDTH * ORACLES_GHOST_AREA_HEIGHT], left_shown[ORACLES_GHOST_AREA_WIDTH * ORACLES_GHOST_AREA_HEIGHT];
    unsigned source_shown_version, left_shown_version;
    unsigned scrolls_animated, scrolls_still, scroll_landed, scroll_landed_off, scroll_gaps, scroll_gap_max, scroll_tiles_off;
    unsigned scroll_streams_run, scroll_window_pixels, scroll_tiles_given_back;
    unsigned scroll_pace[SCROLL_PACE_MAX + 1u];
    /* Link drawn in phase on a diagonal walk (view_phase.c). */
    int link_phase;                  /* enabled */
    unsigned phase_count;            /* positions kept, up to 3 */
    int32_t phase_x[3], phase_y[3];  /* Link's room-local position in 256ths, this observation's and the two before */
    uint64_t phase_epoch[3];
    uint8_t phase_room[3];
    int phase_latched;               /* the offset below is in use */
    int32_t phase_c;                 /* added to his y, in 256ths: his y steps on the frames his x does */
    int phase_dy, phase_last_dy;     /* this frame's and the last: Link drawn that many pixels below the game's sprite */
    uint64_t phase_mask;             /* his OAM entries on screen, to draw moved */
    unsigned phase_frames, phase_engaged_frames;
    /* The sub-pixel camera (view_phase.c): the band moved by the camera's fraction of a pixel at the screen's
     * resolution, Link and what he holds drawn apart, unmoved. */
    int subpixel;                    /* enabled */
    int sub_leaving;                 /* switched off during the game: on until the band and Link have given their fractions back */
    int32_t sub_x, sub_y;            /* this frame's, in 256ths of a pixel: the band drawn that much left and up */
    /* The fraction shown, kept from frame to frame: where the camera's fraction comes or goes (the reducer tracking or
     * not, Link drawn apart or not for a stretch), the band takes it up or gives it back by SUB_EASE a frame from where
     * it stood, never at once. */
    uint32_t sub_last_frame;
    uint64_t sub_last_epoch;
    int sub_have_last, sub_live;
    int32_t sub_last_x, sub_last_y, sub_raw_x, sub_raw_y;   /* the last frame's fraction shown, and the camera's */
    int32_t sub_camera_x, sub_camera_y;   /* the last frame's camera, whole pixels */
    unsigned sub_shake_hold;         /* frames left before the band takes a fraction again after a shake of the screen */
    /* The camera held where it stood at a scroll's start that opens an interior's room (ev_hold_camera), and what the
     * last frame composed in the world left for it (ev_hold_note). */
    int camera_held;
    int hold_have, hold_was_whole;   /* the last frame showed a room whole, in play */
    int hold_was_still;              /* the last frame stood in an interior's room, in play, the camera as on the frame before */
    uint8_t hold_group, hold_room;   /* the room of the last frame in play */
    uint32_t hold_frame;
    uint64_t hold_epoch;
    int32_t hold_camera_x, hold_camera_y;   /* the last frame's camera, whole pixels */
    int32_t sub_ease_x, sub_ease_y;  /* the fraction shown less the camera's, given back by SUB_EASE a frame */
    int32_t sub_link_x, sub_link_y;  /* Link's own fraction shown, his layer's place less his whole one, eased the same way */
    int sub_link_live;
    int32_t sub_link_last_x, sub_link_last_y, sub_link_raw_x, sub_link_raw_y, sub_link_ease_x, sub_link_ease_y;
    uint32_t sub_layer[SUB_LAYER_SIZE * SUB_LAYER_SIZE];   /* Link's pixels, 0 where none */
    uint32_t sub_patch[SUB_LAYER_SIZE * SUB_LAYER_SIZE];   /* the window without him under them, 0 elsewhere */
    uint8_t sub_pending[SUB_LAYER_SIZE * SUB_LAYER_SIZE];  /* his pixels past the window, which the edge overlay draws: taken once it has */
    uint32_t sub_fixed[ORACLES_ENHANCED_SUBPIXEL_FIXED][4];  /* the surface's rectangles shown unmoved (the text box, the area's name) */
    unsigned sub_fixed_count;
    int32_t sub_layer_x, sub_layer_y;   /* its top left in the surface */
    int32_t sub_layer_fx, sub_layer_fy;   /* and its move, in 256ths of a pixel right and down: Link's place less the band's */
    int32_t sub_lag_x, sub_lag_y;         /* of it, the whole pixels his sprites on screen lag his place by (drawn_lag), in 256ths */
    uint32_t sub_layer_w, sub_layer_h;
    unsigned sub_frames, sub_layer_frames, sub_refused_frames;
    unsigned sub_left_pixels, sub_wrong_pixels, sub_alike_pixels;   /* the checks of the layer (view_phase.c) */
    unsigned sub_covered_pixels;     /* his pixels another drawing covered after the layer was taken, left to the band */
    unsigned sub_unexplained_frames; /* frames the window rendered again did not explain around him: left to the band */
    uint64_t sub_taken;              /* the OAM entries the layer took, this frame's */
    int sub_ready;                   /* this frame may draw him apart: his layer taken, or none of him in the OAM to take it from */
    /* His sprites the edge overlay made without the OAM this frame (a column, or all of him), each pixel as it drew it:
     * its place in the band, the band's colour there before and its own; the settling takes them into the layer. */
    struct { int32_t x, y; uint32_t under, colour; } sub_made[SUB_MADE_PIXELS];
    unsigned sub_made_count;
    int sub_made_lost;               /* more than sub_made holds */
    unsigned sub_objects_left;       /* special objects near him at a fraction of their own, left to the band (an object a frame) */
};

#include "view_shared.h"   /* the functions the view's files share */

#endif
