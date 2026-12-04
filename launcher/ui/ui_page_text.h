/* Display › Text, without SDL: the page Display's Text link opens in place of Display's own rows, as Advanced does, with
 * a preview of the text box beside them (16:9, under the title) or above them (4:3).
 *
 * Four rows: Text, Classic (the game's fixed-width letters) or Compact (each letter its own width), settings.txt's
 * text=; Text box, Standard (the game's) or Wide (the port's, 192 pixels of text), text_box=; Text size, Normal, Large
 * (about half as big again, in whole screen pixels) or Very large (twice), text_size=normal|large|xlarge; Text speed,
 * Classic (letter by letter, at the file screen's speed) or Instant (each line whole), text_speed=classic|instant.  The
 * first three belong to Enhanced: in Faithful they are dimmed and inert, "Enhanced only."; Text speed changes the game's
 * pace, not its picture, and is live in either profile, for every game, so that Display's Text link is dimmed only
 * where none of the rows is.  Text box and Text size are live where the game's profile qualifies them (the Oracles
 * and the fan games), else dimmed and inert, "Not available for this game.", the summary leaving them out.  From the pause, a row acts at once or not at all: Text
 * and Text box, which a game lays its texts out for at its start, are dimmed and inert there, "Change it from the home
 * screen."; Text size applies at once, by the running game's profile, Text speed when the game resumes, dimmed for a
 * game whose profile has no instant text.  A row the command line gave for the run (--text, --text-box, --text-size)
 * is dimmed and inert.  Up and down move through the rows and wrap, left and right
 * change the highlighted one, OK takes its next choice; Back returns to Display, on Text.
 *
 * The preview: the band of the view the game will play in (View's size in the screen's shape; Faithful's 160x144), at
 * its proportions, the status bar's band at its top, the box at its bottom, 8 pixels above the band's edge and centred
 * across, at the size it will take there: Text size's choice where the box so enlarged fits the view, else the next size
 * down, as the Enhanced view chooses (view.h: Very large where twice the box fits across the view; Large where the box
 * at k + ceil(k / 2) screen pixels a pixel fits the frame shown at k, text_box_enlarge.h), with a note when the choice
 * falls back.  Its text is the port's own sample, laid out in the box's two lines in the font of the game's original ROM
 * (a fan game's base ROM's), each letter at its cell (Classic) or its own width (Compact); without that ROM its words
 * are bars. */
#ifndef ORACLES_UI_PAGE_TEXT_H
#define ORACLES_UI_PAGE_TEXT_H

#include "ui_page_nav.h"

#include <stddef.h>
#include <stdint.h>

extern const char *const oracles_display_text_choices[2];       /* "Classic", "Compact": settings.txt's text= */
extern const char *const oracles_display_text_box_choices[2];   /* "Standard", "Wide": text_box= standard, wide */
#define ORACLES_DISPLAY_TEXT_SIZES 3
extern const char *const oracles_display_text_size_choices[ORACLES_DISPLAY_TEXT_SIZES];   /* "Normal", "Large", "Very large" */
extern const char *const oracles_display_text_speed_choices[2];   /* "Classic", "Instant": text_speed= classic, instant */
#define ORACLES_DISPLAY_TEXT_ROWS 4u   /* Text, Text box, Text size, Text speed */
/* A Text row's choices and their count. */
const char *const *oracles_display_text_row_choices(unsigned row, unsigned *count);

/* The game shown plays in Japanese, from the home screen: its own font draws the text, Text keeps Classic, Compact greyed
 * with "Not available in Japanese." (oracles_display_japanese_reason) in its note's place; the choice kept stays for the
 * other languages.  The Text the game takes, so: Classic in Japanese, else the one chosen. */
int oracles_display_japanese(const OraclesHomeNav *nav);
extern const char oracles_display_japanese_reason[];
int oracles_display_text_shown(const OraclesHomeNav *nav);
/* The game shown plays in Chinese (1) or Korean (2), 0 in another language: from the home screen its page's language,
 * in the pause the running game's (nav->text_cjk).  Text keeps Classic and Text box Standard, Compact and Wide greyed,
 * "Chinese keeps the game's text box." or "Korean keeps the game's text box." (oracles_display_cjk_reasons) in both
 * rows' notes' place; the choices kept stay for the other languages.  The Text box the game takes, so: Standard in
 * Chinese and Korean, else the one chosen. */
int oracles_display_cjk(const OraclesHomeNav *nav);
extern const char *const oracles_display_cjk_reasons[2];
int oracles_display_text_box_shown(const OraclesHomeNav *nav);
/* Text, Text box and Text size apply in Enhanced chosen. */
int oracles_display_text_applies(const OraclesHomeNav *nav);
/* The Text link applies where one of its rows does: Text speed's everywhere but for a game whose profile has no
 * instant text, in the pause, or on the home screen a page whose ROM is unrecognised (a hack, a randomizer seed). */
int oracles_display_text_link_applies(const OraclesHomeNav *nav);
/* A Text row changes (ORACLES_DISPLAY_LETTERS, _TEXT_BOX, _TEXT_SIZE, _TEXT_SPEED): in Enhanced (Text size, from the
 * pause, the running game's), the box and the size where the game's profile qualifies them, Text and Text box not from
 * the pause, and none the command line gave; Text speed in either profile, but not for a game that has no instant text
 * (the pause's, or an unrecognised ROM's page), "Needs an original ROM.", or a fan game's reason for an image the port
 * knows whose profile does not have it. */
int oracles_display_text_row_live(const OraclesHomeNav *nav, unsigned row);
/* Beside the link, what applies: "Compact · Wide · Normal", the box and the size left out where the game's profile does
 * not qualify them, "As the game" in Faithful, and " · Instant" after it when Instant is chosen and the game has it. */
void oracles_display_text_summary(const OraclesHomeNav *nav, char *out, size_t capacity);
/* A Text row's explanation, 16:9's beside its choices or 4:3's shorter one in the header; the link's
 * ("Letters, box, size and speed, with a preview."). */
const char *oracles_display_text_explanation(unsigned row, int four_three);
/* A Text row's note, under its explanation (16:9) or on the help's note line (4:3), empty for none: "Enhanced only." in
 * Faithful, a fan game's reason, "Change it from the home screen." from the pause, Text's savestates ("Savestates taken
 * with Compact need Compact.") and Text box's ("Savestates taken with Wide need Wide."), Text size's fallback in the view chosen ("Normal in this view: no room for a larger
 * box."), Text speed's in a pause that refuses it ("Needs an original ROM.", or a fan game's reason). */
const char *oracles_display_text_note(const OraclesHomeNav *nav, unsigned row);

/* The preview, in the game's pixels. */
#define ORACLES_DISPLAY_SAMPLE_W 192u   /* the widest box's text, the wide box's */
#define ORACLES_DISPLAY_SAMPLE_H 32u    /* its two lines of 16 */
typedef struct OraclesDisplayTextPreview {
    int view_w, view_h;          /* the band */
    int box_w, box_h;            /* the box: 144 x 40, the wide one 208 x 40 */
    int text_w;                  /* its text's width: 128, 192 */
    int compact;
    int size;                    /* the size it takes: 0 Normal, 1 Large, 2 Very large */
    unsigned scale_num, scale_den;   /* the box's pixels against the band's: 1, (k + ceil(k / 2)) / k, 2 */
    char label[112];             /* the view, its size and the box's, and how large it shows; in Faithful, the game's box */
    const char *note;            /* that the size chosen falls back here, else empty */
    int floating, neutral;       /* HUD on Floating in Enhanced: no band, the panels over the world; in their neutral gray */
    /* The panels as Display › Panels has them (oracles_display_floating_look): ABXY's places, their opacity in percent, B,
     * A and the hotkeys at the bottom right, the keyboard's block; the badges' names, X, Y, LB, RB, B and A, or the keys
     * bound to them; the pad's six tiles (Display › Panels with Item hotkeys on); and on Display › Panels the panels
     * alone, no box; their pixel in quarters of the game's (oracles_display_panels_quarters): 2 at half scale (Near, or
     * Small at 2x or more), 3 at three quarters (Medium at 2.5x or more), else 4 (0 taken as 4); and that pixel in the
     * game's as the screen shows it with Medium or Small, rounded to its whole pixels (oracles_floating_screen_unit over
     * the picture's scale: 0.75 at 4x, 2/3 at 3x; 0, as in Near, taken as quarters / 4), in double precision as the
     * mockup's script divides: at 3x the float's 2/3 rounds the preview's half pixels up where the mockup's rounds them down. */
    int abxy, right, keyboard, pad, panels_page;
    unsigned quarters;
    double panels_pixel;
    unsigned opacity;
    char badges[6][3];
    uint8_t sample[ORACLES_DISPLAY_SAMPLE_H][ORACLES_DISPLAY_SAMPLE_W];   /* the text's ink, 1, its first `text_w` columns */
} OraclesDisplayTextPreview;
void oracles_display_text_preview(const OraclesHomeNav *nav, OraclesDisplayTextPreview *out);
/* Display › Panels' preview: the band of the view the game will play in with the panels over it, no box; its label the
 * view and its size, ", item hotkeys on" after them where the game has them on (the pad's tiles then shown). */
void oracles_display_panels_preview(const OraclesHomeNav *nav, OraclesDisplayTextPreview *out);
/* The panels' look, Display › Panels' settings, in a preview. */
void oracles_display_floating_look(const OraclesHomeNav *nav, OraclesDisplayTextPreview *out);
/* The sample laid out in `font` (NULL, or one not read: its words as bars), Classic or `compact`, in two lines of
 * `text_w` pixels. */
void oracles_display_text_sample(const OraclesHomeFont *font, int compact, unsigned text_w,
                                 uint8_t out[ORACLES_DISPLAY_SAMPLE_H][ORACLES_DISPLAY_SAMPLE_W]);

#endif
