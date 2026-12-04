/* Chinese: the Chinese fan translation's texts, aligned to the US texts as Japanese is, and its fonts.
 *
 * The Chinese ROM keeps the Japanese ROM's identifiers and its table of groups' shape: a US text takes what the Chinese
 * table of exceptions names (a Chinese text by its identifier, the Chinese text of its representative adapted by a
 * rule, or the port's own Chinese, config/language_own_zh.tsv), else the Chinese text of its representative
 * (language_representative), else what the Japanese table of exceptions names, a moved text by its Japanese
 * identifier.  Of the Japanese rules, `lead` (the US text's leading \pos and \sfx) and `one-digit` hold for Chinese as
 * they are; the others, and the port's own Japanese, are Japanese words, which the Chinese table replaces.  A text
 * whose translation left out the \pos the US text opens with takes the rule `lead` too, wherever the tables name none.  A
 * character is two bytes, a prefix and its glyph's low byte (oracles_text_wide_lead), which any byte may be: the
 * text's commands are read past them.
 *
 * A text's line is measured as the guest draws it (guest.h, oracles_guest_arm_chinese): a character takes two columns
 * of 8 pixels for its glyph of 11; the next one, of the same attribute, its last 4 pixels and one column more.  The
 * translation's one-byte characters are the Japanese font's, which the US font was made from: its punctuation, its
 * digits and its symbols from $14 to $5f are taken over the US ones (the same characters, drawn as the translation
 * draws them), but for the Latin capitals; the US font keeps its letters, which a name typed in the US game is written
 * in.  The translation's own Latin, in $60-$af, is in another order: one text served prints a character of it (Ages
 * TX_4d08, whose $61 is the translation's b, which the US font draws as an a). */
#include "language_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CODE_END 0x00u
#define CODE_NEWLINE 0x01u
#define CODE_WITH_PARAMETER 0x06u
#define CODE_SYMBOL 0x06u
#define CODE_JUMP 0x07u
#define CODE_END_HERE 0x08u
#define CODE_COLOUR 0x09u
#define CODE_NAME 0x0au
#define CODE_COMMAND 0x0cu
#define CODE_SOUND 0x0eu
#define CODE_FIRST_CHARACTER 0x10u
#define COMMAND_STOP 0x18u
#define COMMAND_SPEED 0u
#define COMMAND_SLOW 7u
#define LINE_COLUMNS 16u
/* The translation's one-byte glyphs taken: from its first punctuation to its last, but the Latin capitals. */
#define ONE_BYTE_FIRST 0x14u
#define ONE_BYTE_LAST 0x5fu
#define CAPITAL_FIRST 0x41u
#define CAPITAL_LAST 0x5au

size_t language_chinese_unit(const uint8_t *t, size_t length, size_t at) { return oracles_text_unit(ORACLES_TEXT_WIDE_CHINESE, t, length, at); }

unsigned language_chinese_longest_line(const uint8_t *t, size_t length, int one_digit)
{
    return oracles_text_longest_line_wide(ORACLES_TEXT_WIDE_CHINESE, t, length, one_digit);
}

static int command(const uint8_t *t, size_t at, uint8_t parameter) { return t[at] == CODE_COMMAND && t[at + 1u] == parameter; }

/* The next command of a Chinese text from *at the comparison keeps, as Japanese keeps them (the \sym and the text's
 * speed left out), and the sounds aside, which the translation leaves out of a few texts or adds to them: code << 8 |
 * parameter; -1 at its end, or past a \jump or a cmd8. */
static long next_command(const uint8_t *t, size_t length, size_t *at, int wide)
{
    while (*at < length) {
        const size_t n = wide ? language_chinese_unit(t, length, *at)
                              : (t[*at] >= CODE_WITH_PARAMETER && t[*at] < CODE_FIRST_CHARACTER && *at + 1u < length ? 2u : 1u);
        const size_t here = *at;
        *at += n;
        if (n == 1u) { if (t[here] == CODE_END) *at = length; continue; }
        const uint8_t code = t[here], parameter = t[here + 1u];
        if (code >= CODE_FIRST_CHARACTER) continue;   /* a character of two bytes */
        if (code == CODE_COLOUR || (code == CODE_NAME && parameter < 2u) || command(t, here, COMMAND_STOP) || code == CODE_SYMBOL || code == CODE_SOUND
            || (code == CODE_COMMAND && (parameter >> 3 == COMMAND_SPEED || parameter >> 3 == COMMAND_SLOW))) continue;
        if (code == CODE_JUMP || code == CODE_END_HERE) *at = length;
        return (long)code << 8 | parameter;
    }
    return -1;
}

int language_chinese_holds(const uint8_t *us, size_t us_length, const uint8_t *text, size_t length, unsigned how)
{
    size_t i = 0, k = 0;
    for (;;) {
        const long x = next_command(us, us_length, &i, 0), y = next_command(text, length, &k, 1);
        if (x != y) return 0;
        if (x < 0) break;
    }
    /* An adapted text's last unit before the terminator is not a line break: the box would show an empty line. */
    size_t last = (size_t)-1;
    for (size_t at = 0, n; at < length && text[at] != CODE_END; at += n) {
        n = language_chinese_unit(text, length, at);
        last = at;
    }
    return language_chinese_longest_line(text, length, how & LANGUAGE_CHINESE_ONE_DIGIT) <= LINE_COLUMNS
           && !(how & LANGUAGE_CHINESE_ADAPTED && last != (size_t)-1 && text[last] == CODE_NEWLINE);
}

int language_chinese_extract(OraclesLanguagePack *pack, const language_table *table, const language_table *chinese, const OraclesRom *zh,
                             const OraclesRomInfo *info, const OraclesRom *us, char *error, size_t capacity)
{
    const OraclesLanguage language = language_chinese(info);
    OraclesTextSource zh_source, us_source;
    if (language_source_chinese(zh, info, &zh_source) != 0) { snprintf(error, capacity, "the %s texts' tables cannot be read", oracles_language_code(language)); return -1; }
    if (language_source_us(us, pack->game, &us_source) != 0) { snprintf(error, capacity, "the US texts' tables cannot be read"); return -1; }
    const unsigned zh_groups = oracles_text_groups(zh, &zh_source), us_groups = oracles_text_groups(us, &us_source);
    uint8_t original[ORACLES_TEXT_MAX], found[ORACLES_TEXT_MAX], made[ORACLES_TEXT_MAX];
    for (unsigned group = ORACLES_TEXT_DICTIONARY_GROUPS; group < us_groups; group++) {
        const int count = oracles_text_count(us, &us_source, group);
        if (count < 0) { snprintf(error, capacity, "the US texts' group %02x cannot be read", group); return -1; }
        for (int index = 0; index < count; index++) {
            const unsigned id = (group - ORACLES_TEXT_DICTIONARY_GROUPS) << 8 | (unsigned)index;
            const unsigned from = (id & ~0xffu) | language_representative(us, &us_source, group, (unsigned)index);
            size_t us_length = 0, length = 0;
            if (oracles_text_decode(us, &us_source, group, (unsigned)index, original, sizeof original, &us_length) != ORACLES_OK) {
                snprintf(error, capacity, "the US text TX_%04x cannot be decoded", id);
                return -1;
            }
            language_exception e = { ORACLES_LANGUAGE_SOURCE_SAME, id, RULE_COUNT, "" };
            const int ours = language_table_find(chinese, language, id, &e);
            const int listed = ours || language_table_find(table, ORACLES_LANGUAGE_JAPANESE, id, &e);
            OraclesLanguageSource source = e.source;
            const uint8_t *text = found;
            if (source == ORACLES_LANGUAGE_SOURCE_SAME || source == ORACLES_LANGUAGE_SOURCE_MOVED) {
                if (language_text_of(zh, &zh_source, zh_groups, listed ? e.id : from, found, &length) != 0)
                    source = listed ? ORACLES_LANGUAGE_SOURCE_REFUSED : ORACLES_LANGUAGE_SOURCE_MISSING;
                else if (!language_chinese_holds(original, us_length, found, length, 0u)) {
                    /* The translation leaves out the \pos a few US texts open with: the US text's lead given back. */
                    text = made;
                    source = language_rule_apply(RULE_LEAD, language, original, us_length, found, length, NULL, 0, made, sizeof made, &length) == 0
                                     && language_chinese_holds(original, us_length, made, length, LANGUAGE_CHINESE_ADAPTED)
                                 ? ORACLES_LANGUAGE_SOURCE_ADAPTED : ORACLES_LANGUAGE_SOURCE_REFUSED;
                }
            } else if (source == ORACLES_LANGUAGE_SOURCE_ADAPTED && (ours || e.rule == RULE_LEAD || e.rule == RULE_ONE_DIGIT)) {
                text = made;
                if (language_text_of(zh, &zh_source, zh_groups, from, found, &length) != 0
                    || language_rule_apply(e.rule, language, original, us_length, found, length, NULL, 0, made, sizeof made, &length) != 0
                    || !language_chinese_holds(original, us_length, made, length,
                                               LANGUAGE_CHINESE_ADAPTED | (e.rule == RULE_ONE_DIGIT ? LANGUAGE_CHINESE_ONE_DIGIT : 0u))) source = ORACLES_LANGUAGE_SOURCE_REFUSED;
            } else if (source == ORACLES_LANGUAGE_SOURCE_OWN && ours) {
                text = made;
                if (language_own_text_chinese(e.key, pack->game, made, sizeof made, &length) != 0
                    || !language_chinese_holds(original, us_length, made, length, LANGUAGE_CHINESE_ADAPTED)) source = ORACLES_LANGUAGE_SOURCE_REFUSED;
            } else source = ORACLES_LANGUAGE_SOURCE_KEPT;
            const int served = source <= ORACLES_LANGUAGE_SOURCE_OWN;
            if (language_pack_add(pack, language, id, source, served ? text : NULL, served ? length : 0) != 0) { snprintf(error, capacity, "out of memory"); return -1; }
        }
    }
    if (!pack->count[language]) { snprintf(error, capacity, "no US text to translate in %s", oracles_language_code(language)); return -1; }
    /* The glyphs of two bytes, whole; the one-byte ones that differ from the US font's. */
    const size_t wide = language_wide_font_chinese(info), one_byte = language_font_japanese(pack->game), us_font = language_font_us(pack->game);
    const size_t wide_bytes = oracles_language_wide_font_bytes(ORACLES_TEXT_WIDE_CHINESE);
    if (!wide || wide + wide_bytes > zh->size || one_byte + 0x100u * GLYPH_BYTES > zh->size || us_font + 0x100u * GLYPH_BYTES > us->size
        || !(pack->wide_font = malloc(wide_bytes))) {
        snprintf(error, capacity, "the Chinese fonts of %s cannot be read", oracles_game_name(pack->game));
        return -1;
    }
    memcpy(pack->wide_font, zh->data + wide, wide_bytes);
    pack->wide = ORACLES_TEXT_WIDE_CHINESE;
    for (unsigned c = ONE_BYTE_FIRST; c <= ONE_BYTE_LAST; c++) {
        const uint8_t *mine = zh->data + one_byte + c * GLYPH_BYTES, *theirs = us->data + us_font + c * GLYPH_BYTES;
        if ((c >= CAPITAL_FIRST && c <= CAPITAL_LAST) || !memcmp(mine, theirs, GLYPH_BYTES)) continue;
        pack->characters[pack->glyph_count] = (uint8_t)c;
        memcpy(pack->bitmaps + pack->glyph_count * GLYPH_BYTES, mine, GLYPH_BYTES);
        pack->glyph_count++;
    }
    return 0;
}
