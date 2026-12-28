/* The player's soundtrack: MP3 files that play in place of the game's songs, without SDL.  A folder a game, a file a
 * song under the song's name (constants/common/music.s, lower case: mus_overworld.mp3); a song without a file stays the
 * game's.  Beside them soundtrack.txt, a line each, all optional:
 *
 *   volume 50                          the files' volume in percent, 100 without the line
 *   loop mus_overworld 0.52 78.73      in seconds: at the second time the song goes on from the first, what is left of
 *                                      the file fading under it; without the line the whole file is played again
 *
 * The files are read as they play. */
#ifndef ORACLES_SOUNDTRACK_H
#define ORACLES_SOUNDTRACK_H

#include <stddef.h>
#include <stdint.h>

#define ORACLES_SOUNDTRACK_SONGS 256u

typedef struct OraclesSoundtrack OraclesSoundtrack;

/* What the game's sound driver does, after a frame (guest.h, OraclesGuestMusic). */
typedef struct OraclesSoundtrackState {
    uint8_t song;       /* the song the game plays, 0 for none */
    int held;           /* stopped where it is */
    unsigned starts;    /* changes when a song starts, the same one again included */
    float volume;       /* 0 to 1 */
    int silent;         /* the game's own music is heard: the file goes on unheard, to be where the song is when it is back */
} OraclesSoundtrackState;

/* The songs of `names` (ORACLES_SOUNDTRACK_SONGS, "" for none) `dir` has a file for, to be mixed at `rate_hz`; what is
 * wrong with a file or a line goes to the standard error, and it is left out.  NULL when there is none to play. */
OraclesSoundtrack *oracles_soundtrack_open(const char *dir, const char *const *names, unsigned rate_hz);
void oracles_soundtrack_close(OraclesSoundtrack *soundtrack);
unsigned oracles_soundtrack_count(const OraclesSoundtrack *soundtrack);
/* The songs it has, 1 each, ORACLES_SOUNDTRACK_SONGS bytes that live as long as it does. */
const uint8_t *oracles_soundtrack_songs(const OraclesSoundtrack *soundtrack);
/* Follows the game: a song it has starts, goes on, or gives way to another or to silence. */
void oracles_soundtrack_follow(OraclesSoundtrack *soundtrack, const OraclesSoundtrackState *state);
/* Adds the next `count` / 2 stereo frames to `samples`. */
void oracles_soundtrack_mix(OraclesSoundtrack *soundtrack, int16_t *samples, size_t count);
/* The host's sound was cut (the pause): what is mixed next fades in from silence. */
void oracles_soundtrack_cleared(OraclesSoundtrack *soundtrack);

#endif
