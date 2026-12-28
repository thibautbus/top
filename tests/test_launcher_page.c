/* Cartridge and Display (ui_page_nav.h, ui_page_layout.h): their layouts
 * against the layout reference, tests/launcher_layout_reference.json
 * (layout_reference.h), the test's argument, and their navigation.  The
 * reference's frames are 1h and 7a (an original ROM), 1i and 7b
 * (unrecognised, Enhanced chosen), 1j (refused), 2a and 7c (Enhanced at 4x,
 * reduced to 3x to fit), 2b and 7d (Faithful, fullscreen) and 2q (an
 * unrecognised ROM, Enhanced chosen), and Moonrise Regalia's pages, 1k (its
 * base ROM, its patch, its credit), 1l (no patch) and 2m (its Display, the title on two
 * lines), at 1920x1080 with the vendored fonts; Gifts of Kinomi's Cartridge at 640x480, its credit (credit cartridge
 * 640x480); and in the 4:3 layout, at
 * 1440x1080, Cartridge (10d, and Moonrise Regalia's, 10e), Display (10f, 10g
 * with View highlighted, 10o from the pause menu, 10s on a 640x480 screen,
 * where the Window row comes to one size) and its Advanced rows (10h, 10p).
 * Display's Quality on High and on Custom, highlighted, in 16:9 (11a, 11b),
 * in 4:3 (11d, 11e) and on a 640x480 screen (11g).  Advanced's Scaling, on
 * Sharp in 16:9 (13a), on Fill in 4:3 on a 640x480 screen (13b) and from the
 * pause menu (13d), and on Fill in Faithful fullscreen, the diagram filling
 * the screen (13e); Window's one size on a 640x480 screen (13c).  Cartridge's European ROM and Language rows
 * without a European ROM (14a, 14h), recognized with French chosen (14b, and in 4:3, 14d and 14e), with another file
 * (14c), and hidden with an unrecognised ROM (14i).  Display's HUD after View, on Full width and on Original (19a,
 * 19b), in 4:3 (19c) and at 640x480 (19d), from the pause menu (19e, 19f) and in Faithful (19g).  Advanced's Screen
 * margin, a state of the prototype the canvas does not draw: in 16:9 (margin), from the pause menu (margin pause), in
 * Faithful (margin faithful), in 4:3 (margin 4:3, margin pause 4:3) and at 640x480 (margin 640x480).  Far fitted to the
 * screen, Display as 1.2.0 ships it on Android with a controller, View highlighted: at 1280x960 (23a), 1240x1080
 * (23b), 1280x960 with Near chosen (23c), 640x480 (23d) and from the pause menu (23e); and 2a's state measured from that
 * prototype (23f); View's sizes on desktop screens, with far=fixed and a shape named.  Turn 26's Display, turn 22's with
 * its Text a link (test_launcher_text_page.c has Display › Text), which
 * moves Window's notes under the diagram in 16:9 and the help into the header in 4:3, every Display frame measured so,
 * HUD's row with its three choices (Wide layout chosen: 22a to 22e).  Oracles Combined's Cartridge on a patch of release
 * 1.5, laid out as on 1.6's, the alert icon's status for each of the page's lines, and the Advance Shop row (50n, 50n
 * 640x480, 50n combined, 50n combined 640x480).  A text is
 * compared by its left, its width and its baseline (in 4:3 its line box too). */
#include "home_fixture.h"
#include "layout_reference.h"
#include "ui_page_layout.h"
#include "ui_controls_nav.h"
#include "ui_page_nav.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); layout_fail(); } } while (0)

/* A status the mockup's row cannot hold on its one line, which it lets run past the panel (1l, 1o, 1r): the layout
 * shortens it to its room, the row keeping the panel's width; their left edges, baselines and the row's height hold. */
/* A patch's status on two lines beside Choose patch…: its first line, its width, its row. */
static void wrapped_status(const char *frame, const OraclesUiGameLayout *l)
{
    CHECK(l->patch_status.count == 2);
    layout_text(frame, "patch status", &l->patch_status.lines[0]);
    layout_near(frame, "patch status", "width", l->patch_status.w);
    layout_box(frame, "patch row", &l->rows[ORACLES_ROW_PATCH]);
}

static void game_1h(OraclesHomeGame *g)
{
    memset(g, 0, sizeof *g);
    g->usable = 1;
    g->rom = ORACLES_ROM_ORIGINAL;
    snprintf(g->rom_file, sizeof g->rom_file, "Oracle of Ages (USA).gbc");
    snprintf(g->rom_folder, sizeof g->rom_folder, "C:\\Users\\sam\\Games\\Oracles");
    snprintf(g->save_file, sizeof g->save_file, "Oracle of Ages (USA).sav");
    snprintf(g->save_written, sizeof g->save_written, "21 Sep 2026, 22:14");
    snprintf(g->last_session, sizeof g->last_session, "21 Sep 2026");
    g->hotkeys = 1;
}

static void texts_of(const OraclesHomeNav *nav, OraclesUiGameTexts *t, char *state)
{
    OraclesUiGameTones tones;
    oracles_ui_game_texts(nav, t, state, &tones);
}

static void layout_1h(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_GAME;
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    texts_of(&nav, &t, state);
    OraclesUiGameLayout l;
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    /* The left column. */
    layout_text("1h", "section", &l.head.section);
    layout_text("1h", "over", &l.head.over);
    layout_text("1h", "title", &l.head.title.lines[0]);
    layout_text("1h", "state", &l.head.state);
    /* The rows' labels. */
    layout_text("1h", "ROM", &l.label_rom);
    layout_text("1h", "Save", &l.label_save);
    /* ROM and Save; an original ROM has no line under its status. */
    layout_text("1h", "ROM file", &l.rom_file);
    layout_text("1h", "ROM folder", &l.rom_folder);
    layout_text("1h", "ROM status", &l.rom_status.lines[0]);
    CHECK(t.rom_note[0] == 0 && l.rom_note.count == 0 && t.rom_hotkeys_note[0] == 0 && l.rom_hotkeys_note.count == 0);
    layout_box("1h", "ROM dot", &l.rom_dot);
    layout_text("1h", "Choose ROM", &l.rom_button);
    layout_text("1h", "Choose ROM dot", &l.rom_button_dot);
    layout_box("1h", "ROM row", &l.rows[ORACLES_ROW_ROM]);
    layout_text("1h", "save file", &l.save_file);
    layout_text("1h", "save line", &l.save_line);
    layout_text("1h", "Open folder", &l.save_buttons[0]);
    layout_box("1h", "Save row", &l.rows[ORACLES_ROW_SAVE]);
    /* Play, under Language's eight languages on two lines. */
    CHECK(t.language_count == ORACLES_PAGE_LANGUAGES);
    layout_text("1h", "Play", &l.play);
    layout_text("1h", "Play dot", &l.play_dot);
    layout_box("1h", "panel", &l.panel);
}

static void layout_1i_1j(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    nav.screen = ORACLES_SCREEN_GAME;
    OraclesHomeGame *g = &nav.games[0];
    game_1h(g);
    g->rom = ORACLES_ROM_UNRECOGNISED;
    snprintf(g->rom_file, sizeof g->rom_file, "Ages randomizer seed 4F1C.gbc");
    /* Before a session, nothing is known of the item hotkeys on this ROM: no line for them. */
    CHECK(oracles_page_rom_hotkeys_note(&nav)[0] == 0);
    g->hotkeys_failed = 1;   /* the frame's state: a session found they could not attach */
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    layout_text("1i", "file", &l.rom_file);
    layout_text("1i", "status", &l.rom_status.lines[0]);
    /* Enhanced chosen in Display, and the item hotkeys on in Controls but unable to attach: a line each under the
     * status says the ROM plays in Faithful, without them, and the rows go down. */
    CHECK(!strcmp(t.rom_note, "Enhanced needs an original ROM: this one plays in Faithful"));
    CHECK(!strcmp(t.rom_hotkeys_note, "Item hotkeys need an original ROM: this one plays without them"));
    layout_text("1i", "note", &l.rom_note.lines[0]);
    layout_text("1i", "hotkeys note", &l.rom_hotkeys_note.lines[0]);
    layout_text("1i", "Choose ROM", &l.rom_button);
    layout_box("1i", "ROM row", &l.rows[ORACLES_ROW_ROM]);
    layout_text("1i", "Save", &l.label_save);
    layout_text("1i", "Play", &l.play);
    layout_box("1i", "panel", &l.panel);
    CHECK(oracles_page_profile(g, nav.display.profile) == ORACLES_PROFILE_FAITHFUL);
    /* With Faithful chosen, the profile's line goes; with the hotkeys off, theirs; an original ROM has neither. */
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    CHECK(oracles_page_rom_note(&nav)[0] == 0 && oracles_page_rom_hotkeys_note(&nav)[0] != 0);
    g->hotkeys = 0;
    CHECK(oracles_page_rom_hotkeys_note(&nav)[0] == 0);
    g->hotkeys = 1;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    g->rom = ORACLES_ROM_ORIGINAL;
    g->hotkeys_failed = 0;
    CHECK(oracles_page_rom_note(&nav)[0] == 0 && oracles_page_rom_hotkeys_note(&nav)[0] == 0);
    g->rom = ORACLES_ROM_UNRECOGNISED;

    g->rom = ORACLES_ROM_REFUSED;
    g->usable = 0;
    g->save_file[0] = 0;
    snprintf(g->rom_file, sizeof g->rom_file, "Oracle of Seasons (USA).gbc");
    snprintf(g->rom_reason, sizeof g->rom_reason, "the header says Oracle of Seasons, not Oracle of Ages");
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    layout_text("1j", "file", &l.rom_file);
    layout_text("1j", "status", &l.rom_status.lines[0]);
    layout_text("1j", "save", &l.save_file);
    layout_text("1j", "save line", &l.save_line);
    CHECK(t.rom_note[0] == 0);   /* a refused ROM has its reason in its status */
    layout_text("1j", "Play", &l.play);
    CHECK(oracles_page_profile(g, ORACLES_PROFILE_ENHANCED) < 0);

    /* A path wider than its room is shortened in its middle, and fits. */
    char long_folder[600];
    memset(long_folder, 'a', sizeof long_folder - 1);
    long_folder[sizeof long_folder - 1] = 0;
    snprintf(t.rom_folder, sizeof t.rom_folder, "/home/%s/Games", long_folder);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    CHECK(strstr(t.rom_folder, "\xe2\x80\xa6") != NULL);
    CHECK(!strncmp(t.rom_folder, "/home/", 6) && strstr(t.rom_folder, "/Games") != NULL);
    CHECK(l.rom_folder.x + l.rom_folder.w <= l.rom_button.x - 24.0f + LAYOUT_TOLERANCE);
}

/* Moonrise Regalia as the reference's frame 1k holds it: the Ages ROM for its base, its patch, the image recognised, a
 * save beside the patch. */
static void game_1k(OraclesHomeNav *nav)
{
    OraclesHomeGame *g = &nav->games[ORACLES_HOME_GAME_MOONRISE];
    game_1h(g);
    g->fan = oracles_home_fan_game(ORACLES_HOME_GAME_MOONRISE);
    g->hotkeys = 0;
    g->rom_folder[0] = 0;
    g->patch = g->image = ORACLES_ROM_ORIGINAL;
    snprintf(g->patch_file, sizeof g->patch_file, "Moonrise Regalia 1.0.6.bps");
    snprintf(g->patch_folder, sizeof g->patch_folder, "C:\\Users\\sam\\Games\\Oracles");
    snprintf(g->save_file, sizeof g->save_file, "Moonrise Regalia 1.0.6.sav");
    snprintf(g->save_written, sizeof g->save_written, "18 Sep 2026, 20:41");
    snprintf(g->last_session, sizeof g->last_session, "18 Sep 2026");
    nav->entry = ORACLES_HOME_FAN;
    nav->fan_pick = ORACLES_HOME_HERO_MOONRISE;
    nav->screen = ORACLES_SCREEN_GAME;
}

static void layout_1k_1l(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1k(&nav);
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    /* The title on two lines in the column's 520 px, the state under both. */
    layout_text("1k", "section", &l.head.section);
    layout_text("1k", "over", &l.head.over);
    CHECK(l.head.title.count == 2 && !strcmp(l.head.title.text[0], "Moonrise") && !strcmp(l.head.title.text[1], "Regalia"));
    layout_text("1k", "title", &l.head.title.lines[0]);
    layout_near("1k", "title box", "h", l.head.title.h);
    layout_near("1k", "title box", "y", l.head.title.lines[1].y - 104.0f);
    layout_text("1k", "state", &l.head.state);
    layout_text("1k", "credit text", &l.head.credit);
    /* Base ROM: the Ages ROM, without its folder; Patch, its folder and the image under the row. */
    layout_text("1k", "Base ROM", &l.label_rom);
    layout_text("1k", "Patch", &l.label_patch);
    layout_text("1k", "Save", &l.label_save);
    CHECK(l.rom_folder.h == 0.0f && !strcmp(t.rom_status, "Original ROM, Oracle of Ages (USA)"));
    layout_text("1k", "base file", &l.rom_file);
    layout_text("1k", "base status", &l.rom_status.lines[0]);
    layout_box("1k", "base dot", &l.rom_dot);
    layout_text("1k", "Choose ROM", &l.rom_button);
    layout_text("1k", "Choose ROM dot", &l.rom_button_dot);
    layout_box("1k", "base row", &l.rows[ORACLES_ROW_ROM]);
    layout_text("1k", "patch file", &l.patch_file);
    CHECK(l.patch_status.count == 1);
    layout_text("1k", "patch status", &l.patch_status.lines[0]);
    layout_box("1k", "patch dot", &l.patch_dot);
    layout_text("1k", "Choose patch", &l.patch_button);
    layout_text("1k", "Choose patch dot", &l.patch_button_dot);
    layout_box("1k", "patch row", &l.rows[ORACLES_ROW_PATCH]);
    layout_text("1k", "patch folder", &l.patch_folder);
    layout_text("1k", "image status", &l.image_status);
    layout_box("1k", "image dot", &l.image_dot);
    layout_text("1k", "save file", &l.save_file);
    layout_text("1k", "save line", &l.save_line);
    layout_text("1k", "Open folder", &l.save_buttons[0]);
    layout_box("1k", "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_text("1k", "Play", &l.play);
    layout_text("1k", "Play dot", &l.play_dot);
    layout_box("1k", "Play row", &l.rows[ORACLES_ROW_PLAY]);
    layout_box("1k", "panel", &l.panel);

    /* Without the patch: the image waits for both files, the folder's line stays, the game waits for its ROM. */
    OraclesHomeGame *g = &nav.games[ORACLES_HOME_GAME_MOONRISE];
    g->patch = g->image = ORACLES_ROM_NONE;
    g->patch_file[0] = g->patch_folder[0] = g->save_file[0] = 0;
    g->usable = 0;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    layout_text("1l", "state", &l.head.state);
    layout_text("1l", "patch file", &l.patch_file);
    /* Its status on two lines beside Choose patch…, the row taller. */
    wrapped_status("1l", &l);
    layout_text("1l", "image status", &l.image_status);
    layout_text("1l", "save file", &l.save_file);
    layout_text("1l", "save line", &l.save_line);
    layout_box("1l", "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_text("1l", "Play", &l.play);
    layout_box("1l", "panel", &l.panel);
    /* Before a patch is chosen, the page names the one the game expects. */
    char text[ORACLES_HOME_TEXT_LENGTH];
    OraclesTone tone;
    oracles_page_patch_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "No patch: the BPS patch of Moonrise Regalia 1.0.6 is expected"));

    /* The other states, which no frame of the reference holds. */
    g->patch = ORACLES_ROM_REFUSED;
    snprintf(g->patch_reason, sizeof g->patch_reason, "the patch is not a BPS patch");
    oracles_page_patch_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Refused: the patch is not a BPS patch.") && tone == ORACLES_TONE_ERROR);
    g->patch = ORACLES_ROM_ORIGINAL;
    g->image = ORACLES_ROM_REFUSED;
    snprintf(g->image_reason, sizeof g->image_reason, "this patch is not for this ROM (the base's size or checksum differs)");
    oracles_page_image_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Refused: this patch is not for this ROM (the base's size or checksum differs).") && tone == ORACLES_TONE_ERROR);
    CHECK(oracles_page_profile(g, ORACLES_PROFILE_ENHANCED) < 0);
    /* Another image than Moonrise Regalia 1.0.6 plays, in Faithful; the page says so on the image's line only. */
    g->image = ORACLES_ROM_UNRECOGNISED;
    g->usable = 1;
    oracles_page_image_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Not Moonrise Regalia 1.0.6: Faithful only") && tone == ORACLES_TONE_WARN);
    CHECK(oracles_page_profile(g, ORACLES_PROFILE_ENHANCED) == ORACLES_PROFILE_FAITHFUL && oracles_page_rom_note(&nav)[0] == 0);
    /* Each fan game made of one ROM names its version so, whole on its line (no ellipsis) in 16:9 and in 4:3. */
    const OraclesHomeFanGame *const moonrise = g->fan;
    for (unsigned f = 0; f < ORACLES_HOME_FAN_GAMES; f++) {
        if (oracles_home_fan_games[f].joined) continue;
        g->fan = &oracles_home_fan_games[f];
        char expected[ORACLES_HOME_TEXT_LENGTH];
        snprintf(expected, sizeof expected, "Not %s: Faithful only", g->fan->image_name);
        for (int four_three = 0; four_three < 2; four_three++) {
            nav.layout = four_three ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
            texts_of(&nav, &t, state);
            OraclesUiGameLayout fit;
            oracles_ui_layout_game(nav.layout, &t, &fit);
            CHECK(!strcmp(t.image_status, expected));
        }
    }
    g->fan = moonrise;
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    g->rom = ORACLES_ROM_UNRECOGNISED;
    oracles_page_rom_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Unrecognized ROM, not Oracle of Ages (USA)"));
    g->rom = ORACLES_ROM_NONE;
    oracles_page_rom_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "No base ROM chosen"));
    oracles_page_save_line(g, text, sizeof text);
    CHECK(!strcmp(text, "Created next to the patch on first save \xc2\xb7 savestates (.state) too"));
    /* A game that is not a patch has no Patch row: nothing is laid there. */
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_GAME;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    CHECK(l.rows[ORACLES_ROW_PATCH].w == 0.0f && l.label_patch.w == 0.0f && l.head.title.count == 1);
}

/* Oracles Combined's page: a row for each European ROM, read-only once recognized, its image recognised with its language
 * in its own name, the line under it, in every profile; another image in Faithful; the Oracles' own pages unchanged. */
static void combined_page(void)
{
    OraclesHomeGame game, *g = &game;
    memset(g, 0, sizeof *g);
    g->fan = oracles_home_fan_game(ORACLES_HOME_GAME_COMBINED);
    g->refuses = 0u;   /* its profile's, which refuses nothing */
    CHECK(g->fan && g->fan->joined);
    char text[ORACLES_HOME_TEXT_LENGTH];
    OraclesTone tone;
    CHECK(!strcmp(oracles_page_joined_label(0), "Ages ROM (EU)") && !strcmp(oracles_page_joined_label(1), "Seasons ROM (EU)"));
    CHECK(!strcmp(oracles_page_joined_file(g, 1), "None"));
    oracles_page_joined_status(g, 1, 0, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Not chosen yet: Oracle of Seasons\xe2\x80\x99s European ROM is used") && tone == ORACLES_TONE_NONE);
    CHECK(!oracles_page_joined_set(g, 1) && !oracles_page_joined_from(g, 1)[0]);
    g->joined[1].state = ORACLES_ROM_UNRECOGNISED;
    snprintf(g->joined[1].file, sizeof g->joined[1].file, "Oracle of Ages (Europe).gbc");
    oracles_page_joined_status(g, 1, 1, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Not the European ROM of Oracle of Seasons") && tone == ORACLES_TONE_ERROR);
    CHECK(!strcmp(oracles_page_joined_file(g, 1), "Oracle of Ages (Europe).gbc"));
    g->joined[1].state = ORACLES_ROM_REFUSED;
    snprintf(g->joined[1].reason, sizeof g->joined[1].reason, "the file cannot be read");
    oracles_page_joined_status(g, 1, 0, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Refused: the file cannot be read.") && tone == ORACLES_TONE_ERROR);
    g->joined[0].state = ORACLES_ROM_ORIGINAL;
    oracles_page_joined_status(g, 0, 0, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Recognized") && tone == ORACLES_TONE_OK && oracles_page_joined_set(g, 0));
    CHECK(!strcmp(oracles_page_joined_from(g, 0), "Set in Oracle of Ages\xe2\x80\x99s Cartridge"));
    oracles_page_joined_status(g, 0, 1, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Recognized \xc2\xb7 set in Oracle of Ages\xe2\x80\x99s Cartridge") && tone == ORACLES_TONE_OK);
    oracles_page_patch_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "No patch: the BPS patch of an Oracles Combined release is expected"));
    oracles_page_image_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "The game needs both European ROMs and the patch.") && tone == ORACLES_TONE_NONE);
    char notes[ORACLES_PAGE_IMAGE_NOTES][ORACLES_HOME_TEXT_LENGTH];
    CHECK(oracles_page_image_notes(g, 0, notes) == 1 && !strcmp(notes[0], "The language comes with the patch: choose another patch to change it."));
    CHECK(oracles_page_image_notes(g, 1, notes) == 1 && !strcmp(notes[0], "The language comes with the patch."));
    g->patch = ORACLES_ROM_ORIGINAL;
    g->image = ORACLES_ROM_ORIGINAL;
    g->image_language = "French";
    g->usable = 1;
    oracles_page_image_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Patched image recognized: Oracles Combined v1.6 \xc2\xb7 Fran\xc3\xa7" "ais") && tone == ORACLES_TONE_OK);
    CHECK(oracles_page_image_notes(g, 0, notes) == 1 && !strcmp(notes[0], "The language comes with the patch: choose another patch to change it."));
    CHECK(oracles_page_profile_allowed(g, ORACLES_PROFILE_FAITHFUL) && oracles_page_profile_allowed(g, ORACLES_PROFILE_ENHANCED));
    CHECK(oracles_page_profile(g, ORACLES_PROFILE_ENHANCED) == ORACLES_PROFILE_ENHANCED);
    /* Another image plays in Faithful, as any fan game's, which says so in its line. */
    g->image = ORACLES_ROM_UNRECOGNISED;
    g->image_language = NULL;
    CHECK(oracles_page_profile_allowed(g, ORACLES_PROFILE_FAITHFUL) && !oracles_page_profile_allowed(g, ORACLES_PROFILE_ENHANCED));
    CHECK(oracles_page_profile(g, ORACLES_PROFILE_ENHANCED) == ORACLES_PROFILE_FAITHFUL);
    oracles_page_image_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Not the Oracles Combined v1.6 release: Faithful only") && tone == ORACLES_TONE_WARN);
    CHECK(oracles_page_image_notes(g, 0, notes) == 1);
    /* An image of release 1.5, recognised: every profile as 1.6's, its line naming it an older release in the warning's
     * tone, in its language. */
    g->image = ORACLES_ROM_ORIGINAL;
    g->image_older = "1.5";
    CHECK(oracles_page_profile_allowed(g, ORACLES_PROFILE_FAITHFUL) && oracles_page_profile_allowed(g, ORACLES_PROFILE_ENHANCED));
    CHECK(oracles_page_profile(g, ORACLES_PROFILE_ENHANCED) == ORACLES_PROFILE_ENHANCED);
    oracles_page_image_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Oracles Combined v1.5: older release, 1.6 recommended") && tone == ORACLES_TONE_WARN);
    g->image_language = "Italian";
    oracles_page_image_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Oracles Combined v1.5 \xc2\xb7 Italiano: older release, 1.6 recommended") && tone == ORACLES_TONE_WARN);
    CHECK(oracles_page_image_notes(g, 0, notes) == 1);
    g->image_older = g->image_language = NULL;
    g->image = ORACLES_ROM_UNRECOGNISED;
    /* The other fan games have no line under their image's, nor these rows. */
    OraclesHomeGame other;
    memset(&other, 0, sizeof other);
    other.fan = oracles_home_fan_game(ORACLES_HOME_GAME_MOONRISE);
    other.image = ORACLES_ROM_ORIGINAL;
    CHECK(oracles_page_image_notes(&other, 0, notes) == 0);
    oracles_page_patch_status(&other, text, sizeof text, &tone);
    CHECK(!strcmp(text, "No patch: the BPS patch of Moonrise Regalia 1.0.6 is expected"));
    /* It plays in Enhanced, Display with Enhanced's own note; the instant text too, a profile without it given a fan game's
     * reason, not that its ROMs are not original; it has no Language row, its patch giving the language, even with the
     * fan games' languages on. */
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    nav.games[ORACLES_HOME_GAME_COMBINED] = *g;
    nav.games[ORACLES_HOME_GAME_COMBINED].image = ORACLES_ROM_ORIGINAL;
    nav.entry = ORACLES_HOME_FAN;
    nav.fan_pick = ORACLES_HOME_HERO_COMBINED;
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    CHECK(oracles_display_played_profile(&nav) == ORACLES_PROFILE_ENHANCED);
    CHECK(!strncmp(oracles_display_profile_note(&nav), "The wide world", 14));
    CHECK(oracles_display_text_row_live(&nav, ORACLES_DISPLAY_TEXT_SPEED) && !strcmp(oracles_display_text_note(&nav, ORACLES_DISPLAY_TEXT_SPEED), ""));
    nav.games[ORACLES_HOME_GAME_COMBINED].refuses |= ORACLES_HOME_REFUSES_TEXT_SPEED;
    CHECK(!oracles_display_text_row_live(&nav, ORACLES_DISPLAY_TEXT_SPEED)
          && !strcmp(oracles_display_text_note(&nav, ORACLES_DISPLAY_TEXT_SPEED), oracles_display_fan_reason));
    nav.games[ORACLES_HOME_GAME_COMBINED].refuses &= ~ORACLES_HOME_REFUSES_TEXT_SPEED;
    nav.fan_languages = 1;
    CHECK(!oracles_page_language_shown(&nav, &nav.games[ORACLES_HOME_GAME_COMBINED]));
    nav.games[ORACLES_HOME_GAME_MOONRISE].fan = oracles_home_fan_game(ORACLES_HOME_GAME_MOONRISE);
    CHECK(oracles_page_language_shown(&nav, &nav.games[ORACLES_HOME_GAME_MOONRISE]));
    /* Its rows: Ages' European ROM, Seasons', Patch, Save, Play; a recognized one does nothing, a missing or wrong one
     * opens the dialog, Ages' as the base ROM's and Seasons' as a European ROM's. */
    nav.screen = ORACLES_SCREEN_GAME;
    nav.row = ORACLES_ROW_ROM;
    nav.games[ORACLES_HOME_GAME_COMBINED].joined[1].state = ORACLES_ROM_NONE;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_ROW_JOINED);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_EU_ROM);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_ROW_PATCH);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY && oracles_home_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY
          && nav.row == ORACLES_ROW_ROM);
    nav.games[ORACLES_HOME_GAME_COMBINED].joined[0].state = ORACLES_ROM_UNRECOGNISED;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_ROM);
    nav.games[ORACLES_HOME_GAME_COMBINED].joined[1].state = ORACLES_ROM_ORIGINAL;
    nav.row = ORACLES_ROW_JOINED;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY);
    /* Another fan game has no such row. */
    nav.fan_pick = ORACLES_HOME_HERO_MOONRISE;
    nav.row = ORACLES_ROW_ROM;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_ROW_PATCH);
    /* An image of both games chosen as Ages' ROM. */
    memset(g, 0, sizeof *g);
    g->rom = ORACLES_ROM_UNRECOGNISED;
    g->combined = 1;
    oracles_page_rom_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Oracles Combined image, Faithful only; see Fan games") && tone == ORACLES_TONE_WARN);
    CHECK(oracles_page_profile(g, ORACLES_PROFILE_ENHANCED) == ORACLES_PROFILE_FAITHFUL);
    g->combined = 0;
    oracles_page_rom_status(g, text, sizeof text, &tone);
    CHECK(!strcmp(text, "Unrecognized ROM, Faithful only"));
}

static OraclesHomeGame *game_combined(OraclesHomeNav *nav, const char *patch_file, const char *language);

/* Whether a game's menu, home state, profile, Display › Text and Cartridge notes are the same in two navigations, each
 * on its game's menu, for every feature a profile may refuse. */
static int same_offer(OraclesHomeNav *a, OraclesHomeNav *b)
{
    OraclesHomeItem ia[ORACLES_HOME_MAX_ITEMS], ib[ORACLES_HOME_MAX_ITEMS];
    const unsigned na = oracles_home_items(a, ia), nb = oracles_home_items(b, ib);
    int same = na == nb;
    for (unsigned i = 0; same && i < na; i++)
        same = ia[i].id == ib[i].id && ia[i].disabled == ib[i].disabled && !strcmp(ia[i].label, ib[i].label)
               && !strcmp(ia[i].note ? ia[i].note : "", ib[i].note ? ib[i].note : "");
    char sa[ORACLES_HOME_STATE_LENGTH], sb[ORACLES_HOME_STATE_LENGTH];
    oracles_home_state(a, oracles_home_hero(a), sa);
    oracles_home_state(b, oracles_home_hero(b), sb);
    same = same && !strcmp(sa, sb) && oracles_display_played_profile(a) == oracles_display_played_profile(b);
    for (unsigned f = 0; f < 7; f++) same = same && oracles_home_refuses(a, 1u << f) == oracles_home_refuses(b, 1u << f);
    for (unsigned r = 0; r < ORACLES_DISPLAY_TEXT_ROWS; r++)
        same = same && oracles_display_text_row_live(a, r) == oracles_display_text_row_live(b, r)
               && !strcmp(oracles_display_text_note(a, r), oracles_display_text_note(b, r));
    return same && !strcmp(oracles_page_rom_note(a), oracles_page_rom_note(b)) && !strcmp(oracles_page_rom_hotkeys_note(a), oracles_page_rom_hotkeys_note(b));
}

/* An image of Oracles Combined 1.5, made from its patch on Oracles Combined's page, offers what 1.6's does there: only its
 * status line names it. */
static void combined_older(void)
{
    static OraclesHomeNav newer, older;
    for (int n = 0; n < 2; n++) {
        OraclesHomeNav *nav = n ? &older : &newer;
        oracles_home_init(nav);
        nav->display.profile = ORACLES_PROFILE_ENHANCED;
        OraclesHomeGame *g = game_combined(nav, n ? "Oracles Combined v1.5 EN.bps" : "Oracles Combined v1.6 EN.bps", "English");
        g->image_older = n ? "1.5" : NULL;
        nav->screen = ORACLES_SCREEN_HOME;
    }
    CHECK(same_offer(&newer, &older));
    newer.screen = older.screen = ORACLES_SCREEN_GAME;
    CHECK(same_offer(&newer, &older));
    CHECK(oracles_display_played_profile(&older) == ORACLES_PROFILE_ENHANCED);
}

/* Oracles Combined as the reference's frames hold it: both European ROMs recognized, the English patch read, the image
 * recognized, a save beside the patch. */
static OraclesHomeGame *game_combined(OraclesHomeNav *nav, const char *patch_file, const char *language)
{
    OraclesHomeGame *g = &nav->games[ORACLES_HOME_GAME_COMBINED];
    memset(g, 0, sizeof *g);
    g->fan = oracles_home_fan_game(ORACLES_HOME_GAME_COMBINED);
    g->usable = 1;
    g->rom = g->patch = g->image = ORACLES_ROM_ORIGINAL;
    g->joined[0].state = g->joined[1].state = ORACLES_ROM_ORIGINAL;
    snprintf(g->joined[0].file, sizeof g->joined[0].file, "Oracle of Ages (Europe).gbc");
    snprintf(g->joined[1].file, sizeof g->joined[1].file, "Oracle of Seasons (Europe).gbc");
    snprintf(g->rom_file, sizeof g->rom_file, "Oracle of Ages (Europe).gbc");
    snprintf(g->patch_file, sizeof g->patch_file, "%s", patch_file);
    snprintf(g->patch_folder, sizeof g->patch_folder, "C:\\Users\\sam\\Games\\Oracles");
    g->image_language = language;
    snprintf(g->save_file, sizeof g->save_file, "%.*s.sav", (int)strlen(patch_file) - 4, patch_file);
    snprintf(g->save_written, sizeof g->save_written, "1 Nov 2026, 21:30");
    snprintf(g->last_session, sizeof g->last_session, "1 Nov 2026");
    nav->entry = ORACLES_HOME_FAN;
    nav->fan_pick = ORACLES_HOME_HERO_COMBINED;
    nav->screen = ORACLES_SCREEN_GAME;
    return g;
}

/* Its Cartridge against the reference: each European ROM's row, the label on one line or two, where a recognized one is
 * set in Choose…'s place, Choose… for a missing or wrong one; the patch's status on two lines without the patch; the
 * image's line and the lines under it; in 16:9 (combined cartridge, combined cartridge missing, combined cartridge other
 * base, combined cartridge refused) and at 640x480 (combined cartridge 640x480). */
static void layout_combined(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    OraclesHomeGame *g = game_combined(&nav, "Oracles Combined v1.6 EN.bps", "English");
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    const char *p = "combined cartridge";
    layout_text(p, "over", &l.head.over);
    CHECK(l.head.title.count == 2);
    layout_near(p, "title box", "h", l.head.title.h);
    layout_text(p, "state", &l.head.state);
    layout_text(p, "credit text", &l.head.credit);
    CHECK(l.label_rom.w == 0.0f && l.rom_button.w == 0.0f);
    CHECK(l.joined_labels[0].count == 1 && l.joined_labels[1].count == 2);
    layout_text(p, "ages label", &l.joined_labels[0].lines[0]);
    layout_text(p, "seasons label", &l.joined_labels[1].lines[0]);
    layout_near(p, "seasons label", "width", l.joined_labels[1].w);
    layout_text(p, "ages file", &l.joined_files[0]);
    layout_text(p, "ages from", &l.joined_from[0]);
    layout_text(p, "ages status", &l.joined_status[0]);
    layout_box(p, "ages dot", &l.joined_dots[0]);
    layout_box(p, "ages row", &l.rows[ORACLES_ROW_ROM]);
    layout_text(p, "seasons file", &l.joined_files[1]);
    layout_text(p, "seasons from", &l.joined_from[1]);
    layout_text(p, "seasons status", &l.joined_status[1]);
    layout_box(p, "seasons dot", &l.joined_dots[1]);
    layout_box(p, "seasons row", &l.rows[ORACLES_ROW_JOINED]);
    CHECK(l.joined_buttons[0].w == 0.0f && l.joined_buttons[1].w == 0.0f);
    layout_text(p, "Patch", &l.label_patch);
    layout_text(p, "patch file", &l.patch_file);
    layout_text(p, "patch status", &l.patch_status.lines[0]);
    layout_text(p, "Choose patch", &l.patch_button);
    layout_box(p, "patch row", &l.rows[ORACLES_ROW_PATCH]);
    layout_text(p, "patch folder", &l.patch_folder);
    layout_text(p, "image status", &l.image_status);
    layout_box(p, "image dot", &l.image_dot);
    CHECK(t.image_notes == 1);
    layout_text(p, "language", &l.image_notes[0]);
    layout_text(p, "Save", &l.label_save);
    layout_text(p, "save file", &l.save_file);
    layout_box(p, "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_box(p, "Play row", &l.rows[ORACLES_ROW_PLAY]);
    layout_box(p, "panel", &l.panel);

    /* Without Seasons' European ROM nor patch. */
    g->usable = 0;
    g->rom = ORACLES_ROM_NONE;
    g->joined[1].state = ORACLES_ROM_NONE;
    g->joined[1].file[0] = 0;
    g->patch = g->image = ORACLES_ROM_NONE;
    g->patch_file[0] = g->patch_folder[0] = g->save_file[0] = g->last_session[0] = 0;
    g->image_language = NULL;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    p = "combined cartridge missing";
    layout_text(p, "state", &l.head.state);
    layout_text(p, "seasons file", &l.joined_files[1]);
    layout_text(p, "Choose", &l.joined_buttons[1]);
    layout_text(p, "Choose dot", &l.joined_button_dots[1]);
    layout_text(p, "seasons status", &l.joined_status[1]);
    layout_box(p, "seasons dot", &l.joined_dots[1]);
    layout_box(p, "seasons row", &l.rows[ORACLES_ROW_JOINED]);
    CHECK(l.joined_from[1].w == 0.0f);
    layout_text(p, "patch file", &l.patch_file);
    wrapped_status(p, &l);
    layout_box(p, "patch dot", &l.patch_dot);
    layout_text(p, "Choose patch", &l.patch_button);
    layout_text(p, "image status", &l.image_status);
    CHECK(t.image_notes == 1);
    layout_text(p, "language", &l.image_notes[0]);
    layout_text(p, "save file", &l.save_file);
    layout_box(p, "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_box(p, "Play row", &l.rows[ORACLES_ROW_PLAY]);
    layout_box(p, "panel", &l.panel);

    /* A patch made for other ROMs. */
    g = game_combined(&nav, "Oracles Combined EN (other base).bps", NULL);
    g->usable = 0;
    g->image = ORACLES_ROM_REFUSED;
    snprintf(g->image_reason, sizeof g->image_reason, "this patch is not made for the European ROMs of Ages and Seasons");
    g->save_file[0] = 0;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    p = "combined cartridge other base";
    layout_text(p, "patch file", &l.patch_file);
    layout_box(p, "patch row", &l.rows[ORACLES_ROW_PATCH]);
    layout_text(p, "image status", &l.image_status);
    layout_text(p, "language", &l.image_notes[0]);
    layout_box(p, "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_box(p, "Play row", &l.rows[ORACLES_ROW_PLAY]);
    layout_box(p, "panel", &l.panel);

    /* A patch of release 1.5 in each language: its image's line, in place of 1.6's, whole on its line in 16:9 and in 4:3,
     * as that one; the rows where they were. */
    static const char *const combined_languages[] = { "English", "French", "German", "Spanish", "Italian" };
    OraclesUiGameLayout newer;
    char whole[ORACLES_HOME_TEXT_LENGTH];
    OraclesTone tone;
    for (int four_three = 0; four_three < 2; four_three++)
        for (unsigned i = 0; i < 5; i++) {
            const OraclesUiLayout shape = four_three ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
            g = game_combined(&nav, "Oracles Combined (EN).bps", combined_languages[i]);
            nav.layout = shape;
            texts_of(&nav, &t, state);
            oracles_ui_layout_game(shape, &t, &newer);
            CHECK(!strncmp(t.image_status, "Patched image recognized: Oracles Combined v1.6", 47));
            g->image_older = "1.5";
            oracles_page_image_status(g, whole, sizeof whole, &tone);
            texts_of(&nav, &t, state);
            oracles_ui_layout_game(shape, &t, &l);
            CHECK(!strcmp(t.image_status, whole) && strstr(whole, ": older release, 1.6 recommended"));
            CHECK(l.image_status.y == newer.image_status.y && l.image_status.h == newer.image_status.h
                  && l.rows[ORACLES_ROW_SAVE].y == newer.rows[ORACLES_ROW_SAVE].y && l.panel.h == newer.panel.h);
        }
    nav.layout = ORACLES_UI_LAYOUT_16_9;

    /* Ages' European ROM chosen as Seasons', and a file that is not a BPS patch. */
    g = game_combined(&nav, "Oracles Combined v1.6 EN.zip", NULL);
    g->usable = 0;
    g->rom = g->joined[1].state = ORACLES_ROM_UNRECOGNISED;
    snprintf(g->joined[1].file, sizeof g->joined[1].file, "Oracle of Ages (Europe).gbc");
    g->patch = ORACLES_ROM_REFUSED;
    snprintf(g->patch_reason, sizeof g->patch_reason, "the file is not a BPS patch");
    g->image = ORACLES_ROM_NONE;
    g->save_file[0] = 0;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    p = "combined cartridge refused";
    layout_text(p, "seasons file", &l.joined_files[1]);
    layout_text(p, "Choose", &l.joined_buttons[1]);
    layout_text(p, "seasons status", &l.joined_status[1]);
    layout_box(p, "seasons row", &l.rows[ORACLES_ROW_JOINED]);
    layout_text(p, "patch status", &l.patch_status.lines[0]);
    layout_box(p, "patch row", &l.rows[ORACLES_ROW_PATCH]);
    layout_text(p, "image status", &l.image_status);
    layout_text(p, "language", &l.image_notes[0]);
    layout_box(p, "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_box(p, "panel", &l.panel);

    /* At 640x480 on Android, the French patch: each recognized row says where it is set, Choose… not drawn; the
     * language's line shorter. */
    oracles_home_init(&nav);
    game_combined(&nav, "Oracles Combined v1.6 FR.bps", "French");
    nav.layout = ORACLES_UI_LAYOUT_4_3;
    nav.android = 1;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    p = "combined cartridge 640x480";
    layout_line(p, "title", &l.head.title.lines[0]);
    layout_line(p, "state", &l.head.state);
    layout_line(p, "credit text", &l.head.credit);
    CHECK(l.joined_labels[0].count == 1 && l.joined_labels[1].count == 2);
    layout_line(p, "ages label", &l.joined_labels[0].lines[0]);
    layout_line(p, "seasons label", &l.joined_labels[1].lines[0]);
    layout_line(p, "ages file", &l.joined_files[0]);
    layout_line(p, "seasons file", &l.joined_files[1]);
    layout_line(p, "ages status", &l.joined_status[0]);
    layout_line(p, "seasons status", &l.joined_status[1]);
    layout_box(p, "ages row", &l.rows[ORACLES_ROW_ROM]);
    layout_box(p, "seasons row", &l.rows[ORACLES_ROW_JOINED]);
    layout_line(p, "Patch", &l.label_patch);
    layout_line(p, "patch file", &l.patch_file);
    CHECK(l.patch_status.count == 1);
    layout_line(p, "patch status", &l.patch_status.lines[0]);
    layout_line(p, "Choose patch", &l.patch_button);
    layout_box(p, "patch row", &l.rows[ORACLES_ROW_PATCH]);
    layout_line(p, "patch folder", &l.patch_folder);
    layout_line(p, "image status", &l.image_status);
    CHECK(t.image_notes == 1);
    layout_line(p, "language", &l.image_notes[0]);
    layout_line(p, "Save", &l.label_save);
    layout_line(p, "save file", &l.save_file);
    layout_box(p, "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_box(p, "Play row", &l.rows[ORACLES_ROW_PLAY]);
}

static void navigation(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    /* Cartridge opens the page on its first row; Back returns to Cartridge. */
    OraclesHomeItem items[ORACLES_HOME_MAX_ITEMS];
    oracles_home_items(&nav, items);
    CHECK(!strcmp(items[1].label, "Cartridge"));
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.screen == ORACLES_SCREEN_GAME && nav.row == ORACLES_ROW_ROM);
    OraclesHomeHint hints[ORACLES_HOME_MAX_HINTS];
    CHECK(oracles_home_hints(&nav, hints) == 4 && !strcmp(hints[1].label, "Change") && hints[3].back);
    /* OK on ROM asks for the file dialog; on Save, the folder; left and right change nothing. */
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_ROM);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_OPEN_FOLDER);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY);
    /* An original ROM: Editions, then Language, after Save; OK on Editions opens Cartridge › Editions, its seven rows
     * going round, Back returning on Editions. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_EDITIONS && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.editions);
    CHECK(nav.row == ORACLES_ROW_EU_ROM && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_EU_ROM);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_JP_ROM && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_JP_ROM);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_PL_ROM && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_PL_ROM);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_PT_BR_ROM && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_PT_BR_ROM);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_ZH_CN_ROM && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_ZH_CN_ROM);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_ZH_TW_ROM && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_ZH_TW_ROM);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_KO_ROM && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_KO_ROM);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_EU_ROM);
    CHECK(oracles_home_hints(&nav, hints) == 4);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_BACK) == ORACLES_HOME_STAY && !nav.editions && nav.row == ORACLES_ROW_EDITIONS);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_LANGUAGE);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_ADVANCE_SHOP);
    /* Play starts the game; down from Play wraps to ROM. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_PLAY && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_START_AGES);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_ROM);
    /* Without a usable ROM, Play is greyed with its note and does nothing; the save's folder neither without a save. */
    nav.games[0].usable = 0;
    nav.games[0].rom = ORACLES_ROM_NONE;
    nav.games[0].save_file[0] = 0;
    nav.row = ORACLES_ROW_PLAY;
    CHECK(!strcmp(oracles_page_play_note(&nav), "Choose a ROM first"));
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY);
    nav.row = ORACLES_ROW_SAVE;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY);
    CHECK(oracles_page_click(&nav, ORACLES_ROW_ROM, -1) == ORACLES_HOME_CHOOSE_ROM && nav.row == ORACLES_ROW_ROM);
    /* An unrecognised ROM plays in Faithful whatever Display's profile; the home screen says so beside Display. */
    nav.games[0].usable = 1;
    nav.games[0].rom = ORACLES_ROM_UNRECOGNISED;
    CHECK(oracles_page_profile(&nav.games[0], ORACLES_PROFILE_ENHANCED) == ORACLES_PROFILE_FAITHFUL);
    oracles_home_items(&nav, items);
    CHECK(!strcmp(items[3].note, "Profile: Faithful"));
    nav.games[0].rom = ORACLES_ROM_ORIGINAL;
    oracles_home_items(&nav, items);
    CHECK(!strcmp(items[3].note, "Profile: Enhanced"));
    /* Back to the home screen, on Cartridge. */
    CHECK(oracles_home_act(&nav, ORACLES_HOME_BACK) == ORACLES_HOME_STAY && nav.screen == ORACLES_SCREEN_HOME && oracles_home_focus(&nav) == 1);
    /* Moonrise Regalia's Cartridge: Base ROM, Patch, Save, Language, Play, in that order; its Base ROM is the Ages ROM's
     * dialog. */
    game_1k(&nav);
    nav.screen = ORACLES_SCREEN_HOME;
    nav.focus = 0;
    oracles_home_items(&nav, items);
    CHECK(!items[0].disabled && !items[1].disabled && !strcmp(items[3].note, "Profile: Enhanced"));
    nav.focus = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.screen == ORACLES_SCREEN_GAME && nav.row == ORACLES_ROW_ROM);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_ROM);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_PATCH && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_PATCH);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_SAVE && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_OPEN_FOLDER);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_PLAY && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_START_MOONRISE);
    oracles_home_act(&nav, ORACLES_HOME_UP);
    oracles_home_act(&nav, ORACLES_HOME_UP);
    CHECK(nav.row == ORACLES_ROW_PATCH && oracles_page_click(&nav, ORACLES_ROW_PATCH, -1) == ORACLES_HOME_CHOOSE_PATCH);
    /* Its image, not the Ages ROM, gives its profile. */
    nav.games[ORACLES_HOME_GAME_MOONRISE].image = ORACLES_ROM_UNRECOGNISED;
    CHECK(oracles_display_played_profile(&nav) == ORACLES_PROFILE_FAITHFUL);
    nav.games[ORACLES_HOME_GAME_MOONRISE].image = ORACLES_ROM_ORIGINAL;
    CHECK(oracles_display_played_profile(&nav) == ORACLES_PROFILE_ENHANCED);
    oracles_home_act(&nav, ORACLES_HOME_BACK);
    CHECK(nav.screen == ORACLES_SCREEN_HOME && oracles_home_focus(&nav) == 1);
    /* Ages' page has no Patch row: down from ROM goes to Save, and the row is not hovered or clicked. */
    oracles_home_select(&nav, ORACLES_HOME_AGES);
    nav.screen = ORACLES_SCREEN_GAME;
    nav.row = ORACLES_ROW_ROM;
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_SAVE);
    oracles_home_act(&nav, ORACLES_HOME_UP);
    CHECK(nav.row == ORACLES_ROW_ROM);
    oracles_page_hover(&nav, ORACLES_ROW_PATCH, -1);
    CHECK(nav.row == ORACLES_ROW_ROM && oracles_page_click(&nav, ORACLES_ROW_PATCH, -1) == ORACLES_HOME_STAY);
    nav.screen = ORACLES_SCREEN_HOME;
    oracles_home_select(&nav, ORACLES_HOME_FAN);
    oracles_home_act(&nav, ORACLES_HOME_OK);
    /* Its Controls: the item column untitled and empty, and the item hotkeys off, which do not turn on. */
    nav.focus = 2;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.screen == ORACLES_SCREEN_CONTROLS);
    snprintf(nav.controls.items[0][0], sizeof nav.controls.items[0][0], "Shooter");
    CHECK(!strcmp(oracles_controls_item_heading(&nav, ORACLES_UI_LAYOUT_16_9), "") && oracles_controls_item(&nav, 0)[0] == 0);
    CHECK(!oracles_controls_hotkeys_on(&nav) && oracles_controls_click(&nav, 2, ORACLES_CONTROLS_ROW_MODE, 1) == ORACLES_HOME_STAY);
    CHECK(!oracles_controls_hotkeys_on(&nav));
    oracles_home_act(&nav, ORACLES_HOME_BACK);
    nav.focus = 3;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.screen == ORACLES_SCREEN_DISPLAY);
}

/* A fan game's frames after Moonrise's: its page (Cartridge) with its base ROM, its patch and the image recognised, the
 * page without the patch, and Display (layout_fan_page). */
typedef struct fan_frames {
    const char *page, *bare, *display; int game; OraclesHomeHero hero;
    const char *base_file, *base_name, *file_stem, *written, *title[2];
} fan_frames;
static const fan_frames temple_frames = { "1n", "1o", "2n", ORACLES_HOME_GAME_TEMPLE, ORACLES_HOME_HERO_TEMPLE,
    "Oracle of Seasons (USA).gbc", "Oracle of Seasons (USA)", "Temple of Seasons 1.073",
    "27 Sep 2026, 10:12", { "Temple of", "Seasons" } };
static const fan_frames kinomi_frames = { "1q", "1r", "2o", ORACLES_HOME_GAME_KINOMI, ORACLES_HOME_HERO_KINOMI,
    "Oracle of Ages (USA).gbc", "Oracle of Ages (USA)", "Gifts of Kinomi 1.1.2",
    "27 Sep 2026, 18:30", { "Gifts of", "Kinomi" } };

static void game_fan(OraclesHomeNav *nav, const fan_frames *f);

/* Gifts of Kinomi's Cartridge at 640x480 on Android, its credit under the state in the header, above the rows; an
 * Oracle's Cartridge has none. */
static void credit_4_3(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_fan(&nav, &kinomi_frames);
    nav.layout = ORACLES_UI_LAYOUT_4_3;
    nav.android = 1;
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    layout_text("credit cartridge 640x480", "state", &l.head.state);
    layout_text("credit cartridge 640x480", "credit text", &l.head.credit);
    CHECK(l.head.credit.y + l.head.credit.h <= l.rows[ORACLES_ROW_ROM].y);
    oracles_home_init(&nav);
    nav.screen = ORACLES_SCREEN_GAME;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    CHECK(!t.credit && l.head.credit.h == 0.0f);
}

/* The fan game as the reference's frame holds it: its Oracle's ROM for its base, its patch, the image recognised. */
static void game_fan(OraclesHomeNav *nav, const fan_frames *f)
{
    OraclesHomeGame *g = &nav->games[f->game];
    game_1h(g);
    g->fan = oracles_home_fan_game(f->game);
    g->hotkeys = 0;
    g->rom_folder[0] = 0;
    snprintf(g->rom_file, sizeof g->rom_file, "%s", f->base_file);
    g->patch = g->image = ORACLES_ROM_ORIGINAL;
    snprintf(g->patch_file, sizeof g->patch_file, "%s.bps", f->file_stem);
    snprintf(g->patch_folder, sizeof g->patch_folder, "C:\\Users\\sam\\Games\\Oracles");
    snprintf(g->save_file, sizeof g->save_file, "%s.sav", f->file_stem);
    snprintf(g->save_written, sizeof g->save_written, "%s", f->written);
    snprintf(g->last_session, sizeof g->last_session, "27 Sep 2026");
    nav->entry = ORACLES_HOME_FAN;
    nav->fan_pick = f->hero;
    nav->screen = ORACLES_SCREEN_GAME;
}

/* ---- European ROM and Language (turns 14, 15 and 16) --------------------------------------------------------------- */

/* Left from English (US) past 한국어, 繁體中文 and 简体中文, each shown greyed without its source and not kept. */
static void left_past_cjk(OraclesHomeNav *nav)
{
    const int language = oracles_page_game_const(nav)->language;
    CHECK(oracles_home_act(nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav->language_shown == ORACLES_PAGE_KOREAN);
    CHECK(oracles_home_act(nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav->language_shown == ORACLES_PAGE_CHINESE_TRADITIONAL);
    CHECK(oracles_home_act(nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav->language_shown == ORACLES_PAGE_CHINESE_SIMPLIFIED);
    CHECK(oracles_page_game_const(nav)->language == language);
}

/* The European ROM of frames 14b, 14d, 14e and 15a to 15c: recognized, `language` chosen. */
static void eu_recognized(OraclesHomeGame *g, int language)
{
    g->eu = ORACLES_ROM_ORIGINAL;
    snprintf(g->eu_file, sizeof g->eu_file, "Oracle of Ages (Europe).gbc");
    snprintf(g->eu_folder, sizeof g->eu_folder, "C:\\Users\\sam\\Games\\Oracles");
    g->language = language;
}

/* The Language row of a frame, in either layout (4:3 comparing the texts' line boxes too): its label, its row, each
 * language shown, its frame and name, and its lines, in 16:9 the explanation and the note's line, in 4:3 the one line,
 * the note while there is one, the other line not laid out; then Play. */
static void language_row(const char *frame, const OraclesUiGameTexts *t, const OraclesUiGameLayout *l, int four_three)
{
    static const char *const ids[ORACLES_PAGE_LANGUAGES] = { "en", "en-eu", "fr", "de", "it", "es", "ja", "pl", "pt-br", "zh-cn", "zh-tw", "ko" };
    void (*line)(const char *, const char *, const OraclesUiLine *) = four_three ? layout_line : layout_text;
    line(frame, "Language label", &l->label_language);
    layout_box(frame, "language row", &l->rows[ORACLES_ROW_LANGUAGE]);
    for (int k = 0; k < t->language_count; k++) {
        const int i = t->language_order[k];
        char name[32];
        snprintf(name, sizeof name, "language %s", ids[i]); layout_box(frame, name, &l->languages[i].box);
        snprintf(name, sizeof name, "language %s name", ids[i]); line(frame, name, &l->languages[i].name);
    }
    if (!four_three) {
        line(frame, "language expl", &l->language_explanation);
        layout_near(frame, "language note box", "y", l->language_note.y);
        layout_near(frame, "language note box", "h", l->language_note.h);
        if (t->language_note[0]) line(frame, "language note", &l->language_note);
    } else if (t->language_note[0]) {
        CHECK(l->language_explanation.h == 0.0f && !t->language_explanation[0]);
        line(frame, "language note", &l->language_note);
        layout_near(frame, "language note box", "y", l->language_note.y);
        layout_near(frame, "language note box", "h", l->language_note.h);
    } else {
        CHECK(l->language_note.h == 0.0f);
        line(frame, "language expl", &l->language_explanation);
        layout_near(frame, "language expl box", "y", l->language_explanation.y);
        layout_near(frame, "language expl box", "h", l->language_explanation.h);
    }
    layout_box(frame, "Play row", &l->rows[ORACLES_ROW_PLAY]);
    line(frame, "Play", &l->play);
}

/* The Editions row of a frame of Cartridge's own rows: its label, its row, its summary, its explanation (16:9); Save's
 * row before it. */
static void editions_link(const char *frame, const OraclesUiGameLayout *l, int four_three)
{
    void (*line)(const char *, const char *, const OraclesUiLine *) = four_three ? layout_line : layout_text;
    line(frame, "Editions label", &l->label_editions);
    layout_box(frame, "editions row", &l->rows[ORACLES_ROW_EDITIONS]);
    line(frame, "editions summary", &l->editions_summary);
    if (!four_three) layout_text(frame, "editions expl", &l->editions_explanation.lines[0]);
    layout_box(frame, "Save row", &l->rows[ORACLES_ROW_SAVE]);
}

/* Cartridge › Editions of a frame: each edition's label, row, file, folder's line (or an empty row's help, highlighted),
 * status, and buttons with their dots and boxes; the seven the mockup draws since its turn 56. */
#define REFERENCE_EDITIONS 7
static void edition_rows(const char *frame, const OraclesUiGameTexts *t, const OraclesUiGameLayout *l, int four_three)
{
    static const char *const names[REFERENCE_EDITIONS] = { "EU", "JP", "PL", "PT", "ZHS", "ZHT", "KO" };
    void (*line)(const char *, const char *, const OraclesUiLine *) = four_three ? layout_line : layout_text;
    line(frame, "section", &l->head.section);
    for (int e = 0; e < REFERENCE_EDITIONS; e++) {
        char what[48];
        const char *n = names[e];
        snprintf(what, sizeof what, "%s label", n);
        if (four_three && e) layout_line_top(frame, what, &l->edition_labels[e].lines[0]);
        else line(frame, what, &l->edition_labels[e].lines[0]);
        snprintf(what, sizeof what, "%s row", n); layout_box(frame, what, &l->rows[oracles_page_edition_row(e)]);
        snprintf(what, sizeof what, "%s file", n); line(frame, what, &l->edition_files[e]);
        snprintf(what, sizeof what, "%s folder box", n);
        layout_near(frame, what, "y", l->edition_folders[e].y);
        layout_near(frame, what, "h", l->edition_folders[e].h);
        snprintf(what, sizeof what, "%s status", n); line(frame, what, &l->edition_statuses[e]);
        if (t->edition_buttons[e] == 1) {
            snprintf(what, sizeof what, "%s choose", n); line(frame, what, &l->edition_buttons[e][0]);
            snprintf(what, sizeof what, "%s choose dot", n); line(frame, what, &l->edition_button_dots[e][0]);
            snprintf(what, sizeof what, "%s choose box", n); layout_box(frame, what, &l->edition_button_boxes[e][0]);
            if (t->edition_help[e]) { snprintf(what, sizeof what, "%s help", n); layout_text(frame, what, &l->edition_folders[e]); }
        } else {
            snprintf(what, sizeof what, "%s folder", n);
            layout_near(frame, what, "x", l->edition_folders[e].x);
            layout_near(frame, what, "w", l->edition_folders[e].w);
            layout_near(frame, what, "baseline", l->edition_folders[e].baseline);
            static const char *const ids[2] = { "change", "remove" };
            for (int b = 0; b < 2; b++) {
                snprintf(what, sizeof what, "%s %s", n, ids[b]); line(frame, what, &l->edition_buttons[e][b]);
                snprintf(what, sizeof what, "%s %s dot", n, ids[b]); line(frame, what, &l->edition_button_dots[e][b]);
                snprintf(what, sizeof what, "%s %s box", n, ids[b]); layout_box(frame, what, &l->edition_button_boxes[e][b]);
            }
        }
    }
}

/* An edition of frames 48a to 48p: recognized, its file in the mockup's folder; the Polish source Kaxus's patch. */
static void edition_recognized(OraclesHomeGame *g, int edition, int patch)
{
    OraclesHomeEdition *e = &g->editions[edition - 1];
    e->state = ORACLES_ROM_ORIGINAL;
    e->patch = patch;
    snprintf(e->file, sizeof e->file, "%s", edition == 1 ? "Oracle of Ages (Japan).gbc" : "Oracle of Ages PL (Kaxus).bps");
    snprintf(e->folder, sizeof e->folder, "C:\\Users\\sam\\Games\\Oracles");
}

#define EUROPEAN_LANGUAGES "English (EU), Fran\xc3\xa7" "ais, Deutsch, Italiano, Espa\xc3\xb1" "ol"

/* Cartridge's Editions and Language rows (turns 14 and 15, as turn 48 draws them), and Cartridge › Editions. */
static void layout_turn_14(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_GAME;
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    /* 14a: no European ROM: Editions "None"; Language's eight languages shown on two lines, all but English (US) greyed. */
    texts_of(&nav, &t, state);
    CHECK(t.european && !t.editions && t.languages && !strcmp(t.editions_summary, "None") && t.language_note[0] == 0);
    CHECK(t.language_count == ORACLES_PAGE_LANGUAGES && t.language_columns == 4);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    editions_link("14a", &l, 0);
    language_row("14a", &t, &l, 0);
    layout_box("14a", "panel", &l.panel);
    CHECK(oracles_page_language_available(&nav.games[0], 0) && !oracles_page_language_available(&nav.games[0], 1));
    CHECK(oracles_page_languages_available(&nav.games[0]) == 1 && !oracles_page_language_dimmed(&nav.games[0]));
    /* 14h: Cartridge › Editions, European ROM highlighted, the three sources missing. */
    nav.editions = 1;
    nav.row = ORACLES_ROW_EU_ROM;
    texts_of(&nav, &t, state);
    CHECK(t.editions && !t.languages && t.edition_buttons[0] == 1 && !strcmp(t.edition_file[0], "None"));
    CHECK(!strcmp(t.edition_status[0], "Optional: " EUROPEAN_LANGUAGES) && !strcmp(t.edition_status[1], "Optional: \xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e"));
    CHECK(!strcmp(t.edition_status[2], "ROM or patch") && !t.edition_help[2]);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    edition_rows("14h", &t, &l, 0);
    layout_box("14h", "panel", &l.panel);
    CHECK(l.rows[ORACLES_ROW_SAVE].w == 0.0f && l.rows[ORACLES_ROW_PLAY].w == 0.0f);
    /* 14c: a file that is not the game's European ROM. */
    OraclesHomeGame *g = &nav.games[0];
    g->eu = ORACLES_ROM_UNRECOGNISED;
    snprintf(g->eu_file, sizeof g->eu_file, "Oracle of Seasons (Europe).gbc");
    snprintf(g->eu_folder, sizeof g->eu_folder, "C:\\Users\\sam\\Games\\Oracles");
    texts_of(&nav, &t, state);
    CHECK(!strcmp(t.edition_status[0], "Not the European ROM of Oracle of Ages") && t.edition_buttons[0] == 2);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    edition_rows("14c", &t, &l, 0);
    /* 14b: recognized, French chosen, Language highlighted: the eight languages on two lines, the note in its kept line. */
    nav.editions = 0;
    eu_recognized(g, 2);
    nav.row = ORACLES_ROW_LANGUAGE;
    texts_of(&nav, &t, state);
    CHECK(!strcmp(t.editions_summary, "European") && t.language_count == ORACLES_PAGE_LANGUAGES && t.language_columns == 4);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    editions_link("14b", &l, 0);
    language_row("14b", &t, &l, 0);
    layout_box("14b", "panel", &l.panel);
    /* 14d and 14e: the same in 4:3, whatever the screen: the note alone under the languages. */
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    editions_link("14d", &l, 1);
    language_row("14d", &t, &l, 1);
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    editions_link("14e", &l, 1);
    language_row("14e", &t, &l, 1);
    /* 14i: an unrecognised US ROM, the rows hidden, the page as it was before them. */
    g->rom = ORACLES_ROM_UNRECOGNISED;
    g->hotkeys_failed = 1;
    g->save_file[0] = 0;
    snprintf(g->rom_file, sizeof g->rom_file, "Ages randomizer seed 4F1C.gbc");
    nav.row = ORACLES_ROW_ROM;
    texts_of(&nav, &t, state);
    CHECK(!t.european && !t.languages && oracles_page_language(&nav, g) == 0);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    layout_box("14i", "ROM row", &l.rows[ORACLES_ROW_ROM]);
    layout_line("14i", "status", &l.rom_status.lines[0]);
    layout_line("14i", "note", &l.rom_note.lines[0]);
    layout_line("14i", "hotkeys note", &l.rom_hotkeys_note.lines[0]);
    layout_line("14i", "Save", &l.label_save);
    layout_box("14i", "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_box("14i", "Play row", &l.rows[ORACLES_ROW_PLAY]);
    layout_line("14i", "Play", &l.play);
    CHECK(l.rows[ORACLES_ROW_EDITIONS].w == 0.0f && l.rows[ORACLES_ROW_LANGUAGE].w == 0.0f && l.label_editions.w == 0.0f);
}

/* Turn 15: English (EU) chosen, Language highlighted, in 16:9 (15a), in 4:3 (15b) and at 640x480 (15c). */
static void layout_turn_15(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_GAME;
    eu_recognized(&nav.games[0], 1);
    nav.row = ORACLES_ROW_LANGUAGE;
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    texts_of(&nav, &t, state);
    CHECK(oracles_page_language(&nav, &nav.games[0]) == 1 && !strcmp(oracles_page_language_names[1], "English (EU)"));
    CHECK(!strcmp(t.language_explanation, "The European edition's text, from your European ROM."));
    CHECK(!strcmp(t.language_note, "Where the official translation was wrong, the port corrects it."));
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    editions_link("15a", &l, 0);
    language_row("15a", &t, &l, 0);
    layout_box("15a", "panel", &l.panel);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    editions_link("15b", &l, 1);
    language_row("15b", &t, &l, 1);
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    editions_link("15c", &l, 1);
    language_row("15c", &t, &l, 1);
}

/* Turn 48: Japanese and Polish.  Cartridge with Ages' European and Japanese ROMs recognized, Editions highlighted
 * (48o); Cartridge › Editions with them (48p), and with Kaxus's patch (48f); Language on 日本語 (48b), on Polski with its
 * credit (48g), and on 日本語 without its source, shown greyed with its reason and not kept (48c); each in 16:9 and at
 * 640x480. */
static void layout_turn_48(void)
{
    for (int four_three = 0; four_three < 2; four_three++) {
        const OraclesUiLayout layout = four_three ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        const char *const suffix = four_three ? " 640x480" : "";
        char frame[32];
        OraclesHomeNav nav;
        oracles_home_init(&nav);
        game_1h(&nav.games[0]);
        nav.screen = ORACLES_SCREEN_GAME;
        nav.layout = layout;
        OraclesHomeGame *g = &nav.games[0];
        eu_recognized(g, 0);
        edition_recognized(g, 1, 0);
        char state[ORACLES_HOME_STATE_LENGTH];
        OraclesUiGameTexts t;
        OraclesUiGameLayout l;
        nav.row = ORACLES_ROW_EDITIONS;
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.editions_summary, "European, Japanese") && !strcmp(t.editions_explanation, "Other editions of the game, and fan translations."));
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "48o%s", suffix);
        editions_link(frame, &l, four_three);
        language_row(frame, &t, &l, four_three);
        /* OK opens Cartridge › Editions, on European ROM. */
        CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.editions && nav.row == ORACLES_ROW_EU_ROM);
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.section, "Cartridge \xe2\x80\xba Editions") && !strcmp(t.edition_status[1], "Recognized: Oracle of Ages (Japan)"));
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "48p%s", suffix);
        edition_rows(frame, &t, &l, four_three);
        /* 48f: the Japanese ROM gone, Kaxus's patch for Polish, Polish ROM or patch highlighted. */
        memset(&g->editions[0], 0, sizeof g->editions[0]);
        edition_recognized(g, 2, 1);
        nav.row = ORACLES_ROW_PL_ROM;
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.edition_status[2], "Kaxus's patch, applied to your US ROM") && t.edition_buttons[2] == 2);
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "48f%s", suffix);
        edition_rows(frame, &t, &l, four_three);
        /* Back to Cartridge, on Editions. */
        CHECK(oracles_home_act(&nav, ORACLES_HOME_BACK) == ORACLES_HOME_STAY && !nav.editions && nav.row == ORACLES_ROW_EDITIONS
              && nav.screen == ORACLES_SCREEN_GAME);
        /* 48g: Polski chosen, its credit in the explanation's place, no note. */
        g->language = ORACLES_PAGE_POLISH;
        nav.row = ORACLES_ROW_LANGUAGE;
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.language_explanation, "Fan translation by Kaxus.") && !t.language_note[0]);
        CHECK(!strcmp(t.editions_summary, "European, Polish"));
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "48g%s", suffix);
        editions_link(frame, &l, four_three);
        language_row(frame, &t, &l, four_three);
        /* 48b: 日本語 chosen. */
        memset(&g->editions[1], 0, sizeof g->editions[1]);
        edition_recognized(g, 1, 0);
        g->language = ORACLES_PAGE_JAPANESE;
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.language_explanation, "The Japanese edition's text and font, from your Japanese ROM.") && !t.language_note[0]);
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "48b%s", suffix);
        editions_link(frame, &l, four_three);
        language_row(frame, &t, &l, four_three);
        /* 48c: no Japanese ROM: left from English (US) past the Chinese and Korean, to Brazilian Portuguese and Polski,
         * then 日本語, each shown greyed with its reason and not kept, English (US) still chosen; right goes back. */
        memset(&g->editions[0], 0, sizeof g->editions[0]);
        g->language = 0;
        left_past_cjk(&nav);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_PORTUGUESE_BR && g->language == 0);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_POLISH && g->language == 0);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_JAPANESE && g->language == 0);
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.language_note, "Needs your Japanese ROM: Cartridge \xe2\x80\xba Editions."));
        CHECK(!strcmp(t.language_explanation, "The original text of your US ROM.") && oracles_page_language(&nav, g) == 0);
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "48c%s", suffix);
        editions_link(frame, &l, four_three);
        language_row(frame, &t, &l, four_three);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && g->language == 5 && nav.language_shown == -1);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_JAPANESE && g->language == 5);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.language_shown == -1);
    }
}

/* Brazilian Portuguese against turn 54 of the mockup: greyed without its source, highlighted with its reason (54a, 54a
 * 640x480); chosen on Seasons with Kl3b1nh0's patch, its credit under the grid (54c, 54c 640x480); Cartridge › Editions'
 * fourth row with the patch on Ages (54e, 54e 640x480), Seasons without a source, the row highlighted (54g), Ages with a
 * file not the translation (54h).  The mockup's patch is an IPS file, as the launcher reads it. */
static void frames_54(void)
{
    for (int four_three = 0; four_three < 2; four_three++) {
        const OraclesUiLayout layout = four_three ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        const char *suffix = four_three ? " 640x480" : "";
        char frame[32], state[ORACLES_HOME_STATE_LENGTH];
        OraclesHomeNav nav;
        OraclesUiGameTexts t;
        OraclesUiGameLayout l;
        oracles_home_init(&nav);
        game_1h(&nav.games[0]);
        game_1h(&nav.games[1]);
        nav.screen = ORACLES_SCREEN_GAME;
        nav.layout = layout;
        nav.row = ORACLES_ROW_LANGUAGE;
        nav.language_shown = ORACLES_PAGE_PORTUGUESE_BR;
        texts_of(&nav, &t, state);
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "54a%s", suffix);
        language_row(frame, &t, &l, four_three);
        nav.language_shown = -1;
        /* Seasons with the patch, Brazilian Portuguese chosen. */
        OraclesHomeGame *s = &nav.games[1];
        OraclesHomeEdition *e = &s->editions[2];
        e->state = ORACLES_ROM_ORIGINAL;
        e->patch = 1;
        snprintf(e->file, sizeof e->file, "Oracle of Seasons PT-BR v1.0.ips");
        snprintf(e->folder, sizeof e->folder, "C:\\Users\\sam\\Games\\Oracles");
        s->language = ORACLES_PAGE_PORTUGUESE_BR;
        nav.entry = ORACLES_HOME_SEASONS;
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.editions_summary, "Brazilian Portuguese"));
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "54c%s", suffix);
        editions_link(frame, &l, four_three);
        language_row(frame, &t, &l, four_three);
        /* Seasons' Editions without a source, its fourth row highlighted (640x480). */
        memset(e, 0, sizeof *e);
        s->language = 0;
        nav.editions = 1;
        nav.row = ORACLES_ROW_PT_BR_ROM;
        if (four_three) {
            texts_of(&nav, &t, state);
            oracles_ui_layout_game(layout, &t, &l);
            edition_rows("54g", &t, &l, 1);
        }
        /* Ages' Editions with the patch, then with a file not the translation (640x480). */
        nav.entry = ORACLES_HOME_AGES;
        e = &nav.games[0].editions[2];
        e->state = ORACLES_ROM_ORIGINAL;
        e->patch = 1;
        snprintf(e->file, sizeof e->file, "Oracle of Ages PT-BR v1.0.ips");
        snprintf(e->folder, sizeof e->folder, "C:\\Users\\sam\\Games\\Oracles");
        texts_of(&nav, &t, state);
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "54e%s", suffix);
        edition_rows(frame, &t, &l, four_three);
        if (!four_three) layout_box(frame, "panel", &l.panel);
        if (four_three) {
            e->state = ORACLES_ROM_UNRECOGNISED;
            snprintf(e->file, sizeof e->file, "Oracle of Seasons PT-BR v1.0.ips");
            texts_of(&nav, &t, state);
            oracles_ui_layout_game(layout, &t, &l);
            edition_rows("54h", &t, &l, 1);
        }
    }
}

/* Turn 55: the messages that name the version a file is not.  Moonrise Regalia's Cartridge at 640x480 on Android, its
 * patched image another than Moonrise Regalia 1.0.6, Faithful only (55a); Seasons' Cartridge › Editions with a Polish
 * file not Kaxus's translation 1.0, Polish ROM or patch highlighted (55b). */
static void frames_55(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1k(&nav);
    nav.layout = ORACLES_UI_LAYOUT_4_3;
    nav.android = 1;
    oracles_home_input(&nav, ORACLES_INPUT_GAMEPAD);
    nav.row = ORACLES_ROW_ROM;
    OraclesHomeGame *g = &nav.games[ORACLES_HOME_GAME_MOONRISE];
    g->image = ORACLES_ROM_UNRECOGNISED;
    snprintf(g->patch_file, sizeof g->patch_file, "Moonrise Regalia (older).bps");
    snprintf(g->save_file, sizeof g->save_file, "Moonrise Regalia (older).sav");
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    texts_of(&nav, &t, state);
    CHECK(!strcmp(t.image_status, "Not Moonrise Regalia 1.0.6: Faithful only"));
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    layout_line("55a", "title", &l.head.title.lines[0]);
    layout_line("55a", "state", &l.head.state);
    layout_text("55a", "credit text", &l.head.credit);
    layout_line("55a", "Base ROM", &l.label_rom);
    layout_line("55a", "Patch", &l.label_patch);
    layout_line("55a", "Save", &l.label_save);
    layout_box("55a", "base row", &l.rows[ORACLES_ROW_ROM]);
    layout_box("55a", "patch row", &l.rows[ORACLES_ROW_PATCH]);
    layout_box("55a", "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_box("55a", "Play row", &l.rows[ORACLES_ROW_PLAY]);
    layout_line("55a", "patch file", &l.patch_file);
    CHECK(l.patch_status.count == 1);
    layout_line("55a", "patch status", &l.patch_status.lines[0]);
    layout_line("55a", "patch folder", &l.patch_folder);
    layout_line("55a", "image status", &l.image_status);
    layout_box("55a", "image dot", &l.image_dot);

    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    game_1h(&nav.games[1]);
    nav.screen = ORACLES_SCREEN_GAME;
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    oracles_home_input(&nav, ORACLES_INPUT_GAMEPAD);
    nav.entry = ORACLES_HOME_SEASONS;
    OraclesHomeGame *s = &nav.games[1];
    eu_recognized(s, 0);
    snprintf(s->eu_file, sizeof s->eu_file, "Oracle of Seasons (Europe).gbc");
    OraclesHomeEdition *polish = &s->editions[1];
    polish->state = ORACLES_ROM_UNRECOGNISED;
    polish->patch = 1;
    snprintf(polish->file, sizeof polish->file, "Oracle of Ages PL (Kaxus).bps");
    snprintf(polish->folder, sizeof polish->folder, "C:\\Users\\sam\\Games\\Oracles");
    nav.editions = 1;
    nav.row = ORACLES_ROW_PL_ROM;
    texts_of(&nav, &t, state);
    CHECK(!strcmp(t.section, "Cartridge \xe2\x80\xba Editions") && !strcmp(t.edition_status[2], "Not Kaxus's Polish translation 1.0 of Oracle of Seasons"));
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    edition_rows("55b", &t, &l, 0);
    layout_box("55b", "panel", &l.panel);
}

/* An edition of Ages or Seasons in the mockup's folder, `state` with `patch` and `file`. */
static void edition_set(OraclesHomeGame *g, int edition, OraclesRomState state, int patch, const char *file)
{
    OraclesHomeEdition *e = &g->editions[edition - 1];
    memset(e, 0, sizeof *e);
    e->state = state;
    e->patch = patch;
    snprintf(e->file, sizeof e->file, "%s", file);
    snprintf(e->folder, sizeof e->folder, "C:\\Users\\sam\\Games\\Oracles");
}

#define ZH_SIMPLIFIED "\xe7\xae\x80\xe4\xbd\x93\xe4\xb8\xad\xe6\x96\x87"
#define ZH_TRADITIONAL "\xe7\xb9\x81\xe9\xab\x94\xe4\xb8\xad\xe6\x96\x87"
#define KOREAN "\xed\x95\x9c\xea\xb5\xad\xec\x96\xb4"
#define ZH_AUTHORS "\xe5\x95\xaa\xe5\x97\x92\xe5\x95\xaa\xe5\x97\x92, \xe5\xb0\x8f\xe7\xac\xa8\xe7\xac\xa8 and \xe6\x80\x95\xe6\xb7\x8b"
#define ZH_CREDIT "Fan translation by " ZH_AUTHORS "."
#define KO_CREDIT "Fan translation by \xed\x97\xac\xeb\xa0\x88\xec\x98\xa4 (Herrero) and team."
#define KO_CREDIT_LONG "Fan translation by \xed\x97\xac\xeb\xa0\x88\xec\x98\xa4 (Herrero) and team: \xeb\xa7\x88\xeb\x8b\x88\xeb\x86\x93\xea\xb8\xb0, " \
                       "text; \xec\x8a\xa4\xed\x83\x80\xed\x82\xac\xeb\x9f\xac, art."
#define ZH_NO_JP "Needs your Japanese ROM, the patch's base: Japanese ROM above"

/* Turn 56: 简体中文, 繁體中文 and 한국어, each frame with Ages' European ROM recognized as the mockup's defaults have it.
 * Language without their sources, the focus on 简体中文 greyed, its reason in the note's place (56a, 56b at 640x480);
 * 한국어 chosen from Herrero and team's patch, its credit under the grid, the team named in 16:9 alone (56c, 56d); Seasons'
 * Editions with its Japanese ROM, the simplified Chinese patch and the Korean one, Korean highlighted (56g); Ages' at
 * 640x480 with the traditional Chinese patch and no Japanese ROM, the row orange (56h), and with a Korean file not
 * Herrero and team's translation, red (56i). */
static void frames_56(void)
{
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesHomeNav nav;
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    for (int four_three = 0; four_three < 2; four_three++) {
        const OraclesUiLayout layout = four_three ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        oracles_home_init(&nav);
        game_1h(&nav.games[0]);
        eu_recognized(&nav.games[0], 0);
        nav.screen = ORACLES_SCREEN_GAME;
        nav.layout = layout;
        nav.row = ORACLES_ROW_LANGUAGE;
        nav.language_shown = ORACLES_PAGE_CHINESE_SIMPLIFIED;
        texts_of(&nav, &t, state);
        CHECK(t.language_count == ORACLES_PAGE_LANGUAGES && !strcmp(t.editions_summary, "European"));
        CHECK(!strcmp(t.language_note, "Needs your Simplified Chinese ROM or patch: Cartridge \xe2\x80\xba Editions."));
        oracles_ui_layout_game(layout, &t, &l);
        const char *frame = four_three ? "56b" : "56a";
        editions_link(frame, &l, four_three);
        language_row(frame, &t, &l, four_three);
        /* The three on the third line, after Brazilian Portuguese, the grid as tall as with nine. */
        CHECK(l.languages[ORACLES_PAGE_CHINESE_SIMPLIFIED].box.y == l.languages[ORACLES_PAGE_PORTUGUESE_BR].box.y);
        CHECK(l.languages[ORACLES_PAGE_KOREAN].box.y == l.languages[ORACLES_PAGE_PORTUGUESE_BR].box.y);
        CHECK(l.languages[ORACLES_PAGE_KOREAN].box.x > l.languages[ORACLES_PAGE_CHINESE_TRADITIONAL].box.x
              && l.languages[ORACLES_PAGE_CHINESE_TRADITIONAL].box.x > l.languages[ORACLES_PAGE_CHINESE_SIMPLIFIED].box.x);
        /* 한국어 from Herrero and team's patch. */
        nav.language_shown = -1;
        edition_set(&nav.games[0], ORACLES_PAGE_EDITION_KOREAN, ORACLES_ROM_ORIGINAL, 1, "Ages_v1.02.ips");
        nav.games[0].language = ORACLES_PAGE_KOREAN;
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.editions_summary, "European, Korean") && !t.language_note[0]);
        CHECK(!strcmp(t.language_explanation, four_three ? KO_CREDIT : KO_CREDIT_LONG));
        oracles_ui_layout_game(layout, &t, &l);
        frame = four_three ? "56d" : "56c";
        editions_link(frame, &l, four_three);
        language_row(frame, &t, &l, four_three);
    }
    /* 56g: Seasons' Editions, 16:9. */
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    game_1h(&nav.games[1]);
    nav.screen = ORACLES_SCREEN_GAME;
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    oracles_home_input(&nav, ORACLES_INPUT_GAMEPAD);
    nav.entry = ORACLES_HOME_SEASONS;
    OraclesHomeGame *s = &nav.games[1];
    eu_recognized(s, 0);
    snprintf(s->eu_file, sizeof s->eu_file, "Oracle of Seasons (Europe).gbc");
    edition_set(s, 1, ORACLES_ROM_ORIGINAL, 0, "Oracle of Seasons (Japan).gbc");
    edition_set(s, ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED, ORACLES_ROM_ORIGINAL, 1, "OoS_JP_to_ZHCN.bps");
    edition_set(s, ORACLES_PAGE_EDITION_KOREAN, ORACLES_ROM_ORIGINAL, 1, "Season_v1.00.ips");
    nav.editions = 1;
    nav.row = ORACLES_ROW_KO_ROM;
    texts_of(&nav, &t, state);
    CHECK(!strcmp(t.edition_status[1], "Recognized: Oracle of Seasons (Japan)"));
    CHECK(!strcmp(t.edition_status[4], "The patch by " ZH_AUTHORS ", on your Japanese ROM"));
    CHECK(!strcmp(t.edition_status[5], "ROM or patch") && !t.edition_help[5]);
    CHECK(!strcmp(t.edition_status[6], "Herrero and team's patch 1.00") && !t.edition_help[6]);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    edition_rows("56g", &t, &l, 0);
    /* The panel's room 906 high, the rows past it scrolled to: the highlighted Korean row in sight, 40 px clear of the
     * room's foot when more lies past it, its own the page's last. */
    CHECK(l.rows_room.h == 906.0f && l.scroll_max > 0.0f);
    CHECK(l.panel.h == 1.0f + 24.0f + 906.0f + 24.0f + 1.0f);
    const float follow = oracles_ui_game_follow(&nav);
    CHECK(follow == l.scroll_max);
    nav.row = ORACLES_ROW_EU_ROM;
    CHECK(oracles_ui_game_follow(&nav) == 0.0f);
    nav.game_scroll = follow;
    CHECK(oracles_ui_game_follow(&nav) == 0.0f);   /* back to the top for the first row */
    CHECK(oracles_ui_game_scrolled(&nav, 1e6f) == l.scroll_max && oracles_ui_game_scrolled(&nav, -1e6f) == 0.0f);
    /* Cartridge's own rows fit: no scroll. */
    nav.editions = 0;
    nav.row = ORACLES_ROW_PLAY;
    nav.game_scroll = 0.0f;
    CHECK(oracles_ui_game_follow(&nav) == 0.0f && oracles_ui_game_scrolled(&nav, 100.0f) == 0.0f);
    /* 56h and 56i: Ages' Editions at 640x480. */
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_GAME;
    nav.layout = ORACLES_UI_LAYOUT_4_3;
    nav.android = 1;
    oracles_home_input(&nav, ORACLES_INPUT_GAMEPAD);
    eu_recognized(&nav.games[0], 0);
    edition_set(&nav.games[0], ORACLES_PAGE_EDITION_CHINESE_TRADITIONAL, ORACLES_ROM_ORIGINAL, 1, "OoA_JP_to_ZHTW.bps");
    nav.editions = 1;
    nav.row = ORACLES_ROW_ZH_TW_ROM;
    OraclesUiGameTones tones;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(!strcmp(t.edition_status[5], ZH_NO_JP) && tones.editions[5] == ORACLES_TONE_WARN && tones.editions_worst == ORACLES_TONE_WARN);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    edition_rows("56h", &t, &l, 1);
    edition_set(&nav.games[0], ORACLES_PAGE_EDITION_CHINESE_TRADITIONAL, ORACLES_ROM_NONE, 0, "");
    edition_set(&nav.games[0], ORACLES_PAGE_EDITION_KOREAN, ORACLES_ROM_UNRECOGNISED, 1, "Season_v1.00.ips");
    nav.row = ORACLES_ROW_KO_ROM;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(!strcmp(t.edition_status[6], "Not Herrero and team's Korean translation of Oracle of Ages") && tones.editions[6] == ORACLES_TONE_ERROR);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    edition_rows("56i", &t, &l, 1);
    /* 640x480's room scrolls Editions too. */
    CHECK(l.rows_room.h == 774.0f && l.scroll_max > 0.0f && oracles_ui_game_follow(&nav) > 0.0f);
}

/* Turn 57: Editions' rows named by their language, an empty one "ROM or patch" in grey, highlighted its help in its
 * folder's place; a Chinese patch without the Japanese ROM orange on its own row alone, its language's note asking for
 * that ROM.  Ages' Editions with nothing given, Korean highlighted (57g); at 640x480 with the Polish ROM and the
 * simplified Chinese patch, Simplified Chinese highlighted (57h), then nothing given, Brazilian Portuguese highlighted
 * (57i); Language with the simplified Chinese patch alone, the focus on 简体中文 greyed (57j). */
static void frames_57(void)
{
    static const char *const labels[ORACLES_PAGE_EDITIONS] = { "European ROM", "Japanese ROM", "Polish", "Brazilian Portuguese", "Simplified Chinese",
                                                               "Traditional Chinese", "Korean" };
    for (int e = 0; e < ORACLES_PAGE_EDITIONS; e++) CHECK(!strcmp(oracles_page_edition_labels[e], labels[e]));
    CHECK(!oracles_page_edition_help(0) && !oracles_page_edition_help(1));
    CHECK(!strcmp(oracles_page_edition_help(2), "Your Polish ROM, or Kaxus's patch: it goes on your US ROM."));
    CHECK(!strcmp(oracles_page_edition_help(ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED), "Your Chinese ROM, or the patch by " ZH_AUTHORS " on your Japanese ROM.")
          && !strcmp(oracles_page_edition_help(ORACLES_PAGE_EDITION_CHINESE_TRADITIONAL), oracles_page_edition_help(ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED)));
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesHomeNav nav;
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    OraclesUiGameTones tones;
    /* 57g: 16:9, nothing given but the European ROM, Korean highlighted. */
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    eu_recognized(&nav.games[0], 0);
    nav.screen = ORACLES_SCREEN_GAME;
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    oracles_home_input(&nav, ORACLES_INPUT_GAMEPAD);
    nav.editions = 1;
    nav.row = ORACLES_ROW_KO_ROM;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(!strcmp(t.edition_status[1], "Optional: \xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e") && !t.edition_help[1]);
    for (int e = 2; e < ORACLES_PAGE_EDITIONS; e++)
        CHECK(!strcmp(t.edition_status[e], "ROM or patch") && tones.editions[e] == ORACLES_TONE_NONE && t.edition_help[e] == (e == ORACLES_PAGE_EDITION_KOREAN));
    CHECK(!strcmp(t.edition_folder[ORACLES_PAGE_EDITION_KOREAN], "Your Korean ROM, or Herrero and team's patch: it goes on your US ROM."));
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    edition_rows("57g", &t, &l, 0);
    layout_box("57g", "panel", &l.panel);
    /* Its help, as tall as the folder's line: the row keeps its height. */
    OraclesUiGameLayout other;
    nav.row = ORACLES_ROW_PL_ROM;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(t.edition_help[2] && !t.edition_help[ORACLES_PAGE_EDITION_KOREAN] && !t.edition_folder[ORACLES_PAGE_EDITION_KOREAN][0]);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &other);
    CHECK(other.rows[ORACLES_ROW_KO_ROM].h == l.rows[ORACLES_ROW_KO_ROM].h && other.rows[ORACLES_ROW_PL_ROM].h == l.rows[ORACLES_ROW_PL_ROM].h);
    /* A file chosen: its folder again, no help. */
    edition_set(&nav.games[0], 2, ORACLES_ROM_ORIGINAL, 0, "Oracle of Ages (Polish, Kaxus).gbc");
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(!t.edition_help[2] && !strcmp(t.edition_status[2], "Recognized: Kaxus's translation, already in this ROM"));
    /* 57h: 640x480, the Polish ROM and the simplified Chinese patch, no Japanese ROM: the Chinese row alone orange. */
    nav.layout = ORACLES_UI_LAYOUT_4_3;
    nav.android = 1;
    edition_set(&nav.games[0], ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED, ORACLES_ROM_ORIGINAL, 1, "OoA_JP_to_ZHCN.bps");
    nav.row = ORACLES_ROW_ZH_CN_ROM;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(tones.editions[2] == ORACLES_TONE_OK && tones.editions[ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED] == ORACLES_TONE_WARN);
    CHECK(!strcmp(t.edition_status[ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED], ZH_NO_JP) && !t.edition_help[ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED]);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    edition_rows("57h", &t, &l, 1);
    /* A Polish or Brazilian Portuguese patch without the Japanese ROM stays green: the Japanese ROM is the Chinese
     * patch's base alone. */
    edition_set(&nav.games[0], 2, ORACLES_ROM_ORIGINAL, 1, "Oracle of Ages PL (Kaxus).bps");
    edition_set(&nav.games[0], 3, ORACLES_ROM_ORIGINAL, 1, "Oracle of Ages PT-BR v1.0.ips");
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(tones.editions[2] == ORACLES_TONE_OK && tones.editions[3] == ORACLES_TONE_OK && tones.editions_worst == ORACLES_TONE_WARN);
    /* 57i: nothing given, Brazilian Portuguese highlighted: the longest help, whole on its line. */
    for (int e = 2; e < ORACLES_PAGE_EDITIONS; e++) edition_set(&nav.games[0], e, ORACLES_ROM_NONE, 0, "");
    nav.row = ORACLES_ROW_PT_BR_ROM;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(t.edition_help[3] && !strcmp(t.edition_folder[3], oracles_page_edition_help(3)));
    edition_rows("57i", &t, &l, 1);
    /* Every help whole on its line in either layout. */
    for (int layout = 0; layout < 2; layout++)
        for (int e = 2; e < ORACLES_PAGE_EDITIONS; e++) {
            nav.layout = layout ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
            nav.row = oracles_page_edition_row(e);
            oracles_ui_game_texts(&nav, &t, state, &tones);
            oracles_ui_layout_game(nav.layout, &t, &l);
            CHECK(t.edition_help[e] && !strcmp(t.edition_folder[e], oracles_page_edition_help(e)));
        }
    /* 57j: Language, 16:9, the simplified Chinese patch alone, the focus on 简体中文 greyed: the note asks for the
     * Japanese ROM; the dot on Editions. */
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    nav.android = 0;
    oracles_home_input(&nav, ORACLES_INPUT_KEYBOARD);
    nav.editions = 0;
    edition_set(&nav.games[0], ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED, ORACLES_ROM_ORIGINAL, 1, "OoA_JP_to_ZHCN.bps");
    nav.row = ORACLES_ROW_LANGUAGE;
    nav.language_shown = ORACLES_PAGE_CHINESE_SIMPLIFIED;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(!strcmp(t.language_note, "Needs your Japanese ROM, the patch's base: Cartridge \xe2\x80\xba Editions."));
    CHECK(!strcmp(t.editions_summary, "European") && t.editions_dot);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    editions_link("57j", &l, 0);
    layout_box("57j", "editions dot", &l.editions_dot);
    language_row("57j", &t, &l, 0);
    /* 繁體中文, without a source of its own, asks for it. */
    nav.language_shown = ORACLES_PAGE_CHINESE_TRADITIONAL;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(!strcmp(t.language_note, "Needs your Traditional Chinese ROM or patch: Cartridge \xe2\x80\xba Editions."));
}

static OraclesHomeAlert alert_of(OraclesHomeNav *nav, int game);

/* The Chinese and Korean sources: each language's reason without it; a Chinese ROM giving its language alone, the
 * patch with the Japanese ROM recognized alone, orange without it ("!" beside Cartridge, the dot on Editions), its
 * language greyed; removing the Japanese ROM, or the source, setting the language back to English (US); Korean's
 * ROM and its versions; the statuses red for another file; never a fan game's. */
static void chinese_and_korean_sources(void)
{
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesHomeNav nav;
    OraclesUiGameTexts t;
    OraclesUiGameTones tones;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    game_1h(&nav.games[1]);
    nav.screen = ORACLES_SCREEN_GAME;
    OraclesHomeGame *a = &nav.games[0];
    CHECK(!strcmp(oracles_page_language_names[ORACLES_PAGE_CHINESE_SIMPLIFIED], ZH_SIMPLIFIED)
          && !strcmp(oracles_page_language_names[ORACLES_PAGE_CHINESE_TRADITIONAL], ZH_TRADITIONAL)
          && !strcmp(oracles_page_language_names[ORACLES_PAGE_KOREAN], KOREAN));
    CHECK(!strcmp(oracles_page_edition_labels[ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED], "Simplified Chinese")
          && !strcmp(oracles_page_edition_labels[ORACLES_PAGE_EDITION_CHINESE_TRADITIONAL], "Traditional Chinese")
          && !strcmp(oracles_page_edition_labels[ORACLES_PAGE_EDITION_KOREAN], "Korean"));
    CHECK(!strcmp(oracles_page_language_reason(a, ORACLES_PAGE_CHINESE_TRADITIONAL), "Needs your Traditional Chinese ROM or patch: Cartridge \xe2\x80\xba Editions."));
    CHECK(!strcmp(oracles_page_language_reason(a, ORACLES_PAGE_KOREAN), "Needs your Korean ROM or patch: Cartridge \xe2\x80\xba Editions."));
    char status[ORACLES_HOME_TEXT_LENGTH];
    OraclesTone tone;
    nav.editions = 1;
    oracles_page_edition_status(&nav, ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED, status, sizeof status, &tone);
    CHECK(!strcmp(status, "ROM or patch") && tone == ORACLES_TONE_NONE);
    oracles_page_edition_status(&nav, ORACLES_PAGE_EDITION_KOREAN, status, sizeof status, &tone);
    CHECK(!strcmp(status, "ROM or patch") && tone == ORACLES_TONE_NONE);
    /* A simplified Chinese ROM: the language, without the Japanese ROM. */
    edition_set(a, ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED, ORACLES_ROM_ORIGINAL, 0, "Oracle of Ages (ZHCN).gbc");
    oracles_page_edition_status(&nav, ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED, status, sizeof status, &tone);
    CHECK(!strcmp(status, "The translation by " ZH_AUTHORS ", already in this ROM") && tone == ORACLES_TONE_OK);
    CHECK(oracles_page_language_available(a, ORACLES_PAGE_CHINESE_SIMPLIFIED) && oracles_page_alert(&nav, 0) == ORACLES_HOME_ALERT_NONE);
    a->language = ORACLES_PAGE_CHINESE_SIMPLIFIED;
    nav.editions = 0;
    texts_of(&nav, &t, state);
    CHECK(!strcmp(t.language_explanation, ZH_CREDIT) && !t.language_note[0] && !strcmp(t.editions_summary, "Simplified Chinese"));
    /* Its patch: orange without the Japanese ROM, the language greyed, "!" beside Cartridge and the dot on Editions. */
    edition_set(a, ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED, ORACLES_ROM_ORIGINAL, 1, "OoA_JP_to_ZHCN.bps");
    CHECK(!oracles_page_language_available(a, ORACLES_PAGE_CHINESE_SIMPLIFIED) && oracles_page_language(&nav, a) == 0);
    oracles_page_edition_status(&nav, ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED, status, sizeof status, &tone);
    CHECK(!strcmp(status, ZH_NO_JP) && tone == ORACLES_TONE_WARN);
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_WARN);
    nav.screen = ORACLES_SCREEN_GAME;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(t.editions_dot && tones.editions_worst == ORACLES_TONE_WARN && !strcmp(t.editions_summary, "None"));
    /* Language asks for what the patch misses, the ROM it applies to; the other Chinese, with no source, for its own. */
    CHECK(!strcmp(oracles_page_language_reason(a, ORACLES_PAGE_CHINESE_SIMPLIFIED), "Needs your Japanese ROM, the patch's base: Cartridge \xe2\x80\xba Editions."));
    CHECK(!strcmp(oracles_page_language_reason(a, ORACLES_PAGE_CHINESE_TRADITIONAL), "Needs your Traditional Chinese ROM or patch: Cartridge \xe2\x80\xba Editions."));
    /* With the Japanese ROM: the language, green. */
    edition_set(a, 1, ORACLES_ROM_ORIGINAL, 0, "Oracle of Ages (Japan).gbc");
    CHECK(oracles_page_language_available(a, ORACLES_PAGE_CHINESE_SIMPLIFIED) && oracles_page_language(&nav, a) == ORACLES_PAGE_CHINESE_SIMPLIFIED);
    oracles_page_edition_status(&nav, ORACLES_PAGE_EDITION_CHINESE_SIMPLIFIED, status, sizeof status, &tone);
    CHECK(!strcmp(status, "The patch by " ZH_AUTHORS ", on your Japanese ROM") && tone == ORACLES_TONE_OK);
    CHECK(oracles_page_alert(&nav, 0) == ORACLES_HOME_ALERT_NONE);
    oracles_ui_game_texts(&nav, &t, state, &tones);
    CHECK(!t.editions_dot && !strcmp(t.editions_summary, "Japanese, Simplified Chinese"));
    /* Removing the Japanese ROM: back to English (US). */
    nav.editions = 1;
    nav.row = ORACLES_ROW_JP_ROM;
    nav.eu_action = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && a->editions[0].state == ORACLES_ROM_NONE && a->language == 0);
    /* Removing a Korean source: its language back to English (US) too; the others' kept. */
    edition_set(a, ORACLES_PAGE_EDITION_KOREAN, ORACLES_ROM_ORIGINAL, 0, "Oracle of Ages (Korean, Herrero).gbc");
    oracles_page_edition_status(&nav, ORACLES_PAGE_EDITION_KOREAN, status, sizeof status, &tone);
    CHECK(!strcmp(status, "Herrero and team's ROM 1.02, already patched") && tone == ORACLES_TONE_OK);
    a->language = ORACLES_PAGE_KOREAN;
    nav.row = ORACLES_ROW_KO_ROM;
    nav.eu_action = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && a->language == 0);
    nav.eu_action = 0;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_KO_ROM);
    /* Red for another file. */
    edition_set(a, ORACLES_PAGE_EDITION_CHINESE_TRADITIONAL, ORACLES_ROM_UNRECOGNISED, 1, "OoS_JP_to_ZHTW.bps");
    oracles_page_edition_status(&nav, ORACLES_PAGE_EDITION_CHINESE_TRADITIONAL, status, sizeof status, &tone);
    CHECK(!strcmp(status, "Not the Chinese fan translation of Oracle of Ages") && tone == ORACLES_TONE_ERROR);
    CHECK(oracles_page_alert(&nav, 0) == ORACLES_HOME_ALERT_ERROR);
    /* Seasons' Korean version. */
    edition_set(&nav.games[1], ORACLES_PAGE_EDITION_KOREAN, ORACLES_ROM_ORIGINAL, 0, "Oracle of Seasons (Korean, Herrero).gbc");
    nav.entry = ORACLES_HOME_SEASONS;
    oracles_page_edition_status(&nav, ORACLES_PAGE_EDITION_KOREAN, status, sizeof status, &tone);
    CHECK(!strcmp(status, "Herrero and team's ROM 1.00, already patched"));
    /* Never a fan game's: its six languages. */
    nav.games[ORACLES_HOME_GAME_MOONRISE].fan = oracles_home_fan_game(ORACLES_HOME_GAME_MOONRISE);
    CHECK(oracles_page_language_count(&nav.games[ORACLES_HOME_GAME_MOONRISE]) == ORACLES_PAGE_EUROPEAN_LANGUAGES);
    nav.games[ORACLES_HOME_GAME_MOONRISE].editions[ORACLES_PAGE_EDITION_KOREAN - 1].state = ORACLES_ROM_ORIGINAL;
    CHECK(!oracles_page_language_available(&nav.games[ORACLES_HOME_GAME_MOONRISE], ORACLES_PAGE_KOREAN));
}

/* Brazilian Portuguese, which the mockup does not draw yet: the ninth language, on a third line, its frame the others'
 * size, its short name held in it with a margin either side; greyed without its source, with its reason; with it, its
 * credit by game in the explanation's place, no note; Cartridge › Editions' fourth row with Kl3b1nh0's patch, its zip,
 * or another file; removed there, the language back to English (US).  In 16:9 and at 640x480. */
static void layout_brazilian(void)
{
    for (int four_three = 0; four_three < 2; four_three++) {
        const OraclesUiLayout layout = four_three ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        OraclesHomeNav nav;
        oracles_home_init(&nav);
        game_1h(&nav.games[0]);
        nav.screen = ORACLES_SCREEN_GAME;
        nav.layout = layout;
        OraclesHomeGame *g = &nav.games[0];
        eu_recognized(g, 0);
        char state[ORACLES_HOME_STATE_LENGTH];
        OraclesUiGameTexts t;
        OraclesUiGameLayout l, without;
        nav.row = ORACLES_ROW_LANGUAGE;
        texts_of(&nav, &t, state);
        CHECK(t.language_count == ORACLES_PAGE_LANGUAGES && oracles_page_language_visible(g, ORACLES_PAGE_PORTUGUESE_BR)
              && !oracles_page_language_available(g, ORACLES_PAGE_PORTUGUESE_BR));
        CHECK(!strcmp(oracles_page_language_reason(g, ORACLES_PAGE_PORTUGUESE_BR), "Needs your Brazilian Portuguese ROM or patch: Cartridge \xe2\x80\xba Editions."));
        oracles_ui_layout_game(layout, &t, &without);
        /* Left from English (US) past the Chinese and Korean: Brazilian Portuguese, greyed, with its reason in the note's
         * place, not kept. */
        left_past_cjk(&nav);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_PORTUGUESE_BR && g->language == 0);
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.language_note, "Needs your Brazilian Portuguese ROM or patch: Cartridge \xe2\x80\xba Editions."));
        nav.language_shown = -1;
        /* Kl3b1nh0's patch in its zip: the ninth language; left from English (US) past the Chinese and Korean takes it. */
        OraclesHomeEdition *e = &g->editions[2];
        e->state = ORACLES_ROM_ORIGINAL;
        e->patch = 2;
        snprintf(e->file, sizeof e->file, "Oracle_of_Ages_PT-BR_v1.0.zip");
        snprintf(e->folder, sizeof e->folder, "C:\\Users\\sam\\Games\\Oracles");
        CHECK(oracles_page_language_visible(g, ORACLES_PAGE_PORTUGUESE_BR) && oracles_page_languages_available(g) == ORACLES_PAGE_EUROPEAN_LANGUAGES + 1);
        left_past_cjk(&nav);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && g->language == ORACLES_PAGE_PORTUGUESE_BR);
        texts_of(&nav, &t, state);
        CHECK(t.language_count == ORACLES_PAGE_LANGUAGES && t.language_order[ORACLES_PAGE_PORTUGUESE_BR] == ORACLES_PAGE_PORTUGUESE_BR && t.language_columns == 4);
        CHECK(!strcmp(t.language_explanation, "Fan translation by Kl3b1nh0 (E4T), after Luccasdavid (Disco Voador Romhacking).") && !t.language_note[0]);
        CHECK(!strcmp(t.editions_summary, "European, Brazilian Portuguese"));
        CHECK(!strcmp(oracles_page_language_names[ORACLES_PAGE_PORTUGUESE_BR], "Portugu\xc3\xaa" "s (BR)"));
        oracles_ui_layout_game(layout, &t, &l);
        const OraclesUiBox *pt = &l.languages[ORACLES_PAGE_PORTUGUESE_BR].box, *first = &l.languages[0].box, *row = &l.rows[ORACLES_ROW_LANGUAGE];
        /* Its line the Chinese and Korean names' too, as tall as theirs, the fallback's glyphs taller than the Latin ones. */
        CHECK(pt->y > l.languages[ORACLES_PAGE_POLISH].box.y && pt->x == first->x && pt->h == l.languages[ORACLES_PAGE_KOREAN].box.h);
        CHECK(pt->y + pt->h <= row->y + row->h && row->h == without.rows[ORACLES_ROW_LANGUAGE].h);
        /* Its short name held in its frame, the others' width (and the first line's height), with at least 6 pixels
         * either side, as every name. */
        for (int k = 0; k < ORACLES_PAGE_LANGUAGES; k++) {
            const OraclesUiBox *box = &l.languages[k].box;
            const OraclesUiLine *name = &l.languages[k].name;
            CHECK(box->w == first->w && name->x - box->x >= 6.0f && box->x + box->w - (name->x + name->w) >= 6.0f);
        }
        CHECK(l.rows[ORACLES_ROW_PLAY].y >= row->y + row->h && l.rows[ORACLES_ROW_PLAY].y == without.rows[ORACLES_ROW_PLAY].y);
        /* Seasons: its own credit. */
        nav.games[1] = *g;
        nav.entry = ORACLES_HOME_SEASONS;
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.language_explanation, "Fan translation by Kl3b1nh0 (E4T), after R_Lopes and Fserve (Tradu-Roms)."));
        nav.entry = ORACLES_HOME_AGES;
        /* Cartridge › Editions: the fourth row, its zip; the patch itself, the ROM it makes, another file. */
        nav.row = ORACLES_ROW_EDITIONS;
        CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.editions);
        nav.row = ORACLES_ROW_PT_BR_ROM;
        texts_of(&nav, &t, state);
        /* Its status credits the translation and the one it revises, by game, whole in its line (no ellipsis), the patch,
         * its zip or the ROM it makes. */
        for (int game = 0; game < 2; game++)
            for (int kind = 0; kind < 3; kind++) {
                nav.games[1] = *g;
                nav.games[game].editions[2].patch = kind;
                nav.entry = game ? ORACLES_HOME_SEASONS : ORACLES_HOME_AGES;
                texts_of(&nav, &t, state);
                char expected[ORACLES_HOME_TEXT_LENGTH];
                snprintf(expected, sizeof expected, "Kl3b1nh0's %s 1.0 (E4T), after %s", kind ? "patch" : "ROM",
                         game ? "R_Lopes and Fserve (Tradu-Roms)" : "Luccasdavid (Disco Voador Romhacking)");
                OraclesUiGameLayout fit;
                oracles_ui_layout_game(layout, &t, &fit);
                CHECK(!strcmp(t.edition_status[3], expected) && t.edition_buttons[3] == 2);
            }
        nav.entry = ORACLES_HOME_AGES;
        e->patch = 2;
        texts_of(&nav, &t, state);
        CHECK(!strcmp(oracles_page_edition_labels[3], "Brazilian Portuguese") && !strcmp(t.edition_file[3], "Oracle_of_Ages_PT-BR_v1.0.zip"));
        oracles_ui_layout_game(layout, &t, &l);
        CHECK(l.rows[ORACLES_ROW_PT_BR_ROM].y > l.rows[ORACLES_ROW_PL_ROM].y && l.edition_labels[3].count >= 1);
        e->state = ORACLES_ROM_UNRECOGNISED;
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.edition_status[3], "Not Kl3b1nh0's translation 1.0 (E4T) of Oracle of Ages") && oracles_page_alert(&nav, 0) == ORACLES_HOME_ALERT_ERROR);
        CHECK(oracles_page_language_visible(g, ORACLES_PAGE_PORTUGUESE_BR) && !oracles_page_language_available(g, ORACLES_PAGE_PORTUGUESE_BR)
              && oracles_page_language(&nav, g) == 0);
        /* Another file than Kaxus's Polish translation 1.0, the version named as for Brazilian Portuguese, whole in its
         * line (no ellipsis) on either game, Seasons' the longer. */
        for (int game = 0; game < 2; game++) {
            nav.games[1] = *g;
            OraclesHomeEdition *polish = &nav.games[game].editions[1];
            polish->state = ORACLES_ROM_UNRECOGNISED;
            snprintf(polish->file, sizeof polish->file, "Oracle of %s PL v0.9 (Kaxus).bps", game ? "Seasons" : "Ages");
            snprintf(polish->folder, sizeof polish->folder, "C:\\Users\\sam\\Games\\Oracles");
            nav.entry = game ? ORACLES_HOME_SEASONS : ORACLES_HOME_AGES;
            texts_of(&nav, &t, state);
            OraclesUiGameLayout fit;
            oracles_ui_layout_game(layout, &t, &fit);
            char expected[ORACLES_HOME_TEXT_LENGTH];
            snprintf(expected, sizeof expected, "Not Kaxus's Polish translation 1.0 of Oracle of %s", game ? "Seasons" : "Ages");
            CHECK(!strcmp(t.edition_status[2], expected));
            memset(polish, 0, sizeof *polish);
        }
        nav.entry = ORACLES_HOME_AGES;
        memset(e, 0, sizeof *e);
        texts_of(&nav, &t, state);
        CHECK(!strcmp(t.edition_status[3], "ROM or patch") && t.edition_buttons[3] == 1);
        /* Empty and highlighted, its help in its folder's place, whole on its line, the longest of the helps. */
        static const char pt_help[] = "Your Brazilian Portuguese ROM, or Kl3b1nh0's patch: it goes on your US ROM.";
        CHECK(t.edition_help[3] && !strcmp(t.edition_folder[3], pt_help) && !strcmp(oracles_page_edition_help(3), pt_help));
        for (int other = 0; other < ORACLES_PAGE_EDITIONS; other++) CHECK(other == 3 || !t.edition_help[other]);
        oracles_ui_layout_game(layout, &t, &l);
        CHECK(!strcmp(t.edition_folder[3], pt_help));
        /* Recognized again, then removed on its row: no file, English (US). */
        e->state = ORACLES_ROM_ORIGINAL;
        snprintf(e->file, sizeof e->file, "Oracle of Ages PT-BR v1.0.ips");
        g->language = ORACLES_PAGE_PORTUGUESE_BR;
        nav.eu_action = 1;
        CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && e->state == ORACLES_ROM_NONE && !e->file[0] && g->language == 0);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_PT_BR_ROM);
    }
}

/* A fan game's rows of a frame of turn 16, its Language row after Save. */
static void fan_language_rows(const char *frame, const OraclesUiGameTexts *t, const OraclesUiGameLayout *l, int four_three)
{
    void (*line)(const char *, const char *, const OraclesUiLine *) = four_three ? layout_line : layout_text;
    line(frame, "Base ROM", &l->label_rom);
    line(frame, "Patch", &l->label_patch);
    line(frame, "Save", &l->label_save);
    layout_box(frame, "base row", &l->rows[ORACLES_ROW_ROM]);
    layout_box(frame, "patch row", &l->rows[ORACLES_ROW_PATCH]);
    layout_box(frame, "Save row", &l->rows[ORACLES_ROW_SAVE]);
    language_row(frame, t, l, four_three);
    line(frame, "Play dot", &l->play_dot);
    if (!four_three) layout_box(frame, "panel", &l->panel);
}

/* Turn 16, with the fan games' languages on (the mockup's fanLang): a fan game's Language row, the European ROM its
 * Oracle's page names.  Moonrise Regalia in French (16a), in 4:3 (16b) and at 640x480 (16c); Gifts of Kinomi without the
 * European ROM of Ages, its European languages greyed (16d); Temple of Seasons in English (EU) (16e). */
static void layout_turn_16(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    nav.fan_languages = 1;
    game_1k(&nav);
    OraclesHomeGame *g = &nav.games[ORACLES_HOME_GAME_MOONRISE];
    eu_recognized(g, 2);
    nav.row = ORACLES_ROW_LANGUAGE;
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    texts_of(&nav, &t, state);
    CHECK(!t.european && t.languages && oracles_page_language(&nav, g) == 2);
    CHECK(!strcmp(t.language_explanation, "Texts the fan game shares with Oracle of Ages, from its European edition."));
    CHECK(!strcmp(t.language_note, "Only the texts it shares with Oracle of Ages are translated; its own dialogues stay in English."));
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    fan_language_rows("16a", &t, &l, 0);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    fan_language_rows("16b", &t, &l, 1);
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    fan_language_rows("16c", &t, &l, 1);
    /* English (US) on Moonrise: its own text, no note. */
    g->language = 0;
    texts_of(&nav, &t, state);
    CHECK(!strcmp(t.language_explanation, "The original text of your fan game.") && !t.language_note[0]);

    oracles_home_init(&nav);
    nav.fan_languages = 1;
    game_fan(&nav, &kinomi_frames);
    g = &nav.games[ORACLES_HOME_GAME_KINOMI];
    g->language = 2;   /* settings.txt's, kept while the European ROM of Ages is missing */
    nav.row = ORACLES_ROW_LANGUAGE;
    texts_of(&nav, &t, state);
    CHECK(!oracles_page_language_available(g, 1) && oracles_page_language(&nav, g) == 0 && !t.language_note[0]);
    CHECK(!strcmp(t.language_explanation, "Choose the European ROM of Oracle of Ages in its Cartridge to play it in another language."));
    CHECK(t.language_count == ORACLES_PAGE_EUROPEAN_LANGUAGES && t.language_columns == 3);
    /* Its six languages on two lines of three, those of the European ROM greyed; right stops on English (EU), then on
     * French (16d), their Oracle's European ROM named under the explanation, never kept. */
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.language_shown == 1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.language_shown == 2 && g->language == 2);
    texts_of(&nav, &t, state);
    CHECK(!strcmp(t.language_note, "Needs your European ROM of Oracle of Ages: its Cartridge \xe2\x80\xba Editions.") && oracles_page_language(&nav, g) == 0);
    CHECK(!strcmp(t.language_explanation, "Choose the European ROM of Oracle of Ages in its Cartridge to play it in another language."));
    CHECK(!oracles_page_language_dimmed(g));
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    fan_language_rows("16d", &t, &l, 0);
    /* As the canvas draws 16d, without the patch: its status on two lines, the rows under it lower (16d no patch). */
    const OraclesHomeGame saved = *g;
    g->patch = g->image = ORACLES_ROM_NONE;
    g->patch_file[0] = g->patch_folder[0] = g->save_file[0] = 0;
    g->usable = 0;
    texts_of(&nav, &t, state);
    CHECK(!strcmp(t.patch_status, "No patch: the BPS patch of Gifts of Kinomi 1.1.2 is expected"));
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    CHECK(l.patch_status.count == 2u);
    fan_language_rows("16d no patch", &t, &l, 0);
    layout_text("16d no patch", "patch status", &l.patch_status.lines[0]);
    *g = saved;
    nav.language_shown = -1;
    /* Recognized, but its Oracle's ROM not the original: English (US) alone, the European languages hidden, the row
     * dimmed. */
    g->eu = ORACLES_ROM_ORIGINAL;
    CHECK(oracles_page_language(&nav, g) == 2);
    g->rom = ORACLES_ROM_UNRECOGNISED;
    CHECK(!oracles_page_language_available(g, 1) && oracles_page_language(&nav, g) == 0);
    int shown[ORACLES_PAGE_LANGUAGES];
    CHECK(oracles_page_languages_shown(g, shown) == 1 && shown[0] == 0 && !oracles_page_language_visible(g, 2));
    CHECK(oracles_page_language_dimmed(g));
    g->eu = ORACLES_ROM_NONE;
    CHECK(oracles_page_languages_shown(g, shown) == 1);

    oracles_home_init(&nav);
    nav.fan_languages = 1;
    game_fan(&nav, &temple_frames);
    g = &nav.games[ORACLES_HOME_GAME_TEMPLE];
    eu_recognized(g, 1);
    nav.row = ORACLES_ROW_LANGUAGE;
    texts_of(&nav, &t, state);
    CHECK(!strcmp(t.language_explanation, "Texts the fan game shares with Oracle of Seasons, from its European edition."));
    CHECK(!strcmp(t.language_note, "Only the texts it shares with Oracle of Seasons are translated; its own dialogues stay in English."));
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    fan_language_rows("16e", &t, &l, 0);
    g->eu = ORACLES_ROM_NONE;
    CHECK(oracles_page_language_visible(g, 2) && !strcmp(oracles_page_language_reason(g, 2), "Needs your European ROM of Oracle of Seasons: its Cartridge \xe2\x80\xba Editions."));
}

/* European ROM's buttons and the languages, by the keys and the pointer. */
static void languages_navigation(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    OraclesHomeGame *g = &nav.games[0];
    nav.focus = 1;
    oracles_home_act(&nav, ORACLES_HOME_OK);
    CHECK(nav.screen == ORACLES_SCREEN_GAME && nav.row == ORACLES_ROW_ROM && nav.eu_action == 0);
    char note[ORACLES_HOME_TEXT_LENGTH];
    /* No European ROM: on Cartridge › Editions, Choose… alone, left and right change nothing; Language greyed: nothing
     * changes it. */
    nav.row = ORACLES_ROW_EDITIONS;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.editions && nav.row == ORACLES_ROW_EU_ROM);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.eu_action == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_EU_ROM);
    CHECK(oracles_page_click(&nav, ORACLES_ROW_EU_ROM, 0) == ORACLES_HOME_CHOOSE_EU_ROM);
    CHECK(oracles_page_click(&nav, ORACLES_ROW_LANGUAGE, 0) == ORACLES_HOME_STAY && nav.row == ORACLES_ROW_EU_ROM);   /* not on this page */
    oracles_home_act(&nav, ORACLES_HOME_BACK);
    nav.row = ORACLES_ROW_LANGUAGE;
    oracles_page_language_note(&nav, g, note, sizeof note);
    CHECK(!strcmp(oracles_page_language_explanation(&nav, g), "The original text of your US ROM.") && !note[0]);
    /* English alone: the European languages, 日本語 and Polski, greyed, still show their reason, by the keys and the
     * pointer, never kept. */
    int shown[ORACLES_PAGE_LANGUAGES];
    CHECK(oracles_page_languages_shown(g, shown) == ORACLES_PAGE_LANGUAGES && oracles_page_languages_available(g) == 1);
    CHECK(oracles_page_language_visible(g, 2) && !oracles_page_language_available(g, 2));
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.language_shown == 1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.language_shown == 2 && g->language == 0);
    oracles_page_language_note(&nav, g, note, sizeof note);
    CHECK(!strcmp(note, "Needs your European ROM: Cartridge \xe2\x80\xba Editions."));
    CHECK(!strcmp(oracles_page_language_explanation(&nav, g), "The original text of your US ROM.") && oracles_page_language(&nav, g) == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.language_shown == 3 && g->language == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == 2);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == 1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == -1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_KOREAN);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.language_shown == -1 && g->language == 0);
    CHECK(oracles_page_click(&nav, ORACLES_ROW_LANGUAGE, 2) == ORACLES_HOME_STAY && nav.language_shown == 2 && g->language == 0);
    oracles_page_language_note(&nav, g, note, sizeof note);
    CHECK(!strcmp(note, "Needs your European ROM: Cartridge \xe2\x80\xba Editions."));
    CHECK(oracles_page_click(&nav, ORACLES_ROW_LANGUAGE, 0) == ORACLES_HOME_STAY && nav.language_shown == -1 && g->language == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_KOREAN);
    CHECK(oracles_page_click(&nav, ORACLES_ROW_LANGUAGE, ORACLES_PAGE_JAPANESE) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_JAPANESE);
    oracles_page_language_note(&nav, g, note, sizeof note);
    CHECK(!strcmp(note, "Needs your Japanese ROM: Cartridge \xe2\x80\xba Editions.") && g->language == 0);
    nav.language_shown = -1;
    /* Recognized: the languages go round, each choice there kept (ORACLES_HOME_STORE), 日本語 and Polski, without their
     * sources, shown and not kept; the home screen names the choice beside Cartridge. */
    eu_recognized(g, 0);
    CHECK(oracles_page_language_available(g, 2) && !oracles_page_language_reason(g, 2) && oracles_page_languages_shown(g, shown) == ORACLES_PAGE_LANGUAGES);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && g->language == 1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && g->language == 2);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && g->language == 0);
    left_past_cjk(&nav);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_PORTUGUESE_BR && g->language == 0);
    oracles_page_language_note(&nav, g, note, sizeof note);
    CHECK(!strcmp(note, "Needs your Brazilian Portuguese ROM or patch: Cartridge \xe2\x80\xba Editions."));
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_POLISH && g->language == 0);
    oracles_page_language_note(&nav, g, note, sizeof note);
    CHECK(!strcmp(note, "Needs your Polish ROM or patch: Cartridge \xe2\x80\xba Editions."));
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_JAPANESE);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && g->language == 5 && nav.language_shown == -1);
    CHECK(oracles_page_click(&nav, ORACLES_ROW_LANGUAGE, ORACLES_PAGE_JAPANESE) == ORACLES_HOME_STAY && nav.language_shown == ORACLES_PAGE_JAPANESE);
    CHECK(oracles_page_click(&nav, ORACLES_ROW_LANGUAGE, 2) == ORACLES_HOME_STORE && g->language == 2);
    CHECK(oracles_page_click(&nav, ORACLES_ROW_LANGUAGE, 2) == ORACLES_HOME_STAY && oracles_page_click(&nav, ORACLES_ROW_LANGUAGE, -1) == ORACLES_HOME_STAY);
    CHECK(!strcmp(oracles_page_language_explanation(&nav, g), "The European edition's text, from your European ROM."));
    oracles_page_language_note(&nav, g, note, sizeof note);
    CHECK(!strcmp(note, "Where the official translation was wrong, the port corrects it."));
    OraclesHomeItem items[ORACLES_HOME_MAX_ITEMS];
    oracles_home_items(&nav, items);
    CHECK(items[1].note && !strcmp(items[1].note, "Fran\xc3\xa7" "ais") && !strcmp(items[3].note, "Profile: Enhanced"));
    CHECK(oracles_page_click(&nav, ORACLES_ROW_LANGUAGE, 1) == ORACLES_HOME_STORE && g->language == 1);
    oracles_home_items(&nav, items);
    CHECK(items[1].note && !strcmp(items[1].note, "English (EU)"));
    /* European ROM: right moves to Remove, left back to Change…; Remove forgets the file and the language. */
    nav.editions = 1;
    nav.row = ORACLES_ROW_EU_ROM;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.eu_action == 1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.eu_action == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_CHOOSE_EU_ROM && g->eu == ORACLES_ROM_ORIGINAL);
    oracles_home_act(&nav, ORACLES_HOME_RIGHT);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && g->eu == ORACLES_ROM_NONE && g->language == 0 && nav.eu_action == 0);
    oracles_home_items(&nav, items);
    CHECK(items[1].note == NULL);
    /* By the pointer: Remove removes, the rest of the row opens the dialog. */
    eu_recognized(g, 3);
    CHECK(oracles_page_click(&nav, ORACLES_ROW_EU_ROM, -1) == ORACLES_HOME_CHOOSE_EU_ROM && nav.eu_action == 0);
    CHECK(oracles_page_click(&nav, ORACLES_ROW_EU_ROM, 1) == ORACLES_HOME_STORE && g->eu == ORACLES_ROM_NONE && g->language == 0);
    /* A file that is not the game's European ROM, or one gone: English (US) alone, Change… and Remove. */
    eu_recognized(g, 2);
    g->eu = ORACLES_ROM_REFUSED;
    snprintf(g->eu_reason, sizeof g->eu_reason, "cannot open the file");
    char status[ORACLES_HOME_TEXT_LENGTH];
    OraclesTone tone;
    oracles_page_eu_status(&nav, status, sizeof status, &tone);
    CHECK(!strcmp(status, "Refused: cannot open the file.") && tone == ORACLES_TONE_ERROR && oracles_page_language(&nav, g) == 0);
    const char *labels[2];
    CHECK(oracles_page_eu_buttons(g, labels) == 2);
    /* An unrecognised US ROM: no Editions or Language row, Cartridge › Editions closed; down from Save goes to Play. */
    g->rom = ORACLES_ROM_UNRECOGNISED;
    oracles_page_keep_row(&nav);
    CHECK(!nav.editions);
    nav.row = ORACLES_ROW_SAVE;
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_PLAY);
    oracles_page_hover(&nav, ORACLES_ROW_LANGUAGE, -1);
    CHECK(nav.row == ORACLES_ROW_PLAY && oracles_page_click(&nav, ORACLES_ROW_EU_ROM, 0) == ORACLES_HOME_STAY);
    /* A fan game, its languages off as in the product: no European ROM or Language row, down from Save to Play, no
     * language beside Cartridge whatever settings.txt chose and its Oracle's European ROM recognized. */
    oracles_home_init(&nav);
    game_1h(&nav.games[ORACLES_HOME_GAME_AGES]);
    game_1k(&nav);
    OraclesHomeGame *fan = &nav.games[ORACLES_HOME_GAME_MOONRISE];
    fan->eu = ORACLES_ROM_ORIGINAL;
    fan->language = 2;
    CHECK(!oracles_page_eu_shown(fan) && !oracles_page_language_shown(&nav, fan) && oracles_page_language(&nav, fan) == 0);
    nav.row = ORACLES_ROW_SAVE;
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_PLAY);
    oracles_page_hover(&nav, ORACLES_ROW_LANGUAGE, -1);
    CHECK(nav.row == ORACLES_ROW_PLAY && oracles_page_click(&nav, ORACLES_ROW_LANGUAGE, 2) == ORACLES_HOME_STAY);
    nav.screen = ORACLES_SCREEN_HOME;
    oracles_home_items(&nav, items);
    CHECK(items[1].note == NULL);
    /* On (the mockup's fanLang): the Language row and no European ROM row, down from Save to Language, then Play; its
     * languages its Oracle's European ROM's, beside Cartridge too, and gone with it. */
    oracles_home_init(&nav);
    nav.fan_languages = 1;
    game_1h(&nav.games[ORACLES_HOME_GAME_AGES]);
    game_1k(&nav);
    CHECK(!oracles_page_eu_shown(fan) && oracles_page_language_shown(&nav, fan) && oracles_page_language(&nav, fan) == 0);
    nav.row = ORACLES_ROW_SAVE;
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_LANGUAGE);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && fan->language == 0);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_PLAY);
    eu_recognized(&nav.games[ORACLES_HOME_GAME_AGES], 0);
    fan->eu = ORACLES_ROM_ORIGINAL;
    nav.row = ORACLES_ROW_LANGUAGE;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && fan->language == 5);
    nav.screen = ORACLES_SCREEN_HOME;
    oracles_home_items(&nav, items);
    CHECK(items[1].note && !strcmp(items[1].note, "Espa\xc3\xb1" "ol"));
    /* The European ROM of Ages removed on its page: Moonrise back to English (US), its choice kept for later. */
    nav.entry = ORACLES_HOME_AGES;
    nav.screen = ORACLES_SCREEN_GAME;
    nav.editions = 1;
    nav.row = ORACLES_ROW_EU_ROM;
    nav.eu_action = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.games[ORACLES_HOME_GAME_AGES].eu == ORACLES_ROM_NONE);
    CHECK(fan->eu == ORACLES_ROM_NONE && fan->language == 5 && oracles_page_language(&nav, fan) == 0);
}

/* A refresh or a drop that hides the highlighted row: the highlight goes to the nearest row the page has, so that it
 * shows, and Down and OK act from there. */
static void kept_row(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_GAME;
    OraclesHomeGame *g = &nav.games[0];
    nav.row = ORACLES_ROW_LANGUAGE;
    oracles_page_keep_row(&nav);
    CHECK(nav.row == ORACLES_ROW_LANGUAGE);
    g->rom = ORACLES_ROM_UNRECOGNISED;   /* another ROM dropped on the page */
    oracles_page_keep_row(&nav);
    CHECK(nav.row == ORACLES_ROW_PLAY && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_START_AGES);
    nav.row = ORACLES_ROW_EU_ROM;
    oracles_page_keep_row(&nav);
    CHECK(nav.row == ORACLES_ROW_SAVE);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_ROW_PLAY);
    g->rom = ORACLES_ROM_REFUSED;
    g->usable = 0;
    g->save_file[0] = 0;
    nav.row = ORACLES_ROW_EU_ROM;
    oracles_page_keep_row(&nav);
    CHECK(nav.row == ORACLES_ROW_SAVE && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY);
    /* A fan game, its languages off: no Language row to keep. */
    oracles_home_init(&nav);
    game_1k(&nav);
    nav.row = ORACLES_ROW_LANGUAGE;
    oracles_page_keep_row(&nav);
    CHECK(nav.row == ORACLES_ROW_PLAY);
    /* Elsewhere than a game's page, the row is Display's: left as it is. */
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.row = ORACLES_DISPLAY_VIEW;
    oracles_page_keep_row(&nav);
    CHECK(nav.row == ORACLES_DISPLAY_VIEW);
}

/* Frame 2q: an unrecognised ROM with Enhanced chosen plays in Faithful, and Display counts its sizes and draws its
 * window at 160x144, the profile row saying why. */
static void display_2q(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.games[0].rom = ORACLES_ROM_UNRECOGNISED;
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 2;
    CHECK(oracles_display_played_profile(&nav) == ORACLES_PROFILE_FAITHFUL);
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    CHECK(!strcmp(t.profile_note, "Enhanced needs an original ROM: this game plays in Faithful."));
    layout_text("2q", "profile note", &l.profile_note);
    static const char *const sizes[4] = { "320\xc3\x97" "288", "480\xc3\x97" "432", "640\xc3\x97" "576", "7\xc3\x97 \xc2\xb7 1120\xc3\x97" "1008" };
    for (int i = 0; i < 4; i++) {
        char what[32];
        CHECK(!strcmp(t.window_sizes[i], sizes[i]));
        snprintf(what, sizeof what, "window %d size", i); layout_text("2q", what, &l.windows[i].size);
    }
    CHECK(t.window_reduced[0] == 0);
    layout_box("2q", "diagram window", &l.diagram_window);
    layout_text("2q", "diagram label", &l.diagram_label);
    /* A game without a ROM, and a fan game, show the profile chosen. */
    nav.games[0].usable = 0;
    CHECK(oracles_display_played_profile(&nav) == ORACLES_PROFILE_ENHANCED);
    nav.games[0].usable = 1;
    nav.entry = ORACLES_HOME_FAN;
    CHECK(oracles_display_played_profile(&nav) == ORACLES_PROFILE_ENHANCED);
}

/* Display from Moonrise Regalia: its title on two lines puts the diagram under both. */
static void display_2m(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1k(&nav);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 1;
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    layout_text("2m", "title", &l.head.title.lines[0]);
    layout_near("2m", "title box", "h", l.head.title.h);
    layout_box("2m", "diagram", &l.diagram);
    layout_text("2m", "diagram label", &l.diagram_label);
    /* A fan game has the compact text too: its page has the Text link where an Oracle's has it (26e, text link 4:3). */
    CHECK(oracles_display_row_shown(&nav, ORACLES_DISPLAY_TEXT));
    layout_box("26e", "text row", &l.rows[ORACLES_DISPLAY_TEXT]);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    layout_box("text link 4:3", "text row", &l.rows[ORACLES_DISPLAY_TEXT]);
    nav.row = ORACLES_DISPLAY_HUD;
    CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_TEXT);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_HUD);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_TEXT, -1) == ORACLES_HOME_STAY && nav.text_page && nav.row == ORACLES_DISPLAY_LETTERS);
}

static void layout_fan_page(const fan_frames *f)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_fan(&nav, f);
    char state[ORACLES_HOME_STATE_LENGTH], expected[ORACLES_HOME_TEXT_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    const char *p = f->page;
    layout_text(p, "over", &l.head.over);
    CHECK(l.head.title.count == 2 && !strcmp(l.head.title.text[0], f->title[0]) && !strcmp(l.head.title.text[1], f->title[1]));
    layout_text(p, "title", &l.head.title.lines[0]);
    layout_near(p, "title box", "h", l.head.title.h);
    layout_text(p, "state", &l.head.state);
    layout_text(p, "credit text", &l.head.credit);
    snprintf(expected, sizeof expected, "Original ROM, %s", f->base_name);
    CHECK(!strcmp(t.rom_status, expected));
    layout_text(p, "base file", &l.rom_file);
    layout_text(p, "base status", &l.rom_status.lines[0]);
    layout_box(p, "base row", &l.rows[ORACLES_ROW_ROM]);
    layout_text(p, "patch file", &l.patch_file);
    layout_text(p, "patch status", &l.patch_status.lines[0]);
    layout_box(p, "patch row", &l.rows[ORACLES_ROW_PATCH]);
    layout_text(p, "patch folder", &l.patch_folder);
    snprintf(expected, sizeof expected, "Patched image recognized: %s", f->file_stem);
    CHECK(!strcmp(t.image_status, expected));
    layout_text(p, "image status", &l.image_status);
    layout_text(p, "save file", &l.save_file);
    layout_text(p, "save line", &l.save_line);
    layout_box(p, "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_box(p, "Play row", &l.rows[ORACLES_ROW_PLAY]);
    layout_box(p, "panel", &l.panel);

    /* Without the patch, as Moonrise's page. */
    OraclesHomeGame *g = &nav.games[f->game];
    g->patch = g->image = ORACLES_ROM_NONE;
    g->patch_file[0] = g->patch_folder[0] = g->save_file[0] = 0;
    g->usable = 0;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_16_9, &t, &l);
    p = f->bare;
    layout_text(p, "state", &l.head.state);
    layout_text(p, "patch file", &l.patch_file);
    wrapped_status(p, &l);
    layout_text(p, "image status", &l.image_status);
    layout_text(p, "save file", &l.save_file);
    layout_text(p, "save line", &l.save_line);
    layout_box(p, "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_box(p, "panel", &l.panel);
    /* A base that is not the ROM its patch is made for. */
    char text[ORACLES_HOME_TEXT_LENGTH];
    OraclesTone tone;
    g->rom = ORACLES_ROM_UNRECOGNISED;
    oracles_page_rom_status(g, text, sizeof text, &tone);
    snprintf(expected, sizeof expected, "Unrecognized ROM, not %s", f->base_name);
    CHECK(!strcmp(text, expected) && tone == ORACLES_TONE_WARN);

    /* Display from the fan game. */
    oracles_home_init(&nav);
    game_fan(&nav, f);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 1;
    OraclesUiDisplayTexts d; OraclesUiDisplayLayout dl;
    oracles_ui_display_texts(&nav, &d);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &d, &dl);
    layout_text(f->display, "title", &dl.head.title.lines[0]);
    layout_near(f->display, "title box", "h", dl.head.title.h);
    layout_box(f->display, "diagram", &dl.diagram);
    layout_text(f->display, "diagram label", &dl.diagram_label);
}

/* Quality's row in 16:9 or 4:3: its label, its row, each choice's frame, name and second line, Custom's place laid out
 * whether it shows or not. */
static void display_quality_row(const char *frame, const OraclesUiDisplayTexts *t, const OraclesUiDisplayLayout *l)
{
    static const char *const ids[ORACLES_DISPLAY_QUALITIES + 1] = { "low", "medium", "high", "max", "custom" };
    static const char *const sets[ORACLES_DISPLAY_QUALITIES + 1] = { "Near \xc2\xb7 Fast", "Medium \xc2\xb7 Fast", "Far \xc2\xb7 Fast",
                                                                     "Far \xc2\xb7 Accurate", "By hand" };
    const int wide = layout_reference(frame, "Quality", "h") > 30.0f;   /* 4:3's label is 37 tall */
    if (wide) layout_line(frame, "Quality", &l->labels[ORACLES_DISPLAY_QUALITY].lines[0]);
    else layout_text(frame, "Quality", &l->labels[ORACLES_DISPLAY_QUALITY].lines[0]);
    for (int q = 0; q <= ORACLES_DISPLAY_QUALITIES; q++) {
        char what[48];
        CHECK(!strcmp(t->quality_sets[q], sets[q]));
        snprintf(what, sizeof what, "quality %s", ids[q]); layout_box(frame, what, &l->qualities[q].box);
        snprintf(what, sizeof what, "quality %s name", ids[q]);
        if (wide) layout_line(frame, what, &l->qualities[q].name); else layout_text(frame, what, &l->qualities[q].name);
        snprintf(what, sizeof what, "quality %s sets", ids[q]);
        if (wide) layout_line(frame, what, &l->qualities[q].size); else layout_text(frame, what, &l->qualities[q].size);
    }
    layout_box(frame, wide ? "quality grid" : "quality row", &l->rows[ORACLES_DISPLAY_QUALITY]);
}

/* Window's note and the line on its size under the diagram (16:9, turn 22), against a frame's: the note on two lines in
 * the title's column, the line (`line`, the probe of its text) in a block of two lines kept, 58 tall. */
static void window_notes(const char *frame, const char *line, const OraclesUiDisplayLayout *l)
{
    CHECK(l->window_note.count == 2 && l->window_reduced.count >= 1);
    layout_text(frame, "window note", &l->window_note.lines[0]);
    layout_near(frame, "window note", "top", l->window_note.lines[0].y);
    layout_near(frame, "window note", "h", l->window_note.lines[0].h);
    layout_near(frame, "window note", "width", l->window_note.w);
    layout_text(frame, line, &l->window_reduced.lines[0]);
    layout_near(frame, line, "top", l->window_reduced.lines[0].y);
    layout_near(frame, line, "h", l->window_reduced.lines[0].h);
    layout_near(frame, "fit", "y", l->window_reduced.lines[0].y);
    layout_near(frame, "fit", "h", l->window_reduced.h > 58.0f ? l->window_reduced.h : 58.0f);
}

/* HUD's row in 16:9 against a frame's: its label, its explanation on two lines, Original, Full width and Wide layout. */
static void hud_probes(const char *frame, const OraclesUiDisplayLayout *l)
{
    layout_text(frame, "HUD", &l->labels[ORACLES_DISPLAY_HUD].lines[0]);
    CHECK(l->explanations[6].count == 2);
    layout_near(frame, "hud explanation", "top", l->explanations[6].lines[0].y);
    layout_near(frame, "hud explanation", "width", l->explanations[6].w);
    layout_box(frame, "hud Original", &l->hud[0].box);
    layout_box(frame, "hud Full", &l->hud[1].box);
    layout_box(frame, "hud Wide", &l->hud[2].box);
    layout_box(frame, "hud Floating", &l->hud[3].box);
    layout_text(frame, "hud Original text", &l->hud[0].name);
    layout_text(frame, "hud Full text", &l->hud[1].name);
    layout_text(frame, "hud Wide text", &l->hud[2].name);
    layout_text(frame, "hud Floating text", &l->hud[3].name);
    layout_box(frame, "hud row", &l->rows[ORACLES_DISPLAY_HUD]);
    layout_near(frame, "hud grid", "y", l->rows[ORACLES_DISPLAY_HUD].y);
    layout_near(frame, "hud grid", "h", l->rows[ORACLES_DISPLAY_HUD].h);
}

/* The same in 4:3, with the help under the rows: HUD's short line and its empty note's. */
static void hud_probes_4_3(const char *frame, const OraclesUiDisplayLayout *l)
{
    layout_line(frame, "HUD", &l->labels[ORACLES_DISPLAY_HUD].lines[0]);
    layout_box(frame, "hud Original", &l->hud[0].box);
    layout_box(frame, "hud Full", &l->hud[1].box);
    layout_box(frame, "hud Wide", &l->hud[2].box);
    layout_box(frame, "hud Floating", &l->hud[3].box);
    layout_line(frame, "hud Original text", &l->hud[0].name);
    layout_line(frame, "hud Full text", &l->hud[1].name);
    layout_line(frame, "hud Wide text", &l->hud[2].name);
    layout_line(frame, "hud Floating text", &l->hud[3].name);
    layout_box(frame, "hud row", &l->rows[ORACLES_DISPLAY_HUD]);
    layout_box(frame, "picture row", &l->rows[ORACLES_DISPLAY_PICTURE]);
    layout_line(frame, "help text", &l->help);
    layout_near(frame, "help", "y", l->help.y);
    layout_near(frame, "help", "h", l->help.h);
    layout_near(frame, "help note", "y", l->help_note.y);
    layout_near(frame, "help note", "h", l->help_note.h);
}

static void display_2a_2b(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 2;
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    /* 2a, and 23f: Display as 1.2.0 ships it, measured from the prototype of turn 23 (release 1.2), the same. */
    static const char *const view_probes[3] = { "Near", "Medium", "Far" };
    for (int f = 0; f < 2; f++) {
        const char *frame = f ? "23f" : "2a";
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
        /* No state line under the title: the diagram comes 56 px under it. */
        layout_text(frame, "section", &l.head.section);
        layout_box(frame, "diagram", &l.diagram);
        /* The diagram shows the window Play will open: 4x reduced to 3x, 1440x810, centred on the screen. */
        layout_box(frame, "diagram window", &l.diagram_window);
        layout_text(frame, "diagram label", &l.diagram_label);
        CHECK(!strcmp(t.diagram_label, "1440\xc3\x97" "810 on a 1920\xc3\x97" "1080 screen"));
        /* Profile first: the two profiles framed with their surfaces, the chosen one's note. */
        layout_text(frame, "Profile", &l.labels[ORACLES_DISPLAY_PROFILE].lines[0]);
        for (int p = 0; p < 2; p++) {
            char what[32];
            snprintf(what, sizeof what, "profile %d", p); layout_text(frame, what, &l.profiles[p].name);
            snprintf(what, sizeof what, "profile %d size", p); layout_text(frame, what, &l.profiles[p].size);
        }
        layout_text(frame, "profile note", &l.profile_note);
        layout_box(frame, "Profile row", &l.rows[ORACLES_DISPLAY_PROFILE]);
        /* Quality under it: its four qualities and Custom's place, whichever is in effect. */
        display_quality_row(frame, &t, &l);
        /* Window next. */
        layout_text(frame, "Window", &l.labels[ORACLES_DISPLAY_WINDOW].lines[0]);
        static const char *const sizes[4] = { "960\xc3\x97" "540", "1440\xc3\x97" "810", "1920\xc3\x97" "1080", "4\xc3\x97 \xc2\xb7 1920\xc3\x97" "1080" };
        for (int i = 0; i < 4; i++) {
            char what[32];
            snprintf(what, sizeof what, "window %d", i); layout_text(frame, what, &l.windows[i].name);
            snprintf(what, sizeof what, "window %d size", i); layout_text(frame, what, &l.windows[i].size);
            CHECK(!strcmp(t.window_sizes[i], sizes[i]));
        }
        /* 4x makes 1920x1080: with its title bar the window is reduced to 3x on a 1080p screen, and a line says so, under
         * the diagram with Window's note; the row holds the windows alone. */
        CHECK(!strcmp(t.window_reduced, "Reduced to 3\xc3\x97 to fit this screen.") && oracles_display_fit(&nav) == 3);
        CHECK(t.window_fit == t.window_reduced);
        window_notes(frame, "reduced", &l);
        layout_box(frame, "Window row", &l.rows[ORACLES_DISPLAY_WINDOW]);
        /* View under it: each level framed with its size, far chosen; its explanation on two lines beside them. */
        CHECK(nav.display.view == 2 && l.view_explanation.count == 2);
        layout_text(frame, "View", &l.labels[ORACLES_DISPLAY_VIEW].lines[0]);
        layout_near(frame, "view explanation", "top", l.view_explanation.lines[0].y);
        layout_near(frame, "view explanation", "width", l.view_explanation.w);
        for (int v = 0; v < 3; v++) {
            char what[32];
            snprintf(what, sizeof what, "view %d", v); layout_text(frame, what, &l.views[v].name);
            snprintf(what, sizeof what, "view %d size", v); layout_text(frame, what, &l.views[v].size);
            snprintf(what, sizeof what, "view %s", view_probes[v]); layout_box(frame, what, &l.views[v].box);
        }
        CHECK(!strcmp(t.view_sizes[1], "384\xc3\x97" "216") && !strcmp(t.profile_sizes[ORACLES_PROFILE_ENHANCED], "480\xc3\x97" "270"));
        layout_box(frame, "View row", &l.rows[ORACLES_DISPLAY_VIEW]);
        /* HUD under it, Full width chosen: its explanation on two lines beside Original and Full width. */
        CHECK(nav.display.hud == 1);
        hud_probes(frame, &l);
        /* Picture, in Color correction's former place (turn 34): the panel's last row, a link with its summary; Color
         * correction is on its page. */
        CHECK(l.rows[ORACLES_DISPLAY_COLOUR].w == 0.0f && l.colour[0].box.w == 0.0f);
        layout_text(frame, "Picture", &l.labels[ORACLES_DISPLAY_PICTURE].lines[0]);
        layout_box(frame, "picture link", &l.picture_link);
        layout_box(frame, "picture row", &l.rows[ORACLES_DISPLAY_PICTURE]);
        /* Advanced sits under the diagram, its highlight past its label on both sides; the Advanced rows, the transitions
         * among them, are not laid out. */
        CHECK(l.rows[ORACLES_DISPLAY_TRANSITIONS].w == 0.0f && l.transitions_note.h == 0.0f);
        layout_box(frame, "panel", &l.panel);
        layout_text(frame, "Advanced", &l.advanced_label);
        layout_near(frame, "Advanced", "top", l.advanced_label.y);
        layout_box(frame, "advanced", &l.rows[ORACLES_DISPLAY_ADVANCED]);
        CHECK(l.rows[ORACLES_DISPLAY_CORE].w == 0.0f && l.rows[ORACLES_DISPLAY_VSYNC].w == 0.0f && l.rows[ORACLES_DISPLAY_WORKERS].w == 0.0f);
        CHECK(!strcmp(t.section, "Display"));
    }

    /* 2g: opened from the game, a note under the title says that the dimmed rows change from the home screen, once for
     * the page, on a line in the left column, which moves down under it (turn 29); color correction applies at once.
     * Profile, Quality and View, which the game keeps, are dimmed and inert, "Change it from the home screen." in place
     * of Profile's and Quality's notes and under View's explanation. */
    nav.in_game = 1;
    nav.playing = ORACLES_PROFILE_ENHANCED;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    CHECK(!strcmp(t.profile_note, "Change it from the home screen.") && t.quality_note == t.profile_note && t.view_note == t.profile_note);
    layout_text("2g", "profile note", &l.profile_note);
    layout_text("2g", "quality note", &l.quality_note);
    layout_text("2g", "view reason", &l.view_note);
    layout_near("2g", "view explanation", "top", l.view_explanation.lines[0].y);
    layout_box("2g", "quality row", &l.rows[ORACLES_DISPLAY_QUALITY]);
    layout_box("2g", "Text row", &l.rows[ORACLES_DISPLAY_TEXT]);
    for (unsigned r = ORACLES_DISPLAY_PROFILE; r <= ORACLES_DISPLAY_ADVANCED; r++)
        CHECK(oracles_display_row_fixed(&nav, r) == (r == ORACLES_DISPLAY_PROFILE || r == ORACLES_DISPLAY_QUALITY || r == ORACLES_DISPLAY_VIEW));
    {
        const unsigned profile = nav.display.profile, view = nav.display.view;
        nav.row = ORACLES_DISPLAY_PROFILE;
        CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && oracles_display_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY);
        CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PROFILE, 0) == ORACLES_HOME_STAY && nav.display.profile == profile);
        nav.row = ORACLES_DISPLAY_VIEW;
        CHECK(oracles_display_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && oracles_display_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY);
        CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_VIEW, 0) == ORACLES_HOME_STAY && nav.display.view == (int)view);
        nav.row = ORACLES_DISPLAY_QUALITY;
        CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && oracles_display_click(&nav, ORACLES_DISPLAY_QUALITY, 0) == ORACLES_HOME_STAY);
        /* The Text and Picture links open all the same, and Color correction changes there. */
        CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_TEXT, -1) == ORACLES_HOME_STAY && nav.text_page);
        oracles_display_act(&nav, ORACLES_HOME_BACK);
        CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PICTURE, -1) == ORACLES_HOME_STAY && nav.picture_page);
        CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_COLOUR, 1) == ORACLES_HOME_STORE && nav.display.colour == 1);
        oracles_display_act(&nav, ORACLES_HOME_BACK);
        nav.display.colour = 0;
        nav.row = ORACLES_DISPLAY_PROFILE;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    }
    layout_line("2g", "page note", &l.page_note.lines[0]);
    layout_near("2g", "page note", "lines", (float)l.page_note.count);
    layout_near("2g", "page note", "width", l.page_note.w);
    CHECK(l.page_note.lines[1].x + l.page_note.lines[1].w <= 96.0f + 520.0f && l.page_note.lines[0].x + l.page_note.lines[0].w <= 96.0f + 520.0f);
    layout_near("2g", "Window row", "y", l.rows[ORACLES_DISPLAY_WINDOW].y);
    layout_near("2g", "View row", "y", l.rows[ORACLES_DISPLAY_VIEW].y);
    layout_near("2g", "View row", "h", l.rows[ORACLES_DISPLAY_VIEW].h);
    layout_near("2g", "picture row", "y", l.rows[ORACLES_DISPLAY_PICTURE].y);
    layout_box("2g", "hud row", &l.rows[ORACLES_DISPLAY_HUD]);
    layout_box("2g", "hud Original", &l.hud[0].box);
    layout_box("2g", "panel", &l.panel);
    /* Advanced under the diagram, which the note moved down. */
    layout_text("2g", "Advanced", &l.advanced_label);
    layout_box("2g", "advanced", &l.rows[ORACLES_DISPLAY_ADVANCED]);
    /* Its rows end above the pause's key hints, which start at 1025 in 1080p. */
    CHECK(l.rows[ORACLES_DISPLAY_PICTURE].y + l.rows[ORACLES_DISPLAY_PICTURE].h <= 1025.0f);
    nav.in_game = 0;

    /* 2b: Faithful; the window fullscreen, seven times on a 1080p screen, never reduced. */
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    nav.display.window = 3;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    CHECK(!oracles_display_transitions_apply(&nav));
    CHECK(!strcmp(t.window_sizes[3], "7\xc3\x97 \xc2\xb7 1120\xc3\x97" "1008") && oracles_display_scale(&nav, 3) == 7);
    layout_box("2b", "diagram window", &l.diagram_window);
    layout_text("2b", "diagram label", &l.diagram_label);
    layout_text("2b", "profile note", &l.profile_note);
    layout_text("2b", "window 2", &l.windows[2].name);
    layout_text("2b", "window 3", &l.windows[3].name);
    layout_box("2b", "hud Original", &l.hud[0].box);
    layout_box("2b", "advanced", &l.rows[ORACLES_DISPLAY_ADVANCED]);
    layout_box("2b", "panel", &l.panel);

    /* 2r: the medium view; Enhanced's size under its profile, the windows and the diagram follow it. */
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.view = 1;
    nav.display.window = 2;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    layout_text("2r", "profile 1 size", &l.profiles[ORACLES_PROFILE_ENHANCED].size);
    layout_text("2r", "view 1 size", &l.views[1].size);
    layout_box("2r", "view Medium", &l.views[1].box);
    for (int i = 0; i < 4; i++) {
        char what[32];
        snprintf(what, sizeof what, "window %d size", i);
        layout_text("2r", what, &l.windows[i].size);
    }
    layout_box("2r", "diagram window", &l.diagram_window);
    layout_text("2r", "diagram label", &l.diagram_label);
    /* 2s: the same on a 4:3 screen, which the layout reference takes as 1440x1080: the view's 4:3 sizes, the windows counted
     * in them, the diagram's box narrower. */
    nav.display.screen_w = 1440;
    nav.display.room_w = 1440;
    nav.display.window = 3;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    CHECK(oracles_display_screen_4_3(&nav) && !strcmp(t.view_sizes[0], "213\xc3\x97" "160") && !strcmp(t.view_sizes[2], "480\xc3\x97" "360"));
    /* The settings' aspect= names the shape whatever the screen: 16:9 on this 4:3 one, 4:3 on a 16:9 one. */
    nav.display.aspect = 1;
    CHECK(!oracles_display_screen_4_3(&nav));
    nav.display.screen_w = 1920;
    nav.display.aspect = 2;
    CHECK(oracles_display_screen_4_3(&nav));
    nav.display.aspect = 0;
    CHECK(!oracles_display_screen_4_3(&nav));
    nav.display.screen_w = 1440;
    layout_text("2s", "profile 1 size", &l.profiles[ORACLES_PROFILE_ENHANCED].size);
    for (int v = 0; v < 3; v++) {
        char what[32];
        snprintf(what, sizeof what, "view %d size", v); layout_text("2s", what, &l.views[v].size);
        snprintf(what, sizeof what, "view %s", view_probes[v]); layout_box("2s", what, &l.views[v].box);
    }
    for (int i = 0; i < 4; i++) {
        char what[32];
        snprintf(what, sizeof what, "window %d size", i);
        layout_text("2s", what, &l.windows[i].size);
    }
    layout_box("2s", "diagram", &l.diagram);
    layout_box("2s", "diagram window", &l.diagram_window);
    layout_text("2s", "diagram label", &l.diagram_label);
}

/* The Advanced rows of a frame: Core with its two cores, its explanation on two lines and its note on savestates;
 * the continuous transitions, their label and explanation on two lines and their note; Vsync; the neighbour workers,
 * their label and explanation on two lines, Auto naming the two of an eight-core device. */
static void display_advanced_rows(const char *frame, const OraclesUiDisplayTexts *t, const OraclesUiDisplayLayout *l)
{
    layout_text(frame, "section", &l->head.section);
    CHECK(!strcmp(t->section, "Display \xe2\x80\xba Advanced"));
    CHECK(l->rows[ORACLES_DISPLAY_PROFILE].w == 0.0f && l->rows[ORACLES_DISPLAY_HUD].w == 0.0f && l->rows[ORACLES_DISPLAY_ADVANCED].w == 0.0f
          && l->link == ORACLES_DISPLAY_ROWS && l->rows[ORACLES_DISPLAY_PICTURE].w == 0.0f && l->rows[ORACLES_DISPLAY_SCALING].w == 0.0f);
    CHECK(l->labels[ORACLES_DISPLAY_TRANSITIONS].count == 2 && l->explanations[1].count == 2);
    layout_near(frame, "Continuous transitions", "top", l->labels[ORACLES_DISPLAY_TRANSITIONS].lines[0].y);
    layout_near(frame, "Continuous transitions", "width", l->labels[ORACLES_DISPLAY_TRANSITIONS].w);
    layout_near(frame, "transitions explanation", "top", l->explanations[1].lines[0].y);
    layout_near(frame, "transitions explanation", "width", l->explanations[1].w);
    layout_text(frame, "transitions note", &l->transitions_note);
    layout_box(frame, "transitions Off", &l->transitions[0].box);
    layout_box(frame, "transitions On", &l->transitions[1].box);
    layout_box(frame, "transitions row", &l->rows[ORACLES_DISPLAY_TRANSITIONS]);
    CHECK(l->explanations[3].count == 2);
    layout_text(frame, "Core", &l->labels[ORACLES_DISPLAY_CORE].lines[0]);
    layout_text(frame, "core explanation", &l->explanations[3].lines[0]);
    layout_near(frame, "core explanation", "width", l->explanations[3].w);
    layout_text(frame, "core note", &l->core_note);
    layout_text(frame, "core 0", &l->core[0].name);
    layout_text(frame, "core 1", &l->core[1].name);
    layout_box(frame, "core Accurate", &l->core[0].box);
    layout_box(frame, "core Fast", &l->core[1].box);
    layout_box(frame, "core row", &l->rows[ORACLES_DISPLAY_CORE]);
    layout_text(frame, "Vsync", &l->labels[ORACLES_DISPLAY_VSYNC].lines[0]);
    layout_text(frame, "vsync explanation", &l->explanations[2].lines[0]);
    layout_box(frame, "vsync Auto", &l->vsync[0].box);
    layout_box(frame, "vsync Off", &l->vsync[2].box);
    layout_box(frame, "vsync row", &l->rows[ORACLES_DISPLAY_VSYNC]);
    CHECK(l->labels[ORACLES_DISPLAY_WORKERS].count == 2 && l->explanations[4].count == 2);
    layout_text(frame, "Neighbour workers", &l->labels[ORACLES_DISPLAY_WORKERS].lines[0]);
    layout_near(frame, "Neighbour workers", "width", l->labels[ORACLES_DISPLAY_WORKERS].w);
    layout_text(frame, "workers explanation", &l->explanations[4].lines[0]);
    layout_near(frame, "workers explanation", "width", l->explanations[4].w);
    CHECK(!strcmp(t->workers_names[0], "Auto \xc2\xb7 2") && !strcmp(t->workers_names[1], "1") && !strcmp(t->workers_names[2], "2"));
    static const char *const workers[3] = { "Auto", "One", "Two" };
    for (int i = 0; i < 3; i++) {
        char what[32];
        snprintf(what, sizeof what, "workers %d", i); layout_text(frame, what, &l->workers[i].name);
        snprintf(what, sizeof what, "workers %s", workers[i]); layout_box(frame, what, &l->workers[i].box);
    }
    layout_box(frame, "workers row", &l->rows[ORACLES_DISPLAY_WORKERS]);
    layout_box(frame, "panel", &l->panel);
}

/* 9a: Display with Advanced highlighted; 9b: its Advanced rows from the home screen; 9c: from the game, the note under
 * the title. */
static void display_9a_9b_9c(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 2;
    nav.display.cores = 8;
    nav.row = ORACLES_DISPLAY_ADVANCED;
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    layout_text("9a", "Advanced", &l.advanced_label);
    layout_box("9a", "advanced", &l.rows[ORACLES_DISPLAY_ADVANCED]);
    layout_text("9a", "diagram label", &l.diagram_label);
    /* Its hints: Enter or A opens it; left and right change nothing there. */
    OraclesHomeHint hints[ORACLES_HOME_MAX_HINTS];
    OraclesUiHintLayout h[ORACLES_HOME_MAX_HINTS];
    CHECK(oracles_home_hints(&nav, hints) == 3 && !strcmp(hints[0].label, "Move") && !strcmp(hints[1].label, "Open") && hints[2].back);
    oracles_ui_layout_hints(ORACLES_UI_LAYOUT_16_9, hints, 3, h);
    for (int i = 0; i < 3; i++) {
        char name[32];
        snprintf(name, sizeof name, "hint %d", i); layout_box("9a", name, &h[i].box);
        snprintf(name, sizeof name, "hint %d key", i); layout_box("9a", name, &h[i].key_box);
        snprintf(name, sizeof name, "hint %d key text", i); layout_line("9a", name, &h[i].key);
        snprintf(name, sizeof name, "hint %d label", i); layout_line("9a", name, &h[i].label);
    }

    nav.advanced = 1;
    nav.row = ORACLES_DISPLAY_CORE;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    display_advanced_rows("9b", &t, &l);
    layout_box("9b", "diagram", &l.diagram);
    layout_text("9b", "diagram label", &l.diagram_label);

    nav.in_game = 1;
    nav.playing = ORACLES_PROFILE_ENHANCED;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    display_advanced_rows("9c", &t, &l);
    layout_text("9c", "page note", &l.page_note.lines[0]);
    layout_box("9c", "diagram", &l.diagram);
    /* From the game (turn 29) Core, the transitions and the workers, which it keeps, are dimmed and inert, their reason
     * in place of their notes, the workers' row growing by its line; Vsync (turn 32), Scaling, the camera and the margin
     * change. */
    layout_text("9c", "workers note", &l.workers_note);
    CHECK(!strcmp(t.core_note, "Change it from the home screen.") && t.transitions_note == t.core_note && !t.vsync_note
          && t.workers_note == t.core_note && l.vsync_note.w == 0.0f);
    static const unsigned advanced[5] = { ORACLES_DISPLAY_CORE, ORACLES_DISPLAY_TRANSITIONS, ORACLES_DISPLAY_VSYNC, ORACLES_DISPLAY_WORKERS, ORACLES_DISPLAY_CAMERA };
    for (unsigned i = 0; i < 5u; i++) {
        const unsigned r = advanced[i];
        const int locked = r == ORACLES_DISPLAY_CORE || r == ORACLES_DISPLAY_TRANSITIONS || r == ORACLES_DISPLAY_WORKERS;
        nav.row = r;
        CHECK(oracles_display_row_fixed(&nav, r) == locked);
        CHECK((oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY) == locked);
        if (locked) CHECK(oracles_display_click(&nav, r, 1) == ORACLES_HOME_STAY);
    }
    nav.display.scaling = nav.display.margin = 0;
    nav.display.camera = -1;
    nav.row = ORACLES_DISPLAY_CORE;
    /* Auto names the one worker of a device under four cores. */
    nav.display.cores = 2;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.workers_names[0], "Auto \xc2\xb7 1"));
}

/* Sound (turn 53): Clean | Console under Core in Display › Advanced, Clean by default.  From the home screen it is
 * Sound highlighted on Accurate (53a, 53b at 640x480 on a computer); on Fast the row is dimmed, Clean still lit, with
 * "Fast has no console pops." (53c, 53c 640x480, and 53d, Android's default); from the pause it changes at once, Core
 * staying the game's, and Advanced still opens on Vsync. */
static void display_sound(void)
{
    static OraclesHomeNav nav;
    static OraclesUiDisplayTexts t;
    static OraclesUiDisplayLayout l;
    for (int frame = 0; frame < 5; frame++) {
        static const char *const names[5] = { "53a", "53b", "53c", "53c 640x480", "53d" };
        const int four_three = frame == 1 || frame >= 3, fast = frame >= 2;
        oracles_home_init(&nav);
        game_1h(&nav.games[0]);
        nav.screen = ORACLES_SCREEN_DISPLAY;
        nav.layout = four_three ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        nav.android = frame == 4;
        oracles_home_input(&nav, four_three ? ORACLES_INPUT_GAMEPAD : ORACLES_INPUT_KEYBOARD);
        nav.display.profile = ORACLES_PROFILE_ENHANCED;
        nav.display.window = four_three ? 3 : 2;
        nav.display.cores = 8;
        nav.display.screen_w = nav.display.room_w = four_three ? 640 : 1920;
        nav.display.screen_h = nav.display.room_h = four_three ? 480 : 1080;
        nav.display.core = fast;
        nav.row = ORACLES_DISPLAY_ADVANCED;
        CHECK(oracles_display_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.advanced && nav.row == ORACLES_DISPLAY_CORE);
        CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_SOUND);
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(nav.layout, &t, &l);
        const char *f = names[frame];
        layout_box(f, "sound row", &l.rows[ORACLES_DISPLAY_SOUND]);
        layout_near(f, "sound grid", "y", l.rows[ORACLES_DISPLAY_SOUND].y);
        layout_box(f, "core row", &l.rows[ORACLES_DISPLAY_CORE]);
        layout_box(f, "transitions row", &l.rows[ORACLES_DISPLAY_TRANSITIONS]);
        layout_box(f, "sound clean", &l.sound[0].box);
        layout_box(f, "sound console", &l.sound[1].box);
        if (four_three) {
            layout_line(f, "Sound", &l.labels[ORACLES_DISPLAY_SOUND].lines[0]);
            layout_line(f, "sound clean text", &l.sound[0].name);
            layout_line(f, "sound console text", &l.sound[1].name);
            layout_near(f, "help", "y", l.help.y);
            layout_text(f, "help text", &l.help);
            if (fast) layout_text(f, "help note text", &l.help_note);
        } else {
            layout_text(f, "Sound", &l.labels[ORACLES_DISPLAY_SOUND].lines[0]);
            layout_text(f, "sound clean text", &l.sound[0].name);
            layout_text(f, "sound console text", &l.sound[1].name);
            layout_text(f, "sound explanation", &l.sound_explanation.lines[0]);
            layout_box(f, "panel", &l.panel);
            if (fast) layout_text(f, "sound note", &l.sound_note);
        }
        CHECK(!strcmp(t.sound_note, fast ? "Fast has no console pops." : "") && t.sound_live == !fast && nav.display.sound == 0);
        /* Clean | Console on Accurate, by a key and a click; nothing on Fast. */
        CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == (fast ? ORACLES_HOME_STAY : ORACLES_HOME_STORE) && nav.display.sound == !fast);
        CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_SOUND, 0) == (fast ? ORACLES_HOME_STAY : ORACLES_HOME_STORE) && nav.display.sound == 0);
    }
    /* From the pause: Advanced opens on Vsync, Sound above it changes at once, Core stays the game's. */
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    nav.android = 0;
    nav.display.core = 0;
    nav.in_game = 1;
    nav.playing = ORACLES_PROFILE_ENHANCED;
    nav.advanced = 0;
    nav.row = ORACLES_DISPLAY_ADVANCED;
    CHECK(oracles_display_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_VSYNC);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_TRANSITIONS);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_MUSIC);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_SOUND);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.sound == 1);
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.sound_note, "Applies at once.") && t.help_note && !strcmp(t.help_note, "Applies at once."));
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_CORE, 1) == ORACLES_HOME_STAY && nav.display.core == 0);
    CHECK(!strcmp(oracles_display_explanation(ORACLES_DISPLAY_ADVANCED), "Core, sound, music, transitions, Vsync, workers, camera."));
}

static void display_navigation(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    /* Display opens from the menu on Profile; Back returns to Display. */
    nav.focus = 3;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.screen == ORACLES_SCREEN_DISPLAY && nav.row == ORACLES_DISPLAY_PROFILE);
    /* The profile goes between Faithful and Enhanced for every game, and asks to be stored. */
    CHECK(nav.display.profile == ORACLES_PROFILE_ENHANCED);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.profile == ORACLES_PROFILE_FAITHFUL);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.profile == ORACLES_PROFILE_ENHANCED);
    /* Quality under it (display_quality_navigation); the window goes round 2x, 3x, 4x, fullscreen. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_QUALITY);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_WINDOW && nav.display.window == 2);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.window == 3);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.window == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.window == 3);
    /* View goes round near, medium, far, far first. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_VIEW && nav.display.view == 2);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.view == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.view == 2);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.view == 1);
    /* The HUD, Full width first, goes round Original, Full width, Wide layout and Floating in Enhanced, from a game too (it
     * applies at once), and not in Faithful. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_HUD && nav.display.hud == 1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.hud == 2);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.hud == 3);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.hud == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.hud == 3);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.hud == 0);
    nav.in_game = 1;
    nav.playing = ORACLES_PROFILE_ENHANCED;
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_HUD, 1) == ORACLES_HOME_STORE && nav.display.hud == 1 && !oracles_display_row_fixed(&nav, ORACLES_DISPLAY_HUD));
    nav.in_game = 0;
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.display.hud == 1);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_HUD, 0) == ORACLES_HOME_STAY && nav.display.hud == 1);
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    /* Text, a link: left does nothing, right and OK open Display › Text on its Text row, Back returns on the link
     * (test_launcher_text_page.c has the page). */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_TEXT && oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && !nav.text_page);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.text_page && nav.row == ORACLES_DISPLAY_LETTERS);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_BACK) == ORACLES_HOME_STAY && !nav.text_page && nav.row == ORACLES_DISPLAY_TEXT);
    /* Picture, a link too (turn 34), in Color correction's former place: right opens Display › Picture on Scaling, Back
     * returns on the link (test_launcher_picture.c has the page). */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_PICTURE && oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && !nav.picture_page);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.picture_page && nav.row == ORACLES_DISPLAY_SCALING);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_BACK) == ORACLES_HOME_STAY && !nav.picture_page && nav.row == ORACLES_DISPLAY_PICTURE);
    /* Advanced after Picture, last: left does nothing there, right and OK open its rows on Core.  Down from it wraps to
     * Profile, up from Profile to it. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_ADVANCED && !nav.advanced);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && !nav.advanced);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_PROFILE);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_ADVANCED);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.advanced && nav.row == ORACLES_DISPLAY_CORE);
    CHECK(!strcmp(oracles_display_section(&nav), "Display \xe2\x80\xba Advanced"));
    /* Its five rows (turn 34): Core, the transitions, Vsync, the workers, the camera, going round; Display's own, the
     * Picture rows and the Text rows are not there. */
    CHECK(oracles_display_row_shown(&nav, ORACLES_DISPLAY_WORKERS) && !oracles_display_row_shown(&nav, ORACLES_DISPLAY_PROFILE)
          && !oracles_display_row_shown(&nav, ORACLES_DISPLAY_ADVANCED) && !oracles_display_row_shown(&nav, ORACLES_DISPLAY_PICTURE)
          && !oracles_display_row_shown(&nav, ORACLES_DISPLAY_SCALING) && !oracles_display_row_shown(&nav, ORACLES_DISPLAY_MARGIN)
          && !oracles_display_row_shown(&nav, ORACLES_DISPLAY_LETTERS) && !oracles_display_row_shown(&nav, ORACLES_DISPLAY_MENUS));
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PROFILE, 0) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_CORE);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_CAMERA);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_WORKERS);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_CAMERA);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_CORE);
    /* The two cores by a key and by a click; from a game the core is the game's and does not change. */
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.core == 1);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_CORE, 0) == ORACLES_HOME_STORE && nav.display.core == 0);
    nav.in_game = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.display.core == 0);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_CORE, 1) == ORACLES_HOME_STAY && nav.display.core == 0);
    nav.in_game = 0;
    /* The transitions under Core, Sound and Music toggle in Enhanced, not from a game, which keeps them, nor in Faithful. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_SOUND);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_MUSIC);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_TRANSITIONS && nav.display.transitions == 1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.transitions == 0);
    nav.in_game = 1;
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_TRANSITIONS, 1) == ORACLES_HOME_STAY && nav.display.transitions == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.display.transitions == 0);
    nav.in_game = 0;
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.display.transitions == 0);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_TRANSITIONS, 1) == ORACLES_HOME_STAY);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_VSYNC && oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.vsync == 2);
    /* Vsync changes from a game too, which takes it at once (turn 32). */
    nav.in_game = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.vsync == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.vsync == 2);
    nav.in_game = 0;
    /* The workers go round Auto, 1, 2, by a key and by a click; from a game they are the game's and do not change. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_WORKERS && nav.display.workers == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.workers == 2);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.workers == 0);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_WORKERS, 1) == ORACLES_HOME_STORE && nav.display.workers == 1);
    nav.in_game = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.display.workers == 1);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_WORKERS, 2) == ORACLES_HOME_STAY && nav.display.workers == 1);
    nav.in_game = 0;
    /* The camera, Pixel then Smooth, the platform's default shown until one is chosen (Smooth on the desktops, on
     * Android from three times on): the shown value changes nothing, the other is stored; from a game too, where it
     * applies at once, and not in Faithful, nor from a game running in Faithful. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_CAMERA && nav.display.camera == -1 && oracles_display_camera(&nav) == 1 && !oracles_display_row_fixed(&nav, ORACLES_DISPLAY_CAMERA));
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    CHECK(!oracles_display_camera_applies(&nav) && oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.display.camera == -1);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_CAMERA, 0) == ORACLES_HOME_STAY && nav.display.camera == -1);
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_CAMERA, 1) == ORACLES_HOME_STAY && nav.display.camera == -1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.camera == 0 && oracles_display_camera(&nav) == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.camera == 1);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_CAMERA, 0) == ORACLES_HOME_STORE && nav.display.camera == 0);
    nav.in_game = 1;
    nav.playing = ORACLES_PROFILE_ENHANCED;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.camera == 1 && !oracles_display_row_fixed(&nav, ORACLES_DISPLAY_CAMERA));
    nav.playing = ORACLES_PROFILE_FAITHFUL;
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_CAMERA, 0) == ORACLES_HOME_STAY && nav.display.camera == 1);
    nav.in_game = 0;
    nav.display.camera = -1;
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_CORE);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_CAMERA);
    /* Back closes them on Advanced; a click on Advanced opens them again, Back closes them. */
    CHECK(oracles_home_act(&nav, ORACLES_HOME_BACK) == ORACLES_HOME_STAY && nav.screen == ORACLES_SCREEN_DISPLAY && !nav.advanced
          && nav.row == ORACLES_DISPLAY_ADVANCED && !strcmp(oracles_display_section(&nav), "Display"));
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_ADVANCED, -1) == ORACLES_HOME_STAY && nav.advanced && nav.row == ORACLES_DISPLAY_CORE);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_VSYNC, -1) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_VSYNC);
    oracles_home_act(&nav, ORACLES_HOME_BACK);
    CHECK(!nav.advanced && nav.row == ORACLES_DISPLAY_ADVANCED);
    /* Display › Picture's scaling and screen margin, which turn 34 took from Advanced. */
    nav.row = ORACLES_DISPLAY_PICTURE;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.picture_page && nav.row == ORACLES_DISPLAY_SCALING);
    oracles_home_act(&nav, ORACLES_HOME_UP);
    /* The scaling first, Sharp then Fill, by a key and by a click; from a game too, where it applies at once. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_SCALING && nav.display.scaling == 0 && !oracles_display_row_fixed(&nav, ORACLES_DISPLAY_SCALING));
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.scaling == 1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.scaling == 0);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_SCALING, 1) == ORACLES_HOME_STORE && nav.display.scaling == 1);
    nav.in_game = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.scaling == 0);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_SCALING, 1) == ORACLES_HOME_STORE && nav.display.scaling == 1);
    CHECK(!oracles_display_row_fixed(&nav, ORACLES_DISPLAY_SCALING));
    nav.in_game = 0;
    nav.display.scaling = 0;
    /* The screen margin under it, Off, Auto, Small, Large, going round, by a key and by a click; in Faithful and from a game
     * too, where it applies at once. */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);   /* past Filter */
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    /* Flashes after Filter: Original, then Soft by a key, by a click, from a game too, where it says it applies at
     * once; the Picture row names Soft. */
    CHECK(nav.row == ORACLES_DISPLAY_FLASHES && nav.display.flashes == 0 && oracles_display_row_shown(&nav, ORACLES_DISPLAY_FLASHES));
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.flashes == 1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.flashes == 0);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_FLASHES, 0) == ORACLES_HOME_STAY);
    {
        static OraclesUiDisplayTexts ft;
        nav.in_game = 1;
        CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_FLASHES, 1) == ORACLES_HOME_STORE && nav.display.flashes == 1);
        oracles_ui_display_texts(&nav, &ft);
        CHECK(!strcmp(ft.flashes_note, "Applies at once.") && ft.help_note && !strcmp(ft.help_note, "Applies at once."));
        nav.in_game = 0;
        oracles_ui_display_texts(&nav, &ft);
        CHECK(!ft.flashes_note[0] && !strcmp(ft.flashes_explanation, "Soft: sudden flashes become half-second fades, three a second at most."));
        char summary[96];
        oracles_display_picture_summary(&nav, summary, sizeof summary);
        CHECK(strstr(summary, "Soft flashes") != NULL);
        nav.display.flashes = 0;
        oracles_display_picture_summary(&nav, summary, sizeof summary);
        CHECK(!strstr(summary, "Soft flashes"));
    }
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_MARGIN && nav.display.margin == 0 && !oracles_display_row_fixed(&nav, ORACLES_DISPLAY_MARGIN));
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.margin == 3);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.margin == 0);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_MARGIN, 2) == ORACLES_HOME_STORE && nav.display.margin == 2);
    nav.in_game = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.margin == 3);
    nav.in_game = 0;
    CHECK(nav.display.profile == ORACLES_PROFILE_FAITHFUL && oracles_display_click(&nav, ORACLES_DISPLAY_MARGIN, 1) == ORACLES_HOME_STORE
          && nav.display.margin == 1);
    nav.display.margin = 0;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_COLOUR);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_BACK) == ORACLES_HOME_STAY && !nav.picture_page && nav.row == ORACLES_DISPLAY_PICTURE);
    nav.row = ORACLES_DISPLAY_ADVANCED;

    /* From a game, Advanced opens on Vsync, the first of its rows that changes there, by a key as by a click. */
    nav.in_game = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.advanced && nav.row == ORACLES_DISPLAY_VSYNC);
    oracles_home_act(&nav, ORACLES_HOME_BACK);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_ADVANCED, -1) == ORACLES_HOME_STAY && nav.advanced && nav.row == ORACLES_DISPLAY_VSYNC);
    oracles_home_act(&nav, ORACLES_HOME_BACK);
    nav.in_game = 0;
    CHECK(!nav.advanced && nav.row == ORACLES_DISPLAY_ADVANCED);
    oracles_home_act(&nav, ORACLES_HOME_DOWN);
    CHECK(nav.row == ORACLES_DISPLAY_PROFILE);
    /* In Faithful, View does not change either, by a click as by a key. */
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_VIEW, 0) == ORACLES_HOME_STAY && nav.display.view == 1);
    /* A click on a choice sets it. */
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PROFILE, ORACLES_PROFILE_ENHANCED) == ORACLES_HOME_STORE && nav.display.profile == ORACLES_PROFILE_ENHANCED);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_WINDOW, 1) == ORACLES_HOME_STORE && nav.display.window == 1 && nav.row == ORACLES_DISPLAY_WINDOW);
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    oracles_home_act(&nav, ORACLES_HOME_UP);
    CHECK(nav.row == ORACLES_DISPLAY_QUALITY);
    oracles_home_act(&nav, ORACLES_HOME_UP);
    CHECK(nav.row == ORACLES_DISPLAY_PROFILE);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_BACK) == ORACLES_HOME_STAY && nav.screen == ORACLES_SCREEN_HOME && oracles_home_focus(&nav) == 3);
    /* Display opens on its own rows, whatever it was left on. */
    nav.advanced = 1;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.screen == ORACLES_SCREEN_DISPLAY && !nav.advanced
          && nav.row == ORACLES_DISPLAY_PROFILE);
    oracles_home_act(&nav, ORACLES_HOME_BACK);
    /* Display's sizes follow the display: fullscreen on a 2560x1440 screen is 10x Faithful. */
    nav.display.screen_w = 2560;
    nav.display.screen_h = 1440;
    CHECK(oracles_display_scale(&nav, 3) == 10);
    /* A window that fits says nothing; one reduced says to what. */
    char reduced[64];
    nav.display.room_w = 2560;
    nav.display.room_h = 1440 - 64;
    nav.display.window = 2;
    oracles_display_reduced(&nav, reduced, sizeof reduced);
    CHECK(reduced[0] == 0);
    nav.display.room_h = 500;
    oracles_display_reduced(&nav, reduced, sizeof reduced);
    CHECK(!strcmp(reduced, "Reduced to 3\xc3\x97 to fit this screen."));
    nav.display.window = 3;
    oracles_display_reduced(&nav, reduced, sizeof reduced);
    CHECK(reduced[0] == 0);   /* fullscreen is never reduced */
}

/* Whole UTF-8 sequences only: no continuation byte without its lead, no lead without its continuations. */
static int valid_utf8(const char *text)
{
    for (const unsigned char *p = (const unsigned char *)text; *p;) {
        const int n = *p < 0x80u ? 1 : (*p & 0xe0u) == 0xc0u ? 2 : (*p & 0xf0u) == 0xe0u ? 3 : (*p & 0xf8u) == 0xf0u ? 4 : 0;
        if (!n) return 0;
        for (int k = 1; k < n; k++) if ((p[k] & 0xc0u) != 0x80u) return 0;
        p += n;
    }
    return 1;
}

static int ellipses(const char *text)
{
    int n = 0;
    for (const char *p = text; (p = strstr(p, "\xe2\x80\xa6")) != NULL; p += 3) n++;
    return n;
}

/* A folder longer than its field keeps its end, the part a player recognises; the page elides it once, in its middle,
 * whole characters, and quickly even when long. */
/* On Android, a folder on the shared storage shows from its Android/data, one of the application's private files is
 * named. */
static void android_folders(void)
{
    static const char *const cases[][2] = {
        { "/storage/emulated/0/Android/data/org.theoraclesproject/files/roms", "Android/data/org.theoraclesproject/files/roms" },
        { "/storage/emulated/0/Android/data/org.theoraclesproject/files/patches", "Android/data/org.theoraclesproject/files/patches" },
        { "/data/data/org.theoraclesproject/files/mods", "App storage \xe2\x80\xba mods" },
        { "/data/user/0/org.theoraclesproject/files/mods/claw-game", "App storage \xe2\x80\xba mods \xe2\x80\xba claw-game" },
        { "/data/data/org.theoraclesproject/files", "App storage" },
        { "/storage/emulated/0/Download", "/storage/emulated/0/Download" },
        { "/data/data/org.theoraclesproject/cache", "/data/data/org.theoraclesproject/cache" },
        { "/data/data/org.theoraclesproject/filesystem", "/data/data/org.theoraclesproject/filesystem" },
        { "", "" },
    };
    char out[ORACLES_HOME_TEXT_LENGTH * 4];
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        oracles_page_folder(1, cases[i][0], out, sizeof out);
        CHECK(!strcmp(out, cases[i][1]));
        oracles_page_folder(0, cases[i][0], out, sizeof out);
        CHECK(!strcmp(out, cases[i][0]));
    }
    char small[20];
    oracles_page_folder(1, cases[1][0], small, sizeof small);
    CHECK(strlen(small) < sizeof small && !strncmp(small, "Android/data", 12));
}

static void long_paths(void)
{
    static char path[3200], field[ORACLES_HOME_TEXT_LENGTH * 4], fitted[ORACLES_HOME_TEXT_LENGTH * 4];
    size_t n = (size_t)snprintf(path, sizeof path, "C:\\Users\\sam\\Games");
    while (n < 3000) n += (size_t)snprintf(path + n, sizeof path - n, "\\D\xc3\xa9p\xc3\xb4t %zu", n);
    n += (size_t)snprintf(path + n, sizeof path - n, "\\Oracles, the real end");
    oracles_ui_copy_middle(field, sizeof field, path, n);
    CHECK(strlen(field) < sizeof field && strlen(field) + 4 >= sizeof field && valid_utf8(field) && ellipses(field) == 1);
    CHECK(!strncmp(field, "C:\\Users\\sam\\Games", 18) && strstr(field, "\\Oracles, the real end") == field + strlen(field) - 22);
    oracles_ui_copy_middle(fitted, sizeof fitted, "short", 5);
    CHECK(!strcmp(fitted, "short"));
    /* A toast's note after its message, a file's name in it: cut in its middle on whole characters, its end kept. */
    char toast[256] = "Route written to C:\\routes\\ages.route";
    char note[400];
    snprintf(note, sizeof note, "%.300s is not the European ROM of Oracle of Ages: the game played in English.", strchr(path + 2850, '\\'));
    oracles_ui_append_middle(toast, sizeof toast, note);
    CHECK(strlen(toast) < sizeof toast && valid_utf8(toast) && ellipses(toast) == 1 && !strncmp(toast, "Route written to C:\\routes\\ages.route ", 38));
    CHECK(strstr(toast, "the game played in English.") == toast + strlen(toast) - 27);
    snprintf(toast, sizeof toast, "%s", "");
    oracles_ui_append_middle(toast, sizeof toast, "short");
    CHECK(!strcmp(toast, "short"));

    const float room = 700.0f;
    clock_t start = clock();
    oracles_ui_fit(&oracles_ui_row_path, field, room, fitted, sizeof fitted);
    const double first_ms = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
    CHECK(oracles_ui_text_width(&oracles_ui_row_path, fitted) <= room && valid_utf8(fitted) && ellipses(fitted) == 1);
    CHECK(!strncmp(fitted, "C:\\Users", 8) && strstr(fitted, "the real end") == fitted + strlen(fitted) - 12);
    /* Drawn again at the next frame: the same text is not elided again. */
    char again[sizeof fitted];
    start = clock();
    for (int frame = 0; frame < 100; frame++) oracles_ui_fit(&oracles_ui_row_path, field, room, again, sizeof again);
    const double hundred_ms = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
    CHECK(!strcmp(again, fitted));
    printf("long path: a %zu-byte folder elided in %.2f ms, then 100 frames in %.2f ms\n", strlen(field), first_ms, hundred_ms);

    /* A text that fits, and one of accented letters elided between whole characters. */
    oracles_ui_fit(&oracles_ui_row_title, "Oracle of Ages.gbc", room, fitted, sizeof fitted);
    CHECK(!strcmp(fitted, "Oracle of Ages.gbc"));
    char accents[600] = "";
    for (int i = 0; i < 200; i++) strcat(accents, "\xc3\xa9");
    oracles_ui_fit(&oracles_ui_row_title, accents, 300.0f, fitted, 64);
    CHECK(valid_utf8(fitted) && ellipses(fitted) == 1 && strlen(fitted) < 64 && oracles_ui_text_width(&oracles_ui_row_title, fitted) <= 300.0f);
}

/* ---- 4:3 ---------------------------------------------------------------------------------------------------- */

/* 10d: Ages' Cartridge in 4:3, a header with "Oracle of Ages" on one line, then the rows across the column, each line
 * of a row's first on one baseline; no panel. */
static void layout_10d(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_GAME;
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    layout_line("10d", "section", &l.head.section);
    CHECK(l.head.title.count == 1 && !strcmp(l.head.title.text[0], "Oracle of Ages") && l.head.over.w == 0.0f && l.panel.w == 0.0f);
    layout_line("10d", "title", &l.head.title.lines[0]);
    layout_line("10d", "state", &l.head.state);
    layout_line("10d", "ROM", &l.label_rom);
    layout_line("10d", "Save", &l.label_save);
    layout_line("10d", "ROM file", &l.rom_file);
    layout_line("10d", "ROM folder", &l.rom_folder);
    layout_line("10d", "ROM status", &l.rom_status.lines[0]);
    layout_box("10d", "ROM dot", &l.rom_dot);
    layout_line("10d", "Choose ROM", &l.rom_button);
    layout_line("10d", "Choose ROM dot", &l.rom_button_dot);
    layout_box("10d", "ROM row", &l.rows[ORACLES_ROW_ROM]);
    layout_line("10d", "save file", &l.save_file);
    layout_line("10d", "save line", &l.save_line);
    layout_line("10d", "Open folder", &l.save_buttons[0]);
    layout_line("10d", "Open folder dot", &l.save_button_dots[0]);
    layout_box("10d", "Save row", &l.rows[ORACLES_ROW_SAVE]);
    /* Play, under Language's two lines. */
    layout_line("10d", "Play", &l.play);
    layout_line("10d", "Play dot", &l.play_dot);
    layout_box("10d", "Play row", &l.rows[ORACLES_ROW_PLAY]);
    /* Every target 90 tall at least, every text 27 px at least. */
    for (int r = 0; r < ORACLES_GAME_ROWS; r++) CHECK(r == ORACLES_ROW_PATCH || r == ORACLES_ROW_JOINED || oracles_page_row_edition((unsigned)r) >= 0 || l.rows[r].h >= 90.0f);
    const OraclesUiPageStyles *st = oracles_ui_page_styles(ORACLES_UI_LAYOUT_4_3);
    const OraclesUiTextStyle *const all[] = { st->section, st->title, st->state, st->page_note, st->row_label, st->row_title, st->row_path,
                                              st->row_status, st->row_text, st->row_note, st->row_button, st->play, st->option_name,
                                              st->option_size, st->choice, st->diagram_label, st->help, st->help_note, st->mod_games,
                                              st->mods_empty, st->mods_note, st->quality_sets };
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) CHECK(all[i]->size >= 27.0f);
}

/* 10e: Moonrise Regalia's Cartridge in 4:3: its base ROM and its patch, then the patch's folder and the image's line. */
static void layout_10e(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1k(&nav);
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTexts t;
    OraclesUiGameLayout l;
    texts_of(&nav, &t, state);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    layout_line("10e", "section", &l.head.section);
    CHECK(!strcmp(l.head.title.text[0], "Moonrise Regalia"));
    layout_line("10e", "title", &l.head.title.lines[0]);
    layout_line("10e", "state", &l.head.state);
    layout_line("10e", "Base ROM", &l.label_rom);
    layout_line("10e", "Patch", &l.label_patch);
    layout_line("10e", "Save", &l.label_save);
    layout_line("10e", "base file", &l.rom_file);
    layout_line("10e", "base status", &l.rom_status.lines[0]);
    layout_box("10e", "base dot", &l.rom_dot);
    layout_line("10e", "Choose ROM", &l.rom_button);
    layout_box("10e", "base row", &l.rows[ORACLES_ROW_ROM]);
    layout_line("10e", "patch file", &l.patch_file);
    CHECK(l.patch_status.count == 1);
    layout_line("10e", "patch status", &l.patch_status.lines[0]);
    layout_box("10e", "patch dot", &l.patch_dot);
    layout_line("10e", "Choose patch", &l.patch_button);
    layout_line("10e", "Choose patch dot", &l.patch_button_dot);
    layout_box("10e", "patch row", &l.rows[ORACLES_ROW_PATCH]);
    layout_line("10e", "patch folder", &l.patch_folder);
    layout_line("10e", "image status", &l.image_status);
    layout_box("10e", "image dot", &l.image_dot);
    layout_line("10e", "save file", &l.save_file);
    layout_line("10e", "save line", &l.save_line);
    layout_box("10e", "Save row", &l.rows[ORACLES_ROW_SAVE]);
    layout_line("10e", "Play", &l.play);
    layout_box("10e", "Play row", &l.rows[ORACLES_ROW_PLAY]);
}

/* Display in 4:3 on the mockup's screen of `width` x `height`, the view's sizes in that screen's shape. */
static void display_4_3_nav(OraclesHomeNav *nav, int width, int height)
{
    oracles_home_init(nav);
    game_1h(&nav->games[0]);
    nav->layout = ORACLES_UI_LAYOUT_4_3;
    nav->screen = ORACLES_SCREEN_DISPLAY;
    nav->display.profile = ORACLES_PROFILE_ENHANCED;
    nav->display.window = 2;
    nav->display.cores = 8;
    nav->display.screen_w = nav->display.room_w = width;
    nav->display.screen_h = height;
    nav->display.room_h = height - 64;
}

/* Music, under Sound: Original by default, a key and a click changing it on either core and in either profile; from the
 * pause it changes at once too, or the game has no soundtrack; the whole page stays over the hints with every note. */
static void display_music(void)
{
    static OraclesHomeNav nav;
    static OraclesUiDisplayTexts t;
    static OraclesUiDisplayLayout l;
    for (int frame = 0; frame < 2; frame++) {
        display_4_3_nav(&nav, frame ? 640 : 1920, frame ? 480 : 1080);
        nav.layout = frame ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        nav.advanced = 1;
        nav.row = ORACLES_DISPLAY_SOUND;
        nav.display.core = 1;
        nav.display.profile = ORACLES_PROFILE_FAITHFUL;
        CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_MUSIC && nav.display.music == 0);
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(nav.layout, &t, &l);
        const OraclesUiBox *sound = &l.rows[ORACLES_DISPLAY_SOUND], *music = &l.rows[ORACLES_DISPLAY_MUSIC], *next = &l.rows[ORACLES_DISPLAY_TRANSITIONS];
        CHECK(sound->y + sound->h < music->y && music->y + music->h < next->y && music->x == sound->x && music->w == sound->w);
        CHECK(l.music[0].box.w > 0.0f && l.music[0].box.x + l.music[0].box.w < l.music[1].box.x && l.music[1].box.x + l.music[1].box.w <= music->x + music->w);
        CHECK(!strcmp(t.music_note, "") && !t.help_note && !strcmp(t.help, "Original: the game's. Soundtrack: your own MP3 files."));
        if (!frame) CHECK(l.music_explanation.count == 2);
        CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.music == 1);
        CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_MUSIC, 1) == ORACLES_HOME_STAY);
        CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_MUSIC, 0) == ORACLES_HOME_STORE && nav.display.music == 0);
        nav.in_game = 1;
        nav.playing = ORACLES_PROFILE_FAITHFUL;
        CHECK(oracles_display_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.music == 1);
        oracles_ui_display_texts(&nav, &t);
        CHECK(!strcmp(t.music_note, "Applies at once.") && t.help_note && !strcmp(t.help_note, "Applies at once."));
        nav.display.music_none = 1;
        oracles_ui_display_texts(&nav, &t);
        CHECK(!strcmp(t.music_note, "No soundtrack for this game."));
        oracles_ui_layout_display(nav.layout, &t, &l);
        if (!frame) CHECK(l.panel.y + l.panel.h <= 1003.0f);   /* as far down as Picture's */
    }
}

static void display_4_3(void)
{
    OraclesHomeNav nav;
    display_4_3_nav(&nav, 1440, 1080);
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    /* 10f: the rows in one column, the explanation of the highlighted one, Profile, in the header with its section and title on one line. */
    layout_line("10f", "section", &l.head.section);
    CHECK(!strcmp(l.title_text, "Oracle of Ages") && l.head.title.count == 0 && l.head.state.h == 0.0f && l.page_note.count == 0);
    layout_line("10f", "title", &l.title);
    /* The diagram's box in the screen's shape, 162 wide; Advanced beside it, framed. */
    layout_box("10f", "diagram", &l.diagram);
    layout_box("10f", "diagram window", &l.diagram_window);
    layout_line("10f", "Advanced", &l.advanced_label);
    layout_box("10f", "advanced", &l.rows[ORACLES_DISPLAY_ADVANCED]);
    CHECK(l.diagram_label.h == 0.0f);   /* Window's help says the size */
    layout_line("10f", "Profile", &l.labels[ORACLES_DISPLAY_PROFILE].lines[0]);
    static const char *const profiles[2] = { "Faithful", "Enhanced" };
    for (int p = 0; p < ORACLES_PROFILES; p++) {
        char what[32];
        snprintf(what, sizeof what, "profile %d", p); layout_line("10f", what, &l.profiles[p].name);
        snprintf(what, sizeof what, "profile %d size", p); layout_line("10f", what, &l.profiles[p].size);
        snprintf(what, sizeof what, "profile %s", profiles[p]); layout_box("10f", what, &l.profiles[p].box);
    }
    layout_box("10f", "Profile row", &l.rows[ORACLES_DISPLAY_PROFILE]);
    display_quality_row("10f", &t, &l);
    layout_line("10f", "Window", &l.labels[ORACLES_DISPLAY_WINDOW].lines[0]);
    for (int i = 0; i < 4; i++) {
        char what[32];
        snprintf(what, sizeof what, "window %d", i); layout_line("10f", what, &l.windows[i].name);
        snprintf(what, sizeof what, "window %d size", i); layout_line("10f", what, &l.windows[i].size);
        snprintf(what, sizeof what, "window %d box", i); layout_box("10f", what, &l.windows[i].box);
    }
    layout_box("10f", "Window row", &l.rows[ORACLES_DISPLAY_WINDOW]);
    CHECK(l.window_note.h == 0.0f && l.window_reduced.h == 0.0f && l.window_one.h == 0.0f && l.profile_note.h == 0.0f);
    layout_line("10f", "View", &l.labels[ORACLES_DISPLAY_VIEW].lines[0]);
    static const char *const views[3] = { "Near", "Medium", "Far" };
    for (int v = 0; v < 3; v++) {
        char what[32];
        snprintf(what, sizeof what, "view %d", v); layout_line("10f", what, &l.views[v].name);
        snprintf(what, sizeof what, "view %d size", v); layout_line("10f", what, &l.views[v].size);
        snprintf(what, sizeof what, "view %s", views[v]); layout_box("10f", what, &l.views[v].box);
    }
    layout_box("10f", "View row", &l.rows[ORACLES_DISPLAY_VIEW]);
    layout_line("10f", "HUD", &l.labels[ORACLES_DISPLAY_HUD].lines[0]);
    layout_box("10f", "hud Original", &l.hud[0].box);
    layout_box("10f", "hud Full", &l.hud[1].box);
    layout_line("10f", "hud Original text", &l.hud[0].name);
    layout_line("10f", "hud Full text", &l.hud[1].name);
    layout_box("10f", "hud row", &l.rows[ORACLES_DISPLAY_HUD]);
    CHECK(l.rows[ORACLES_DISPLAY_COLOUR].w == 0.0f && l.rows[ORACLES_DISPLAY_TRANSITIONS].w == 0.0f);
    layout_line("10f", "Picture", &l.labels[ORACLES_DISPLAY_PICTURE].lines[0]);
    layout_box("10f", "picture link", &l.picture_link);
    layout_box("10f", "picture row", &l.rows[ORACLES_DISPLAY_PICTURE]);
    CHECK(l.explanations[0].count == 0 && l.view_explanation.count == 0 && l.transitions_note.h == 0.0f);
    CHECK(l.quality_text.h == 0.0f && l.quality_note.h == 0.0f);
    CHECK(l.advanced_arrow.x == l.advanced_label.x + l.advanced_label.w + 16.0f && l.advanced_arrow.w == 13.0f && l.advanced_arrow.h == 18.0f);
    CHECK(!strcmp(t.help, "The wide world, drawn back.") && !t.help_note);
    layout_line("10f", "help text", &l.help);
    layout_near("10f", "help", "y", l.help.y);
    layout_near("10f", "help", "h", l.help.h);
    layout_near("10f", "help note", "y", l.help_note.y);
    layout_near("10f", "help note", "h", l.help_note.h);
    for (unsigned r = 0; r <= ORACLES_DISPLAY_ADVANCED; r++) CHECK(r == ORACLES_DISPLAY_COLOUR || l.rows[r].h >= 90.0f);
    for (unsigned r = 0; r < ORACLES_DISPLAY_ADVANCED; r++) CHECK(r == ORACLES_DISPLAY_COLOUR || l.rows[r].h == 100.0f);
    CHECK(l.rows[ORACLES_DISPLAY_PICTURE].h == 100.0f);

    /* 10g: View highlighted, its explanation under the rows; the window's note and the reduced line under Window's. */
    nav.row = ORACLES_DISPLAY_VIEW;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    layout_line("10g", "help text", &l.help);
    layout_near("10g", "help", "y", l.help.y);
    /* Window's help: its note, and that the window is reduced, or else its size, the diagram's, which 4:3 does not write
     * under it; never 16:9's line on the view. */
    nav.row = ORACLES_DISPLAY_WINDOW;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.help, "Whole multiples of the picture: pixels stay sharp.") && !strcmp(t.help_note, "Reduced to 2\xc3\x97 to fit this screen."));
    nav.display.window = 0;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.help_note, "960\xc3\x97" "720 on a 1440\xc3\x97" "1080 screen."));
    nav.display.window = 2;
    nav.row = ORACLES_DISPLAY_ADVANCED;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.help, "Core, sound, music, transitions, Vsync, workers, camera.") && !t.help_note);
    nav.row = ORACLES_DISPLAY_TRANSITIONS;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.help, "Rooms scroll into one another, swimming too.") && !strcmp(t.help_note, "Savestates with it on need it on."));
    nav.row = ORACLES_DISPLAY_HUD;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.help, "Wide layout: hearts left, items right.") && !t.help_note);
    /* The profile's: Faithful's, and that a game whose ROM allows only Faithful plays in it. */
    nav.row = ORACLES_DISPLAY_PROFILE;
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.help, "The game as it was, 160\xc3\x97" "144."));
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.games[0].rom = ORACLES_ROM_UNRECOGNISED;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.help, "Enhanced needs an original ROM: this game plays in Faithful."));
    nav.games[0].rom = ORACLES_ROM_ORIGINAL;

    /* 10o: from the pause menu, the note at the state's place; the rows where they were. */
    nav.row = ORACLES_DISPLAY_PROFILE;
    nav.in_game = 1;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    layout_line("10o", "page note", &l.page_note.lines[0]);
    layout_box("10o", "Window row", &l.rows[ORACLES_DISPLAY_WINDOW]);
    layout_near("10o", "help", "y", l.help.y);
    layout_box("10o", "advanced", &l.rows[ORACLES_DISPLAY_ADVANCED]);

    /* 10h, 10p: the Advanced rows, Core highlighted, its explanation and its note under them; from the pause menu too. */
    for (int in_game = 0; in_game < 2; in_game++) {
        const char *frame = in_game ? "10p" : "10h";
        nav.in_game = in_game;
        nav.advanced = 1;
        nav.row = ORACLES_DISPLAY_CORE;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
        layout_box(frame, "core row", &l.rows[ORACLES_DISPLAY_CORE]);
        layout_box(frame, "workers row", &l.rows[ORACLES_DISPLAY_WORKERS]);
        layout_near(frame, "help", "y", l.help.y);
        layout_line(frame, "help note", &l.help_note);
        CHECK(l.rows[ORACLES_DISPLAY_PROFILE].w == 0.0f && l.rows[ORACLES_DISPLAY_QUALITY].w == 0.0f && l.rows[ORACLES_DISPLAY_ADVANCED].w == 0.0f
              && l.link == ORACLES_DISPLAY_ROWS);
        if (in_game) { layout_line(frame, "page note", &l.page_note.lines[0]); continue; }
        layout_line(frame, "section", &l.head.section);
        layout_line(frame, "Core", &l.labels[ORACLES_DISPLAY_CORE].lines[0]);
        layout_line(frame, "core 0", &l.core[0].name);
        layout_line(frame, "core 1", &l.core[1].name);
        layout_box(frame, "core Accurate", &l.core[0].box);
        layout_box(frame, "core Fast", &l.core[1].box);
        layout_line(frame, "Vsync", &l.labels[ORACLES_DISPLAY_VSYNC].lines[0]);
        layout_box(frame, "vsync Auto", &l.vsync[0].box);
        layout_box(frame, "vsync Off", &l.vsync[2].box);
        layout_box(frame, "vsync row", &l.rows[ORACLES_DISPLAY_VSYNC]);
        layout_line(frame, "Continuous transitions", &l.labels[ORACLES_DISPLAY_TRANSITIONS].lines[0]);
        layout_box(frame, "transitions Off", &l.transitions[0].box);
        layout_box(frame, "transitions On", &l.transitions[1].box);
        layout_box(frame, "transitions row", &l.rows[ORACLES_DISPLAY_TRANSITIONS]);
        CHECK(l.labels[ORACLES_DISPLAY_WORKERS].count == 2);
        layout_line(frame, "Neighbour workers", &l.labels[ORACLES_DISPLAY_WORKERS].lines[0]);
        static const char *const workers[3] = { "Auto", "One", "Two" };
        for (int i = 0; i < 3; i++) {
            char what[32];
            snprintf(what, sizeof what, "workers %d", i); layout_line(frame, what, &l.workers[i].name);
            snprintf(what, sizeof what, "workers %s", workers[i]); layout_box(frame, what, &l.workers[i].box);
        }
        layout_line(frame, "help text", &l.help);
    }

    /* 10s: a 640x480 screen, where every window comes to one size: the Window row inert, its note in the windows' place,
     * as tall; the help says the size there. */
    display_4_3_nav(&nav, 640, 480);
    CHECK(oracles_display_one_size(&nav));
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(t.window_one && !strcmp(t.window_reduced, oracles_display_one_size_note));
    layout_line("10s", "Window", &l.labels[ORACLES_DISPLAY_WINDOW].lines[0]);
    layout_box("10s", "Window row", &l.rows[ORACLES_DISPLAY_WINDOW]);
    for (int i = 0; i < 4; i++) CHECK(l.windows[i].box.w == 0.0f);
    layout_line("10s", "one size", &l.window_one);
    layout_box("10s", "View row", &l.rows[ORACLES_DISPLAY_VIEW]);
    layout_near("10s", "help", "y", l.help.y);
    layout_box("10s", "diagram", &l.diagram);
    layout_box("10s", "advanced", &l.rows[ORACLES_DISPLAY_ADVANCED]);
    nav.row = ORACLES_DISPLAY_WINDOW;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.help_note, "480\xc3\x97" "360 on a 640\xc3\x97" "480 screen."));
}

/* Where every window comes to one size, the Window row keeps the highlight but changes no more, by a key or a click,
 * and says so under the windows in 16:9 too; a platform always fullscreen likewise. */
static void one_size(void)
{
    OraclesHomeNav nav;
    display_4_3_nav(&nav, 640, 480);
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    nav.row = ORACLES_DISPLAY_QUALITY;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_WINDOW);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY
          && nav.display.window == 2);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_WINDOW, 0) == ORACLES_HOME_STAY && nav.display.window == 2 && nav.row == ORACLES_DISPLAY_WINDOW);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_VIEW);
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    CHECK(l.window_reduced.w > 0.0f && !strcmp(t.window_reduced, oracles_display_one_size_note) && l.window_one.h == 0.0f);
    /* Faithful at 640x480 fits 2x windowed and 3x fullscreen: the choices differ, the row changes. */
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    CHECK(!oracles_display_one_size(&nav) && oracles_display_click(&nav, ORACLES_DISPLAY_WINDOW, 0) == ORACLES_HOME_STORE);
    /* A 1080p screen in Enhanced: 2x and 3x fit; a platform always fullscreen, one size. */
    display_4_3_nav(&nav, 1920, 1080);
    CHECK(!oracles_display_one_size(&nav));
    nav.display.fullscreen_only = 1;
    CHECK(oracles_display_one_size(&nav) && oracles_display_click(&nav, ORACLES_DISPLAY_WINDOW, 0) == ORACLES_HOME_STAY);
}

/* Fill at one size: on a 1366x768 screen the Far view's windows all come to 2x, whatever Window keeps (3x here, the row
 * not changing), and Fill fills the screen, the game then fullscreen; Sharp keeps the window, 960x540. */
static void fill_one_size(void)
{
    OraclesHomeNav nav;
    display_4_3_nav(&nav, 1366, 768);
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    nav.display.view = 2;
    nav.display.window = 1;
    nav.display.room_h = 768 - 40 - 64;   /* a taskbar, the window's frame */
    nav.display.scaling = 1;
    float w, h;
    char label[64];
    CHECK(oracles_display_one_size(&nav) && oracles_display_one_size_for(&nav.display, 480, 270) && oracles_display_fullscreen(&nav));
    oracles_display_diagram(&nav, ORACLES_UI_DIAGRAM_W, ORACLES_UI_DIAGRAM_H, &w, &h, label, sizeof label);
    CHECK(!strcmp(label, "1365\xc3\x97" "768 on a 1366\xc3\x97" "768 screen") && w == ORACLES_UI_DIAGRAM_W);
    nav.display.scaling = 0;
    CHECK(!oracles_display_fullscreen(&nav));
    oracles_display_diagram(&nav, ORACLES_UI_DIAGRAM_W, ORACLES_UI_DIAGRAM_H, &w, &h, label, sizeof label);
    CHECK(!strcmp(label, "960\xc3\x97" "540 on a 1366\xc3\x97" "768 screen"));
    /* Faithful there: 4x windowed, 5x fullscreen, not one size: Fill applies with Fullscreen chosen only. */
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    nav.display.scaling = 1;
    CHECK(!oracles_display_one_size(&nav) && !oracles_display_fullscreen(&nav) && !oracles_display_one_size_for(&nav.display, 160, 144));
    nav.display.window = 3;
    CHECK(oracles_display_fullscreen(&nav));
}

/* Display's rows and Quality's choices where another quality or another highlighted row leaves them: no row's height
 * changes with the choice or the focus. */
static int same_places(const OraclesUiDisplayLayout *a, const OraclesUiDisplayLayout *b)
{
    for (unsigned r = 0; r < ORACLES_DISPLAY_ROWS; r++) if (memcmp(&a->rows[r], &b->rows[r], sizeof a->rows[r])) return 0;
    for (int q = 0; q <= ORACLES_DISPLAY_QUALITIES; q++) if (memcmp(&a->qualities[q].box, &b->qualities[q].box, sizeof a->qualities[q].box)) return 0;
    return a->panel.h == b->panel.h && a->quality_text.y == b->quality_text.y && a->quality_note.y == b->quality_note.y && a->help.y == b->help.y
           && a->help_note.y == b->help_note.y;
}

/* Window's four boxes against a frame's. */
static void display_window_boxes(const char *frame, const OraclesUiDisplayLayout *l)
{
    for (int i = 0; i < 4; i++) {
        char what[32];
        snprintf(what, sizeof what, "window %d box", i);
        layout_box(frame, what, &l->windows[i].box);
    }
}

/* Window's boxes where another view leaves them: each as wide as its longest size over the views and Faithful. */
static int same_windows(const OraclesUiDisplayLayout *a, const OraclesUiDisplayLayout *b)
{
    for (int i = 0; i < 4; i++) if (memcmp(&a->windows[i].box, &b->windows[i].box, sizeof a->windows[i].box)) return 0;
    return 1;
}

/* Quality highlighted on High (the far view on the Fast core, the workers on Auto) in 16:9: 11a. */
static void quality_16_9(const char *frame, const OraclesHomeNav *nav, const char *text, const char *note, OraclesUiDisplayLayout *l)
{
    OraclesUiDisplayTexts t;
    oracles_ui_display_texts(nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, l);
    display_quality_row(frame, &t, l);
    CHECK(!strcmp(t.quality_text, text) && !strcmp(t.quality_note, note));
    layout_text(frame, "quality text", &l->quality_text);
    layout_near(frame, "quality expl", "y", l->quality_text.y);
    layout_near(frame, "quality expl", "h", l->quality_text.h);
    layout_text(frame, "quality note", &l->quality_note);
    layout_near(frame, "quality expl note", "y", l->quality_note.y);
    layout_near(frame, "quality expl note", "h", l->quality_note.h);
    layout_box(frame, "Profile row", &l->rows[ORACLES_DISPLAY_PROFILE]);
    layout_text(frame, "profile note", &l->profile_note);
    layout_box(frame, "Window row", &l->rows[ORACLES_DISPLAY_WINDOW]);
    CHECK(!strcmp(t.window_fit, oracles_ui_window_fit_note));
    window_notes(frame, "fit text", l);
    display_window_boxes(frame, l);
    layout_box(frame, "View row", &l->rows[ORACLES_DISPLAY_VIEW]);
    layout_box(frame, "hud row", &l->rows[ORACLES_DISPLAY_HUD]);
    layout_box(frame, "picture row", &l->rows[ORACLES_DISPLAY_PICTURE]);
    layout_box(frame, "panel", &l->panel);
    layout_text(frame, "Advanced", &l->advanced_label);
    layout_box(frame, "advanced", &l->rows[ORACLES_DISPLAY_ADVANCED]);
}

/* The same in 4:3: the description in the help lines under the rows, Advanced beside the diagram. */
static void quality_4_3(const char *frame, OraclesHomeNav *nav, const char *text, const char *note, OraclesUiDisplayLayout *l)
{
    OraclesUiDisplayTexts t;
    oracles_ui_display_texts(nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, l);
    display_quality_row(frame, &t, l);
    CHECK(!strcmp(t.help, text) && !strcmp(t.help_note, note));
    layout_line(frame, "help text", &l->help);
    layout_near(frame, "help", "y", l->help.y);
    layout_near(frame, "help", "h", l->help.h);
    layout_near(frame, "help note box", "y", l->help_note.y);
    layout_near(frame, "help note box", "h", l->help_note.h);
    layout_line(frame, "help note", &l->help_note);
    layout_box(frame, "Profile row", &l->rows[ORACLES_DISPLAY_PROFILE]);
    layout_box(frame, "Window row", &l->rows[ORACLES_DISPLAY_WINDOW]);
    layout_box(frame, "View row", &l->rows[ORACLES_DISPLAY_VIEW]);
    layout_box(frame, "diagram", &l->diagram);
    layout_line(frame, "Advanced", &l->advanced_label);
    layout_box(frame, "advanced", &l->rows[ORACLES_DISPLAY_ADVANCED]);
}

/* 11a, 11b, 11d, 11e, 11g: Quality highlighted on High, then on Custom (the near view on the Accurate core, which no
 * quality makes), in both layouts and on a 640x480 screen; the rows do not move with the quality nor with the focus. */
static void display_quality(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.window = 1;
    nav.display.core = 1;
    nav.row = ORACLES_DISPLAY_QUALITY;
    CHECK(oracles_display_quality(&nav) == 2 && !strcmp(oracles_display_quality_names[2], "High"));
    OraclesUiDisplayLayout high, custom, other;
    OraclesUiDisplayTexts t;
    quality_16_9("11a", &nav, "Far view, Fast core, neighbor workers on auto.", "Changing one of them by hand makes it Custom.", &high);
    nav.display.view = 0;
    nav.display.core = 0;
    CHECK(oracles_display_quality(&nav) == ORACLES_DISPLAY_QUALITY_CUSTOM);
    quality_16_9("11b", &nav, "Set by hand: Near view, Accurate core, neighbor workers on auto.", "Pick a quality to set all three again.", &custom);
    CHECK(same_places(&high, &custom) && same_windows(&high, &custom));
    /* 11i: Low, the near view on the Fast core: Window's boxes as at High. */
    nav.display.core = 1;
    quality_16_9("11i", &nav, "Near view, Fast core, neighbor workers on auto.", "Changing one of them by hand makes it Custom.", &other);
    CHECK(oracles_display_quality(&nav) == 0 && same_places(&high, &other) && same_windows(&high, &other));
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &other);
    CHECK(same_windows(&high, &other));
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.core = 0;
    for (unsigned row = 0; row < ORACLES_DISPLAY_ADVANCED; row++) {
        nav.row = row;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &other);
        CHECK(same_places(&custom, &other));
    }
    /* Max, its workers two; in Faithful the row keeps its place. */
    nav.display.view = 2;
    nav.display.workers = 2;
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    CHECK(oracles_display_quality(&nav) == 3 && !oracles_display_quality_applies(&nav));
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &other);
    CHECK(!strcmp(t.quality_text, "Far view, Accurate core, neighbor workers at 2.") && same_places(&high, &other));

    display_4_3_nav(&nav, 1440, 1080);
    nav.display.window = 1;
    nav.display.core = 1;
    nav.row = ORACLES_DISPLAY_QUALITY;
    quality_4_3("11d", &nav, "Far view, Fast core, workers on auto.", "Changing one by hand makes it Custom.", &high);
    layout_box("11d", "hud row", &high.rows[ORACLES_DISPLAY_HUD]);
    layout_box("11d", "picture row", &high.rows[ORACLES_DISPLAY_PICTURE]);
    nav.display.view = 0;
    nav.display.core = 0;
    quality_4_3("11e", &nav, "Set by hand: Near, Accurate, workers auto.", "Pick a quality to set all three again.", &custom);
    display_window_boxes("11d", &high);
    display_window_boxes("11e", &custom);
    CHECK(same_places(&high, &custom) && same_windows(&high, &custom));
    for (unsigned row = 0; row < ORACLES_DISPLAY_ROWS; row++) {
        if (!oracles_display_row_shown(&nav, row)) continue;
        nav.row = row;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &other);
        CHECK(same_places(&custom, &other));
    }

    /* 11g: a 640x480 screen, the Window row's note in place of its windows, the rows where they were. */
    display_4_3_nav(&nav, 640, 480);
    nav.display.core = 1;
    nav.row = ORACLES_DISPLAY_QUALITY;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &other);
    display_quality_row("11g", &t, &other);
    layout_line("11g", "one size", &other.window_one);
    layout_line("11g", "help text", &other.help);
    layout_box("11g", "Window row", &other.rows[ORACLES_DISPLAY_WINDOW]);
    layout_box("11g", "View row", &other.rows[ORACLES_DISPLAY_VIEW]);
    CHECK(same_places(&high, &other));
    layout_box("11g", "advanced", &other.rows[ORACLES_DISPLAY_ADVANCED]);
}

/* Quality by the keys and the pointer: each sets the view, the core and the workers; a hand change makes it Custom. */
static void display_quality_navigation(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.row = ORACLES_DISPLAY_QUALITY;
    /* The far view on the Accurate core, the workers on Auto: no quality, Max having two. */
    CHECK(oracles_display_quality(&nav) == ORACLES_DISPLAY_QUALITY_CUSTOM && oracles_display_quality_applies(&nav));
    /* Right from Custom takes Low, then each heavier one, stopping at Max; left the lighter. */
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && oracles_display_quality(&nav) == 0);
    CHECK(nav.display.view == 0 && nav.display.core == 1 && nav.display.workers == 0);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.view == 1 && oracles_display_quality(&nav) == 1);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && nav.display.view == 2 && oracles_display_quality(&nav) == 2);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && oracles_display_quality(&nav) == 3);
    CHECK(nav.display.view == 2 && nav.display.core == 0 && nav.display.workers == 2);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && oracles_display_quality(&nav) == 3);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && oracles_display_quality(&nav) == 2);
    /* View changed by hand makes Medium; the workers then, Custom; left from Custom takes Max. */
    nav.row = ORACLES_DISPLAY_VIEW;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && oracles_display_quality(&nav) == 1);
    nav.display.workers = 1;
    CHECK(oracles_display_quality(&nav) == ORACLES_DISPLAY_QUALITY_CUSTOM);
    char text[ORACLES_HOME_TEXT_LENGTH];
    oracles_display_quality_text(&nav, 1, text, sizeof text);
    CHECK(!strcmp(text, "Set by hand: Medium, Fast, workers 1."));
    nav.row = ORACLES_DISPLAY_QUALITY;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && oracles_display_quality(&nav) == 3);
    oracles_display_quality_text(&nav, 1, text, sizeof text);
    CHECK(!strcmp(text, "Far view, Accurate core, workers at 2."));
    /* A click on a quality applies it; on Custom's place, or on the quality in effect, nothing changes. */
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_QUALITY, 0) == ORACLES_HOME_STORE && oracles_display_quality(&nav) == 0);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_QUALITY, 0) == ORACLES_HOME_STAY);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_QUALITY, ORACLES_DISPLAY_QUALITY_CUSTOM) == ORACLES_HOME_STAY && oracles_display_quality(&nav) == 0);
    /* In Faithful, and from a game (whose core is fixed), the row is inert. */
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && oracles_display_click(&nav, ORACLES_DISPLAY_QUALITY, 2) == ORACLES_HOME_STAY);
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.in_game = 1;
    CHECK(!oracles_display_quality_applies(&nav) && oracles_display_row_fixed(&nav, ORACLES_DISPLAY_QUALITY));
    CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && oracles_display_quality(&nav) == 0);
}

/* The Scaling row of a frame in 16:9: its explanation on two lines and its note, Sharp and Fill each with the image's
 * size in fullscreen. */
static void display_scaling_16_9(const char *frame, const char *sharp, const char *fill, const OraclesUiDisplayTexts *t,
                                 const OraclesUiDisplayLayout *l)
{
    CHECK(!strcmp(t->scaling_sizes[0], sharp) && !strcmp(t->scaling_sizes[1], fill));
    layout_text(frame, "Scaling", &l->labels[ORACLES_DISPLAY_SCALING].lines[0]);
    CHECK(l->explanations[5].count == 2);
    layout_text(frame, "scaling explanation", &l->explanations[5].lines[0]);
    layout_near(frame, "scaling explanation", "width", l->explanations[5].w);
    layout_text(frame, "scaling note", &l->scaling_note);
    static const char *const names[2] = { "Sharp", "Fill" };
    for (int i = 0; i < 2; i++) {
        char what[48];
        snprintf(what, sizeof what, "scaling %s", names[i]); layout_box(frame, what, &l->scaling[i].box);
        snprintf(what, sizeof what, "scaling %s box", names[i]); layout_box(frame, what, &l->scaling[i].box);
        snprintf(what, sizeof what, "scaling %s name", names[i]); layout_text(frame, what, &l->scaling[i].name);
        snprintf(what, sizeof what, "scaling %s size text", names[i]); layout_text(frame, what, &l->scaling[i].size);
    }
    layout_box(frame, "scaling row", &l->rows[ORACLES_DISPLAY_SCALING]);
    layout_near(frame, "scaling grid", "y", l->rows[ORACLES_DISPLAY_SCALING].y);
    layout_near(frame, "scaling grid", "h", l->rows[ORACLES_DISPLAY_SCALING].h);
}

/* The same in 4:3: the help under the rows says the row's short explanation and its note. */
static void display_scaling_4_3(const char *frame, const char *sharp, const char *fill, const OraclesUiDisplayTexts *t,
                                const OraclesUiDisplayLayout *l)
{
    CHECK(!strcmp(t->scaling_sizes[0], sharp) && !strcmp(t->scaling_sizes[1], fill));
    layout_line(frame, "Scaling", &l->labels[ORACLES_DISPLAY_SCALING].lines[0]);
    static const char *const names[2] = { "Sharp", "Fill" };
    for (int i = 0; i < 2; i++) {
        char what[48];
        snprintf(what, sizeof what, "scaling %s", names[i]); layout_box(frame, what, &l->scaling[i].box);
        snprintf(what, sizeof what, "scaling %s name", names[i]); layout_line(frame, what, &l->scaling[i].name);
        snprintf(what, sizeof what, "scaling %s size text", names[i]); layout_line(frame, what, &l->scaling[i].size);
    }
    layout_box(frame, "scaling row", &l->rows[ORACLES_DISPLAY_SCALING]);
    CHECK(!strcmp(t->help, "Sharp: exact pixels. Fill: the whole screen.") && !strcmp(t->help_note, "Fill applies in fullscreen."));
    layout_near(frame, "help", "y", l->help.y);
    layout_line(frame, "help text", &l->help);
    layout_line(frame, "help note", &l->help_note);
    layout_box(frame, "diagram", &l->diagram);
    layout_box(frame, "diagram window", &l->diagram_window);
}

/* 13a, 13e, 13b, 13c, 13d: Scaling, on Display › Picture since turn 34. */
static void display_scaling(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 1;
    nav.display.cores = 8;
    nav.picture_page = 1;
    nav.row = ORACLES_DISPLAY_SCALING;
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    /* 13a: the far view on a 1080p screen, where Sharp's 4x and Fill both make 1920x1080; the page's first row. */
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    display_scaling_16_9("13a", "1920\xc3\x97" "1080", "1920\xc3\x97" "1080", &t, &l);
    layout_text("13a", "section", &l.head.section);
    layout_box("13a", "panel", &l.panel);
    layout_box("13a", "diagram window", &l.diagram_window);
    layout_text("13a", "diagram label", &l.diagram_label);
    /* Fill chosen in a window: the diagram keeps the window, Fill applying in fullscreen only. */
    nav.display.scaling = 1;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.diagram_label, "1440\xc3\x97" "810 on a 1920\xc3\x97" "1080 screen"));

    /* 13e: Faithful fullscreen on Fill: 7x makes 1120x1008, Fill 1200x1080, which the diagram draws. */
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    nav.display.window = 3;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    display_scaling_16_9("13e", "1120\xc3\x97" "1008", "1200\xc3\x97" "1080", &t, &l);
    layout_box("13e", "diagram", &l.diagram);
    layout_box("13e", "diagram window", &l.diagram_window);
    layout_text("13e", "diagram label", &l.diagram_label);
    CHECK(!strcmp(t.diagram_label, "1200\xc3\x97" "1080 on a 1920\xc3\x97" "1080 screen"));

    /* 13b: 4:3 on a 640x480 screen, Fill chosen: the far view's 480x360 at 1x, or the whole screen. */
    display_4_3_nav(&nav, 640, 480);
    nav.display.window = 1;
    nav.display.scaling = 1;
    nav.picture_page = 1;
    nav.row = ORACLES_DISPLAY_SCALING;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    display_scaling_4_3("13b", "480\xc3\x97" "360", "640\xc3\x97" "480", &t, &l);
    layout_line("13b", "section", &l.head.section);
    layout_near("13b", "rows", "y", l.rows[ORACLES_DISPLAY_SCALING].y);
    CHECK(l.rows[ORACLES_DISPLAY_SCALING].h == 100.0f && l.rows[ORACLES_DISPLAY_MARGIN].h == 100.0f && l.rows[ORACLES_DISPLAY_MENUS].h == 100.0f);

    /* 13c: Display there, Window's one size saying that Scaling can fill the screen, italic, in the windows' place. */
    nav.picture_page = 0;
    nav.row = ORACLES_DISPLAY_PROFILE;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(t.window_one && !strcmp(oracles_display_one_size_note, "One size only here; Scaling in Picture can fill the screen."));
    layout_line("13c", "Window", &l.labels[ORACLES_DISPLAY_WINDOW].lines[0]);
    layout_box("13c", "Window row", &l.rows[ORACLES_DISPLAY_WINDOW]);
    layout_line("13c", "one size", &l.window_one);
    layout_box("13c", "View row", &l.rows[ORACLES_DISPLAY_VIEW]);
    layout_box("13c", "advanced", &l.rows[ORACLES_DISPLAY_ADVANCED]);
    layout_near("13c", "help", "y", l.help.y);

    /* 13d: from the pause menu on a 4:3 screen: the note says what applies at once; Scaling at 3x and Fill alike. */
    display_4_3_nav(&nav, 1440, 1080);
    nav.display.window = 1;
    nav.in_game = 1;
    nav.picture_page = 1;
    nav.row = ORACLES_DISPLAY_SCALING;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    display_scaling_4_3("13d", "1440\xc3\x97" "1080", "1440\xc3\x97" "1080", &t, &l);
    layout_line("13d", "page note", &l.page_note.lines[0]);
    layout_box("13d", "margin row", &l.rows[ORACLES_DISPLAY_MARGIN]);
    layout_box("13d", "Color row", &l.rows[ORACLES_DISPLAY_COLOUR]);
    layout_box("13d", "menus row", &l.rows[ORACLES_DISPLAY_MENUS]);
    CHECK(oracles_display_row_fixed(&nav, ORACLES_DISPLAY_CORE) && oracles_display_row_fixed(&nav, ORACLES_DISPLAY_WORKERS)
          && !oracles_display_row_fixed(&nav, ORACLES_DISPLAY_VSYNC) && oracles_display_row_fixed(&nav, ORACLES_DISPLAY_TRANSITIONS)
          && !oracles_display_row_fixed(&nav, ORACLES_DISPLAY_SCALING) && !oracles_display_row_fixed(&nav, ORACLES_DISPLAY_MARGIN));
}

/* Advanced's rows and choices stay where they are whatever row is highlighted and whatever is chosen, in both layouts,
 * from the home screen as from a game. */
/* The far view fitted to the screen, as a game started from Display takes it (oracles_session_view_size): View's
 * sizes, Enhanced's, the windows, Scaling's and the diagram's line on a desktop screen of `w` x `h`, Far chosen, 3x. */
static void far_sizes(int w, int h, const char *near, const char *far, const char *note, const char *windows[4], const char *fill,
                      const char *diagram)
{
    OraclesHomeNav nav;
    display_4_3_nav(&nav, w, h);
    nav.display.window = 1;
    nav.row = ORACLES_DISPLAY_VIEW;
    OraclesUiDisplayTexts t;
    oracles_ui_display_texts(&nav, &t);
    const int ok = !strcmp(t.view_sizes[0], near) && !strcmp(t.view_sizes[2], far) && !strcmp(t.profile_sizes[ORACLES_PROFILE_ENHANCED], far)
                   && !strcmp(t.help_note ? t.help_note : "", note) && !strcmp(t.window_sizes[0], windows[0]) && !strcmp(t.window_sizes[1], windows[1])
                   && !strcmp(t.window_sizes[2], windows[2]) && !strcmp(t.window_sizes[3], windows[3]) && !strcmp(t.scaling_sizes[1], fill)
                   && !strcmp(t.diagram_label, diagram);
    if (!ok) fprintf(stderr, "FAIL %dx%d: %s, %s, \"%s\"; %s, %s, %s, %s; %s; %s\n", w, h, t.view_sizes[0], t.view_sizes[2], t.help_note ? t.help_note : "",
                     t.window_sizes[0], t.window_sizes[1], t.window_sizes[2], t.window_sizes[3], t.scaling_sizes[1], t.diagram_label);
    CHECK(ok);
}

static void far_fitted_sizes(void)
{
    const char *nova[4] = { "852\xc3\x97" "640", "1278\xc3\x97" "960", "1704\xc3\x97" "1280", "3\xc3\x97 \xc2\xb7 1278\xc3\x97" "960" };
    far_sizes(1280, 960, "213\xc3\x97" "160", "426\xc3\x97" "320", "Far fits this screen: 426\xc3\x97" "320 at 3\xc3\x97.", nova, "1278\xc3\x97" "960",
              "852\xc3\x97" "640 on a 1280\xc3\x97" "960 screen");
    const char *mini[4] = { "824\xc3\x97" "720", "1236\xc3\x97" "1080", "1648\xc3\x97" "1440", "3\xc3\x97 \xc2\xb7 1236\xc3\x97" "1080" };
    far_sizes(1240, 1080, "213\xc3\x97" "160", "412\xc3\x97" "360", "Far fits this screen: 412\xc3\x97" "360 at 3\xc3\x97.", mini, "1236\xc3\x97" "1080",
              "824\xc3\x97" "720 on a 1240\xc3\x97" "1080 screen");
    const char *small[4] = { "960\xc3\x97" "720", "1440\xc3\x97" "1080", "1920\xc3\x97" "1440", "1\xc3\x97 \xc2\xb7 480\xc3\x97" "360" };
    far_sizes(640, 480, "213\xc3\x97" "160", "480\xc3\x97" "360", "", small, "640\xc3\x97" "480", "480\xc3\x97" "360 on a 640\xc3\x97" "480 screen");
    const char *hd[4] = { "960\xc3\x97" "540", "1440\xc3\x97" "810", "1920\xc3\x97" "1080", "4\xc3\x97 \xc2\xb7 1920\xc3\x97" "1080" };
    far_sizes(1920, 1080, "256\xc3\x97" "144", "480\xc3\x97" "270", "", hd, "1920\xc3\x97" "1080", "1440\xc3\x97" "810 on a 1920\xc3\x97" "1080 screen");

    /* far=fixed keeps 480x360 on the screens far is fitted to, as does a shape aspect= names; 16:9 named, 480x270. */
    OraclesHomeNav nav;
    char size[24], note[64];
    for (int s = 0; s < 2; s++) {
        display_4_3_nav(&nav, s ? 1240 : 1280, s ? 1080 : 960);
        nav.display.far_fixed = 1;
        oracles_display_view_size(&nav, 2, size, sizeof size);
        oracles_display_far_note(&nav, note, sizeof note);
        CHECK(!strcmp(size, "480\xc3\x97" "360") && !note[0]);
        nav.display.far_fixed = 0;
        nav.display.aspect = 2;
        oracles_display_view_size(&nav, 2, size, sizeof size);
        oracles_display_far_note(&nav, note, sizeof note);
        CHECK(!strcmp(size, "480\xc3\x97" "360") && !note[0]);
        nav.display.aspect = 1;
        oracles_display_view_size(&nav, 2, size, sizeof size);
        CHECK(!strcmp(size, "480\xc3\x97" "270") && !oracles_display_screen_4_3(&nav));
        nav.display.aspect = 0;
        oracles_display_view_size(&nav, 2, size, sizeof size);
        CHECK(!strcmp(size, s ? "412\xc3\x97" "360" : "426\xc3\x97" "320"));
    }
    /* The note is View's alone, whatever the view chosen; in the pause, where View is dimmed, the note says why. */
    display_4_3_nav(&nav, 1280, 960);
    OraclesUiDisplayTexts t;
    for (unsigned row = 0; row < ORACLES_DISPLAY_ROWS; row++) {
        nav.row = row;
        nav.advanced = row >= ORACLES_DISPLAY_CORE;
        oracles_ui_display_texts(&nav, &t);
        CHECK((row == ORACLES_DISPLAY_VIEW) == (t.help_note && !strncmp(t.help_note, "Far fits", 8)));
    }
    nav.advanced = 0;
    nav.row = ORACLES_DISPLAY_VIEW;
    nav.display.view = 0;
    nav.in_game = 1;
    oracles_ui_display_texts(&nav, &t);
    CHECK(t.help_note && !strcmp(t.help_note, "Change it from the home screen.") && !strcmp(t.profile_sizes[1], "213\xc3\x97" "160"));
    /* A screen held upright counts as turned; a screen far is not fitted to (5:4) keeps 480x360. */
    display_4_3_nav(&nav, 1080, 1240);
    oracles_display_view_size(&nav, 2, size, sizeof size);
    CHECK(!strcmp(size, "412\xc3\x97" "360"));
    display_4_3_nav(&nav, 1280, 1024);
    oracles_display_view_size(&nav, 2, size, sizeof size);
    oracles_display_far_note(&nav, note, sizeof note);
    CHECK(!strcmp(size, "480\xc3\x97" "360") && !note[0]);
}

/* 23a to 23e, Display as 1.2.0 ships it on Android with a controller, View highlighted, against turn 23 of the
 * prototype: on a 1280x960 screen (23a) and a 1240x1080 one (23b) Far's and Enhanced's sizes are the fitted one's, the
 * note under View's help names it, the diagram's box has the screen's shape (narrower at 1240x1080, Advanced beside
 * it); Near chosen, the note stays (23c); on 640x480 far keeps 480x360 and there is no note (23d); from the pause
 * menu, under the title the note on what applies at once (23e). */
static void far_fitted_probes(const char *frame, const OraclesUiDisplayLayout *l, int sizes)
{
    static const char *const view_probes[3] = { "Near", "Medium", "Far" };
    layout_line(frame, "section", &l->head.section);
    layout_line(frame, "title", &l->title);
    layout_box(frame, "Profile row", &l->rows[ORACLES_DISPLAY_PROFILE]);
    layout_box(frame, "profile Enhanced", &l->profiles[ORACLES_PROFILE_ENHANCED].box);
    layout_line(frame, "profile 1 size", &l->profiles[ORACLES_PROFILE_ENHANCED].size);
    layout_box(frame, "Window row", &l->rows[ORACLES_DISPLAY_WINDOW]);
    layout_line(frame, "one size", &l->window_one);
    layout_line(frame, "View", &l->labels[ORACLES_DISPLAY_VIEW].lines[0]);
    layout_box(frame, "View row", &l->rows[ORACLES_DISPLAY_VIEW]);
    for (int v = 0; v < 3; v++) {
        char what[32];
        snprintf(what, sizeof what, "view %d", v); layout_line(frame, what, &l->views[v].name);
        snprintf(what, sizeof what, "view %s", view_probes[v]); layout_box(frame, what, &l->views[v].box);
        if (sizes || v == 2) { snprintf(what, sizeof what, "view %d size", v); layout_line(frame, what, &l->views[v].size); }
    }
    layout_box(frame, "hud row", &l->rows[ORACLES_DISPLAY_HUD]);
    layout_box(frame, "picture row", &l->rows[ORACLES_DISPLAY_PICTURE]);
    layout_line(frame, "Advanced", &l->advanced_label);
    layout_box(frame, "advanced", &l->rows[ORACLES_DISPLAY_ADVANCED]);
    layout_line(frame, "help text", &l->help);
    layout_near(frame, "help", "y", l->help.y);
    layout_near(frame, "help", "h", l->help.h);
    layout_near(frame, "help note box", "y", l->help_note.y);
    layout_near(frame, "help note box", "h", l->help_note.h);
}

static void display_far_fitted(void)
{
    static const struct { const char *frame; int w, h, view, in_game; const char *size, *note; } frames[] = {
        { "23a", 1280, 960, 2, 0, "426\xc3\x97" "320", "Far fits this screen: 426\xc3\x97" "320 at 3\xc3\x97." },
        { "23b", 1240, 1080, 2, 0, "412\xc3\x97" "360", "Far fits this screen: 412\xc3\x97" "360 at 3\xc3\x97." },
        { "23c", 1280, 960, 0, 0, "213\xc3\x97" "160", "Far fits this screen: 426\xc3\x97" "320 at 3\xc3\x97." },
        { "23d", 640, 480, 2, 0, "480\xc3\x97" "360", "" },
        { "23e", 1280, 960, 2, 1, "426\xc3\x97" "320", "Change it from the home screen." },
    };
    for (size_t f = 0; f < sizeof frames / sizeof frames[0]; f++) {
        const char *frame = frames[f].frame;
        OraclesHomeNav nav;
        display_4_3_nav(&nav, frames[f].w, frames[f].h);
        nav.android = 1;
        nav.display.fullscreen_only = 1;
        nav.display.window = 1;
        nav.display.view = frames[f].view;
        nav.row = ORACLES_DISPLAY_VIEW;
        nav.in_game = frames[f].in_game;
        if (nav.in_game) nav.playing = ORACLES_PROFILE_ENHANCED;
        oracles_home_input(&nav, ORACLES_INPUT_GAMEPAD);
        OraclesUiDisplayTexts t;
        OraclesUiDisplayLayout l;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
        CHECK(t.window_one && !strcmp(t.profile_sizes[ORACLES_PROFILE_ENHANCED], frames[f].size));
        CHECK(!strcmp(t.help, "How much of the world shows; farther asks more.") && !strcmp(t.help_note ? t.help_note : "", frames[f].note));
        far_fitted_probes(frame, &l, frames[f].note[0] != 0);
        if (frames[f].note[0]) layout_line(frame, "help note", &l.help_note);
        else CHECK(l.help_note.w == 0.0f);
        if (frames[f].in_game) layout_line(frame, "page note", &l.page_note.lines[0]);
        else if (frames[f].w != 640) {
            layout_box(frame, "diagram", &l.diagram);
            layout_box(frame, "diagram window", &l.diagram_window);
        }
    }
}

static void advanced_rows_stay(void)
{
    for (int wide = 0; wide < 2; wide++) {
        const OraclesUiLayout layout = wide ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        OraclesHomeNav nav;
        display_4_3_nav(&nav, 1920, 1080);
        nav.layout = layout;
        nav.advanced = 1;
        OraclesUiDisplayTexts t;
        OraclesUiDisplayLayout first, other;
        for (int in_game = 0; in_game < 2; in_game++)
            for (unsigned row = ORACLES_DISPLAY_CORE; row < ORACLES_DISPLAY_LETTERS; row++)
                for (int choice = 0; choice < 3; choice++) {
                    nav.in_game = in_game;
                    if (row == ORACLES_DISPLAY_CORE && !choice) {   /* each place's own: from a game the rows it keeps say why */
                        nav.row = row;
                        nav.display.core = nav.display.vsync = nav.display.workers = nav.display.scaling = nav.display.transitions = 0;
                        nav.display.margin = 0;
                        nav.display.profile = ORACLES_PROFILE_ENHANCED;
                        oracles_ui_display_texts(&nav, &t);
                        oracles_ui_layout_display(layout, &t, &first);
                    }
                    nav.row = row;
                    nav.display.core = layout == ORACLES_UI_LAYOUT_4_3 ? choice % 2 : 0;   /* 16:9: Fast gives Sound its note, a line more */
                    nav.display.vsync = choice;
                    nav.display.workers = 2 - choice;
                    nav.display.scaling = choice % 2;
                    nav.display.transitions = choice % 2;
                    nav.display.margin = choice + 1;
                    nav.display.profile = choice == 2 ? ORACLES_PROFILE_FAITHFUL : ORACLES_PROFILE_ENHANCED;
                    oracles_ui_display_texts(&nav, &t);
                    oracles_ui_layout_display(layout, &t, &other);
                    for (unsigned r = ORACLES_DISPLAY_CORE; r < ORACLES_DISPLAY_LETTERS; r++)
                        CHECK(!memcmp(&first.rows[r], &other.rows[r], sizeof first.rows[r]));
                    CHECK(!memcmp(&first.rows[ORACLES_DISPLAY_SOUND], &other.rows[ORACLES_DISPLAY_SOUND], sizeof first.rows[0]));
                    for (int c = 0; c < 2; c++) CHECK(!memcmp(&first.sound[c].box, &other.sound[c].box, sizeof first.sound[c].box));
                    for (int c = 0; c < 2; c++) CHECK(!memcmp(&first.scaling[c].box, &other.scaling[c].box, sizeof first.scaling[c].box));
                    for (int c = 0; c < 3; c++) CHECK(!memcmp(&first.vsync[c].box, &other.vsync[c].box, sizeof first.vsync[c].box));
                    for (int c = 0; c < 2; c++) CHECK(!memcmp(&first.transitions[c].box, &other.transitions[c].box, sizeof first.transitions[c].box));
                    for (int c = 0; c < ORACLES_DISPLAY_MARGINS; c++) CHECK(!memcmp(&first.margin[c].box, &other.margin[c].box, sizeof first.margin[c].box));
                    CHECK(!memcmp(&first.panel, &other.panel, sizeof first.panel));
                }
    }
}

/* HUD (turn 19), after View: highlighted on Full width (19a) and on Original (19b), in 4:3 (19c) and at 640x480 (19d),
 * from the pause menu, live there (19e, 19f), and in Faithful, dimmed and inert (19g); on Wide layout (turn 22) in 16:9
 * (22a), in 4:3 (22b), at 640x480 on Android (22c), from the pause menu (22d) and in Faithful (22e). */
static void display_hud(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 1;
    nav.row = ORACLES_DISPLAY_HUD;
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    for (int hud = 1; hud >= 0; hud--) {
        const char *frame = hud ? "19a" : "19b";
        nav.display.hud = hud;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
        hud_probes(frame, &l);
        layout_box(frame, "picture row", &l.rows[ORACLES_DISPLAY_PICTURE]);
    }
    layout_box("19a", "View row", &l.rows[ORACLES_DISPLAY_VIEW]);
    layout_box("19a", "panel", &l.panel);
    nav.in_game = 1;
    nav.playing = ORACLES_PROFILE_ENHANCED;
    nav.display.hud = 1;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    hud_probes("19e", &l);
    layout_text("19e", "page note", &l.page_note.lines[0]);
    CHECK(!strcmp(oracles_ui_display_later, "Grayed rows change from the home screen; the rest applies at once."));
    layout_box("19e", "picture row", &l.rows[ORACLES_DISPLAY_PICTURE]);
    layout_box("19e", "panel", &l.panel);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_HUD, 0) == ORACLES_HOME_STORE && nav.display.hud == 0);
    nav.in_game = 0;
    nav.display.hud = 1;
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    hud_probes("19g", &l);
    layout_box("19g", "picture row", &l.rows[ORACLES_DISPLAY_PICTURE]);
    layout_box("19g", "panel", &l.panel);
    CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.display.hud == 1);

    display_4_3_nav(&nav, 1440, 1080);
    nav.row = ORACLES_DISPLAY_HUD;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    hud_probes_4_3("19c", &l);
    layout_box("19c", "View row", &l.rows[ORACLES_DISPLAY_VIEW]);
    layout_box("19c", "advanced", &l.rows[ORACLES_DISPLAY_ADVANCED]);
    nav.in_game = 1;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    hud_probes_4_3("19f", &l);
    layout_line("19f", "page note", &l.page_note.lines[0]);
    nav.in_game = 0;
    display_4_3_nav(&nav, 640, 480);
    nav.row = ORACLES_DISPLAY_HUD;
    nav.display.hud = 0;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    hud_probes_4_3("19d", &l);
    nav.display.hud = 2;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    hud_probes_4_3("22c", &l);
    display_4_3_nav(&nav, 1440, 1080);
    nav.row = ORACLES_DISPLAY_HUD;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    hud_probes_4_3("22b", &l);
    layout_box("22b", "View row", &l.rows[ORACLES_DISPLAY_VIEW]);
    layout_box("22b", "advanced", &l.rows[ORACLES_DISPLAY_ADVANCED]);

    /* The Wide layout chosen, in 16:9: highlighted, from the pause menu, where it applies at once, and in Faithful. */
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 1;
    nav.row = ORACLES_DISPLAY_HUD;
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_HUD, 2) == ORACLES_HOME_STORE && nav.display.hud == 2);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    hud_probes("22a", &l);
    layout_box("22a", "View row", &l.rows[ORACLES_DISPLAY_VIEW]);
    layout_box("22a", "picture row", &l.rows[ORACLES_DISPLAY_PICTURE]);
    layout_box("22a", "panel", &l.panel);
    nav.in_game = 1;
    nav.playing = ORACLES_PROFILE_ENHANCED;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    hud_probes("22d", &l);
    layout_text("22d", "page note", &l.page_note.lines[0]);
    layout_box("22d", "picture row", &l.rows[ORACLES_DISPLAY_PICTURE]);
    layout_box("22d", "panel", &l.panel);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_HUD, 1) == ORACLES_HOME_STORE && nav.display.hud == 1);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_HUD, 2) == ORACLES_HOME_STORE && nav.display.hud == 2);
    nav.in_game = 0;
    nav.display.profile = ORACLES_PROFILE_FAITHFUL;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    hud_probes("22e", &l);
    layout_box("22e", "picture row", &l.rows[ORACLES_DISPLAY_PICTURE]);
    layout_box("22e", "panel", &l.panel);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_HUD, 0) == ORACLES_HOME_STAY && nav.display.hud == 2);
}

/* Panels' link and label against a frame's: a line of HUD's row in 16:9 (its highlight `panels line`), a row of its own
 * in 4:3; its summary. */
static void panels_probes(const char *frame, const OraclesUiDisplayLayout *l, int four_three)
{
    layout_box(frame, "panels link", &l->panels_link);
    if (four_three) {
        layout_line(frame, "Panels", &l->labels[ORACLES_DISPLAY_PANELS].lines[0]);
        layout_near(frame, "panels summary", "x", l->panels_summary.x);
        layout_near(frame, "panels summary", "y", l->panels_summary.y);
        layout_near(frame, "panels summary", "h", l->panels_summary.h);
        layout_text(frame, "panels summary text", &l->panels_summary);
        layout_box(frame, "panels row", &l->rows[ORACLES_DISPLAY_PANELS]);
        layout_box(frame, "text row", &l->rows[ORACLES_DISPLAY_TEXT]);
        layout_box(frame, "picture row", &l->rows[ORACLES_DISPLAY_PICTURE]);
        layout_line(frame, "help text", &l->help);
        return;
    }
    layout_text(frame, "Panels", &l->panels_label);
    layout_text(frame, "panels summary text", &l->panels_summary);
    layout_box(frame, "panels line", &l->rows[ORACLES_DISPLAY_PANELS]);
    layout_box(frame, "text row", &l->rows[ORACLES_DISPLAY_TEXT]);
    layout_box(frame, "picture row", &l->rows[ORACLES_DISPLAY_PICTURE]);
    layout_box(frame, "View row", &l->rows[ORACLES_DISPLAY_VIEW]);
    layout_box(frame, "panel", &l->panel);
}

/* HUD's Floating (turn 48): its explanation, Panels under it, highlighted on HUD (48i) and on Panels with Neutral (48j),
 * in 16:9 and at 640x480; Panels a link to Display › Panels (turn 50), its summary naming the color and the layout, then
 * what differs from the defaults (50a, 50a 640x480, 50a summary); OK and a click open the page, left and right do nothing; Back
 * returns on Panels; the row gone with another HUD; and 4:3's rows scrolled to keep Picture in sight. */
static void display_floating(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 1;
    nav.row = ORACLES_DISPLAY_HUD;
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    CHECK(!oracles_display_row_shown(&nav, ORACLES_DISPLAY_PANELS));
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_HUD, 3) == ORACLES_HOME_STORE && nav.display.hud == ORACLES_DISPLAY_HUD_FLOATING);
    CHECK(oracles_display_row_shown(&nav, ORACLES_DISPLAY_PANELS));
    static const struct { const char *frame; int neutral, row; } frames_16_9[] = { { "48i", 0, ORACLES_DISPLAY_HUD }, { "48j", 1, ORACLES_DISPLAY_PANELS },
                                                                                    { "50a", 0, ORACLES_DISPLAY_PANELS } };
    for (unsigned i = 0; i < 3u; i++) {
        nav.display.hud_panel = frames_16_9[i].neutral;
        nav.row = (unsigned)frames_16_9[i].row;
        oracles_home_input(&nav, i == 2u ? ORACLES_INPUT_GAMEPAD : ORACLES_INPUT_KEYBOARD);
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
        CHECK(!strcmp(t.explanations[6], "No bar: the world fills the screen, with hearts, rupees and items over it."));
        CHECK(!strcmp(t.panels_summary, frames_16_9[i].neutral ? "Neutral \xc2\xb7 BAYX" : "Bar color \xc2\xb7 BAYX"));
        hud_probes(frames_16_9[i].frame, &l);
        panels_probes(frames_16_9[i].frame, &l, 0);
    }
    /* What differs from the defaults, in the summary (the choices of 50c, 50d and 50e): 60 %, Small, Bottom right. */
    nav.display.hud_panel = 0;
    nav.display.hud_opacity = 60;
    nav.display.hud_size = 1;
    nav.display.hud_corner = 1;
    nav.row = ORACLES_DISPLAY_PANELS;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    CHECK(!strcmp(t.panels_summary, "Bar color \xc2\xb7 BAYX \xc2\xb7 60% \xc2\xb7 Small \xc2\xb7 Right"));
    layout_text("50a summary", "panels summary text", &l.panels_summary);
    layout_box("50a summary", "panels line", &l.rows[ORACLES_DISPLAY_PANELS]);
    nav.display.hud_layout = 1;
    nav.display.hud_opacity = 100;
    nav.display.hud_size = nav.display.hud_corner = 0;
    oracles_ui_display_texts(&nav, &t);
    CHECK(!strcmp(t.panels_summary, "Bar color \xc2\xb7 ABXY \xc2\xb7 100%"));
    nav.display.hud_layout = 0;
    nav.display.hud_opacity = 80;
    /* Down from HUD to Panels, then Text; left and right on Panels change nothing; OK opens the page, Back closes it on
     * Panels; a click on the link opens it too. */
    nav.row = ORACLES_DISPLAY_HUD;
    CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_PANELS);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STAY && nav.display.hud_panel == 0 && !nav.panels_page);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_TEXT);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_UP) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_PANELS);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STAY && nav.panels_page && nav.row == ORACLES_DISPLAY_PANEL_COLOR);
    CHECK(!strcmp(oracles_display_section(&nav), "Display \xe2\x80\xba Panels"));
    CHECK(oracles_display_act(&nav, ORACLES_HOME_BACK) == ORACLES_HOME_STAY && !nav.panels_page && nav.row == ORACLES_DISPLAY_PANELS
          && nav.screen == ORACLES_SCREEN_DISPLAY);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
    /* Panels' line within HUD's row, under its choices, its highlight around its label and its link. */
    const OraclesUiBox *hud_row = &l.rows[ORACLES_DISPLAY_HUD], *line = &l.rows[ORACLES_DISPLAY_PANELS];
    CHECK(line->y >= l.hud[0].box.y + l.hud[0].box.h && line->y + line->h <= hud_row->y + hud_row->h);
    CHECK(line->x < l.panels_label.x && line->x + line->w > l.panels_arrow.x + l.panels_arrow.w);
    CHECK(l.panels_link.x >= line->x && l.panels_link.x + l.panels_link.w <= line->x + line->w);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PANELS, -1) == ORACLES_HOME_STAY && nav.panels_page);
    oracles_display_act(&nav, ORACLES_HOME_BACK);

    /* 4:3 at 640x480: the long names on one line, Panels its own row, its link and its help. */
    static const struct { const char *frame; int neutral, row; } frames_4_3[] = { { "48i 640x480", 0, ORACLES_DISPLAY_HUD },
                                                                                   { "48j 640x480", 1, ORACLES_DISPLAY_PANELS },
                                                                                   { "50a 640x480", 0, ORACLES_DISPLAY_PANELS } };
    for (unsigned i = 0; i < 3u; i++) {
        display_4_3_nav(&nav, 640, 480);
        nav.display.hud = ORACLES_DISPLAY_HUD_FLOATING;
        nav.display.hud_panel = frames_4_3[i].neutral;
        nav.row = (unsigned)frames_4_3[i].row;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
        hud_probes_4_3(frames_4_3[i].frame, &l);
        panels_probes(frames_4_3[i].frame, &l, 1);
        CHECK(l.scroll == 0.0f && l.scroll_max > 0.0f);
    }
    /* Down to Picture, past the room: the rows scroll up as little as brings it in sight, then back down to the top. */
    nav.row = ORACLES_DISPLAY_PANELS;
    nav.display_scroll = 0.0f;
    CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_TEXT);
    const float text_scroll = nav.display_scroll;
    CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_PICTURE);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(nav.display_scroll > 0.0f && nav.display_scroll >= text_scroll && l.scroll == nav.display_scroll && l.scroll == l.scroll_max);
    CHECK(l.rows[ORACLES_DISPLAY_PICTURE].y + l.rows[ORACLES_DISPLAY_PICTURE].h - l.scroll <= l.rows_room.y + l.rows_room.h);
    for (int i = 0; i < 7; i++) oracles_display_act(&nav, ORACLES_HOME_UP);
    CHECK(nav.row == ORACLES_DISPLAY_PROFILE && nav.display_scroll == 0.0f);
    /* Another HUD: no Panels, the rows fit. */
    nav.row = ORACLES_DISPLAY_HUD;
    CHECK(oracles_display_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.hud == 2);
    CHECK(!oracles_display_row_shown(&nav, ORACLES_DISPLAY_PANELS));
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(l.scroll_max == 0.0f && l.rows[ORACLES_DISPLAY_PANELS].h == 0.0f);
}

/* Display › Panels' rows (turn 50): each one's choices with the keys and the pointer, stored as settings.txt has them;
 * live from the pause, dimmed and inert in Faithful, "Enhanced only."; Size's three choices and its notes in Near, under
 * 2.5x, under 2x and where Medium draws as Small; Layout's with the
 * keyboard; Corner greyed by touch on Android and live again after a controller's button; the preview following them. */
static void display_panels_rows(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.hud = ORACLES_DISPLAY_HUD_FLOATING;
    nav.display.window = 2;
    nav.display.screen_w = nav.display.room_w = 1920;
    nav.display.screen_h = 1080;
    nav.display.room_h = 1016;
    oracles_home_input(&nav, ORACLES_INPUT_GAMEPAD);
    nav.row = ORACLES_DISPLAY_PANELS;
    CHECK(oracles_display_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav.panels_page);
    /* Color: Bar color, Neutral. */
    CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.hud_panel == 1);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PANEL_COLOR, 0) == ORACLES_HOME_STORE && nav.display.hud_panel == 0);
    /* Layout: ABXY first, BAYX the default. */
    CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_PANEL_LAYOUT);
    CHECK(oracles_display_panels_choice(&nav, ORACLES_DISPLAY_PANEL_LAYOUT) == 1);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.hud_layout == 1);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PANEL_LAYOUT, 1) == ORACLES_HOME_STORE && nav.display.hud_layout == 0);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PANEL_LAYOUT, 1) == ORACLES_HOME_STAY);
    /* Opacity: 60, 80, 100, stepped and wrapped. */
    CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_PANEL_OPACITY);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.hud_opacity == 100);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.hud_opacity == 60);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PANEL_OPACITY, 1) == ORACLES_HOME_STORE && nav.display.hud_opacity == 80);
    /* Size: Normal, Medium, Small, stepped and wrapped, stored as settings.txt has them (Medium 2, Small 1).  Far's 4x
     * window reduced to 3x on this screen: Medium as Small, its note; fullscreen at 4x: Medium at three quarters, Small at
     * half; in Near neither has anything to do; under 2.5x Medium keeps the panels' size, under 2x Small too. */
    CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_PANEL_SIZE);
    unsigned size_count = 0;
    const char *const *sizes = oracles_display_panels_row_choices(ORACLES_DISPLAY_PANEL_SIZE, &size_count);
    CHECK(size_count == 3u && !strcmp(sizes[0], "Normal") && !strcmp(sizes[1], "Medium") && !strcmp(sizes[2], "Small"));
    CHECK(oracles_display_panels_quarters(&nav) == 4u && !oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE)[0]);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.hud_size == 2);
    CHECK(oracles_display_panels_choice(&nav, ORACLES_DISPLAY_PANEL_SIZE) == 1 && oracles_display_filter_scale(&nav) == 3.0f && oracles_display_panels_quarters(&nav) == 2u);
    CHECK(!strcmp(oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE), "At 3\xc3\x97, Medium matches Small."));
    nav.display.window = 3;
    CHECK(oracles_display_filter_scale(&nav) == 4.0f && oracles_display_panels_quarters(&nav) == 3u);
    CHECK(!oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE)[0]);
    char sized[64];
    oracles_display_panels_summary(&nav, sized, sizeof sized);
    CHECK(!strcmp(sized, "Bar color \xc2\xb7 BAYX \xc2\xb7 Medium"));
    CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.hud_size == 1);
    CHECK(oracles_display_panels_choice(&nav, ORACLES_DISPLAY_PANEL_SIZE) == 2 && oracles_display_panels_quarters(&nav) == 2u);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && nav.display.hud_size == 0);
    CHECK(oracles_display_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && nav.display.hud_size == 1);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PANEL_SIZE, 1) == ORACLES_HOME_STORE && nav.display.hud_size == 2);
    for (int four_three = 0; four_three < 2; four_three++) CHECK(strstr(oracles_display_panels_explanation(ORACLES_DISPLAY_PANEL_SIZE, four_three), "Medium: three-quarter size."));
    nav.display.view = 0;
    CHECK(oracles_display_panels_quarters(&nav) == 2u && !strcmp(oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE), "Near already draws them small."));
    nav.display.view = 2;
    nav.display.picture_scale = 2.25f;   /* Small's scale, not yet Medium's */
    CHECK(oracles_display_panels_quarters(&nav) == 4u && !strcmp(oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE), "Under 2.5\xc3\x97, the panels keep their size."));
    nav.display.hud_size = 1;
    CHECK(oracles_display_panels_quarters(&nav) == 2u && !oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE)[0]);
    nav.display.hud_size = 2;
    nav.display.picture_scale = 2.5f;
    CHECK(oracles_display_panels_quarters(&nav) == 3u && !oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE)[0]);
    /* At 3x, and with Fill up to 3.33x, three quarters rounds to Small's 2 screen pixels: Medium draws as Small, and says so */
    nav.display.picture_scale = 3.0f;
    CHECK(oracles_display_panels_quarters(&nav) == 2u && !strcmp(oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE), "At 3\xc3\x97, Medium matches Small."));
    nav.display.picture_scale = 3.2f;
    CHECK(oracles_display_panels_quarters(&nav) == 2u && !strcmp(oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE), "At 3.2\xc3\x97, Medium matches Small."));
    nav.display.hud_size = 1;
    CHECK(oracles_display_panels_quarters(&nav) == 2u && !oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE)[0]);
    nav.display.hud_size = 2;
    nav.display.picture_scale = 8.0f / 3.0f;
    CHECK(oracles_display_panels_quarters(&nav) == 3u && !oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE)[0]);
    nav.display.picture_scale = 3.5f;
    CHECK(oracles_display_panels_quarters(&nav) == 3u && !oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE)[0]);
    nav.display.picture_scale = 0.0f;
    nav.display.screen_w = nav.display.room_w = 640;
    nav.display.screen_h = 480;
    nav.display.room_h = 480;
    nav.display.window = 3;
    CHECK(oracles_display_panels_quarters(&nav) == 4u && !strcmp(oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE), "Under 2.5\xc3\x97, the panels keep their size."));
    nav.display.hud_size = 1;
    CHECK(oracles_display_panels_quarters(&nav) == 4u && !strcmp(oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_SIZE), "Under 2\xc3\x97, the panels keep their size."));
    nav.display.screen_w = nav.display.room_w = 1920;
    nav.display.screen_h = 1080;
    nav.display.room_h = 1016;
    nav.display.window = 2;
    /* Corner: Bottom right; by touch on Android the controls take the right side: greyed, Bottom left shown, the setting
     * kept; a controller's button gives it back. */
    CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_PANEL_CORNER);
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PANEL_CORNER, 1) == ORACLES_HOME_STORE && nav.display.hud_corner == 1);
    nav.android = 1;
    oracles_home_input(&nav, ORACLES_INPUT_POINTER);
    CHECK(!oracles_display_panels_row_live(&nav, ORACLES_DISPLAY_PANEL_CORNER) && oracles_display_panels_choice(&nav, ORACLES_DISPLAY_PANEL_CORNER) == 0);
    CHECK(!strcmp(oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_CORNER), "Touch controls take the right side."));
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PANEL_CORNER, 0) == ORACLES_HOME_STAY && nav.display.hud_corner == 1);
    char summary[64];
    oracles_display_panels_summary(&nav, summary, sizeof summary);
    CHECK(!strcmp(summary, "Bar color \xc2\xb7 BAYX \xc2\xb7 Small"));
    oracles_home_input(&nav, ORACLES_INPUT_GAMEPAD);
    CHECK(oracles_display_panels_row_live(&nav, ORACLES_DISPLAY_PANEL_CORNER) && oracles_display_panels_choice(&nav, ORACLES_DISPLAY_PANEL_CORNER) == 1);
    /* Layout says the keyboard's block stays as it is whatever the last input, in its explanation, without a note. */
    for (int device = ORACLES_INPUT_POINTER; device <= ORACLES_INPUT_GAMEPAD; device++) {
        oracles_home_input(&nav, (OraclesInputDevice)device);
        CHECK(!oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_LAYOUT)[0]);
    }
    for (int four_three = 0; four_three < 2; four_three++)
        CHECK(!strcmp(oracles_display_panels_explanation(ORACLES_DISPLAY_PANEL_LAYOUT, four_three), "Where your controller has A, B, X and Y. Keyboard block unchanged."));
    /* Down from Corner wraps to Color; Back returns to Display on Panels. */
    CHECK(oracles_display_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_DISPLAY_PANEL_COLOR);
    /* From the pause, live, at once; in Faithful, dimmed and inert. */
    nav.in_game = 1;
    nav.playing = ORACLES_PROFILE_ENHANCED;
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PANEL_OPACITY, 0) == ORACLES_HOME_STORE && nav.display.hud_opacity == 60);
    nav.playing = ORACLES_PROFILE_FAITHFUL;
    CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_PANEL_OPACITY, 2) == ORACLES_HOME_STAY && nav.display.hud_opacity == 60);
    CHECK(!strcmp(oracles_display_panels_note(&nav, ORACLES_DISPLAY_PANEL_COLOR), "Enhanced only."));
    nav.in_game = 0;
    CHECK(oracles_display_act(&nav, ORACLES_HOME_BACK) == ORACLES_HOME_STAY && !nav.panels_page && nav.row == ORACLES_DISPLAY_PANELS);
}

/* Screen margin's probes: its label, its row and its grid, each choice's box, Small's and Large's names, and the rows
 * from Core's to its own. */
static void margin_probes(const char *frame, const OraclesUiDisplayLayout *l, int wide)
{
    static const char *const ids[ORACLES_DISPLAY_MARGINS] = { "off", "auto", "small", "large" };
    if (wide) layout_line(frame, "Screen margin", &l->labels[ORACLES_DISPLAY_MARGIN].lines[0]);
    else layout_text(frame, "Screen margin", &l->labels[ORACLES_DISPLAY_MARGIN].lines[0]);
    layout_box(frame, "margin row", &l->rows[ORACLES_DISPLAY_MARGIN]);
    layout_near(frame, "margin grid", "y", l->rows[ORACLES_DISPLAY_MARGIN].y);
    layout_near(frame, "margin grid", "h", l->rows[ORACLES_DISPLAY_MARGIN].h);
    for (int m = 0; m < ORACLES_DISPLAY_MARGINS; m++) {
        char what[32];
        snprintf(what, sizeof what, "margin %s", ids[m]); layout_box(frame, what, &l->margin[m].box);
    }
    if (wide) { layout_line(frame, "margin Small text", &l->margin[2].name); layout_line(frame, "margin Large text", &l->margin[3].name); }
    else { layout_text(frame, "margin Small text", &l->margin[2].name); layout_text(frame, "margin Large text", &l->margin[3].name); }
    layout_box(frame, "scaling row", &l->rows[ORACLES_DISPLAY_SCALING]);
    layout_near(frame, "rows", "y", l->rows[ORACLES_DISPLAY_SCALING].y);
    const float full = l->rows[ORACLES_DISPLAY_SCREEN_EDGE].y + l->rows[ORACLES_DISPLAY_SCREEN_EDGE].h - l->rows[ORACLES_DISPLAY_SCALING].y;
    layout_near(frame, "rows", "h", !wide && l->scroll_max > 0.0f ? l->rows_room.h : full);   /* 16:9: its room, where it scrolls */
}

/* Screen margin (turn 20), Display › Picture's second row since turn 34: in 16:9 its choices above its explanation, on two lines (margin), from
 * the pause menu (margin pause) and in Faithful, live in both (margin faithful); in 4:3 (margin 4:3, margin pause 4:3)
 * and at 640x480 (margin 640x480), its short help under the rows. */
static void display_margin(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 1;
    nav.display.cores = 8;
    nav.picture_page = 1;
    nav.row = ORACLES_DISPLAY_MARGIN;
    nav.display.margin = 1;
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    static const char *const frames[3] = { "margin", "margin pause", "margin faithful" };
    nav.playing = ORACLES_PROFILE_ENHANCED;
    for (int f = 0; f < 3; f++) {
        nav.in_game = f == 1;
        nav.display.profile = f == 2 ? ORACLES_PROFILE_FAITHFUL : ORACLES_PROFILE_ENHANCED;
        nav.display.window = f == 2 ? 3 : 1;
        nav.display.margin = f + 1;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
        margin_probes(frames[f], &l, 0);
        CHECK(l.explanations[7].count == 2);
        layout_text(frames[f], "margin explanation", &l.explanations[7].lines[0]);
        layout_near(frames[f], "margin explanation", "width", l.explanations[7].w);
        layout_box(frames[f], "panel", &l.panel);
        if (nav.in_game) layout_text(frames[f], "page note", &l.page_note.lines[0]);
        CHECK(!oracles_display_row_fixed(&nav, ORACLES_DISPLAY_MARGIN));
        CHECK(oracles_display_click(&nav, ORACLES_DISPLAY_MARGIN, 0) == ORACLES_HOME_STORE && nav.display.margin == 0);
    }

    for (int f = 0; f < 3; f++) {
        const char *frame = f == 0 ? "margin 4:3" : f == 1 ? "margin 640x480" : "margin pause 4:3";
        display_4_3_nav(&nav, f == 1 ? 640 : 1440, f == 1 ? 480 : 1080);
        nav.picture_page = 1;
        nav.row = ORACLES_DISPLAY_MARGIN;
        nav.in_game = f == 2;
        nav.display.margin = f == 2 ? 0 : f + 1;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
        CHECK(!strcmp(t.help, "Keeps the picture clear of hidden screen edges.") && !t.help_note);
        margin_probes(frame, &l, 1);
        layout_line(frame, "help text", &l.help);
        layout_near(frame, "help", "y", l.help.y);
        layout_near(frame, "help note", "y", l.help_note.y);
        if (nav.in_game) layout_line(frame, "page note", &l.page_note.lines[0]);
    }
}

/* Camera's probes: its label, its row and its grid, Pixel's and Smooth's boxes and names, the rows around it. */
static void camera_probes(const char *frame, const OraclesUiDisplayLayout *l, int wide)
{
    if (wide) layout_line(frame, "Camera", &l->labels[ORACLES_DISPLAY_CAMERA].lines[0]);
    else layout_text(frame, "Camera", &l->labels[ORACLES_DISPLAY_CAMERA].lines[0]);
    layout_box(frame, "cam row", &l->rows[ORACLES_DISPLAY_CAMERA]);
    layout_near(frame, "cam grid", "y", l->rows[ORACLES_DISPLAY_CAMERA].y);
    layout_near(frame, "cam grid", "h", l->rows[ORACLES_DISPLAY_CAMERA].h);
    layout_box(frame, "cam Pixel", &l->camera[0].box);
    layout_box(frame, "cam Smooth", &l->camera[1].box);
    layout_box(frame, "cam Pixel box", &l->camera[0].box);
    layout_box(frame, "cam Smooth box", &l->camera[1].box);
    if (wide) { layout_line(frame, "cam Pixel text", &l->camera[0].name); layout_line(frame, "cam Smooth text", &l->camera[1].name); }
    else { layout_text(frame, "cam Pixel text", &l->camera[0].name); layout_text(frame, "cam Smooth text", &l->camera[1].name); }
    layout_box(frame, "workers row", &l->rows[ORACLES_DISPLAY_WORKERS]);
    layout_near(frame, "rows", "y", l->rows[ORACLES_DISPLAY_CORE].y);
    layout_near(frame, "rows", "h", l->rows[ORACLES_DISPLAY_CAMERA].y + l->rows[ORACLES_DISPLAY_CAMERA].h - l->rows[ORACLES_DISPLAY_CORE].y);
}

/* Camera (turn 30), the last Advanced row since turn 34: in 16:9 Smooth chosen and highlighted, its explanation on
 * three lines (30h), from the pause, live (30k), and in Faithful, dimmed and inert (30l); in 4:3 its short help (30i);
 * at 640x480 on Android, the far view at once, the note that it does nothing there (30j).  The value shown is the
 * player's, else the platform's default at the scale the game is shown at: Smooth at every scale on the desktops, on
 * Android from three times on. */
static void display_camera(void)
{
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    game_1h(&nav.games[0]);
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.window = 2;
    nav.display.cores = 8;
    nav.advanced = 1;
    nav.row = ORACLES_DISPLAY_CAMERA;
    nav.display.camera = 1;
    OraclesUiDisplayTexts t;
    OraclesUiDisplayLayout l;
    static const char *const frames[3] = { "30h", "30k", "30l" };
    for (int f = 0; f < 3; f++) {
        nav.in_game = f == 1;
        nav.playing = ORACLES_PROFILE_ENHANCED;
        nav.display.profile = f == 2 ? ORACLES_PROFILE_FAITHFUL : ORACLES_PROFILE_ENHANCED;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_16_9, &t, &l);
        camera_probes(frames[f], &l, 0);
        CHECK(l.camera_explanation.count == 3 && !t.camera_note);
        layout_text(frames[f], "cam explanation", &l.camera_explanation.lines[0]);
        layout_near(frames[f], "cam explanation", "width", l.camera_explanation.w);
        layout_box(frames[f], "panel", &l.panel);
        if (nav.in_game) layout_text(frames[f], "page note", &l.page_note.lines[0]);
        CHECK(!oracles_display_row_fixed(&nav, ORACLES_DISPLAY_CAMERA) && oracles_display_camera_applies(&nav) == (f != 2));
    }
    display_advanced_rows("30h", &t, &l);
    for (int f = 0; f < 2; f++) {
        const char *frame = f ? "30j" : "30i";
        display_4_3_nav(&nav, f ? 640 : 1440, f ? 480 : 1080);
        nav.advanced = 1;
        nav.row = ORACLES_DISPLAY_CAMERA;
        nav.display.camera = 1;
        nav.display.view = 2;
        oracles_ui_display_texts(&nav, &t);
        oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
        CHECK(!strcmp(t.help, "Smooth: diagonal walks glide."));
        camera_probes(frame, &l, 1);
        layout_box(frame, "core row", &l.rows[ORACLES_DISPLAY_CORE]);
        layout_line(frame, "help text", &l.help);
        layout_near(frame, "help", "y", l.help.y);
        layout_near(frame, "help note", "y", l.help_note.y);
        if (f) {
            CHECK(oracles_display_camera_scale(&nav) == 1u && t.help_note && !strcmp(t.help_note, "No effect at this size: the view fills the screen at 1\xc3\x97."));
            layout_line(frame, "help note text", &l.help_note);
        } else CHECK(!t.help_note && oracles_display_camera_scale(&nav) == 2u);   /* 4x reduced to the 2x that fits */
    }
    /* The default shown: on the desktops Smooth whatever the scale; on Android from three times on (Near 4:3's 213x160
     * at 3x on 640x480, not Medium's 320x240 at 2x nor Far's at 1x). */
    display_4_3_nav(&nav, 640, 480);
    nav.display.window = 3;
    nav.display.fullscreen_only = 1;
    for (int view = 0; view < 3; view++) {
        nav.display.view = view;
        nav.display.camera_from = 0;
        CHECK(oracles_display_camera(&nav) == 1);
        nav.display.camera_from = 3;
        CHECK(oracles_display_camera_scale(&nav) == (unsigned)(3 - view) && oracles_display_camera(&nav) == (view == 0));
        nav.display.camera = 0;
        CHECK(oracles_display_camera(&nav) == 0);
        nav.display.camera = 1;
        CHECK(oracles_display_camera(&nav) == 1);
        nav.display.camera = -1;
    }
}

/* Cartridge's Editions row with an edition orange or red: a dot in its worst tone, 12 px left of the summary in 16:9,
 * 14 px apart, the summary and the arrow where they were; in 4:3 (Android's 640x480 too) at the values' column, 16 px, 20
 * px before the summary and the arrow after it; as the mockup draws it since its turn 51 (51h cartridge).  Without one, no dot and the row as the reference has it. */
static void editions_dot(void)
{
    static OraclesHomeNav nav;
    for (int four_three = 0; four_three < 2; four_three++) {
        oracles_home_init(&nav);
        nav.layout = four_three ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        nav.android = four_three;
        nav.screen = ORACLES_SCREEN_GAME;
        OraclesHomeGame *g = &nav.games[ORACLES_HOME_GAME_AGES];
        game_1h(g);
        g->eu = ORACLES_ROM_ORIGINAL;
        OraclesUiGameTexts t;
        OraclesUiGameTones tones;
        OraclesUiGameLayout plain, marked;
        char state[ORACLES_HOME_STATE_LENGTH];
        oracles_ui_game_texts(&nav, &t, state, &tones);
        CHECK(t.european && !t.editions_dot);
        oracles_ui_layout_game(nav.layout, &t, &plain);
        CHECK(plain.editions_dot.w == 0.0f);
        const struct { int edition; OraclesRomState state; OraclesTone tone; } cases[3] = {
            { 0, ORACLES_ROM_UNRECOGNISED, ORACLES_TONE_ERROR }, { 1, ORACLES_ROM_REFUSED, ORACLES_TONE_ERROR }, { 2, ORACLES_ROM_UNRECOGNISED, ORACLES_TONE_ERROR } };
        for (int c = 0; c < 3; c++) {
            g->eu = ORACLES_ROM_ORIGINAL;
            g->editions[0].state = g->editions[1].state = ORACLES_ROM_NONE;
            if (cases[c].edition == 0) g->eu = cases[c].state;
            else g->editions[cases[c].edition - 1].state = cases[c].state;
            oracles_ui_game_texts(&nav, &t, state, &tones);
            CHECK(t.editions_dot && tones.editions_worst == cases[c].tone);
            CHECK(oracles_page_alert(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_ERROR);
            oracles_ui_layout_game(nav.layout, &t, &marked);
            const OraclesUiBox *d = &marked.editions_dot;
            if (c == 0) {   /* the European ROM refused */
                layout_box(four_three ? "51h cartridge 640x480" : "51h cartridge", "editions dot", d);
                editions_link(four_three ? "51h cartridge 640x480" : "51h cartridge", &marked, four_three);
            }
            const float middle = marked.editions_summary.y + marked.editions_summary.h * 0.5f;
            CHECK(d->w > 0.0f && d->w == d->h && d->y + d->h * 0.5f > middle - 0.5f && d->y + d->h * 0.5f < middle + 0.5f);
            CHECK(marked.rows[ORACLES_ROW_EDITIONS].y == plain.rows[ORACLES_ROW_EDITIONS].y && marked.rows[ORACLES_ROW_EDITIONS].h == plain.rows[ORACLES_ROW_EDITIONS].h);
            const float gap = four_three ? 20.0f : 14.0f;   /* the mockup's link gap */
            CHECK(d->x + d->w + gap > marked.editions_summary.x - 0.01f && d->x + d->w + gap < marked.editions_summary.x + 0.01f);
            /* The summary says "None" with the European ROM wrong: its right end held in 16:9, its left in 4:3. */
            if (four_three) CHECK(marked.editions_summary.x == plain.editions_summary.x + d->w + gap && d->x == plain.editions_summary.x);
            else CHECK(marked.editions_summary.x + marked.editions_summary.w == plain.editions_summary.x + plain.editions_summary.w
                       && marked.editions_arrow.x == plain.editions_arrow.x);
        }
    }
}

/* Cartridge's Editions row with every edition: the summary keeps whole names, an ellipsis after the last one kept; in
 * 16:9 the explanation beside it keeps two lines at most, in 4:3 the arrow stays in the row.  A summary that fits keeps
 * every name. */
static void editions_summary_cut(void)
{
    static OraclesHomeNav nav;
    for (int four_three = 0; four_three < 2; four_three++) {
        oracles_home_init(&nav);
        nav.layout = four_three ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        nav.screen = ORACLES_SCREEN_GAME;
        OraclesHomeGame *g = &nav.games[ORACLES_HOME_GAME_AGES];
        game_1h(g);
        g->eu = ORACLES_ROM_ORIGINAL;
        for (int e = 0; e < ORACLES_PAGE_EDITIONS - 1; e++) g->editions[e].state = ORACLES_ROM_ORIGINAL;
        OraclesUiGameTexts t;
        OraclesUiGameTones tones;
        OraclesUiGameLayout l;
        char state[ORACLES_HOME_STATE_LENGTH];
        oracles_ui_game_texts(&nav, &t, state, &tones);
        CHECK(!strcmp(t.editions_summary, "European, Japanese, Polish, Brazilian Portuguese, Simplified Chinese, Traditional Chinese, Korean"));
        oracles_ui_layout_game(nav.layout, &t, &l);
        const size_t length = strlen(t.editions_summary);
        CHECK(length > 3 && !strcmp(t.editions_summary + length - 3, "\xe2\x80\xa6"));
        CHECK(!strncmp(t.editions_summary, "European, Japanese, Polish, Brazilian Portuguese, Simplified Chinese, Traditional Chinese, Korean", length - 3));
        const char after = "European, Japanese, Polish, Brazilian Portuguese, Simplified Chinese, Traditional Chinese, Korean"[length - 3];
        CHECK(after == ',');
        CHECK(l.editions_summary.w > 0.0f && l.editions_arrow.x + l.editions_arrow.w <= l.rows[ORACLES_ROW_EDITIONS].x + l.rows[ORACLES_ROW_EDITIONS].w);
        if (!four_three) CHECK(l.editions_explanation.count >= 1 && l.editions_explanation.count <= 2 && l.editions_explanation.lines[0].x + l.editions_explanation.w < l.editions_summary.x);
        /* Two names fit: kept whole, without an ellipsis. */
        for (int e = 1; e < ORACLES_PAGE_EDITIONS - 1; e++) g->editions[e].state = ORACLES_ROM_NONE;
        oracles_ui_game_texts(&nav, &t, state, &tones);
        oracles_ui_layout_game(nav.layout, &t, &l);
        CHECK(!strcmp(t.editions_summary, "European, Japanese"));
    }
}

/* The alert icon beside Cartridge and beside a fan game in the list: the worst tone of the status lines its page shows,
 * the one the page writes (oracles_page_alert).  Orange: an Oracle's unrecognised ROM (Faithful only), an image of
 * Oracles Combined under it; a fan game's base ROM that is not its Oracle's original, its patched image not recognised,
 * Oracles Combined's recognised on a patch of release 1.5, an older release.  Red: a refused ROM, patch or image, a file that
 * is not the European ROM Oracles Combined needs, and with the Editions row an edition refused or not the game's.
 * None: every line fine, a file only missing, the editions of an Oracle without its original ROM (no Editions row), the
 * status an import leaves. */
static OraclesHomeAlert alert_of(OraclesHomeNav *nav, int game)
{
    const OraclesHomeAlert alert = oracles_page_alert(nav, game);
    /* The same as the page's lines, as the page shows them for that game. */
    OraclesHomeItem items[ORACLES_HOME_MAX_ITEMS];
    nav->screen = ORACLES_SCREEN_HOME;
    if (game == ORACLES_HOME_GAME_AGES || game == ORACLES_HOME_GAME_SEASONS) {
        nav->entry = game == ORACLES_HOME_GAME_AGES ? ORACLES_HOME_AGES : ORACLES_HOME_SEASONS;
        CHECK(oracles_home_items(nav, items) >= 2 && items[1].id == ORACLES_HOME_ITEM_GAME && items[1].alert == alert && items[0].alert == ORACLES_HOME_ALERT_NONE);
    } else {
        nav->entry = ORACLES_HOME_FAN;
        nav->fan_pick = ORACLES_HOME_HERO_FAN;
        const unsigned count = oracles_home_items(nav, items);
        int found = 0;
        for (unsigned i = 0; i < count; i++)
            if (items[i].id == oracles_home_fan_game(game)->item) { found = 1; CHECK(items[i].alert == alert); }
            else if (items[i].id == ORACLES_HOME_ITEM_EXIT) CHECK(items[i].alert == ORACLES_HOME_ALERT_NONE);
        CHECK(found);
        nav->fan_pick = oracles_home_fan_game(game)->hero;
        CHECK(oracles_home_items(nav, items) >= 2 && items[1].alert == alert);
    }
    for (unsigned i = 2; i < oracles_home_items(nav, items); i++) CHECK(items[i].alert == ORACLES_HOME_ALERT_NONE);
    /* The worst dot Cartridge draws, its Editions row's among them. */
    nav->screen = ORACLES_SCREEN_GAME;
    nav->editions = 0;
    OraclesUiGameTexts t;
    OraclesUiGameTones tones;
    char state[ORACLES_HOME_STATE_LENGTH];
    oracles_ui_game_texts(nav, &t, state, &tones);
    OraclesTone shown[6];
    unsigned n = 0;
    if (t.joined) { shown[n++] = tones.joined[0]; shown[n++] = tones.joined[1]; }
    else shown[n++] = tones.rom;
    if (t.patched) { shown[n++] = tones.patch; shown[n++] = tones.image; }
    if (t.european && t.editions_dot) shown[n++] = tones.editions_worst;
    CHECK(t.editions_dot == (t.european && (tones.editions_worst == ORACLES_TONE_WARN || tones.editions_worst == ORACLES_TONE_ERROR)));
    CHECK(oracles_page_alert_tone(alert) == oracles_page_worst_tone(shown, n)
          || (alert == ORACLES_HOME_ALERT_NONE && oracles_page_worst_tone(shown, n) == ORACLES_TONE_NONE));
    nav->screen = ORACLES_SCREEN_HOME;
    return alert;
}

static void alert_icon(void)
{
    static OraclesHomeNav nav;
    oracles_home_init(&nav);
    OraclesHomeGame *ages = &nav.games[ORACLES_HOME_GAME_AGES], *seasons = &nav.games[ORACLES_HOME_GAME_SEASONS];
    /* An Oracle's ROM. */
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_NONE);   /* none chosen */
    ages->rom = ORACLES_ROM_ORIGINAL;
    ages->usable = 1;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_NONE);
    ages->rom = ORACLES_ROM_UNRECOGNISED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_WARN);
    ages->combined = 1;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_WARN);
    ages->combined = 0;
    /* Its editions do not show without the original ROM. */
    ages->eu = ORACLES_ROM_UNRECOGNISED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_WARN);
    ages->rom = ORACLES_ROM_REFUSED;
    ages->usable = 0;
    snprintf(ages->rom_reason, sizeof ages->rom_reason, "the header says Oracle of Seasons, not Oracle of Ages");
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_ERROR);
    /* With the original ROM, the Editions row's three: red when one is refused or not the game's, as the page's lines. */
    ages->rom = ORACLES_ROM_ORIGINAL;
    ages->usable = 1;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_ERROR);
    ages->eu = ORACLES_ROM_REFUSED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_ERROR);
    ages->eu = ORACLES_ROM_ORIGINAL;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_NONE);
    for (int e = 0; e < 2; e++) {
        ages->editions[e].state = ORACLES_ROM_UNRECOGNISED;
        CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_ERROR);
        ages->editions[e].state = ORACLES_ROM_REFUSED;
        CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_ERROR);
        ages->editions[e].state = ORACLES_ROM_ORIGINAL;
        CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_NONE);
    }
    char text[ORACLES_HOME_TEXT_LENGTH];
    OraclesTone tone;
    nav.entry = ORACLES_HOME_AGES;
    ages->editions[1].state = ORACLES_ROM_UNRECOGNISED;
    oracles_page_edition_status(&nav, 2, text, sizeof text, &tone);
    CHECK(tone == ORACLES_TONE_ERROR && oracles_page_alert(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_ERROR);
    ages->editions[1].state = ORACLES_ROM_ORIGINAL;
    /* The status an import leaves is not the cartridge's. */
    nav.save_flow.state = ORACLES_SAVE_FLOW_REFUSED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_NONE);
    nav.save_flow.state = ORACLES_SAVE_FLOW_NONE;
    /* Seasons' own, whatever Ages has. */
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_SEASONS) == ORACLES_HOME_ALERT_NONE);
    seasons->rom = ORACLES_ROM_ORIGINAL;
    seasons->eu = ORACLES_ROM_UNRECOGNISED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_SEASONS) == ORACLES_HOME_ALERT_ERROR && alert_of(&nav, ORACLES_HOME_GAME_AGES) == ORACLES_HOME_ALERT_NONE);

    /* A fan game made on its Oracle's ROM: its base ROM, its patch, its image. */
    OraclesHomeGame *moon = &nav.games[ORACLES_HOME_GAME_MOONRISE];
    moon->fan = oracles_home_fan_game(ORACLES_HOME_GAME_MOONRISE);
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_MOONRISE) == ORACLES_HOME_ALERT_NONE);   /* both files missing */
    moon->rom = ORACLES_ROM_ORIGINAL;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_MOONRISE) == ORACLES_HOME_ALERT_NONE);   /* its patch missing */
    moon->rom = ORACLES_ROM_UNRECOGNISED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_MOONRISE) == ORACLES_HOME_ALERT_WARN);
    moon->rom = ORACLES_ROM_REFUSED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_MOONRISE) == ORACLES_HOME_ALERT_ERROR);
    moon->rom = ORACLES_ROM_ORIGINAL;
    moon->patch = ORACLES_ROM_REFUSED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_MOONRISE) == ORACLES_HOME_ALERT_ERROR);
    moon->patch = ORACLES_ROM_ORIGINAL;
    moon->image = ORACLES_ROM_ORIGINAL;
    moon->usable = 1;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_MOONRISE) == ORACLES_HOME_ALERT_NONE);
    moon->image = ORACLES_ROM_UNRECOGNISED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_MOONRISE) == ORACLES_HOME_ALERT_WARN);
    moon->image = ORACLES_ROM_REFUSED;
    moon->usable = 0;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_MOONRISE) == ORACLES_HOME_ALERT_ERROR);
    /* Its Oracle's editions are not on its page. */
    moon->image = ORACLES_ROM_ORIGINAL;
    moon->usable = 1;
    moon->eu = ORACLES_ROM_UNRECOGNISED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_MOONRISE) == ORACLES_HOME_ALERT_NONE);

    /* Oracles Combined: its two European ROMs, its patch, its image. */
    OraclesHomeGame *comb = &nav.games[ORACLES_HOME_GAME_COMBINED];
    comb->fan = oracles_home_fan_game(ORACLES_HOME_GAME_COMBINED);
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_COMBINED) == ORACLES_HOME_ALERT_NONE);
    comb->joined[1].state = ORACLES_ROM_UNRECOGNISED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_COMBINED) == ORACLES_HOME_ALERT_ERROR);
    comb->joined[1].state = ORACLES_ROM_REFUSED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_COMBINED) == ORACLES_HOME_ALERT_ERROR);
    comb->joined[0].state = comb->joined[1].state = ORACLES_ROM_ORIGINAL;
    comb->rom = ORACLES_ROM_ORIGINAL;
    comb->patch = ORACLES_ROM_ORIGINAL;
    comb->image = ORACLES_ROM_ORIGINAL;
    comb->image_language = "French";
    comb->usable = 1;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_COMBINED) == ORACLES_HOME_ALERT_NONE);
    comb->image_older = "1.5";
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_COMBINED) == ORACLES_HOME_ALERT_WARN);
    oracles_page_image_status(comb, text, sizeof text, &tone);
    CHECK(tone == ORACLES_TONE_WARN);
    comb->image_older = NULL;
    comb->image = ORACLES_ROM_UNRECOGNISED;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_COMBINED) == ORACLES_HOME_ALERT_WARN);
    comb->image = ORACLES_ROM_ORIGINAL;
    comb->image_older = "1.5";
    comb->patch = ORACLES_ROM_REFUSED;
    comb->image = ORACLES_ROM_NONE;
    comb->usable = 0;
    CHECK(alert_of(&nav, ORACLES_HOME_GAME_COMBINED) == ORACLES_HOME_ALERT_ERROR);

    /* Beside Cartridge, Oracles Combined's language, its image's, when it is not English: an older release's too. */
    comb->patch = ORACLES_ROM_ORIGINAL;
    comb->image = ORACLES_ROM_UNRECOGNISED;
    comb->usable = 1;
    OraclesHomeItem items[ORACLES_HOME_MAX_ITEMS];
    nav.entry = ORACLES_HOME_FAN;
    nav.fan_pick = ORACLES_HOME_HERO_COMBINED;
    oracles_home_items(&nav, items);
    CHECK(items[1].note && !strcmp(items[1].note, "Fran\xc3\xa7" "ais") && items[1].alert == ORACLES_HOME_ALERT_WARN);
    comb->image = ORACLES_ROM_ORIGINAL;
    oracles_home_items(&nav, items);
    CHECK(items[1].note && !strcmp(items[1].note, "Fran\xc3\xa7" "ais") && items[1].alert == ORACLES_HOME_ALERT_WARN);   /* release 1.5's */
    comb->image_older = NULL;
    oracles_home_items(&nav, items);
    CHECK(items[1].note && !strcmp(items[1].note, "Fran\xc3\xa7" "ais") && items[1].alert == ORACLES_HOME_ALERT_NONE);
    comb->image_language = "English";
    oracles_home_items(&nav, items);
    CHECK(items[1].note == NULL);
    comb->image_language = "German";
    comb->image = ORACLES_ROM_REFUSED;
    oracles_home_items(&nav, items);
    CHECK(items[1].note == NULL && items[1].alert == ORACLES_HOME_ALERT_ERROR);
    /* Another fan game's language is its Language row's, off in the product. */
    nav.fan_pick = ORACLES_HOME_HERO_MOONRISE;
    moon->image_language = "French";
    oracles_home_items(&nav, items);
    CHECK(items[1].note == NULL);
    /* The pause menu has none. */
    nav.screen = ORACLES_SCREEN_PAUSE;
    const unsigned count = oracles_home_items(&nav, items);
    for (unsigned i = 0; i < count; i++) CHECK(items[i].alert == ORACLES_HOME_ALERT_NONE);
    /* Its colour, the page's dot of its tone: orange, red. */
    CHECK(oracles_page_alert_tone(ORACLES_HOME_ALERT_WARN) == ORACLES_TONE_WARN && oracles_page_tone_rgb(ORACLES_TONE_WARN) == 0xebbd57u);
    CHECK(oracles_page_alert_tone(ORACLES_HOME_ALERT_ERROR) == ORACLES_TONE_ERROR && oracles_page_tone_rgb(ORACLES_TONE_ERROR) == 0xf97770u);
    CHECK(oracles_page_alert_tone(ORACLES_HOME_ALERT_NONE) == ORACLES_TONE_NONE);
}

/* Advance Shop (turn 50, step 5): its row against the reference, under Language for Ages, after Save for Oracles
 * Combined, On highlighted, in 16:9 (50n, 50n combined) and at 640x480 (50n 640x480, 50n combined 640x480). */
static void shop_row(const char *frame, const OraclesUiGameLayout *l, int four_three, int on_name)
{
    void (*line)(const char *, const char *, const OraclesUiLine *) = four_three ? layout_line : layout_text;
    line(frame, "Advance Shop label", &l->label_advance_shop);
    layout_box(frame, "shop row", &l->rows[ORACLES_ROW_ADVANCE_SHOP]);
    CHECK(l->advance_shop_explanation.count == 1u);
    line(frame, "shop expl", &l->advance_shop_explanation.lines[0]);
    if (four_three) {
        layout_near(frame, "shop expl box", "y", l->advance_shop_explanation.lines[0].y);
        layout_near(frame, "shop expl box", "h", l->advance_shop_explanation.lines[0].h);
    }
    layout_box(frame, "shop off", &l->advance_shop[0].box);
    layout_box(frame, "shop on", &l->advance_shop[1].box);
    line(frame, "shop off name", &l->advance_shop[0].name);
    if (on_name) line(frame, "shop on name", &l->advance_shop[1].name);
    layout_box(frame, "Play row", &l->rows[ORACLES_ROW_PLAY]);
    line(frame, "Play", &l->play);
}

/* The row's place and its keys: the Oracles on their original ROM and Oracles Combined on its recognized image have it,
 * the other fan games, an unrecognised ROM and Cartridge › Editions not; left, right and OK switch it, a click on a
 * choice takes it, each change for the host to store; at 640x480 the page scrolls to keep it in sight, and back up to
 * ROM. */
static void advance_shop_page(void)
{
    for (int four_three = 0; four_three < 2; four_three++) {
        const OraclesUiLayout layout = four_three ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        char frame[40];
        OraclesHomeNav nav;
        oracles_home_init(&nav);
        game_1h(&nav.games[0]);
        nav.screen = ORACLES_SCREEN_GAME;
        nav.layout = layout;
        OraclesHomeGame *g = &nav.games[0];
        eu_recognized(g, 0);
        g->advance_shop = 1;
        nav.row = ORACLES_ROW_ADVANCE_SHOP;
        char state[ORACLES_HOME_STATE_LENGTH];
        OraclesUiGameTexts t;
        OraclesUiGameLayout l;
        texts_of(&nav, &t, state);
        CHECK(t.advance_shop_row && t.advance_shop && !strcmp(t.advance_shop_explanation, "On: opens the shop the game keeps for the Game Boy Advance."));
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "50n%s", four_three ? " 640x480" : "");
        shop_row(frame, &l, four_three, 1);
        language_row(frame, &t, &l, four_three);
        if (!four_three) layout_box(frame, "panel", &l.panel);
        /* 4:3: taller than its room, the rows scroll as little as brings Advance Shop in sight, Play under the fade. */
        CHECK(!four_three ? l.scroll_max == 0.0f : l.scroll_max > 0.0f && l.rows[ORACLES_ROW_PLAY].y + l.rows[ORACLES_ROW_PLAY].h > l.rows_room.y + l.rows_room.h);
        nav.row = ORACLES_ROW_LANGUAGE;
        CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_ROW_ADVANCE_SHOP);
        texts_of(&nav, &t, state);
        oracles_ui_layout_game(layout, &t, &l);
        CHECK(nav.game_scroll == l.scroll && (!four_three || (l.scroll > 0.0f && l.scroll < l.scroll_max)));
        CHECK(l.rows[ORACLES_ROW_ADVANCE_SHOP].y + l.rows[ORACLES_ROW_ADVANCE_SHOP].h - l.scroll <= l.rows_room.y + l.rows_room.h - (four_three ? 40.0f : 0.0f)
              || !four_three);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_ROW_PLAY && nav.game_scroll == l.scroll_max);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_ROW_ROM && nav.game_scroll == 0.0f);
        /* The keys: either way, or OK, to the other; a click on a choice takes it; on it again, nothing to store. */
        nav.row = ORACLES_ROW_ADVANCE_SHOP;
        CHECK(oracles_home_act(&nav, ORACLES_HOME_LEFT) == ORACLES_HOME_STORE && !g->advance_shop);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && g->advance_shop);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_OK) == ORACLES_HOME_STORE && !g->advance_shop);
        CHECK(oracles_page_click(&nav, ORACLES_ROW_ADVANCE_SHOP, 1) == ORACLES_HOME_STORE && g->advance_shop);
        CHECK(oracles_page_click(&nav, ORACLES_ROW_ADVANCE_SHOP, 1) == ORACLES_HOME_STAY && g->advance_shop);
        CHECK(oracles_page_click(&nav, ORACLES_ROW_ADVANCE_SHOP, -1) == ORACLES_HOME_STAY && g->advance_shop);
        /* Not in Cartridge › Editions, nor on an unrecognised ROM, nor without a ROM. */
        nav.editions = 1;
        texts_of(&nav, &t, state);
        CHECK(!t.advance_shop_row);
        nav.editions = 0;
        g->rom = ORACLES_ROM_UNRECOGNISED;
        CHECK(!oracles_page_advance_shop_shown(g));
        g->rom = ORACLES_ROM_NONE;
        CHECK(!oracles_page_advance_shop_shown(g));
        g->rom = ORACLES_ROM_ORIGINAL;
        g->refuses = ORACLES_HOME_REFUSES_ADVANCE_SHOP;
        CHECK(!oracles_page_advance_shop_shown(g));

        /* Oracles Combined on its recognized image, an older release's too: the row after Save, Off; not on another image. */
        oracles_home_init(&nav);
        nav.layout = layout;
        OraclesHomeGame *c = game_combined(&nav, "Oracles Combined v1.6 EN.bps", NULL);
        nav.row = ORACLES_ROW_SAVE;
        CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_ROW_ADVANCE_SHOP);
        texts_of(&nav, &t, state);
        CHECK(t.advance_shop_row && !t.advance_shop && !t.european && !t.languages);
        oracles_ui_layout_game(layout, &t, &l);
        snprintf(frame, sizeof frame, "50n combined%s", four_three ? " 640x480" : "");
        shop_row(frame, &l, four_three, 0);
        layout_box(frame, "Save row", &l.rows[ORACLES_ROW_SAVE]);
        if (!four_three) layout_box(frame, "panel", &l.panel);
        CHECK(oracles_home_act(&nav, ORACLES_HOME_RIGHT) == ORACLES_HOME_STORE && c->advance_shop);
        c->image_older = "1.5";
        CHECK(oracles_page_advance_shop_shown(c));   /* an older release's image, recognised, as 1.6's */
        c->image_older = NULL;
        c->image = ORACLES_ROM_UNRECOGNISED;
        CHECK(!oracles_page_advance_shop_shown(c));

        /* The other fan games: never, their profiles refusing it. */
        oracles_home_init(&nav);
        game_1k(&nav);
        fan_profiles(&nav);
        OraclesHomeGame *m = &nav.games[ORACLES_HOME_GAME_MOONRISE];
        CHECK(!oracles_page_advance_shop_shown(m));
        m->refuses = 0;
        CHECK(!oracles_page_advance_shop_shown(m));   /* a fan game made on one ROM has no Advance Shop whatever it is told */
        nav.row = ORACLES_ROW_SAVE;
        CHECK(oracles_home_act(&nav, ORACLES_HOME_DOWN) == ORACLES_HOME_STAY && nav.row == ORACLES_ROW_PLAY);
    }
}

int main(int argc, char **argv)
{
    if (argc < 2 || !layout_reference_load(argv[1])) { fprintf(stderr, "usage: oracles-test-launcher-page launcher_layout_reference.json\n"); return 2; }
    if (!oracles_ui_fonts_load()) { fprintf(stderr, "FAIL the embedded fonts do not load\n"); return 1; }
    layout_1h();
    layout_1i_1j();
    layout_1k_1l();
    layout_fan_page(&temple_frames);
    layout_fan_page(&kinomi_frames);
    combined_page();
    layout_combined();
    combined_older();
    alert_icon();
    editions_dot();
    editions_summary_cut();
    credit_4_3();
    navigation();
    layout_turn_14();
    layout_turn_15();
    layout_turn_48();
    layout_brazilian();
    frames_54();
    frames_55();
    frames_56();
    frames_57();
    chinese_and_korean_sources();
    layout_turn_16();
    languages_navigation();
    kept_row();
    display_2a_2b();
    display_9a_9b_9c();
    display_2q();
    display_2m();
    long_paths();
    android_folders();
    display_navigation();
    display_sound();
    display_music();
    layout_10d();
    layout_10e();
    display_4_3();
    one_size();
    fill_one_size();
    display_quality();
    display_quality_navigation();
    display_scaling();
    display_hud();
    display_floating();
    display_panels_rows();
    display_margin();
    display_camera();
    far_fitted_sizes();
    display_far_fitted();
    advanced_rows_stay();
    advance_shop_page();
    if (layout_failures()) { fprintf(stderr, "%d failure(s)\n", layout_failures()); return 1; }
    printf("launcher pages: Cartridge and Display match the layout reference within %.1f px in both layouts, and their rows and options behave as expected\n",
           (double)LAYOUT_TOLERANCE);
    return 0;
}
