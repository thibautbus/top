/* Composite savestate: the guest state of the core, the native
 * state of the host, and the versions that make them meaningful.  A state
 * whose versions do not match the running binary is refused with a message,
 * never silently reinterpreted.  The core serialises to and from memory; the
 * launcher owns the files, as it does for the SRAM.
 *
 * Layout, all integers little-endian:
 *   "ORACLESST" (9 bytes)  format version u32
 *   core version: u32 length, bytes           oracles_core_version(core)
 *   game: u32 length, bytes                    "ages" / "seasons"
 *   rom_sha1: u32 length, bytes
 *   mods: u32 length, bytes                    comma-separated ids of the mods and of the gameplay options that change the guest state (continuous-transitions), empty for none
 *   guest state: u32 length, bytes             SameBoy's own format
 *   host state: u32 length, bytes              empty in the Faithful profile
 *   mods' storage: u32 length, bytes           the mods' tables saved with the game's files and the live ones
 *                                              (engine/mods, oracles_mod_set_storage_save); absent from the
 *                                              states written before it, which read as empty
 *   transitions' state: u32 length, bytes      the continuous transitions' progress through the transition in
 *                                              progress (engine/gameplay, oracles_room_transition_save_state),
 *                                              empty without them; absent from the states written before it, which
 *                                              read as empty
 *   compact text's line: u32 length, bytes     the line the compact text composes when the state is taken within
 *                                              drawLineOfText (engine/game/guest, oracles_guest_compact_save_state),
 *                                              or the Chinese text's line and inventory scroll, or the Korean text's
 *                                              glyph pending; empty when there is none; absent from the states
 *                                              written before it, which read as empty
 *   text box state: u32 length, bytes          the host's lines of the text box (engine/game/guest,
 *                                              oracles_guest_text_box_save_state), empty without the host's text box;
 *                                              absent from the states written before it, which read as empty
 *   view's scroll: u32 length, bytes           what the Enhanced view knew of a scroll the state was taken in
 *                                              (engine/enhanced, oracles_enhanced_view_save_scroll_state), empty outside
 *                                              one and in Faithful; absent from the states written before it, which read
 *                                              as empty
 *
 * A field is read by its index, and nothing past the host state is needed to load one: a build that knows fewer
 * fields loads a state with more whole, its last fields left aside.
 */
#ifndef ORACLES_STATE_H
#define ORACLES_STATE_H

#include "core.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ORACLES_STATE_FORMAT 1u

typedef struct OraclesStateInfo {
    const char *game;       /* "ages" or "seasons" */
    const char *rom_sha1;
    const char *mods;       /* mods and gameplay options, comma-separated; "" when none */
    const uint8_t *host_state;
    size_t host_state_size;
    const uint8_t *mods_storage;   /* written only: read back by oracles_state_mods_storage */
    size_t mods_storage_size;
    const uint8_t *transition_state;   /* written only: read back by oracles_state_transition_state */
    size_t transition_state_size;
    const uint8_t *compact_text_state;   /* written only: read back by oracles_state_compact_text_state; the compact text's
                                          * open line, or the Chinese text's line and scroll (first byte 0x81) or the
                                          * Korean text's glyph pending (0x82), as oracles_guest_compact_save_state gives them */
    size_t compact_text_state_size;
    const uint8_t *text_box_state;     /* written only: read back by oracles_state_text_box_state */
    size_t text_box_state_size;
    const uint8_t *view_scroll_state;  /* written only: read back by oracles_state_view_scroll_state */
    size_t view_scroll_state_size;
} OraclesStateInfo;

/* Serialises a composite savestate into a buffer the caller frees. Returns 0, or -1 with a message. */
int oracles_state_serialize(OraclesCore *core, const OraclesStateInfo *info,
                            uint8_t **out, size_t *out_size, char *error, size_t error_capacity);

/* Checks the format, the core version, the game, the ROM and the mods against
 * `info`, then restores the guest state.  The host state is returned in a
 * buffer the caller frees (NULL when empty). Returns 0, or -1 with a message. */
int oracles_state_deserialize(OraclesCore *core, const OraclesStateInfo *info,
                              const uint8_t *data, size_t size,
                              uint8_t **host_state, size_t *host_state_size,
                              char *error, size_t error_capacity);

/* The host state of a composite savestate, read in place without loading
 * anything, for the host to judge before the core is touched: 0, `host_state`
 * pointing into `data` (NULL and 0 when empty), or -1 for a state that is not
 * one of this format. */
int oracles_state_host_state(const uint8_t *data, size_t size, const uint8_t **host_state, size_t *host_state_size);

/* The set of mods and gameplay options a savestate was made with, read the
 * same way into `mods`: 0, or -1 for a state that is not one of this format
 * or a set longer than `capacity`. */
int oracles_state_mods(const uint8_t *data, size_t size, char *mods, size_t capacity);
/* The core version a savestate was taken on ("sameboy-1.0.3", "mgba-..."), read without loading it.  0, or -1 when
 * the data is no savestate or the version does not fit. */
int oracles_state_core_version(const uint8_t *data, size_t size, char *version, size_t capacity);
/* The game ("ages", "seasons") and the ROM's SHA-1 a savestate was made with, read the same way. */
int oracles_state_game(const uint8_t *data, size_t size, char *game, size_t game_capacity, char *rom_sha1, size_t rom_capacity);

/* The mods' storage of a composite savestate, read in place: 0 with `storage` pointing into `data` (NULL and 0 when
 * empty or absent), or -1 for a state that is not one of this format. */
int oracles_state_mods_storage(const uint8_t *data, size_t size, const uint8_t **storage, size_t *storage_size);
/* The transitions' state of a composite savestate, read in place the same way. */
int oracles_state_transition_state(const uint8_t *data, size_t size, const uint8_t **transition_state, size_t *transition_state_size);
/* The compact text's open line of a composite savestate (or the Chinese or Korean text's state), read in place the same
 * way. */
int oracles_state_compact_text_state(const uint8_t *data, size_t size, const uint8_t **compact_text_state, size_t *compact_text_state_size);
/* The text box's state of a composite savestate, read in place the same way. */
int oracles_state_text_box_state(const uint8_t *data, size_t size, const uint8_t **text_box_state, size_t *text_box_state_size);
/* The Enhanced view's record of the scroll a state was taken in, read in place the same way. */
int oracles_state_view_scroll_state(const uint8_t *data, size_t size, const uint8_t **view_scroll_state, size_t *view_scroll_state_size);

#ifdef __cplusplus
}
#endif

#endif
