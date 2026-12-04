/* The Chinese text (guest.h, oracles_guest_arm_chinese): the Chinese fan translation's glyphs of two bytes, drawn by the
 * host into the game's own text box tiles and the inventory's line, at the game's pace, in either profile.  The language
 * transaction serves its texts (guest_text.c); this one draws them.
 *
 * w7TextGfxBuffer holds a line's sixteen columns, each two tiles of 8 x 8 (32 bytes, two bitplanes a row), which
 * retrieveTextCharacter fills with a character's 8 x 16 cell; a clear bit of a plane is ink of that plane, as the colour
 * (wTextGfxColorIndex: 0 both planes, 1 the second, 2 the first) leaves it.  A glyph of 11 x 11 pixels, a bit a pixel
 * from the least significant, a clear bit ink, is drawn the same way from its first pixel, on rows 5 to 15. */
#include "guest_internal.h"

#include "oracles_text.h"

#define TILE_PIXELS 8u
#define CELL_BYTES 32u
#define GLYPH_PIXELS 11u
#define GLYPH_TOP_ROW 5u
#define SECOND_GLYPH_OFFSET 4u   /* a pair's second glyph starts 12 pixels after the first: half a column into the next */
#define SPACE 0x20u
#define VOICED 0x10u             /* the character of a column whose sound plays: the game draws nothing of it there */
#define LAST_CELL 0x1e0u      /* the inventory's scroll draws its next character in the last cell of w7TextGfxBuffer */
#define STATE_HEAD 11u
#define STATE_GLYPH 5u

static uint8_t *w7(OraclesGuest *guest, OraclesGuestSym sym) { return oracles_guest_wram_writable(guest, 7) + (sym.addr - 0xd000u); }

int oracles_guest_arm_chinese(OraclesGuest *guest, const uint8_t *font)
{
    const OraclesGuestTables *t = guest->tables;
    if (!font || t->draw_line_of_text.bank == ORACLES_GUEST_ABSENT || t->set_line_text_buffers.bank == ORACLES_GUEST_ABSENT
        || t->text_gfx_buffer.bank != 7u || t->line_text_buffer.bank != 7u || t->active_text_bank.bank != 7u || t->text_sound_effect.bank != 7u
        || t->text_sound.bank != 7u || t->character_display_length.bank != 7u || t->text_attribute.bank != 7u
        || t->text_gfx_color_index.bank == ORACLES_GUEST_ABSENT || t->retrieve_text_character.bank != 0u
        || t->inventory_text_first_pass.bank == ORACLES_GUEST_ABSENT || t->inventory_text_draw_character.bank == ORACLES_GUEST_ABSENT
        || t->show_text.bank == ORACLES_GUEST_ABSENT) return -1;
    if (guest->zh_font) { guest->zh_font = font; return 0; }
    const OraclesGuestRom rom = oracles_guest_rom(guest);
    const uint16_t lines = t->set_line_text_buffers.addr, retrieve = t->retrieve_text_character.addr;
    const uint16_t last_cell = (uint16_t)(t->text_gfx_buffer.addr + LAST_CELL);
    const uint8_t call[] = { 0xcd, (uint8_t)lines, (uint8_t)(lines >> 8), 0xcd };   /* call setLineTextBuffers / call */
    /* the first pass's call setLineTextBuffers / call retrieveTextCharacter; the scroll's ld bc,w7TextGfxBuffer+$1e0 / call retrieveTextCharacter */
    const uint8_t first[] = { 0xcd, (uint8_t)lines, (uint8_t)(lines >> 8), 0xcd, (uint8_t)retrieve, (uint8_t)(retrieve >> 8) };
    const uint8_t scroll[] = { 0x01, (uint8_t)last_cell, (uint8_t)(last_cell >> 8), 0xcd, (uint8_t)retrieve, (uint8_t)(retrieve >> 8) };
    const uint16_t at = oracles_guest_find_in_routine(rom.data, rom.size, t->draw_line_of_text, call, sizeof call);
    const uint16_t at_first = oracles_guest_find_in_routine(rom.data, rom.size, t->inventory_text_first_pass, first, sizeof first);
    const uint8_t *at_scroll = oracles_guest_rom_at(&rom, t->inventory_text_draw_character, sizeof scroll);
    /* showText's ld l,$00 / ld e,$00, before the code showTextOnInventoryMenu joins */
    static const uint8_t opened[] = { 0x2e, 0x00, 0x1e, 0x00 };
    const uint8_t *at_opened = oracles_guest_rom_at(&rom, t->show_text, sizeof opened);
    if (!at || !at_first || !at_scroll || memcmp(at_scroll, scroll, sizeof scroll) || !at_opened || memcmp(at_opened, opened, sizeof opened)) return -1;
    const OraclesGuestSym text_opened = { t->show_text.bank, (uint16_t)(t->show_text.addr + sizeof opened) };
    const OraclesGuestSym first_drawn = { t->inventory_text_first_pass.bank, (uint16_t)(at_first + sizeof first) };
    const OraclesGuestSym scroll_drawn = { t->inventory_text_draw_character.bank, (uint16_t)(t->inventory_text_draw_character.addr + sizeof scroll) };
    if (oracles_guest_add_hook(guest, t->draw_line_of_text, ORACLES_EVENT_CHINESE_LINE, ORACLES_EVENT_CHINESE_LINE_DRAWN) != 0
        || oracles_guest_add_hook(guest, t->set_line_text_buffers, ORACLES_EVENT_CHINESE_CHARACTER, 0) != 0
        || oracles_guest_add_hook(guest, first_drawn, ORACLES_EVENT_CHINESE_FIRST_DRAWN, 0) != 0
        || oracles_guest_add_hook(guest, t->inventory_text_draw_character, ORACLES_EVENT_CHINESE_SCROLL, 0) != 0
        || oracles_guest_add_hook(guest, scroll_drawn, ORACLES_EVENT_CHINESE_SCROLL_DRAWN, 0) != 0
        || oracles_guest_add_hook(guest, text_opened, ORACLES_EVENT_CHINESE_TEXT_OPENED, 0) != 0) return -1;
    guest->zh_line_call = (uint16_t)(at + 3u);
    guest->zh_first_call = (uint16_t)(at_first + 3u);
    guest->zh_font = font;
    guest->zh_open = 0;
    guest->zh_pair_column = -1;
    guest->zh_scroll_phase = guest->zh_scroll_pending = 0;
    return 0;
}

void oracles_guest_chinese_counts(const OraclesGuest *guest, OraclesGuestChineseCounts *counts)
{
    memset(counts, 0, sizeof *counts);
    if (guest) *counts = guest->zh_counts;
}

static void character(OraclesGuest *guest)
{
    const OraclesGuestTables *t = guest->tables;
    OraclesCoreRegisters r = oracles_core_registers(guest->core);
    const OraclesGuestSym top = { 0, r.sp };
    const uint16_t from = oracles_guest_read16(guest, top);
    const int first = !guest->zh_open && from == guest->zh_first_call;
    if (!guest->zh_open && !first) return;
    if (first) guest->zh_scroll_phase = 0;   /* the text's first pass, after it opened: its scroll starts anew */
    else if (from != guest->zh_line_call) {
        guest->zh_pair_column = -1;
        guest->zh_counts.other_calls++;
        return;
    }
    const unsigned bank = *w7(guest, t->active_text_bank);
    const OraclesGuestRom rom = oracles_guest_rom(guest);
    const size_t at = (size_t)bank * 0x4000u + (r.hl & 0x3fffu);
    const int glyph = r.hl >= 0x4000u && r.hl < 0x8000u && at < rom.size ? oracles_text_wide_glyph(ORACLES_TEXT_WIDE_CHINESE, r.af >> 8, rom.data[at]) : -1;
    if (glyph < 0) { guest->zh_pair_column = -1; return; }   /* a one-byte character: the game's */
    r.hl++;
    r.af = (uint16_t)(SPACE << 8 | (r.af & 0xffu));
    const unsigned column = (r.de - t->line_text_buffer.addr) & 0xffu, attribute = *w7(guest, t->text_attribute);
    /* the line's cell bc points at: its column in a box's line, further on in the inventory's, centred */
    const unsigned cell = first ? (unsigned)(r.bc - t->text_gfx_buffer.addr) / CELL_BYTES : column;
    if (guest->zh_count >= ORACLES_GUEST_LINE_COLUMNS || column >= ORACLES_GUEST_LINE_COLUMNS || cell >= ORACLES_GUEST_LINE_COLUMNS) {
        guest->zh_counts.clipped++;
        guest->zh_pair_column = -1;
        oracles_core_set_registers(guest->core, &r);
        return;
    }
    OraclesGuestChineseGlyph *g = &guest->zh_glyphs[guest->zh_count];
    g->glyph = (uint16_t)glyph;
    g->colour = oracles_guest_read8(guest, t->text_gfx_color_index) & 0x0fu;
    g->voiced = (uint8_t)column;
    if (guest->zh_pair_column >= 0 && (unsigned)guest->zh_pair_column + 1u == column && attribute == guest->zh_pair_attribute) {
        g->x = (uint8_t)((cell - 1u) * TILE_PIXELS + SECOND_GLYPH_OFFSET);
        guest->zh_pair_column = -1;
        if (!first) guest->zh_counts.pairs++;
    } else {
        g->x = (uint8_t)(cell * TILE_PIXELS);
        guest->zh_pair_column = -1;
        if (column + 1u >= ORACLES_GUEST_LINE_COLUMNS || cell + 1u >= ORACLES_GUEST_LINE_COLUMNS) {   /* no room for its second column */
            guest->zh_counts.clipped++;
            oracles_core_set_registers(guest->core, &r);
            return;
        }
        /* Its first column the host's, written as setLineTextBuffers writes one; the game writes the next. */
        uint8_t *text = w7(guest, t->line_text_buffer);
        uint8_t *effect = w7(guest, t->text_sound_effect);
        text[column] = VOICED;
        text[column + 0x10u] = (uint8_t)attribute;
        text[column + 0x20u] = *w7(guest, t->character_display_length);
        text[column + 0x30u] = *w7(guest, t->text_sound);
        text[column + 0x40u] = *effect;
        *effect = 0;
        r.de++;
        r.bc = (uint16_t)(r.bc + CELL_BYTES);
        guest->zh_pair_column = (int)column + 1;
        guest->zh_pair_attribute = (uint8_t)attribute;
        if (!first) guest->zh_counts.alone++;
    }
    guest->zh_count++;
    if (first) guest->zh_counts.inventory_first++;
    else guest->zh_counts.characters++;
    oracles_core_set_registers(guest->core, &r);
}

/* The glyphs kept drawn into their cells, blank under them (the game drew spaces there), ink cleared from the planes
 * the colour clears. */
static void draw_glyphs(OraclesGuest *guest)
{
    const OraclesGuestTables *t = guest->tables;
    uint8_t *gfx = w7(guest, t->text_gfx_buffer), *text = w7(guest, t->line_text_buffer);
    for (unsigned k = 0; k < guest->zh_count; k++) {
        const OraclesGuestChineseGlyph *g = &guest->zh_glyphs[k];
        const uint8_t *bits = guest->zh_font + (size_t)g->glyph * ORACLES_GUEST_CHINESE_GLYPH_BYTES;
        if (g->voiced < ORACLES_GUEST_LINE_COLUMNS && text[g->voiced] == SPACE) text[g->voiced] = VOICED;
        for (unsigned y = 0; y < GLYPH_PIXELS; y++)
            for (unsigned x = 0; x < GLYPH_PIXELS; x++) {
                const unsigned bit = y * GLYPH_PIXELS + x, px = g->x + x;
                if (bits[bit >> 3] >> (bit & 7u) & 1u || px >= ORACLES_GUEST_LINE_COLUMNS * TILE_PIXELS) continue;
                uint8_t *row = gfx + px / TILE_PIXELS * CELL_BYTES + (GLYPH_TOP_ROW + y) * 2u;
                const uint8_t ink = (uint8_t)~(0x80u >> (px % TILE_PIXELS));
                if (g->colour != 1u) row[0] &= ink;
                if (g->colour != 2u) row[1] &= ink;
            }
    }
    guest->zh_count = 0;
}

static void line_drawn(OraclesGuest *guest)
{
    if (!guest->zh_open) return;
    guest->zh_open = 0;
    guest->zh_pair_column = -1;
    if (!guest->zh_count) return;
    draw_glyphs(guest);
    guest->zh_counts.lines++;
}

/* The glyph's pixels from `from`, `count` of them, in a byte from bit 7 (a set bit blank), the rest blank. */
static uint8_t glyph_row(const uint8_t *bits, unsigned y, unsigned from, unsigned count)
{
    uint8_t row = 0xffu;
    for (unsigned x = 0; x < count; x++) {
        const unsigned bit = y * GLYPH_PIXELS + from + x;
        if (!(bits[bit >> 3] >> (bit & 7u) & 1u)) row &= (uint8_t)~(0x80u >> x);
    }
    return row;
}

/* A row's byte written into the planes the colour writes (0 both, 1 the second, 2 the first), or ANDed into them. */
static void put_row(uint8_t *row, uint8_t value, unsigned colour, int and)
{
    if (colour != 1u) row[0] = and ? (uint8_t)(row[0] & value) : value;
    if (colour != 2u) row[1] = and ? (uint8_t)(row[1] & value) : value;
}

/* The scroll's glyph, after the game drew a space in the last cell, as the translation's routines draw it on rows 5 to
 * 15: the first of two over the cell before (its 8 first pixels) and the last (its 3 last, then blank), written; the
 * second, 12 pixels on, ANDed into the last 4 pixels of the cell before and written over the last cell (7, then blank). */
static void scroll_drawn(OraclesGuest *guest)
{
    if (!guest->zh_scroll_pending) return;
    const unsigned second = guest->zh_scroll_pending == 2u;
    guest->zh_scroll_pending = 0;
    const OraclesGuestTables *t = guest->tables;
    uint8_t *before = w7(guest, t->text_gfx_buffer) + LAST_CELL - CELL_BYTES, *last = before + CELL_BYTES;
    const uint8_t *bits = guest->zh_font + (size_t)guest->zh_scroll_glyph * ORACLES_GUEST_CHINESE_GLYPH_BYTES;
    const unsigned colour = oracles_guest_read8(guest, t->text_gfx_color_index) & 0x0fu;
    for (unsigned y = 0; y < GLYPH_PIXELS; y++) {
        const unsigned at = (GLYPH_TOP_ROW + y) * 2u;
        if (second) {
            put_row(before + at, (uint8_t)(glyph_row(bits, y, 0, 4) >> 4 | 0xf0u), colour, 1);
            put_row(last + at, glyph_row(bits, y, 4, 7), colour, 0);
        } else {
            put_row(before + at, glyph_row(bits, y, 0, 8), colour, 0);
            put_row(last + at, glyph_row(bits, y, 8, 3), colour, 0);
        }
    }
    guest->zh_counts.inventory_scrolled++;
}

/* At the scroll's @drawCharacter, a the character read, hl past it in w7ActiveBank.  As the translation's routine does,
 * a character of two bytes is drawn in two steps alone and in one as the second of two: the first step the game draws
 * a space and reads the prefix again the next step (hl moved back to it), then the glyph's byte is read (hl moved past
 * it) and the game draws a space where the glyph goes; any other character ends the pair. */
static void scroll(OraclesGuest *guest)
{
    OraclesCoreRegisters r = oracles_core_registers(guest->core);
    const uint8_t prefix = (uint8_t)(r.af >> 8);
    guest->zh_pair_column = -1;
    if (!oracles_text_wide_lead(ORACLES_TEXT_WIDE_CHINESE, prefix) || r.hl < 0x4000u || r.hl >= 0x8000u) { guest->zh_scroll_phase = 0; return; }
    uint8_t *active = w7(guest, guest->tables->active_text_bank);
    r.af = (uint16_t)(SPACE << 8 | (r.af & 0xffu));
    if (!guest->zh_scroll_phase) {
        if (r.hl == 0x4000u) { r.hl = 0x7fffu; (*active)--; }
        else r.hl--;
        guest->zh_scroll_phase = 1;
        oracles_core_set_registers(guest->core, &r);
        return;
    }
    const OraclesGuestRom rom = oracles_guest_rom(guest);
    const size_t at = (size_t)*active * 0x4000u + (r.hl & 0x3fffu);
    if (at >= rom.size) { guest->zh_scroll_phase = 0; return; }
    guest->zh_scroll_glyph = (uint16_t)oracles_text_wide_glyph(ORACLES_TEXT_WIDE_CHINESE, prefix, rom.data[at]);
    guest->zh_scroll_pending = guest->zh_scroll_phase;
    guest->zh_scroll_phase = guest->zh_scroll_phase == 1u ? 2u : 0u;
    r.hl++;
    if (r.hl == 0x8000u) { r.hl = 0x4000u; (*active)++; }
    oracles_core_set_registers(guest->core, &r);
}

void oracles_guest_chinese_point(OraclesGuest *guest, OraclesGuestEventType type)
{
    if (!guest->zh_font || !oracles_guest_wram_writable(guest, 7)) return;
    if (type == ORACLES_EVENT_CHINESE_LINE) {
        guest->zh_open = 1;
        guest->zh_count = 0;
        guest->zh_pair_column = -1;
        const uint16_t sp = oracles_core_registers(guest->core).sp;
        const OraclesGuestSym top = { 0, sp };
        guest->zh_return = oracles_guest_read16(guest, top);
        guest->zh_return_sp = (uint16_t)(sp + 2u);
    } else if (type == ORACLES_EVENT_CHINESE_CHARACTER) character(guest);
    else if (type == ORACLES_EVENT_CHINESE_LINE_DRAWN || type == ORACLES_EVENT_TEXT_LINE_DRAWN) line_drawn(guest);
    else if (type == ORACLES_EVENT_CHINESE_FIRST_DRAWN) { if (!guest->zh_open) draw_glyphs(guest); }
    else if (type == ORACLES_EVENT_CHINESE_SCROLL) scroll(guest);
    else if (type == ORACLES_EVENT_CHINESE_SCROLL_DRAWN) scroll_drawn(guest);
    else if (type == ORACLES_EVENT_CHINESE_TEXT_OPENED) guest->zh_scroll_phase = 0;   /* initTextbox clears the translation's state */
}

/* The host's state between two of the game's steps: its version; the open line (1), the scroll's step (2 bits from 1)
 * and its glyph to draw (2 bits from 3); the pair's column + 1 (0 none) and attribute; the glyphs kept; where the line's
 * call returns and SP once it has; the scroll's glyph; then the glyphs kept, five bytes each. */
size_t oracles_guest_chinese_save_state(const OraclesGuest *guest, uint8_t *out, size_t capacity)
{
    if (!guest || !guest->zh_font
        || (!guest->zh_open && !guest->zh_count && guest->zh_pair_column < 0 && !guest->zh_scroll_phase && !guest->zh_scroll_pending)) return 0;
    const size_t size = STATE_HEAD + guest->zh_count * STATE_GLYPH;
    if (size > capacity) return 0;
    out[0] = ORACLES_GUEST_CHINESE_STATE_VERSION;
    out[1] = (uint8_t)((guest->zh_open ? 1u : 0u) | guest->zh_scroll_phase << 1 | guest->zh_scroll_pending << 3);
    out[2] = (uint8_t)(guest->zh_pair_column + 1);
    out[3] = guest->zh_pair_attribute;
    out[4] = (uint8_t)guest->zh_count;
    out[5] = (uint8_t)guest->zh_return;
    out[6] = (uint8_t)(guest->zh_return >> 8);
    out[7] = (uint8_t)guest->zh_return_sp;
    out[8] = (uint8_t)(guest->zh_return_sp >> 8);
    out[9] = (uint8_t)guest->zh_scroll_glyph;
    out[10] = (uint8_t)(guest->zh_scroll_glyph >> 8);
    for (unsigned k = 0; k < guest->zh_count; k++) {
        const OraclesGuestChineseGlyph *g = &guest->zh_glyphs[k];
        uint8_t *o = out + STATE_HEAD + k * STATE_GLYPH;
        o[0] = (uint8_t)g->glyph;
        o[1] = (uint8_t)(g->glyph >> 8);
        o[2] = g->x;
        o[3] = g->colour;
        o[4] = g->voiced;
    }
    return size;
}

int oracles_guest_chinese_load_state(OraclesGuest *guest, const uint8_t *data, size_t size)
{
    if (!guest || !guest->zh_font || size < STATE_HEAD || data[0] != ORACLES_GUEST_CHINESE_STATE_VERSION) return -1;
    const unsigned open = data[1] & 1u, phase = data[1] >> 1 & 3u, pending = data[1] >> 3 & 3u, count = data[4];
    const unsigned scroll_glyph = data[9] | data[10] << 8;
    if ((data[1] & 0xe0u) || phase > 2u || pending > 2u || scroll_glyph >= ORACLES_GUEST_CHINESE_GLYPHS || count > ORACLES_GUEST_LINE_COLUMNS
        || data[2] > ORACLES_GUEST_LINE_COLUMNS || size != STATE_HEAD + count * STATE_GLYPH || (open && guest->pending_count >= PENDING_RETURNS)) return -1;
    for (unsigned k = 0; k < count; k++) {
        const uint8_t *o = data + STATE_HEAD + k * STATE_GLYPH;
        const unsigned glyph = o[0] | o[1] << 8;
        if (glyph >= ORACLES_GUEST_CHINESE_GLYPHS) return -1;
        guest->zh_glyphs[k] = (OraclesGuestChineseGlyph){ (uint16_t)glyph, o[2], o[3], o[4] };
    }
    guest->zh_open = (int)open;
    guest->zh_pair_column = (int)data[2] - 1;
    guest->zh_pair_attribute = data[3];
    guest->zh_count = count;
    guest->zh_return = (uint16_t)(data[5] | data[6] << 8);
    guest->zh_return_sp = (uint16_t)(data[7] | data[8] << 8);
    guest->zh_scroll_phase = phase;
    guest->zh_scroll_pending = pending;
    guest->zh_scroll_glyph = (uint16_t)scroll_glyph;
    if (open) {   /* the return the load's reset forgot: the line is drawn there, as if no load had come between */
        pending_return *p = &guest->pending[guest->pending_count++];
        p->address = guest->zh_return;
        p->sp_after = guest->zh_return_sp;
        p->type = ORACLES_EVENT_CHINESE_LINE_DRAWN;
    }
    if (open || count || pending) guest->zh_counts.resumed++;
    return 0;
}
