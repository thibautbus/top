/* Where Cartridge, Display, Mods and Cheats put their pieces in the scene of a
 * layout (ui_layout.h), without SDL: in 16:9 the title column at the left,
 * the panel of rows at the right; in 4:3 a header with the game's title (and
 * Display's diagram, small, at the top right, its Advanced button beside it)
 * over a single column of rows, Display's header saying its section and the
 * game's title on one line, then the highlighted row's explanation on one line
 * with a note line under it.  16:9's Display has Window's note and the line on
 * its size under the diagram, in the title's column.
 * Display's rows, and Cartridge's European ROM and Language, keep their heights whatever the choices and the highlight;
 * 16:9's Advanced rows keep two lines for their explanations. */
#ifndef ORACLES_UI_PAGE_LAYOUT_H
#define ORACLES_UI_PAGE_LAYOUT_H

#include "ui_home_layout.h"
#include "ui_page_nav.h"
#include "ui_page_text.h"

/* An option in a frame: a profile or a window (a name and its size), or a choice of a row (a name). */
typedef struct OraclesUiOptionLayout {
    OraclesUiBox box;
    OraclesUiLine name, size;
    OraclesUiBox mini;   /* a drawing right of the name (Display › Panels' Layout: the four face buttons); zero for none */
} OraclesUiOptionLayout;

#define ORACLES_UI_WRAP_LINES 4
#define ORACLES_UI_WRAP_LENGTH 160

/* A text broken into lines at spaces and after a dash, each line as wide as fits: the browser's rule for these texts. */
typedef struct OraclesUiWrapped {
    unsigned count;
    char text[ORACLES_UI_WRAP_LINES][ORACLES_UI_WRAP_LENGTH];
    OraclesUiLine lines[ORACLES_UI_WRAP_LINES];
    float w, h;                 /* the widest line, and the lines' height */
} OraclesUiWrapped;

/* The head of a page: its section's name, the game's title and state.  16:9: the left column, the words above the
 * title on their line, the title on two lines when it is long (Moonrise Regalia).  4:3: the header, the title on one
 * line with its words ("Oracle of Ages"), `over` empty. */
typedef struct OraclesUiPageHead {
    OraclesUiLine section, over, state;
    OraclesUiWrapped title;
    OraclesUiLine credit;      /* Cartridge's: a fan game's credit under the state, zero for none */
} OraclesUiPageHead;

/* The texts of Cartridge, some shortened to their room by the layout.  A fan game made as a patch (`patched`) has
 * its base ROM in the rom_ texts, without a folder, then its patch, the patch's folder and the image's line. */
typedef struct OraclesUiGameTexts {
    const char *over, *title, *state;
    const char *credit;        /* a fan game's credit line (oracles_home_credit), NULL for none */
    int patched;
    char rom_file[ORACLES_HOME_TEXT_LENGTH], rom_folder[ORACLES_HOME_TEXT_LENGTH * 4], rom_status[ORACLES_HOME_TEXT_LENGTH];
    char patch_file[ORACLES_HOME_TEXT_LENGTH], patch_folder[ORACLES_HOME_TEXT_LENGTH * 4], patch_status[ORACLES_HOME_TEXT_LENGTH];
    char image_status[ORACLES_HOME_TEXT_LENGTH];
    char save_file[ORACLES_HOME_TEXT_LENGTH], save_line[ORACLES_HOME_TEXT_LENGTH];
    /* Save's actions, its note (empty: none), its status and the status's second line (NULL: none). */
    const char *save_actions[ORACLES_PAGE_SAVE_ACTIONS];
    const char *save_note, *save_status, *save_status2;
    const char *rom_note, *rom_hotkeys_note, *play_note;
    /* An Oracle with its original ROM (`european`): on Cartridge's own rows the Editions link, its explanation (16:9) and
     * its summary; Cartridge › Editions open (`editions`, `section` its name), its three rows alone: each edition's file,
     * folder (empty without a file) and status, its buttons (Choose…, or Change… and Remove); a translation's row empty and
     * highlighted, its help in the folder's place (`edition_help`), italic.  Its Language row, or a fan
     * game's (`languages`): the languages shown, in order, `language_count` of them in lines of `language_columns` in 16:9
     * (an Oracle's four, a fan game's three; 4:3 four); its explanation, and its note, empty in English (US). */
    int european, editions, languages;
    const char *section;
    const char *editions_explanation;
    char editions_summary[128];
    int editions_dot;          /* an edition orange or red: the Editions row's dot before the summary, in its worst tone */
    char edition_file[ORACLES_PAGE_EDITIONS][ORACLES_HOME_TEXT_LENGTH], edition_folder[ORACLES_PAGE_EDITIONS][ORACLES_HOME_TEXT_LENGTH * 4];
    char edition_status[ORACLES_PAGE_EDITIONS][ORACLES_HOME_TEXT_LENGTH];
    int edition_help[ORACLES_PAGE_EDITIONS];
    unsigned edition_buttons[ORACLES_PAGE_EDITIONS];
    const char *edition_button_labels[ORACLES_PAGE_EDITIONS][2];
    int language_order[ORACLES_PAGE_LANGUAGES], language_count, language_columns;
    const char *language_explanation;
    char language_note[ORACLES_HOME_TEXT_LENGTH];
    /* A fan game made on the two European ROMs joined (`joined`): a row for each, Ages' and Seasons', in Base ROM's
     * place, its label, file and status, and where it is set (empty: Choose… in its place); the lines under the image's. */
    int joined;
    const char *joined_labels[2], *joined_from[2];
    char joined_file[2][ORACLES_HOME_TEXT_LENGTH], joined_status[2][ORACLES_HOME_TEXT_LENGTH];
    unsigned image_notes;
    char image_note[ORACLES_PAGE_IMAGE_NOTES][ORACLES_HOME_TEXT_LENGTH];
    /* Advance Shop (`advance_shop_row`): Off or On (`advance_shop`), its explanation. */
    int advance_shop_row, advance_shop;
    const char *advance_shop_explanation;
    /* The highlighted row, which a page taller than its room keeps in sight, and the page's kept scroll
     * (nav->game_scroll, oracles_ui_game_follow). */
    unsigned row;
    float scroll;
} OraclesUiGameTexts;

typedef struct OraclesUiGameLayout {
    OraclesUiPageHead head;
    OraclesUiBox panel;
    OraclesUiLine label_rom, label_patch, label_save;   /* "ROM", or "Base ROM" and "Patch" */
    OraclesUiLine label_editions, label_language;      /* "Editions", "Language" */
    /* Each row's highlight, the pointer's target; no Patch row but a fan game's, no European ROM row but an Oracle's
     * with its original ROM, no Language row but that Oracle's and a fan game's, no Seasons ROM row but Oracles Combined's.  They keep their heights whatever the
     * choices and the highlight. */
    OraclesUiBox rows[ORACLES_GAME_ROWS];
    OraclesUiLine rom_file, rom_folder, rom_button, rom_button_dot;
    OraclesUiWrapped rom_status, rom_note, rom_hotkeys_note;   /* broken into lines in the file's column */
    OraclesUiBox rom_dot;
    /* Editions: its explanation (16:9), its summary and its arrow at the row's right (4:3: from the values' column).
     * Cartridge › Editions: each edition's label (on two lines where it is long), file, folder (its line kept without a
     * file), status, and its buttons with their dots, each button's box the pointer's target.  Language: the languages
     * shown framed, each as wide, in their order (`languages` by a language's index, zero for those not shown), in 16:9
     * on lines of language_columns, its explanation and its note (its line kept in English (US)) under them; in 4:3 its
     * label at the left of four columns, and one line under them across the row, the note while there is one (the
     * explanation's line then zero), else the explanation (the note's zero).  A line of frames is as tall as its tallest
     * name (日本語 takes its font's height). */
    OraclesUiWrapped editions_explanation;
    OraclesUiLine editions_summary;
    OraclesUiBox editions_arrow, editions_link;
    OraclesUiBox editions_dot;   /* zero without texts' editions_dot: 16:9 left of the summary, 4:3 at the values' column, the summary after it */
    OraclesUiWrapped edition_labels[ORACLES_PAGE_EDITIONS];
    OraclesUiLine edition_files[ORACLES_PAGE_EDITIONS], edition_folders[ORACLES_PAGE_EDITIONS], edition_statuses[ORACLES_PAGE_EDITIONS];
    OraclesUiLine edition_buttons[ORACLES_PAGE_EDITIONS][2], edition_button_dots[ORACLES_PAGE_EDITIONS][2];
    OraclesUiBox edition_dots[ORACLES_PAGE_EDITIONS], edition_button_boxes[ORACLES_PAGE_EDITIONS][2];
    OraclesUiOptionLayout languages[ORACLES_PAGE_LANGUAGES];
    OraclesUiLine language_explanation, language_note;
    /* Patch: its status broken into lines beside its dot, the image's line, and the lines under it. */
    OraclesUiLine patch_file, patch_button, patch_button_dot, patch_folder, image_status;
    OraclesUiWrapped patch_status;
    OraclesUiBox patch_dot, image_dot;
    OraclesUiLine image_notes[ORACLES_PAGE_IMAGE_NOTES];
    /* Oracles Combined's European ROMs, in rows[ORACLES_ROW_ROM] and rows[ORACLES_ROW_JOINED]: each label on its lines
     * in the labels' column, the file, Choose… and its dot or where it is set at the right, the status beside its dot;
     * 4:3 lays Choose… out, not drawn, where it is set. */
    OraclesUiWrapped joined_labels[2];
    OraclesUiLine joined_files[2], joined_from[2], joined_buttons[2], joined_button_dots[2], joined_status[2];
    OraclesUiBox joined_dots[2];
    /* Save: its file and its actions with their dots on the first line, each action's box the pointer's target; the line
     * about it; the note, wrapped in 16:9 and on one line in 4:3, or the status beside its dot, its second line under
     * it, in the note's place (4:3: in the line's too). */
    OraclesUiLine save_file, save_line, save_buttons[ORACLES_PAGE_SAVE_ACTIONS], save_button_dots[ORACLES_PAGE_SAVE_ACTIONS];
    OraclesUiBox save_button_boxes[ORACLES_PAGE_SAVE_ACTIONS], save_dot;
    OraclesUiWrapped save_note, save_status, save_status2;
    OraclesUiLine play_note, play, play_dot;
    /* Advance Shop: its label, its explanation (16:9 left of its choices, wrapped; 4:3 on a line across the row under
     * them), Off and On framed, at the row's right in 16:9, from the values' column in 4:3. */
    OraclesUiLine label_advance_shop;
    OraclesUiWrapped advance_shop_explanation;
    OraclesUiOptionLayout advance_shop[2];
    /* The rows' room, the box they show in (16:9: the panel's inside, 906 high at most), and how far they are scrolled
     * up in it (0: they fit); every row's place is the page's, the drawing and the pointer moving them by `scroll`, as
     * Display's. */
    OraclesUiBox rows_room;
    float scroll, scroll_max;
} OraclesUiGameLayout;

extern const OraclesUiTextStyle oracles_ui_page_section, oracles_ui_page_over, oracles_ui_page_title, oracles_ui_page_state;
extern const OraclesUiTextStyle oracles_ui_row_label, oracles_ui_row_title, oracles_ui_row_path;
extern const OraclesUiTextStyle oracles_ui_row_status, oracles_ui_row_text, oracles_ui_row_note, oracles_ui_row_button;
extern const OraclesUiTextStyle oracles_ui_option_name, oracles_ui_option_size, oracles_ui_choice, oracles_ui_play;
/* 4:3's, larger for a 640x480 screen; a choice's name is a profile's, the row button's style. */
extern const OraclesUiTextStyle oracles_ui_page_section_4_3, oracles_ui_page_title_4_3, oracles_ui_page_state_4_3, oracles_ui_page_note_4_3;
extern const OraclesUiTextStyle oracles_ui_row_label_4_3, oracles_ui_row_title_4_3, oracles_ui_row_path_4_3, oracles_ui_row_text_4_3;
extern const OraclesUiTextStyle oracles_ui_row_note_4_3, oracles_ui_row_button_4_3, oracles_ui_play_4_3, oracles_ui_option_size_4_3;
extern const OraclesUiTextStyle oracles_ui_diagram_label_4_3, oracles_ui_help_4_3, oracles_ui_mod_games_4_3, oracles_ui_quality_sets_4_3;
extern const OraclesUiTextStyle oracles_ui_language_4_3;
/* An empty translation row's help, in its folder's place (16:9: oracles_ui_row_note's). */
extern const OraclesUiTextStyle oracles_ui_edition_help_4_3;
/* Cartridge's credit line, a fan game's, under the state. */
extern const OraclesUiTextStyle oracles_ui_page_credit, oracles_ui_page_credit_4_3;
/* Settings' Portable mode: its hint and its status under the row. */
extern const OraclesUiTextStyle oracles_ui_about_status, oracles_ui_about_status_4_3;
/* Display's 4:3 title, on its section's line. */
extern const OraclesUiTextStyle oracles_ui_display_title_4_3;

/* The styles a layout draws the pages in.  16:9's row_text is also its explanations', row_note its notes'; 4:3 says
 * the highlighted row's explanation in `help`, with its note in `help_note`, and has no `over` (the title's line holds
 * it: the title's style there).  `quality_sets`: what a quality sets, under its name. */
typedef struct OraclesUiPageStyles {
    const OraclesUiTextStyle *section, *over, *title, *state, *page_note;
    const OraclesUiTextStyle *row_label, *row_title, *row_path, *row_status, *row_text, *row_note, *row_button, *play;
    const OraclesUiTextStyle *option_name, *option_size, *choice, *diagram_label, *help, *help_note;
    const OraclesUiTextStyle *mod_games, *mods_empty, *mods_note, *quality_sets;
    const OraclesUiTextStyle *language;   /* Cartridge's languages, in their frames */
} OraclesUiPageStyles;
const OraclesUiPageStyles *oracles_ui_page_styles(OraclesUiLayout layout);

/* The transitions', the core's and the scaling's notes on Display; under 16:9's windows, when no line says their size is
 * reduced. */
extern const char oracles_ui_transitions_note[], oracles_ui_core_note[], oracles_ui_scaling_note[], oracles_ui_window_fit_note[];
/* Under Display's title, opened from a game: that the dimmed rows change from the home screen, the rest at once. */
extern const char oracles_ui_display_later[];
extern const char *const oracles_ui_transition_choices[2];

/* The tones of Cartridge's status lines, and its texts for the state of `nav`, `state` holding the state's line
 * (ORACLES_HOME_STATE_LENGTH bytes). */
typedef struct OraclesUiGameTones {
    OraclesTone rom, patch, image, save, joined[2], editions[ORACLES_PAGE_EDITIONS];
    OraclesTone editions_worst;   /* the worst of `editions`: the Editions row's dot */
} OraclesUiGameTones;
void oracles_ui_game_texts(const OraclesHomeNav *nav, OraclesUiGameTexts *t, char *state, OraclesUiGameTones *tones);

/* The scroll that keeps Cartridge's highlighted row in sight, moved as little as can be from nav->game_scroll, the rows
 * kept 40 px clear of the room's edges where more lies past them; 0 where the page fits. */
float oracles_ui_game_follow(const OraclesHomeNav *nav);
/* nav->game_scroll moved by `dy` scene pixels (the wheel, a drag), kept within the page's ends; 0 where it fits. */
float oracles_ui_game_scrolled(const OraclesHomeNav *nav, float dy);

/* The head of a page in `layout`, under the section's name ("Cartridge", "Display"); NULL `state`: none. */
void oracles_ui_layout_page_head(OraclesUiLayout layout, const char *section, const char *over, const char *title, const char *state,
                                 OraclesUiPageHead *out);
/* Cartridge in `layout`; 4:3 has no panel (`panel` zero), its rows the column's width. */
void oracles_ui_layout_game(OraclesUiLayout layout, OraclesUiGameTexts *texts, OraclesUiGameLayout *out);

/* The import's confirmation over Cartridge (ui_page_save_layout.c): the scene dimmed, a panel at its centre with its
 * title, the file chosen, its folder (no line when it is empty), the question and its buttons, each box the pointer's target: over a save, whether
 * to replace it (Replace, Cancel), the game with mods' own save too when it has one; without one, whether to take the
 * file (Import, Cancel), in the same box. */
typedef struct OraclesUiImportLayout {
    OraclesUiBox backdrop, panel;
    OraclesUiLine title, file, folder;
    char file_text[ORACLES_HOME_TEXT_LENGTH], folder_text[ORACLES_HOME_TEXT_LENGTH * 4];   /* fitted to the panel */
    OraclesUiWrapped question;
    const char *question_text, *label_texts[2];
    OraclesUiBox buttons[2];
    OraclesUiLine labels[2];
} OraclesUiImportLayout;

extern const char oracles_ui_import_title[];
/* Its styles in `layout`: the title's, the question's and the buttons'. */
const OraclesUiTextStyle *oracles_ui_import_style(OraclesUiLayout layout, int part);
/* `replace`: 1 when the game has a save, which the file replaces; 2 when the game with mods has a save, a savestate or
 * mods' data (NAME.mods.*), which go to Backups too. */
void oracles_ui_layout_import(OraclesUiLayout layout, const char *file, const char *folder, int replace, OraclesUiImportLayout *out);

/* The texts of Display. */
typedef struct OraclesUiDisplayTexts {
    const char *section;                  /* "Display", "Display › Advanced", "Display › Picture" or "Display › Text" */
    int advanced;                         /* the Advanced rows in place of Display's own, and no Advanced under the diagram */
    int picture;                          /* the Picture rows in their place, the same */
    int far_size;                         /* Far size among them, where far is fitted to the screen */
    int text_page;                        /* the Text rows in place of Display's own, the preview in the diagram's place */
    int panels_page;                      /* the Panels rows, the same; `preview` then the panels' */
    const char *over, *title;           /* no state line: the profile is Display's first row */
    char window_names[4][32], window_sizes[4][48];
    const char *window_note;
    char window_reduced[ORACLES_HOME_TEXT_LENGTH];   /* empty when the window fits the screen */
    const char *window_fit;               /* 16:9's line under the windows: window_reduced, or oracles_ui_window_fit_note */
    int window_size_length[4];            /* the characters each window's size line keeps room for */
    const char *profile_note;             /* from a game, oracles_display_pause_reason, as the other notes below it names */
    char quality_sets[ORACLES_DISPLAY_QUALITIES + 1][32];   /* "Far · Fast", ..., "By hand" */
    char quality_text[ORACLES_HOME_TEXT_LENGTH];             /* the quality in effect, said in full */
    const char *quality_note;
    int later;                            /* opened from a game: the note under the title says the dimmed rows change from the home
                                           * screen */
    const char *explanations[9];          /* color correction, continuous transitions, vsync, core, the workers, the scaling, the HUD,
                                           * the screen margin, the Text link */
    int floating;                         /* HUD on Floating: Panels under it, a line of its row in 16:9, a row of its own in 4:3 */
    unsigned row;                         /* the highlighted row, which a 4:3 page taller than its room keeps in sight */
    float scroll;                         /* 4:3: how far the rows are scrolled up, the page's kept scroll (oracles_ui_display_follow) */
    char text_summary[64];                /* beside the Text link: "Compact · Wide · Normal" */
    char panels_summary[64];              /* beside the Panels link: "Bar color · BAYX" */
    /* Display › Panels: Color's, Layout's, Opacity's, Size's and Corner's explanations (16:9) and notes (16:9 under them). */
    const char *panel_explanations[ORACLES_DISPLAY_PANEL_ROWS], *panel_notes[ORACLES_DISPLAY_PANEL_ROWS];
    char picture_summary[96];             /* beside the Picture link: "Sharp · No margin · Color off" */
    const char *picture_explanation;      /* the Picture link's */
    /* Display › Text: each row's explanation and note (empty: none), Text, Text box, Text size; the preview. */
    const char *text_explanations[ORACLES_DISPLAY_TEXT_ROWS], *text_notes[ORACLES_DISPLAY_TEXT_ROWS];
    OraclesDisplayTextPreview preview;
    const char *view_explanation;
    /* Under View's explanation, Core's, the transitions', Vsync's and the workers': their notes, from a game why they are
     * dimmed (NULL: none; Vsync's always, live from a game). */
    const char *view_note, *core_note, *transitions_note, *vsync_note, *workers_note;
    char workers_names[3][16];            /* "Auto · 2", "1", "2" */
    char scaling_sizes[2][24];            /* the image's size in fullscreen with Sharp, with Fill */
    /* Display › Picture's Filter: the choice shown, whether it runs here, its explanation and note ("" for none); while it
     * has the focus, the preview of the picture through it, in the diagram's place (16:9) or right of the rows (4:3), and
     * its caption. */
    int filter, filter_ok, filter_preview;
    const char *filter_explanation, *filter_note;
    char filter_caption[96];
    const char *flashes_explanation, *flashes_note;   /* Flashes': from a game, its note says it applies at once ("": none) */
    const char *sound_explanation, *sound_note;       /* Sound's, its note on Fast or from a game ("": none) */
    int sound_live;                                   /* Sound changes something (Accurate): else dimmed */
    const char *music_explanation, *music_note;       /* Music's, its note from a game ("": none) */
    const char *camera_explanation, *camera_note;   /* Camera's, and its note (NULL: none) where it has no effect */
    /* Display › Picture's Menus & scenes, Far size, Unvisited rooms and Screen edge: their explanations and notes (empty:
     * none). */
    const char *size_explanations[4];
    char size_notes[4][ORACLES_HOME_TEXT_LENGTH];
    char profile_sizes[ORACLES_PROFILES][24], view_sizes[3][24];   /* the sizes of the screen's shape, Enhanced's at the view chosen */
    float diagram_box_w;                  /* the diagram's box, the screen's shape at its height (0: 16:9's) */
    float diagram_w, diagram_h;           /* the window drawn in the diagram's box */
    char diagram_label[ORACLES_HOME_TEXT_LENGTH];
    int window_one;                       /* every window comes to one size here: the Window row dimmed and inert */
    const char *help, *help_note;         /* 4:3: the highlighted row's explanation and its note (NULL: none), short, in the header */
    char help_text[ORACLES_HOME_TEXT_LENGTH];              /* `help` when made: Quality's */
    char help_note_text[ORACLES_HOME_TEXT_LENGTH + 1];     /* `help_note` when made: the diagram's line and a period, View's far note */
} OraclesUiDisplayTexts;

/* Tests only: Display › Picture's rows' room in 16:9 made `h` high, to scroll rows that fit; 0 gives it back its own,
 * 896, the panel above the hints' line. */
void oracles_ui_picture_room_for_tests(float h);
/* Display's texts for the state of `nav`. */
void oracles_ui_display_texts(const OraclesHomeNav *nav, OraclesUiDisplayTexts *t);
/* Panels' line in 16:9, its label 22 px Alegreya Sans, its choices 22 px Marcellus. */
extern const OraclesUiTextStyle oracles_ui_panels_choice;
/* 4:3, and Display › Picture in 16:9: the scroll that keeps the highlighted row in sight, moved as little as can be from
 * nav->display_scroll, the rows kept 40 px clear of the room's edges where more lies past them; 0 where the page fits. */
float oracles_ui_display_follow(const OraclesHomeNav *nav);
/* The same pages: nav->display_scroll moved by `dy` scene pixels (the wheel, a drag), kept within the page's ends; 0
 * where it fits. */
float oracles_ui_display_scrolled(const OraclesHomeNav *nav, float dy);
/* A press over Display's scrolling rows: a tap until the pointer goes a 40th of the window's height from where it was
 * pressed (12 points at 480, as the achievements' list counts), straight, the moves back and forth not added up; a drag
 * from then on, whose release clicks nothing. */
typedef struct OraclesUiDisplayDrag {
    float press_y;
    int dragged;
} OraclesUiDisplayDrag;
void oracles_ui_display_drag_start(OraclesUiDisplayDrag *drag, float y);
int oracles_ui_display_drag_moved(OraclesUiDisplayDrag *drag, float y, float window_h);
/* oracles_ui_display_hit's option for a row under one of the room's faded edges: hovered, it takes nothing; clicked, it
 * comes into sight (oracles_display_reveal) rather than act. */
#define ORACLES_UI_DISPLAY_FADED (-2)

typedef struct OraclesUiDisplayLayout {
    OraclesUiPageHead head;                          /* 4:3: its section alone, the title on its line in `title` */
    OraclesUiLine title;
    char title_text[ORACLES_HOME_TEXT_LENGTH];
    OraclesUiBox diagram, diagram_window;
    OraclesUiLine diagram_label;
    OraclesUiBox panel;
    /* Profile, Quality, Window, View, HUD, Text, Picture, or Core, Continuous transitions, Vsync, Neighbour workers, Camera,
     * or Scaling, Screen margin, Color correction, Far size, Menus & scenes, or Text, Text box, Text size, Text speed; zero
     * for the rows not shown.  Advanced is its own highlight, its label and arrow in it: under the diagram in 16:9, a
     * framed button beside it in 4:3; `link` is ORACLES_DISPLAY_ADVANCED on Display's own rows, ORACLES_DISPLAY_ROWS on
     * the other pages, which have none. */
    OraclesUiWrapped labels[ORACLES_DISPLAY_ROWS];
    OraclesUiBox rows[ORACLES_DISPLAY_ROWS];         /* each row's highlight, the pointer's target */
    unsigned link;
    OraclesUiLine advanced_label;
    OraclesUiBox advanced_arrow;                     /* a triangle pointing right, in this box */
    OraclesUiOptionLayout profiles[ORACLES_PROFILES];
    OraclesUiLine profile_note;
    /* Quality's choices, what each sets under its name, Custom's last, laid out whether it shows or not; 16:9 says the
     * quality in effect and its note under them. */
    OraclesUiOptionLayout qualities[ORACLES_DISPLAY_QUALITIES + 1];
    OraclesUiLine quality_text, quality_note;
    OraclesUiOptionLayout windows[4];
    /* 16:9: under the diagram's line, Window's note and the line on its size, two lines kept for the latter. */
    OraclesUiWrapped window_note, window_reduced;
    OraclesUiLine window_one;                        /* 4:3: in the windows' place, that they come to one size; else zero */
    OraclesUiLine transitions_note, core_note, scaling_note, vsync_note, workers_note, view_note;
    OraclesUiWrapped page_note;                      /* under the title, none unless `later`: two lines in 16:9's column, one in 4:3 */
    OraclesUiOptionLayout views[3];
    OraclesUiWrapped view_explanation;
    OraclesUiOptionLayout transitions[2];
    OraclesUiWrapped explanations[9];
    OraclesUiOptionLayout colour[2], vsync[3], core[2], workers[3], scaling[2];   /* each scaling with its size */
    OraclesUiOptionLayout hud[ORACLES_DISPLAY_HUDS];   /* 16:9 by their short names, 4:3 by their own */
    /* Panels, the link to Display › Panels: in 16:9 its label, its summary and its arrow (a triangle pointing right in
     * `panels_arrow`) on a line under HUD's choices, rows[ORACLES_DISPLAY_PANELS] its highlight, `panels_link` the
     * summary's and the arrow's box; in 4:3 a row of its own, its summary and arrow as Text's. */
    OraclesUiLine panels_label, panels_summary;
    OraclesUiBox panels_arrow, panels_link;
    /* Display › Panels: each row's choices (Layout's with its drawing, `mini`), explanations (16:9, two lines kept) and
     * notes (16:9, under them; 4:3 says them on the help's note line). */
    OraclesUiOptionLayout panel_choices[ORACLES_DISPLAY_PANEL_ROWS][3];
    OraclesUiWrapped panel_explanations[ORACLES_DISPLAY_PANEL_ROWS];
    OraclesUiLine panel_notes[ORACLES_DISPLAY_PANEL_ROWS];
    /* 4:3, and Picture's rows in 16:9: the rows' room, the box they show in, and how far they are scrolled up in it (0:
     * they fit); every row's place is the page's, the drawing and the pointer moving them by `scroll`. */
    OraclesUiBox rows_room;
    float scroll, scroll_max;
    /* The Text and Picture links: each one's summary and its arrow at the right of its row, both in `text_link` or
     * `picture_link`, the summary's box; Picture's explanation (16:9). */
    OraclesUiLine text_summary, picture_summary;
    OraclesUiBox text_arrow, text_link, picture_arrow, picture_link;
    OraclesUiWrapped picture_explanation;
    /* Display › Text: Text's, Text box's, Text size's and Text speed's choices, their explanations (16:9, two lines kept)
     * and notes (16:9, under them; 4:3 says them on the help's note line). */
    OraclesUiOptionLayout text[2], text_box[2], text_size[ORACLES_DISPLAY_TEXT_SIZES], text_speed[2];
    OraclesUiWrapped text_explanations[ORACLES_DISPLAY_TEXT_ROWS];
    OraclesUiLine text_notes[ORACLES_DISPLAY_TEXT_ROWS];
    /* Its preview: all of it (16:9: the frame, its label and its note under it; 4:3: the frame, its label and note at its
     * right, at its bottom), the band's frame, the status bar's band in it, the box and its arrow (a triangle pointing
     * down in this box), the box's text from (text_x, text_y) at `pixel` scene pixels a game pixel: the band fitted to
     * the frame, which the drawing puts on the output's pixels (oracles_ui_text_preview_pixels). */
    OraclesUiBox preview, preview_frame, preview_hud, preview_box, preview_arrow;
    /* With Floating, no band (preview_hud zero) but the panels over the world as the game draws them, at the band's scale
     * from the frame's inside (half of it in Near and with Small): the hearts' at the top left with fifteen hearts on two
     * rows, the rupees' at the top right with their green and their ink, and B's and A's at the bottom left, or the pad's
     * six tiles (Display › Panels with the item hotkeys), each with its item's ink and its key's badge, in ABXY's or
     * BAYX's places, the keyboard's block, or at the bottom right; each piece on whole scene pixels, `preview_panel_count`
     * of them.  A badge's name is preview.badges[preview_badge_names[i]], red for B and A, on two lines for a pad's LB
     * and RB, in a font of preview_badge_font; the corners' steps (the first `preview_step` scene pixels in from their
     * edge, the next to `preview_step2`) and the edge's width. */
    OraclesUiBox preview_panels[8], preview_hearts[15], preview_money[2], preview_inks[6], preview_badges[6];
    unsigned preview_panel_count;
    int preview_badge_names[6], preview_badge_red[6], preview_badge_lines[6];
    float preview_panel_edge, preview_step, preview_step2, preview_badge_font, preview_badge_line;
    float text_x, text_y, pixel;
    OraclesUiLine preview_label, preview_note;
    OraclesUiOptionLayout margin[ORACLES_DISPLAY_MARGINS];   /* 16:9: above its explanation, from the row's left */
    OraclesUiOptionLayout camera[2];
    /* Display › Picture's Menus & scenes, Far size, Unvisited rooms and Screen edge: their choices, explanations (16:9, two
     * lines kept) and notes (16:9, under them; 4:3 says them on the help's note line). */
    OraclesUiOptionLayout menus[2], far_size[2], unvisited[ORACLES_DISPLAY_UNVISITED_CHOICES], screen_edge[ORACLES_DISPLAY_SCREEN_EDGES];
    OraclesUiWrapped size_explanations[4];
    OraclesUiLine size_notes[4];
    OraclesUiWrapped camera_explanation;              /* 16:9 */
    OraclesUiLine camera_note;                        /* 16:9: under its explanation */
    OraclesUiLine help, help_note;                   /* 4:3: in the header, the highlighted row's explanation and its note */
    /* Display › Picture's Filter: its value framed, the arrows' places either side (each a triangle in its `_arrow` box),
     * the name and the eight marks under it; its explanation (16:9, two lines kept) and note (16:9: under it).  The
     * preview's frame and its caption under it. */
    OraclesUiBox filter_value, filter_prev, filter_next, filter_prev_arrow, filter_next_arrow, filter_marks[ORACLES_DISPLAY_FILTERS];
    OraclesUiLine filter_name, filter_note;
    OraclesUiWrapped filter_explanation;
    /* Display › Picture's Flashes: Original and Soft, its explanation (16:9, two lines kept) and its note (16:9, under it). */
    OraclesUiOptionLayout flashes[2];
    OraclesUiWrapped flashes_explanation;
    OraclesUiLine flashes_note;
    /* Display › Advanced's Sound: Clean and Console, its explanation (16:9, two lines kept) and its note (16:9, under it). */
    OraclesUiOptionLayout sound[2];
    OraclesUiWrapped sound_explanation;
    OraclesUiLine sound_note;
    /* Its Music: Original and Soundtrack, the same. */
    OraclesUiOptionLayout music[2];
    OraclesUiWrapped music_explanation;
    OraclesUiLine music_note;
    OraclesUiBox filter_preview;
    OraclesUiWrapped filter_caption;
} OraclesUiDisplayLayout;

/* The filter's preview: 432x243 in the diagram's place in 16:9, 376x282 right of the rows from (1000, 420) in 4:3. */
#define ORACLES_UI_FILTER_PREVIEW_W 432.0f
#define ORACLES_UI_FILTER_PREVIEW_H 243.0f
#define ORACLES_UI_FILTER_PREVIEW_W_4_3 376.0f
#define ORACLES_UI_FILTER_PREVIEW_H_4_3 282.0f

/* The diagram's box in 16:9, the screen's shape at its height (texts->diagram_box_w its width); 4:3 draws it and its
 * window at half these, rounded. */
#define ORACLES_UI_DIAGRAM_W 432.0f
#define ORACLES_UI_DIAGRAM_H 243.0f

extern const OraclesUiTextStyle oracles_ui_diagram_label;

void oracles_ui_layout_display(OraclesUiLayout layout, const OraclesUiDisplayTexts *texts, OraclesUiDisplayLayout *out);

/* Display's rows the Text page shares (ui_page_text_layout.c).  16:9: a row of choices, its explanation wrapped beside
 * them, `explanation_h` tall at least, its notes under it, centred on the row; returns the row's height.  4:3: a row,
 * its label wrapped in its column and `content_h` of values, both centred in it, 100 tall at least, returning the values'
 * top; a row of options framed, returning its bottom. */
float oracles_ui_display_row(float x, float y, float w, const char *label, float label_x, const char *explanation, float explanation_h,
                             const char *const *notes, int note_count, const char *const *names, const char *const *sizes, unsigned count,
                             OraclesUiWrapped *label_out, OraclesUiWrapped *explanation_out, OraclesUiLine *const *notes_out,
                             OraclesUiOptionLayout *options, OraclesUiBox *row);
float oracles_ui_display_row_4_3(float y, const char *label, float content_h, OraclesUiWrapped *label_out, OraclesUiBox *row);
float oracles_ui_display_options_row_4_3(float y, unsigned row, const char *const *names, const char *const *sizes, const int *size_lengths,
                                         unsigned count, OraclesUiOptionLayout *options, OraclesUiDisplayLayout *out);
/* The same rows, a drawing `mini` square right of each choice's name (OraclesUiOptionLayout's mini). */
float oracles_ui_display_row_mini(float x, float y, float w, const char *label, float label_x, const char *explanation, float explanation_h,
                                  const char *const *notes, int note_count, const char *const *names, const char *const *sizes, unsigned count, float mini,
                                  OraclesUiWrapped *label_out, OraclesUiWrapped *explanation_out, OraclesUiLine *const *notes_out,
                                  OraclesUiOptionLayout *options, OraclesUiBox *row);
float oracles_ui_display_options_row_4_3_mini(float y, unsigned row, const char *const *names, const char *const *sizes, const int *size_lengths,
                                              unsigned count, float mini, OraclesUiOptionLayout *options, OraclesUiDisplayLayout *out);
/* The Text link among Display's rows, from `y`: 16:9 in the panel's values from `x`, `w` wide, its label at `label_x`;
 * 4:3 in the rows' column.  Returns the row's height (16:9) or its bottom (4:3). */
float oracles_ui_text_link_16_9(const OraclesUiDisplayTexts *t, float x, float y, float w, float label_x, OraclesUiDisplayLayout *out);
float oracles_ui_text_link_4_3(const OraclesUiDisplayTexts *t, float y, OraclesUiDisplayLayout *out);
/* The Picture link the same, under the Text link. */
float oracles_ui_picture_link_16_9(const OraclesUiDisplayTexts *t, float x, float y, float w, float label_x, OraclesUiDisplayLayout *out);
float oracles_ui_picture_link_4_3(const OraclesUiDisplayTexts *t, float y, OraclesUiDisplayLayout *out);
/* Display › Text: 16:9 its preview in the left column from `preview_y`, its rows in the panel's values from (x, y), `w`
 * wide, their labels at `label_x`, returning the rows' bottom; 4:3 its preview from the rows' top, its rows under it. */
float oracles_ui_text_page_16_9(const OraclesUiDisplayTexts *t, float preview_y, float x, float y, float w, float label_x, OraclesUiDisplayLayout *out);
void oracles_ui_text_page_4_3(const OraclesUiDisplayTexts *t, OraclesUiDisplayLayout *out);
/* Display › Panels the same: its preview (the panels alone, in a frame of at most 520x293, 300x170 in 4:3), its five
 * rows; and the Panels link's row in 4:3, returning its bottom. */
float oracles_ui_panels_page_16_9(const OraclesUiDisplayTexts *t, float preview_y, float x, float y, float w, float label_x, OraclesUiDisplayLayout *out);
void oracles_ui_panels_page_4_3(const OraclesUiDisplayTexts *t, OraclesUiDisplayLayout *out);
float oracles_ui_panels_link_4_3(const OraclesUiDisplayTexts *t, float y, OraclesUiDisplayLayout *out);
/* The preview as drawn, on the output's whole pixels, in a frame of `frame` output pixels where the band fits it at
 * `unit` output pixels a box's pixel.  At one output pixel or more, the band fills the frame and the box takes its place
 * in it, `pixel` = `unit` output pixels a pixel; under one, the box's pixel is one output pixel, the band's
 * scale_den / scale_num, and the frame shows the band's bottom around the box, the box centred, or from the frame's left
 * where its text is wider than the frame, the band whole and centred where it is smaller (`letterbox`).  `clip`, the
 * frame on whole pixels, what is drawn; the band, its status bar and the box unclipped, in output pixels. */
typedef struct OraclesUiTextPreviewPixels {
    OraclesUiBox clip, view, hud, box;
    float pixel;
    int letterbox;
} OraclesUiTextPreviewPixels;
void oracles_ui_text_preview_pixels(const OraclesDisplayTextPreview *p, OraclesUiBox frame, float unit, OraclesUiTextPreviewPixels *out);
/* The box, its text and its arrow at one of the game's pixels a pixel, box_w x box_h pixels from `out`, a row box_w,
 * `colors` its ground, its text's ink and its arrow (0xAARRGGBB): its width. */
#define ORACLES_UI_PREVIEW_PICTURE_W (ORACLES_DISPLAY_SAMPLE_W + 16u)
#define ORACLES_UI_PREVIEW_PICTURE_H 40u
int oracles_ui_text_preview_picture(const OraclesDisplayTextPreview *p, const uint32_t colors[3], uint32_t *out);

/* Mods: the folder's row, each mod's row (its switch and its knob, its name, its games, its line and that line's dot),
 * the count and the note under the list, on Android the Save row, Play.  The texts are the layout's, fitted to their
 * room.  Six mods show at once in 16:9, three in 4:3 (on Android, whose Save row takes the room of one, five and two):
 * past those, the list shows those around the highlighted row. */
#define ORACLES_UI_MODS_SHOWN 6
#define ORACLES_UI_MODS_SHOWN_4_3 3
typedef struct OraclesUiModLayout {
    unsigned index;                        /* the mod's in the list */
    OraclesUiBox row, toggle, knob, dot;
    OraclesUiLine name, games, line;
    char name_text[ORACLES_HOME_MOD_NAME], games_text[64], line_text[ORACLES_HOME_TEXT_LENGTH];
} OraclesUiModLayout;

typedef struct OraclesUiModsLayout {
    OraclesUiPageHead head;
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiBox panel;
    OraclesUiLine label_folder, label_mods;
    OraclesUiBox folder_row;
    OraclesUiLine folder_path, folder_line, folder_button, folder_button_dot;
    char folder_text[ORACLES_HOME_TEXT_LENGTH * 4];
    OraclesUiWrapped folder_lines;         /* 4:3: the path broken anywhere, on two lines at most, folder_path its first; 16:9: none */
    OraclesUiWrapped empty;                /* when no mod is found */
    unsigned shown;
    OraclesUiModLayout mods[ORACLES_UI_MODS_SHOWN];
    OraclesUiLine count;
    char count_text[ORACLES_HOME_TEXT_LENGTH];
    OraclesUiWrapped note;
    /* Android's Save row (save_row's height 0 elsewhere): its label, Export save with mods… and its dot at the right; in
     * 16:9 beside them, in 4:3 under them, its note (save_note_text, wrapped in 16:9, on one line in 4:3), or the
     * export's status (save_status_text, its tone save_tone) beside its dot. */
    OraclesUiBox save_row, save_dot;
    OraclesUiLine label_save, save_button, save_button_dot;
    OraclesUiWrapped save_note, save_status;
    const char *save_note_text, *save_status_text;
    OraclesTone save_tone;
    OraclesUiBox list, play_row;
    OraclesUiLine play_note, play, play_dot;
    const char *play_note_text;
} OraclesUiModsLayout;

extern const OraclesUiTextStyle oracles_ui_mod_games;

void oracles_ui_layout_mods(OraclesUiLayout layout, const OraclesHomeNav *nav, OraclesUiModsLayout *out);

/* Cheats (ui_page_cheats.c), and Settings as it: the head and the note on the save under the title (16:9: in the head's column, wrapped;
 * 4:3: one line), a second note under it in the warning's tone (zero when none), each row's label and its two choices,
 * or an action or two; 16:9 has the panel, each row's explanation beside its choices (or actions) and each row's
 * highlight the value's cell, 4:3 the whole row and the highlighted row's explanation and note under the rows (`help`,
 * `help_note`).  Under a row (Settings' Portable mode and Saves folder, the RetroAchievements account), its hint and its
 * status beside its dot, across the row (zero when none).  Under the rows, a line under a rule (Achievements' page; zero when none).  Four rows at most
 * (RetroAchievements' page). */
#define ORACLES_UI_LIST_ROWS 4
typedef struct OraclesUiCheatsLayout {
    OraclesUiPageHead head;
    OraclesUiWrapped note, note2;
    OraclesUiBox panel;
    OraclesUiLine labels[ORACLES_UI_LIST_ROWS];
    OraclesUiBox rows[ORACLES_UI_LIST_ROWS];
    OraclesUiWrapped explanations[ORACLES_UI_LIST_ROWS];
    OraclesUiOptionLayout choices[ORACLES_UI_LIST_ROWS][2];
    /* An action row's button and its dot (the pointer's target), after its value in 4:3; its second one after it (zero
     * when none). */
    OraclesUiLine actions[ORACLES_UI_LIST_ROWS], action_dots[ORACLES_UI_LIST_ROWS], values[ORACLES_UI_LIST_ROWS];
    OraclesUiBox action_boxes[ORACLES_UI_LIST_ROWS];
    OraclesUiLine second_actions[ORACLES_UI_LIST_ROWS], second_action_dots[ORACLES_UI_LIST_ROWS];
    OraclesUiBox second_action_boxes[ORACLES_UI_LIST_ROWS];
    OraclesUiLine help, help_note;
    const char *help_text, *help_note_text;   /* the page's help, its note */
    /* Under each row, its hint and its status beside its dot (zero when none). */
    OraclesUiWrapped hints[ORACLES_UI_LIST_ROWS], statuses[ORACLES_UI_LIST_ROWS];
    OraclesUiBox status_dots[ORACLES_UI_LIST_ROWS];
    OraclesUiBox below_rule;
    OraclesUiLine below;
    /* Settings' About block (`about.shown`), under its rows. */
    struct OraclesUiAboutBlock {
        int shown;
        OraclesUiBox rule, row, link;   /* the line along its top, the highlight, Licences' pointer target */
        OraclesUiLine label, title, source, credits, licences, dot, list;
        char title_text[ORACLES_HOME_TEXT_LENGTH], source_text[ORACLES_HOME_TEXT_LENGTH];
    } about;
    /* 4:3 Settings: the room its rows, the help and the About block show in, from the rows' top to 32 above the key
     * hints, and how far they are scrolled up in it (0: they fit); every place is the page's, the drawing and the
     * pointer moving them by `scroll`.  Zero elsewhere. */
    OraclesUiBox room;
    float scroll, scroll_max;
} OraclesUiCheatsLayout;

/* A page of rows laid out as Cheats: its head, its notes, and each row's label (16:9: `labels_tall`, one that may take
 * two lines, 14 under the row's top in lines of 29), explanation (16:9's) and its two choices, or its action and a second
 * one (NULL: none), 20 apart (4:3: 24, its value before them); 4:3's help, the highlighted row's explanation and note;
 * under each row, its hint and its status, NULL for none; under the rows, `below` under a rule, NULL for none.
 * `centred`: an explanation shorter than its two lines centred in them, else at their top. */
typedef enum OraclesUiListRowKind { ORACLES_UI_LIST_CHOICES, ORACLES_UI_LIST_ACTION } OraclesUiListRowKind;
typedef struct OraclesUiListPage {
    const char *section, *over, *title, *note, *note2;
    unsigned rows;
    const char *labels[ORACLES_UI_LIST_ROWS];
    char explanations[ORACLES_UI_LIST_ROWS][ORACLES_HOME_TEXT_LENGTH];
    const OraclesUiTextStyle *explanation_styles[ORACLES_UI_LIST_ROWS];   /* NULL: the rows' text's */
    OraclesUiListRowKind kinds[ORACLES_UI_LIST_ROWS];
    const char *const *choices[ORACLES_UI_LIST_ROWS];
    const char *actions[ORACLES_UI_LIST_ROWS], *second_actions[ORACLES_UI_LIST_ROWS], *values[ORACLES_UI_LIST_ROWS];
    int labels_tall[ORACLES_UI_LIST_ROWS];
    int fitted[ORACLES_UI_LIST_ROWS];   /* a path: the row's explanation (16:9) and hint (4:3) on one line, shortened in its middle */
    const char *help, *help_note;
    const char *hints[ORACLES_UI_LIST_ROWS], *statuses[ORACLES_UI_LIST_ROWS], *below;
    int centred;
} OraclesUiListPage;
void oracles_ui_layout_list(OraclesUiLayout layout, const OraclesUiListPage *page, OraclesUiCheatsLayout *out);

void oracles_ui_layout_cheats(OraclesUiLayout layout, const OraclesHomeNav *nav, OraclesUiCheatsLayout *out);
/* Settings (ui_page_nav.h), laid out as Cheats with its rows and no note, then its About block: in 16:9 in the panel, 20
 * under the rows, its label in the labels' column and the rest in a highlight beside it; in 4:3 under the help, 16
 * under it, the whole block the highlight, all of it in a room that ends 32 above the key hints, scrolled by
 * nav->about_scroll when taller.  `version` ("v1.5.0") after the product's name, `repository` ("thibautbus/top") after
 * the source's line. */
void oracles_ui_layout_about(OraclesUiLayout layout, const OraclesHomeNav *nav, const char *version, const char *repository, OraclesUiCheatsLayout *out);
/* 4:3: the scroll that keeps Settings' highlighted place (a row, or the About block for Licences) in sight, moved as
 * little as can be from nav->about_scroll, kept 40 px clear of the room's edges where more lies past them; 0 where the
 * page fits, and in 16:9. */
float oracles_ui_about_follow(const OraclesHomeNav *nav);
/* 4:3: nav->about_scroll moved by `dy` scene pixels (the wheel, a drag), kept within the page's ends; 0 where it fits. */
float oracles_ui_about_scrolled(const OraclesHomeNav *nav, float dy);

/* `text` broken into lines of at most `width`, the first at (x, y). */
void oracles_ui_wrap(const OraclesUiTextStyle *style, const char *text, float width, float x, float y, OraclesUiWrapped *out);
/* The same, as text-wrap: pretty breaks it in the browser: a last line of a single word takes the word before it. */
void oracles_ui_wrap_pretty(const OraclesUiTextStyle *style, const char *text, float width, float x, float y, OraclesUiWrapped *out);
/* The length of the next piece of `text` a line may end after. */
size_t oracles_ui_wrap_piece(const char *text);

/* `text` into `out`, shortened in its middle with an ellipsis when wider than `width` or longer than `out`, so that its
 * end, a path's last folder, stays.  Each text is elided once: the last few are kept. */
void oracles_ui_fit(const OraclesUiTextStyle *style, const char *text, float width, char *out, size_t capacity);
/* `length` bytes of `text` into `out`, shortened in their middle with an ellipsis when they do not hold in it. */
void oracles_ui_copy_middle(char *out, size_t capacity, const char *text, size_t length);
/* `text` into `out`, its end cut where it does not hold, on a character's boundary. */
void oracles_ui_copy_whole(char *out, size_t capacity, const char *text);
/* `text` after the text `out` holds, a space between them when it holds one, shortened in its middle with an ellipsis
 * when it does not hold in the rest of `out`: whole characters, its end kept. */
void oracles_ui_append_middle(char *out, size_t capacity, const char *text);

#endif
