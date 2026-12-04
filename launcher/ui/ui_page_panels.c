/* Display › Panels (ui_page_nav.h): Floating's panels, their rows, notes and summary, and the look both previews give
 * them (ui_page_text.h). */
#include "ui_page_nav.h"
#include "ui_page_text.h"

#include "floating.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char *const layout_choices[2] = { "ABXY", "BAYX" };
static const char *const opacity_choices[3] = { "60%", "80%", "100%" };
static const char *const size_choices[3] = { "Normal", "Medium", "Small" };
static const char *const corner_choices[2] = { "Bottom left", "Bottom right" };
static const int opacities[3] = { 60, 80, 100 };

const char *const *oracles_display_panels_row_choices(unsigned row, unsigned *count)
{
    switch (row) {
        case ORACLES_DISPLAY_PANEL_LAYOUT: *count = 2u; return layout_choices;
        case ORACLES_DISPLAY_PANEL_OPACITY: *count = 3u; return opacity_choices;
        case ORACLES_DISPLAY_PANEL_SIZE: *count = 3u; return size_choices;
        case ORACLES_DISPLAY_PANEL_CORNER: *count = 2u; return corner_choices;
        default: *count = 2u; return oracles_display_panels_choices;
    }
}

int oracles_display_panels_opacity(int choice) { return opacities[choice >= 0 && choice < 3 ? choice : 1]; }

int oracles_display_panels_opacity_choice(int percent) { return percent == 60 ? 0 : percent == 100 ? 2 : 1; }

/* Medium between Normal and Small on the row, after Small in the settings, whose values it keeps. */
int oracles_display_panels_size(int choice) { return choice == 1 ? (int)ORACLES_FLOATING_MEDIUM : choice == 2 ? (int)ORACLES_FLOATING_SMALL : (int)ORACLES_FLOATING_NORMAL; }

int oracles_display_panels_size_choice(int size) { return size == (int)ORACLES_FLOATING_MEDIUM ? 1 : size == (int)ORACLES_FLOATING_SMALL ? 2 : 0; }

int oracles_display_panels_touch(const OraclesHomeNav *nav) { return nav->android && nav->device == ORACLES_INPUT_POINTER; }

int oracles_display_panels_choice(const OraclesHomeNav *nav, unsigned row)
{
    const OraclesHomeDisplay *d = &nav->display;
    switch (row) {
        case ORACLES_DISPLAY_PANEL_LAYOUT: return d->hud_layout ? 0 : 1;
        case ORACLES_DISPLAY_PANEL_OPACITY: return oracles_display_panels_opacity_choice(d->hud_opacity);
        case ORACLES_DISPLAY_PANEL_SIZE: return oracles_display_panels_size_choice(d->hud_size);
        case ORACLES_DISPLAY_PANEL_CORNER: return d->hud_corner != 0 && !oracles_display_panels_touch(nav);
        default: return d->hud_panel != 0;
    }
}

/* The near view draws them at half scale already; elsewhere the picture at 2x or more takes Small, at 2.5x or more Medium,
 * which draws as Small where its whole pixels are Small's (oracles_floating_quarters). */
static int below_twice(const OraclesHomeNav *nav) { return oracles_display_filter_scale(nav) < 2.0f; }
static int below_medium(const OraclesHomeNav *nav) { return oracles_display_filter_scale(nav) < 2.5f; }

unsigned oracles_display_panels_quarters(const OraclesHomeNav *nav)
{
    if (nav->display.view == 0) return 2u;
    return oracles_floating_quarters(0, (unsigned)nav->display.hud_size, oracles_display_filter_scale(nav));
}

int oracles_display_panels_row_live(const OraclesHomeNav *nav, unsigned row)
{
    return oracles_display_hud_applies(nav) && !(row == ORACLES_DISPLAY_PANEL_CORNER && oracles_display_panels_touch(nav));
}

const char *oracles_display_panels_explanation(unsigned row, int four_three)
{
    switch (row) {
        case ORACLES_DISPLAY_PANELS: return "Color, layout, opacity, size and corner.";
        case ORACLES_DISPLAY_PANEL_COLOR:
            return four_three ? "Bar color: the bar's own color. Neutral: light gray." : "Bar color: the bar's own color, with an edge. Neutral: light gray, no edge.";
        case ORACLES_DISPLAY_PANEL_LAYOUT: return "Where your controller has A, B, X and Y. Keyboard block unchanged.";
        case ORACLES_DISPLAY_PANEL_OPACITY: return four_three ? "How much of the world shows through." : "How much of the world shows through the panels.";
        case ORACLES_DISPLAY_PANEL_SIZE:
            return four_three ? "Medium: three-quarter size. Small: half, as in Near." : "Medium: three-quarter size. Small: half size, as Near draws them.";
        case ORACLES_DISPLAY_PANEL_CORNER: return four_three ? "Where B, A and the hotkeys sit." : "Where B, A and the item hotkeys sit.";
        default: return "";
    }
}

const char *oracles_display_panels_note(const OraclesHomeNav *nav, unsigned row)
{
    if (!oracles_display_hud_applies(nav)) return "Enhanced only.";
    if (row == ORACLES_DISPLAY_PANEL_CORNER && oracles_display_panels_touch(nav)) return "Touch controls take the right side.";
    if (row == ORACLES_DISPLAY_PANEL_SIZE && nav->display.view == 0) return "Near already draws them small.";
    if (row == ORACLES_DISPLAY_PANEL_SIZE && nav->display.hud_size == (int)ORACLES_FLOATING_MEDIUM && below_medium(nav)) return "Under 2.5\xc3\x97, the panels keep their size.";
    if (row == ORACLES_DISPLAY_PANEL_SIZE && nav->display.hud_size == (int)ORACLES_FLOATING_MEDIUM && oracles_display_panels_quarters(nav) == 2u) {
        /* Three quarters of the picture's scale rounds to Small's whole pixels there: the scale, two decimals at most. */
        static char matches[48];
        char scale[16];
        snprintf(scale, sizeof scale, "%.2f", (double)oracles_display_filter_scale(nav));
        for (size_t n = strlen(scale); n && (scale[n - 1] == '0' || scale[n - 1] == '.'); n--) {
            const int point = scale[n - 1] == '.';
            scale[n - 1] = 0;
            if (point) break;
        }
        snprintf(matches, sizeof matches, "At %s\xc3\x97, Medium matches Small.", scale);
        return matches;
    }
    if (row == ORACLES_DISPLAY_PANEL_SIZE && nav->display.hud_size == (int)ORACLES_FLOATING_SMALL && below_twice(nav)) return "Under 2\xc3\x97, the panels keep their size.";
    return "";
}

void oracles_display_panels_summary(const OraclesHomeNav *nav, char *out, size_t capacity)
{
    const OraclesHomeDisplay *d = &nav->display;
    const int opacity = oracles_display_panels_opacity_choice(d->hud_opacity), size = oracles_display_panels_size_choice(d->hud_size);
    snprintf(out, capacity, "%s \xc2\xb7 %s%s%s%s%s%s", oracles_display_panels_choices[d->hud_panel != 0], d->hud_layout ? "ABXY" : "BAYX", opacity == 1 ? "" : " \xc2\xb7 ",
             opacity == 1 ? "" : opacity_choices[opacity], size ? " \xc2\xb7 " : "", size ? size_choices[size] : "",
             d->hud_corner && !oracles_display_panels_touch(nav) ? " \xc2\xb7 Right" : "");
}

/* A key's name on a badge: itself when one or two characters long, else its words' initials, two at most ("Left Shift":
 * "LS"), in capitals. */
static void badge_name(const char *key, char out[3])
{
    out[0] = out[1] = out[2] = 0;
    if (!key || !key[0]) return;
    if (strlen(key) <= 2u) {
        for (int i = 0; key[i]; i++) out[i] = (char)toupper((unsigned char)key[i]);
        return;
    }
    int n = 0;
    for (const char *c = key; *c && n < 2; c++)
        if (c == key || c[-1] == ' ') out[n++] = (char)toupper((unsigned char)*c);
}

void oracles_display_floating_look(const OraclesHomeNav *nav, OraclesDisplayTextPreview *out)
{
    const OraclesHomeDisplay *d = &nav->display;
    out->neutral = d->hud_panel != 0;
    out->abxy = d->hud_layout != 0;
    out->opacity = (unsigned)oracles_display_panels_opacity(oracles_display_panels_opacity_choice(d->hud_opacity));
    out->quarters = oracles_display_panels_quarters(nav);
    /* Medium and Small at the screen's whole pixels, as the game draws them; Near's at half. */
    const float scale = oracles_display_filter_scale(nav);
    out->panels_pixel = nav->display.view != 0 && out->quarters < 4u && scale > 0.0f ? (double)oracles_floating_screen_unit(scale, out->quarters) / (double)scale : 0.0;
    out->right = d->hud_corner != 0 && !oracles_display_panels_touch(nav);
    out->keyboard = nav->device == ORACLES_INPUT_KEYBOARD;
    /* X, Y, LB, RB, B, A: the pad's buttons, or the keys bound to them. */
    static const char *const pad[6] = { "X", "Y", "LB", "RB", "B", "A" };
    for (int i = 0; i < 6; i++) {
        if (!out->keyboard) { snprintf(out->badges[i], sizeof out->badges[i], "%s", pad[i]); continue; }
        const char *key = i < 4 ? nav->controls.hotkey_keys[i] : nav->controls.keys[i == 4 ? 5 : 4];
        badge_name(key, out->badges[i]);
    }
}
