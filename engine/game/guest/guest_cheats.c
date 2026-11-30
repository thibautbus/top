/* The cheats (guest.h): each answers in a register, at the one instruction of a routine that reads it, before it runs.
 *
 * linkApplyDamage (specialObjectAnimationsAndDamage.s, bank 6) begins `ld h,d / ld l,damageToApply / ld a,(hl) /
 * ld (hl),$00 / or a / jr z`: it takes the damage the hits of the frame left in w1Link.damageToApply, clears it, and
 * adds it to w1Link.health, from which it takes wLinkHealth down, Link's death decided after.  At the `or a`, a hit's
 * damage (negative) becomes 0: the routine skips the sum, and the knockback, the sound and the invincibility frames
 * the hit set are the game's.  The holes, the water and the lava write their damage there too.
 *
 * decNumBombs (bank0.s) shares its end with decNumActiveSeeds and decNumBombchus: `ld a,(hl) / or a / ret z / call
 * setStatusBarNeedsRefreshBit1 / ld a,(hl) / sub $01 / daa / ld (hl),a / or h / ret`.  At the `ld (hl),a`, a becomes
 * the count (hl) holds: the count is written back as it was, and `or h` answers as for a decrement.  At zero the
 * routine returns before the instruction: no ammunition is made.  Ages' bomb-upgrade fairy, answered with the silver
 * bomb, takes every bomb by writing 1 and calling decNumBombs (bombUpgradeFairy_loseAllBombs, scriptHelper.s): that
 * call, its return address under SP and its bank mapped, is left to the game, the story's own loss.
 *
 * removeRupeeValue (bank0.s) is `ld hl,wNumRupees / call getRupeeValue / jp subDecimalFromHlRef`, Seasons'
 * removeOreChunkValue jumping to its call with hl on wNumOreChunks.  At the call, with hl on wNumRupees, the value
 * becomes 0, whose amount is none (getRupeeValue@rupeeValues' first word): nothing is taken away.  The ore chunks
 * are left as they are, and so is a call the call transaction made (a mod's game.pay), its return address on the
 * stack the transaction's write point.  Oracles Combined's removeRupeeValue loads hl by a call (ldhl_wNumRupees, `ld
 * hl,wNumRupees / ret` in the cartridge RAM's code, each half its own variable): the same call of getRupeeValue follows.
 *
 * The Advance Shop's door (roomSpecificTileChanges.s, bank 4: Ages' tileReplacement_group1Map58, Seasons'
 * tileReplacement_group0Mapc5) is `ldh a,(hGameboyType) / rlca / ret nc / ld hl,wRoomLayout+n / ld (hl),<door> / ret`:
 * begin stores $ff in hGameboyType on a Game Boy Advance, $01 on a Game Boy Color, and bit 7 into the carry opens the
 * door.  At the `rlca`, a gains bit 7: the routine writes the door, and nothing else reads that a.  hGameboyType stays
 * $01, so that refreshDirtyPalettes keeps the Game Boy Color's colours (on a GBA it brightens every palette), and the
 * other readers of the hardware (initializeGame's respawn, the boot's double speed) are the Game Boy Color's.
 *
 * In an image of two games each half has its points: those armed in the half left are armed again in the half the game
 * goes to (oracles_guest_add_half_listener). */
#include "guest_internal.h"

#include <stdio.h>

static const char *const cheat_names[ORACLES_CHEATS] = { "no-damage", "ammo", "rupees", "advance-shop" };

const char *oracles_cheat_name(unsigned index) { return index < ORACLES_CHEATS ? cheat_names[index] : NULL; }

int oracles_cheats_parse(const char *list, const char *prefix, unsigned *cheats)
{
    const size_t skip = prefix ? strlen(prefix) : 0;
    unsigned found = 0;
    int unknown = 0;
    for (const char *p = list ? list : ""; *p;) {
        const size_t length = strcspn(p, ",");
        if (length >= skip && !strncmp(p, prefix ? prefix : "", skip)) {
            unsigned index = 0;
            while (index < ORACLES_CHEATS && (length - skip != strlen(cheat_names[index]) || strncmp(p + skip, cheat_names[index], length - skip))) index++;
            if (index == ORACLES_CHEATS) unknown = 1;
            else found |= 1u << index;
        }
        p += length + (p[length] == ',');
    }
    *cheats = found;
    return unknown ? -1 : 0;
}

const char *oracles_cheats_format(unsigned cheats, const char *prefix, char *out, size_t capacity)
{
    size_t used = 0;
    if (capacity) out[0] = 0;
    for (unsigned index = 0; index < ORACLES_CHEATS; index++) {
        if (!(cheats & 1u << index) || used >= capacity) continue;
        const int n = snprintf(out + used, capacity - used, "%s%s%s", used ? "," : "", prefix ? prefix : "", cheat_names[index]);
        used = n < 0 ? capacity : used + (size_t)n;
    }
    return out;
}

uint16_t oracles_guest_find_in_routine(const uint8_t *rom, size_t size, OraclesGuestSym routine, const uint8_t *sequence, size_t length)
{
    return oracles_guest_find_in_routine_within(rom, size, routine, sequence, length, 0x40u);
}

uint16_t oracles_guest_find_in_routine_within(const uint8_t *rom, size_t size, OraclesGuestSym routine, const uint8_t *sequence, size_t length,
                                              size_t window)
{
    size_t base = 0, bank_end = 0;
    if (!rom || routine.bank == ORACLES_GUEST_ABSENT || !oracles_rom_code_offset(routine.bank, routine.addr, &base, &bank_end)) return 0;
    uint16_t found = 0;
    unsigned count = 0;
    for (size_t i = 0; i < window && base + i + length <= size && base + i + length <= bank_end; i++) {
        if (memcmp(rom + base + i, sequence, length) != 0) continue;
        found = (uint16_t)(routine.addr + i);
        count++;
    }
    return count == 1u ? found : 0;
}

/* removeRupeeValue's `call <ld hl,wNumRupees / ret> / call getRupeeValue`, the loader in bank 0, or in the cartridge RAM's
 * code where the game runs code there (`sram_code`): the address of the second call, or 0 when it is not there once, or
 * when the routine holds `direct` (`ld hl,wNumRupees / call getRupeeValue`) at all. */
static uint16_t find_loaded_rupee_call(const OraclesGuestTables *t, const uint8_t *rom, size_t size, int sram_code, const uint8_t *direct, size_t direct_length)
{
    size_t base = 0, bank_end = 0;
    if (!oracles_rom_code_offset(t->remove_rupee_value.bank, t->remove_rupee_value.addr, &base, &bank_end)) return 0;
    const uint8_t loader[] = { 0x21, (uint8_t)t->num_rupees.addr, (uint8_t)(t->num_rupees.addr >> 8), 0xc9 };
    uint16_t found = 0;
    unsigned count = 0;
    for (size_t i = 0; i < 0x40u && base + i + 6u <= size && base + i + 6u <= bank_end; i++) {
        const uint8_t *code = rom + base + i;
        if (base + i + direct_length <= bank_end && memcmp(code, direct, direct_length) == 0) return 0;
        if (code[0] != 0xcd || code[3] != 0xcd || code[4] != (uint8_t)t->get_rupee_value.addr || code[5] != (uint8_t)(t->get_rupee_value.addr >> 8)) continue;
        const unsigned target = code[1] | (unsigned)code[2] << 8;
        size_t at = 0, end = 0;
        if ((target >= 0x4000u && (!sram_code || !oracles_rom_in_sram(target))) || !oracles_rom_code_offset(target < 0x4000u ? 0u : ORACLES_SRAM_CODE_BANK, target, &at, &end)
            || at + sizeof loader > end || at + sizeof loader > size || memcmp(rom + at, loader, sizeof loader) != 0)
            continue;
        found = (uint16_t)(t->remove_rupee_value.addr + i + 3u);
        count++;
    }
    return count == 1u ? found : 0;
}

uint16_t oracles_guest_find_cheat_point(const OraclesGuestTables *t, const uint8_t *rom, size_t size, OraclesGuestCheat cheat, int sram_code)
{
    if (cheat == ORACLES_CHEAT_NO_DAMAGE) {
        if (t->link_damage_to_apply.bank == ORACLES_GUEST_ABSENT) return 0;
        const uint8_t read[] = { 0x62, 0x2e, (uint8_t)t->link_damage_to_apply.addr, 0x7e, 0x36, 0x00, 0xb7 };   /* ld h,d ... or a */
        const uint16_t at = oracles_guest_find_in_routine(rom, size, t->link_apply_damage, read, sizeof read);
        return at ? (uint16_t)(at + 6u) : 0;
    }
    if (cheat == ORACLES_CHEAT_AMMO) {
        const uint8_t end[] = { 0x7e, 0xd6, 0x01, 0x27, 0x77, 0xb4, 0xc9 };   /* ld a,(hl) / sub $01 / daa / ld (hl),a / or h / ret */
        const uint16_t at = oracles_guest_find_in_routine(rom, size, t->dec_num_bombs, end, sizeof end);
        return at ? (uint16_t)(at + 4u) : 0;
    }
    if (cheat == ORACLES_CHEAT_RUPEES) {
        /* getRupeeValue called from any bank: bank 0, or the cartridge RAM's code in a game that runs code there. */
        if (t->num_rupees.bank == ORACLES_GUEST_ABSENT || t->get_rupee_value.bank == ORACLES_GUEST_ABSENT
            || (t->get_rupee_value.bank != 0 && !oracles_rom_in_sram(t->get_rupee_value.addr))) return 0;
        const uint8_t call[] = { 0x21, (uint8_t)t->num_rupees.addr, (uint8_t)(t->num_rupees.addr >> 8),
                                 0xcd, (uint8_t)t->get_rupee_value.addr, (uint8_t)(t->get_rupee_value.addr >> 8) };   /* ld hl,wNumRupees / call getRupeeValue */
        const uint16_t at = oracles_guest_find_in_routine(rom, size, t->remove_rupee_value, call, sizeof call);
        if (at) return (uint16_t)(at + 3u);
        return find_loaded_rupee_call(t, rom, size, sram_code, call, sizeof call);
    }
    if (cheat == ORACLES_CHEAT_ADVANCE_SHOP) {
        if (t->gameboy_type.bank == ORACLES_GUEST_ABSENT || (t->gameboy_type.addr >> 8) != 0xffu) return 0;
        const uint8_t read[] = { 0xf0, (uint8_t)t->gameboy_type.addr, 0x07, 0xd0 };   /* ldh a,(hGameboyType) / rlca / ret nc */
        const uint16_t at = oracles_guest_find_in_routine(rom, size, t->advance_shop_door, read, sizeof read);
        return at ? (uint16_t)(at + 2u) : 0;
    }
    return 0;
}

unsigned oracles_guest_cheats_available(const OraclesGuestTables *t)
{
    const unsigned all = (1u << ORACLES_CHEATS) - 1u;
    return t && t->advance_shop_door.bank != ORACLES_GUEST_ABSENT ? all : all & ~(unsigned)ORACLES_CHEAT_ADVANCE_SHOP;
}

static OraclesGuestSym cheat_routine(const OraclesGuestTables *t, unsigned index)
{
    return index == 0 ? t->link_apply_damage : index == 1 ? t->dec_num_bombs : index == 2 ? t->remove_rupee_value : t->advance_shop_door;
}

/* The return address of the bomb-upgrade fairy's `call decNumBombs`, in the routine's bank; 0 when the game has no such
 * routine, -1 when its call is not found once. */
static int find_scripted_ammo(OraclesGuest *guest, const OraclesGuestRom *rom)
{
    const OraclesGuestTables *t = guest->tables;
    guest->ammo_scripted_return.bank = ORACLES_GUEST_ABSENT;
    if (t->bomb_fairy_lose_all_bombs.bank == ORACLES_GUEST_ABSENT) return 0;
    const uint8_t call[] = { 0xcd, (uint8_t)t->dec_num_bombs.addr, (uint8_t)(t->dec_num_bombs.addr >> 8) };
    const uint16_t at = oracles_guest_find_in_routine(rom->data, rom->size, t->bomb_fairy_lose_all_bombs, call, sizeof call);
    if (!at) return -1;
    guest->ammo_scripted_return.bank = t->bomb_fairy_lose_all_bombs.bank;
    guest->ammo_scripted_return.addr = (uint16_t)(at + 3u);
    return 0;
}

/* The points of `cheats` not armed yet, in the code of the half the game runs, each for itself: those refused counted. */
static unsigned arm_points(OraclesGuest *guest, unsigned cheats)
{
    const OraclesGuestRom rom = oracles_guest_rom(guest);
    static const OraclesGuestEventType events[ORACLES_CHEATS] = { ORACLES_EVENT_CHEAT_DAMAGE, ORACLES_EVENT_CHEAT_AMMO, ORACLES_EVENT_CHEAT_RUPEES,
                                                                  ORACLES_EVENT_CHEAT_ADVANCE_SHOP };
    unsigned refused = 0;
    for (unsigned index = 0; index < ORACLES_CHEATS; index++) {
        const unsigned cheat = 1u << index;
        if (!(cheats & cheat) || (guest->cheats_armed & cheat)) continue;
        /* The rupees' value 0 must take none away, as the game's table has it. */
        if ((cheat == ORACLES_CHEAT_RUPEES && oracles_guest_rupee_amount(guest->tables, &rom, 0) != 0)
            || (cheat == ORACLES_CHEAT_AMMO && find_scripted_ammo(guest, &rom) != 0)) { refused++; continue; }
        const uint16_t point = oracles_guest_find_cheat_point(guest->tables, rom.data, rom.size, (OraclesGuestCheat)cheat, guest->sram_code_banks != 0);
        const OraclesGuestSym at = { cheat_routine(guest->tables, index).bank, point };
        if (!point || oracles_guest_add_hook(guest, at, events[index], 0) != 0) { refused++; continue; }
        guest->cheats_armed |= cheat;
    }
    return refused;
}

/* The game went to the other half of its image: the points armed in the half left, in that half's code, each refused
 * counted. */
static void follow_half(void *opaque)
{
    OraclesGuest *guest = opaque;
    guest->half_features_refused += arm_points(guest, guest->cheats_follow);
}

int oracles_guest_set_cheats(OraclesGuest *guest, unsigned cheats)
{
    if (!guest || (cheats & ~((1u << ORACLES_CHEATS) - 1u)) || (cheats && !oracles_compat_cheats(guest->profile))) return -1;
    if (cheats && oracles_guest_listen_half(guest, follow_half) != 0) return -1;
    if (!guest->half_left && arm_points(guest, cheats) != 0) return -1;   /* between two halves: armed in the next */
    guest->cheats_follow |= cheats;
    guest->cheats = cheats;
    return 0;
}

unsigned oracles_guest_cheats(const OraclesGuest *guest) { return guest ? guest->cheats : 0; }

void oracles_guest_cheat_counts(const OraclesGuest *guest, OraclesGuestCheatCounts *counts)
{
    memset(counts, 0, sizeof *counts);
    if (guest) *counts = guest->cheat_counts;
}

static void set_a(OraclesGuest *guest, OraclesCoreRegisters *r, uint8_t a)
{
    r->af = (uint16_t)((r->af & 0xffu) | (uint16_t)a << 8);
    oracles_core_set_registers(guest->core, r);
}

void oracles_guest_cheat_point(OraclesGuest *guest, OraclesGuestEventType type)
{
    OraclesCoreRegisters r = oracles_core_registers(guest->core);
    const uint8_t a = (uint8_t)(r.af >> 8);
    const OraclesGuestTables *t = guest->tables;
    if (type == ORACLES_EVENT_CHEAT_DAMAGE) {
        if (!(guest->cheats & ORACLES_CHEAT_NO_DAMAGE) || (r.de >> 8) != (t->link_damage_to_apply.addr >> 8) || !(a & 0x80u)) return;
        set_a(guest, &r, 0);
        guest->cheat_counts.hits++;
        guest->cheat_counts.health_kept += (uint8_t)-a;
    } else if (type == ORACLES_EVENT_CHEAT_AMMO) {
        const OraclesGuestSym counter = { 0, r.hl }, at_sp = { 0, r.sp };
        const uint8_t *count = oracles_guest_ptr(guest, counter, 1), *word = oracles_guest_ptr(guest, at_sp, 2);
        if (!(guest->cheats & ORACLES_CHEAT_AMMO) || !count || *count == a) return;
        if (guest->ammo_scripted_return.bank != ORACLES_GUEST_ABSENT && word && (uint16_t)(word[0] | word[1] << 8) == guest->ammo_scripted_return.addr
            && oracles_guest_code_mapped(guest, guest->ammo_scripted_return))
            return;   /* the story's own loss (Ages' bomb-upgrade fairy); a game without it has nothing to leave */
        set_a(guest, &r, *count);
        guest->cheat_counts.ammo_kept++;
    } else if (type == ORACLES_EVENT_CHEAT_RUPEES) {
        if (!(guest->cheats & ORACLES_CHEAT_RUPEES) || r.hl != t->num_rupees.addr) return;
        const OraclesGuestSym at_sp = { 0, r.sp };
        const uint8_t *word = oracles_guest_ptr(guest, at_sp, 2);
        if (guest->calls_armed && word && (uint16_t)(word[0] | word[1] << 8) == guest->inventory_write_pc) {
            guest->cheat_counts.calls_charged++;   /* a mod pays */
            return;
        }
        const OraclesGuestRom rom = oracles_guest_rom(guest);
        const int amount = oracles_guest_rupee_amount(t, &rom, a < t->rupee_value_count ? a : (uint8_t)(t->rupee_value_count - 1u));
        if (amount <= 0) return;
        set_a(guest, &r, 0);
        guest->cheat_counts.payments++;
        guest->cheat_counts.rupees_kept += (unsigned)amount;
    } else if (type == ORACLES_EVENT_CHEAT_ADVANCE_SHOP) {
        if (!(guest->cheats & ORACLES_CHEAT_ADVANCE_SHOP) || (a & 0x80u)) return;   /* on a GBA the door is the game's */
        set_a(guest, &r, (uint8_t)(a | 0x80u));
        guest->cheat_counts.shop_doors++;
    }
}
