/* The Advance Shop (guest.h): the shop the game keeps for the Game Boy Advance, opened on a Game Boy Color.
 *
 * begin (bank0.s), the cartridge's entry, writes hGameboyType once at power on: $00 on a Game Boy, $01 on a Game Boy
 * Color, $ff on an Advance.  Bit 7 opens the shop's door (applyRoomSpecificTileChanges, Ages' 1:58 and Seasons' 0:c5)
 * and keeps a file saved inside the shop there when it loads (initializeGame); only $ff brightens the palettes
 * (loadGraphics.s), and every value but 0 is a Game Boy Color.  At begin's `ldh (<hGameboyType),a`, the transaction
 * gives $fe where the game would write a value that is not 0: the shop, the Color's palettes kept.  The byte stays in
 * HRAM, which the predictor reads and the ghosts load with the live state: they follow it. */
#include "guest_internal.h"

uint8_t oracles_guest_advance_shop_value(uint8_t a) { return a ? 0xfeu : a; }

uint16_t oracles_guest_find_gameboy_type_write(const OraclesGuestTables *t, const uint8_t *rom, size_t size)
{
    if (!rom || size < 0x4000u || t->gameboy_type.bank == ORACLES_GUEST_ABSENT || t->gameboy_type.addr < 0xff80u) return 0;
    /* The entry: `nop / jp begin`. */
    if (rom[0x100] != 0x00 || rom[0x101] != 0xc3) return 0;
    const OraclesGuestSym begin = { 0, (uint16_t)(rom[0x102] | rom[0x103] << 8) };
    if (begin.addr < 0x150u || begin.addr >= 0x4000u) return 0;
    const uint8_t write[] = { 0xe0, (uint8_t)t->gameboy_type.addr };   /* ldh (<hGameboyType),a */
    return oracles_guest_find_in_routine_within(rom, size, begin, write, sizeof write, 0x40u);
}

/* The write's address in the image's bank 0, the one the cartridge boots from whatever half runs. */
static uint16_t write_point(OraclesGuest *guest)
{
    size_t size = 0;
    uint16_t bank = 0;
    const uint8_t *image = oracles_core_memory(guest->core, ORACLES_CORE_ROM, &size, &bank);
    return oracles_guest_find_gameboy_type_write(guest->tables, image, size);
}

static int arm_point(OraclesGuest *guest)
{
    if (!oracles_compat_advance_shop(guest->profile)) return -1;
    const OraclesGuestSym at = { 0, write_point(guest) };
    if (!at.addr || oracles_guest_add_hook(guest, at, ORACLES_EVENT_ADVANCE_SHOP, 0) != 0) return -1;
    return 0;
}

/* The game went to the other half of its image: the point re-armed with the half's hooks, as every feature's. */
static void follow_half(void *opaque)
{
    OraclesGuest *guest = opaque;
    if (!guest->advance_shop_armed) return;
    if (arm_point(guest) != 0) guest->half_features_refused++;
}

int oracles_guest_set_advance_shop(OraclesGuest *guest, int on)
{
    if (!guest) return -1;
    if (on && !guest->advance_shop_armed) {
        if (oracles_guest_listen_half(guest, follow_half) != 0) return -1;
        if (!guest->half_left && arm_point(guest) != 0) return -1;
        guest->advance_shop_armed = 1;
    }
    guest->advance_shop = on != 0;
    return 0;
}

int oracles_guest_advance_shop(const OraclesGuest *guest) { return guest && guest->advance_shop; }

unsigned oracles_guest_advance_shop_writes(const OraclesGuest *guest) { return guest ? guest->advance_shop_writes : 0u; }

void oracles_guest_advance_shop_point(OraclesGuest *guest)
{
    if (!guest->advance_shop) return;
    OraclesCoreRegisters r = oracles_core_registers(guest->core);
    const uint8_t a = (uint8_t)(r.af >> 8), value = oracles_guest_advance_shop_value(a);
    if (value == a) return;
    r.af = (uint16_t)((r.af & 0xffu) | (uint16_t)value << 8);
    oracles_core_set_registers(guest->core, &r);
    guest->advance_shop_writes++;
}
