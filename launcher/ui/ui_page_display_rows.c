/* Display › Picture's rows of its own shape in 16:9 and its Filter's value in either layout (ui_page_layout_internal.h),
 * without SDL. */
#include "ui_page_layout_internal.h"

/* Display › Picture's Filter: its value framed from (x, y), an arrow's place either side of its name and of the eight
 * marks under it, all centred in it; 16:9's measures or 4:3's. */
typedef struct FilterStep {
    const OraclesUiTextStyle *style;
    float name_line, border, pad_x, pad_y, min_h, gap, arrow_w, arrow_h, triangle_w, triangle_h, middle_w, name_gap, marks_h, mark, mark_gap;
} FilterStep;
static const FilterStep step_16_9 = { &oracles_ui_choice, 0.0f, 1.0f, 4.0f, 3.0f, 0.0f, 2.0f, 32.0f, 50.0f, 9.0f, 12.0f, 132.0f, 2.0f, 14.0f, 8.0f, 5.0f };
static const FilterStep step_4_3 = { &oracles_ui_row_button_4_3, OPTION_NAME_LINE_4_3, 2.0f, 6.0f, 4.0f, OPTION_MIN_H_4_3, 2.0f, 48.0f, 76.0f, 13.0f, 18.0f,
                                     190.0f, 4.0f, 20.0f, 12.0f, 8.0f };

static void filter_step(const FilterStep *k, const char *name, float x, float y, OraclesUiDisplayLayout *out)
{
    out->filter_name = pl_line_at(k->style, name, 0.0f, 0.0f, k->name_line);
    const float middle_w = pl_max_f(k->middle_w, out->filter_name.w), middle_h = out->filter_name.h + k->name_gap + k->marks_h;
    const float w = 2.0f * (k->border + k->pad_x + k->arrow_w + k->gap) + middle_w;
    const float h = pl_max_f(k->min_h, pl_max_f(k->arrow_h, middle_h) + 2.0f * (k->border + k->pad_y));
    out->filter_value = pl_box(x, y, w, h);
    const float centre = y + h * 0.5f, left = x + k->border + k->pad_x, middle_x = left + k->arrow_w + k->gap;
    out->filter_prev = pl_box(left, centre - k->arrow_h * 0.5f, k->arrow_w, k->arrow_h);
    out->filter_next = pl_box(middle_x + middle_w + k->gap, centre - k->arrow_h * 0.5f, k->arrow_w, k->arrow_h);
    out->filter_prev_arrow = pl_box(left + (k->arrow_w - k->triangle_w) * 0.5f, centre - k->triangle_h * 0.5f, k->triangle_w, k->triangle_h);
    out->filter_next_arrow = pl_box(out->filter_next.x + (k->arrow_w - k->triangle_w) * 0.5f, centre - k->triangle_h * 0.5f, k->triangle_w, k->triangle_h);
    const float top = centre - middle_h * 0.5f;
    pl_move_line(&out->filter_name, middle_x + (middle_w - out->filter_name.w) * 0.5f, top);
    const float marks_w = (float)ORACLES_DISPLAY_FILTERS * k->mark + (float)(ORACLES_DISPLAY_FILTERS - 1) * k->mark_gap;
    const float mark_y = top + out->filter_name.h + k->name_gap + (k->marks_h - k->mark) * 0.5f;
    for (int i = 0; i < ORACLES_DISPLAY_FILTERS; i++)
        out->filter_marks[i] = pl_box(middle_x + (middle_w - marks_w) * 0.5f + (float)i * (k->mark + k->mark_gap), mark_y, k->mark, k->mark);
}

void pl_filter_step_4_3(const char *name, float x, float y, OraclesUiDisplayLayout *out) { filter_step(&step_4_3, name, x, y, out); }

/* 16:9's Filter row: its explanation, two lines kept, and its note beside the value at the row's right.  Returns the
 * row's height. */
float pl_filter_row_16_9(const OraclesUiDisplayTexts *t, float x, float y, float w, float label_x, OraclesUiDisplayLayout *out)
{
    const unsigned r = ORACLES_DISPLAY_FILTER;
    oracles_ui_wrap(&oracles_ui_row_label, oracles_display_labels[r], DISPLAY_LABEL_W, label_x, y + LABEL_PAD_TOP, &out->labels[r]);
    const float inner_x = x + ROW_PAD_X, inner_y = y + DISPLAY_ROW_PAD_Y, right = x + w - ROW_PAD_X;
    const char *name = oracles_display_filter_names[t->filter];
    filter_step(&step_16_9, name, 0.0f, 0.0f, out);
    const float step_w = out->filter_value.w, step_h = out->filter_value.h;
    oracles_ui_wrap(&oracles_ui_row_text, t->filter_explanation, right - inner_x - ROW_GAP - step_w, inner_x, inner_y, &out->filter_explanation);
    const float reserved = pl_max_f(out->filter_explanation.h, ADVANCED_EXPLANATION_H);
    float text_h = reserved;
    if (t->filter_note && t->filter_note[0]) {
        out->filter_note = pl_line_at(&oracles_ui_row_note, t->filter_note, inner_x, 0.0f, 0.0f);
        text_h += NOTE_GAP + out->filter_note.h;
    }
    const float inner_h = pl_max_f(text_h, step_h);
    pl_move_wrapped(&out->filter_explanation, inner_y + (inner_h - text_h) * 0.5f);
    if (out->filter_note.h > 0.0f) pl_move_line(&out->filter_note, inner_x, out->filter_explanation.lines[0].y + reserved + NOTE_GAP);
    filter_step(&step_16_9, name, right - step_w, inner_y + (inner_h - step_h) * 0.5f, out);
    out->rows[r] = pl_box(x, y, w, inner_h + 2.0f * DISPLAY_ROW_PAD_Y);
    return pl_max_f(LABEL_PAD_TOP + out->labels[r].h, out->rows[r].h);
}

/* A row of 16:9 whose choices stand above its explanation from the row's left, as Quality's do, too many to leave it
 * room beside them (Screen margin, Unvisited rooms): the explanation under them on the row's width, two lines kept, its
 * italic note under it if any.  Returns the row's height. */
float pl_stacked_row_16_9(unsigned r, const char *const *names, unsigned count, const char *explanation, const char *note, float x, float y,
                           float w, float label_x, OraclesUiOptionLayout *options, OraclesUiWrapped *explanation_out, OraclesUiLine *note_out,
                           OraclesUiDisplayLayout *out)
{
    oracles_ui_wrap(&oracles_ui_row_label, oracles_display_labels[r], DISPLAY_LABEL_W, label_x, y + LABEL_PAD_TOP, &out->labels[r]);
    const float inner_x = x + ROW_PAD_X, right = x + w - ROW_PAD_X, inner_y = y + MARGIN_ROW_PAD_Y;
    pl_choices(names, NULL, count, right, inner_y, options);
    const float from_left = inner_x - options[0].box.x;
    for (unsigned c = 0; c < count; c++) pl_shift_option(&options[c], from_left, 0.0f);
    oracles_ui_wrap(&oracles_ui_row_text, explanation, right - inner_x, inner_x, inner_y + options[0].box.h + MARGIN_ROW_GAP, explanation_out);
    float text_h = pl_max_f(explanation_out->h, ADVANCED_EXPLANATION_H);
    if (note && note[0]) {
        *note_out = pl_line_at(&oracles_ui_row_note, note, inner_x, 0.0f, 0.0f);
        pl_move_line(note_out, inner_x, explanation_out->lines[0].y + text_h + NOTE_GAP);
        text_h += NOTE_GAP + note_out->h;
    }
    out->rows[r] = pl_box(x, y, w, options[0].box.h + MARGIN_ROW_GAP + text_h + 2.0f * MARGIN_ROW_PAD_Y);
    return pl_max_f(LABEL_PAD_TOP + out->labels[r].h, out->rows[r].h);
}
