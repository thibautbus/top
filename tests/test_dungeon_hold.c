/* The rooms of a dungeon held around a large room after the room in play stops opening onto them, without a ROM: the
 * list of the frame before kept across a scroll's end and a pause, dropped across a warp, a loop of the camera's world or
 * frames shown otherwise that changed the room; a room held only at its own place, never at the room in play's or the
 * room a scroll enters, never kept dark, never with its terrain out of date; the list dropped as a direction is found to
 * lead elsewhere. */
#include "view_internal.h"

#include <stdio.h>
#include <stdlib.h>

static int failures;
#define CHECK(c) do { if (!(c)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

static void list_holds(void)
{
    const ev_dungeon_frame list = { 41, 0, 0, 100, 4, 0xbb };
    ev_dungeon_frame now = list;
    now.frame = 101;
    CHECK(ev_dungeon_list_holds(&list, &now));                 /* the next frame, the same room */
    now.ref_room = 0xba;
    CHECK(ev_dungeon_list_holds(&list, &now));                 /* the next frame, a scroll's end */
    now.frame = 160;
    CHECK(!ev_dungeon_list_holds(&list, &now));                /* the room changed while the band was not shown */
    now.ref_room = 0xbb;
    CHECK(ev_dungeon_list_holds(&list, &now));                 /* the pause closed, the same room */
    now.frame = 101; now.epoch = 42;
    CHECK(!ev_dungeon_list_holds(&list, &now));                /* a warp */
    now.epoch = 41; now.loop_cols = 1;
    CHECK(!ev_dungeon_list_holds(&list, &now));                /* the world shifted by a loop */
    now.loop_cols = 0; now.loop_rows = -1;
    CHECK(!ev_dungeon_list_holds(&list, &now));
}

static void place_kept(void)
{
    const int32_t W = 240, H = 176;
    /* Link in 0xba at (10W, 11H), the room left 0xbb at its right, the throne room 0xb1 above that: its corner. */
    ev_dungeon_scene scene = { 4, 0xba, 10 * W, 11 * H, 0, 0, 0, 0 };
    const ev_dungeon_place throne = { 4, 0xb1, 11 * W, 10 * H };
    CHECK(ev_dungeon_place_kept(&scene, &throne, 0, 0));
    CHECK(!ev_dungeon_place_kept(&scene, &throne, 1, 0));       /* kept dark: Unvisited rooms */
    CHECK(!ev_dungeon_place_kept(&scene, &throne, 0, 1));       /* its terrain waits for a run again */
    const ev_dungeon_place other_group = { 5, 0xb1, 11 * W, 10 * H };
    CHECK(!ev_dungeon_place_kept(&scene, &other_group, 0, 0));
    const ev_dungeon_place in_play = { 4, 0xba, 11 * W, 10 * H };
    CHECK(!ev_dungeon_place_kept(&scene, &in_play, 0, 0));      /* the room in play, wherever it was */
    const ev_dungeon_place on_play = { 4, 0xc1, 10 * W, 11 * H };
    CHECK(!ev_dungeon_place_kept(&scene, &on_play, 0, 0));      /* another room at the room in play's place */
    /* A scroll up out of 0xba into 0xaa: neither that room nor its place is held. */
    scene.arriving = 1; scene.arrival_room = 0xaa; scene.arrival_left = 10 * W; scene.arrival_top = 10 * H;
    const ev_dungeon_place arrival = { 4, 0xaa, 9 * W, 10 * H }, on_arrival = { 4, 0xa0, 10 * W, 10 * H };
    CHECK(!ev_dungeon_place_kept(&scene, &arrival, 0, 0));
    CHECK(!ev_dungeon_place_kept(&scene, &on_arrival, 0, 0));
    CHECK(ev_dungeon_place_kept(&scene, &throne, 0, 0));
}

/* The list dropped once a direction of the room in play is found to lead elsewhere, not again while it stays so. */
static void answer_clears(void)
{
    OraclesEnhancedView *v = calloc(1, sizeof *v);
    if (!v) { failures++; return; }
    v->dungeon_drawn_count = 3;
    ev_note_dungeon_answer(v, 4, 0xba, ORACLES_DIR_UP, 0);
    CHECK(v->dungeon_drawn_count == 3);                        /* the layout's room, as expected */
    ev_note_dungeon_answer(v, 2, 0xba, ORACLES_DIR_UP, 1);
    CHECK(v->dungeon_drawn_count == 3);                        /* not a dungeon's group */
    ev_note_dungeon_answer(v, 4, 0xba, ORACLES_DIR_UP, 1);
    CHECK(v->dungeon_drawn_count == 0 && v->dungeon_held_cleared == 1);
    v->dungeon_drawn_count = 2;
    ev_note_dungeon_answer(v, 4, 0xba, ORACLES_DIR_UP, 1);
    CHECK(v->dungeon_drawn_count == 2 && v->dungeon_held_cleared == 1);   /* already known */
    ev_note_dungeon_answer(v, 4, 0xba, ORACLES_DIR_LEFT, 1);
    CHECK(v->dungeon_drawn_count == 0 && v->dungeon_held_cleared == 2);
    free(v);
}

int main(void)
{
    list_holds();
    place_kept();
    answer_clears();
    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("dungeon hold: all checks passed\n");
    return 0;
}
