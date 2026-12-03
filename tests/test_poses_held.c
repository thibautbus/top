/* A neighbour's objects that moved between the two frames a capture keeps (ev_poses_deliver): an object shown whose
 * sprites are the same in both, shifted alike, is held where the frame kept draws it in both, and so is its shadow
 * drawn in both (shifted by its own amount: the object's height may have changed), while a shadow drawn in one frame
 * only (one frame in two, in the air) or otherwise in the other is left as the game drew it; one whose pose changed,
 * shifted unevenly, not moved, or not shown keeps both frames as captured, and so does every object with the
 * neighbours' objects off. */
#include "view_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

static void put(uint8_t *oam, unsigned i, uint8_t y, uint8_t x, uint8_t tile, uint8_t attr)
{
    oam[i * 4u] = y; oam[i * 4u + 1u] = x; oam[i * 4u + 2u] = tile; oam[i * 4u + 3u] = attr;
}

static void tag(OraclesSpriteTag *t, unsigned first, unsigned count, int terrain_effect)
{
    *t = (OraclesSpriteTag){ (uint8_t)first, (uint8_t)count, ORACLES_OBJECT_KIND_INTERACTION, 3, (uint8_t)terrain_effect };
}

/* One interaction in slot 3, two sprites at (60, 50) and (60, 58) in the frame kept; in the frame before, the same
 * two `dy` lower and `dx` further right, the second `skew` more to the right, its tile `tile_before`. */
static void capture(entry *e, int dy, int dx, int skew, uint8_t tile_before)
{
    memset(e, 0, sizeof *e);
    e->objects[0].kind = ORACLES_OBJECT_KIND_INTERACTION;
    e->objects[0].slot = 3;
    e->objects[0].number = 1;
    e->object_count = 1;
    put(e->oam, 0, 60, 50, 0x10, 0x01);
    put(e->oam, 1, 60, 58, 0x12, 0x01);
    tag(&e->tags[0], 0, 2, 0);
    e->tag_count = 1;
    put(e->oam_before, 0, (uint8_t)(60 + dy), (uint8_t)(50 + dx), 0x10, 0x01);
    put(e->oam_before, 1, (uint8_t)(60 + dy), (uint8_t)(58 + dx + skew), tile_before, 0x01);
    tag(&e->tags_before[0], 0, 2, 0);
    e->tag_count_before = 1;
}

static unsigned deliver(OraclesEnhancedView *v, entry *e)
{
    v->poses.frozen_moved = 0;
    ev_poses_deliver(v, e);
    return v->poses.frozen_moved;
}

int main(void)
{
    OraclesEnhancedView *v = calloc(1, sizeof *v);
    entry *e = calloc(1, sizeof *e);
    CHECK(v != NULL && e != NULL);
    if (!v || !e) return 1;
    v->neighbour_objects = 1;
    uint8_t before[160];

    capture(e, 2, -1, 0, 0x12);
    CHECK(deliver(v, e) == 1);
    CHECK(memcmp(e->oam_before, e->oam, 8) == 0);

    capture(e, 2, -1, 0, 0x12);
    put(e->oam_before, 2, 70, 49, 0x20, 0x00);
    tag(&e->tags_before[1], 2, 1, 1);
    e->tag_count_before = 2;
    CHECK(deliver(v, e) == 1);
    CHECK(memcmp(e->oam_before, e->oam, 8) == 0);
    CHECK(e->oam_before[8] == 70 && e->oam_before[9] == 49 && e->oam_before[10] == 0x20);

    capture(e, 2, -1, 0, 0x12);
    put(e->oam, 2, 72, 50, 0x20, 0x00);
    tag(&e->tags[1], 2, 1, 1);
    e->tag_count = 2;
    put(e->oam_before, 2, 72, 49, 0x20, 0x00);
    tag(&e->tags_before[1], 2, 1, 1);
    e->tag_count_before = 2;
    CHECK(deliver(v, e) == 1);
    CHECK(memcmp(e->oam_before, e->oam, 12) == 0);

    capture(e, 2, -1, 0, 0x12);
    put(e->oam, 2, 72, 50, 0x20, 0x00);
    tag(&e->tags[1], 2, 1, 1);
    e->tag_count = 2;
    put(e->oam_before, 2, 72, 49, 0x22, 0x00);
    tag(&e->tags_before[1], 2, 1, 1);
    e->tag_count_before = 2;
    CHECK(deliver(v, e) == 1);
    CHECK(memcmp(e->oam_before, e->oam, 8) == 0);
    CHECK(e->oam_before[8] == 72 && e->oam_before[9] == 49 && e->oam_before[10] == 0x22);

    capture(e, 2, -1, 0, 0x14);
    memcpy(before, e->oam_before, sizeof before);
    CHECK(deliver(v, e) == 0);
    CHECK(memcmp(e->oam_before, before, sizeof before) == 0);

    capture(e, 2, -1, 1, 0x12);
    memcpy(before, e->oam_before, sizeof before);
    CHECK(deliver(v, e) == 0);
    CHECK(memcmp(e->oam_before, before, sizeof before) == 0);

    capture(e, 0, 0, 0, 0x12);
    CHECK(deliver(v, e) == 0);

    capture(e, 2, -1, 0, 0x12);
    e->objects[0].number = 0;
    memcpy(before, e->oam_before, sizeof before);
    CHECK(deliver(v, e) == 0);
    CHECK(memcmp(e->oam_before, before, sizeof before) == 0);

    v->neighbour_objects = 0;
    capture(e, 2, -1, 0, 0x12);
    CHECK(deliver(v, e) == 0);

    free(e);
    free(v);
    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("test_poses_held: ok\n");
    return 0;
}
