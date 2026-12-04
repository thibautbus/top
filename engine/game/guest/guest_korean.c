/* The Korean text (guest.h, oracles_guest_arm_korean): Herrero and team's fan translation's syllables, drawn by the host into the
 * game's own text box tiles, at the game's pace, in either profile.  The language transaction serves its texts
 * (guest_text.c); this one draws them.
 *
 * A Korean character is two bytes, a lead and a second byte (oracles_text.h, ORACLES_TEXT_WIDE_KOREAN), one glyph of
 * 8 x 16 pixels in the US font's format, one cell of the line: the box, its sixteen cells and its pages stay the game's.
 * The text engine reads the lead as a character, keeps it in the line's buffers (setLineTextBuffers), then calls
 * retrieveTextCharacter to copy its glyph into the line's graphics.  At that routine's entry, from the three calls that
 * read a text (drawLineOfText, the inventory text's first pass and its scroll, known by their return), the transaction
 * reads the second byte where hl points in w7ActiveBank, moves hl past it as incHlAndUpdateBank does and hands the
 * routine a space; at its return it writes the glyph over the space's cell, in the colour the routine read
 * (wTextGfxColorIndex: 0 both planes, 1 the second, 2 the first; the two bytes' tile of 3 left blank).  The first pass
 * counts a line's characters to centre it: at its `inc e` a lead's second byte is read and passed the same way, so that
 * the pair counts for its one cell, whatever second byte from $10 it has (the patch's own count takes a second byte $80-$8f for
 * another lead and centres those names a cell off: the port centres them as their cells are).  The reveal,
 * the box, its arrow, choices, names, numbers and colours are the game's own.  retrieveTextCharacter never waits for a
 * frame, but a savestate may be taken between its entry and its return: the glyph to draw then goes with it, in the
 * compact text's field (a first byte of its own: the compact text never plays in Korean). */
#include "guest_internal.h"

#include "oracles_text.h"

#define CELL_BYTES 32u
#define GLYPH_ROWS 16u
#define SPACE 0x20u
#define SCROLL_CELL 0x1e0u   /* the inventory's scroll draws its next character in the last cell of w7TextGfxBuffer */
#define STATE_BYTES 10u

static uint8_t *w7(OraclesGuest *guest, uint16_t addr) { return oracles_guest_wram_writable(guest, 7) + (addr - 0xd000u); }

int oracles_guest_arm_korean(OraclesGuest *guest, const uint8_t *font)
{
    const OraclesGuestTables *t = guest->tables;
    if (!font || t->draw_line_of_text.bank == ORACLES_GUEST_ABSENT || t->set_line_text_buffers.bank == ORACLES_GUEST_ABSENT
        || t->retrieve_text_character.bank != 0u || t->retrieve_text_character.addr >= 0x4000u || t->inventory_text_count.bank == ORACLES_GUEST_ABSENT
        || t->inventory_text_first_pass.bank == ORACLES_GUEST_ABSENT || t->inventory_text_draw_character.bank == ORACLES_GUEST_ABSENT
        || t->text_gfx_buffer.bank != 7u || t->active_text_bank.bank != 7u || t->text_gfx_color_index.bank == ORACLES_GUEST_ABSENT) return -1;
    if (guest->ko_font) { guest->ko_font = font; return 0; }
    const OraclesGuestRom rom = oracles_guest_rom(guest);
    const uint16_t lines = t->set_line_text_buffers.addr, retrieve = t->retrieve_text_character.addr;
    const uint16_t last_cell = (uint16_t)(t->text_gfx_buffer.addr + SCROLL_CELL);
    /* call setLineTextBuffers / call retrieveTextCharacter, in drawLineOfText and in the first pass */
    const uint8_t calls[] = { 0xcd, (uint8_t)lines, (uint8_t)(lines >> 8), 0xcd, (uint8_t)retrieve, (uint8_t)(retrieve >> 8) };
    /* the scroll's ld bc,w7TextGfxBuffer+$1e0 / call retrieveTextCharacter; the count's inc e / bit 4,e */
    const uint8_t scroll[] = { 0x01, (uint8_t)last_cell, (uint8_t)(last_cell >> 8), 0xcd, (uint8_t)retrieve, (uint8_t)(retrieve >> 8) };
    const uint8_t count[] = { 0x1c, 0xcb, 0x63 };
    const uint16_t at_line = oracles_guest_find_in_routine(rom.data, rom.size, t->draw_line_of_text, calls, sizeof calls);
    const uint16_t at_first = oracles_guest_find_in_routine(rom.data, rom.size, t->inventory_text_first_pass, calls, sizeof calls);
    const uint8_t *at_scroll = oracles_guest_rom_at(&rom, t->inventory_text_draw_character, sizeof scroll);
    const uint8_t *at_count = oracles_guest_rom_at(&rom, t->inventory_text_count, sizeof count);
    if (!at_line || !at_first || !at_scroll || memcmp(at_scroll, scroll, sizeof scroll) || !at_count || memcmp(at_count, count, sizeof count)) return -1;
    if (oracles_guest_add_hook(guest, t->retrieve_text_character, ORACLES_EVENT_KOREAN_CHARACTER, ORACLES_EVENT_KOREAN_CHARACTER_DRAWN) != 0
        || oracles_guest_add_hook(guest, t->inventory_text_count, ORACLES_EVENT_KOREAN_COUNT, 0) != 0) return -1;
    guest->ko_line_call = (uint16_t)(at_line + sizeof calls);
    guest->ko_first_call = (uint16_t)(at_first + sizeof calls);
    guest->ko_scroll_call = (uint16_t)(t->inventory_text_draw_character.addr + sizeof scroll);
    guest->ko_font = font;
    guest->ko_pending = 0;
    return 0;
}

void oracles_guest_korean_counts(const OraclesGuest *guest, OraclesGuestKoreanCounts *counts)
{
    memset(counts, 0, sizeof *counts);
    if (guest) *counts = guest->ko_counts;
}

/* The second byte of the lead in a, read at hl in w7ActiveBank and passed as incHlAndUpdateBank passes it: 1 when it
 * makes a pair (oracles_text_wide_pair) and was passed, its glyph in *glyph. */
static int pass_second(OraclesGuest *guest, OraclesCoreRegisters *r, int *glyph)
{
    const uint8_t lead = (uint8_t)(r->af >> 8);
    if (!oracles_text_wide_lead(ORACLES_TEXT_WIDE_KOREAN, lead) || r->hl < 0x4000u || r->hl >= 0x8000u) return 0;
    uint8_t *active = w7(guest, guest->tables->active_text_bank.addr);
    const OraclesGuestRom rom = oracles_guest_rom(guest);
    const size_t at = (size_t)*active * 0x4000u + (r->hl & 0x3fffu);
    if (at >= rom.size || !oracles_text_wide_pair(ORACLES_TEXT_WIDE_KOREAN, lead, rom.data[at])) return 0;
    *glyph = oracles_text_wide_glyph(ORACLES_TEXT_WIDE_KOREAN, lead, rom.data[at]);
    r->hl++;
    if (r->hl == 0x8000u) { r->hl = 0x4000u; (*active)++; }
    return 1;
}

static void character(OraclesGuest *guest)
{
    const OraclesGuestTables *t = guest->tables;
    OraclesCoreRegisters r = oracles_core_registers(guest->core);
    guest->ko_pending = 0;
    const OraclesGuestSym top = { 0, r.sp };
    const uint16_t from = oracles_guest_read16(guest, top);
    const uint8_t lead = (uint8_t)(r.af >> 8);
    if (!oracles_text_wide_lead(ORACLES_TEXT_WIDE_KOREAN, lead)) return;
    if (from != guest->ko_line_call && from != guest->ko_first_call && from != guest->ko_scroll_call) {   /* a name, a number, a symbol */
        guest->ko_counts.other_calls++;
        return;
    }
    int glyph = -1;
    if (r.bc < 0xd000u || r.bc > 0xe000u - CELL_BYTES || !pass_second(guest, &r, &glyph)) { guest->ko_counts.outside++; return; }
    r.af = (uint16_t)(SPACE << 8 | (r.af & 0xffu));
    oracles_core_set_registers(guest->core, &r);
    guest->ko_pending = 1;
    guest->ko_at = r.bc;
    guest->ko_glyph = (uint16_t)glyph;
    guest->ko_colour = oracles_guest_read8(guest, t->text_gfx_color_index) & 0x0fu;
    guest->ko_return = from;
    guest->ko_return_sp = (uint16_t)(r.sp + 2u);
    if (from == guest->ko_line_call) guest->ko_counts.characters++;
    else if (from == guest->ko_first_call) guest->ko_counts.inventory_first++;
    else guest->ko_counts.inventory_scrolled++;
}

/* retrieveTextCharacter's copy of a glyph of 1 bit a pixel (bank0.s, @func_18fd): colour 0 both planes, 1 the second
 * alone, 2 the first alone. */
static void drawn(OraclesGuest *guest)
{
    if (!guest->ko_pending) return;
    guest->ko_pending = 0;
    if (guest->ko_colour > 2u) return;
    uint8_t *cell = w7(guest, guest->ko_at);
    const uint8_t *bits = guest->ko_font + (size_t)guest->ko_glyph * ORACLES_TEXT_WIDE_GLYPH_BYTES;
    for (unsigned y = 0; y < GLYPH_ROWS; y++) {
        cell[2u * y] = guest->ko_colour == 1u ? 0xffu : bits[y];
        cell[2u * y + 1u] = guest->ko_colour == 2u ? 0xffu : bits[y];
    }
    guest->ko_counts.drawn++;
}

void oracles_guest_korean_point(OraclesGuest *guest, OraclesGuestEventType type)
{
    if (!guest->ko_font || !oracles_guest_wram_writable(guest, 7)) return;
    if (type == ORACLES_EVENT_KOREAN_CHARACTER) character(guest);
    else if (type == ORACLES_EVENT_KOREAN_CHARACTER_DRAWN) drawn(guest);
    else if (type == ORACLES_EVENT_KOREAN_COUNT) {   /* the `inc e` that follows counts the pair's cell */
        OraclesCoreRegisters r = oracles_core_registers(guest->core);
        int glyph = -1;
        if (!pass_second(guest, &r, &glyph)) return;
        oracles_core_set_registers(guest->core, &r);
        guest->ko_counts.counted++;
    }
}

/* The glyph to draw at retrieveTextCharacter's return: its version, the cell, the glyph, the colour, where the call
 * returns and SP once it has. */
size_t oracles_guest_korean_save_state(const OraclesGuest *guest, uint8_t *out, size_t capacity)
{
    if (!guest || !guest->ko_font || !guest->ko_pending || capacity < STATE_BYTES) return 0;
    out[0] = ORACLES_GUEST_KOREAN_STATE_VERSION;
    out[1] = (uint8_t)guest->ko_at;
    out[2] = (uint8_t)(guest->ko_at >> 8);
    out[3] = (uint8_t)guest->ko_glyph;
    out[4] = (uint8_t)(guest->ko_glyph >> 8);
    out[5] = guest->ko_colour;
    out[6] = (uint8_t)guest->ko_return;
    out[7] = (uint8_t)(guest->ko_return >> 8);
    out[8] = (uint8_t)guest->ko_return_sp;
    out[9] = (uint8_t)(guest->ko_return_sp >> 8);
    return STATE_BYTES;
}

int oracles_guest_korean_load_state(OraclesGuest *guest, const uint8_t *data, size_t size)
{
    if (!guest || !guest->ko_font || size != STATE_BYTES || data[0] != ORACLES_GUEST_KOREAN_STATE_VERSION || guest->pending_count >= PENDING_RETURNS)
        return -1;
    const unsigned at = data[1] | data[2] << 8, glyph = data[3] | data[4] << 8;
    if (at < 0xd000u || at > 0xe000u - CELL_BYTES || glyph >= oracles_text_wide_glyphs(ORACLES_TEXT_WIDE_KOREAN) || data[5] > 0x0fu) return -1;
    guest->ko_pending = 1;
    guest->ko_at = (uint16_t)at;
    guest->ko_glyph = (uint16_t)glyph;
    guest->ko_colour = data[5];
    guest->ko_return = (uint16_t)(data[6] | data[7] << 8);
    guest->ko_return_sp = (uint16_t)(data[8] | data[9] << 8);
    /* The return the load's reset forgot: the glyph is drawn there, as if no load had come between. */
    pending_return *p = &guest->pending[guest->pending_count++];
    p->address = guest->ko_return;
    p->sp_after = guest->ko_return_sp;
    p->type = ORACLES_EVENT_KOREAN_CHARACTER_DRAWN;
    guest->ko_counts.resumed++;
    return 0;
}
