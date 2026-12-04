/* The compact text (guest.h): the font's widths, the layout of a line and its steps, its composition and its reveal,
 * the search of the transaction's points, and the transaction on a synthetic ROM (no game data) on both cores, a
 * savestate taken within a line included.  At
 * each routine's address of the game's tables, in its bank,
 *   drawLineOfText:           hl = the word at $c0f2 ; ld de,w7LineTextBuffer ; ld bc,w7TextGfxBuffer ; loop: ld a,(hli) ; or a ;
 *                             ret z ; cp 2 ; jr nz,+ ; call printName ; jr loop ; + cp 1 ; jr nz,+ ; push hl ;
 *                             ld hl,w7TextboxOptionPositions ; call textControlCodeC_2 ;
 *                             pop hl ; ld a,' ' ; + call setLineTextBuffers ; call drawCell ; jr loop
 *   setLineTextBuffers:       ld (de),a ; push de ; then at e + $10, $20, $30 and $40 the attribute $80, the delay 4, the
 *                             sound $a0 and no sound effect ; pop de ; ld a,(de) ; inc e ; ret
 *   printName ($7100):        ld a,$10 ; call setLineTextBuffers ; call drawCell ; ret (a name's character, from another call)
 *   drawCell ($7000):         the character's 16 rows from a copy of the font at $1000, its ink in the low plane, at bc,
 *                             after 65,536 cycles of nothing when $c0f4 says so: a line then spans frames
 *   textControlCodeC_2:       ld a,e ; add a ; or $60 ; ld b,a ; inc b ; ld (hl),b ; ret
 *   displayNextTextCharacter: ld de,$d1f0 ; ld hl,w7LineAttributesBuffer ; ld a,e ; sub $20 ; ld e,a ; ld a,(hl) ;
 *                             ld (de),a ; ld d,>w7NextTextColumnToDisplay ; ld e,<w7NextTextColumnToDisplay ; ld a,(de) ;
 *                             inc a ; ld (de),a ; ret
 * called from a loop as $c0f0 says, WRAM bank 7 mapped, the line's characters written by the test at $c100 (1 a
 * choice's cursor place), or at w7SecretText1 for a secret's; on the user's ROMs too, when $ORACLES_ROM_DIR names them:
 * the points and the font.  The Chinese text's transaction too (guest.h, oracles_guest_arm_chinese), on the same ROM,
 * its line's bytes in the bank w7ActiveBank names, a savestate taken within a line included.  And the Korean text's
 * (oracles_guest_arm_korean) on a synthetic ROM of its own: a retrieveTextCharacter that copies a glyph of a font in bank
 * 0 into both planes at bc (after $c0f4 x 65,536 cycles of nothing), called after setLineTextBuffers by a
 * drawLineOfText and an inventory first pass, by a scroll's `ld bc,w7TextGfxBuffer+$1e0`, and alone; a count's `inc e /
 * bit 4,e`; each at the tables' places, run as $c0f0 says on the text at $c0f2, bc $c0f8 bytes into w7TextGfxBuffer.  The
 * Chinese text's inventory, its first pass and its scroll, on that ROM too. */
#include "core.h"
#include "guest.h"
#include "oracles_text.h"
#include "state.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

#define FONT_START 0x70720u   /* 1c:4720, both games' gfx_font_start */
#define FONT_COPY 0x1000u     /* the copy drawCell reads, in bank 0 */
#define DRAW_CELL 0x7000u
#define GLYPH_I 0x69u
#define GLYPH_A 0x41u
#define GLYPH_FULL 0x7fu
#define BUTTON_LEFT 0xb8u     /* the A button's halves, one glyph across two cells */
#define BUTTON_RIGHT 0xb9u
#define PLACE 0x01u           /* in the test's line: a choice's cursor place */
#define NAME 0x02u            /* and a name's character, $10, printed from another call of setLineTextBuffers */
#define NAME_CALL 0x7100u

/* A font of five glyphs at `at`: 'i' one column of ink (3), 'A' six (1 to 6), $7f all eight, and a button's halves, the
 * left one's ink in columns 3 to 7, the right one's in 0 to 4. */
static void write_font(uint8_t *at)
{
    memset(at, 0xff, 16u * 0x100u);
    for (unsigned row = 2; row < 14u; row++) {
        at[16u * GLYPH_I + row] = 0xef;
        at[16u * GLYPH_A + row] = row & 1u ? 0x81 : 0xbd;
        at[16u * GLYPH_FULL + row] = 0x00;
        at[16u * BUTTON_LEFT + row] = 0xe0;
        at[16u * BUTTON_RIGHT + row] = 0x07;
    }
}

static void test_font(void)
{
    uint8_t *rom = calloc(1024u * 1024u, 1);
    if (!rom) { failures++; return; }
    write_font(rom + FONT_START);
    const OraclesRom image = { rom, 1024u * 1024u };
    OraclesTextFont font;
    CHECK(oracles_text_font(&image, FONT_START, &font) == ORACLES_OK);
    CHECK(font.left[GLYPH_I] == 3 && font.width[GLYPH_I] == 1 && font.advance[GLYPH_I] == 2);
    CHECK(font.left[GLYPH_A] == 1 && font.width[GLYPH_A] == 6 && font.advance[GLYPH_A] == 7);
    CHECK(font.left[GLYPH_FULL] == 0 && font.width[GLYPH_FULL] == 8 && font.advance[GLYPH_FULL] == 8);   /* up to the edge: its width */
    CHECK(font.left[BUTTON_LEFT] == 3 && font.width[BUTTON_LEFT] == 5 && font.advance[BUTTON_LEFT] == 5);   /* it goes on in the next cell */
    CHECK(font.left[BUTTON_RIGHT] == 0 && font.width[BUTTON_RIGHT] == 5 && font.advance[BUTTON_RIGHT] == 6);
    CHECK(font.width[' '] == 0 && font.advance[' '] == ORACLES_TEXT_SPACE_ADVANCE);
    CHECK(font.advance[0x06] == 0 && font.width[0x0f] == 0);   /* control codes: no character */
    const OraclesRom short_image = { rom, FONT_START + 16u * 0xffu };
    CHECK(oracles_text_font(&short_image, FONT_START, &font) == ORACLES_ERR_RANGE);
    free(rom);
}

static OraclesTextFont test_font_table(void)
{
    OraclesTextFont font;
    memset(&font, 0, sizeof font);
    for (unsigned c = ORACLES_TEXT_FIRST_CHARACTER; c < 0x100u; c++) font.advance[c] = ORACLES_TEXT_SPACE_ADVANCE;
    font.left[GLYPH_I] = 3; font.width[GLYPH_I] = 1; font.advance[GLYPH_I] = 2;
    font.left[GLYPH_A] = 1; font.width[GLYPH_A] = 6; font.advance[GLYPH_A] = 7;
    font.width[GLYPH_FULL] = 8; font.advance[GLYPH_FULL] = 8;
    font.left[BUTTON_LEFT] = 3; font.width[BUTTON_LEFT] = 5; font.advance[BUTTON_LEFT] = 5;
    font.width[BUTTON_RIGHT] = 5; font.advance[BUTTON_RIGHT] = 6;
    return font;
}

/* The characters of `text` (PLACE a cursor's place, a space), all of `attribute`. */
static unsigned characters_of(const char *text, uint8_t attribute, OraclesGuestCompactCharacter *out)
{
    unsigned n = 0;
    for (; text[n]; n++) {
        memset(&out[n], 0, sizeof out[n]);
        out[n].character = text[n] == PLACE ? ' ' : (uint8_t)text[n];
        out[n].whole = text[n] == PLACE || (uint8_t)text[n] < ORACLES_TEXT_FIRST_CHARACTER;
        out[n].attribute = attribute;
    }
    return n;
}

static void test_layout(void)
{
    const OraclesTextFont font = test_font_table();
    OraclesGuestCompactCharacter c[ORACLES_GUEST_LINE_CHARACTERS + 4u];
    OraclesGuestCompactLine line;
    oracles_guest_compact_layout(c, characters_of("Ai A", 0x80, c), &font, &line);
    CHECK(line.count == 4 && line.start[0] == 0 && line.start[1] == 7 && line.start[2] == 9 && line.start[3] == 14);
    CHECK(line.from[0] == 1 && line.drawn[0] == 6 && line.from[1] == 3 && line.drawn[1] == 1 && line.drawn[2] == 0);
    CHECK(line.pen == 21 && line.columns == 3 && line.steps == 4 && line.first[3] == 3 && line.overflows == 0);
    CHECK(oracles_guest_compact_shown(&line, 0) == 0 && oracles_guest_compact_shown(&line, 1) == 1);
    CHECK(oracles_guest_compact_shown(&line, 2) == 1 && oracles_guest_compact_shown(&line, 3) == 3);   /* the last: every column */
    /* Ink of another attribute starts the next tile; a blank character does not, and gives its attribute to a tile
     * without ink. */
    characters_of("AA   i", 0x80, c);
    for (unsigned k = 1; k < 5u; k++) c[k].attribute = 0x81;
    oracles_guest_compact_layout(c, 6, &font, &line);
    CHECK(line.start[1] == 8 && line.attribute[0] == 0x80 && line.attribute[1] == 0x81);
    CHECK(line.start[2] == 15 && line.start[4] == 25 && line.start[5] == 30);
    CHECK(line.attribute[2] == 0x81 && line.attribute[3] == 0x80 && line.attribute[15] == 0x80);
    /* A symbol and a cursor's place take a whole tile, from the next tile's edge. */
    oracles_guest_compact_layout(c, characters_of("i\x06i\x01" "A", 0x80, c), &font, &line);
    CHECK(line.start[1] == 8 && line.from[1] == 0 && line.drawn[1] == 8 && line.start[2] == 16);
    CHECK(line.start[3] == 24 && line.drawn[3] == 8 && line.start[4] == 32 && line.columns == 5);
    /* A glyph across two cells: its halves joined, no column between them; a letter after a half that reaches its cell's
     * edge keeps a column before it. */
    oracles_guest_compact_layout(c, characters_of("i\xb8\xb9i\xb8" "A", 0x80, c), &font, &line);
    CHECK(line.start[1] == 2 && line.start[2] == 7 && line.from[2] == 0 && line.start[3] == 13);
    CHECK(line.start[4] == 15 && line.start[5] == 21 && line.from[5] == 1);
    /* Sixteen characters of a whole cell each: the line's 128 pixels, a step each. */
    char full[24];
    memset(full, GLYPH_FULL, 16); full[16] = 0;
    oracles_guest_compact_layout(c, characters_of(full, 0x80, c), &font, &line);
    CHECK(line.count == 16 && line.start[15] == 120 && line.pen == 128 && line.columns == 16 && line.steps == 16);
    /* More: past the 128 pixels, the characters are not drawn. */
    memset(full, GLYPH_FULL, 18); full[18] = 0;
    oracles_guest_compact_layout(c, characters_of(full, 0x80, c), &font, &line);
    CHECK(line.count == 16 && line.overflows == 2 && line.pen == 128);
    /* Twenty-one characters: the space joins the step before it, then the narrowest neighbours, the leftmost first,
     * until sixteen steps; each character in one. */
    oracles_guest_compact_layout(c, characters_of("iiiiiiiiii iiiiiiiiii", 0x80, c), &font, &line);
    CHECK(line.count == 21 && line.pen == 45 && line.columns == 6 && line.steps == 16);
    CHECK(line.first[0] == 0 && line.first[16] == 21);
    unsigned joined_space = 0;
    for (unsigned s = 0; s < line.steps; s++) {
        CHECK(line.first[s] < line.first[s + 1u]);
        if (line.first[s + 1u] == 11u) joined_space = 1;   /* the space (10) ends a step */
    }
    CHECK(joined_space);
    CHECK(oracles_guest_compact_shown(&line, 15) == 6);
    oracles_guest_compact_layout(c, 0, &font, &line);
    CHECK(line.count == 0 && line.columns == 0 && line.steps == 0);
}

/* The cell of a character as the game draws it in white (lo plane the font's row, hi plane $ff): ink `row_bits`. */
static void classic_cell(uint8_t *cell, uint8_t row_bits)
{
    for (unsigned r = 0; r < 16u; r++) {
        cell[2u * r] = (uint8_t)~row_bits;
        cell[2u * r + 1u] = 0xff;
    }
}

/* Pixel x, row r of composed tiles: its colour (0 to 3). */
static unsigned pixel(const uint8_t *gfx, unsigned x, unsigned r)
{
    const unsigned at = x / 8u * 32u + 2u * r, bit = 0x80u >> (x % 8u);
    return ((gfx[at] & bit) ? 1u : 0u) | ((gfx[at + 1u] & bit) ? 2u : 0u);
}

static void test_compose(void)
{
    const OraclesTextFont font = test_font_table();
    OraclesGuestCompactCharacter c[4];
    characters_of("AiA", 0x80, c);
    classic_cell(c[0].cell, 0x7e);   /* 'A': ink in columns 1 to 6 */
    classic_cell(c[1].cell, 0x10);   /* 'i': column 3 */
    classic_cell(c[2].cell, 0x42);   /* 'A': 1 and 6 */
    OraclesGuestCompactLine line;
    oracles_guest_compact_layout(c, 3, &font, &line);
    uint8_t out[ORACLES_GUEST_LINE_GFX_BYTES];
    oracles_guest_compact_compose(&line, c, out);
    for (unsigned r = 0; r < 16u; r++) {
        CHECK(pixel(out, 0, r) == 2 && pixel(out, 5, r) == 2 && pixel(out, 6, r) == 3);   /* the first A, then the gap */
        CHECK(pixel(out, 7, r) == 2 && pixel(out, 8, r) == 3);                             /* the i, its column 3 at the pen */
        CHECK(pixel(out, 9, r) == 2 && pixel(out, 10, r) == 3 && pixel(out, 13, r) == 3 && pixel(out, 14, r) == 2);
        CHECK(pixel(out, 15, r) == 3 && pixel(out, 127, r) == 3);
    }
    /* The A button's halves (ink in columns 3 to 7, then 0 to 4): one glyph of ten columns of ink, none blank inside. */
    characters_of("\xb8\xb9", 0x80, c);
    classic_cell(c[0].cell, 0x1f);
    classic_cell(c[1].cell, 0xf8);
    oracles_guest_compact_layout(c, 2, &font, &line);
    oracles_guest_compact_compose(&line, c, out);
    for (unsigned r = 0; r < 16u; r++) {
        for (unsigned x = 0; x < 10u; x++) CHECK(pixel(out, x, r) == 2);
        CHECK(pixel(out, 10, r) == 3);
    }
}

static void put(uint8_t *rom, size_t at, const uint8_t *bytes, size_t count) { memcpy(rom + at, bytes, count); }

static void test_find(const OraclesGuestTables *t)
{
    const size_t size = 1024u * 1024u;
    uint8_t *rom = calloc(size, 1);
    if (!rom) { failures++; return; }
    const uint8_t written[] = { 0x7b, 0xd6, 0x20, 0x5f, 0x7e, 0x12, 0x16, 0xd0, 0x1e, 0xd0 };
    const uint8_t kept[] = { 0x7b, 0x87, 0xf6, 0x60, 0x47, 0x04, 0x70 };
    const size_t reveal_at = oracles_rom_offset(t->display_next_text_character.bank, t->display_next_text_character.addr);
    const size_t place_at = oracles_rom_offset(t->text_control_code_option.bank, t->text_control_code_option.addr);
    CHECK(oracles_guest_find_reveal_point(t, rom, size) == 0 && oracles_guest_find_cursor_place_point(t, rom, size) == 0);
    put(rom, reveal_at + 0x37u, written, sizeof written);   /* where the games have them */
    put(rom, place_at + 0x0cu, kept, sizeof kept);
    CHECK(oracles_guest_find_reveal_point(t, rom, size) == t->display_next_text_character.addr + 0x3du);
    CHECK(oracles_guest_find_cursor_place_point(t, rom, size) == t->text_control_code_option.addr + 0x12u);
    put(rom, reveal_at + 0x10u, written, sizeof written);   /* twice: none taken */
    CHECK(oracles_guest_find_reveal_point(t, rom, size) == 0);
    memset(rom + reveal_at + 0x10u, 0, sizeof written);
    rom[reveal_at + 0x37u + 9u] = 0xd1;   /* another variable than w7NextTextColumnToDisplay */
    CHECK(oracles_guest_find_reveal_point(t, rom, size) == 0);
    memset(rom + place_at + 0x0cu, 0, sizeof kept);
    put(rom, place_at + 0x40u, kept, sizeof kept);   /* past the routine's first $40 bytes */
    CHECK(oracles_guest_find_cursor_place_point(t, rom, size) == 0);
    free(rom);
}

static uint8_t *emit16(uint8_t *at, uint8_t opcode, unsigned value)
{
    *at++ = opcode;
    *at++ = (uint8_t)value;
    *at++ = (uint8_t)(value >> 8);
    return at;
}

static uint8_t *synthetic_rom(const OraclesGuestTables *t, OraclesGame game, size_t size)
{
    uint8_t *rom = calloc(size, 1);
    if (!rom) return NULL;
    memcpy(rom + 0x134, game == ORACLES_GAME_AGES ? "ZELDA NAYRU" : "ZELDA DIN", game == ORACLES_GAME_AGES ? 11 : 9);
    rom[0x143] = 0xc0; rom[0x147] = 0x1b; rom[0x148] = 0x05; rom[0x149] = 0x02;
    rom[0x100] = 0x00; rom[0x101] = 0xc3; rom[0x102] = 0x50; rom[0x103] = 0x01;   /* nop ; jp $0150 */
    uint8_t *at = rom + 0x150;
    at = emit16(at, 0x31, 0xc200);                                                 /* ld sp,$c200 */
    *at++ = 0x3e; *at++ = 0x07; *at++ = 0xe0; *at++ = 0x70;                        /* ld a,7 ; ldh (<SVBK),a */
    *at++ = 0x3e; *at++ = t->draw_line_of_text.bank; at = emit16(at, 0xea, 0x2000); /* ld a,bank ; ld ($2000),a */
    const unsigned loop = (unsigned)(at - rom);
    at = emit16(at, 0xfa, 0xc0f0);                                                 /* loop: ld a,($c0f0) */
    *at++ = 0xb7; *at++ = 0x28; *at++ = 0xfa;                                      /* or a ; jr z,loop */
    *at++ = 0xfe; *at++ = 0x01; *at++ = 0xf5;                                      /* cp 1 ; push af */
    *at++ = 0xaf; at = emit16(at, 0xea, 0xc0f0); *at++ = 0xf1;                     /* xor a ; ld ($c0f0),a ; pop af */
    *at++ = 0x20; *at++ = 0x05;                                                    /* jr nz,+5 */
    at = emit16(at, 0xcd, t->draw_line_of_text.addr);                             /* call drawLineOfText */
    *at++ = 0x18; *at++ = 0x03;                                                    /* jr +3 */
    at = emit16(at, 0xcd, t->display_next_text_character.addr);                   /* + call displayNextTextCharacter */
    emit16(at, 0xc3, loop);                                                        /* jp loop */
    write_font(rom + FONT_COPY);
    at = rom + oracles_rom_offset(t->draw_line_of_text.bank, t->draw_line_of_text.addr);
    at = emit16(at, 0xfa, 0xc0f2); *at++ = 0x6f; at = emit16(at, 0xfa, 0xc0f3); *at++ = 0x67;   /* hl = the word at $c0f2 */
    at = emit16(at, 0x11, t->line_text_buffer.addr);
    at = emit16(at, 0x01, t->text_gfx_buffer.addr);
    uint8_t *const top = at;
    *at++ = 0x2a; *at++ = 0xb7; *at++ = 0xc8;                                      /* loop: ld a,(hli) ; or a ; ret z */
    *at++ = 0xfe; *at++ = NAME; *at++ = 0x20; *at++ = 0x05;                        /* cp NAME ; jr nz,+5 */
    at = emit16(at, 0xcd, NAME_CALL);                                              /* call the name's print */
    *at = 0x18; at[1] = (uint8_t)(top - (at + 2)); at += 2;                       /* jr loop */
    *at++ = 0xfe; *at++ = PLACE; *at++ = 0x20; *at++ = 0x0a;                       /* cp PLACE ; jr nz,+ */
    *at++ = 0xe5; at = emit16(at, 0x21, t->textbox_option_positions.addr);        /* push hl ; ld hl,w7TextboxOptionPositions */
    at = emit16(at, 0xcd, t->text_control_code_option.addr);
    *at++ = 0xe1; *at++ = 0x3e; *at++ = ' ';                                       /* pop hl ; ld a,' ' */
    at = emit16(at, 0xcd, t->set_line_text_buffers.addr);                         /* + call setLineTextBuffers */
    at = emit16(at, 0xcd, DRAW_CELL);
    *at = 0x18; at[1] = (uint8_t)(top - (at + 2));                                 /* jr loop */
    const uint8_t keep[] = { 0x12, 0xd5,                                           /* ld (de),a ; push de */
                             0x7b, 0xc6, 0x10, 0x5f, 0x3e, 0x80, 0x12,             /* the attribute $80 at e + $10 */
                             0x7b, 0xc6, 0x10, 0x5f, 0x3e, 0x04, 0x12,             /* the delay 4 at e + $20 */
                             0x7b, 0xc6, 0x10, 0x5f, 0x3e, 0xa0, 0x12,             /* the sound $a0 at e + $30 */
                             0x7b, 0xc6, 0x10, 0x5f, 0xaf, 0x12,                   /* no sound effect at e + $40 */
                             0xd1, 0x1a, 0x1c, 0xc9 };                             /* pop de ; ld a,(de) ; inc e ; ret */
    put(rom, oracles_rom_offset(t->set_line_text_buffers.bank, t->set_line_text_buffers.addr), keep, sizeof keep);
    const uint8_t draw[] = { 0xf5, 0xfa, 0xf4, 0xc0, 0xb7, 0x28, 0x0c,               /* push af ; ld a,($c0f4) ; or a ; jr z,+ */
                             0xc5, 0x06, 0x10, 0x0e, 0x00, 0x0d, 0x20, 0xfd, 0x05, 0x20, 0xfa, 0xc1,   /* 16 x 256 dec c */
                             0xf1,                                                      /* + pop af */
                             0xe5, 0xd5, 0x6f, 0x26, 0x00, 0x29, 0x29, 0x29, 0x29,   /* push hl ; push de ; hl = 16 a */
                             0x11, (uint8_t)FONT_COPY, (uint8_t)(FONT_COPY >> 8), 0x19, 0x1e, 0x10,   /* + the font's copy ; ld e,16 */
                             0x2a, 0x02, 0x03, 0x3e, 0xff, 0x02, 0x03, 0x1d, 0x20, 0xf6,   /* a row: its ink low, $ff high */
                             0xd1, 0xe1, 0xc9 };
    put(rom, oracles_rom_offset(t->draw_line_of_text.bank, DRAW_CELL), draw, sizeof draw);
    uint8_t name[10] = { 0x3e, 0x10 };                                             /* ld a,$10 ; call setLineTextBuffers ; call drawCell ; ret */
    emit16(emit16(name + 2, 0xcd, t->set_line_text_buffers.addr), 0xcd, DRAW_CELL)[0] = 0xc9;
    put(rom, oracles_rom_offset(t->draw_line_of_text.bank, NAME_CALL), name, sizeof name);
    const uint8_t place[] = { 0x7b, 0x87, 0xf6, 0x60, 0x47, 0x04, 0x70, 0xc9 };
    put(rom, oracles_rom_offset(t->text_control_code_option.bank, t->text_control_code_option.addr), place, sizeof place);
    at = rom + oracles_rom_offset(t->display_next_text_character.bank, t->display_next_text_character.addr);
    at = emit16(at, 0x11, 0xd1f0);
    at = emit16(at, 0x21, t->line_attributes_buffer.addr);
    const uint8_t reveal[] = { 0x7b, 0xd6, 0x20, 0x5f, 0x7e, 0x12, 0x16, (uint8_t)(t->next_text_column.addr >> 8), 0x1e, (uint8_t)t->next_text_column.addr,
                               0x1a, 0x3c, 0x12, 0xc9 };
    memcpy(at, reveal, sizeof reveal);
    write_font(rom + FONT_START);
    return rom;
}

/* The line `text` drawn by the synthetic drawLineOfText, read at $c100, or in w7SecretText1 (`secret`). */
static void draw_text(OraclesCore *core, OraclesGuest *guest, const OraclesGuestTables *t, const char *text, int secret)
{
    uint8_t *wram0 = oracles_guest_wram_writable(guest, 0), *wram7 = oracles_guest_wram_writable(guest, 7);
    memset(wram7 + 0x400u, 0, 0x60u);   /* the line's buffers, which clearLineTextBuffer empties */
    memset(wram7 + (t->text_gfx_buffer.addr - 0xd000u), 0xff, ORACLES_GUEST_LINE_GFX_BYTES);
    const unsigned from = secret ? t->secret_text.addr : 0xc100u;
    memcpy(secret ? wram7 + (from - 0xd000u) : wram0 + (from - 0xc000u), text, strlen(text) + 1u);
    wram0[0xf2] = (uint8_t)from;
    wram0[0xf3] = (uint8_t)(from >> 8);
    wram0[0xf0] = 1;
    oracles_core_run_frame(core);
    CHECK(wram0[0xf0] == 0);
}

static void draw_line(OraclesCore *core, OraclesGuest *guest, const OraclesGuestTables *t, const char *text) { draw_text(core, guest, t, text, 0); }

static void test_transaction(OraclesCoreKind kind, OraclesGame game)
{
    const OraclesGuestTables *t = game == ORACLES_GAME_AGES ? &oracles_guest_tables_ages : &oracles_guest_tables_seasons;
    const size_t size = 1024u * 1024u;
    uint8_t *rom = synthetic_rom(t, game, size);
    if (!rom) { failures++; return; }
    const OraclesCoreOptions options = { 0, 0, kind, 0 };
    OraclesCore *core = oracles_core_create(rom, size, &options);
    free(rom);
    CHECK(core != NULL);
    if (!core) return;
    const OraclesRomInfo info = { .game = game, .revision = game == ORACLES_GAME_AGES ? ORACLES_ROM_REVISION_AGES_US : ORACLES_ROM_REVISION_SEASONS_US,
                                  .known = 1 };
    OraclesGuest *guest = oracles_guest_attach(core, oracles_compat_find(&info));
    CHECK(guest && oracles_guest_arm_compact_text(guest) == 0 && oracles_guest_arm_compact_text(guest) == 0);
    if (!guest) { oracles_core_destroy(core); return; }
    for (unsigned f = 0; f < 200u; f++) oracles_core_run_frame(core);   /* the boot ROM */
    uint8_t *wram0 = oracles_guest_wram_writable(guest, 0), *wram7 = oracles_guest_wram_writable(guest, 7);
    wram0[0xf4] = 0;
    uint8_t *text = wram7 + (t->line_text_buffer.addr - 0xd000u), *gfx = wram7 + (t->text_gfx_buffer.addr - 0xd000u);
    uint8_t *delays = wram7 + (t->line_delays_buffer.addr - 0xd000u), *sounds = wram7 + (t->line_sounds_buffer.addr - 0xd000u);
    /* The line "iiii", a cursor's place, "A": the place at the tile column after "iiii" (8 pixels), 1, a step each. */
    draw_line(core, guest, t, "iiii\x01" "A");
    CHECK(wram7[t->textbox_option_positions.addr - 0xd000u] == ((0x60u | 1u << 1) + 1u));
    const unsigned boundary[6] = { 2, 4, 6, 8, 16, 24 }, expected[6] = { 1, 1, 1, 1, 2, 3 };
    for (unsigned s = 0; s < 6u; s++) {
        CHECK(text[s] == (ORACLES_GUEST_COMPACT_STEP | boundary[s]) && delays[s] == 4u);
        CHECK(sounds[s] == (s == 4u ? 0u : 0xa0u));   /* the place's space: none */
    }
    CHECK(text[6] == 0);
    for (unsigned r = 0; r < 16u; r++) {
        CHECK(pixel(gfx, 0, r) == (r >= 2u && r < 14u ? 2u : 3u) && pixel(gfx, 1, r) == 3 && pixel(gfx, 6, r) == pixel(gfx, 0, r) && pixel(gfx, 7, r) == 3);
        CHECK(pixel(gfx, 15, r) == 3 && pixel(gfx, 16, r) == pixel(gfx, 0, r) && pixel(gfx, 21, r) == pixel(gfx, 0, r) && pixel(gfx, 22, r) == 3);
    }
    OraclesGuestCompactCounts counts;
    oracles_guest_compact_counts(guest, &counts);
    CHECK(counts.lines == 1 && counts.characters == 6 && counts.columns == 3 && counts.places == 1 && counts.long_lines == 0 && counts.overflows == 0);
    /* The reveal of the top line, the box's column at 0: the map shows the tile columns the characters shown reach (the
     * VRAM holds only their pixels: below), the others blank as the box's margin (column 1). */
    uint8_t *map = wram7 + (t->textbox_map.addr - 0xd000u), *attributes = wram7 + (t->textbox_attributes.addr - 0xd000u);
    memset(map, 0x02, 5u * 0x20u);   /* the box's five rows, below the text's variables */
    memset(attributes, 0x80, 5u * 0x20u);
    wram7[t->text_line_tiles.addr - 0xd000u] = 0x40;
    wram7[t->textbox_column.addr - 0xd000u] = 0;
    for (unsigned k = 0; k < 6u; k++) {
        CHECK(wram7[t->next_text_column.addr - 0xd000u] == k);
        map[2u + k] = 0x99;   /* the game's own write of the column, which the transaction takes back */
        wram0[0xf0] = 2;
        oracles_core_run_frame(core);
        for (unsigned j = 0; j < 8u; j++) {
            const int tile = j < expected[k];
            CHECK(map[2u + j] == (tile ? 0x40u + 2u * j : 0x02u) && map[0x22u + j] == (tile ? 0x41u + 2u * j : 0x02u));
            CHECK(attributes[2u + j] == 0x80u);
        }
    }
    /* The bottom line, the box against the map's right edge: its rows from $40, its columns wrapping. */
    wram7[t->next_text_column.addr - 0xd000u] = 0;
    wram7[t->text_line_tiles.addr - 0xd000u] = 0x60;
    wram7[t->textbox_column.addr - 0xd000u] = 29;
    for (unsigned k = 0; k < 6u; k++) {
        wram0[0xf0] = 2;
        oracles_core_run_frame(core);
    }
    for (unsigned j = 0; j < 6u; j++) {
        const unsigned cell = ((29u + 2u + j) & 0x1fu) + 0x40u;
        CHECK(map[cell] == (j < 3u ? 0x60u + 2u * j : 0x02u) && map[cell + 0x20u] == (j < 3u ? 0x61u + 2u * j : 0x02u));
    }
    /* Twenty-one characters, more than the game's buffers hold: sixteen steps, whose delays add up to the
     * characters', and the second word's ink where the pen puts it. */
    draw_line(core, guest, t, "iiiiiiiiii iiiiiiiiii");
    unsigned delay = 0;
    for (unsigned s = 0; s < 16u; s++) {
        CHECK(text[s] & ORACLES_GUEST_COMPACT_STEP);
        delay += delays[s];
    }
    CHECK(delay == 21u * 4u && (text[15] & ~ORACLES_GUEST_COMPACT_STEP) == 48u);
    for (unsigned x = 0; x < 48u; x++) CHECK(pixel(gfx, x, 5) == ((x < 20u && x % 2u == 0) || (x >= 25u && x < 45u && x % 2u == 1) ? 2u : 3u));
    /* A secret's characters (read from w7SecretText1) on whole tiles, as the game draws them: "iii" a cell each, its ink
     * in the third column of each tile, where the same letters elsewhere take two pixels each. */
    draw_text(core, guest, t, "iii", 1);
    for (unsigned s = 0; s < 3u; s++) CHECK(text[s] == (ORACLES_GUEST_COMPACT_STEP | (s < 2u ? 8u * (s + 1u) : 24u)));
    for (unsigned x = 0; x < 24u; x++) CHECK(pixel(gfx, x, 5) == (x % 8u == 3u ? 2u : 3u));
    draw_line(core, guest, t, "iii");
    CHECK(text[0] == (ORACLES_GUEST_COMPACT_STEP | 2u) && text[1] == (ORACLES_GUEST_COMPACT_STEP | 4u));
    /* Twenty whole cells: the line's 128 pixels hold sixteen, the others are counted, not drawn. */
    draw_line(core, guest, t, "\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f\x7f");
    oracles_guest_compact_counts(guest, &counts);
    CHECK(counts.lines == 5 && counts.long_lines == 1 && counts.overflows == 4 && counts.characters == 6u + 21u + 3u + 3u + 16u);
    CHECK((text[15] & ~ORACLES_GUEST_COMPACT_STEP) == 127u && pixel(gfx, 127, 5) == 2);
    /* The reveal to the pixel: "AAA", the second A across the edge of tiles 0 and 1 (7 to 12), the third from 14, revealed
     * by the game's standard text in state 2.  At each vblank the VRAM holds, in the tile columns the map shows, the
     * characters shown whole and nothing of the next: never a letter cut, never one early. */
    draw_line(core, guest, t, "AAA");
    memset(map, 0x02, 5u * 0x20u);
    wram7[t->next_text_column.addr - 0xd000u] = 0;
    wram7[t->text_line_tiles.addr - 0xd000u] = 0x40;
    wram7[t->textbox_column.addr - 0xd000u] = 0;
    wram7[t->text_display_state.addr - 0xd000u] = 2;
    wram0[t->text_is_active.addr - 0xc000u] = 1;
    wram0[t->text_display_mode.addr - 0xc000u] = 0;
    size_t vram_size = 0;
    uint16_t vram_bank = 0;
    const uint8_t *vram = oracles_core_memory(core, ORACLES_CORE_VRAM, &vram_size, &vram_bank);
    CHECK(vram != NULL && vram_size >= 0x1600u);
    const unsigned reached[3] = { 7, 14, 24 }, tiles_shown[3] = { 1, 2, 3 };
    OraclesGuestCompactCounts before;
    oracles_guest_compact_counts(guest, &before);
    for (unsigned k = 0; k < 3u && vram; k++) {
        wram0[0xf0] = 2;
        oracles_core_run_frame(core);
        for (unsigned j = 0; j < 4u; j++) CHECK(map[2u + j] == (j < tiles_shown[k] ? 0x40u + 2u * j : 0x02u));
        for (unsigned x = 0; x < 8u * tiles_shown[k]; x++)
            for (unsigned r = 0; r < 16u; r++) CHECK(pixel(vram + 0x1400u, x, r) == (x < reached[k] ? pixel(gfx, x, r) : 3u));
    }
    oracles_guest_compact_counts(guest, &counts);
    CHECK(counts.reveal_frames - before.reveal_frames >= 3u && counts.partial_writes - before.partial_writes >= 2u);
    CHECK(counts.cut_frames == before.cut_frames && counts.early_frames == before.early_frames);
    /* Pure: the step's columns and the mask of a tile. */
    unsigned whole = 0, visible = 0;
    oracles_guest_compact_step_columns(ORACLES_GUEST_COMPACT_STEP | 7u, 0, &whole, &visible);
    CHECK(whole == 0 && visible == 1);
    oracles_guest_compact_step_columns(ORACLES_GUEST_COMPACT_STEP | 127u, 1, &whole, &visible);
    CHECK(whole == 16 && visible == 16);
    uint8_t tile[32], masked[32];
    memset(tile, 0x00, sizeof tile);
    oracles_guest_compact_mask(tile, 3, masked);
    CHECK(masked[0] == 0x1f && masked[31] == 0x1f);
    oracles_guest_detach(guest);
    oracles_core_destroy(core);
}

/* The line's graphics and buffers, the secrets' texts after them included ($d200 to $d48b), as the line leaves them. */
#define LINE_STATE_BYTES (0x48cu - 0x200u)
static void line_state(OraclesGuest *guest, const OraclesGuestTables *t, uint8_t *out)
{
    memcpy(out, oracles_guest_wram_writable(guest, 7) + (t->text_gfx_buffer.addr - 0xd000u), LINE_STATE_BYTES);
}

/* A savestate taken within drawLineOfText, a vblank falling between two of its characters: loaded, the line goes on and
 * is composed at its return as it was without the load, its characters before the load and after it, nothing written
 * past the line's buffers; loaded without its line (as the states before it were), the game writes the rest past them. */
static void test_load_within_line(OraclesCoreKind kind, OraclesGame game)
{
    const OraclesGuestTables *t = game == ORACLES_GAME_AGES ? &oracles_guest_tables_ages : &oracles_guest_tables_seasons;
    const size_t size = 1024u * 1024u;
    uint8_t *rom = synthetic_rom(t, game, size);
    if (!rom) { failures++; return; }
    const OraclesCoreOptions options = { 0, 0, kind, 0 };
    OraclesCore *core = oracles_core_create(rom, size, &options);
    free(rom);
    const OraclesRomInfo info = { .game = game, .revision = game == ORACLES_GAME_AGES ? ORACLES_ROM_REVISION_AGES_US : ORACLES_ROM_REVISION_SEASONS_US,
                                  .known = 1 };
    OraclesGuest *guest = core ? oracles_guest_attach(core, oracles_compat_find(&info)) : NULL;
    CHECK(guest && oracles_guest_arm_compact_text(guest) == 0);
    if (!guest) { if (core) oracles_core_destroy(core); return; }
    for (unsigned f = 0; f < 200u; f++) oracles_core_run_frame(core);
    uint8_t *wram0 = oracles_guest_wram_writable(guest, 0), *wram7 = oracles_guest_wram_writable(guest, 7);
    memset(wram7 + 0x400u, 0, 0x8cu);
    memset(wram7 + (t->text_gfx_buffer.addr - 0xd000u), 0xff, ORACLES_GUEST_LINE_GFX_BYTES);
    memcpy(wram0 + 0x100u, "AiAiAiA", 8);
    wram0[0xf2] = 0x00; wram0[0xf3] = 0xc1; wram0[0xf4] = 1;
    wram0[0xf0] = 1;
    uint8_t line[ORACLES_GUEST_COMPACT_STATE_SIZE];
    size_t line_size = 0;
    for (unsigned f = 0; f < 3u && !line_size; f++) {
        oracles_core_run_frame(core);
        line_size = oracles_guest_compact_save_state(guest, line, sizeof line);
    }
    CHECK(line_size > 7u);
    const OraclesStateInfo state_info = { "ages", "0123456789abcdef0123456789abcdef01234567", "", NULL, 0, NULL, 0, NULL, 0, line, line_size, NULL, 0, NULL, 0 };
    char error[256];
    uint8_t *state = NULL, *host = NULL;
    size_t state_size = 0, host_size = 0;
    CHECK(oracles_state_serialize(core, &state_info, &state, &state_size, error, sizeof error) == 0);
    for (unsigned f = 0; f < 20u; f++) oracles_core_run_frame(core);
    CHECK(oracles_guest_compact_save_state(guest, line, sizeof line) == 0);
    uint8_t whole[LINE_STATE_BYTES], loaded[LINE_STATE_BYTES];
    line_state(guest, t, whole);
    OraclesGuestCompactCounts counts;
    oracles_guest_compact_counts(guest, &counts);
    CHECK(counts.lines == 1 && counts.characters == 7 && counts.resumed == 0);
    for (unsigned variant = 0; variant < 2u && state; variant++) {
        CHECK(oracles_state_deserialize(core, &state_info, state, state_size, &host, &host_size, error, sizeof error) == 0);
        oracles_guest_reset_execution_state(guest);
        const uint8_t *saved = NULL;
        size_t saved_size = 0;
        CHECK(oracles_state_compact_text_state(state, state_size, &saved, &saved_size) == 0 && saved_size == line_size);
        if (!variant) CHECK(oracles_guest_compact_load_state(guest, saved, saved_size) == 0);
        for (unsigned f = 0; f < 20u; f++) oracles_core_run_frame(core);
        line_state(guest, t, loaded);
        CHECK(variant ? memcmp(loaded, whole, sizeof whole) != 0 : memcmp(loaded, whole, sizeof whole) == 0);
    }
    oracles_guest_compact_counts(guest, &counts);
    CHECK(counts.lines == 2 && counts.characters == 14 && counts.resumed == 1);
    CHECK(oracles_guest_compact_load_state(guest, line, 3) == -1);
    free(state);
    oracles_guest_detach(guest);
    oracles_core_destroy(core);
}

/* ---- the Chinese text, on the same synthetic ROM ------------------------------------------------------------------ */

#define CHINESE_LINE 0x7800u   /* the line's bytes, in the bank of drawLineOfText, which w7ActiveBank names */
#define CHINESE_INK 0x005u     /* the one glyph with ink: all its 11 x 11 pixels */
#define CHINESE_BLANK 0x006u   /* a glyph without */

static uint8_t chinese_font[ORACLES_GUEST_CHINESE_GLYPHS * ORACLES_GUEST_CHINESE_GLYPH_BYTES];

static void chinese_font_init(void)
{
    memset(chinese_font, 0xff, sizeof chinese_font);
    memset(chinese_font + CHINESE_INK * ORACLES_GUEST_CHINESE_GLYPH_BYTES, 0x00, ORACLES_GUEST_CHINESE_GLYPH_BYTES);
}

/* The Chinese line `bytes` in the synthetic ROM, its buffers' sound, delay and attribute in the WRAM as the game sets
 * them before a line. */
static uint8_t *chinese_rom(const OraclesGuestTables *t, OraclesGame game, size_t size, const uint8_t *bytes, size_t length)
{
    uint8_t *rom = synthetic_rom(t, game, size);
    if (!rom) return NULL;
    memcpy(rom + oracles_rom_offset(t->draw_line_of_text.bank, CHINESE_LINE), bytes, length);
    /* the inventory text's calls and showText's start, which the transaction finds as it arms (never run here) */
    const unsigned lines = t->set_line_text_buffers.addr, retrieve = t->retrieve_text_character.addr;
    emit16(emit16(rom + oracles_rom_offset(t->inventory_text_first_pass.bank, t->inventory_text_first_pass.addr), 0xcd, lines), 0xcd, retrieve);
    emit16(emit16(rom + oracles_rom_offset(t->inventory_text_draw_character.bank, t->inventory_text_draw_character.addr), 0x01,
                  t->text_gfx_buffer.addr + 0x1e0u), 0xcd, retrieve);
    static const uint8_t show[] = { 0x2e, 0x00, 0x1e, 0x00 };   /* showText's ld l,$00 ; ld e,$00 */
    put(rom, oracles_rom_offset(t->show_text.bank, t->show_text.addr), show, sizeof show);
    chinese_font_init();
    return rom;
}

static void chinese_line(OraclesGuest *guest, const OraclesGuestTables *t, int slow)
{
    uint8_t *wram0 = oracles_guest_wram_writable(guest, 0), *wram7 = oracles_guest_wram_writable(guest, 7);
    memset(wram7 + 0x400u, 0, 0x60u);
    memset(wram7 + (t->text_gfx_buffer.addr - 0xd000u), 0xff, ORACLES_GUEST_LINE_GFX_BYTES);
    wram7[t->active_text_bank.addr - 0xd000u] = (uint8_t)t->draw_line_of_text.bank;
    wram7[t->text_attribute.addr - 0xd000u] = 0x80;
    wram7[t->character_display_length.addr - 0xd000u] = 4;
    wram7[t->text_sound.addr - 0xd000u] = 0xa0;
    wram0[0xf2] = (uint8_t)CHINESE_LINE;
    wram0[0xf3] = (uint8_t)(CHINESE_LINE >> 8);
    wram0[0xf4] = (uint8_t)slow;
    wram0[0xf0] = 1;
}

/* A line of two characters paired, a one-byte character, a character alone, a name's $10 and a character: three
 * columns, one, two, one, two; the host's columns written as setLineTextBuffers writes one, the second character's
 * column voiced, the glyphs drawn from their pixel (0, 12, 32 and 56) on rows 5 to 15, both planes; the name's $10,
 * from another call of setLineTextBuffers, left to the game (not read as a prefix), and counted. */
static void test_chinese(OraclesCoreKind kind, OraclesGame game)
{
    const OraclesGuestTables *t = game == ORACLES_GAME_AGES ? &oracles_guest_tables_ages : &oracles_guest_tables_seasons;
    const size_t size = 1024u * 1024u;
    static const uint8_t line[] = { 0x10, (uint8_t)CHINESE_INK, 0x10, (uint8_t)CHINESE_INK, 'A', 0x10, (uint8_t)CHINESE_INK, NAME, 0x10, (uint8_t)CHINESE_INK, 0x00 };
    uint8_t *rom = chinese_rom(t, game, size, line, sizeof line);
    if (!rom) { failures++; return; }
    const OraclesCoreOptions options = { 0, 0, kind, 0 };
    OraclesCore *core = oracles_core_create(rom, size, &options);
    free(rom);
    const OraclesRomInfo info = { .game = game, .revision = game == ORACLES_GAME_AGES ? ORACLES_ROM_REVISION_AGES_US : ORACLES_ROM_REVISION_SEASONS_US,
                                  .known = 1 };
    OraclesGuest *guest = core ? oracles_guest_attach(core, oracles_compat_find(&info)) : NULL;
    CHECK(guest && oracles_guest_arm_chinese(guest, NULL) == -1 && oracles_guest_arm_chinese(guest, chinese_font) == 0);
    if (!guest) { if (core) oracles_core_destroy(core); return; }
    for (unsigned f = 0; f < 200u; f++) oracles_core_run_frame(core);
    chinese_line(guest, t, 0);
    oracles_core_run_frame(core);
    const uint8_t *text = oracles_guest_wram_writable(guest, 7) + (t->line_text_buffer.addr - 0xd000u);
    const uint8_t *gfx = oracles_guest_wram_writable(guest, 7) + (t->text_gfx_buffer.addr - 0xd000u);
    /* The name's $10, from its own call: the game's, the byte after it no glyph's; the character after it alone. */
    CHECK(text[0] == 0x10 && text[1] == ' ' && text[2] == 0x10 && text[3] == 'A' && text[4] == 0x10 && text[5] == ' ' && text[6] == 0x10
          && text[7] == 0x10 && text[8] == ' ' && text[9] == 0);
    CHECK(text[0x10] == 0x80 && text[0x20] == 4 && text[0x30] == 0xa0 && text[0x14] == 0x80 && text[0x24] == 4);
    /* Row 5 of column 0: all ink; column 1: pixels 8-10 and 12-15, not 11; column 2: 16-22; column 4: 32-39; row 4 blank. */
    CHECK(gfx[0 * 32u + 10u] == 0x00 && gfx[0 * 32u + 11u] == 0x00 && gfx[0 * 32u + 8u] == 0xff);
    CHECK(gfx[1 * 32u + 10u] == 0x10 && gfx[1 * 32u + 11u] == 0x10 && gfx[2 * 32u + 10u] == 0x01 && gfx[4 * 32u + 30u] == 0x00 && gfx[5 * 32u + 30u] == 0x1f);
    OraclesGuestChineseCounts counts;
    oracles_guest_chinese_counts(guest, &counts);
    CHECK(counts.lines == 1 && counts.characters == 4 && counts.pairs == 1 && counts.alone == 3 && counts.clipped == 0 && counts.other_calls == 1);
    CHECK(gfx[6 * 32u + 10u] == 0xff && gfx[7 * 32u + 10u] == 0x00 && gfx[8 * 32u + 10u] == 0x1f);

    /* A savestate within the line, a vblank between two of its characters: loaded, the line drawn as without the load;
     * loaded without its glyphs, the line loses those before the load. */
    uint8_t whole[ORACLES_GUEST_LINE_GFX_BYTES], loaded[ORACLES_GUEST_LINE_GFX_BYTES];
    memcpy(whole, gfx, sizeof whole);
    chinese_line(guest, t, 1);
    uint8_t state_line[ORACLES_GUEST_COMPACT_STATE_SIZE];
    size_t line_size = 0;
    for (unsigned f = 0; f < 3u && !line_size; f++) {
        oracles_core_run_frame(core);
        line_size = oracles_guest_compact_save_state(guest, state_line, sizeof state_line);
    }
    CHECK(line_size > 9u && state_line[0] == 0x81u);
    const OraclesStateInfo state_info = { "ages", "0123456789abcdef0123456789abcdef01234567", "", NULL, 0, NULL, 0, NULL, 0, state_line, line_size, NULL, 0, NULL, 0 };
    char error[256];
    uint8_t *state = NULL, *host = NULL;
    size_t state_size = 0, host_size = 0;
    CHECK(oracles_state_serialize(core, &state_info, &state, &state_size, error, sizeof error) == 0);
    for (unsigned f = 0; f < 20u; f++) oracles_core_run_frame(core);
    CHECK(!memcmp(gfx, whole, sizeof whole) && oracles_guest_compact_save_state(guest, state_line, sizeof state_line) == 0);
    for (unsigned variant = 0; variant < 2u && state; variant++) {
        CHECK(oracles_state_deserialize(core, &state_info, state, state_size, &host, &host_size, error, sizeof error) == 0);
        oracles_guest_reset_execution_state(guest);
        const uint8_t *saved = NULL;
        size_t saved_size = 0;
        CHECK(oracles_state_compact_text_state(state, state_size, &saved, &saved_size) == 0 && saved_size == line_size);
        if (!variant) CHECK(oracles_guest_compact_load_state(guest, saved, saved_size) == 0);
        for (unsigned f = 0; f < 20u; f++) oracles_core_run_frame(core);
        memcpy(loaded, gfx, sizeof loaded);
        CHECK(variant ? memcmp(loaded, whole, sizeof whole) != 0 : memcmp(loaded, whole, sizeof whole) == 0);
    }
    oracles_guest_chinese_counts(guest, &counts);
    CHECK(counts.resumed == 1);
    CHECK(oracles_guest_compact_load_state(guest, state_line, 3) == -1);
    /* Another text's state is refused: the Korean text's glyph, the compact text's line (neither armed here). */
    static const uint8_t korean_state[10] = { 0x82, 0x00, 0xd2, 0x00, 0x00, 0x00, 0x00, 0x40, 0xf0, 0xc1 };
    static const uint8_t compact_state[7] = { 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    CHECK(oracles_guest_compact_load_state(guest, korean_state, sizeof korean_state) == -1
          && oracles_guest_compact_load_state(guest, compact_state, sizeof compact_state) == -1);
    free(state);
    oracles_guest_detach(guest);
    oracles_core_destroy(core);
}

/* ---- the Korean text, on a synthetic ROM of its own ------------------------------------------------------------- */

#define KO_FONT 0x0800u     /* the font retrieveTextCharacter copies, in bank 0 */
#define KO_TEXT 0x7800u     /* the text's bytes, in the bank of drawLineOfText, which w7ActiveBank names */
#define KO_INK 460u         /* 더, 81 ec: its 16 rows all ink */
#define KO_HALF 0u          /* 가, 80 10: its rows half ink */
#define KO_HIGH 357u        /* 81 85, a second byte a lead's: its rows all ink */

static uint8_t korean_font[2400u * ORACLES_TEXT_WIDE_GLYPH_BYTES];

static uint8_t *korean_rom(const OraclesGuestTables *t, OraclesGame game, size_t size, const uint8_t *text, size_t length)
{
    uint8_t *rom = calloc(size, 1);
    if (!rom) return NULL;
    memcpy(rom + 0x134, game == ORACLES_GAME_AGES ? "ZELDA NAYRU" : "ZELDA DIN", game == ORACLES_GAME_AGES ? 11 : 9);
    rom[0x143] = 0xc0; rom[0x147] = 0x1b; rom[0x148] = 0x05; rom[0x149] = 0x02;
    rom[0x100] = 0x00; rom[0x101] = 0xc3; rom[0x102] = 0x50; rom[0x103] = 0x01;   /* nop ; jp $0150 */
    const unsigned bank = t->draw_line_of_text.bank, retrieve = t->retrieve_text_character.addr, lines = t->set_line_text_buffers.addr;
    const unsigned count = t->inventory_text_count.addr - 5u, scroll = t->inventory_text_draw_character.addr - 1u;
    uint8_t *at = rom + 0x150;
    at = emit16(at, 0x31, 0xc200);                                                 /* ld sp,$c200 */
    *at++ = 0x3e; *at++ = 0x07; *at++ = 0xe0; *at++ = 0x70;                        /* ld a,7 ; ldh (<SVBK),a */
    *at++ = 0x3e; *at++ = (uint8_t)bank; at = emit16(at, 0xea, 0x2000);            /* ld a,bank ; ld ($2000),a */
    const unsigned loop = (unsigned)(at - rom);
    at = emit16(at, 0xfa, 0xc0f0); *at++ = 0xb7; *at++ = 0x28; *at++ = 0xfa;       /* loop: ld a,($c0f0) ; or a ; jr z,loop */
    at = emit16(at, 0xea, 0xc0f1); *at++ = 0xaf; at = emit16(at, 0xea, 0xc0f0);    /* ld ($c0f1),a ; xor a ; ld ($c0f0),a */
    at = emit16(at, 0xfa, 0xc0f2); *at++ = 0x6f; at = emit16(at, 0xfa, 0xc0f3); *at++ = 0x67;   /* hl = the word at $c0f2 */
    at = emit16(at, 0x11, t->line_text_buffer.addr); at = emit16(at, 0x01, t->text_gfx_buffer.addr);
    at = emit16(at, 0xfa, 0xc0f8); *at++ = 0x81; *at++ = 0x4f;                    /* ld a,($c0f8) ; add c ; ld c,a */
    const unsigned calls[6] = { t->draw_line_of_text.addr, count, t->inventory_text_first_pass.addr, scroll, retrieve, t->show_text.addr + 4u };
    uint8_t *done[6];
    for (unsigned k = 0; k < 6u; k++) {                                            /* $c0f0 = k + 1: call it */
        at = emit16(at, 0xfa, 0xc0f1); *at++ = 0xfe; *at++ = (uint8_t)(k + 1u);     /* ld a,($c0f1) ; cp k+1 */
        *at++ = 0x20; *at++ = k == 4u ? 0x08 : 0x06;                               /* jr nz,next */
        if (k == 4u) { *at++ = 0x3e; *at++ = 0x81; }                               /* a lead, from another call */
        at = emit16(at, 0xcd, calls[k]);
        done[k] = at; at = emit16(at, 0xc3, 0);                                    /* jp done */
    }
    const unsigned finish = (unsigned)(at - rom);
    for (unsigned k = 0; k < 6u; k++) emit16(done[k], 0xc3, finish);
    *at++ = 0x7b; at = emit16(at, 0xea, 0xc0f5);                                   /* done: ld a,e ; ld ($c0f5),a */
    *at++ = 0x7d; at = emit16(at, 0xea, 0xc0f6); *at++ = 0x7c; at = emit16(at, 0xea, 0xc0f7);   /* hl at $c0f6 */
    emit16(at, 0xc3, loop);
    /* drawLineOfText and the first pass: loop: ld a,(hli) ; or a ; ret z ; call setLineTextBuffers ; call retrieveTextCharacter ; jr loop */
    const unsigned passes[2] = { t->draw_line_of_text.addr, t->inventory_text_first_pass.addr };
    for (unsigned k = 0; k < 2u; k++) {
        at = rom + oracles_rom_offset(bank, passes[k]);
        *at++ = 0x2a; *at++ = 0xb7; *at++ = 0xc8;
        at = emit16(emit16(at, 0xcd, lines), 0xcd, retrieve);
        *at++ = 0x18; *at++ = 0xf5;
    }
    const uint8_t keep[] = { 0x12, 0xd5, 0x7b, 0xc6, 0x10, 0x5f, 0x3e, 0x80, 0x12, 0xd1, 0x1a, 0x1c, 0xc9 };   /* the character and its attribute ; inc e */
    put(rom, oracles_rom_offset(bank, lines), keep, sizeof keep);
    /* the count: ld e,0 ; loop: ld a,(hli) ; or a ; ret z ; inc e ; bit 4,e ; jr z,loop ; ret */
    const uint8_t counting[] = { 0x1e, 0x00, 0x2a, 0xb7, 0xc8, 0x1c, 0xcb, 0x63, 0x28, 0xf8, 0xc9 };
    put(rom, oracles_rom_offset(bank, count), counting, sizeof counting);
    /* the scroll: ld a,(hli) ; ld bc,w7TextGfxBuffer+$1e0 ; call retrieveTextCharacter ; ret */
    at = rom + oracles_rom_offset(bank, scroll);
    *at++ = 0x2a;
    at = emit16(emit16(at, 0x01, t->text_gfx_buffer.addr + 0x1e0u), 0xcd, retrieve);
    *at = 0xc9;
    /* retrieveTextCharacter: the stall, then a's 16 rows of the font into both planes at bc, bc moved on by a cell */
    const uint8_t copy[] = { 0xf5, 0xfa, 0xf4, 0xc0, 0xb7, 0x28, 0x0d,
                             0xc5, 0x47, 0xcb, 0x30, 0x0e, 0x00, 0x0d, 0x20, 0xfd, 0x05, 0x20, 0xfa, 0xc1,   /* $c0f4 x 16 x 256 dec c */
                             0xf1, 0xe5, 0xd5, 0x6f, 0x26, 0x00, 0x29, 0x29, 0x29, 0x29,
                             0x11, (uint8_t)KO_FONT, (uint8_t)(KO_FONT >> 8), 0x19, 0x1e, 0x10,
                             0x2a, 0x02, 0x03, 0x02, 0x03, 0x1d, 0x20, 0xf8,
                             0xd1, 0xe1, 0xc9 };
    put(rom, retrieve, copy, sizeof copy);
    /* showText: ld l,$00 ; ld e,$00 ; where showTextOnInventoryMenu joins it, ret */
    const uint8_t show[] = { 0x2e, 0x00, 0x1e, 0x00, 0xc9 };
    put(rom, oracles_rom_offset(t->show_text.bank, t->show_text.addr), show, sizeof show);
    memset(rom + KO_FONT, 0xff, 16u * 0x100u);
    for (unsigned row = 0; row < 16u; row++) rom[KO_FONT + 16u * 'A' + row] = 0x81;
    memcpy(rom + oracles_rom_offset(bank, KO_TEXT), text, length);
    memset(korean_font, 0xff, sizeof korean_font);
    memset(korean_font + KO_INK * ORACLES_TEXT_WIDE_GLYPH_BYTES, 0x00, ORACLES_TEXT_WIDE_GLYPH_BYTES);
    memset(korean_font + KO_HALF * ORACLES_TEXT_WIDE_GLYPH_BYTES, 0x0f, ORACLES_TEXT_WIDE_GLYPH_BYTES);
    memset(korean_font + KO_HIGH * ORACLES_TEXT_WIDE_GLYPH_BYTES, 0x00, ORACLES_TEXT_WIDE_GLYPH_BYTES);
    return rom;
}

static unsigned run_first_cell;   /* bc's start, in bytes past w7TextGfxBuffer */
static int run_keep_gfx;          /* the line's graphics as they are */
static unsigned run_active_bank;  /* w7ActiveBank, when not drawLineOfText's */

/* Runs routine `mode` (1 drawLineOfText, 2 the count, 3 the first pass, 4 the scroll, 5 retrieveTextCharacter alone, 6
 * where showText and showTextOnInventoryMenu meet) on the text at KO_TEXT + `from`, its line's graphics blank. */
static void korean_run(OraclesCore *core, OraclesGuest *guest, const OraclesGuestTables *t, unsigned mode, unsigned from, uint8_t colour, int slow)
{
    uint8_t *wram0 = oracles_guest_wram_writable(guest, 0), *wram7 = oracles_guest_wram_writable(guest, 7);
    memset(wram7 + 0x400u, 0, 0x60u);
    if (!run_keep_gfx) memset(wram7 + (t->text_gfx_buffer.addr - 0xd000u), 0xff, ORACLES_GUEST_LINE_GFX_BYTES);
    wram7[t->active_text_bank.addr - 0xd000u] = (uint8_t)(run_active_bank ? run_active_bank : t->draw_line_of_text.bank);
    wram0[t->text_gfx_color_index.addr - 0xc000u] = colour;
    wram0[0xf2] = (uint8_t)(KO_TEXT + from);
    wram0[0xf3] = (uint8_t)((KO_TEXT + from) >> 8);
    wram0[0xf4] = (uint8_t)slow;
    wram0[0xf8] = (uint8_t)run_first_cell;
    wram0[0xf0] = (uint8_t)mode;
    if (!slow) oracles_core_run_frame(core);
}

/* A cell's 16 rows in plane `plane`: all `value`. */
static int cell_is(const uint8_t *gfx, unsigned cell, unsigned plane, uint8_t value)
{
    for (unsigned y = 0; y < 16u; y++) if (gfx[32u * cell + 2u * y + plane] != value) return 0;
    return 1;
}

/* A line of 더, A and 가: the syllables in cells 0 and 2 over the spaces the game was given, the lead kept in the line's
 * buffer, hl past the second bytes; in colour 1 the first plane left blank; the count's pairs a cell each, a second byte
 * that is a lead's ($85) read as the pair's (three cells for 81 85, 가, A); the first pass drawn alike; a lead before a
 * control code's byte no pair, left to the game; the scroll's syllable in the last cell, hl past it; a lead from another
 * call left to the game; a savestate between retrieveTextCharacter's entry and its return giving the glyph back. */
static void test_korean(OraclesCoreKind kind, OraclesGame game)
{
    const OraclesGuestTables *t = game == ORACLES_GAME_AGES ? &oracles_guest_tables_ages : &oracles_guest_tables_seasons;
    const size_t size = 1024u * 1024u;
    static const uint8_t text[] = { 0x81, 0xec, 'A', 0x80, 0x10, 0x00, 0x81, 0x85, 0x80, 0x10, 'A', 0x00, 0x80, 0x0c, 0x00 };
    uint8_t *rom = korean_rom(t, game, size, text, sizeof text);
    if (!rom) { failures++; return; }
    const OraclesCoreOptions options = { 0, 0, kind, 0 };
    OraclesCore *core = oracles_core_create(rom, size, &options);
    free(rom);
    const OraclesRomInfo info = { .game = game, .revision = game == ORACLES_GAME_AGES ? ORACLES_ROM_REVISION_AGES_US : ORACLES_ROM_REVISION_SEASONS_US,
                                  .known = 1 };
    OraclesGuest *guest = core ? oracles_guest_attach(core, oracles_compat_find(&info)) : NULL;
    CHECK(guest && oracles_guest_arm_korean(guest, NULL) == -1 && oracles_guest_arm_korean(guest, korean_font) == 0);
    if (!guest) { if (core) oracles_core_destroy(core); return; }
    for (unsigned f = 0; f < 200u; f++) oracles_core_run_frame(core);
    const uint8_t *wram0 = oracles_guest_wram_writable(guest, 0);
    const uint8_t *text_buffer = oracles_guest_wram_writable(guest, 7) + (t->line_text_buffer.addr - 0xd000u);
    const uint8_t *gfx = oracles_guest_wram_writable(guest, 7) + (t->text_gfx_buffer.addr - 0xd000u);
    korean_run(core, guest, t, 1, 0, 0, 0);
    CHECK(cell_is(gfx, 0, 0, 0x00) && cell_is(gfx, 0, 1, 0x00) && cell_is(gfx, 1, 0, 0x81) && cell_is(gfx, 2, 0, 0x0f) && cell_is(gfx, 2, 1, 0x0f)
          && cell_is(gfx, 3, 0, 0xff));
    CHECK(text_buffer[0] == 0x81 && text_buffer[1] == 'A' && text_buffer[2] == 0x80 && text_buffer[3] == 0 && (wram0[0xf6] | wram0[0xf7] << 8) == KO_TEXT + 6u);
    korean_run(core, guest, t, 1, 0, 1, 0);
    CHECK(cell_is(gfx, 0, 0, 0xff) && cell_is(gfx, 0, 1, 0x00) && cell_is(gfx, 2, 0, 0xff) && cell_is(gfx, 2, 1, 0x0f));
    korean_run(core, guest, t, 2, 6, 0, 0);
    CHECK(wram0[0xf5] == 3);
    korean_run(core, guest, t, 3, 6, 2, 0);
    CHECK(cell_is(gfx, 0, 0, 0x00) && cell_is(gfx, 0, 1, 0xff) && cell_is(gfx, 1, 0, 0x0f) && cell_is(gfx, 2, 1, 0x81));
    korean_run(core, guest, t, 4, 3, 0, 0);
    CHECK(cell_is(gfx, 15, 0, 0x0f) && cell_is(gfx, 15, 1, 0x0f) && (wram0[0xf6] | wram0[0xf7] << 8) == KO_TEXT + 5u);
    korean_run(core, guest, t, 5, 0, 0, 0);
    korean_run(core, guest, t, 1, 12, 0, 0);
    CHECK(cell_is(gfx, 0, 0, 0xff) && text_buffer[0] == 0x80 && text_buffer[1] == 0x0c);
    OraclesGuestKoreanCounts counts;
    oracles_guest_korean_counts(guest, &counts);
    CHECK(counts.characters == 4 && counts.counted == 2 && counts.inventory_first == 2 && counts.inventory_scrolled == 1 && counts.drawn == 7
          && counts.other_calls == 1 && counts.outside == 1 && counts.resumed == 0);

    /* A savestate between the routine's entry and its return: loaded, the line drawn as without the load; loaded without
     * the glyph, its cell keeps the game's space. */
    uint8_t whole[ORACLES_GUEST_LINE_GFX_BYTES];
    korean_run(core, guest, t, 1, 0, 0, 0);
    memcpy(whole, gfx, sizeof whole);
    korean_run(core, guest, t, 1, 0, 0, 1);
    uint8_t state_line[ORACLES_GUEST_COMPACT_STATE_SIZE];
    size_t line_size = 0;
    for (unsigned f = 0; f < 4u && !line_size; f++) {
        oracles_core_run_frame(core);
        line_size = oracles_guest_compact_save_state(guest, state_line, sizeof state_line);
    }
    CHECK(line_size == 10u && state_line[0] == 0x82u);
    const OraclesStateInfo state_info = { "ages", "0123456789abcdef0123456789abcdef01234567", "", NULL, 0, NULL, 0, NULL, 0, state_line, line_size, NULL, 0, NULL, 0 };
    char error[256];
    uint8_t *state = NULL, *host = NULL;
    size_t state_size = 0, host_size = 0;
    CHECK(oracles_state_serialize(core, &state_info, &state, &state_size, error, sizeof error) == 0);
    for (unsigned f = 0; f < 20u; f++) oracles_core_run_frame(core);
    CHECK(!memcmp(gfx, whole, sizeof whole) && oracles_guest_compact_save_state(guest, state_line, sizeof state_line) == 0);
    for (unsigned variant = 0; variant < 2u && state; variant++) {
        CHECK(oracles_state_deserialize(core, &state_info, state, state_size, &host, &host_size, error, sizeof error) == 0);
        oracles_guest_reset_execution_state(guest);
        const uint8_t *saved = NULL;
        size_t saved_size = 0;
        CHECK(oracles_state_compact_text_state(state, state_size, &saved, &saved_size) == 0 && saved_size == line_size);
        if (!variant) CHECK(oracles_guest_compact_load_state(guest, saved, saved_size) == 0);
        for (unsigned f = 0; f < 20u; f++) oracles_core_run_frame(core);
        CHECK(variant ? memcmp(gfx, whole, sizeof whole) != 0 : memcmp(gfx, whole, sizeof whole) == 0);
    }
    oracles_guest_korean_counts(guest, &counts);
    CHECK(counts.resumed == 1);
    CHECK(oracles_guest_compact_load_state(guest, state_line, 3) == -1);
    /* Another text's state is refused: the Chinese text's line, the compact text's (neither armed here); and a glyph
     * past the font. */
    static const uint8_t chinese_state[9] = { 0x81, 0x00, 0x00, 0x00, 0x00, 0x40, 0xf0, 0xc1, 0x00 };
    static const uint8_t compact_state[7] = { 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    static const uint8_t past_font[10] = { 0x82, 0x00, 0xd2, 0x60, 0x09, 0x00, 0x00, 0x40, 0xf0, 0xc1 };
    CHECK(oracles_guest_compact_load_state(guest, chinese_state, sizeof chinese_state) == -1
          && oracles_guest_compact_load_state(guest, compact_state, sizeof compact_state) == -1
          && oracles_guest_compact_load_state(guest, past_font, sizeof past_font) == -1);
    free(state);
    oracles_guest_detach(guest);
    oracles_core_destroy(core);
}

/* The Chinese text's inventory, on the Korean text's synthetic ROM: a pair, A and a character alone drawn by the first
 * pass from the cell bc gives (2: the name centred), the pair over cells 2 to 4 (the second ANDed into cell 3's last 4
 * pixels), A in 5, the third in 6 and 7; the scroll draws a character of two bytes in two steps (a space, hl back on
 * the prefix, then the first glyph over the last two cells, written, hl past it) or one (the second, 12 pixels on, ANDed
 * into the cell before and written over the last), in the planes the colour writes; another character ends the pair, and
 * a first pass starts the scroll anew; its step and a glyph not yet drawn go with a savestate. */
static void test_chinese_inventory(OraclesCoreKind kind, OraclesGame game)
{
    const OraclesGuestTables *t = game == ORACLES_GAME_AGES ? &oracles_guest_tables_ages : &oracles_guest_tables_seasons;
    const size_t size = 1024u * 1024u;
    static const uint8_t text[] = { 0x10, (uint8_t)CHINESE_INK, 0x10, (uint8_t)CHINESE_INK, 'A', 0x10, (uint8_t)CHINESE_INK, 0x00,
                                    0x10, (uint8_t)CHINESE_BLANK, 0x00 };
    uint8_t *rom = korean_rom(t, game, size, text, sizeof text);
    if (!rom) { failures++; return; }
    const unsigned bank = t->draw_line_of_text.bank;
    rom[0x3fffu] = 0x10;                                                          /* a prefix at bank 0's end */
    rom[bank * 0x4000u + 0x3ffeu] = 0x10; rom[bank * 0x4000u + 0x3fffu] = (uint8_t)CHINESE_INK;   /* a character at its bank's end */
    chinese_font_init();
    const OraclesCoreOptions options = { 0, 0, kind, 0 };
    OraclesCore *core = oracles_core_create(rom, size, &options);
    free(rom);
    const OraclesRomInfo info = { .game = game, .revision = game == ORACLES_GAME_AGES ? ORACLES_ROM_REVISION_AGES_US : ORACLES_ROM_REVISION_SEASONS_US,
                                  .known = 1 };
    OraclesGuest *guest = core ? oracles_guest_attach(core, oracles_compat_find(&info)) : NULL;
    CHECK(guest && oracles_guest_arm_chinese(guest, chinese_font) == 0);
    if (!guest) { if (core) oracles_core_destroy(core); return; }
    for (unsigned f = 0; f < 200u; f++) oracles_core_run_frame(core);
    const uint8_t *wram0 = oracles_guest_wram_writable(guest, 0);
    const uint8_t *gfx = oracles_guest_wram_writable(guest, 7) + (t->text_gfx_buffer.addr - 0xd000u);
#define ROW(cell, row, plane) gfx[32u * (cell) + 2u * (row) + (plane)]
#define HL() (unsigned)(wram0[0xf6] | wram0[0xf7] << 8)
    run_first_cell = 2u * 32u;
    korean_run(core, guest, t, 3, 0, 0, 0);
    run_first_cell = 0;
    CHECK(ROW(2, 4, 0) == 0xff && ROW(2, 5, 0) == 0x00 && ROW(2, 15, 1) == 0x00 && ROW(3, 5, 0) == 0x10 && ROW(3, 15, 1) == 0x10
          && ROW(4, 5, 0) == 0x01 && ROW(5, 0, 0) == 0x81 && ROW(6, 5, 1) == 0x00 && ROW(7, 5, 0) == 0x1f && cell_is(gfx, 8, 0, 0xff)
          && cell_is(gfx, 1, 0, 0xff));
    OraclesGuestChineseCounts counts;
    oracles_guest_chinese_counts(guest, &counts);
    CHECK(counts.inventory_first == 3 && counts.characters == 0 && counts.pairs == 0 && counts.alone == 0 && counts.lines == 0);
    korean_run(core, guest, t, 4, 0, 0, 0);
    CHECK(cell_is(gfx, 15, 0, 0xff) && cell_is(gfx, 14, 0, 0xff) && HL() == KO_TEXT);
    korean_run(core, guest, t, 4, 0, 0, 0);
    CHECK(ROW(14, 4, 0) == 0xff && ROW(14, 5, 0) == 0x00 && ROW(14, 15, 1) == 0x00 && ROW(15, 5, 0) == 0x1f && ROW(15, 15, 1) == 0x1f
          && ROW(15, 4, 0) == 0xff && HL() == KO_TEXT + 2u);
    korean_run(core, guest, t, 4, 2, 1, 0);
    CHECK(ROW(14, 5, 0) == 0xff && ROW(14, 5, 1) == 0xf0 && ROW(15, 5, 0) == 0xff && ROW(15, 5, 1) == 0x01 && ROW(15, 4, 1) == 0xff && HL() == KO_TEXT + 4u);
    korean_run(core, guest, t, 4, 4, 2, 0);
    CHECK(cell_is(gfx, 15, 0, 0x81) && HL() == KO_TEXT + 5u);
    korean_run(core, guest, t, 4, 5, 2, 0);
    CHECK(cell_is(gfx, 15, 0, 0xff) && HL() == KO_TEXT + 5u);
    korean_run(core, guest, t, 3, 0, 0, 0);   /* a first pass: the scroll starts anew */
    korean_run(core, guest, t, 4, 5, 2, 0);
    CHECK(cell_is(gfx, 14, 0, 0xff) && HL() == KO_TEXT + 5u);
    korean_run(core, guest, t, 6, 0, 0, 0);   /* a text opens: the same */
    korean_run(core, guest, t, 4, 5, 2, 0);
    CHECK(cell_is(gfx, 14, 0, 0xff) && HL() == KO_TEXT + 5u);
    oracles_guest_chinese_counts(guest, &counts);
    CHECK(counts.inventory_scrolled == 2 && counts.inventory_first == 6 && counts.resumed == 0);
    /* Over cells that hold ink: the first glyph written over rows 5 to 15 of the cell before the last (a blank glyph
     * blanks them, rows 0 to 4 kept), the second ANDed into its last 4 pixels. */
    uint8_t *cells = oracles_guest_wram_writable(guest, 7) + (t->text_gfx_buffer.addr - 0xd000u);
    korean_run(core, guest, t, 6, 0, 0, 0);
    korean_run(core, guest, t, 4, 8, 0, 0);
    run_keep_gfx = 1;
    memset(cells + 14u * 32u, 0x00, 32u);
    korean_run(core, guest, t, 4, 8, 0, 0);
    CHECK(ROW(14, 4, 0) == 0x00 && ROW(14, 5, 0) == 0xff && ROW(14, 15, 1) == 0xff && HL() == KO_TEXT + 10u);
    run_keep_gfx = 0;
    korean_run(core, guest, t, 6, 0, 0, 0);
    korean_run(core, guest, t, 4, 0, 0, 0);
    korean_run(core, guest, t, 4, 0, 0, 0);
    run_keep_gfx = 1;
    memset(cells + 14u * 32u, 0x5a, 32u);
    korean_run(core, guest, t, 4, 2, 0, 0);
    CHECK(ROW(14, 4, 0) == 0x5a && ROW(14, 5, 0) == 0x50 && ROW(14, 15, 1) == 0x50 && ROW(15, 5, 0) == 0x01 && HL() == KO_TEXT + 4u);
    run_keep_gfx = 0;
    /* Across a bank: hl back on a prefix at the bank before's end ($7fff), w7ActiveBank with it; a glyph's byte at a
     * bank's end, hl past it at $4000 of the next. */
    korean_run(core, guest, t, 6, 0, 0, 0);
    run_active_bank = bank + 1u;
    korean_run(core, guest, t, 4, (0x3fffu - KO_TEXT) & 0xffffu, 0, 0);
    CHECK(HL() == 0x7fffu && oracles_guest_wram_writable(guest, 7)[t->active_text_bank.addr - 0xd000u] == bank);
    run_active_bank = 0;
    korean_run(core, guest, t, 6, 0, 0, 0);
    korean_run(core, guest, t, 4, 0x7feu, 0, 0);
    CHECK(HL() == 0x7ffeu);
    korean_run(core, guest, t, 4, 0x7feu, 0, 0);
    CHECK(HL() == 0x4000u && oracles_guest_wram_writable(guest, 7)[t->active_text_bank.addr - 0xd000u] == bank + 1u && ROW(14, 5, 0) == 0x00);
    korean_run(core, guest, t, 6, 0, 0, 0);
    korean_run(core, guest, t, 4, 5, 2, 0);

    /* Between two steps: the step goes with a savestate; loaded, the next one draws the first glyph; reset without it,
     * the next one starts the character again. */
    uint8_t field[ORACLES_GUEST_COMPACT_STATE_SIZE];
    const size_t between = oracles_guest_compact_save_state(guest, field, sizeof field);
    CHECK(between == 11u && field[0] == 0x81u && field[1] == 2u);
    for (unsigned variant = 0; variant < 2u; variant++) {
        oracles_guest_reset_execution_state(guest);
        if (!variant) CHECK(oracles_guest_compact_load_state(guest, field, between) == 0);
        korean_run(core, guest, t, 4, 5, 0, 0);
        CHECK(variant ? cell_is(gfx, 14, 0, 0xff) && HL() == KO_TEXT + 5u : ROW(14, 5, 0) == 0x00 && HL() == KO_TEXT + 7u);
    }
    /* Within the scroll's call of retrieveTextCharacter: the glyph to draw goes with the savestate. */
    korean_run(core, guest, t, 3, 0, 0, 0);
    korean_run(core, guest, t, 4, 0, 0, 0);
    korean_run(core, guest, t, 4, 0, 0, 0);
    uint8_t whole[ORACLES_GUEST_LINE_GFX_BYTES];
    memcpy(whole, gfx, sizeof whole);
    korean_run(core, guest, t, 3, 0, 0, 0);
    korean_run(core, guest, t, 4, 0, 0, 0);
    korean_run(core, guest, t, 4, 0, 0, 2);   /* a stall of two frames */
    size_t within = 0;
    for (unsigned f = 0; f < 4u && !(within && field[1] >> 3); f++) {
        oracles_core_run_frame(core);
        within = oracles_guest_compact_save_state(guest, field, sizeof field);
    }
    CHECK(within == 11u && field[1] == (1u << 3 | 2u << 1) && (field[9] | field[10] << 8) == CHINESE_INK);
    const OraclesStateInfo state_info = { "ages", "0123456789abcdef0123456789abcdef01234567", "", NULL, 0, NULL, 0, NULL, 0, field, within, NULL, 0, NULL, 0 };
    char error[256];
    uint8_t *state = NULL, *host = NULL;
    size_t state_size = 0, host_size = 0;
    CHECK(oracles_state_serialize(core, &state_info, &state, &state_size, error, sizeof error) == 0);
    for (unsigned f = 0; f < 20u; f++) oracles_core_run_frame(core);
    CHECK(!memcmp(gfx, whole, sizeof whole));
    for (unsigned variant = 0; variant < 2u && state; variant++) {
        CHECK(oracles_state_deserialize(core, &state_info, state, state_size, &host, &host_size, error, sizeof error) == 0);
        oracles_guest_reset_execution_state(guest);
        const uint8_t *saved = NULL;
        size_t saved_size = 0;
        CHECK(oracles_state_compact_text_state(state, state_size, &saved, &saved_size) == 0 && saved_size == within);
        if (!variant) CHECK(oracles_guest_compact_load_state(guest, saved, saved_size) == 0);
        for (unsigned f = 0; f < 20u; f++) oracles_core_run_frame(core);
        CHECK(variant ? memcmp(gfx, whole, sizeof whole) != 0 : memcmp(gfx, whole, sizeof whole) == 0);
    }
    oracles_guest_chinese_counts(guest, &counts);
    CHECK(counts.resumed == 1);
    /* Refused: a step or a glyph past theirs, a glyph past the font, a bit unknown, another text's state. */
    uint8_t bad[11] = { 0x81, 3u << 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(oracles_guest_compact_load_state(guest, bad, sizeof bad) == -1);
    bad[1] = 3u << 3;
    CHECK(oracles_guest_compact_load_state(guest, bad, sizeof bad) == -1);
    bad[1] = 1u << 3; bad[10] = 0x08;
    CHECK(oracles_guest_compact_load_state(guest, bad, sizeof bad) == -1);
    bad[1] = 0x20; bad[10] = 0;
    CHECK(oracles_guest_compact_load_state(guest, bad, sizeof bad) == -1);
    static const uint8_t korean_state[10] = { 0x82, 0x00, 0xd2, 0x00, 0x00, 0x00, 0x00, 0x40, 0xf0, 0xc1 };
    CHECK(oracles_guest_compact_load_state(guest, korean_state, sizeof korean_state) == -1);
#undef ROW
#undef HL
    free(state);
    oracles_guest_detach(guest);
    oracles_core_destroy(core);
}

/* A fan game's profile qualifies the compact text, but its routines are not where it binds them in this image (Ages'
 * synthetic one): refused, no point hooked. */
static void test_refused(void)
{
    const size_t size = 1024u * 1024u;
    uint8_t *rom = synthetic_rom(&oracles_guest_tables_ages, ORACLES_GAME_AGES, size);
    if (!rom) { failures++; return; }
    const OraclesCoreOptions options = { 0, 0, ORACLES_CORE_SAMEBOY, 0 };
    OraclesCore *core = oracles_core_create(rom, size, &options);
    free(rom);
    if (!core) { failures++; return; }
    const OraclesRomInfo info = { .game = ORACLES_GAME_AGES, .revision = ORACLES_ROM_REVISION_MOONRISE_1_0_6, .known = 1 };
    OraclesGuest *guest = oracles_guest_attach(core, oracles_compat_find(&info));
    CHECK(guest != NULL && oracles_compat_compact_text(oracles_compat_find(&info)));
    if (guest) {
        CHECK(oracles_guest_arm_compact_text(guest) == -1);
        CHECK(oracles_guest_arm_compact_text(guest) == -1);
        oracles_guest_detach(guest);
    }
    oracles_core_destroy(core);
}

/* The user's US ROMs in $ORACLES_ROM_DIR: each point found once, and the font's widths as the study measured them. */
static void test_roms(const char *dir)
{
    DIR *listing = opendir(dir);
    struct dirent *entry;
    unsigned found = 0;
    while (listing && (entry = readdir(listing))) {
        const size_t n = strlen(entry->d_name);
        if (n < 4 || strcmp(entry->d_name + n - 4, ".gbc")) continue;
        char path[1024], error[128];
        snprintf(path, sizeof path, "%s/%s", dir, entry->d_name);
        size_t size = 0;
        uint8_t *data = oracles_rom_read_file(path, &size, error, sizeof error);
        OraclesRomInfo info;
        const OraclesCompatProfile *profile = data && oracles_rom_identify(data, size, &info, error, sizeof error) == 0 ? oracles_compat_find(&info) : NULL;
        if (profile && oracles_compat_compact_text(profile)) {
            const OraclesGuestTables *t = oracles_compat_guest_tables(profile);
            CHECK(oracles_guest_find_reveal_point(t, data, size) == t->display_next_text_character.addr + 0x3du);
            CHECK(oracles_guest_find_cursor_place_point(t, data, size) == t->text_control_code_option.addr + 0x11u);
            const OraclesRom image = { data, size };
            OraclesTextFont font;
            CHECK(oracles_text_font(&image, oracles_rom_offset(t->font_start.bank, t->font_start.addr), &font) == ORACLES_OK);
            CHECK(font.width['A'] == 6 && font.width['a'] == 6 && font.width['e'] == 5 && font.width['m'] == 6);
            CHECK(font.width['i'] == 1 && font.width['l'] == 1 && font.advance['.'] == 3 && font.advance[' '] == 5);
            found++;
        }
        free(data);
    }
    if (listing) closedir(listing);
    printf("compact text: %u US ROMs in %s\n", found, dir);
}

int main(void)
{
    test_font();
    test_layout();
    test_compose();
    test_find(&oracles_guest_tables_ages);
    test_find(&oracles_guest_tables_seasons);
    const OraclesCoreKind kinds[] = { ORACLES_CORE_SAMEBOY, ORACLES_CORE_MGBA };
    for (unsigned k = 0; k < 2u; k++) {
        test_transaction(kinds[k], ORACLES_GAME_AGES);
        test_transaction(kinds[k], ORACLES_GAME_SEASONS);
        test_load_within_line(kinds[k], ORACLES_GAME_AGES);
        test_load_within_line(kinds[k], ORACLES_GAME_SEASONS);
        test_chinese(kinds[k], ORACLES_GAME_AGES);
        test_chinese(kinds[k], ORACLES_GAME_SEASONS);
        test_korean(kinds[k], ORACLES_GAME_AGES);
        test_korean(kinds[k], ORACLES_GAME_SEASONS);
        test_chinese_inventory(kinds[k], ORACLES_GAME_AGES);
        test_chinese_inventory(kinds[k], ORACLES_GAME_SEASONS);
    }
    test_refused();
    const char *dir = getenv("ORACLES_ROM_DIR");
    if (dir && *dir) test_roms(dir);
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("compact text: all tests passed\n");
    return 0;
}
