/* Item hotkeys: the gameplay policy of the inventory transaction.
 *
 * The mechanism: the two operations, computed on
 * a snapshot of the inventory (equip an item on a button; restore a button's
 * original item after a use), and the replay of the exchanges a route noted,
 * each applied at the write point of the frame it names after the guest has
 * checked that the two slots hold the items noted.  The live policy
 * (item_hotkeys_policy.c) adds four slots, the two modes, the `use` mode's
 * simulated press and the return of the button's own item. */
#ifndef ORACLES_GAMEPLAY_ITEM_HOTKEYS_H
#define ORACLES_GAMEPLAY_ITEM_HOTKEYS_H

#include "guest.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ORACLES_HOTKEY_NO_VARIANT 0xffu

/* Pure helpers, testable without a ROM. */
/* `equip` (item, variant or ORACLES_HOTKEY_NO_VARIANT, target slot B or A):
 * the exchange that puts `item` on `target` (from the storage as @equipItem,
 * or from the other button), and its variant when the item has one.  Returns
 * 1 with `op` filled (possibly an operation that changes nothing), 0 when
 * the item is in none of the game's slots. */
int oracles_item_hotkeys_equip(const OraclesGuestInventoryState *state, uint8_t item, uint8_t variant, unsigned target, OraclesGuestInventoryOp *op);
/* `restore` (button P, the used item X, the original item Y or 0, X's
 * variant before the use or ORACLES_HOTKEY_NO_VARIANT): gives P its item
 * back.  Returns 1 with `op` filled, 0 when the restore is void (P no longer
 * holds X, Y has left the slots, or no storage slot is empty for an empty Y). */
int oracles_item_hotkeys_restore(const OraclesGuestInventoryState *state, unsigned button, uint8_t used, uint8_t original, uint8_t used_variant, OraclesGuestInventoryOp *op);

/* Adds to `op` the writing of `item`'s variant when it has one, `variant` is given and differs from the current one. */
void oracles_item_hotkeys_ask_variant(const OraclesGuestInventoryState *state, uint8_t item, uint8_t variant, OraclesGuestInventoryOp *op);

/* One exchange a route noted, to apply at the write point of `frame`. */
typedef struct OraclesItemHotkeysEffect {
    uint32_t frame;
    OraclesGuestInventoryOp op;            /* expect set: the slots must hold what the route noted */
} OraclesItemHotkeysEffect;

typedef struct OraclesItemHotkeysStats {
    unsigned applied;                      /* exchanges applied */
    unsigned sounds, sounds_refused;       /* the route's sounds handed to the game at their frame, and those it refused */
    unsigned replay_mismatch;              /* noted exchanges the guest did not apply at their frame, whatever the reason */
    unsigned missed_write_point;           /* noted exchanges whose frame had no write point */
    unsigned verdicts[ORACLES_INVENTORY_VERDICTS];
    uint32_t first_mismatch_frame;
    OraclesGuestInventoryVerdict first_mismatch_verdict;
} OraclesItemHotkeysStats;

typedef struct OraclesItemHotkeysReplay OraclesItemHotkeysReplay;
/* Installs the replay on the guest; `effects` (sorted by frame, at most one a
 * frame) is copied.  NULL when the write point cannot be armed on this ROM. */
OraclesItemHotkeysReplay *oracles_item_hotkeys_replay_start(OraclesGuest *guest, const OraclesItemHotkeysEffect *effects, size_t count);
/* A sound a route noted, which the game is asked to play from the start of `frame` (its `sound` line). */
typedef struct OraclesItemHotkeysSound {
    uint32_t frame;
    uint8_t sound;
} OraclesItemHotkeysSound;
/* The route's sounds (sorted by frame), copied; -1 when the game's routines cannot be called on this ROM. */
int oracles_item_hotkeys_replay_sounds(OraclesItemHotkeysReplay *replay, const OraclesItemHotkeysSound *sounds, size_t count);
/* The start of `frame`, before the core runs it: the sounds of that frame are handed to the game, as the live policy
 * hands them. */
void oracles_item_hotkeys_replay_frame(OraclesItemHotkeysReplay *replay, uint32_t frame);
/* After a savestate load the route has diverged: nothing more is applied. */
void oracles_item_hotkeys_replay_stop_applying(OraclesItemHotkeysReplay *replay);
void oracles_item_hotkeys_replay_stats(const OraclesItemHotkeysReplay *replay, OraclesItemHotkeysStats *out);
void oracles_item_hotkeys_replay_stop(OraclesItemHotkeysReplay *replay);

/* ---- the live policy ----------------------------------------------------------------------- */

#define ORACLES_HOTKEY_SLOTS 4u
#define ORACLES_HOTKEY_PATIENCE 30u        /* write points a postponed request waits, and the quiet frames before a return */

/* `cycle`: no slot acts; the last two slots' keys put on A the previous and the next of the items Link carries. */
typedef enum OraclesHotkeysMode { ORACLES_HOTKEYS_OFF = 0, ORACLES_HOTKEYS_USE, ORACLES_HOTKEYS_EQUIP, ORACLES_HOTKEYS_CYCLE } OraclesHotkeysMode;
#define ORACLES_HOTKEY_CYCLE_PREVIOUS 2u   /* LB on a controller, by default */
#define ORACLES_HOTKEY_CYCLE_NEXT 3u       /* RB */
typedef enum OraclesHotkeyModifier { ORACLES_HOTKEY_PLAIN = 0, ORACLES_HOTKEY_BIND_B, ORACLES_HOTKEY_BIND_A } OraclesHotkeyModifier;
/* What a key did, for the launcher to say and to persist. */
typedef enum OraclesHotkeyOutcome { ORACLES_HOTKEY_IGNORED = 0, ORACLES_HOTKEY_TRIGGERED, ORACLES_HOTKEY_ASSIGNED, ORACLES_HOTKEY_EMPTIED } OraclesHotkeyOutcome;

typedef struct OraclesHotkeySlot {
    uint8_t set;
    uint8_t item;
    uint8_t variant;                       /* ORACLES_HOTKEY_NO_VARIANT when the item has none */
    uint8_t target;                        /* ORACLES_INVENTORY_SLOT_B or _A: the `equip` mode's button */
} OraclesHotkeySlot;

/* What a session records of the policy (the route's `equip`, `use`, `sound` and `throw` lines). */
typedef struct OraclesItemHotkeysSink {
    void (*applied)(void *opaque, const OraclesGuestInventoryState *before, const OraclesGuestInventoryOp *op);
    void (*use_started)(void *opaque, uint32_t frame, unsigned button_slot, uint8_t item);
    void (*sound)(void *opaque, uint32_t frame, uint8_t sound);   /* handed to the game at the start of `frame` */
    void (*throw_started)(void *opaque, uint32_t frame, unsigned button_slot);   /* a press that throws what Link holds */
    void *opaque;
} OraclesItemHotkeysSink;

typedef struct OraclesItemHotkeysLiveStats {
    unsigned requests, applied, uses, returns, returns_abandoned, dropped_postponed, dropped_refused;
    unsigned sounds;                   /* the game's equip sound, played for an item the `equip` mode equipped or a key took */
    unsigned throws;                   /* presses of the `use` mode that threw what Link held, apart from the uses */
    unsigned returns_pending;          /* still waiting when the figures are read */
    unsigned return_longest_delay;     /* write points the latest return came after its quiet spell was over */
    unsigned half_switches, half_cancelled;   /* switches of halves seen, and those that stopped a request or a press under way */
    unsigned dropped_by[ORACLES_INVENTORY_VERDICTS];   /* the condition that refused a request, or the last one that postponed it */
    OraclesGuestInventoryVerdict last_verdict;
} OraclesItemHotkeysLiveStats;

typedef struct OraclesItemHotkeys OraclesItemHotkeys;
/* `guest` may be NULL (tests drive the entries below by hand).  With a guest, installs the policy and listens to its
 * events; NULL when the write point cannot be armed on this ROM. */
OraclesItemHotkeys *oracles_item_hotkeys_start(OraclesGuest *guest, OraclesHotkeysMode mode);
void oracles_item_hotkeys_stop(OraclesItemHotkeys *hotkeys);
void oracles_item_hotkeys_set_sink(OraclesItemHotkeys *hotkeys, const OraclesItemHotkeysSink *sink);
void oracles_item_hotkeys_set_slot(OraclesItemHotkeys *hotkeys, unsigned n, const OraclesHotkeySlot *slot);
void oracles_item_hotkeys_slot(const OraclesItemHotkeys *hotkeys, unsigned n, OraclesHotkeySlot *out);
/* A slot's key went down or up.  Inventory open on its items and waiting: the key assigns the item under the cursor
 * (target A with BIND_A, B otherwise).  In play with a modifier: it assigns the item of that button.  Otherwise it
 * triggers the slot.  Needs the guest for the two assignments. */
OraclesHotkeyOutcome oracles_item_hotkeys_key(OraclesItemHotkeys *hotkeys, unsigned n, int pressed, OraclesHotkeyModifier modifier);
/* The joypad mask handed to the core for this frame: the player's, with the simulated press of the `use` mode.  At the
 * start of the frame, before the core runs it: a sound due is handed to the game here. */
unsigned oracles_item_hotkeys_filter_keys(OraclesItemHotkeys *hotkeys, uint32_t frame, unsigned mask);
/* A savestate was loaded: the pending request, the simulated press, the returns and the memory of the previous item go. */
void oracles_item_hotkeys_reset(OraclesItemHotkeys *hotkeys);
/* The game went to the other half of its image through Oracles Combined's swapGame (Vasu's door, a file of the other
 * game loaded): the pending request and the simulated press go, the keys held count as released; a return waiting and
 * the memory of the previous item stay, swapGame copying the inventory across.  A reset out of the second half, which
 * starts from a file, resets the policy as a load does. */
void oracles_item_hotkeys_half_switched(OraclesItemHotkeys *hotkeys);
/* Nothing pending and no simulated press held: what a reset must leave. */
int oracles_item_hotkeys_idle(const OraclesItemHotkeys *hotkeys);
/* At rest: no exchange under way, neither a request, nor a simulated press, nor a button's item waiting to come back
 * (the memory of `equip`'s previous item may stay): the policy may stop without a button keeping a hotkey's item. */
int oracles_item_hotkeys_at_rest(const OraclesItemHotkeys *hotkeys);
void oracles_item_hotkeys_live_stats(const OraclesItemHotkeys *hotkeys, OraclesItemHotkeysLiveStats *out);
/* The item `cycle` puts on A after the one there: the next (`forward`) or the previous by identifier, wrapping, among A's
 * and the storage's; B's and Biggoron's sword, which takes both buttons, are left out.  The order stands however the
 * exchanges shuffle the storage: the keys go through every item, and each undoes the other.  0 when Link carries fewer
 * than two items, or none but A's could go there.  Pure. */
uint8_t oracles_item_hotkeys_cycled(const OraclesGuestInventoryState *state, int forward);
/* For the hotbar: whether slot `n`'s request is waiting, and how many of its requests were refused or given up so far. */
void oracles_item_hotkeys_slot_status(const OraclesItemHotkeys *hotkeys, unsigned n, int *pending, unsigned *dropped);
/* The policy's entries, which the guest calls; public for the ROM-free tests. */
void oracles_item_hotkeys_on_write_point(OraclesItemHotkeys *hotkeys, const OraclesGuestInventoryState *state, OraclesGuestInventoryOp *op);
void oracles_item_hotkeys_on_result(OraclesItemHotkeys *hotkeys, const OraclesGuestInventoryState *before, const OraclesGuestInventoryOp *op, OraclesGuestInventoryVerdict verdict);
void oracles_item_hotkeys_on_event(OraclesItemHotkeys *hotkeys, const OraclesGuestEvent *event, uint8_t menu_inventory);

#ifdef __cplusplus
}
#endif

#endif
