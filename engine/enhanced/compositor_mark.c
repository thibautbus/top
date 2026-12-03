#include "compositor.h"

/* Dim's columns `from` to `to` of a row, oracles_enhanced_toward() with the veil and the black held for the whole span:
 * a loop the compiler runs several pixels at a time. */
static void dim_span(uint32_t *row, int32_t from, int32_t to, uint32_t black)
{
    const uint32_t keep = 256u - ORACLES_ENHANCED_SCREEN_DIM;
    const uint32_t rb = (black & 0xff00ffu) * ORACLES_ENHANCED_SCREEN_DIM, g = (black & 0x00ff00u) * ORACLES_ENHANCED_SCREEN_DIM;
    for (int32_t x = from; x < to; x++) {
        const uint32_t p = row[x];
        row[x] = (p & 0xff000000u) | ((((p & 0xff00ffu) * keep + rb) >> 8) & 0xff00ffu) | ((((p & 0x00ff00u) * keep + g) >> 8) & 0x00ff00u);
    }
}

static unsigned overlap(int32_t from, int32_t to, int32_t window_from, int32_t window_to)
{
    const int32_t a = from > window_from ? from : window_from, z = to < window_to ? to : window_to;
    return z > a ? (unsigned)(z - a) : 0u;
}

unsigned oracles_enhanced_mark_outline(const OraclesEnhancedCompose *in, uint32_t *row, const uint8_t *painted, unsigned x0, unsigned x1, int32_t wy,
                                       int32_t window_from, int32_t window_to)
{
    const int32_t l = in->screen_left, t = in->screen_top, r = l + (int32_t)in->screen_width, b = t + (int32_t)in->screen_height;
    unsigned changed = 0;
    if (wy < t - 1 || wy > b) return 0;
    /* The ring just outside: the lines above and below across the corners, the two columns beside between them. */
    const int across = wy == t - 1 || wy == b;
    for (int32_t wx = l - 1; wx <= r; wx++) {
        if (!across && wx != l - 1 && wx != r) continue;
        const int32_t x = wx - in->world_left;
        if (x >= (int32_t)x0 && x < (int32_t)x1 && painted[x]) {
            row[x] = oracles_enhanced_toward(row[x], 0xffffffffu, ORACLES_ENHANCED_SCREEN_OUTLINE);
            changed += x >= window_from && x < window_to;
        }
    }
    return changed;
}

void oracles_enhanced_mark_dim(const OraclesEnhancedCompose *in, uint32_t *out)
{
    if (in->mode != ORACLES_ENHANCED_WORLD || in->screen_edge != ORACLES_ENHANCED_SCREEN_EDGE_DIM || !in->screen_width || !in->screen_height) return;
    const OraclesEnhancedSize size = in->size.width ? in->size : oracles_enhanced_size(0);
    const unsigned W = size.width, top = oracles_enhanced_band_top(in->floating), band_h = oracles_enhanced_world_height(size, in->floating);
    const unsigned shown_w = in->shown_width ? in->shown_width : W, shown_h = in->shown_height ? in->shown_height : band_h;
    const int32_t from = (int32_t)((W - shown_w) / 2u), to = from + (int32_t)shown_w;
    const unsigned y0 = (band_h - shown_h) / 2u;
    const uint32_t black = in->fade ? oracles_enhanced_faded_pixel(in->colours, 0, in->fade) : 0xff000000u;
    const int32_t l = in->screen_left - in->world_left, r = l + (int32_t)in->screen_width, t = in->screen_top, b = t + (int32_t)in->screen_height;
    const int32_t a = l < from ? from : l > to ? to : l, z = r < from ? from : r > to ? to : r;
    int32_t window_from = in->window_world_left - in->world_left, window_to = window_from + (int32_t)ORACLES_ENHANCED_CORE_WIDTH;
    if (window_from < from) window_from = from;
    if (window_to > to) window_to = to;
    unsigned changed = 0;
    for (unsigned y = y0; y < y0 + shown_h; y++) {
        uint32_t *row = out + (top + y) * W;
        const int32_t wy = in->world_top + (int32_t)y, line = wy - in->window_world_top;
        const int window_row = line >= 0 && line < (int32_t)ORACLES_ENHANCED_AREA_HEIGHT;   /* the window laid on this row */
        if (wy < t || wy >= b) {   /* the row whole */
            dim_span(row, from, to, black);
            if (window_row) changed += overlap(from, to, window_from, window_to);
            continue;
        }
        dim_span(row, from, a, black);   /* the two spans beside the screen */
        dim_span(row, z, to, black);
        if (window_row) changed += overlap(from, a, window_from, window_to) + overlap(z, to, window_from, window_to);
    }
    if (in->screen_edge_window) *in->screen_edge_window += changed;
}
