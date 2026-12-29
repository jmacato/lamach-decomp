#include "translate.h"
#include "camera.h"
#include "vehicle.h"
#include "zone.h"
#include "task.h"
#include "heap.h"
#include "message.h"
#include "game.h"
#include "vector.h"

/* The size of the view in radii of the mesh. */
#define VIEW_RADIUS 64.0f

extern void model_draw_address();

/* A vehicle on a hidden vehicle is hidden too. */
static __inline__ void visible_add(Vehicle *vehicle)
{
    Actor *parent;

    if (vehicle->parent) {
        for (parent = vehicle->parent; parent; parent = parent->parent) {
            if (parent->flags & VEHICLE_HIDDEN)
                return;
        }
    }
    vehicle->radius = MESH_HEAD(vehicle->mesh)->reach_squared + 10.0f;
    vehicle->next = vehicle_visible_list;
    vehicle_visible_list = vehicle;
}

void vehicle_memory_free(const void *memory)
{
    const u8 *block = memory;

    if (block >= heap_start && block < heap_start + (u32)heap_size)
        heap_free(memory);
}

void vehicle_list_init(void)
{
    vehicle_list = 0;
    vehicle_visible_list = 0;
}

void vehicle_link(Vehicle *vehicle)
{
    if (vehicle_list == 0) {
        vehicle->older = 0;
        vehicle->newer = 0;
        vehicle_list = vehicle;
    } else {
        vehicle->older = vehicle_list;
        vehicle_list->newer = vehicle;
        vehicle->newer = 0;
        vehicle_list = vehicle;
    }
    vehicle->map = 0;
    vehicle->mesh = 0;
}

void vehicle_mesh_free(Vehicle *vehicle)
{
    if (vehicle->map)
        vehicle_memory_free(vehicle->map);
    vehicle->map = 0;
    if (vehicle->mesh)
        vehicle_memory_free(vehicle->mesh);
    vehicle->mesh = 0;
}

void vehicle_end(Vehicle *vehicle)
{
    if (vehicle == 0)
        return;
    message_send(vehicle->id | MESSAGE_FOR_CHILDREN, MESSAGE_DELETE, 0);
    vehicle_mesh_free(vehicle);
    if (vehicle->stop)
        vehicle->stop(vehicle);
    if (vehicle == vehicle_list) {
        vehicle_list = vehicle->older;
        if (vehicle_list)
            vehicle_list->newer = 0;
    } else {
        vehicle->newer->older = vehicle->older;
        if (vehicle->older)
            vehicle->older->newer = vehicle->newer;
    }
}

Vehicle *vehicle_find(s32 id)
{
    Vehicle *vehicle;

    for (vehicle = vehicle_list; vehicle; vehicle = vehicle->older) {
        if (!(vehicle->flags & VEHICLE_DELETE) && vehicle->id == id)
            return vehicle;
    }
    return 0;
}

s32 vehicle_place_get(s32 id, Vec *position, Vec *velocity, Angles *rotation)
{
    Vehicle *vehicle;

    for (vehicle = vehicle_list; vehicle; vehicle = vehicle->older) {
        if (vehicle->id == id) {
            *position = vehicle->position;
            rotation->x = vehicle->rotation.x;
            rotation->y = vehicle->rotation.y;
            rotation->z = vehicle->rotation.z;
            *velocity = vehicle->velocity;
            return 1;
        }
    }
    return 0;
}

void vehicle_message_all(s32 code)
{
    Vehicle *vehicle;

    for (vehicle = vehicle_list; vehicle; vehicle = vehicle->older)
        message_send(vehicle->id, code, 0);
}

#define LOAD_FROM_BANK(target, address, bytes) \
    size = ((bytes) + 3) & ~3; \
    block = heap_alloc(size); \
    target = block; \
    to = block; \
    size /= 4; \
    from = (const u32 *)((u32)(address) & ~3); \
    for (i = 0; i < size; i++) \
        *to++ = *from++

void vehicle_mesh_load(Vehicle *vehicle, s32 kind)
{
    s32 size;
    const u32 *from;
    void *block;
    u32 *to;
    s32 i;

    if (vehicle_kinds[kind].map == 0 || vehicle_kinds[kind].mesh == 0
        || vehicle_kinds[kind].map_size == 0 || vehicle_kinds[kind].mesh_size == 0) {
        vehicle->map = 0;
        vehicle->mesh = 0;
        return;
    }
    rom_bank_select(vehicle_kinds[kind].bank);
    LOAD_FROM_BANK(vehicle->map, vehicle_kinds[kind].map, vehicle_kinds[kind].map_size);
    LOAD_FROM_BANK(vehicle->mesh, vehicle_kinds[kind].mesh, vehicle_kinds[kind].mesh_size);
}

void vehicle_run(Vehicle *vehicle)
{
    Command *command;
    Actor *parent;
    Vec old_position;
    Angles rotation;

    if ((game_flags & GAME_END_VEHICLES) || (vehicle->flags & VEHICLE_DELETE)) {
        vehicle_end(vehicle);
        task_delete(vehicle);
        return;
    }
    if (game_flags & GAME_HIDE_VEHICLES)
        return;

    for (command = message_find(vehicle->id, vehicle->parent->id); command; command = message_find_next()) {
        switch (command->code) {
        case MESSAGE_DELETE:
            vehicle_end(vehicle);
            task_delete(vehicle);
            return;
        case MESSAGE_HIDE:
            vehicle->flags |= VEHICLE_HIDDEN;
            break;
        case MESSAGE_SHOW:
            vehicle->flags &= ~VEHICLE_HIDDEN;
            break;
        case MESSAGE_SET_PARENT:
            vehicle->parent = actor_find(command->arg.value);
            break;
        }
    }

    if (vehicle->flags & VEHICLE_HIDDEN)
        return;
    for (parent = vehicle->parent; parent; parent = parent->parent) {
        if (parent->flags & VEHICLE_HIDDEN)
            return;
    }

    if (!(game_flags & GAME_STOP_VEHICLES)) {
        old_position = vehicle->position;
        rotation.x = vehicle->rotation.x;
        rotation.y = vehicle->rotation.y;
        rotation.z = vehicle->rotation.z;
        if (vehicle->update)
            vehicle->update(vehicle);
        VEC_SUB(vehicle->velocity, vehicle->position, old_position);
        if (vehicle->movement >= MOVEMENT_PLACED && vehicle->mesh)
            mat_rotation_and_inverse(&vehicle->rotation, &vehicle->matrix, &vehicle->inverse);
    }

    if (vehicle->mesh) {
        rom_bank_select(BANK_COLLISION);
        if (vec_distance_squared(&camera.position, &vehicle->position)
            > MESH_HEAD(vehicle->mesh)->reach_squared * VIEW_RADIUS * VIEW_RADIUS)
            vehicle->hidden = 1;
        else
            vehicle->hidden = 0;
    }

    if (vehicle->draw && !(vehicle->hidden & 1))
        vehicle->draw(vehicle);
    if (vehicle->flags & VEHICLE_DELETE)
        message_send(vehicle->id | MESSAGE_FOR_CHILDREN, MESSAGE_DELETE, 0);
}

void vehicle_visible_collect(void)
{
    Vehicle *vehicle;

    rom_bank_select(BANK_COLLISION);
    vehicle_visible_list = 0;
    for (vehicle = vehicle_list; vehicle; vehicle = vehicle->older) {
        if (!(vehicle->flags & VEHICLE_DELETE) && vehicle->mesh && vehicle->map
            && !(vehicle->flags & VEHICLE_HIDDEN) && !(vehicle->hidden & 1))
            visible_add(vehicle);
    }
}

Vehicle *vehicle_create(s32 kind, f32 x, f32 y, f32 z, s32 angle_x, s32 angle_y, s32 angle_z)
{
    Vehicle *vehicle;

    rom_bank_select(BANK_COLLISION);
    vehicle = task_create_before(sizeof(Vehicle), vehicle_run, camera_task);
    if (vehicle) {
        vehicle_link(vehicle);
        vehicle->kind = ACTOR_VEHICLE;
        vehicle->id = actor_new_id();
        vehicle->parent = 0;
        vehicle->rider = 0;
        vehicle->flags = 0;
        vehicle->spare1 = 0;
        vehicle->sway = 0;
        vehicle->player = -1;
        vehicle->health = vehicle_kinds[kind].health;
        vehicle->position.x = x;
        vehicle->position.y = y;
        vehicle->position.z = z;
        vehicle->rotation.x = angle_x;
        vehicle->rotation.y = angle_y;
        vehicle->rotation.z = angle_z;
        vehicle->velocity = vec_zero;
        vehicle->spin = vec_zero;
        vehicle->update = vehicle_kinds[kind].update;
        vehicle->draw = vehicle_kinds[kind].draw;
        vehicle->start = vehicle_kinds[kind].start;
        vehicle->stop = vehicle_kinds[kind].stop;
        vehicle->hidden = 0;
        vehicle->movement = vehicle_kinds[kind].movement;
        vehicle->map = 0;
        vehicle->mesh = 0;
        vehicle_mesh_load(vehicle, kind);
        if (vehicle->start)
            vehicle->start(vehicle);

        mat_rotation_and_inverse(&vehicle->rotation, &vehicle->matrix, &vehicle->inverse);
        mat_rotation_and_inverse_radians(&vehicle->spin, &vehicle->spin_matrix, &vehicle->spin_inverse);
    }
    return vehicle;
}

void zone_draw(const Zone *zone, Vec *position)
{
    for (; zone->model; zone++) {
        if (zone->low.x <= position->x && position->x <= zone->high.x
            && zone->low.y <= position->y && position->y <= zone->high.y
            && zone->low.z <= position->z && position->z <= zone->high.z)
            model_draw_address(zone->model);
    }
}
