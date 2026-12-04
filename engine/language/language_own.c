/* The port's own translations, config/language_own.tsv, config/language_own_ja.tsv and config/language_own_zh.tsv
 * embedded at configure, and the syntax they are written in.
 *
 * A row: a key, a language and the text, separated by tabs; a line starting with # is a comment.  The text is the
 * font's characters in UTF-8 (ASCII, and the accented letters and marks of the European font; in Japanese, the
 * Japanese font's kana and marks and the kanji font's kanji; in Polish, the Polish ROM's nine letters; in Brazilian
 * Portuguese, the US font's accented letters and the fourteen the Brazilian Portuguese ROM adds; in Chinese, the
 * simplified characters of the table below, the translation's one-byte marks and digits, and … as its three dots), \n a
 * line break, \stop the end of a box, \col(N) a colour (N hexadecimal), \\ a backslash, \xNN any other byte.  A table's
 * rows name its own languages alone: the European ROM's in config/language_own.tsv, Japanese in language_own_ja.tsv,
 * Chinese (zh-cn, the same bytes serving zh-tw) in language_own_zh.tsv. */
#include "language_internal.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const unsigned char oracles_language_own_texts[];
extern const unsigned char oracles_language_own_texts_ja[];
extern const unsigned char oracles_language_own_texts_zh[];

#define CODE_SYMBOL 0x06u

/* The Japanese font's characters (ROM_DATA_FORMATS, section 8.5): $60 to $af the hiragana, $b0 to $ff the katakana,
 * each small kana and each kana with its marks a character of its own, in this order; $20 to $5e ASCII's characters
 * at full width, $5f a middle dot. */
static const char kana[] = "あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめもやゆよらりるれろわをん"
                           "ぁぃぅぇぉっゃゅょがぎぐげござじずぜぞだぢづでどばびぶべぼぱぴぷぺぽ"
                           "アイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホマミムメモヤユヨラリルレロワヲン"
                           "ァィゥェォッャュョガギグゲゴザジズゼゾダヂヅデドバビブベボパピプペポ";
/* The marks besides: the code point each prints. */
static const struct { uint16_t code_point; uint8_t byte; } marks[] = {
    { 0x3000, 0x20 }, { 0x201c, 0x1a }, { 0x300c, 0x1b }, { 0x300d, 0x1c }, { 0x3001, 0x1e }, { 0x3002, 0x1f },
    { 0x201d, 0x22 }, { 0x30fc, 0x2d }, { 0x301c, 0x5c }, { 0x30fb, 0x5f }, { 0x2665, 0x14 },
};
/* The kanji font (gfx_font_jp), which \sym N prints from N = 0: '?' where its glyph is a drawing (a note, a keyhole,
 * the Triforce) or none. */
static const char kanji[] = "姫村下木東西南北地図出入口水氷池見門手力知恵勇気火金銀??実上四季春夏秋冬右左大小本王国男女少年"
                            "山人世中々剣花闇将軍真支配者鉄目詩死心節甲邪悪魔聖川結界生時炎?天空暗黒塔海仙?";

/* The Chinese characters our texts write in Ages (config/language_own_zh.tsv): the glyph of each in the Chinese
 * translation's fonts of two bytes (oracles_text_wide_glyph), which draw the simplified form in the simplified ROM and
 * the traditional one in the traditional ROM at the same place, as their texts share their bytes.  Seasons has none:
 * its own texts are all the translation's. */
static const char ages_simplified[] = "你了太运神啊弹从过去回到在时空来巨大哥隆的一能生命穿越中着灵让起有地睡个舞险片四看迷宫找宝剑人炸下子吧物远怪"
                                      "打热射东西奇上清把球给击我寻觉走想正切和朝飞躲肚送原疯狂料平提惊未挥跳周饮喔饿朋友落坐车稀探罐优雅遥避食陌";
static const char ages_traditional[] = "你了太運神啊彈從過去回到在時空來巨大哥隆的一能生命穿越中著靈讓起有地睡個舞險片四看迷宮找寶劍人炸下子吧物遠怪"
                                       "打熱射東西奇上清把球給擊我尋覺走想正切和朝飛躲肚送原瘋狂料平提驚未揮跳周飲喔餓朋友落坐車稀探罐優雅遙避食陌";
static const uint16_t ages_glyphs[] = {
    0x010, 0x013, 0x01b, 0x01d, 0x024, 0x025, 0x02b, 0x030, 0x031, 0x032, 0x033, 0x034, 0x035, 0x03a, 0x03e, 0x043,
    0x045, 0x046, 0x04b, 0x04c, 0x04d, 0x04e, 0x056, 0x062, 0x063, 0x069, 0x06a, 0x06e, 0x07e, 0x081, 0x083, 0x089,
    0x091, 0x092, 0x096, 0x09f, 0x0b1, 0x0b5, 0x0c0, 0x0c4, 0x0cc, 0x0cf, 0x0d0, 0x0da, 0x0e1, 0x0ee, 0x113, 0x116,
    0x11d, 0x121, 0x124, 0x129, 0x130, 0x136, 0x137, 0x14a, 0x14b, 0x152, 0x153, 0x171, 0x185, 0x18d, 0x1a5, 0x1b9,
    0x1c0, 0x1d6, 0x1ff, 0x227, 0x22b, 0x233, 0x244, 0x248, 0x274, 0x282, 0x28c, 0x28e, 0x29b, 0x2b9, 0x2bd, 0x2c4,
    0x2cd, 0x2ce, 0x2eb, 0x313, 0x33c, 0x350, 0x379, 0x3ab, 0x3c7, 0x3ce, 0x3d9, 0x3ea, 0x3f3, 0x478, 0x479, 0x4c1,
    0x517, 0x522, 0x530, 0x553, 0x565, 0x64b, 0x64c, 0x663, 0x6b8, 0x748, 0x763,
};

/* The font's characters past ASCII: the code point each byte from $80 prints, 0 where it prints none of a language's
 * letters (ROM_DATA_FORMATS, section 16). */
static const uint16_t letters[0x60] = {
    0x00c0, 0x00c2, 0x00c4, 0x00c6, 0x00c7, 0x00c8, 0x00c9, 0x00ca, 0x00cb, 0x00ce, 0x00cf, 0x00d1, 0x00d6, 0x0152, 0x00d9, 0x00db,   /* $80 */
    0x00dc, 0x00df, 0, 0, 0, 0, 0, 0, 0x00a1, 0x00bf, 0, 0, 0, 0, 0, 0,                                                               /* $90 */
    0x00e0, 0x00e2, 0x00e4, 0x00e6, 0x00e7, 0x00e8, 0x00e9, 0x00ea, 0x00eb, 0x00ee, 0x00ef, 0x00f1, 0x00f6, 0x0153, 0x00f9, 0x00fb,   /* $a0 */
    0x00fc, 0x00b4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                                                                         /* $b0 */
    0x00d4, 0x00b0, 0x00c1, 0x00cd, 0x00d3, 0x00da, 0x00cc, 0x00d2, 0x00c5, 0, 0, 0, 0, 0, 0, 0,                                     /* $c0 */
    0x00f4, 0x00aa, 0x00e1, 0x00ed, 0x00f3, 0x00fa, 0x00ec, 0x00f2, 0x00e5, 0, 0, 0, 0, 0, 0, 0,                                     /* $d0 */
};

/* The Polish ROM's letters, from $80 (ROM_DATA_FORMATS, section 8.6): where the US font has its accented capitals. */
static const uint16_t polish_letters[] = { 0x0105, 0x0107, 0x0119, 0x015b, 0x0142, 0x0144, 0x00f3, 0x017c, 0x017a };

/* The letters the Brazilian Portuguese ROM's font adds, from $91 the capitals A acute, A tilde, I acute, O acute, O
 * circumflex, O tilde, U acute, from $b1 the small ones (ROM_DATA_FORMATS, section 8.7); its other accented letters are
 * the US font's, where the European font has them. */
static const uint16_t brazilian_letters[] = { 0x00c1, 0x00c3, 0x00cd, 0x00d3, 0x00d4, 0x00d5, 0x00da };

/* The UTF-8 character at *at, its code point; *at past it.  0 for a sequence that is not one. */
static unsigned utf8(const char **at, const char *end)
{
    const unsigned char *p = (const unsigned char *)*at;
    unsigned c = p[0];
    const unsigned n = c < 0x80u ? 0u : (c & 0xe0u) == 0xc0u ? 1u : (c & 0xf0u) == 0xe0u ? 2u : (c & 0xf8u) == 0xf0u ? 3u : 4u;
    if (n > 3u || (size_t)(end - *at) <= n) return 0;
    c &= n ? 0x3fu >> n : 0x7fu;
    for (unsigned i = 1; i <= n; i++) {
        if ((p[i] & 0xc0u) != 0x80u) return 0;
        c = c << 6 | (p[i] & 0x3fu);
    }
    *at += n + 1u;
    return c;
}

static int hex_byte(const char *at, const char *end, unsigned *value)
{
    *value = 0;
    if (end - at < 2) return -1;
    for (unsigned i = 0; i < 2u; i++) {
        const int c = tolower((unsigned char)at[i]);
        if (!isxdigit(c)) return -1;
        *value = *value << 4 | (unsigned)(isdigit(c) ? c - '0' : c - 'a' + 10);
    }
    return 0;
}

/* The bytes of the escape at *at (\n, \\, \stop, \col(N), \xNN), *at past it: how many, written to out; 0 when it is
 * none. */
static unsigned escape_bytes(const char **at, const char *end, uint8_t out[2])
{
    const char *e = *at;
    const size_t left = (size_t)(end - e);
    unsigned value = 0;
    if (left >= 2u && e[1] == 'n') { out[0] = 0x01; *at += 2; return 1; }
    if (left >= 2u && e[1] == '\\') { out[0] = '\\'; *at += 2; return 1; }
    if (left >= 5u && !memcmp(e, "\\stop", 5)) { out[0] = 0x0c; out[1] = 0x18; *at += 5; return 2; }
    if (left >= 8u && !memcmp(e, "\\col(", 5) && e[7] == ')' && hex_byte(e + 5, end, &value) == 0) { out[0] = 0x09; out[1] = (uint8_t)value; *at += 8; return 2; }
    if (left >= 4u && e[1] == 'x' && hex_byte(e + 2, end, &value) == 0 && value) { out[0] = (uint8_t)value; *at += 4; return 1; }
    return 0;
}

/* The byte the US font with the European glyphs prints a character by; 0 when it has it not. */
static unsigned european_bytes(unsigned c, uint8_t out[2])
{
    if (c >= 0x20u && c < 0x7fu && c != '\\') { out[0] = (uint8_t)c; return 1; }
    for (unsigned i = 0; c && i < sizeof letters / sizeof letters[0]; i++) if (letters[i] == c) { out[0] = (uint8_t)(0x80u + i); return 1; }
    return 0;
}

/* The byte the US font with the Polish glyphs prints a character by; 0 when it has it not. */
static unsigned polish_bytes(unsigned c, uint8_t out[2])
{
    if (c >= 0x20u && c < 0x7fu && c != '\\') { out[0] = (uint8_t)c; return 1; }
    for (unsigned i = 0; c && i < sizeof polish_letters / sizeof polish_letters[0]; i++) if (polish_letters[i] == c) { out[0] = (uint8_t)(0x80u + i); return 1; }
    return 0;
}

/* The byte the US font with the Brazilian Portuguese glyphs prints a character by; 0 when it has it not: ASCII, the US
 * font's accented letters (A grave, A circumflex, C cedilla, E acute, E circumflex and their small ones) and the
 * fourteen the patch adds. */
static unsigned brazilian_bytes(unsigned c, uint8_t out[2])
{
    static const uint16_t us_letters[] = { 0x00c0, 0x00c2, 0x00c7, 0x00c9, 0x00ca, 0x00e0, 0x00e2, 0x00e7, 0x00e9, 0x00ea };
    if (c >= 0x20u && c < 0x7fu && c != '\\') { out[0] = (uint8_t)c; return 1; }
    for (unsigned i = 0; c && i < sizeof brazilian_letters / sizeof brazilian_letters[0]; i++) {
        if (brazilian_letters[i] == c) { out[0] = (uint8_t)(0x91u + i); return 1; }
        if (brazilian_letters[i] + 0x20u == c) { out[0] = (uint8_t)(0xb1u + i); return 1; }
    }
    for (unsigned i = 0; c && i < sizeof us_letters / sizeof us_letters[0]; i++)
        if (us_letters[i] == c) return european_bytes(c, out);
    return 0;
}

/* The n-th code point of a UTF-8 string that holds no other, 0 past its end. */
static unsigned nth_code_point(const char *string, unsigned n)
{
    const char *at = string, *end = string + strlen(string);
    unsigned c = 0, i = 0;
    for (; i <= n && at < end; i++) c = utf8(&at, end);
    return i == n + 1u ? c : 0;
}

/* The bytes the Japanese fonts print a character by: one, or a kanji's \sym and its glyph; 0 when they have it not. */
static unsigned japanese_bytes(unsigned c, uint8_t out[2])
{
    if (c >= 0xff01u && c <= 0xff5eu) c -= 0xfee0u;   /* full width, as ASCII */
    if (c >= 0x20u && c < 0x5fu && c != '\\') { out[0] = (uint8_t)c; return 1; }
    for (size_t i = 0; i < sizeof marks / sizeof marks[0]; i++) if (marks[i].code_point == c) { out[0] = marks[i].byte; return 1; }
    for (unsigned i = 0; i < 0xa0u; i++) if (nth_code_point(kana, i) == c) { out[0] = (uint8_t)(0x60u + i); return 1; }
    for (unsigned i = 0, k; c != '?' && (k = nth_code_point(kanji, i)) != 0; i++)
        if (k == c) { out[0] = CODE_SYMBOL; out[1] = (uint8_t)i; return 2; }
    return 0;
}

int language_chinese_character(OraclesGame game, unsigned n, unsigned *simplified, unsigned *traditional, unsigned *glyph)
{
    if (game != ORACLES_GAME_AGES || n >= sizeof ages_glyphs / sizeof ages_glyphs[0]) return -1;
    *simplified = nth_code_point(ages_simplified, n);
    *traditional = nth_code_point(ages_traditional, n);
    *glyph = ages_glyphs[n];
    return 0;
}

/* The Chinese translation's one-byte marks its texts print, from its Japanese font: the code point each stands for. */
static const struct { uint16_t code_point; uint8_t byte; } chinese_marks[] = {
    { ' ', 0x20 }, { '!', 0x21 }, { ',', 0x2c }, { '.', 0x2e }, { '?', 0x3f }, { ':', 0x3a }, { '(', 0x28 }, { ')', 0x29 }, { '-', 0x2d },
    { 0x3000, 0x20 }, { 0x300c, 0x1b }, { 0x300d, 0x1c }, { 0x3001, 0x1e }, { 0x201c, 0x1a }, { 0x201d, 0x22 }, { 0xff5eu, 0x5c }, { 0x301c, 0x5c },
};
#define CHINESE_DOT 0x5fu   /* a middle dot: three make the ellipsis, as the translation writes it */

/* The bytes the Chinese translation's fonts print a character by in `game`: a character of the table above, its lead and
 * the glyph's low byte; one of its marks or a digit (ASCII or at full width) its one-byte glyph; the ellipsis its three
 * dots; 0 when they have it not. */
static unsigned chinese_bytes(OraclesGame game, unsigned c, uint8_t out[3])
{
    if (c == 0x2026u) { out[0] = out[1] = out[2] = CHINESE_DOT; return 3; }
    if (c >= 0xff01u && c < 0xff5eu) c -= 0xfee0u;   /* full width, as ASCII (the wave dash aside) */
    for (size_t i = 0; i < sizeof chinese_marks / sizeof chinese_marks[0]; i++) if (chinese_marks[i].code_point == c) { out[0] = chinese_marks[i].byte; return 1; }
    if (c >= '0' && c <= '9') { out[0] = (uint8_t)c; return 1; }
    unsigned simplified, traditional, glyph;
    for (unsigned i = 0; c >= 0x80u && language_chinese_character(game, i, &simplified, &traditional, &glyph) == 0; i++)
        if (simplified == c) {
            out[0] = (uint8_t)(glyph < 0x400u ? 0x10u + (glyph >> 8) : 0x23u + ((glyph - 0x400u) >> 8));
            out[1] = (uint8_t)glyph;
            return 2;
        }
    return 0;
}

int language_text_encode_chinese(OraclesGame game, const char *text, size_t length, uint8_t *out, size_t capacity, size_t *out_length)
{
    size_t n = 0;
    const char *end = text + length;
    for (const char *at = text; at < end;) {
        uint8_t bytes[3];
        const unsigned count = *at == '\\' ? escape_bytes(&at, end, bytes) : chinese_bytes(game, utf8(&at, end), bytes);
        if (!count || n + count >= capacity) return -1;
        memcpy(out + n, bytes, count);
        n += count;
    }
    out[n++] = 0;
    *out_length = n;
    return 0;
}

int language_text_encode_in(OraclesLanguage language, const char *text, size_t length, uint8_t *out, size_t capacity, size_t *out_length)
{
    size_t n = 0;
    const char *end = text + length;
    if (oracles_language_chinese(language)) return -1;   /* the glyphs are the game's: language_text_encode_chinese */
    for (const char *at = text; at < end;) {
        uint8_t bytes[2];
        const unsigned count = *at == '\\' ? escape_bytes(&at, end, bytes)
                             : language == ORACLES_LANGUAGE_JAPANESE ? japanese_bytes(utf8(&at, end), bytes)
                             : language == ORACLES_LANGUAGE_POLISH ? polish_bytes(utf8(&at, end), bytes)
                             : language == ORACLES_LANGUAGE_PORTUGUESE_BR ? brazilian_bytes(utf8(&at, end), bytes) : european_bytes(utf8(&at, end), bytes);
        if (!count || n + count >= capacity) return -1;
        memcpy(out + n, bytes, count);
        n += count;
    }
    out[n++] = 0;
    *out_length = n;
    return 0;
}

int language_text_encode(const char *text, size_t length, uint8_t *out, size_t capacity, size_t *out_length)
{
    return language_text_encode_in(ORACLES_LANGUAGE_ENGLISH_EU, text, length, out, capacity, out_length);
}

/* The tables of the port's own texts, the European languages', Japanese's, then Chinese's (OWN_TABLE_*). */
static const unsigned char *const own_tables[] = { oracles_language_own_texts, oracles_language_own_texts_ja, oracles_language_own_texts_zh };

int language_own_table_check(const char *table, int kind, char *error, size_t capacity)
{
    unsigned number = 0;
    for (const char *line = table; *line;) {
        const char *end = strchr(line, '\n');
        if (!end) end = line + strlen(line);
        const char *next = *end ? end + 1 : end;
        number++;
        if (end > line && end[-1] == '\r') end--;
        if (*line != '#' && end > line) {
            const char *tab1 = memchr(line, '\t', (size_t)(end - line));
            const char *tab2 = tab1 ? memchr(tab1 + 1, '\t', (size_t)(end - tab1 - 1)) : NULL;
            char code[8] = { 0 };
            OraclesLanguage language = ORACLES_LANGUAGE_ENGLISH;
            if (tab2 && tab2 - tab1 >= 2 && (size_t)(tab2 - tab1 - 1) < sizeof code) memcpy(code, tab1 + 1, (size_t)(tab2 - tab1 - 1));
            const int parsed = tab2 && oracles_language_parse(code, &language) == 0;
            if (!parsed || (kind == OWN_TABLE_JAPANESE ? language != ORACLES_LANGUAGE_JAPANESE
                            : kind == OWN_TABLE_CHINESE ? language != ORACLES_LANGUAGE_CHINESE_SIMPLIFIED
                                                        : language == ORACLES_LANGUAGE_ENGLISH || language >= ORACLES_LANGUAGE_EUROPEAN_END)) {
                snprintf(error, capacity, "the port's own %stexts' row %u names a language their table does not hold",
                         kind == OWN_TABLE_JAPANESE ? "Japanese " : kind == OWN_TABLE_CHINESE ? "Chinese " : "", number);
                return -1;
            }
        }
        line = next;
    }
    return 0;
}

int language_own_check(char *error, size_t capacity)
{
    for (size_t table = 0; table < sizeof own_tables / sizeof own_tables[0]; table++)
        if (language_own_table_check((const char *)own_tables[table], (int)table, error, capacity) != 0) return -1;
    return 0;
}

int language_own_nth(unsigned n, const char **key, size_t *key_length, OraclesLanguage *language, const char **text, size_t *text_length)
{
    unsigned row = 0;
    for (size_t table = 0; table < sizeof own_tables / sizeof own_tables[0]; table++) {
        for (const char *line = (const char *)own_tables[table]; *line;) {
            const char *end = strchr(line, '\n');
            if (!end) end = line + strlen(line);
            const char *next = *end ? end + 1 : end;
            if (end > line && end[-1] == '\r') end--;
            if (*line != '#' && end > line && row++ == n) {
                const char *tab1 = memchr(line, '\t', (size_t)(end - line));
                const char *tab2 = tab1 ? memchr(tab1 + 1, '\t', (size_t)(end - tab1 - 1)) : NULL;
                char code[8] = { 0 };
                if (!tab2 || tab2 - tab1 < 2 || (size_t)(tab2 - tab1 - 1) >= sizeof code) return -1;
                memcpy(code, tab1 + 1, (size_t)(tab2 - tab1 - 1));
                if (oracles_language_parse(code, language) != 0) return -1;
                *key = line;
                *key_length = (size_t)(tab1 - line);
                *text = tab2 + 1;
                *text_length = (size_t)(end - tab2 - 1);
                return 0;
            }
            line = next;
        }
    }
    return -1;
}

int language_own_text(const char *key, OraclesLanguage language, uint8_t *out, size_t capacity, size_t *out_length)
{
    const char *k, *text;
    size_t k_length, text_length;
    OraclesLanguage l;
    for (unsigned n = 0; language_own_nth(n, &k, &k_length, &l, &text, &text_length) == 0; n++)
        if (l == language && k_length == strlen(key) && !memcmp(k, key, k_length)) return language_text_encode_in(language, text, text_length, out, capacity, out_length);
    return -1;
}

int language_own_text_chinese(const char *key, OraclesGame game, uint8_t *out, size_t capacity, size_t *out_length)
{
    const char *k, *text;
    size_t k_length, text_length;
    OraclesLanguage l;
    for (unsigned n = 0; language_own_nth(n, &k, &k_length, &l, &text, &text_length) == 0; n++)
        if (l == ORACLES_LANGUAGE_CHINESE_SIMPLIFIED && k_length == strlen(key) && !memcmp(k, key, k_length))
            return language_text_encode_chinese(game, text, text_length, out, capacity, out_length);
    return -1;
}
