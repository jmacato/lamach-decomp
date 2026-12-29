#include "translate.h"
#include "vehicle.h"
#include "group.h"
#include "camera.h"
#include "pad.h"
#include "player.h"
#include "draw.h"
#include "ground.h"
#include "menu.h"
#include "text.h"
#include "vector.h"
#include "matrix.h"

#define PLACES_MAX 512
#define LIST_ROWS 5

extern GroupEntry place_editor_places[PLACES_MAX];
extern s32 place_editor_cursor;
extern s32 place_editor_blink_time;

/* values of the new place, from the analog inputs */
#define NEW_TYPE (axes[0].middle / 30)
#define NEW_HEIGHT axes[2].middle
#define NEW_ANGLE (axes[4].middle / 256.0 * 65536.0)
#define NEW_GROUP ((u16)(axes[6].middle / 256.0 * 64.0) + 1)

static __inline__ void list_locate(s32 line, s32 first)
{
    text_locate(14, line - first);
}

void place_editor_clear(void)
{
    s32 i;

    for (i = 0; i < PLACES_MAX; i++)
        place_editor_places[i].type = 0;
    place_editor_cursor = 0;
}

u32 place_editor_count(GroupEntry *place)
{
    s32 count;

    for (count = 0; place->type; count++)
        place++;
    return count;
}

s32 place_editor_find_point(Vec *point, Vec *normal)
{
    Vec from, direction, hit_normal, forward;
    f32 distance;
    Vehicle *solid;

    from.x = camera.position.x - cos_angle(camera.rotation.y) / 4.0f;
    from.y = camera.position.y - 0.5;
    from.z = camera.position.z - sin_angle(camera.rotation.y) / 4.0f;
    forward = (Vec){ 0.0f, 0.0f, 1000.0f };
    mat_push_unit();
    mat_rotate_y(camera.rotation.y);
    mat_rotate_x(camera.rotation.x);
    mat_rotate_z(camera.rotation.z);
    mat_rotate_y(-player_aim[0].y * camera.zoom);
    mat_rotate_x(player_aim[0].x * camera.zoom);
    mat_apply(forward, &direction);
    mat_pop();
    if (ground_hit_line(&from, &direction, &distance, &hit_normal, &solid, FACES_FOR_ENEMIES)) {
        VEC_INC_BY(from, direction, distance);
        text_locate(3, 17);
        text_printf("col_pos %f %f %f", from.x, from.y, from.z);
        text_locate(3, 18);
        text_printf("col_norm %f %f %f", hit_normal.x, hit_normal.y, hit_normal.z);
        *point = from;
        *normal = hit_normal;
        return 1;
    }
    return 0;
}

s32 place_editor_set(GroupEntry *place, s32 type)
{
    s32 result;

    if (place_editor_find_point(&place->position, &place->normal) == 0) {
        result = 0;
    } else {
        place->type = type;
        place->position.y += (f32)NEW_HEIGHT * 2.0;
        place->rotation.x = 0;
        place->rotation.y = NEW_ANGLE;
        place->rotation.z = 0;
        place->group = NEW_GROUP;
        result = type;
    }
    return result;
}

void place_editor_delete(GroupEntry *place)
{
    s32 i;

    if (place->type == 0)
        return;
    do {
        for (i = 0; i < 3; i++) {
            AXIS(place[0].position, i) = AXIS(place[1].position, i);
            AXIS(place[0].normal, i) = AXIS(place[1].normal, i);
            place[0].type = place[1].type;
        }
        place++;
    } while (place->type);
    place[-1].type = 0;
}

void place_editor_print_list(GroupEntry *list, s32 cursor)
{
    s32 top;
    s32 i;
    GroupEntry *place;

    cursor = cursor < 0 ? 0 : cursor;
    top = cursor - 4;
    top = top < 0 ? 0 : top;
    for (place = &list[top], i = top; place->type; i++, place++) {
        if (i >= top + LIST_ROWS)
            return;
        list_locate(i, top - 10);
        text_printf(cursor == i ? ">" : " ");
        text_printf("%d:X:%f Y:%f Z:%f T%d G%d", i,
            place->position.x, place->position.y, place->position.z, place->type, list->group);
    }
    if (i < top + LIST_ROWS) {
        list_locate(i, top - 10);
        if (cursor == i)
            text_printf(">");
        text_printf("<NEWDATA>");
    }
}

s32 place_editor_models[] = {
    0, 5936, 5937, 5938, 5939, 6412,
};

void place_editor_draw_places(GroupEntry *place)
{
    s32 i;
    s32 model;

    place_editor_blink_time++;
    for (i = 0; place->type; i++, place++) {
        model = place_editor_models[place->type];
        if (i == place_editor_cursor)
            model = (u32)place_editor_blink_time % 30 > 9 ? model : 0;
        mat_push();
        TRANSLATE(place->position);
        mat_rotate_y(place->rotation.y);
        mat_rotate_x(place->rotation.x);
        mat_rotate_z(place->rotation.z);
        if (model)
            model_draw(model);
        mat_pop();
    }
}

void place_editor_draw_cursor(void)
{
    Vec position;
    Vec normal;
    f32 distance;
    s32 i;

    distance = 0.0f;
    place_editor_find_point(&position, &normal);
    for (i = 0; i < 3; i++)
        distance += (AXIS(camera.position, i) - AXIS(position, i))
            * (AXIS(camera.position, i) - AXIS(position, i));
    distance *= 0.0001;
    text_locate(3, 19);
    text_printf("v %f", distance);
    mat_push_unit();
    mat_translate(position.x, position.y + (f32)NEW_HEIGHT * 2.0, position.z);
    mat_rotate_y((u32)NEW_ANGLE);
    if (place_editor_models[NEW_TYPE])
        model_draw(place_editor_models[NEW_TYPE]);
    mat_pop();
}

void place_editor_turn_camera(GroupEntry *place)
{
    Vec unused, distance;
    s32 i;

    for (i = 0; i < 3; i++)
        AXIS(distance, i) = AXIS(place->position, i) - AXIS(camera.position, i);
    camera.rotation.y = (s16)atan2_angle(distance.y, distance.x);
}

void place_editor_run(void)
{
    text_locate(14, 9);
    text_printf(" EDIT (Mdl:%d Type:", place_editor_count(place_editor_places));
    if (NEW_TYPE)
        text_printf("%d", NEW_TYPE);
    else
        text_printf("DEL");
    text_printf(" Hi:%d", (s32)(NEW_HEIGHT * 2.0));
    text_printf(" Ang:%x", (u32)NEW_ANGLE);
    text_printf(" G:%d)", NEW_GROUP);
    camera_debug_move();
    if (pads[0].pressed & PAD_BUTTON2) {
        place_editor_cursor++;
        if (place_editor_cursor > place_editor_count(place_editor_places))
            place_editor_cursor = 0;
    }
    if (pads[0].pressed & PAD_BUTTON3) {
        place_editor_cursor--;
        if (place_editor_cursor < 0)
            place_editor_cursor = place_editor_count(place_editor_places);
    }
    if (pads[0].pressed & PAD_BUTTON1) {
        if (NEW_TYPE) {
            if (place_editor_cursor < PLACES_MAX) {
                if (place_editor_set(&place_editor_places[place_editor_cursor], NEW_TYPE)) {
                    place_editor_cursor++;
                } else {
                    text_locate(3, 10);
                    text_printf("MEMORY MAX");
                }
            }
        } else {
            place_editor_delete(&place_editor_places[place_editor_cursor]);
        }
    }
    if ((pads[1].held & PAD_BUTTON1)
            && (pads[1].pressed & (PAD_BUTTON2 | PAD_BUTTON3)) == (PAD_BUTTON2 | PAD_BUTTON3)) {
        if (place_editor_places[place_editor_cursor].type)
            place_editor_turn_camera(&place_editor_places[place_editor_cursor]);
    }
    place_editor_print_list(place_editor_places, place_editor_cursor);
    place_editor_draw_places(place_editor_places);
    place_editor_draw_cursor();
}
