#include "translate.h"
#include "task.h"
#include "game.h"
#include "ground.h"
#include "matrix.h"
#include "model.h"

enum { MODEL_MARK_METAL = 5440, MODEL_MARK = 5441 };

/* The oldest marks go away only when there are more marks than this. */
#define MARKS_KEPT 50

typedef struct {
    Task task;
    s32 polygon;
    s16 life;
    u16 surface;
    u8 unused[24];
} Mark;

u16 bullet_mark_count = 0;

void bullet_mark_run(Mark *mark)
{
    s32 model;

    if (mark->life < 0 || (game_flags & GAME_END_EFFECTS)) {
        bullet_mark_count--;
        model_node_free(mark->polygon);
        task_delete(mark);
        return;
    }

    if (bullet_mark_count > MARKS_KEPT)
        mark->life--;

    switch (mark->surface) {
    case GROUND_METAL:
        model = MODEL_MARK_METAL;
        break;
    case GROUND_WATER:
        return;
    default:
        model = MODEL_MARK;
        break;
    }
    model_node_draw(model, mark->polygon);
}

void bullet_mark_create(Vec *position, Vec *normal, f32 size, s32 surface)
{
    Angles angles;
    s32 polygon;
    Mark *mark;
    f32 lift;

    polygon = model_node_alloc();
    if (polygon >= 0) {
        mark = (Mark *)task_create_last(sizeof(Mark), bullet_mark_run);
        if (mark) {
            mark->life = bullet_mark_count;
            mark->surface = surface;
            mark->polygon = polygon;
            bullet_mark_count++;

            mat_push_unit();
            mat_translate(position->x, position->y, position->z);
            /* Marks at the same place get different heights, so they do not flicker. */
            lift = (f32)((s32)(position->z * 10.0) % 50) * 0.0001 + 0.01;
            mat_translate(lift * normal->x, lift * normal->y, lift * normal->z);

            if (normal) {
                Vec turned;

                angles.y = 0;
                angles.x = atan2_angle(-normal->z, normal->y);
                mat_push_unit();
                mat_rotate_x(-angles.x);
                mat_apply(*normal, &turned);
                angles.z = atan2_angle(turned.x, turned.y);
                mat_pop();
            } else {
                angles.x = angles.y = angles.z = 0;
            }

            mat_rotate_yxz(&angles);
            mat_scale(size, size, size);
            model_node_set_matrix(mark->polygon, 0);
            mat_pop();
        }
    }
}
