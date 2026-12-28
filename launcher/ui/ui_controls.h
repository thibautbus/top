/* Controls drawn: ui_controls_nav.h's state at the places of
 * ui_controls_layout.h, in its colours, in the layout of nav->layout. */
#ifndef ORACLES_UI_CONTROLS_H
#define ORACLES_UI_CONTROLS_H

#include "ui_controls_nav.h"
#include "ui_draw.h"

void oracles_ui_controls_draw(OraclesUiDraw *draw, const OraclesHomeNav *nav, OraclesUiColor accent);

/* What lies under a point: 1 with a cell's column and row (Reset: row 8; Swimming: row 9, and its Tap or Hold in
 * *option, else -1; Menu's controller cell: row 10, column 2, 4:3's 0; Turbo's places: row 12, ORACLES_CONTROLS_TURBO_*'s
 * column, Hold or Toggle and x2 or x4 in *option; the Item hotkeys line: row -1, and its Off, On
 * or Cycle in *option; 4:3's tabs: row -2, the tab in *option), 0 for nothing. */
int oracles_ui_controls_hit(const OraclesHomeNav *nav, float x, float y, int *column, int *row, int *option);

#endif
