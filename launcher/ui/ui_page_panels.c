/* Display › Panels (ui_page_nav.h): Floating's panels, their rows, notes and summary, and the look both previews give
 * them (ui_page_text.h). */
#include "ui_page_nav.h"
#include "ui_page_text.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char *const layout_choices[2] = { "ABXY", "BAYX" };
static const char *const opacity_choices[3] = { "60%", "80%", "100%" };
static const char *const size_choices[2] = { "Normal", "Small" };
static const char *const corner_choices[2] = { "Bottom left", "Bottom right" };
static const int opacities[3] = { 60, 80, 100 };

const char *const *oracles_display_panels_row_choices(unsigned row, unsigned *count)
{
    switch (row) {
        case ORACLES_DISPLAY_PANEL_LAYOUT: *count = 2u; return layout_choices;
        case ORACLES_DISPLAY_PANEL_OPACITY: *count = 3u; return opacity_choices;
        case ORACLES_DISPLAY_PANEL_SIZE: *count = 2u; return size_choices;
        case ORACLES_DISPLAY_PANEL_CORNER: *count = 2u; return corner_choices;
        default: *count = 2u; return oracles_display_panels_choices;
    }
}

int oracles_display_panels_opacity(int choice) { return opacities[choice >= 0 && choice < 3 ? choice : 1]; }

int oracles_display_panels_opacity_choice(int percent) { return percent == 60 ? 0 : percent == 100 ? 2 : 1; }

int oracles_display_panels_touch(const OraclesHomeNav *nav) { return nav->android && nav->device == ORACLES_INPUT_POINTER; }

int oracles_display_panels_choice(const OraclesHomeNav *nav, unsigned row)
{
    const OraclesHomeDisplay *d = &nav->display;
    switch (row) {
        case ORACLES_DISPLAY_PANEL_LAYOUT: return d->hud_layout ? 0 : 1;
        case ORACLES_DISPLAY_PANEL_OPACITY: return oracles_display_panels_opacity_choice(d->hud_opacity);
        case ORACLES_DISPLAY_PANEL_SIZE: return d->hud_size != 0;
        case ORACLES_DISPLAY_PANEL_CORNER: return d->hud_corner != 0 && !oracles_display_panels_touch(nav);
        default: return d->hud_panel != 0;
    }
}

/* The near view draws them at half scale already; elsewhere the picture at 2x or more takes it. */
static int below_twice(const OraclesHomeNav *nav) { return oracles_display_filter_scale(nav) < 2.0f; }

int oracles_display_panels_half(const OraclesHomeNav *nav)
{
    return nav->display.view == 0 || (nav->display.hud_size && !below_twice(nav));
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
        case ORACLES_DISPLAY_PANEL_SIZE: return four_three ? "Small: half size, as in Near." : "Small: the panels at half size, as Near draws them.";
        case ORACLES_DISPLAY_PANEL_CORNER: return four_three ? "Where B, A and the hotkeys sit." : "Where B, A and the item hotkeys sit.";
        default: return "";
    }
}

const char *oracles_display_panels_note(const OraclesHomeNav *nav, unsigned row)
{
    if (!oracles_display_hud_applies(nav)) return "Enhanced only.";
    if (row == ORACLES_DISPLAY_PANEL_CORNER && oracles_display_panels_touch(nav)) return "Touch controls take the right side.";
    if (row == ORACLES_DISPLAY_PANEL_SIZE && nav->display.view == 0) return "Near already draws them small.";
    if (row == ORACLES_DISPLAY_PANEL_SIZE && below_twice(nav)) return "Under 2\xc3\x97, the panels keep their size.";
    return "";
}

void oracles_display_panels_summary(const OraclesHomeNav *nav, char *out, size_t capacity)
{
    const OraclesHomeDisplay *d = &nav->display;
    const int opacity = oracles_display_panels_opacity_choice(d->hud_opacity);
    snprintf(out, capacity, "%s \xc2\xb7 %s%s%s%s%s", oracles_display_panels_choices[d->hud_panel != 0], d->hud_layout ? "ABXY" : "BAYX", opacity == 1 ? "" : " \xc2\xb7 ",
             opacity == 1 ? "" : opacity_choices[opacity], d->hud_size ? " \xc2\xb7 Small" : "",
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
    out->half = oracles_display_panels_half(nav);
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
