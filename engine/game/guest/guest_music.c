/* The song the game's sound driver plays (guest.h, the player's soundtrack): read at the driver's two entries, and the
 * music's channels muted in the core's mix while the host plays its own recording of it.  Reads only.
 *
 * Every tick, the timer's interrupt (bank0.s, timerInterrupt) hands the sounds queued to the driver's playSound, then
 * calls its updateSound, which plays the next notes (audio.s). */
#include "guest_internal.h"

#define MUSIC_CHANNELS 4u
#define DRIVER_CHANNELS 8u
/* The sound that stops the music: the driver plays its silent sound in its place (audio.s, @sndf0). */
#define SOUND_STOP_MUSIC 0xf0u
/* The bytes of a sound's channel in its list: the channel, with its priority above, and the address of its data. */
#define CHANNEL_ENTRY 3u
#define CHANNELS_END 0xffu

/* The driver's channel that plays the music on each of the Game Boy's, and the one that plays the effects over it. */
static const uint8_t music_channel[MUSIC_CHANNELS] = { 0, 1, 4, 6 };
static const uint8_t effect_channel[MUSIC_CHANNELS] = { 2, 3, 5, 7 };

static int plays_music(uint8_t channel)
{
    for (unsigned i = 0; i < MUSIC_CHANNELS; i++) if (music_channel[i] == channel) return 1;
    return 0;
}

/* Entry `index` of the sound's list of channels, NULL past its last; *bank the bank of the channels' data. */
static const uint8_t *sound_channel(const OraclesGuestTables *t, const OraclesGuestRom *rom, unsigned sound, unsigned index, uint8_t *bank)
{
    if (sound * 3u + 3u > t->sound_pointers_size || index >= DRIVER_CHANNELS) return NULL;
    const OraclesGuestSym at = { t->sound_pointers.bank, (uint16_t)(t->sound_pointers.addr + sound * 3u) };
    const uint8_t *pointer = oracles_guest_rom_at(rom, at, 3);
    if (!pointer) return NULL;
    *bank = (uint8_t)(t->sound_pointers.bank + pointer[0]);
    const OraclesGuestSym list = { t->sound_pointers.bank, (uint16_t)((pointer[1] | (pointer[2] << 8)) + index * CHANNEL_ENTRY) };
    const uint8_t *entry = oracles_guest_rom_at(rom, list, CHANNEL_ENTRY);
    return entry && entry[0] != CHANNELS_END ? entry : NULL;
}

/* The song a loaded state plays: the one whose data starts the nearest before where a music channel reads. */
static uint8_t song_read(OraclesGuest *guest, const uint8_t *enabled)
{
    const OraclesGuestTables *t = guest->tables;
    const OraclesGuestRom rom = oracles_guest_rom(guest);
    const uint8_t *banks = oracles_guest_ptr(guest, t->sound_channel_banks, DRIVER_CHANNELS);
    const uint8_t *addresses = oracles_guest_ptr(guest, t->sound_channel_addresses, 2u * DRIVER_CHANNELS);
    if (!banks || !addresses) return 0;
    for (unsigned i = 0; i < MUSIC_CHANNELS; i++) {
        const uint8_t channel = music_channel[i];
        if (!enabled[channel]) continue;
        const unsigned reads = addresses[2u * channel] | (addresses[2u * channel + 1u] << 8);
        unsigned nearest = 0, song = 0;
        for (unsigned sound = 1; sound * 3u < t->sound_pointers_size; sound++) {
            uint8_t bank;
            const uint8_t *entry;
            for (unsigned n = 0; (entry = sound_channel(t, &rom, sound, n, &bank)) != NULL; n++) {
                const unsigned start = entry[1] | (entry[2] << 8);
                if ((entry[0] & 0x0fu) != channel || bank != banks[channel] || start > reads || start <= nearest) continue;
                nearest = start;
                song = sound;
            }
        }
        if (song) return (uint8_t)song;
    }
    return 0;
}

static void mute(OraclesGuest *guest, const uint8_t *enabled)
{
    unsigned mask = 0;
    if (guest->music_replaced && guest->music_replaced[guest->music_song])
        for (unsigned i = 0; i < MUSIC_CHANNELS; i++) if (!enabled[effect_channel[i]]) mask |= 1u << i;
    oracles_core_mute_channels(guest->core, mask);
}

void oracles_guest_music_point(OraclesGuest *guest, OraclesGuestEventType type)
{
    const OraclesGuestTables *t = guest->tables;
    if (type == ORACLES_EVENT_SOUND_PLAYED) {
        const uint8_t sound = (uint8_t)(oracles_core_registers(guest->core).af >> 8);
        const OraclesGuestRom rom = oracles_guest_rom(guest);
        uint8_t bank;
        const uint8_t *first = sound_channel(t, &rom, sound, 0, &bank);
        if (sound != SOUND_STOP_MUSIC && !(sound && first && plays_music(first[0] & 0x0fu))) return;
        guest->music_song = sound == SOUND_STOP_MUSIC ? 0u : sound;
        guest->music_starts++;
        guest->music_unknown = 0;
        return;
    }
    const uint8_t *enabled = oracles_guest_ptr(guest, t->channels_enabled, DRIVER_CHANNELS);
    if (!enabled) return;
    if (guest->music_unknown) {
        guest->music_song = song_read(guest, enabled);
        guest->music_unknown = 0;
    }
    mute(guest, enabled);
}

int oracles_guest_arm_music(OraclesGuest *guest)
{
    if (!guest || guest->reader) return -1;
    if (guest->music_armed) return 0;
    const OraclesGuestTables *t = guest->tables;
    if (!t->sound_pointers_size) return -1;   /* a fan game's table, which does not name its driver */
    if (oracles_guest_add_hook(guest, t->driver_play_sound, ORACLES_EVENT_SOUND_PLAYED, 0) != 0
        || oracles_guest_add_hook(guest, t->driver_update_sound, ORACLES_EVENT_SOUND_TICK, 0) != 0) return -1;
    guest->music_armed = guest->music_unknown = 1;
    return 0;
}

void oracles_guest_replace_songs(OraclesGuest *guest, const uint8_t *songs)
{
    if (!guest->music_armed) return;
    guest->music_replaced = songs;
    const uint8_t *enabled = oracles_guest_ptr(guest, guest->tables->channels_enabled, DRIVER_CHANNELS);
    if (enabled) mute(guest, enabled);
}

void oracles_guest_music(OraclesGuest *guest, OraclesGuestMusic *out)
{
    memset(out, 0, sizeof *out);
    if (!guest->music_armed) return;
    const OraclesGuestTables *t = guest->tables;
    const uint8_t *enabled = oracles_guest_ptr(guest, t->channels_enabled, DRIVER_CHANNELS);
    const uint8_t *master = oracles_guest_ptr(guest, t->sound_volume, 1), *volume = oracles_guest_ptr(guest, t->music_volume, 1);
    const uint8_t *held = oracles_guest_ptr(guest, t->sound_disabled, 1);
    if (!enabled || !master || !volume || !held) return;
    out->song = guest->music_unknown ? 0u : guest->music_song;
    out->starts = guest->music_starts;
    for (unsigned i = 0; i < MUSIC_CHANNELS; i++) if (enabled[music_channel[i]]) out->playing = 1;
    out->held = *held != 0;
    out->volume = *volume;
    out->master = *master & 7u;
}
