/* The game's texts, read from a ROM image (docs/ROM_DATA_FORMATS.md, section 8).
 *
 * A text is found as getTextAddress finds it: the language's table gives, per
 * internal group, the offset of a list of 16-bit offsets, one per text, which
 * count from one of up to three bases chosen by the group (or, in a fan translation's getTextAddress, one of up to seven
 * chosen by its high nibble).  Internal groups 0
 * to 3 are the dictionary: the codes 2 to 5 insert one of their fragments; a
 * text TX_GGII is internal group GG + 4, index II.  The decoder expands the
 * dictionary and keeps every other byte, the control codes and their
 * parameter included, as the game's text engine reads them.  Every address is
 * a physical offset in the image: a list or a text that crosses a bank goes on
 * in the next one. */
#ifndef ORACLES_DATA_TEXT_H
#define ORACLES_DATA_TEXT_H

#include "oracles_rom.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ORACLES_TEXT_DICTIONARY_GROUPS 4u   /* internal groups of the dictionary, before the texts' */
#define ORACLES_TEXT_MAX 4096u              /* a decoded text's bytes, its terminator included, at most */
#define ORACLES_TEXT_BASES_MAX 7u

typedef struct OraclesTextSource {
    size_t table;           /* the language's table of groups */
    size_t bases[ORACLES_TEXT_BASES_MAX];   /* where the texts' offsets count from */
    unsigned splits[2];     /* the first internal group counted from bases[1], from bases[2]; 0x100: none is */
    unsigned sixteens;      /* 0, or the bases counted from by group >> 4, splits aside: an internal group past them has none */
    unsigned wide;          /* an OraclesTextWide: its characters of two bytes, a lead and a second byte, kept together */
    size_t pointers;        /* 0, or a table of 4-byte pointers (CPU address big-endian, bank, 0) a text group's list numbers
                             * its texts in, the bases aside (the Korean translation's); the dictionary's lists keep theirs */
} OraclesTextSource;

/* A language's characters of two bytes, as a fan translation adds them to the game's text: a lead byte, which the text
 * engine reads as a character, and a second byte, which the guest reads past it (guest.h) to draw the glyph of the
 * pair.  Chinese (the Chinese translation): a lead $10-$13 or $23-$26, any second byte, 2048 glyphs of 11 x 11 pixels, a
 * bit a pixel from the least significant, a clear bit ink; two characters in three cells of a line when the second
 * follows the first, one alone in two.  Korean (Herrero and team's translation): a lead $80-$89, a second byte $10 or
 * more, never a control code, (lead - $80) x 240 + second - $10 the syllable's place in KS X 1001, a glyph of 8 x 16
 * pixels in the US font's format (16 bytes, a row a byte, bit 7 the left column, a clear bit ink) and one cell. */
typedef enum OraclesTextWide {
    ORACLES_TEXT_WIDE_NONE = 0,
    ORACLES_TEXT_WIDE_CHINESE,
    ORACLES_TEXT_WIDE_KOREAN,
    ORACLES_TEXT_WIDE_COUNT
} OraclesTextWide;
#define ORACLES_TEXT_WIDE_GLYPH_BYTES 16u
/* Whether `c` leads a character of two bytes in that scheme. */
static inline int oracles_text_wide_lead(unsigned scheme, unsigned c)
{
    if (scheme == ORACLES_TEXT_WIDE_CHINESE) return (c >= 0x10u && c <= 0x13u) || (c >= 0x23u && c <= 0x26u);
    if (scheme == ORACLES_TEXT_WIDE_KOREAN) return c >= 0x80u && c <= 0x89u;
    return 0;
}
/* Whether a lead and the byte after it are a character of two bytes: any second byte in Chinese, $10 or more in Korean
 * (a lead before a control code is a byte alone, which the game draws as it is). */
static inline int oracles_text_wide_pair(unsigned scheme, unsigned lead, unsigned second)
{
    return oracles_text_wide_lead(scheme, lead) && (scheme != ORACLES_TEXT_WIDE_KOREAN || second >= 0x10u);
}
/* The glyph of a lead and its second byte, or -1 for a pair that names none. */
static inline int oracles_text_wide_glyph(unsigned scheme, unsigned lead, unsigned second)
{
    if (!oracles_text_wide_lead(scheme, lead) || second > 0xffu) return -1;
    if (scheme == ORACLES_TEXT_WIDE_CHINESE) return lead <= 0x13u ? (int)((lead - 0x10u) << 8 | second) : (int)(0x400u + ((lead - 0x23u) << 8 | second));
    return second < 0x10u ? -1 : (int)((lead - 0x80u) * 240u + second - 0x10u);
}
/* The glyphs of a scheme's font: 2048 (Chinese), 2400 (Korean: ten leads of 240), 0 for none. */
static inline unsigned oracles_text_wide_glyphs(unsigned scheme)
{
    return scheme == ORACLES_TEXT_WIDE_CHINESE ? 2048u : scheme == ORACLES_TEXT_WIDE_KOREAN ? 2400u : 0u;
}
/* The cells of a line a character takes: a Chinese one two, or one when it pairs with the one before it (`paired`); a
 * Korean one, one. */
static inline unsigned oracles_text_wide_cells(unsigned scheme, int paired)
{
    return scheme == ORACLES_TEXT_WIDE_CHINESE ? (paired ? 1u : 2u) : 1u;
}
/* Whether a scheme pairs its characters (Chinese): two take three cells. */
static inline int oracles_text_wide_pairs(unsigned scheme) { return scheme == ORACLES_TEXT_WIDE_CHINESE; }
/* The length of the unit of a decoded text at `at`: a character of two bytes in that scheme, a control code and its
 * parameter, or a byte (the last one alone). */
static inline size_t oracles_text_unit(unsigned scheme, const uint8_t *text, size_t length, size_t at)
{
    if (at + 1u >= length) return 1;
    return (text[at] >= 0x06u && text[at] < 0x10u) || oracles_text_wide_pair(scheme, text[at], text[at + 1u]) ? 2u : 1u;
}

/* The number of internal groups of the table (its first list follows it), or 0 when the table cannot be read. */
unsigned oracles_text_groups(const OraclesRom *rom, const OraclesTextSource *source);
/* The number of texts of internal group `group` (ORACLES_TEXT_DICTIONARY_GROUPS or more): 0 for a group that shares
 * group 0's list, as the game's empty groups do; a list ends where the next text group's begins, the last one where
 * the first base begins.  Negative on an error (ORACLES_ERR_*). */
int oracles_text_count(const OraclesRom *rom, const OraclesTextSource *source, unsigned group);
/* The physical offset of a text or a fragment, or a negative ORACLES_ERR_*. */
long oracles_text_address(const OraclesRom *rom, const OraclesTextSource *source, unsigned group, unsigned index);
/* Text `index` of internal group `group` decoded into `out`: the dictionary expanded, a 0 at its end, its length
 * with that 0 in *length; a character of two bytes kept whole in a wide source (oracles_text_wide_pair: any second byte
 * in Chinese, $10 or more in Korean).  ORACLES_ERR_CAPACITY past `capacity` bytes or a dictionary nested too deep. */
int oracles_text_decode(const OraclesRom *rom, const OraclesTextSource *source, unsigned group, unsigned index,
                        uint8_t *out, size_t capacity, size_t *length);

/* Whether two decoded texts give the text engine the same commands, in the same order: every control code with its
 * parameter, but those that only lay the text out or name the hero (the line break, \stop, which opens the next box,
 * \Link and \Child, and the colours), up to the first \jump or cmd8, which end the text as the engine reads it. */
int oracles_text_same_commands(const uint8_t *a, size_t a_length, const uint8_t *b, size_t b_length);
/* The longest line of a decoded text, in characters: a control code that prints in the line (\Link, \Child, \num1,
 * \num2, \opt, \item, \sym) counts as the game draws it; \heartpiece draws apart; the bytes after a \jump or a cmd8,
 * which end the text, are another text's. */
unsigned oracles_text_longest_line(const uint8_t *text, size_t length);
/* The same in the cells of a line, a character of two bytes of `scheme` counted as oracles_text_wide_cells has it: in
 * Chinese the second of two characters that follow each other in a line pairs with the first, unless a \col comes
 * between them; a number takes one cell with `one_digit` (a number the code never sets past 9). */
unsigned oracles_text_longest_line_wide(unsigned scheme, const uint8_t *text, size_t length, int one_digit);

/* The text box's font, as the compact text lays a line out: character c, from ORACLES_TEXT_FIRST_CHARACTER, is a cell of
 * 8 x 16 pixels at the font's start + 16 c in the ROM, a byte a row, its bit 7 the left column, a clear bit ink
 * (retrieveTextCharacter).  A character's width is its columns from the first to the last of ink; it moves the pen by
 * its width and a column, a blank character by ORACLES_TEXT_SPACE_ADVANCE, and one whose ink reaches its cell's right
 * edge by its width alone: it goes on in the next cell, as the halves of the A and B buttons ($b8 $b9, $ba $bb) do. */
#define ORACLES_TEXT_FIRST_CHARACTER 0x10u
#define ORACLES_TEXT_CELL_WIDTH 8u
#define ORACLES_TEXT_SPACE_ADVANCE 5u
typedef struct OraclesTextFont {
    uint8_t left[256];      /* a character's first column of ink in its cell */
    uint8_t width[256];     /* its columns from the first to the last of ink; 0 for a blank one and below the first character */
    uint8_t advance[256];   /* how far it moves the pen; 0 below the first character */
} OraclesTextFont;
/* The widths of the font at physical offset `font_start` (gfx_font_start's, where character 0 would be);
 * ORACLES_ERR_RANGE when its characters are not all in the image. */
int oracles_text_font(const OraclesRom *rom, size_t font_start, OraclesTextFont *font);
/* The same font at the game's fixed advance (the classic text in a box wider than the game's): every character a whole
 * cell, from its first column, moving the pen by a cell; a blank one draws nothing.  A line laid out in it is the game's
 * own layout, a character a tile. */
void oracles_text_font_fixed(const OraclesTextFont *font, OraclesTextFont *fixed);

/* A line as the compact text lays it out, its characters placed one after the other at a pen, in pixels: a character
 * moves it by its advance; a whole one (a symbol, $06: an icon or a kanji, or a choice's cursor place) takes a whole tile
 * from the next tile's edge; a character with ink starts the next tile when the tile it would share holds ink of another
 * attribute (a tile has one palette).  After a character whose ink reaches its cell's right edge, the next one joins it
 * when its own ink starts its cell, and keeps a column before it otherwise.  A tile column takes its ink's attribute,
 * else a blank character's on it.  The
 * guest's transaction draws a line so and the layout of the texts (language_wrap.c) measures it so: one rule for both. */
#define ORACLES_TEXT_LINE_TILES 32u   /* a line's tile columns at most, 256 pixels */
#define ORACLES_TEXT_LINE_CHARACTERS_MAX 64u   /* a line's characters the compact text keeps at most: 128 pixels, two a character */
typedef struct OraclesTextPen {
    unsigned pen;                                  /* where the next character goes */
    unsigned end;                                  /* past the last column drawn */
    uint8_t attribute[ORACLES_TEXT_LINE_TILES];    /* each tile column's */
    uint8_t inked[ORACLES_TEXT_LINE_TILES];        /* the tile column holds ink */
    uint8_t marked[ORACLES_TEXT_LINE_TILES];       /* it has an attribute */
    int joined;                                    /* the last character's ink reached its cell's right edge */
} OraclesTextPen;
/* Character `c` of `attribute` placed at the pen, `whole` for a symbol or a cursor's place: its first column drawn in
 * *start, the first column of its cell drawn in *from and how many in *drawn (its ink's, 0 for a blank character, a
 * cell for a whole one); the pen moved on.  The pen starts zeroed. */
void oracles_text_place(OraclesTextPen *pen, const OraclesTextFont *font, uint8_t c, uint8_t attribute, int whole, unsigned *start, unsigned *from,
                        unsigned *drawn);

#ifdef __cplusplus
}
#endif

#endif
