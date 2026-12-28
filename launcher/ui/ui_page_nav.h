/* Cartridge and Display, without
 * SDL: their rows, what the keys and the pointer do there, and their texts.
 *
 * Cartridge, per game: ROM (Choose ROM opens the system's file dialog; a ROM
 * that allows only Faithful, with Enhanced chosen in Display, says so under
 * its status), Save, Play.  Save has two actions, which left and right move
 * between: Open folder (Android: Export save…, the document picker for a
 * copy of the save, greyed without one) and Import save…, greyed without a
 * usable ROM and from a game, which opens the system's file dialog for a
 * save, then a confirmation over the page, Replace or Cancel (Import or
 * Cancel while the game has no save yet; left and right, OK; Back cancels): the import's success or its refusal stays as the row's
 * status until the page is left, in place of the note an Oracle's row has on
 * the European ROM.  A fan game made as a patch
 * (Gifts of Kinomi, Moonrise Regalia, Temple of Seasons) has a Base ROM row in place of ROM,
 * its Oracle's ROM that the Oracle's page shows too, then a Patch row (Choose
 * patch), its folder and the image the two make.  An Oracle whose ROM is the
 * original has two more rows after Save: Editions, the link to Cartridge ›
 * Editions (OK and right open it, Back returns on it), its sources recognized
 * summed up beside it ("European, Japanese", "None"), and Language: English
 * (US), the US ROM's own, the five languages of the European ROM written in
 * their own, then 日本語, Polski, Brazilian Portuguese's, 简体中文, 繁體中文 and 한국어,
 * each always shown, greyed while its source is missing; left, right
 * and OK change it, stopping on a greyed one, which is shown with its reason
 * and not kept (as Filter's), with English (US) alone too.
 * Cartridge › Editions has the sources' rows: European ROM, Japanese ROM,
 * then a row named by each translation's language, its ROM or patch: Polish
 * (Kaxus's fan translation: the patched ROM, its .bps or its zip), Brazilian
 * Portuguese (Kl3b1nh0's fan translation 1.0: the patched ROM, its .ips or
 * E4T's zip), Simplified and Traditional Chinese (the fan translation by
 * 啪嗒啪嗒, 小笨笨 and 怕淋: the patched ROM, or its .bps, which applies to the
 * Japanese ROM above) and Korean (Herrero and team's fan translation: the
 * patched ROM or its .ips), each Choose…, or
 * Change… and Remove, which left and right move between, a file that is not
 * the game's saying so.  Removing a source, or choosing another file, sets a
 * language it gave back to English (US), and so does removing the Japanese
 * ROM a Chinese patch applies to.  With nav->fan_languages on, a
 * fan game has the Language row after Save, its languages those of the
 * European ROM of its Oracle's page, shown with its Oracle's original ROM,
 * greyed while that European ROM is missing.
 * Up and down move through the rows and wrap; OK
 * activates the row; Back returns to the home screen, on Cartridge.  The
 * item hotkeys' mode is set in Controls and kept in settings.txt.
 *
 * Display, for every game: the profile (Faithful or
 * Enhanced), the quality (Low to Max: the view, the core and the neighbour
 * workers set at once; Custom when they make none, which is shown and never
 * chosen; dimmed and inert in Faithful and from a game), the window (the profile's surface at 2x, 3x, 4x, or fullscreen
 * at the largest whole scale of the display), the view, the HUD (the status bar as the game draws it, its colour
 * across the whole view, laid out on it, hearts left and items right, or Floating, no bar, its parts over the world in
 * panels whose colors Panels chooses under it; dimmed and inert in Faithful), Text (the link to Display › Text, ui_page_text.h, its
 * settings summed up beside it, "Compact · Wide · Normal"), Picture (the link to Display › Picture, its settings summed
 * up beside it, "Sharp · No margin · Color off"), then Advanced
 * under the diagram (4:3: beside it, in the header), which opens Display's Advanced rows in place of those:
 * the core, continuous transitions (on by default, dimmed in Faithful), vsync, the neighbour workers, the camera (Pixel,
 * Smooth: the sub-pixel camera; dimmed and inert in Faithful; the platform's default shown until one is chosen).
 * Display › Picture, which Picture opens in their place, the diagram kept: the scaling (Sharp, the whole scales; Fill,
 * the whole screen in the image's proportions, in fullscreen only), the filter (below), the screen margin (Off, Auto, Small, Large: the band
 * of the screen the picture keeps to), color correction, the three in either profile, then Far size where it changes
 * something and Menus & scenes (below).  Left and right change the option of the row, OK takes its
 * next one (Quality stops at Low and at Max; from Custom, right takes Low and
 * left Max); on Advanced, OK and right open it, on Core, or from a game on
 * Vsync; on Picture, on Scaling; on Text, OK and right open Display › Text, on its Text row.  Where
 * every window comes to one size (a 640x480 screen, a
 * platform always fullscreen), the Window row is dimmed and changes no
 * more, and says so; it keeps the highlight.  The choices apply at the
 * next Play; Back returns from the Advanced rows to Advanced, from the Picture
 * rows to Picture, from the Text rows to Text, from Display to Display in the menu.  From a game a row acts
 * at once or not at all: the profile, the quality, the view, the core, the
 * transitions, the workers, the text, the text box and the far size, which the
 * game keeps, are dimmed and inert, "Change it from the home screen."; the
 * window, color correction, the HUD, Vsync, the scaling, the camera, the screen
 * margin, the menus and the text size apply at once there, the text speed when
 * the game resumes. */
#ifndef ORACLES_UI_PAGE_NAV_H
#define ORACLES_UI_PAGE_NAV_H

#include "ui_home_nav.h"

/* The rows in the page's order; a game that is not a patch has no Patch row, and only an Oracle whose ROM is the
 * original has the European ROM and Language rows. */
typedef enum OraclesGameRow {
    ORACLES_ROW_ROM,             /* a fan game's: its base ROM; Oracles Combined's: Ages' European ROM */
    ORACLES_ROW_JOINED,          /* Oracles Combined's: Seasons' European ROM */
    ORACLES_ROW_PATCH,
    ORACLES_ROW_SAVE,
    ORACLES_ROW_EDITIONS,        /* the link to Cartridge › Editions */
    ORACLES_ROW_EU_ROM,          /* Cartridge › Editions' rows */
    ORACLES_ROW_JP_ROM,
    ORACLES_ROW_PL_ROM,
    ORACLES_ROW_PT_BR_ROM,
    ORACLES_ROW_ZH_CN_ROM,
    ORACLES_ROW_ZH_TW_ROM,
    ORACLES_ROW_KO_ROM,
    ORACLES_ROW_LANGUAGE,
    ORACLES_ROW_ADVANCE_SHOP,    /* Ages', Seasons' and Oracles Combined's, on their recognized ROM or image */
    ORACLES_ROW_PLAY,
    ORACLES_GAME_ROWS
} OraclesGameRow;

/* The colour of a status line. */
typedef enum OraclesTone {
    ORACLES_TONE_OK,
    ORACLES_TONE_WARN,
    ORACLES_TONE_ERROR,
    ORACLES_TONE_NONE
} OraclesTone;
/* The worst of `count` tones: ERROR over WARN over the others, which come back as NONE. */
OraclesTone oracles_page_worst_tone(const OraclesTone *tones, unsigned count);
/* A status dot's colour, 0xRRGGBB: green, orange, red, grey; the alert icon's, its tone's (NONE for none). */
uint32_t oracles_page_tone_rgb(OraclesTone tone);
OraclesTone oracles_page_alert_tone(OraclesHomeAlert alert);

/* The game of the page (the right half must show a game, not the list of fan games). */
OraclesHomeGame *oracles_page_game(OraclesHomeNav *nav);
const OraclesHomeGame *oracles_page_game_const(const OraclesHomeNav *nav);

/* The profiles a ROM allows: all for an original, Faithful for an unrecognised one, none otherwise. */
int oracles_page_profile_allowed(const OraclesHomeGame *game, OraclesProfile profile);
/* The profile the game starts in: the one chosen in Display when its ROM allows it, else the first allowed; -1
 * without a usable ROM. */
int oracles_page_profile(const OraclesHomeGame *game, OraclesProfile chosen);

/* The page's texts. */
const char *oracles_page_rom_file(const OraclesHomeGame *game);         /* "None" without a ROM */
void oracles_page_rom_status(const OraclesHomeGame *game, char *out, size_t capacity, OraclesTone *tone);
/* A fan game's: its patch's file ("None" without one) and status, and the line on the image the two files make (an image
 * not recognized names the version that is, "Not Moonrise Regalia 1.0.6: Faithful only"). */
const char *oracles_page_patch_file(const OraclesHomeGame *game);
void oracles_page_patch_status(const OraclesHomeGame *game, char *out, size_t capacity, OraclesTone *tone);
void oracles_page_image_status(const OraclesHomeGame *game, char *out, size_t capacity, OraclesTone *tone);
/* The lines under the image's (none but a fan game made on the two European ROMs joined): that its language comes
 * with the patch, shorter in 4:3. Returns how many. */
#define ORACLES_PAGE_IMAGE_NOTES 1
unsigned oracles_page_image_notes(const OraclesHomeGame *game, int four_three, char out[ORACLES_PAGE_IMAGE_NOTES][ORACLES_HOME_TEXT_LENGTH]);
/* The language of the image a fan game made on the two European ROMs joined plays, its patch's, in its own name as the
 * Language rows write it, an older release's too; NULL in English or without an image. */
const char *oracles_page_image_language(const OraclesHomeGame *game);
/* Oracles Combined's rows, Ages' European ROM (`half` 0) and Seasons' (1): the file ("None" without one); its status,
 * in 4:3 where a recognized one is set too; and, recognized, where it is set ("Set in Oracle of Ages’s Cartridge"), the
 * row then read-only, else empty, the row's Choose… picking one. */
const char *oracles_page_joined_label(int half);   /* "Ages ROM (EU)" */
const char *oracles_page_joined_file(const OraclesHomeGame *game, int half);
void oracles_page_joined_status(const OraclesHomeGame *game, int half, int four_three, char *out, size_t capacity, OraclesTone *tone);
const char *oracles_page_joined_from(const OraclesHomeGame *game, int half);
int oracles_page_joined_set(const OraclesHomeGame *game, int half);
/* Under the status: that the ROM plays in Faithful, when Enhanced is chosen and the ROM does not allow it; else empty. */
const char *oracles_page_rom_note(const OraclesHomeNav *nav);
/* Under it: that the ROM plays without the item hotkeys Controls has on, when a session found they could not attach
 * to it; else empty. */
const char *oracles_page_rom_hotkeys_note(const OraclesHomeNav *nav);
/* A folder as the page shows it: on Android, a folder on the shared storage from its Android/data, as a computer sees
 * it over USB ("Android/data/org.theoraclesproject/files/roms"), and a folder of the application's private files
 * (/data/data/<id>/files/NAME), out of the player's reach, named "App storage › NAME"; any other folder, and every
 * folder elsewhere, by its path. */
void oracles_page_folder(int android, const char *folder, char *out, size_t capacity);
const char *oracles_page_save_file(const OraclesHomeGame *game);        /* "No save yet" without one */
void oracles_page_save_line(const OraclesHomeGame *game, char *out, size_t capacity);
/* The Save row's actions, 0 "Open folder" (Android: "Export save…") and 1 "Import save…", and whether each acts. */
#define ORACLES_PAGE_SAVE_ACTIONS 2
const char *oracles_page_save_action(const OraclesHomeNav *nav, int action);
int oracles_page_save_action_live(const OraclesHomeNav *nav, int action);
/* The note under the row's line, an Oracle's, the shorter one in 4:3: that the save works with the European ROM in
 * other emulators, beginning on Android with the export; on Android with Import save… highlighted, that it takes a save
 * from elsewhere, the European ROM's too; from a game, on Import, why it is greyed; empty for a fan game and while the
 * row shows a status. */
const char *oracles_page_save_note(const OraclesHomeNav *nav, int four_three);
/* The status an import or an export left (nav->save_flow), its tone and its second line; NULL while there is none. */
const char *oracles_page_save_status(const OraclesHomeNav *nav, OraclesTone *tone, const char **second);
/* What an import moved to Backups (save_transfer.h): the save it replaced, its savestate, and the game with mods' save,
 * savestate and mods' storage. */
enum {
    ORACLES_PAGE_KEPT_SAVE = 1u,
    ORACLES_PAGE_KEPT_STATE = 2u,
    ORACLES_PAGE_KEPT_MODS_SAVE = 4u,
    ORACLES_PAGE_KEPT_MODS_STATE = 8u,
    ORACLES_PAGE_KEPT_MODS_STORE = 16u
};
/* The status of an import done, on two lines of ORACLES_HOME_TEXT_LENGTH bytes that each hold in the row's room at
 * 640x480: that it is imported, and its language set to English (`english`); then what went to Backups, each file `kept`
 * names (ORACLES_PAGE_KEPT_*) said as it is, singular or plural, the game with mods' set as "with mods too" when it
 * matches the save's, and where when only the save and its savestate went: `place` 0 beside the ROM, 1 beside a fan
 * game's patch, ORACLES_PAGE_SAVES_FOLDER in Settings' Saves folder; `second` empty when nothing went. */
#define ORACLES_PAGE_SAVES_FOLDER 2
void oracles_page_import_done(unsigned kept, int place, int english, char *first, char *second);
const char *oracles_page_play_note(const OraclesHomeNav *nav);          /* shown beside Play; empty mostly */

/* The Editions row and Cartridge › Editions: an Oracle's (not a fan game's), with its original US ROM.  The Language row:
 * that Oracle's, or a fan game's while nav->fan_languages is on. */
int oracles_page_eu_shown(const OraclesHomeGame *game);
int oracles_page_language_shown(const OraclesHomeNav *nav, const OraclesHomeGame *game);
/* The languages, each named in its own language, by index (oracles_settings_language_names' order): English (US), the
 * US ROM's, then English (EU), French, German, Italian and Spanish, the European ROM's, then 日本語, the Japanese ROM's,
 * Polski, Kaxus's fan translation, Brazilian Portuguese's short name, Kl3b1nh0's, 简体中文 and 繁體中文, the Chinese
 * fan translation's, and 한국어, Herrero and team's.  English (US) is always there; the European ones with the European ROM
 * recognized (a fan game's: its Oracle's, with its Oracle's original ROM); 日本語 and the fan translations with their
 * source recognized, the Chinese patch's with the Japanese ROM too, never a fan game's. */
#define ORACLES_PAGE_LANGUAGES 12
#define ORACLES_PAGE_EUROPEAN_LANGUAGES 6
#define ORACLES_PAGE_JAPANESE 6
#define ORACLES_PAGE_POLISH 7
#define ORACLES_PAGE_PORTUGUESE_BR 8
#define ORACLES_PAGE_CHINESE_SIMPLIFIED 9
#define ORACLES_PAGE_CHINESE_TRADITIONAL 10
#define ORACLES_PAGE_KOREAN 11
extern const char *const oracles_page_language_names[ORACLES_PAGE_LANGUAGES];
int oracles_page_language_available(const OraclesHomeGame *game, int language);
/* How many languages the game has, their sources there. */
int oracles_page_languages_available(const OraclesHomeGame *game);
/* The languages the row lists: an Oracle's twelve, a fan game's six. */
int oracles_page_language_count(const OraclesHomeGame *game);
/* The row shows the language: every one of an Oracle's, greyed while its source is missing; a fan game's English (US),
 * and its European ones on its Oracle's original ROM, greyed while its Oracle's European ROM is missing.  The ones shown, in order, into `out`; returns how many. */
int oracles_page_language_visible(const OraclesHomeGame *game, int language);
int oracles_page_languages_shown(const OraclesHomeGame *game, int out[ORACLES_PAGE_LANGUAGES]);
/* The row is dimmed while it lists English (US) alone; listing more, greyed ones included, it is not. */
int oracles_page_language_dimmed(const OraclesHomeGame *game);
/* The language the row shows with the focus: one whose source is missing while left and right stop on it
 * (nav->language_shown), else the language the game plays in. */
int oracles_page_language_focus(const OraclesHomeNav *nav, const OraclesHomeGame *game);
/* Why a language is greyed, in place of the row's note: "Needs your European ROM: Cartridge › Editions." (a fan game's:
 * "Needs your European ROM of Oracle of Ages: its Cartridge › Editions."), "Needs your Japanese ROM: Cartridge ›
 * Editions.", "Needs your Polish ROM or patch: Cartridge › Editions.", "Needs your Brazilian Portuguese ROM or patch:
 * Cartridge › Editions.", "Needs your Simplified Chinese ROM or patch: Cartridge › Editions." (Traditional Chinese,
 * Korean the same), a Chinese patch's without the Japanese ROM it applies to "Needs your Japanese ROM, the patch's base:
 * Cartridge › Editions."; NULL for one that is there. */
const char *oracles_page_language_reason(const OraclesHomeGame *game, int language);
/* Cartridge › Editions: its rows (European ROM, Japanese ROM, then the translations' by their language: Polish, Brazilian
 * Portuguese, Simplified Chinese, Traditional Chinese, Korean; `edition` 0 to 6), the link's
 * explanation ("Other editions of the game, and fan translations.", 16:9) and summary, the sources that give their
 * language in that order, "European, Japanese", or "None" (a Chinese patch without the Japanese ROM gives none). */
#define ORACLES_PAGE_EDITIONS 7
#define ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED 4
#define ORACLES_PAGE_EDITION_CHINESE_TRADITIONAL 5
#define ORACLES_PAGE_EDITION_KOREAN 6
/* "European ROM", "Japanese ROM", "Polish", "Brazilian Portuguese", "Simplified Chinese", "Traditional Chinese", "Korean" */
extern const char *const oracles_page_edition_labels[ORACLES_PAGE_EDITIONS];
/* What a translation's row takes, said in full under it, in its folder's place, while it is empty and highlighted:
 * "Your Polish ROM, or Kaxus's patch: it goes on your US ROM.", the Brazilian Portuguese one's with Kl3b1nh0's, the
 * Chinese ones' "Your Chinese ROM, or the patch by 啪嗒啪嗒, 小笨笨 and 怕淋 on your Japanese ROM.", the Korean one's with
 * Herrero and team's; NULL for the European and Japanese ROMs. */
const char *oracles_page_edition_help(int edition);
extern const char oracles_page_editions_explanation[];
void oracles_page_editions_summary(const OraclesHomeGame *game, char *out, size_t capacity);
/* The Advance Shop row, under Language: Ages' and Seasons' on their original ROM, Oracles Combined's on its recognized
 * image (the games whose profile qualifies it), Off or On (game->advance_shop); left, right and OK switch it, a click on
 * a choice takes it.  It applies at the next Play: begin writes the byte once, at power on.  Its explanation: "On: opens
 * the shop the game keeps for the Game Boy Advance." */
int oracles_page_advance_shop_shown(const OraclesHomeGame *game);
extern const char *const oracles_page_advance_shop_choices[2];   /* "Off", "On" */
extern const char oracles_page_advance_shop_explanation[];
/* The section's name: "Cartridge", or "Cartridge › Editions" while its rows show. */
const char *oracles_page_section(const OraclesHomeNav *nav);
/* The row of an edition, ORACLES_ROW_EU_ROM to ORACLES_ROW_KO_ROM, and the edition of a row (-1 for none). */
unsigned oracles_page_edition_row(int edition);
int oracles_page_row_edition(unsigned row);
/* An edition's state, file ("None" without one), status and buttons, as the European ROM's (oracles_page_eu_*): the
 * Japanese ROM's "Recognized: Oracle of Ages (Japan)", "Optional: 日本語", "Not the Japanese ROM of Oracle of Ages"; a
 * translation's, without a file, "ROM or patch" in grey; the Polish source's "Kaxus's patch, applied to your US ROM"
 * (its zip: "Kaxus's patch, from its zip, applied to your US ROM"), "Recognized: Kaxus's translation, already in this
 * ROM", "Not Kaxus's Polish translation 1.0 of Oracle of Ages"; the Brazilian Portuguese source's crediting the
 * translation and the one it revises ("Kl3b1nh0's patch 1.0 (E4T), after Luccasdavid (Disco Voador Romhacking)",
 * "Kl3b1nh0's ROM 1.0 (E4T), after ..."), "Not Kl3b1nh0's translation 1.0 (E4T) of Oracle of Ages"; a Chinese source's
 * "The patch by 啪嗒啪嗒, 小笨笨 and 怕淋, on your Japanese ROM", in orange "Needs your Japanese ROM, the patch's base:
 * Japanese ROM above" while no Japanese ROM is recognized, "The translation by 啪嗒啪嗒, 小笨笨 and 怕淋, already in this
 * ROM", "Not the Chinese fan translation of Oracle of Ages"; the Korean source's "Herrero and team's patch 1.02"
 * (Seasons' 1.00), "Herrero and team's ROM 1.02, already patched", "Not Herrero and team's Korean translation of
 * Oracle of Ages". */
OraclesRomState oracles_page_edition_state(const OraclesHomeGame *game, int edition);
const char *oracles_page_edition_file(const OraclesHomeGame *game, int edition);
const char *oracles_page_edition_folder(const OraclesHomeGame *game, int edition);
void oracles_page_edition_status(const OraclesHomeNav *nav, int edition, char *out, size_t capacity, OraclesTone *tone);
unsigned oracles_page_edition_buttons(const OraclesHomeGame *game, int edition, const char *labels[2]);
/* The language the game plays in: its choice where the rows show and the European ROM is recognized, else 0. */
int oracles_page_language(const OraclesHomeNav *nav, const OraclesHomeGame *game);
/* The European ROM's file ("None" without one) and status: optional, recognized with its languages, not the game's
 * ("Not the European ROM of Oracle of Ages"), or refused with the loader's reason. */
const char *oracles_page_eu_file(const OraclesHomeGame *game);
void oracles_page_eu_status(const OraclesHomeNav *nav, char *out, size_t capacity, OraclesTone *tone);
/* Its buttons: "Choose…" without a file, else "Change…" and "Remove". Returns their number. */
unsigned oracles_page_eu_buttons(const OraclesHomeGame *game, const char *labels[2]);
/* The icon of the game at `game` in nav->games, beside Cartridge and in the list of fan games: the worst tone of the
 * status lines its page shows (oracles_ui_game_texts' but the save's, which an import or an export leaves for a moment),
 * the Editions' among them while that row shows; none for a file only missing. */
OraclesHomeAlert oracles_page_alert(const OraclesHomeNav *nav, int game);
/* What of a game that cannot start its Cartridge refuses, from the statuses its page shows in red: "ROM" (an Oracle's),
 * "Base ROM" (a fan game's Oracle), "European ROM" (one of a game made on both, whose own comes first), "Patch" (the
 * patch or the image it makes); NULL when the game can start or a file is only missing. */
const char *oracles_page_refused(const OraclesHomeNav *nav, int game);
/* Language's explanation, and its note, empty in English (US): an Oracle's corrections, the share of a fan game's texts
 * the language translates; in Japanese the edition's text and font, in Polish the fan translation's credit ("Polish fan
 * translation by Kaxus."), in Brazilian Portuguese the fan translation's credit and the one it was made from ("Fan
 * translation by Kl3b1nh0 (E4T), after R_Lopes and Fserve (Tradu-Roms)." for Seasons), in Chinese and Korean the fan
 * translators ("Fan translation by 啪嗒啪嗒, 小笨笨 and 怕淋."; Korean's naming the
 * team in 16:9, Herrero alone in 4:3), none with a note.  With the focus on a language whose source is missing, its reason in the note's place
 * (oracles_page_language_reason). */
const char *oracles_page_language_explanation(const OraclesHomeNav *nav, const OraclesHomeGame *game);
void oracles_page_language_note(const OraclesHomeNav *nav, const OraclesHomeGame *game, char *out, size_t capacity);
extern const char *const oracles_profile_names[ORACLES_PROFILES];
/* The size written under a profile: Faithful's, or Enhanced's at the view chosen in the screen's shape. */
void oracles_profile_size(const OraclesHomeNav *nav, int profile, char *out, size_t capacity);

OraclesHomeCommand oracles_page_act(OraclesHomeNav *nav, OraclesHomeAction action);
/* The pointer over a row, or over one of its options (oracles_page_click's, -1 for none): the row highlighted, and Save's
 * action, European ROM's button or the confirmation's button under it chosen, as left and right would choose it. */
void oracles_page_hover(OraclesHomeNav *nav, unsigned row, int option);
/* On a game's page whose rows changed (a ROM found otherwise at a refresh, one dropped or chosen), the highlight moved
 * from a row the page no longer has to the nearest one it has, the one above first. */
void oracles_page_keep_row(OraclesHomeNav *nav);
/* The layout of the window's shape, chosen again (a resize across 4:3 and 16:9): Cartridge's or Display's scroll set
 * again to keep the highlighted row in sight in the new one. */
void oracles_page_set_layout(OraclesHomeNav *nav, OraclesUiLayout layout);
/* 4:3: a row under one of the rows' faded edges, clicked (ORACLES_UI_DISPLAY_FADED): highlighted and brought into sight,
 * nothing activated. */
void oracles_page_reveal(OraclesHomeNav *nav, unsigned row);
/* A click on a row, or on one of its options: European ROM's buttons (0 Choose… or Change…, 1 Remove), a language
 * (its index), Save's actions (0, 1) and, while the import's confirmation is open, its Replace (2) and Cancel (3);
 * `option` -1 for the row itself. */
OraclesHomeCommand oracles_page_click(OraclesHomeNav *nav, unsigned row, int option);

/* Display's rows: its own, Advanced the last for the keys, Picture before it (Color correction's former place); the
 * Advanced rows, which show in their place; the Text rows (Display › Text, ui_page_text.h); the Picture rows,
 * Scaling, Filter, Screen margin, Color correction, Far size, Menus & scenes, Unvisited rooms and Screen edge for the keys (Display › Picture),
 * which Picture opens in their place; and the Panels rows (Display › Panels, below). */
typedef enum OraclesDisplayRow {
    ORACLES_DISPLAY_PROFILE,
    ORACLES_DISPLAY_QUALITY,
    ORACLES_DISPLAY_WINDOW,
    ORACLES_DISPLAY_VIEW,
    ORACLES_DISPLAY_HUD,
    ORACLES_DISPLAY_TEXT,          /* the link to Display › Text, its settings summed up beside it */
    ORACLES_DISPLAY_COLOUR,        /* Display › Picture's Color correction */
    ORACLES_DISPLAY_ADVANCED,
    ORACLES_DISPLAY_CORE,
    ORACLES_DISPLAY_TRANSITIONS,
    ORACLES_DISPLAY_VSYNC,
    ORACLES_DISPLAY_WORKERS,
    ORACLES_DISPLAY_SCALING,
    ORACLES_DISPLAY_CAMERA,
    ORACLES_DISPLAY_MARGIN,
    ORACLES_DISPLAY_LETTERS,       /* Display › Text's Text: Classic or Compact */
    ORACLES_DISPLAY_TEXT_BOX,
    ORACLES_DISPLAY_TEXT_SIZE,
    ORACLES_DISPLAY_TEXT_SPEED,    /* Display › Text's Text speed: Classic or Instant */
    ORACLES_DISPLAY_PICTURE,       /* the link to Display › Picture, its settings summed up beside it */
    ORACLES_DISPLAY_MENUS,         /* Display › Picture's Menus & scenes: View or Large */
    ORACLES_DISPLAY_FAR_SIZE,      /* its Far size: Fitted or Fixed, where it changes something */
    ORACLES_DISPLAY_UNVISITED,     /* its Unvisited rooms: Shown, Dungeons, Visited or Hidden */
    ORACLES_DISPLAY_SCREEN_EDGE,   /* its Screen edge, the last: Off, Dim or Outline */
    ORACLES_DISPLAY_FILTER,        /* its Filter, after Scaling: one of ORACLES_DISPLAY_FILTERS, stepped */
    ORACLES_DISPLAY_PANELS,        /* the link to Display › Panels, after HUD while it is on Floating, its settings summed up */
    ORACLES_DISPLAY_PANEL_COLOR,   /* Display › Panels' Color: Bar color or Neutral */
    ORACLES_DISPLAY_PANEL_LAYOUT,  /* its Layout: ABXY or BAYX */
    ORACLES_DISPLAY_PANEL_OPACITY, /* its Opacity: 60%, 80% or 100% */
    ORACLES_DISPLAY_PANEL_SIZE,    /* its Size: Normal, Medium or Small */
    ORACLES_DISPLAY_PANEL_CORNER,  /* its Corner, the last: Bottom left or Bottom right */
    ORACLES_DISPLAY_FLASHES,       /* Display › Picture's Flashes, after Filter: Original or Soft */
    ORACLES_DISPLAY_SOUND,         /* Display › Advanced's Sound, under Core: Clean or Console, on Accurate alone */
    ORACLES_DISPLAY_MUSIC,         /* its Music, under Sound: Original or Soundtrack */
    ORACLES_DISPLAY_ROWS
} OraclesDisplayRow;

/* The row shows: one of Display's own, of the Advanced rows, of the Text rows or of the Picture rows, those of the page
 * open. */
int oracles_display_row_shown(const OraclesHomeNav *nav, unsigned row);
/* The workers Auto takes: two on a device of four processor cores or more, one otherwise, as the session counts them. */
int oracles_display_auto_workers(const OraclesHomeNav *nav);

/* Continuous transitions carry the Enhanced view: they apply in Enhanced only, as View and the HUD do. */
int oracles_display_transitions_apply(const OraclesHomeNav *nav);
/* The HUD applies in Enhanced: the profile chosen, or from the pause the running game's, which takes it at once. */
int oracles_display_hud_applies(const OraclesHomeNav *nav);
/* The screen is nearer 4:3 than 16:9: the Enhanced view takes the 4:3 sizes (docs/REFERENCE.md). */
int oracles_display_screen_4_3(const OraclesHomeNav *nav);
/* View's choices and the size of each, the view's level in the screen's shape, far fitted to the screen as a game
 * started from here takes it (oracles_enhanced_screen_view_size). */
extern const char *const oracles_display_view_names[3];
void oracles_display_view_size(const OraclesHomeNav *nav, int view, char *out, size_t capacity);
/* Where a game started from here fits far to the screen (oracles_enhanced_far_fitting, far=screen, aspect=auto), the
 * note under View's help in 4:3, "Far fits this screen: 426x320 at 3x."; else empty. */
void oracles_display_far_note(const OraclesHomeNav *nav, char *out, size_t capacity);
/* Quality's choices, Low, Medium, High and Max, then Custom, which is never chosen: the view, the core and the workers
 * make it when they make no quality.  Each sets View, and Core and Neighbour workers in Advanced, as settings.c's
 * oracles_settings_apply_quality does: Low near, Medium medium, High far, all three on the Fast core with the workers
 * on Auto; Max far on the Accurate core with two workers. */
#define ORACLES_DISPLAY_QUALITIES 4
#define ORACLES_DISPLAY_QUALITY_CUSTOM 4
extern const char *const oracles_display_quality_names[ORACLES_DISPLAY_QUALITIES + 1];
/* The quality the view, the core and the workers make, ORACLES_DISPLAY_QUALITY_CUSTOM when none. */
int oracles_display_quality(const OraclesHomeNav *nav);
/* A quality applies in Enhanced chosen, and not from a game, whose core is fixed: the row is dimmed and inert else. */
int oracles_display_quality_applies(const OraclesHomeNav *nav);
/* What a choice sets, under its name: "Far · Fast", "By hand" for Custom. */
void oracles_display_quality_sets(int quality, char *out, size_t capacity);
/* The quality in effect said in full ("Far view, Fast core, neighbour workers on auto.", "Set by hand: ...") or short
 * (4:3's help: "Far view, Fast core, workers on auto."), and its note: that a hand change makes it Custom, or that a
 * quality sets the three again. */
void oracles_display_quality_text(const OraclesHomeNav *nav, int short_form, char *out, size_t capacity);
const char *oracles_display_quality_note(const OraclesHomeNav *nav, int short_form);
/* The profile the game shown plays in: the one chosen, or Faithful for an unrecognised ROM (the chosen one for a game
 * without a usable ROM, a fan game's included). */
OraclesProfile oracles_display_played_profile(const OraclesHomeNav *nav);
/* The surface of that profile, which the window's sizes count in. */
void oracles_display_surface(const OraclesHomeNav *nav, int *width, int *height);
/* The scale the game is shown at, its surface's on the screen: the window's, reduced to fit as Play reduces it, or
 * fullscreen's whole scale; with Fill in fullscreen, the screen's in the surface's proportions. */
float oracles_display_shown_scale(const OraclesHomeNav *nav);
/* The same in the band the screen margin leaves the game (margin_lines), as the game shows it there. */
float oracles_display_band_scale(const OraclesHomeNav *nav);
/* The whole scale of a choice of window: 2, 3, 4, or the largest the display holds. */
int oracles_display_scale(const OraclesHomeNav *nav, int window);
/* The largest whole scale at which a window of the surface fits the display's room, at least 1. */
int oracles_display_fit(const OraclesHomeNav *nav);
/* Every choice of Window comes to the same scale (2x, 3x and 4x reduced to the fit, fullscreen's no larger), or the
 * platform plays fullscreen only: the row does not change.  _for: on `display`, for the surface w x h. */
int oracles_display_one_size(const OraclesHomeNav *nav);
int oracles_display_one_size_for(const OraclesHomeDisplay *display, int w, int h);
/* The game plays fullscreen: Fullscreen chosen, the platform's only way, or Fill chosen at one size, where a window
 * would be no larger than the screen's whole scale and Fill takes the whole screen (the home screen's host starts it
 * so). */
int oracles_display_fullscreen(const OraclesHomeNav *nav);
extern const char oracles_display_one_size_note[];   /* "One size only here; Scaling in Advanced can fill the screen." */
/* From the pause, under windows it refuses (nav->display.windows_refused): "Smaller windows change from the home screen." */
extern const char oracles_display_windows_refused_note[];
/* After "Reduced to 3x to fit this screen" while the pause refuses some: "; smaller ones from the home screen." */
extern const char oracles_display_windows_refused_tail[];
/* Window's windowed choice `window` (0 to 2: 2x to 4x) refused, dimmed and inert: every windowed choice comes down to 1x
 * in the display's room (oracles_display_fit), a size the row does not have (a 480x360 view on a 1024x768 screen), or
 * the pause refuses it (nav->display.windows_refused).  A choice reduced to another the row has stays: "Reduced to". */
int oracles_display_window_refused(const OraclesHomeNav *nav, int window);
/* Where every windowed choice comes down to 1x: "2x, 3x and 4x do not fit this screen", before "." alone, the home
 * screen graying them too. */
extern const char oracles_display_windows_unfit_note[];
/* The line under the windows: oracles_display_one_size_note at one size, else that a windowed scale chosen above the
 * fit is reduced to it, "Reduced to 3x to fit this screen.", else oracles_display_windows_unfit_note where no window
 * fits, else oracles_display_windows_refused_note while the pause refuses some, the two on one line when both hold;
 * empty when the window fits. */
void oracles_display_reduced(const OraclesHomeNav *nav, char *out, size_t capacity);
/* The page's texts: a window's name and size, the note under the windows, the diagram's line, the profile's note. */
void oracles_display_window_texts(const OraclesHomeNav *nav, int window, char *name, char *size, size_t capacity);
extern const char oracles_display_window_note[];
/* The characters of the longest size a choice of Window shows over every surface of the screen's shape, Faithful's
 * and each view's: its frame keeps that width whatever the profile and the view. */
int oracles_display_window_size_length(const OraclesHomeNav *nav, int window);
/* The scaling's choices, Sharp and Fill, and the size of the image in fullscreen with each: the largest whole scale
 * of the surface, or the largest size in its proportions (1920x1080). */
extern const char *const oracles_display_scaling_choices[2];
void oracles_display_scaling_size(const OraclesHomeNav *nav, int scaling, char *out, size_t capacity);
/* Camera's choices, "Pixel" and "Smooth" (settings.txt's subpixel_camera= 0 and 1), which apply in Enhanced as the HUD
 * does; the one shown: the player's, else the platform's default at the whole scale the game is shown at
 * (oracles_display_camera_scale, the band's scale less its fraction); and its note where that scale is under twice, where
 * the camera does nothing, "No effect at this size: the view fills the screen at 1x.", else empty. */
extern const char *const oracles_display_camera_choices[2];
int oracles_display_camera_applies(const OraclesHomeNav *nav);
unsigned oracles_display_camera_scale(const OraclesHomeNav *nav);
int oracles_display_camera(const OraclesHomeNav *nav);
const char *oracles_display_camera_note(const OraclesHomeNav *nav);
/* The diagram: the window the game will have, reduced to fit when it must, on the screen; with Fill chosen, when the
 * game plays fullscreen (oracles_display_fullscreen), the image filling the screen in its proportions. */
void oracles_display_diagram(const OraclesHomeNav *nav, float box_w, float box_h, float *w, float *h, char *label, size_t capacity);
/* The chosen profile's note, or that the game shown plays in Faithful. */
const char *oracles_display_profile_note(const OraclesHomeNav *nav);
extern const char *const oracles_display_labels[ORACLES_DISPLAY_ROWS];
extern const char *const oracles_display_colour_choices[2];
extern const char *const oracles_display_flashes_choices[2];   /* "Original", "Soft" */
extern const char *const oracles_display_sound_choices[2];     /* "Clean", "Console" */
/* Sound changes something: on Accurate (SameBoy), whose console pops Clean leaves out; Fast has none either way. */
int oracles_display_sound_applies(const OraclesHomeNav *nav);
/* Sound's note: why it is dimmed on Fast, else from a game that it applies at once ("" otherwise). */
const char *oracles_display_sound_note(const OraclesHomeNav *nav);
extern const char *const oracles_display_music_choices[2];     /* "Original", "Soundtrack" */
/* Music's note, from a game: that it applies at once, or that the game has no soundtrack ("" on the home screen). */
const char *oracles_display_music_note(const OraclesHomeNav *nav);
/* HUD's choices, settings.txt's hud= original, full, wide, floating: "Original", "Full width", "Wide layout", "Floating", and
 * the short names 16:9's row gives them, "Original", "Full", "Wide", "Floating".  Floating, the bar's parts floating over the
 * world in panels, has Panels under it, the link to Display › Panels (a line of HUD's row in 16:9, a row of its own in 4:3),
 * its settings summed up beside it (oracles_display_panels_summary). */
#define ORACLES_DISPLAY_HUDS 4
#define ORACLES_DISPLAY_HUD_FLOATING 3
extern const char *const oracles_display_hud_choices[ORACLES_DISPLAY_HUDS];
extern const char *const oracles_display_hud_short[ORACLES_DISPLAY_HUDS];
extern const char *const oracles_display_panels_choices[2];
/* Display › Panels, which Panels opens in place of Display's own rows, as Text does, with a preview of the panels over the
 * world beside them (16:9, under the title) or above them (4:3), the pad's six tiles there when Item hotkeys is on.  Five
 * rows, which change the drawing alone, never the inputs: Color, "Bar color" or "Neutral" (hud_panel= bar, neutral);
 * Layout, "ABXY" or "BAYX" (hud_layout= abxy, bayx, BAYX the default: B below, A right, Y left, X on top; ABXY: A below, B
 * right, X left, Y on top; the keyboard's block follows the keys either way, as the row says whatever the last input,
 * "Keyboard block unchanged."); Opacity, "60%", "80%" or "100%" (hud_opacity=, 80 the default); Size, "Normal" or
 * "Medium" or "Small" (hud_size=), Small the half scale Near draws them at, which does nothing in Near nor where
 * the picture shows under 2x, Medium three quarters of the game's scale, which does nothing in Near nor where the picture
 * shows under 2.5x, and draws as Small where its whole pixels are Small's (at 3x); Corner, "Bottom left" or "Bottom
 * right" (hud_corner= left, right), where B, A and the hotkeys sit, dimmed and inert on Android while the touch
 * controls take the right side (the last input a touch).  Live where HUD is (in Enhanced, at once from the pause), dimmed
 * and inert elsewhere, "Enhanced only.".  Up and down go round the rows, left and right change the highlighted one; Back
 * returns to Display, on Panels. */
#define ORACLES_DISPLAY_PANEL_ROWS 5u
const char *const *oracles_display_panels_row_choices(unsigned row, unsigned *count);
/* The choice a Panels row shows: the setting's, Bottom left while the touch controls take the right side. */
int oracles_display_panels_choice(const OraclesHomeNav *nav, unsigned row);
/* Hud_opacity='s percent of Opacity's choice, and the choice of a percent (80's for another). */
int oracles_display_panels_opacity(int choice);
int oracles_display_panels_opacity_choice(int percent);
/* The touch controls take the right side: Android, its last input a touch. */
int oracles_display_panels_touch(const OraclesHomeNav *nav);
/* Hud_size='s value of Size's choice (Normal, Medium, Small: 0, 2, 1), and the choice of a value. */
int oracles_display_panels_size(int choice);
int oracles_display_panels_size_choice(int size);
/* The panels' pixel here in quarters of the game's (oracles_floating_quarters): 2, half, in Near and with Small where the
 * picture shows at 2x or more, and with Medium where its whole pixels are Small's (at 3x); 3 with Medium elsewhere where
 * it shows at 2.5x or more; else 4. */
unsigned oracles_display_panels_quarters(const OraclesHomeNav *nav);
int oracles_display_panels_row_live(const OraclesHomeNav *nav, unsigned row);
/* A row's explanation, 16:9's beside its choices or 4:3's shorter help; the link's 4:3 help ("Color, layout, opacity, size
 * and corner."). */
const char *oracles_display_panels_explanation(unsigned row, int four_three);
/* A row's note, under its explanation (16:9) or on the help's note line (4:3), empty for none: "Enhanced only." where the
 * HUD does not apply, Corner's "Touch controls take the right side.", Size's "Near already draws them small.", or with
 * Small "Under 2x, the panels keep their size." and with Medium "Under 2.5x, the panels keep their size.", or where
 * Medium draws as Small, "At 3x, Medium matches Small." (the picture's scale, two decimals at most). */
const char *oracles_display_panels_note(const OraclesHomeNav *nav, unsigned row);
/* Beside the link: the color and the layout, then what differs from the defaults, "Bar color · BAYX · 60% · Small · Right"
 * ("· Medium" for Medium)
 * (Right not while the touch controls take the right side). */
void oracles_display_panels_summary(const OraclesHomeNav *nav, char *out, size_t capacity);
/* HUD's explanation, 16:9's or 4:3's shorter help, which follows Floating chosen. */
const char *oracles_display_hud_explanation(const OraclesHomeNav *nav, int four_three);
/* "Off", "Auto", "Small", "Large": settings.txt's screen_margin=, an OraclesScreenMargin. */
#define ORACLES_DISPLAY_MARGINS 4
extern const char *const oracles_display_margin_choices[ORACLES_DISPLAY_MARGINS];
extern const char *const oracles_display_vsync_choices[3];
extern const char *const oracles_display_core_choices[2];   /* "Accurate (SameBoy)", "Fast (mGBA)": an OraclesCoreKind */
extern const char *const oracles_display_core_names[2];     /* "Accurate", "Fast" */
/* The workers' choices: "Auto · 2" (the count Auto takes), "1", "2". */
void oracles_display_workers_choice(const OraclesHomeNav *nav, int choice, char *out, size_t capacity);
/* Display's section name: "Display", or "Display › Advanced", "Display › Picture", "Display › Text" or "Display › Panels"
 * while those rows show. */
const char *oracles_display_section(const OraclesHomeNav *nav);
/* From the pause a row acts at once or not at all: Profile, Quality, View, Core, Continuous transitions, Neighbor
 * workers, Text, Text box and Far size, which a running game keeps, are dimmed and inert there, saying why
 * (oracles_display_pause_reason). */
int oracles_display_pause_locked(const OraclesHomeNav *nav, unsigned row);
extern const char oracles_display_pause_reason[];   /* "Change it from the home screen." */
/* What a game's profile does not have (Display › Text's Text box and Text size, Controls' Swimming and Item hotkeys),
 * under its row: "Not available for this game." */
extern const char oracles_display_fan_reason[];
/* What a ROM no profile recognises does not have, under its row (Text speed, Swimming, Item hotkeys): "Needs an original
 * ROM.", the reason the player can act on. */
extern const char oracles_display_original_reason[];
/* A row dimmed and inert: locked from the pause (oracles_display_pause_locked), or the screen margin --screen-margin
 * gives for the run, and the text, the text box and the text size --text, --text-box and --text-size give. */
int oracles_display_row_fixed(const OraclesHomeNav *nav, unsigned row);
/* A row's explanation beside its choices (16:9; 4:3 says shorter ones in its header); Advanced's and Text's say what
 * they open. */
const char *oracles_display_explanation(unsigned row);
/* Color correction's, 16:9's or 4:3's shorter one, which names F2 only where a keyboard is at hand
 * (oracles_home_keys_shown). */
const char *oracles_display_colour_explanation(const OraclesHomeNav *nav, int four_three);
/* Display › Picture's last four: Far size, "Fitted" or "Fixed" (far=screen|fixed), the far view fitted to a screen its
 * size fills badly or kept at its own, a row only where far is fitted to the screen (oracles_display_far_size_shown:
 * aspect=auto, 1280x960 or 1240x1080); Menus & scenes, "View" or "Large" (menus=view|large, Large Android's default),
 * the game's menus, map, cutscenes and file screen framed at the view's scale or shown alone at their own largest one;
 * Unvisited rooms, "Shown", "Dungeons", "Visited" or "Hidden" (unvisited_rooms=shown|dungeons|visited|hidden, Dungeons the
 * default), every room around Link drawn, in a dungeon the room he is in alone, the rooms he never entered dark
 * everywhere, or in a dungeon the room he is in alone and elsewhere the rooms he never entered dark; Screen edge, "Off",
 * "Dim" or "Outline" (screen_edge=off|dim|outline, Off the default), the game's own screen marked in the world band, the
 * rooms around it dimmed or a faint line just outside it.  The four apply in Enhanced, as the HUD does (the profile
 * chosen, from the pause the running game's): dimmed and inert elsewhere, "Enhanced only.".  From the pause Menus &
 * scenes applies at once, Unvisited rooms and Screen edge when the game resumes ("Applies when the game resumes."); Far
 * size, which changes the view, is dimmed there, and Unvisited rooms and Screen edge where --unvisited-rooms or
 * --screen-edge gave them for the run.  A row's note, under its explanation (16:9) or on the help's note
 * line (4:3): those reasons, else Far size's sizes on this screen, "Here Fitted is 426x320 at 3x; Fixed is 480x360 at
 * 2x."; empty for none.  Picture's summary: the scaling, the margin and the colors, "Sharp · No margin · Color off", then
 * the extras that apply and differ from the platform's default, " · Far fixed", " · Large menus" (" · View menus" on
 * Android), " · Rooms shown", " · Rooms visited" or " · Rooms hidden", and " · Edge dimmed" or " · Edge outlined", named
 * while they hold on the line (thirteen characters in the 16:9 layout, 23 in 4:3's), else counted, " · 2 more". */
int oracles_display_far_size_shown(const OraclesHomeNav *nav);
void oracles_display_picture_summary(const OraclesHomeNav *nav, char *out, size_t capacity);
extern const char *const oracles_display_menus_choices[2];
extern const char *const oracles_display_far_size_choices[2];
#define ORACLES_DISPLAY_UNVISITED_CHOICES 4
extern const char *const oracles_display_unvisited_choices[ORACLES_DISPLAY_UNVISITED_CHOICES];
#define ORACLES_DISPLAY_SCREEN_EDGES 3
extern const char *const oracles_display_screen_edge_choices[ORACLES_DISPLAY_SCREEN_EDGES];   /* in the order of screen_edge='s values, 0 off, 1 dim, 2 outline */
/* Unvisited rooms' choice, by its place in the row, and nav->display.unvisited's value (settings.txt's: 0 shown, 1 hidden,
 * 2 dungeons, 3 visited), each of the other. */
int oracles_display_unvisited_value(int choice);
int oracles_display_unvisited_choice(int value);
/* 4:3's help for Unvisited rooms, one line: the value `value` (nav->display.unvisited's), "Visited: rooms never entered
 * stay dark, map or not." */
const char *oracles_display_unvisited_help(int value);
int oracles_display_size_row_live(const OraclesHomeNav *nav, unsigned row);
void oracles_display_size_note(const OraclesHomeNav *nav, unsigned row, char *out, size_t capacity);
/* Display › Picture's Filter: Off, Scanlines, CRT, LCD, Smooth, xBR, HQ2x and OmniScale (settings.txt's filter=, in that
 * order), the game's picture drawn through a shader, Smooth the usual bilinear sampling; never the launcher's menus nor
 * Text size's box.  Left and right step through the eight and wrap.  A choice the device cannot run (filters_basic: all
 * but Off and Smooth) or the picture is too small for (under oracles_display_filter_min_scale, the picture's scale
 * being oracles_display_filter_scale) shows greyed with its reason, the device's first, and is not kept: the row shows
 * the kept one again once it loses the focus.  A kept filter the picture becomes too small for stays kept, the row
 * greyed with the reason, and the game draws without it until the picture is large enough again
 * (oracles_display_filter_drawn).  From the pause it applies at once, "Applies when the game resumes." under it. */
#define ORACLES_DISPLAY_FILTERS 8
#define ORACLES_DISPLAY_FILTER_SMOOTH 4   /* no shader: it runs everywhere, as Off does */
extern const char *const oracles_display_filter_names[ORACLES_DISPLAY_FILTERS];
extern const int oracles_display_filter_min_scale[ORACLES_DISPLAY_FILTERS];
extern const char oracles_display_filter_device_reason[], oracles_display_filter_size_reason[];
const char *oracles_display_filter_explanation(int filter);
/* 1 for a filter drawn through a shader: neither Off nor Smooth, which run everywhere. */
int oracles_display_filter_shader(int filter);
/* The scale of the game's picture on the screen, the smaller of its two: Sharp's whole step (on a platform always
 * fullscreen, the step that fills the screen), Fill's real one, in the band the screen margin leaves. */
float oracles_display_filter_scale(const OraclesHomeNav *nav);
/* Why `filter` cannot run here (the device's reason first), NULL when it can. */
const char *oracles_display_filter_reason(const OraclesHomeNav *nav, int filter);
/* The choice the row shows, and the one the game is drawn with: the kept one where it runs, else Off. */
int oracles_display_filter_shown(const OraclesHomeNav *nav);
int oracles_display_filter_drawn(const OraclesHomeNav *nav);
/* The row's note: the shown choice's reason, else from the pause "Applies when the game resumes.", else empty. */
const char *oracles_display_filter_note(const OraclesHomeNav *nav);

OraclesHomeCommand oracles_display_act(OraclesHomeNav *nav, OraclesHomeAction action);
/* 4:3: `row`, under a faded edge of the rows' room, highlighted and scrolled into sight. */
void oracles_display_reveal(OraclesHomeNav *nav, unsigned row);
/* A click on a row, or on one of its options (a profile, a quality, a window, Off/On, Auto/On/Off): `option` -1 for the
 * row itself; one on Advanced, Picture or Text opens it. */
OraclesHomeCommand oracles_display_click(OraclesHomeNav *nav, unsigned row, int option);

/* ---- Mods ------------------------------------------------------------------------
 *
 * Mods, for an Oracle (a fan game's menu greys it): the mods folder (Open folder
 * shows it in the system's file manager), the mods found there with a switch
 * each, how many are active, on Android the Save row, whose Export save with
 * mods… makes a copy of the game with mods' save where the document picker
 * makes one, and Play, which starts the game with the active mods on its own
 * save, NAME.mods.sav.  A refused mod says why and does not switch on; eight at
 * most are active.  Up and down move through the Folder, each mod, Save and
 * Play, and wrap; left and right switch the highlighted mod off and on, OK
 * switches it, opens the folder, exports or plays; Back returns to the home
 * screen, on Mods, the Save row's status going with the page.  The choices are
 * kept in settings.txt at once. */

/* The page's rows: Folder, each mod, Save (Android; ORACLES_MODS_ROW_NONE elsewhere), Play. */
#define ORACLES_MODS_ROW_FOLDER 0u
#define ORACLES_MODS_ROW_NONE 0xffffffffu
unsigned oracles_mods_rows(const OraclesHomeNav *nav);
unsigned oracles_mods_row_play(const OraclesHomeNav *nav);
unsigned oracles_mods_row_save(const OraclesHomeNav *nav);
/* The Save row: its action, which acts while the game with mods' save is there and no game runs; its note, the
 * shorter one in 4:3: what the copy is, else why the action is greyed, empty while the row shows the export's status
 * (oracles_page_save_status). */
extern const char oracles_mods_save_action[];
int oracles_mods_save_live(const OraclesHomeNav *nav);
const char *oracles_mods_save_note(const OraclesHomeNav *nav, int four_three);
/* The mods of the page's game (Ages' or Seasons'). */
const OraclesHomeMods *oracles_mods_list(const OraclesHomeNav *nav);
/* The mods active for an Oracle (ORACLES_HOME_GAME_AGES or _SEASONS). */
unsigned oracles_mods_active(const OraclesHomeNav *nav, int game);
/* The page's texts: a mod's games ("Houses in Ages and Seasons", empty for a refused mod or one without a house),
 * the count under the list, the note on the save, and why Play cannot start (empty when it can). */
void oracles_mods_games(const OraclesHomeMod *mod, char *out, size_t capacity);
void oracles_mods_count(const OraclesHomeNav *nav, char *out, size_t capacity);
extern const char oracles_mods_empty[], oracles_mods_note[], oracles_mods_limit[];
/* The note under the list: oracles_mods_note, or with Settings' Saves folder chosen, the save there. */
const char *oracles_mods_note_text(const OraclesHomeNav *nav);
const char *oracles_mods_play_note(const OraclesHomeNav *nav);
/* The folder the page shows, as oracles_page_folder shows a folder (on Android, from its Android/data), and the line
 * under it: beside the launcher's settings, or on Android reachable over USB. */
void oracles_mods_folder(const OraclesHomeNav *nav, char *out, size_t capacity);
const char *oracles_mods_folder_line(const OraclesHomeNav *nav);

OraclesHomeCommand oracles_mods_act(OraclesHomeNav *nav, OraclesHomeAction action);
void oracles_mods_hover(OraclesHomeNav *nav, unsigned row);
/* A click on a row: a mod's switches it. */
OraclesHomeCommand oracles_mods_click(OraclesHomeNav *nav, unsigned row);

/* ---- Cheats ----------------------------------------------------------------------
 *
 * Cheats, for a game whose profile has them, each game's own, a fan game's
 * too (an Oracle's menu and pause on an unrecognised ROM do not have it): No
 * damage,
 * Ammo never runs out and Rupees never run out, each Off or On.  Up and down
 * move through the three rows and wrap; left, right and OK turn the
 * highlighted cheat off and on, a click on Off or On sets it.  Each change is kept in
 * settings.txt at once (cheats_<game>=): the next Play takes it, and from the
 * pause the running game at once, the page there starting from the running
 * game's cheats.  With --cheats, which holds for the run, the home screen's
 * page shows its cheats, dimmed and inert.  Back returns to the menu, on
 * Cheats. */

#define ORACLES_CHEATS_ROWS 3
/* The rows are the bits of OraclesHomeGame.cheats, in settings.txt's order: no-damage (1), ammo (2), rupees (4). */
extern const char *const oracles_cheats_labels[ORACLES_CHEATS_ROWS];
/* Each row's explanation and its note (empty: none); 16:9 joins them beside the choices, 4:3 says the highlighted
 * row's under the rows, the note on its own line. */
extern const char *const oracles_cheats_texts[ORACLES_CHEATS_ROWS];
extern const char *const oracles_cheats_notes[ORACLES_CHEATS_ROWS];
extern const char oracles_cheats_note[];          /* under the title: "Cheats play with your usual save: ..." */
/* A row's note on the page's game: a fan game, which has no mods, none for Rupees never run out ("Mods still charge."). */
const char *oracles_cheats_row_note(const OraclesHomeNav *nav, unsigned row);
/* A row's explanation and that note as one text, 16:9's. */
void oracles_cheats_explanation(const OraclesHomeNav *nav, unsigned row, char *out, size_t capacity);
/* The row's cheat is on for the page's game. */
int oracles_cheats_on(const OraclesHomeNav *nav, unsigned row);
/* The row changes: every row, and none while --cheats holds them for the run (nav->cheats_fixed). */
int oracles_cheats_row_live(const OraclesHomeNav *nav, unsigned row);

OraclesHomeCommand oracles_cheats_act(OraclesHomeNav *nav, OraclesHomeAction action);
/* A click on a row, or on its Off (0) or On (1): `option` -1 for the row itself. */
OraclesHomeCommand oracles_cheats_click(OraclesHomeNav *nav, unsigned row, int option);

/* ---- Settings (About) -----------------------------------------------------------
 *
 * Settings, the launcher's own settings, opened by the home screen's Settings button beside the version, laid out as
 * Cheats: "The Oracles Project" for its title, no note, its rows Update check, On or Off (settings.txt's update_check=):
 * Off hides the notice at once, and the next launch asks nothing; Portable mode, Off or On, where it can be; Pause when
 * unfocused, Off or On (pause_unfocused=), on the desktops, from the next game; Saves folder (saves_folder=), beside each
 * ROM with Choose…, or a folder with Change… and Default, from the next game; then an About block: the version, the
 * source, the two cores credited by name, and Licences, which opens the full list of the licences (docs/THIRD_PARTY.md)
 * in the system's browser.  Up and down move between the rows and Licences; left, right and OK turn the highlighted
 * row, OK and right open the licences; a click on a choice sets it; each change is kept at once.  Back returns to the
 * home screen, on the Settings button.  In 4:3 the rows, the help under them and the About block scroll in a room that
 * ends 32 above the key hints, following the highlight, the wheel or a drag, an edge that hides more faded; a place under
 * a faded edge comes into sight when clicked (oracles_about_reveal).  The screen and its functions keep About's name, the
 * page's before 1.5.0. */

/* Settings' second row, where the portable mode can be (nav->portable_shown): Portable mode, Off or On; under it, while
 * On with games outside the launcher's folder, the hint that they stay there, and the status of the last switch,
 * "Copying…" while it runs, the page then taking no input, Back included.  Then Pause when unfocused where it is shown
 * (nav->unfocused_shown), Saves folder where it is (nav->saves_shown).  The About block's Licences comes last. */
enum { ORACLES_ABOUT_ROW_UPDATE, ORACLES_ABOUT_ROW_PORTABLE, ORACLES_ABOUT_ROW_UNFOCUSED, ORACLES_ABOUT_ROW_SAVES, ORACLES_ABOUT_ROW_LICENCES, ORACLES_ABOUT_ROWS };
/* What Settings' `row` is: ORACLES_ABOUT_ROW_UPDATE, _PORTABLE where it can be, _UNFOCUSED and _SAVES where they are
 * shown, and last _LICENCES. */
unsigned oracles_about_row_kind(const OraclesHomeNav *nav, unsigned row);
typedef enum OraclesHomePortableStatus {
    ORACLES_PORTABLE_STATUS_NONE,
    ORACLES_PORTABLE_STATUS_COPYING,
    ORACLES_PORTABLE_STATUS_COPIED,          /* the data copied into the folder the next launch uses */
    ORACLES_PORTABLE_STATUS_MOVED,           /* nothing to copy: the next launch uses the other folder */
    ORACLES_PORTABLE_STATUS_KEPT,            /* the folder the next launch uses has settings of its own */
    ORACLES_PORTABLE_STATUS_READ_ONLY,       /* the game folder cannot be written in: nothing changed */
    ORACLES_PORTABLE_STATUS_FAILED           /* the copy failed: nothing changed */
} OraclesHomePortableStatus;
extern const char oracles_about_portable_label[];               /* "Portable mode" */
extern const char *const oracles_about_portable_choices[2];      /* "Off", "On" */
extern const char oracles_about_portable_explanation[];         /* 16:9's, beside the choices */
extern const char oracles_about_portable_help[], oracles_about_portable_help_note[];   /* 4:3's, under the rows */
extern const char oracles_about_portable_hint[];
/* The places of Settings' highlight: Update check, Portable mode where it can be, Pause when unfocused where it is
 * shown, Licences. */
unsigned oracles_about_rows(const OraclesHomeNav *nav);
/* The hint under Portable mode, NULL when none: On, with games outside the launcher's folder. */
const char *oracles_about_portable_hint_shown(const OraclesHomeNav *nav);
/* The status under Portable mode and its tone, NULL when none. */
const char *oracles_about_portable_status(const OraclesHomeNav *nav, OraclesTone *tone);

extern const char oracles_about_unfocused_label[];               /* "Pause when unfocused" */
extern const char *const oracles_about_unfocused_choices[2];      /* "Off", "On" */
extern const char oracles_about_unfocused_explanation[];         /* 16:9's, beside the choices */
extern const char oracles_about_unfocused_help[], oracles_about_unfocused_help_note[];   /* 4:3's, under the rows */

/* Saves folder: its label; its explanation (16:9's, beside its actions; 4:3's value), "Beside each ROM.", or the folder
 * chosen; its actions, Choose… without a folder, Change… and Default with one, nav->saves_action the one highlighted,
 * none on Android, where the row is greyed with its reason; its help and note in 4:3; under the row, in 4:3, the folder
 * chosen on its own line, and in both layouts the last change's status, or while the folder is not there, why the games
 * do not start.  OK or a click on an action opens the system's dialog for a folder (ORACLES_HOME_CHOOSE_SAVES) or
 * goes back beside each ROM (ORACLES_HOME_SAVES_DEFAULT); the host copies each game's saves into the new place, keeps
 * them in the old one, and says how it went. */
extern const char oracles_about_saves_label[];                  /* "Saves folder" */
extern const char oracles_about_saves_beside[];                 /* "Beside each ROM." */
extern const char oracles_about_saves_value_4_3[];              /* "Beside each ROM", 4:3's value before its action */
extern const char oracles_about_saves_android[];                /* Android's reason, 16:9's explanation */
extern const char oracles_about_saves_help[], oracles_about_saves_help_note[], oracles_about_saves_help_android[];
/* The row's actions and how many: Choose…, or Change… and Default; on Android Choose…, greyed and inert. */
unsigned oracles_about_saves_actions(const OraclesHomeNav *nav, const char *labels[2]);
/* The row's status under it and its tone, NULL when none: the last change's, else that the folder is not there. */
const char *oracles_about_saves_status(const OraclesHomeNav *nav, OraclesTone *tone);

extern const char oracles_about_label[];          /* "Update check" */
extern const char *const oracles_about_choices[2];  /* "On", "Off" */
extern const char oracles_about_explanation[];    /* 16:9's, beside the choices */
extern const char oracles_about_help[], oracles_about_help_note[];   /* 4:3's, under the row */
/* The About block: its label, the product's name before the version, the source's line before the repository
 * ("thibautbus/top"), the cores' credits, Licences and the line after it, and its help in 4:3. */
extern const char oracles_about_block_label[], oracles_about_product[], oracles_about_source[], oracles_about_credits[];
extern const char oracles_about_licences_label[], oracles_about_licences_line[];
extern const char oracles_about_licences_help[], oracles_about_licences_help_note[];
OraclesHomeCommand oracles_about_act(OraclesHomeNav *nav, OraclesHomeAction action);
/* 4:3: `row`, under a faded edge of the page's room, highlighted and scrolled into sight. */
void oracles_about_reveal(OraclesHomeNav *nav, unsigned row);
/* A click on a row, or on its first (0) or second (1) choice: Update check's On, Off; Portable mode's and Pause when
 * unfocused's Off, On; Saves folder's actions; Licences' line (2), which opens the licences; `option` -1 for the row
 * itself. */
OraclesHomeCommand oracles_about_click(OraclesHomeNav *nav, unsigned row, int option);

#endif
