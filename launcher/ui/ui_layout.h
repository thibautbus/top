/* The launcher's two layouts, without SDL (the mockup's turn 10): the 16:9 one, drawn in a 1920x1080
 * scene, and the 4:3 one, drawn in a 1440x1080 scene sized for a 640x480 handheld (its smallest text 27 px, its
 * targets 90 px tall).  An output takes the one its shape is nearer to, by the ratio of the two shapes (the 4:3
 * layout for a portrait window too), unless the settings' aspect= names one; it is chosen again at each frame, so
 * that a window resized across the middle changes layout.  Each screen is drawn in its layout's scene, scaled by
 * min(w / scene width, h / 1080) and centred (ui_draw.h). */
#ifndef ORACLES_UI_LAYOUT_H
#define ORACLES_UI_LAYOUT_H

typedef enum OraclesUiLayout {
    ORACLES_UI_LAYOUT_16_9,
    ORACLES_UI_LAYOUT_4_3
} OraclesUiLayout;

#define ORACLES_UI_SCENE_HEIGHT 1080.0f

/* The layout of an output of `width` x `height` pixels under `aspect`, the settings' aspect= (an OraclesAspect: 0
 * auto, 1 16:9, 2 4:3). */
OraclesUiLayout oracles_ui_layout_choose(int width, int height, int aspect);
/* The width of the layout's scene: 1920 or 1440. */
float oracles_ui_scene_width(OraclesUiLayout layout);
/* Where the motifs' 1920x1080 scene sits in the layout's, x: 0 in 16:9; in 4:3, 800 to the left, the ring left of
 * the menu instead of behind it. */
float oracles_ui_motif_x(OraclesUiLayout layout);
/* Whether the pause menu in a window `width` pixels wide keeps only the session's own entries: under 960 in 16:9,
 * never in 4:3, whose scene is sized for 640x480 already. */
int oracles_ui_layout_narrow(OraclesUiLayout layout, int width);
#define ORACLES_UI_NARROW_MIN_SCALE 0.5f   /* the reduced menu's smallest scale: 27 px labels, a menu 360 px wide */
/* What of the scene the reduced menu needs to show its title, its menu and its help apart: 480x432's at its smallest
 * scale (frame 7i). */
#define ORACLES_UI_NARROW_VIEW_W 960.0f
#define ORACLES_UI_NARROW_VIEW_H 864.0f
/* The pause's smallest scale over a game window of `width` x `height` (its band's height): for the reduced menu
 * (`narrow`), ORACLES_UI_NARROW_MIN_SCALE, lowered in a window smaller than 480x432 (Faithful and Near at 2x) to the
 * scale at which it shows that view, so that nothing meets; 0 (the scene's own fit) otherwise. */
float oracles_ui_layout_pause_min_scale(int narrow, int width, int height);
/* The layout of the lines over a game (the reminder, a notice, an achievement's toast) in that window, the pause's
 * `layout` in it: the pause's, or 4:3's where the reduced menu's floor goes under ORACLES_UI_NARROW_MIN_SCALE (a window
 * smaller than 480x432), whose text, sized for 640x480, stays readable there; every other window keeps the pause's. */
OraclesUiLayout oracles_ui_layout_over_game(OraclesUiLayout layout, int width, int height);
/* The pause menu's layout over a game window of `width` x `height`: the 4:3 one only from about 640x480, the size its
 * scene is drawn for (a scale of 0.44, Near 4:3's 639x480 at 3x included); a smaller 4:3 window (Faithful at 2x and
 * 3x, Near 4:3 at 2x) takes the 16:9 one and its narrow menu, drawn at oracles_ui_layout_pause_min_scale. */
OraclesUiLayout oracles_ui_layout_pause(int width, int height, int aspect);

#endif
