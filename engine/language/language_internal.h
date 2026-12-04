/* What the language's files share: the pack in memory, the texts' sources of a US or a European ROM, the table of
 * exceptions, the rules and the port's own texts.  Not a public interface: the host sees language.h. */
#ifndef ORACLES_LANGUAGE_INTERNAL_H
#define ORACLES_LANGUAGE_INTERNAL_H

#include "guest_tables.h"
#include "language.h"
#include "profile.h"
#include "oracles_text.h"

#define FONT_FIRST 0x10u   /* the first character a text prints; below are the control codes */
#define FONT_GLYPHS (0x100u - FONT_FIRST)
#define GLYPH_FIRST 0x0eu   /* the first character of the game's font (gfx_font), which a pack's glyphs may replace */
#define GLYPHS_MAX (0x100u - GLYPH_FIRST)
#define GLYPH_BYTES 16u
#define LINE_CHARACTERS 16u   /* a text box's line */

typedef struct pack_text {
    uint16_t id;
    uint8_t source;       /* OraclesLanguageSource */
    uint16_t length;      /* its terminator included; 0 for the sources without a text */
    uint32_t at;          /* in the pack's bytes */
} pack_text;

typedef struct pack_graphic {
    uint8_t bank, blocks, mode;
    uint16_t address, length;
    uint32_t at;          /* in the pack's bytes */
} pack_graphic;

struct OraclesLanguagePack {
    OraclesGame game;
    char source[41];
    char image[41];       /* the image whose texts the entries are, by their identifiers */
    char fingerprint[41]; /* the code and the tables it was made with (ORACLES_LANGUAGE_PACK_REVISION, _JA) */
    unsigned count[ORACLES_LANGUAGE_COUNT];
    pack_text *texts[ORACLES_LANGUAGE_COUNT];   /* by increasing identifier; none for English (US) */
    unsigned graphic_count[ORACLES_LANGUAGE_COUNT];
    pack_graphic *graphics[ORACLES_LANGUAGE_COUNT];   /* by increasing source; none for English (US) */
    uint8_t *bytes;
    size_t size, capacity;
    unsigned glyph_count;
    uint8_t characters[GLYPHS_MAX];
    uint8_t bitmaps[GLYPHS_MAX * GLYPH_BYTES];
    uint8_t *wide_font;   /* the glyphs of its characters of two bytes (oracles_language_wide_font_bytes); NULL for another pack, */
    unsigned wide;        /* and their scheme (OraclesTextWide) */
};

#define LANGUAGE_LAST_BANK 0x7fu   /* a language's banks end with it */

/* The image a pack's texts are for: an original US ROM, or a fan game made on one (its compatibility profile binds its
 * text's tables, its font and the first of the banks it leaves empty for a language); or an image whose texts are its
 * own alone, laid out again in their language, a half of it at a time (Oracles Combined: `halves` 2, each half's
 * profile oracles_compat_half's, its banks counted from its start). */
typedef struct language_target {
    OraclesGame game;                    /* the family, whose European ROM the translations come from */
    OraclesRomRevision revision;         /* the image's: an original's US ROM, or the fan game's */
    const OraclesGuestTables *tables;    /* the first half's */
    unsigned first_bank;                 /* the language's index and texts, from it to LANGUAGE_LAST_BANK */
    int original;                        /* an original US ROM: the image may hold the mods' houses, and grows to 2 MiB */
    char sha1[41];
    const char *name;
    const OraclesCompatProfile *profile; /* the first half's */
    unsigned halves;                     /* 1, or 2 for an image of two games */
    OraclesLanguage own;                 /* the language of its own texts: English, or the one an image of two games holds */
} language_target;

/* language_rom.c: the texts' source of an image whose text's tables are `tables`, of the image of a profile (its third
 * base too), of the US ROM of `game`, and of a language of its European ROM; 0 or -1. */
int language_source_tables(const OraclesRom *rom, const OraclesGuestTables *tables, OraclesTextSource *source);
int language_source_profile(const OraclesRom *rom, const OraclesCompatProfile *profile, OraclesTextSource *source);
int language_source_us(const OraclesRom *rom, OraclesGame game, OraclesTextSource *source);
/* Text TX_`id` of a source of `groups` internal groups, decoded into `out` (ORACLES_TEXT_MAX bytes); 0, or -1 when the
 * source has none. */
int language_text_of(const OraclesRom *rom, const OraclesTextSource *source, unsigned groups, unsigned id, uint8_t *out, size_t *length);
/* A set of texts by their bytes, which lie elsewhere (`bytes` + at): `count` slots, a power of two, an empty one of
 * length 0.  The slot of `text`: the one that holds it, or the empty one where it goes. */
typedef struct language_slot { uint32_t at; uint16_t length, id; } language_slot;
language_slot *language_slot_of(language_slot *slots, unsigned count, const uint8_t *bytes, const uint8_t *text, size_t length);
/* The image of a SHA-1 as a language's target; 0, or -1 when the port knows no profile for it that binds its texts. */
int language_target_of(const char *sha1, language_target *target);
int language_source_european(const OraclesRom *rom, OraclesGame game, OraclesLanguage language, OraclesTextSource *source);
/* The texts' source of the Japanese ROM of `game`: its table of groups and its bases are where its getTextAddress has
 * them, without a table of languages; 0 or -1. */
int language_source_japanese(const OraclesRom *rom, OraclesGame game, OraclesTextSource *source);
/* Whether a known image is a Japanese ROM (rom.h's revisions). */
int language_japanese(const OraclesRomInfo *info);
/* The texts' source of the Polish ROM of `game`: its table of groups and its two bases where its getTextAddress reads
 * them, the US format; 0 or -1. */
int language_source_polish(const OraclesRom *rom, OraclesGame game, OraclesTextSource *source);
/* Whether a known image is a Polish ROM (rom.h's revisions). */
int language_polish(const OraclesRomInfo *info);
/* The texts' source of the Brazilian Portuguese ROM of `game`: its getTextAddress checked to be the one Kl3b1nh0's
 * patch writes, its seven bases where it reads them, its table of groups where the US textTableTable points; 0 or -1. */
int language_source_brazilian(const OraclesRom *rom, OraclesGame game, OraclesTextSource *source);
/* Whether a known image is a Brazilian Portuguese ROM (rom.h's revisions). */
int language_brazilian(const OraclesRomInfo *info);
/* The language of a known image that is a Chinese ROM (simplified or traditional); English (US) for any other. */
OraclesLanguage language_chinese(const OraclesRomInfo *info);
/* The texts' source of the Chinese ROM `info` names: its table of groups and its bases where its getTextAddress has
 * them, a character two bytes (wide); 0 or -1. */
int language_source_chinese(const OraclesRom *rom, const OraclesRomInfo *info, OraclesTextSource *source);
/* The physical offset of its glyphs of two bytes, and the SHA-1 of the Japanese ROM its patch applies to; 0 and NULL
 * for another image. */
size_t language_wide_font_chinese(const OraclesRomInfo *info);
const char *language_japanese_of_chinese(const OraclesRomInfo *info);
/* Whether a known image is a Korean ROM (rom.h's revisions). */
int language_korean(const OraclesRomInfo *info);
/* The texts' source of the Korean ROM `info` names: the US tables, its lists numbering its texts in its table of
 * pointers, a character two bytes (wide); 0 or -1.  And the physical offset of its glyphs of two bytes, three banks, 0
 * for another image. */
int language_source_korean(const OraclesRom *rom, const OraclesRomInfo *info, OraclesTextSource *source);
size_t language_wide_font_korean(const OraclesRomInfo *info);
/* A language's index in the European ROM's tables: 0 English (both Englishes), 1 French, 2 German, 3 Italian, 4 Spanish. */
#define EUROPEAN_LANGUAGES 5u
unsigned language_european_index(OraclesLanguage language);
/* The physical offset of character 0 of the US font, of the European font (the Brazilian Portuguese ROM's is the US
 * one's). */
size_t language_font_us(OraclesGame game);
size_t language_font_european(OraclesGame game);
size_t language_font_japanese(OraclesGame game);
size_t language_font_polish(OraclesGame game);

/* The physical offset of the graphics headers' table of the US ROM, of the European ROM, of the Polish ROM (0 for
 * another game). */
size_t language_gfx_headers_us(OraclesGame game);
size_t language_gfx_headers_european(OraclesGame game);
size_t language_gfx_headers_polish(OraclesGame game);
/* The physical offset of the Polish ROM's table of the title's sprites of PRESS START (0 for another game). */
size_t language_press_start_polish(OraclesGame game);
/* The physical offset of the Brazilian Portuguese ROM's table of the title's sprites of START (0 for another game). */
size_t language_press_start_brazilian(OraclesGame game);
/* The physical offsets of the Japanese ROM's graphics headers' table, of its palette headers' table and of its table of
 * the title's sprites (0 for another game). */
size_t language_gfx_headers_japanese(OraclesGame game);
size_t language_palette_headers_japanese(OraclesGame game);
size_t language_title_sprites_japanese(OraclesGame game);
/* The physical offsets of the Japanese ROM's secrets' cipher, of their 64 symbols and of the table of the names of the
 * secrets' list, in bank 2 (0 for another game). */
size_t language_secret_cipher_japanese(OraclesGame game);
size_t language_secret_symbols_japanese(OraclesGame game);
size_t language_secret_names_japanese(OraclesGame game);
/* The physical offset of the Japanese ROM's object graphics headers' table (0 for another game). */
size_t language_object_headers_japanese(OraclesGame game);
/* The physical offset of the US ROM's palette headers' table, the bank of their colours in *colours (0 for another
 * game). */
size_t language_palette_headers_us(OraclesGame game, unsigned *colours);

/* language_pack.c: the tables embedded at configure that a pack of `game` is made from, at most
 * LANGUAGE_FINGERPRINT_TABLES; the fingerprint of the code's `revision`, those `tables` (NUL-terminated) and the text
 * tables and the font `target` binds; and the fingerprint of a pack made now for `target`. */
#define LANGUAGE_FINGERPRINT_TABLES 3u
unsigned language_fingerprint_tables(OraclesGame game, const unsigned char *tables[LANGUAGE_FINGERPRINT_TABLES]);
/* The same for a pack of the Japanese ROM: config/language_exceptions_<game>_ja.tsv and language_own_ja.tsv; of the
 * Polish ROM: config/language_exceptions_<game>_pl.tsv and language_corrections_pl.tsv. */
unsigned language_fingerprint_tables_japanese(OraclesGame game, const unsigned char *tables[LANGUAGE_FINGERPRINT_TABLES]);
unsigned language_fingerprint_tables_polish(OraclesGame game, const unsigned char *tables[LANGUAGE_FINGERPRINT_TABLES]);
/* Of the Brazilian Portuguese ROM: config/language_exceptions_<game>_pt_br.tsv and language_corrections_pt_br.tsv. */
unsigned language_fingerprint_tables_brazilian(OraclesGame game, const unsigned char *tables[LANGUAGE_FINGERPRINT_TABLES]);
/* Of a Chinese ROM: config/language_exceptions_<game>_ja.tsv, config/language_exceptions_<game>_zh.tsv and
 * language_own_zh.tsv. */
unsigned language_fingerprint_tables_chinese(OraclesGame game, const unsigned char *tables[LANGUAGE_FINGERPRINT_TABLES]);
/* Of the Korean ROM: config/language_exceptions_<game>_ko.tsv. */
unsigned language_fingerprint_tables_korean(OraclesGame game, const unsigned char *tables[LANGUAGE_FINGERPRINT_TABLES]);
void language_fingerprint_of(unsigned revision, const unsigned char *const *tables, unsigned count, const language_target *target, char out[41]);
/* The edition of the ROM a pack comes from: its tables and its revision. */
typedef enum language_edition { EDITION_EUROPEAN = 0, EDITION_JAPANESE, EDITION_POLISH, EDITION_BRAZILIAN, EDITION_CHINESE_SIMPLIFIED,
                                 EDITION_CHINESE_TRADITIONAL, EDITION_KOREAN } language_edition;
/* The edition of a known ROM: Japanese, Polish, Brazilian Portuguese, one of the Chinese, Korean, or European for any
 * other. */
language_edition language_edition_of(const OraclesRomInfo *info);
/* The one language a pack of `edition` holds; ORACLES_LANGUAGE_COUNT for the European ROM's five. */
OraclesLanguage language_edition_language(language_edition edition);
void language_fingerprint(const language_target *target, language_edition edition, char out[41]);
/* language_pack.c: an empty pack, from the European ROM `source`, for the texts of the image `image` (a target the port knows, whose
 * fingerprint it takes); an entry appended to a language (in increasing identifiers): a text of `length`
 * bytes, its terminator included, for the sources that have one, none (NULL, 0) for the others; 0 or -1.  A graphic
 * appended to a language (in increasing sources), its bytes copied; 0, or -1 when they do not decompress to its size. */
OraclesLanguagePack *language_pack_new(OraclesGame game, const char *source, const char *image);
int language_pack_add(OraclesLanguagePack *pack, OraclesLanguage language, unsigned id, OraclesLanguageSource source, const uint8_t *text, size_t length);
int language_pack_add_graphic(OraclesLanguagePack *pack, OraclesLanguage language, const OraclesLanguageGraphic *graphic);

/* language_extract.c: the index of the representative of text `index` of internal group `group` of a US source: the
 * first index of its group whose text lies where its own does. */
unsigned language_representative(const OraclesRom *us, const OraclesTextSource *source, unsigned group, unsigned index);

/* ---- Chinese (language_chinese.c) ------------------------------------------------------------------------------ */

struct language_table;

/* The length of the unit of a Chinese text at `at`: a character of two bytes, a control code and its parameter, or a
 * byte. */
size_t language_chinese_unit(const uint8_t *text, size_t length, size_t at);
/* The tile columns of a Chinese text's longest line, as the guest draws it: two characters in three columns when the
 * second follows the first in its line, of the same attribute (no \col between them), a character alone in two; a
 * one-byte character, a symbol or a choice's cursor in one, a name in five, a number in two (one with `one_digit`). */
unsigned language_chinese_longest_line(const uint8_t *text, size_t length, int one_digit);
/* Whether a Chinese text stands for the US text `us`: the US text's commands, as Japanese compares them
 * (language_same_commands), its sounds aside, its lines within the box (sixteen columns); `how`: a number one column
 * (LANGUAGE_CHINESE_ONE_DIGIT), and for a text a rule adapted (LANGUAGE_CHINESE_ADAPTED) no line empty at its end. */
#define LANGUAGE_CHINESE_ONE_DIGIT 1u
#define LANGUAGE_CHINESE_ADAPTED 2u
int language_chinese_holds(const uint8_t *us, size_t us_length, const uint8_t *text, size_t length, unsigned how);
/* Every US text's entry in the Chinese language of the ROM `zh` (`info` its identity), aligned by the Chinese table
 * `chinese` and, for the texts it does not name, as Japanese is by the Japanese `table`, its glyphs of two bytes and its
 * one-byte glyphs (language_chinese.c says which) added to the pack; 0, or -1 with the reason. */
int language_chinese_extract(OraclesLanguagePack *pack, const struct language_table *table, const struct language_table *chinese, const OraclesRom *zh,
                             const OraclesRomInfo *info, const OraclesRom *us, char *error, size_t capacity);

/* ---- the graphics that carry text (language_gfx.c) ------------------------------------------------------------- */

#define GFX_HEADERS 0xbbu   /* gfxHeaderTable's headers, in both games and both regions */

/* Decompresses `size` bytes in `mode` (ROM_DATA_FORMATS, section 9.1) from the physical offset `at`, reading on
 * across banks as the game does; the bytes read in *consumed.  0, or -1 when the data leaves the image or refers to a
 * byte before its start.  With `out` NULL, the bytes read alone, a reference before the start allowed (the game copies
 * its buffer's earlier bytes). */
int language_gfx_decompress(const uint8_t *rom, size_t rom_size, size_t at, unsigned mode, uint8_t *out, size_t size, size_t *consumed);
/* Compresses `size` bytes (a multiple of 16, 2048 at most) in the mode that makes them shortest; the length written to
 * `out` (`capacity` at least `size`: raw, mode 0, is never longer), its mode in *mode; 0 on failure. */
size_t language_gfx_compress(const uint8_t *data, size_t size, uint8_t *out, size_t capacity, unsigned *mode);
/* The graphics of every language of the European ROM that differ from the US ones, added to the pack; 0 or -1. */
int language_gfx_extract(OraclesLanguagePack *pack, const OraclesRom *eu, const OraclesRom *us, char *error, size_t capacity);
/* The graphics of the screens the Polish ROM translates that differ from the US ones, added to the pack in Polish; 0
 * or -1. */
int language_gfx_extract_polish(OraclesLanguagePack *pack, const OraclesRom *pl, const OraclesRom *us, char *error, size_t capacity);
/* The graphics of the screens the Brazilian Portuguese ROM translates that differ from the US ones, its title's sprites of
 * START with them, added to the pack in Brazilian Portuguese; 0 or -1. */
int language_gfx_extract_brazilian(OraclesLanguagePack *pack, const OraclesRom *pt, const OraclesRom *us, char *error, size_t capacity);
/* The graphics of the screens the Japanese ROM draws in Japanese that differ from the US ones, its title's colours and
 * sprites with them, added to the pack in Japanese; 0 or -1. */
int language_gfx_extract_japanese(OraclesLanguagePack *pack, const OraclesRom *jp, const OraclesRom *us, char *error, size_t capacity);
/* The same for the Chinese ROM of `language` (simplified or traditional), read as the Japanese ROM it is made from, its
 * name and secret entries aside; and for the Korean ROM, its credits' screen, its title's and that screen's colours,
 * the kanji it redraws and its secrets' names with them. */
int language_gfx_extract_chinese(OraclesLanguagePack *pack, const OraclesRom *zh, const OraclesRom *us, OraclesLanguage language, char *error,
                                 size_t capacity);
int language_gfx_extract_korean(OraclesLanguagePack *pack, const OraclesRom *ko, const OraclesRom *us, char *error, size_t capacity);
/* A language's graphics written into the 2 MiB image and its US headers repointed to them; 0, or -1 with the reason. */
int language_gfx_compose(const OraclesLanguagePack *pack, OraclesLanguage language, uint8_t *image, size_t size, OraclesLanguageReport *report,
                         char *error, size_t capacity);

/* ---- the Japanese name entry in kana (language_kana.c) ------------------------------------------------------ */

#define LANGUAGE_KANA_SITES 9u        /* the places of the US code that point to the routines */
#define LANGUAGE_KANA_BLOCKS 8u       /* the Japanese ROM's bytes copied */
#define LANGUAGE_KANA_TAIL_MAX 0x100u
#define LANGUAGE_KANA_RELOCATIONS 6u

typedef struct language_kana {
    uint8_t tail[LANGUAGE_KANA_TAIL_MAX];                /* the routines, for the free tail of bank 2 */
    size_t length;
    unsigned site[LANGUAGE_KANA_SITES], site_bytes[LANGUAGE_KANA_SITES];   /* each site's CPU address and size */
    uint8_t written[LANGUAGE_KANA_SITES][3];             /* and its bytes */
    unsigned block_jp[LANGUAGE_KANA_BLOCKS], block_at[LANGUAGE_KANA_BLOCKS], block_bytes[LANGUAGE_KANA_BLOCKS];   /* each block's Japanese
                                                                                                                 address, its tail's, its size */
    unsigned relocated[LANGUAGE_KANA_RELOCATIONS], relocations;   /* the offsets in the tail of the addresses set to the US routines' */
} language_kana;

/* The routines of the name entry in kana for the tail at `tail` (bank 2): the Japanese ROM's blocks, as their SHA-1
 * names them, the addresses of the Japanese routines they call set to the US ones, joined by the port's bytes, the US
 * code's `ld a,(wFileSelect.textInputMode)` and the US bytes of the sites the routines do again in a secret's entry;
 * the sites' new bytes.  0, or -1 when a block is not the Japanese ROM's. */
int language_kana_make(OraclesGame game, const OraclesRom *jp, const OraclesRom *us, unsigned tail, language_kana *out);
/* The sites written into `code`, a copy of the `size` bytes of US code from CPU address `address` of bank 2; 0, or -1
 * when a site is outside. */
int language_kana_patch(const language_kana *kana, unsigned address, uint8_t *code, size_t size);

/* ---- the rules (language_rules.c) ----------------------------------------------------------------------------- */

typedef enum language_rule {
    RULE_LEAD,              /* the text's leading \pos and \sfx become the US text's */
    RULE_END_AT_POS,        /* the text ends at its first \pos past its start */
    RULE_US_CALL,           /* each \call calls the US text's text */
    RULE_SHOP_PRICE,        /* the price becomes \num1, the choice the US text's \jump */
    RULE_JOIN_NEXT,         /* the text runs on into the next identifier's */
    RULE_NUMBER_AS_MORE,    /* \num1 becomes the language's "more", the lines fitted again */
    RULE_OPTION_NUMBERS,    /* a choice that is a number takes the US text's number */
    RULE_UNSHOWN_NUMBER,    /* as it is: the US code's number is not printed */
    RULE_SYMBOLS,           /* as it is: its \sym, which print a glyph, are not the US text's */
    RULE_ONE_DIGIT,         /* as it is: its \num1, a number the US code never sets past 9, one cell where the measure counts two */
    RULE_US_JUMP,           /* each \jump goes on with the US text's text */
    RULE_COUNT
} language_rule;

/* A rule's name in the table ("lead", "end-at-pos"...); and the rule of a name, 0 or -1. */
const char *language_rule_name(language_rule rule);
int language_rule_parse(const char *name, size_t length, language_rule *rule);
/* The European text `text` of a US text `us` adapted by `rule` into `out`, its terminator included; `next` is the
 * European text of the next identifier (join-next), NULL when there is none.  0, or -1 when the rule does not apply. */
int language_rule_apply(language_rule rule, OraclesLanguage language, const uint8_t *us, size_t us_length, const uint8_t *text, size_t length,
                        const uint8_t *next, size_t next_length, uint8_t *out, size_t capacity, size_t *out_length);
/* Whether an adapted text holds: the US text's commands as the US engine acts on them (the \pos past a text's start
 * does nothing there, and the rule may leave out a \num or a \sym), no line over LINE_CHARACTERS, no line break right
 * before its end.  language_rule_check for a European language; language_rule_holds for any, Japanese and Korean
 * leaving out the commands that only draw or pace the text (language_same_commands). */
int language_rule_check(language_rule rule, const uint8_t *us, size_t us_length, const uint8_t *text, size_t length);
int language_rule_holds(language_rule rule, OraclesLanguage language, const uint8_t *us, size_t us_length, const uint8_t *text, size_t length);
/* Whether a text of `language` gives the text engine the US text's commands: oracles_text_same_commands; for Japanese,
 * without the \sym, which only draw a glyph (its kanji, and the icons, which it orders otherwise in a line), and the
 * text's speed, which the Japanese texts set where the US ones do not; for Korean, made from the Japanese, the same,
 * its characters of two bytes kept whole. */
int language_same_commands(OraclesLanguage language, const uint8_t *us, size_t us_length, const uint8_t *text, size_t length);
/* Whether a text's lines fit: none over LINE_CHARACTERS, none empty at its end; a text of `language`, its characters of
 * two bytes a cell each. */
int language_text_fits(const uint8_t *text, size_t length);
int language_text_fits_in(OraclesLanguage language, const uint8_t *text, size_t length);
/* The corrections of config/language_corrections.tsv for `game`, embedded at configure, their words encoded; NULL with
 * the reason when a row is not one.  The Polish ones, config/language_corrections_pl.tsv, name Polish alone; the
 * Brazilian Portuguese ones, config/language_corrections_pt_br.tsv, Brazilian Portuguese alone. */
typedef struct language_corrections language_corrections;
language_corrections *language_corrections_load(OraclesGame game, char *error, size_t capacity);
language_corrections *language_corrections_load_polish(OraclesGame game, char *error, size_t capacity);
language_corrections *language_corrections_load_brazilian(OraclesGame game, char *error, size_t capacity);
/* The same from a table's text, the Polish table's (`polish`) or the European languages' (the tests'); and from a fan
 * translation's table, whose rows name `language` alone. */
language_corrections *language_corrections_parse(const char *text, int polish, OraclesGame game, char *error, size_t capacity);
language_corrections *language_corrections_parse_in(const char *text, OraclesLanguage language, OraclesGame game, char *error, size_t capacity);
void language_corrections_free(language_corrections *corrections);
/* The corrections for text `id` in `language`, made in `text` (`*length` bytes of `capacity`): 1 when one applied, 0
 * when none, -1 when the text would not fit `capacity`. */
int language_correct(language_corrections *corrections, OraclesLanguage language, unsigned id, uint8_t *text, size_t *length, size_t capacity);
/* What the corrections did, for the tests: their rows (the game's), the (text, language) row n names, those it replaced
 * words in, and the corrected texts that did not hold (language_corrections_refuse), served uncorrected. */
unsigned language_corrections_count(const language_corrections *corrections);
unsigned language_corrections_named(const language_corrections *corrections, unsigned n);
unsigned language_corrections_applied(const language_corrections *corrections, unsigned n);
unsigned language_corrections_refused(const language_corrections *corrections);
void language_corrections_refuse(language_corrections *corrections);
/* oracles_language_pack_extract with the corrections given, which keep the count of what they did. */
OraclesLanguagePack *language_pack_extract_with(const uint8_t *european, size_t european_size, const uint8_t *us, size_t us_size,
                                                language_corrections *corrections, char *error, size_t capacity);

/* ---- the table of exceptions (language_table.c) --------------------------------------------------------------- */

typedef struct language_exception {
    OraclesLanguageSource source;   /* MOVED, ADAPTED, OWN or KEPT */
    unsigned id;                    /* MOVED: the European text's identifier */
    language_rule rule;             /* ADAPTED */
    char key[32];                   /* OWN: the key of config/language_own.tsv */
} language_exception;

typedef struct language_table language_table;

/* The table of `game`, config/language_exceptions_<game>.tsv embedded at configure; NULL with the reason when a row
 * is not one, names another language than the European ROM's, or names a text and a language twice.  The Japanese one,
 * config/language_exceptions_<game>_ja.tsv, names Japanese alone, its moved texts by jp:TX_GGII; the Polish one,
 * config/language_exceptions_<game>_pl.tsv, Polish alone, by pl:TX_GGII; the Brazilian Portuguese one,
 * config/language_exceptions_<game>_pt_br.tsv, Brazilian Portuguese alone, by pt-br:TX_GGII; the Korean one,
 * config/language_exceptions_<game>_ko.tsv, Korean alone, by ko:TX_GGII. */
language_table *language_table_load(OraclesGame game, char *error, size_t capacity);
language_table *language_table_load_japanese(OraclesGame game, char *error, size_t capacity);
language_table *language_table_load_polish(OraclesGame game, char *error, size_t capacity);
language_table *language_table_load_brazilian(OraclesGame game, char *error, size_t capacity);
language_table *language_table_load_korean(OraclesGame game, char *error, size_t capacity);
/* The Chinese one, config/language_exceptions_<game>_zh.tsv, which pins the game's simplified Chinese ROM: both
 * Chinese, by zh:TX_GGII; what it names comes before the Japanese table's.  Its rules add no words to the Chinese text
 * (lead, one-digit, us-jump, us-call): language_table_chinese_rules, 0, or -1 with the row that names another. */
language_table *language_table_load_chinese(OraclesGame game, char *error, size_t capacity);
int language_table_chinese_rules(const language_table *table, char *error, size_t capacity);
/* The same from a table's text (the tests'). */
language_table *language_table_parse(const char *text, char *error, size_t capacity);
void language_table_free(language_table *table);
/* The SHA-1 of the European, Japanese or Polish ROM the table was measured on. */
const char *language_table_rom(const language_table *table);
/* The exception for TX_`id` in `language`: 1 with it, 0 when the table names none. */
int language_table_find(const language_table *table, OraclesLanguage language, unsigned id, language_exception *exception);
/* The number of (text, language) the table names, by source: counts[ORACLES_LANGUAGE_SOURCE_COUNT]. */
void language_table_tally(const language_table *table, unsigned counts[ORACLES_LANGUAGE_SOURCE_COUNT]);

/* ---- the layout of the compact text (language_wrap.c) -------------------------------------------------------- */

/* A layout of `width` pixels a line in `font` (from 1 to ORACLES_TEXT_LINE_TILES cells) for the texts of `language`;
 * NULL out of that range or of memory. */
typedef struct language_wrap language_wrap;
language_wrap *language_wrap_new(const OraclesTextFont *font, unsigned width, OraclesLanguage language);
void language_wrap_free(language_wrap *wrap);
/* The words a language's text writes with a hyphen inside a line, learned from it: a word broken by a hyphen at a line's
 * end is joined with it when it is one of them.  In a language whose hyphens at a line's end are its compounds' (English,
 * French, Spanish), the words it writes whole too: a word broken by a hyphen at a line's end is joined without it when
 * the language writes it whole, or neither of its parts alone, the others keeping theirs; German and Italian break their
 * words by syllables, and join them without it. */
void language_wrap_learn(language_wrap *wrap, const uint8_t *text, size_t length);
typedef enum language_wrap_result {
    WRAP_SAME,     /* nothing to lay out again: a single box, or every page kept as it is */
    WRAP_DONE,     /* laid out again, into `out` */
    WRAP_FAILED    /* laid out again, it did not hold: the text keeps its layout */
} language_wrap_result;
/* A decoded text laid out again into `out` (`capacity` bytes, ORACLES_TEXT_MAX at least), its terminator included. */
language_wrap_result language_wrap_text(const language_wrap *wrap, const uint8_t *text, size_t length, uint8_t *out, size_t capacity, size_t *out_length);
/* The same, the pages it laid out again in `out` from page_from[i] to page_to[i] - 1, *pages of them (`page_capacity` at
 * most kept, all counted): the pages of a text WRAP_DONE gives that are not kept as they are. */
language_wrap_result language_wrap_text_pages(const language_wrap *wrap, const uint8_t *text, size_t length, uint8_t *out, size_t capacity, size_t *out_length,
                                              size_t *page_from, size_t *page_to, unsigned page_capacity, unsigned *pages);
/* Whether every line of a text fits the layout's width, measured as the compact text draws it, a name and a number at
 * their widest, from either attribute a box opens with. */
int language_wrap_fits(const language_wrap *wrap, const uint8_t *text, size_t length);
/* The boxes a text shows, two lines a box, a \stop or \heartpiece opening the next; up to its first \jump or cmd8. */
unsigned language_text_boxes(const uint8_t *text, size_t length);
/* The texts of its group a text calls or jumps to within a line, by their index, at most `capacity`: those go on a
 * line the text started, and keep their layout. */
unsigned language_text_inline_targets(const uint8_t *text, size_t length, uint8_t *targets, unsigned capacity);
/* The texts the compact text leaves as the game lays them out, config/vwf_keep_<game>.tsv embedded at configure, of
 * the image of `revision`: an original's (ages, seasons) or a fan game's (moonrise, kinomi, temple); the table's text,
 * empty for another, and the table read; NULL with the reason when a row is not one. */
typedef struct language_keep language_keep;
const char *language_keep_table(OraclesRomRevision revision);
language_keep *language_keep_load(OraclesRomRevision revision, char *error, size_t capacity);
/* The table of the half of `family` of an image of two games, its game's: Oracles Combined's halves are Ages' and
 * Seasons' texts, under their identifiers; the image's own for any other. */
const char *language_keep_table_half(OraclesRomRevision revision, OraclesGame family);
language_keep *language_keep_parse(const char *table, char *error, size_t capacity);
int language_keep_has(const language_keep *keep, OraclesLanguage language, unsigned id);
void language_keep_free(language_keep *keep);

/* ---- the port's own texts (language_own.c) -------------------------------------------------------------------- */

/* A text written in config/language_own.tsv's syntax (UTF-8 characters of the font, \n, \stop, \col(N), \\, \xNN)
 * encoded as the game reads it, its terminator added; 0, or -1 for a character or an escape the font has not.
 * language_text_encode in the US font with the European glyphs; language_text_encode_in in the font of `language`: for
 * Japanese, the Japanese font's (kana, full-width letters, digits and marks; an ASCII character is its full-width
 * one, a lower-case letter none) and the kanji of the game's kanji font, which a text prints by a \sym ($06); for
 * Polish, ASCII and the nine Polish letters of the Polish ROM's font, from $80; none for Chinese, whose glyphs are its
 * game's: language_text_encode_chinese, in the Chinese translation's fonts of `game` (the characters of
 * language_chinese_character, two bytes each; the translation's one-byte marks, the space, ! , . ? : ( ) -, 「 」 、 “ ”
 * and ～, and the digits, as ASCII or at full width; … as its three middle dots). */
int language_text_encode(const char *text, size_t length, uint8_t *out, size_t capacity, size_t *out_length);
int language_text_encode_in(OraclesLanguage language, const char *text, size_t length, uint8_t *out, size_t capacity, size_t *out_length);
int language_text_encode_chinese(OraclesGame game, const char *text, size_t length, uint8_t *out, size_t capacity, size_t *out_length);
/* The n-th Chinese character our texts write in `game`: its simplified and traditional code points and its glyph
 * (oracles_text_wide_glyph), which draws the one in the simplified ROM and the other in the traditional ROM; 0, or -1
 * past the last. */
int language_chinese_character(OraclesGame game, unsigned n, unsigned *simplified, unsigned *traditional, unsigned *glyph);
/* Our text `key` in `language`, encoded; 0, or -1 when there is none or it cannot be encoded.  The Chinese one in the
 * fonts of `game`. */
int language_own_text(const char *key, OraclesLanguage language, uint8_t *out, size_t capacity, size_t *out_length);
int language_own_text_chinese(const char *key, OraclesGame game, uint8_t *out, size_t capacity, size_t *out_length);
/* The n-th row of config/language_own.tsv, then of config/language_own_ja.tsv, then of config/language_own_zh.tsv:
 * its key, language and text (not terminated); 0, or -1 past the last. */
int language_own_nth(unsigned n, const char **key, size_t *key_length, OraclesLanguage *language, const char **text, size_t *text_length);
/* Whether every row of a table of the port's own texts (`kind`: language_own.tsv's, language_own_ja.tsv's or
 * language_own_zh.tsv's) names the language of that table: one of the European ROM's, Japanese, or zh-cn; and the same
 * of the three tables embedded, which an extraction requires.  0, or -1 with the row that names another. */
#define OWN_TABLE_EUROPEAN 0
#define OWN_TABLE_JAPANESE 1
#define OWN_TABLE_CHINESE 2
int language_own_table_check(const char *table, int kind, char *error, size_t capacity);
int language_own_check(char *error, size_t capacity);

#endif
