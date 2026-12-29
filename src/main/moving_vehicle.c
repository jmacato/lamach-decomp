#include "translate.h"
#include "vehicle.h"
#include "heap.h"
#include "task.h"
#include "path.h"
#include "view.h"
#include "vector.h"

typedef struct {
    struct Memory *next;
    s32 model;
    f32 time;
    f32 speed;
    f32 cosine;
    Vec scale;
    u8 pad[8];
    s32 mode;
    const MotionData *motion;
    const ShapeMap *map;
    const MeshFace *faces;
} Moving;

enum { MOTION_LOOPS, MOTION_STOPS_AT_END };

extern void model_draw();

void moving_vehicle_update(Vehicle *vehicle)
{
    Moving *moving = vehicle->task.memory;
    Angles16 angles;
    f32 time;

    time = motion_read_object(moving->motion, moving->time, moving->speed, &vehicle->position, &angles,
        &moving->scale);
    switch (moving->mode) {
    case MOTION_LOOPS:
        moving->time = time;
        break;
    case MOTION_STOPS_AT_END:
        if (moving->time < time)
            moving->time = time;
        break;
    }
    vehicle->rotation.x = angles.x;
    vehicle->rotation.y = angles.y;
    vehicle->rotation.z = angles.z;
}

void moving_vehicle_draw(Vehicle *vehicle)
{
    Moving *moving = vehicle->task.memory;

    if (view_has_point(&vehicle->position, moving->cosine)) {
        mat_push();
        TRANSLATE(vehicle->position);
        MAT_TURN(vehicle->rotation);
        if (moving->scale.x != 1.0f || moving->scale.y != 1.0f || moving->scale.z != 1.0f)
            mat_scale(moving->scale.x, moving->scale.y, moving->scale.z);
        model_draw(moving->model);
        mat_pop();
    }
}

void moving_vehicle_start(Vehicle *vehicle)
{
}

void moving_vehicle_stop(Vehicle *vehicle)
{
}

Vehicle *moving_vehicle_init(Vehicle *vehicle, const MotionData *motion, s32 model, const ShapeMap *map,
    const MeshFace *mesh, const ShapeMap *ground, const MeshFace *faces, f32 time, f32 speed, s32 mode)
{
    Moving *moving;
    Angles16 angles;
    Vec next, scale;
    Angles16 next_angles;

    moving = heap_alloc(sizeof(Moving));
    vehicle->map = map;
    vehicle->mesh = mesh;
    moving->next = 0;
    vehicle->task.memory = moving;
    moving->model = model;
    moving->mode = mode;
    moving->time = time;
    moving->speed = speed;
    moving->cosine = -0.8f;
    moving->motion = motion;
    moving->map = ground;
    moving->faces = faces;
    time = motion_read_object(moving->motion, moving->time, moving->speed, &vehicle->position, &angles,
        &moving->scale);
    motion_read_object(moving->motion, time, moving->speed, &next, &next_angles, &scale);
    VEC_SUB(vehicle->velocity, next, vehicle->position);
    vehicle->rotation.x = angles.x;
    vehicle->rotation.y = angles.y;
    vehicle->rotation.z = angles.z;
    return vehicle;
}

void moving_vehicle_set_view(Vehicle *vehicle, f32 cosine)
{
    Moving *moving = vehicle->task.memory;

    moving->cosine = cosine;
}
