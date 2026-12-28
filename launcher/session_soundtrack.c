/* The player's soundtrack in a session: its folder's songs played in place of the game's (soundtrack.h), as the guest
 * reads the game's sound driver (guest.h).  Presentation alone: a route, a savestate and the game's state are the same
 * with it and without. */
#include "session_internal.h"

#include "rom.h"

#include <stdio.h>

/* The driver's four volumes of the music, as its square channels take them (audio.s, getChannelVolume). */
static const float music_volumes[4] = { 0.0f, 0.25f, 0.5f, 1.0f };

static void mix(void *opaque, int16_t *samples, size_t count)
{
    session *s = opaque;
    OraclesGuestMusic music;
    oracles_guest_music(s->guest, &music);
    const OraclesSoundtrackState state = { music.playing ? music.song : 0u, music.held, music.starts,
                                           music_volumes[music.volume & 3u] * (float)(music.master + 1u) / 8.0f, !s->soundtrack_on };
    oracles_soundtrack_follow(s->soundtrack, &state);
    oracles_soundtrack_mix(s->soundtrack, samples, count);
}

/* F4's answer over the game, as the song that plays may have no file and sound the same either way. */
static void tell(session *s)
{
    char message[160];
    OraclesGuestMusic music;
    oracles_guest_music(s->guest, &music);
    const char *name = oracles_compat_guest_tables(s->profile)->sound_names[music.song];
    if (!s->soundtrack_on) snprintf(message, sizeof message, "Soundtrack off: the game's music plays");
    else if (!music.song) snprintf(message, sizeof message, "Soundtrack on");
    else if (oracles_soundtrack_songs(s->soundtrack)[music.song]) snprintf(message, sizeof message, "Soundtrack on: %s.mp3 plays", name);
    else snprintf(message, sizeof message, "Soundtrack on, but this song has no file: %s.mp3", name);
    fprintf(stderr, "oracles: %s\n", message);
    if (s->pause) oracles_pause_notice(s->pause, message);
}

static void turn(session *s, int on)
{
    s->soundtrack_on = on;
    oracles_guest_replace_songs(s->guest, on ? oracles_soundtrack_songs(s->soundtrack) : NULL);
}

void oracles_session_soundtrack_start(session *s, const OraclesSessionOptions *o, unsigned rate_hz)
{
    char dir[ORACLES_SETTINGS_PATH_LENGTH];
    if (o->mute || o->no_window || (s->info.game != ORACLES_GAME_AGES && s->info.game != ORACLES_GAME_SEASONS)) return;
    if (o->soundtrack_dir) snprintf(dir, sizeof dir, "%s", o->soundtrack_dir);
    else oracles_settings_soundtrack_folder(s->settings, s->info.game == ORACLES_GAME_SEASONS ? ORACLES_SETTINGS_SEASONS : ORACLES_SETTINGS_AGES, dir, sizeof dir);
    if (!dir[0]) return;
    /* The driver's addresses and the songs' names are the original games'. */
    if (!s->profile || !oracles_rom_is_original(&s->info)) {
        if (o->soundtrack_dir) fprintf(stderr, "oracles: soundtrack: it plays on the original US ROMs only\n");
        return;
    }
    s->soundtrack = oracles_soundtrack_open(dir, oracles_compat_guest_tables(s->profile)->sound_names, rate_hz);
    if (!s->soundtrack) {
        if (o->soundtrack_dir) fprintf(stderr, "oracles: soundtrack: no song in %s (mus_overworld.mp3, ...)\n", dir);
        return;
    }
    if (!s->guest) s->guest = oracles_guest_attach(s->core, s->profile);
    if (!s->guest || oracles_guest_arm_music(s->guest) != 0) {
        fprintf(stderr, "oracles: soundtrack: the sound driver cannot be hooked in this ROM; the game's music plays\n");
        oracles_session_soundtrack_stop(s);
        return;
    }
    s->soundtrack_setting = s->settings->soundtrack;
    turn(s, o->soundtrack_dir || s->soundtrack_setting);
    fprintf(stderr, "oracles: soundtrack %s: %u songs from %s; F4 switches it\n", s->soundtrack_on ? "on" : "off", oracles_soundtrack_count(s->soundtrack), dir);
}

void oracles_session_soundtrack_configure(session *s, oracles_host_run_config *config)
{
    if (!s->soundtrack) return;
    config->mix_audio = mix;
    config->mix_audio_opaque = s;
}

void oracles_session_soundtrack_toggle(session *s)
{
    if (!s->soundtrack) {
        fprintf(stderr, "oracles: soundtrack: none for this game\n");
        if (s->pause) oracles_pause_notice(s->pause, "No soundtrack for this game: no MP3 found in its folder");
        return;
    }
    turn(s, !s->soundtrack_on);
    s->settings->soundtrack = s->soundtrack_setting = s->soundtrack_on;   /* a choice made in game is remembered */
    oracles_settings_store(s->settings);
    tell(s);
}

void oracles_session_soundtrack_follow_setting(session *s)
{
    if (!s->soundtrack || s->settings->soundtrack == s->soundtrack_setting) return;
    s->soundtrack_setting = s->settings->soundtrack;
    turn(s, s->soundtrack_setting);
    fprintf(stderr, "oracles: soundtrack %s\n", s->soundtrack_on ? "on" : "off");
}

void oracles_session_soundtrack_cleared(session *s)
{
    if (s->soundtrack) oracles_soundtrack_cleared(s->soundtrack);
}

void oracles_session_soundtrack_stop(session *s)
{
    oracles_soundtrack_close(s->soundtrack);
    s->soundtrack = NULL;
}
