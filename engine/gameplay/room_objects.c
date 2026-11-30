/* The room entered's objects that keep Link out, for the continuous transitions (room_transition.h). */
#include "room_transition.h"

#include "guest_struct_offsets.h"

#define SCROLL_MODE_LOADED 8u           /* cutscene01: the room entered named, its objects created by initializeRoom once loaded */
#define OBJECT_MODE_ROOM 1u             /* enabled & 3: an object of the active room (2 the room left's in a scroll, 3 kept across rooms) */
#define VISIBLE_DRAWN 0x80u             /* visible bit 7: drawn (objectSetVisible) */
#define INTERACTION_OFFSET 0x40u        /* the second object of a slot (docs/GAME_HOOKS.md, section 4.1) */
#define SMALL_ROOM_W 160
#define SMALL_ROOM_H 128
#define LARGE_ROOM_W 240
#define LARGE_ROOM_H 176

/* checkObjectsCollidedFromVariables (bank0.s), as checkObjectsCollided calls it for preventObjectHFromPassingObjectD:
 * on each axis, Link's coordinate less the object's plus the sum of their radii, a byte, under twice that sum. */
static int boxes_meet(uint8_t link, uint8_t object, uint8_t link_radius, uint8_t object_radius)
{
    const unsigned sum = (unsigned)(uint8_t)(link_radius + object_radius);
    return (unsigned)(uint8_t)(link - object + sum) < ((sum << 1) & 0xffu);
}

int oracles_room_transition_object_at(const OraclesGuestTransitionState *s, int x, int y)
{
    if (!s || !s->load.objects || s->scroll_mode != SCROLL_MODE_LOADED || s->transition_direction > 3u) return 0;
    if (s->link_object_index < ORACLES_OBJECTS_BASE >> 8 || s->link_object_index >= (ORACLES_OBJECTS_BASE >> 8) + ORACLES_OBJECT_SLOTS) return 0;
    const uint8_t *link = s->load.objects + (unsigned)(s->link_object_index - (ORACLES_OBJECTS_BASE >> 8)) * ORACLES_OBJECTS_PER_SLOT * ORACLES_OBJECT_SIZE;
    /* Link's coordinates are the room left's through the scroll; finishScrollingTransition rebases them by the room's size
     * along the axis, a byte, as the room entered's objects stand. */
    const int w = s->room_is_large ? LARGE_ROOM_W : SMALL_ROOM_W, h = s->room_is_large ? LARGE_ROOM_H : SMALL_ROOM_H;
    const unsigned dir = s->transition_direction;
    const uint8_t ex = (uint8_t)(dir == 1u ? x - w : dir == 3u ? x + w : x), ey = (uint8_t)(dir == 2u ? y - h : dir == 0u ? y + h : y);
    for (unsigned slot = 0; slot < ORACLES_OBJECT_SLOTS; slot++) {
        const uint8_t *o = s->load.objects + slot * ORACLES_OBJECTS_PER_SLOT * ORACLES_OBJECT_SIZE + INTERACTION_OFFSET;
        /* Created by the room entered's load (setObjectsEnabledTo2 moved the room left's to mode 2 first), drawn: which of
         * them call objectPreventLinkFromPassing is their code's to say, so any such one counts. */
        if ((o[ORACLES_OBJ_ENABLED] & 3u) != OBJECT_MODE_ROOM || !(o[ORACLES_OBJ_VISIBLE] & VISIBLE_DRAWN)) continue;
        if (boxes_meet(ey, o[ORACLES_OBJ_YH], link[ORACLES_OBJ_COLLISION_RADIUS_Y], o[ORACLES_OBJ_COLLISION_RADIUS_Y])
            && boxes_meet(ex, o[ORACLES_OBJ_XH], link[ORACLES_OBJ_COLLISION_RADIUS_X], o[ORACLES_OBJ_COLLISION_RADIUS_X])) return 1;
    }
    return 0;
}
