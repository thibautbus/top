#include "hotkeys_live.h"

#include "hotkey_lines.h"
#include "item_hotkeys.h"
#include "route_effects.h"
#include "hotbar_model.h"

#include <stdlib.h>
#include <string.h>

struct OraclesHotkeysLive {
    OraclesGuest *guest;
    OraclesItemHotkeys *policy;
    OraclesHotkeysLiveOptions options;
    OraclesHotkeySlot slots[ORACLES_HOTKEY_SLOTS];
    OraclesRouteWriter writer;
    int recording, write_failed;
    /* a use is effective when the item of the slot is in use within a second of its press */
    struct { int waiting; uint8_t item; uint32_t until; } watch;
    unsigned uses_effective;
    /* what Link held over his head: lifted (wLinkGrabState to $83), and thrown (from $83 to 0, the lifting item in its state 4) */
    uint8_t grab_before;
    unsigned lifts, throws;
    unsigned calls_seen, sounds_in_inventory;   /* the game's routines run, and those run with the inventory open */
    unsigned applied_seasons_half, uses_seasons_half;   /* an image of two games: those made in its second half (Seasons') */
};

static int in_second_half(const OraclesHotkeysLive *l)
{
    const OraclesCompatProfile *p = oracles_guest_profile(l->guest);
    return oracles_compat_half_switch(p) && oracles_compat_half_game(p) == 1u;
}

int oracles_hotkeys_live_parse_press(OraclesHotkeysLiveOptions *o, const char *text)
{
    unsigned long frame = 0, slot = 0, frames = 0;
    char *end = NULL;
    frame = strtoul(text, &end, 10);
    if (*end != ':') return 0;
    slot = strtoul(end + 1, &end, 10);
    if (*end != ':') return 0;
    frames = strtoul(end + 1, &end, 10);
    if (*end || slot < 1 || slot > ORACLES_HOTKEY_SLOTS || !frames || o->press_count >= HOTKEYS_LIVE_MAX_PRESSES) return 0;
    o->presses[o->press_count].frame = (uint32_t)frame;
    o->presses[o->press_count].slot = (unsigned)slot - 1u;
    o->presses[o->press_count].frames = (uint32_t)frames;
    o->press_count++;
    return 1;
}

static void on_applied(void *opaque, const OraclesGuestInventoryState *before, const OraclesGuestInventoryOp *op)
{
    OraclesHotkeysLive *l = opaque;
    if (in_second_half(l)) l->applied_seasons_half++;
    if (!l->recording) return;
    OraclesRouteAction action;
    oracles_route_action_of_exchange(before, op, &action);
    if (oracles_route_writer_action(&l->writer, &action) != 0) l->write_failed = 1;
}

static void on_use_started(void *opaque, uint32_t frame, unsigned button_slot, uint8_t item)
{
    OraclesHotkeysLive *l = opaque;
    l->watch.waiting = 1; l->watch.item = item; l->watch.until = frame + 60u;
    if (in_second_half(l)) l->uses_seasons_half++;
    if (!l->recording) return;
    OraclesRouteAction action;
    memset(&action, 0, sizeof action);
    action.frame = frame; action.verb = ORACLES_ROUTE_USE; action.button = (uint8_t)button_slot; action.item = item;
    if (oracles_route_writer_action(&l->writer, &action) != 0) l->write_failed = 1;
}

static void on_sound(void *opaque, uint32_t frame, uint8_t sound)
{
    OraclesHotkeysLive *l = opaque;
    if (!l->recording) return;
    OraclesRouteAction action;
    memset(&action, 0, sizeof action);
    action.frame = frame; action.verb = ORACLES_ROUTE_SOUND; action.item = sound;
    if (oracles_route_writer_action(&l->writer, &action) != 0) l->write_failed = 1;
}

static void on_throw_started(void *opaque, uint32_t frame, unsigned button_slot)
{
    OraclesHotkeysLive *l = opaque;
    if (!l->recording) return;
    OraclesRouteAction action;
    memset(&action, 0, sizeof action);
    action.frame = frame; action.verb = ORACLES_ROUTE_THROW; action.button = (uint8_t)button_slot;
    if (oracles_route_writer_action(&l->writer, &action) != 0) l->write_failed = 1;
}

OraclesHotkeysLive *oracles_hotkeys_live_start(OraclesGuest *guest, const OraclesHotkeysLiveOptions *options, const OraclesRouteHeader *header, int scene_walks_taken)
{
    OraclesHotkeysLive *l = calloc(1, sizeof *l);
    if (!l) return NULL;
    l->guest = guest;
    l->options = *options;
    const OraclesHotkeysMode mode = !strcmp(options->mode, "equip") ? ORACLES_HOTKEYS_EQUIP : !strcmp(options->mode, "cycle") ? ORACLES_HOTKEYS_CYCLE : ORACLES_HOTKEYS_USE;
    l->policy = oracles_item_hotkeys_start(guest, mode);
    if (!l->policy) { free(l); return NULL; }
    for (unsigned n = 0; n < ORACLES_HOTKEY_SLOTS; n++) {
        unsigned game = 0, slot = 0;
        if (!options->slots[n]) continue;
        char name[] = "hotkey_ages_1";
        name[12] = (char)('1' + n);
        if (!oracles_hotkey_line_parse(name, options->slots[n], &game, &slot, &l->slots[n])) { fprintf(stderr, "harness: --hotkey-slot %u: '%s' is not <b|a>:<item>:<variant or -->\n", n + 1u, options->slots[n]); oracles_item_hotkeys_stop(l->policy); free(l); return NULL; }
        oracles_item_hotkeys_set_slot(l->policy, n, &l->slots[n]);
    }
    const OraclesItemHotkeysSink sink = { on_applied, on_use_started, on_sound, on_throw_started, l };
    oracles_item_hotkeys_set_sink(l->policy, &sink);
    if (options->record_path) {
        /* A scene's walk the session left to the game says so, as the launcher writes it; one it took as the transitions did keeps
         * the format before. */
        const int scene_walks = oracles_route_has_option(header, ORACLES_ROUTE_OPTION_CONTINUOUS_TRANSITIONS) && !scene_walks_taken;
        if (oracles_route_writer_open_format(&l->writer, options->record_path, header, scene_walks ? ORACLES_ROUTE_FORMAT_SCENE_WALKS : ORACLES_ROUTE_FORMAT_SOUND) != 0) { fprintf(stderr, "harness: cannot write %s\n", options->record_path); oracles_item_hotkeys_stop(l->policy); free(l); return NULL; }
        l->recording = 1;
    }
    return l;
}

unsigned oracles_hotkeys_live_keys(OraclesHotkeysLive *l, uint32_t frame, unsigned route_mask)
{
    for (unsigned i = 0; i < l->options.press_count; i++) {
        if (l->options.presses[i].frame == frame) oracles_item_hotkeys_key(l->policy, l->options.presses[i].slot, 1, ORACLES_HOTKEY_PLAIN);
        if (l->options.presses[i].frame + l->options.presses[i].frames == frame) oracles_item_hotkeys_key(l->policy, l->options.presses[i].slot, 0, ORACLES_HOTKEY_PLAIN);
    }
    const unsigned keys = oracles_item_hotkeys_filter_keys(l->policy, frame, route_mask) & 0xffu;
    if (l->recording) oracles_route_writer_record(&l->writer, frame, keys);
    return keys;
}

int oracles_hotkeys_slots_hotbar(const OraclesHotkeysLiveOptions *options, struct OraclesEnhancedView *view)
{
    static const char *const keys[ORACLES_HOTKEY_SLOTS] = { "A", "S", "Q", "W" }, *const pad[ORACLES_HOTKEY_SLOTS] = { "X", "Y", "LB", "RB" };
    OraclesEnhancedHotbar hotbar;
    memset(&hotbar, 0, sizeof hotbar);
    for (unsigned n = 0; n < ORACLES_HOTKEY_SLOTS; n++) {
        snprintf(hotbar.slots[n].key, sizeof hotbar.slots[n].key, "%s", options->pad_labels ? pad[n] : keys[n]);
        hotbar.slots[n].variant = ORACLES_HOTKEY_NO_VARIANT;
        if (!options->slots[n]) continue;
        unsigned game = 0, slot = 0;
        OraclesHotkeySlot parsed;
        char name[] = "hotkey_ages_1";
        name[12] = (char)('1' + n);
        if (!oracles_hotkey_line_parse(name, options->slots[n], &game, &slot, &parsed)) return 0;
        hotbar.slots[n].set = parsed.set; hotbar.slots[n].item = parsed.item; hotbar.slots[n].variant = parsed.variant;
    }
    hotbar.keyboard = options->keys_layout;
    oracles_enhanced_view_set_hotbar((OraclesEnhancedView *)view, &hotbar);
    oracles_enhanced_view_hotbar_verify((OraclesEnhancedView *)view, 1);
    return 1;
}

void oracles_hotkeys_live_hotbar(OraclesHotkeysLive *l, struct OraclesEnhancedView *view)
{
    if (!view) return;
    static const char *const names[ORACLES_HOTKEY_SLOTS] = { "A", "S", "Q", "W" }, *const pad[ORACLES_HOTKEY_SLOTS] = { "X", "Y", "LB", "RB" };
    OraclesEnhancedHotbar hotbar;
    oracles_hotbar_model(l->policy, l->options.pad_labels ? pad : names, l->options.pad_labels, &hotbar);
    hotbar.keyboard = l->options.keys_layout;
    oracles_enhanced_view_set_hotbar((OraclesEnhancedView *)view, &hotbar);
    oracles_enhanced_view_hotbar_verify((OraclesEnhancedView *)view, 1);
}

void oracles_hotkeys_live_frame_end(OraclesHotkeysLive *l, uint32_t frame)
{
    OraclesGuestInventoryState s;
    oracles_guest_inventory_state(l->guest, &s);
    if (s.link_grab_state == 0x83u && l->grab_before != 0x83u) l->lifts++;
    if (!s.link_grab_state && l->grab_before == 0x83u)
        for (unsigned i = 0; i < 4u; i++) if (s.parents[i].enabled && s.parents[i].state == 4u) { l->throws++; break; }
    l->grab_before = s.link_grab_state;
    const unsigned calls = oracles_guest_calls_done(l->guest);
    if (calls != l->calls_seen && s.opened_menu_type && s.opened_menu_type == s.menu_inventory) l->sounds_in_inventory += calls - l->calls_seen;
    l->calls_seen = calls;
    if (!l->watch.waiting) return;
    for (unsigned i = 0; i < 5u; i++) if (s.parents[i].enabled && s.parents[i].id == l->watch.item) { l->uses_effective++; l->watch.waiting = 0; return; }
    if (frame >= l->watch.until) l->watch.waiting = 0;
}

void oracles_hotkeys_live_summary(OraclesHotkeysLive *l, FILE *out)
{
    OraclesItemHotkeysLiveStats stats;
    unsigned applied = 0, violations = 0;
    oracles_item_hotkeys_live_stats(l->policy, &stats);
    oracles_guest_inventory_counts(l->guest, &applied, &violations);
    fprintf(out, "hotkeys.live.requests=%u\nhotkeys.live.applied=%u\nhotkeys.live.uses=%u\nhotkeys.live.uses_effective=%u\nhotkeys.live.returns=%u\n"
                 "hotkeys.live.returns_given_up=%u\nhotkeys.live.dropped_postponed=%u\nhotkeys.live.dropped_refused=%u\nhotkeys.live.inventory_violations=%u\n"
                 "hotkeys.live.returns_pending_at_end=%u\nhotkeys.live.return_longest_delay=%u\nhotkeys.live.lifts=%u\nhotkeys.live.throws=%u\nhotkeys.live.sounds=%u\nhotkeys.live.sounds_in_inventory=%u\nhotkeys.live.throw_presses=%u\n",
            stats.requests, stats.applied, stats.uses, l->uses_effective, stats.returns, stats.returns_abandoned, stats.dropped_postponed, stats.dropped_refused, violations,
            stats.returns_pending, stats.return_longest_delay, l->lifts, l->throws, stats.sounds, l->sounds_in_inventory, stats.throws);
    for (unsigned v = 0; v < ORACLES_INVENTORY_VERDICTS; v++)
        if (stats.dropped_by[v]) fprintf(out, "hotkeys.live.dropped.%s=%u\n", oracles_guest_inventory_verdict_name((OraclesGuestInventoryVerdict)v), stats.dropped_by[v]);
    if (stats.half_switches || oracles_compat_half_switch(oracles_guest_profile(l->guest)))
        fprintf(out, "hotkeys.live.half_switches=%u\nhotkeys.live.half_cancelled=%u\nhotkeys.live.applied_seasons_half=%u\nhotkeys.live.uses_seasons_half=%u\n",
                stats.half_switches, stats.half_cancelled, l->applied_seasons_half, l->uses_seasons_half);
}

int oracles_hotkeys_live_stop(OraclesHotkeysLive *l, FILE *report)
{
    OraclesItemHotkeysLiveStats stats;
    unsigned applied = 0, violations = 0;
    oracles_item_hotkeys_live_stats(l->policy, &stats);
    oracles_guest_inventory_counts(l->guest, &applied, &violations);
    if (report) fprintf(report, "item hotkeys, live: %u key presses, %u exchanges applied, %u uses of which %u put the item in use, %u returns (%u given up), %u dropped after waiting, %u refused; inventory violations %u\n",
                        stats.requests, stats.applied, stats.uses, l->uses_effective, stats.returns, stats.returns_abandoned, stats.dropped_postponed, stats.dropped_refused, violations);
    int failed = violations != 0 || l->write_failed;
    if (l->recording && oracles_route_writer_close(&l->writer) != 0) failed = 1;
    oracles_item_hotkeys_stop(l->policy);
    free(l);
    return failed;
}
