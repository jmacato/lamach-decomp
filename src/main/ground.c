#include "translate.h"
#include "boss.h"
#include "vehicle.h"
#include "game.h"
#include "mesh.h"
#include "ai.h"
#include "ground.h"
#include "shot.h"
#include "vector.h"

#define ADD_SCALED(result, scale, a) \
    { \
        f32 factor = scale; \
        (result).x += factor * (a).x; \
        (result).y += factor * (a).y; \
        (result).z += factor * (a).z; \
    }

MeshFilter ground_filters[] = {
    { 1u << 31, 0 },
    { 1 << 10, 0 },
    { 1 << 14, 0 },
    { 0, 1 << 12 },
    { 0, 1 << 0 },
    { 0, 1 << 3 },
    { 1 << 0, 0 },
    { 0, 1 << 15 },
    { 1 << 28, 0 },
    { 1 << 26, 0 },
    { 1 << 30, 0 },
    { 1 << 16, 0 },
    { 1 << 24, 0 },
    { 0x94004401, 0x9009 },
    { 0xD5004401, 0x9009 },
    { 0x95014401, 0x9009 },
    { 0xD5004401, 0x1009 },
    { 0x94004401, 0x1009 },
};

s32 material_surfaces[] = {
    4, 1, 1, 5, 1, 1, 1, 1, 1, 1, 1, 1, 3, 1, 1, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    6, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 11, 1, 1, 1, 1, 1, 1, 1, 12, 1, 9, 1, 8, 1, 10,
    1,
};

s32 ground_face_surface(const MeshFace *face)
{
    last_hit_side = face->hazard;
    return last_hit_surface = material_surfaces[face->material];
}

s32 ground_hit_line(const Vec *start, const Vec *step, f32 *hit_time, Vec *normal, Vehicle **hit_solid, s32 filter)
{
    Vec hit, offset, turned, local_step, local_velocity;
    f32 time, best_time;
    Vehicle *solid, *found;
    const MeshFace *face, *nearest_face;
    const Vec *line_start, *line_step;

    rom_bank_select(BANK_COLLISION);
    best_time = ray_miss;
    found = 0;
    nearest_face = 0;

    for (solid = vehicle_visible_list; solid; solid = solid->next) {
        if (ray_sphere_test(start, step, &solid->position, solid->radius) <= 0.0f)
            continue;
        switch (solid->movement) {
        case MOVEMENT_NONE:
            line_start = start;
            line_step = step;
            break;
        case MOVEMENT_POSITION:
            VEC_SUB(local_step, *step, solid->velocity);
            VEC_SUB(offset, *start, solid->position);
            line_start = &offset;
            line_step = &local_step;
            break;
        case MOVEMENT_PLACED:
        case MOVEMENT_FREE:
            mat_push_empty();
            mat_load(&solid->inverse);
            VEC_SUB(local_step, *step, solid->velocity);
            mat_apply(local_step, &local_step);
            translate_back(&solid->position);
            mat_apply(*start, &offset);
            mat_pop();
            line_start = &offset;
            line_step = &local_step;
            break;
        default:
            mat_push_empty();
            mat_load(&solid->inverse);
            mat_apply(*step, &local_step);
            mat_apply(solid->velocity, &local_velocity);
            translate_back(&solid->position);
            mat_apply(*start, &offset);
            mat_load(mat_make_translation(local_velocity.x, local_velocity.y, local_velocity.z));
            mat_multiply(&solid->spin_matrix);
            mat_apply(offset, &turned);
            mat_pop();
            local_step.x += offset.x - turned.x;
            local_step.y += offset.y - turned.y;
            local_step.z += offset.z - turned.z;
            line_start = &offset;
            line_step = &local_step;
            break;
        }

        face = mesh_hit_line_filtered(solid->map, solid->mesh, line_start, line_step, &hit, &time,
                                      ground_filters[filter]);
        if (face && time < best_time) {
            best_time = time;
            nearest_face = face;
            found = solid;
        }
    }

    if (found) {
        switch (found->movement) {
        case MOVEMENT_PLACED:
        case MOVEMENT_FREE:
            mat_push_empty();
            mat_load(&found->matrix);
            mat_apply(nearest_face->normal, normal);
            mat_pop();
            break;
        default:
            *normal = nearest_face->normal;
            break;
        }
        *hit_time = best_time;
        *hit_solid = found;
        return ground_face_surface(nearest_face);
    }
    return 0;
}

s32 ground_hit_sphere(const Vec *start, const Vec *step, f32 radius, s32 filter, Vec *hit, Vec *normal,
    Vec *velocity)
{
    Vec hit_point, direction, back_start, long_step;
    Vec offset, turned, local_step, local_velocity;
    f32 time, best_time;
    Vehicle *solid, *found;
    const MeshFace *face, *nearest_face;
    const Vec *line_start, *line_step;

    rom_bank_select(BANK_COLLISION);
    best_time = ray_miss;
    found = 0;
    nearest_face = 0;
    direction = vec_unit(step);
    back_start = *start;
    ADD_SCALED(back_start, -radius, direction)
    long_step = *step;
    ADD_SCALED(long_step, radius * 2.0f, direction)

    for (solid = vehicle_visible_list; solid; solid = solid->next) {
        if (ray_sphere_test(&back_start, &long_step, &solid->position, solid->radius) <= 0.0f)
            continue;
        switch (solid->movement) {
        case MOVEMENT_NONE:
            line_start = &back_start;
            line_step = &long_step;
            break;
        case MOVEMENT_POSITION:
            VEC_SUB(local_step, long_step, solid->velocity);
            VEC_SUB(offset, back_start, solid->position);
            line_start = &offset;
            line_step = &local_step;
            break;
        case MOVEMENT_PLACED:
        case MOVEMENT_FREE:
            mat_push_empty();
            mat_load(&solid->inverse);
            VEC_SUB(local_step, long_step, solid->velocity);
            mat_apply(local_step, &local_step);
            translate_back(&solid->position);
            mat_apply(back_start, &offset);
            mat_pop();
            line_start = &offset;
            line_step = &local_step;
            break;
        default:
            mat_push_empty();
            mat_load(&solid->inverse);
            mat_apply(long_step, &local_step);
            mat_apply(solid->velocity, &local_velocity);
            translate_back(&solid->position);
            mat_apply(back_start, &offset);
            mat_load(mat_make_translation(local_velocity.x, local_velocity.y, local_velocity.z));
            mat_multiply(&solid->spin_matrix);
            mat_apply(offset, &turned);
            mat_pop();
            local_step.x += offset.x - turned.x;
            local_step.y += offset.y - turned.y;
            local_step.z += offset.z - turned.z;
            line_start = &offset;
            line_step = &local_step;
            break;
        }

        face = mesh_hit_line_filtered(solid->map, solid->mesh, line_start, line_step, &hit_point, &time,
                                      ground_filters[filter]);
        if (face && time < best_time) {
            best_time = time;
            nearest_face = face;
            found = solid;
        }
    }

    if (found) {
        *hit = back_start;
        ADD_SCALED(*hit, best_time, long_step)
        switch (found->movement) {
        case MOVEMENT_NONE:
        case MOVEMENT_POSITION:
            *normal = nearest_face->normal;
            *velocity = found->velocity;
            break;
        case MOVEMENT_PLACED:
        case MOVEMENT_FREE:
            mat_push_empty();
            mat_load(&found->matrix);
            mat_apply(nearest_face->normal, normal);
            mat_pop();
            *velocity = found->velocity;
            break;
        default:
            mat_push_empty();
            mat_load(&found->matrix);
            mat_apply(nearest_face->normal, normal);
            VEC_SUB(offset, *hit, found->position);
            mat_load(&found->spin_matrix);
            mat_apply(offset, &turned);
            mat_pop();
            velocity->x = turned.x - offset.x + found->velocity.x;
            velocity->y = turned.y - offset.y + found->velocity.y;
            velocity->z = turned.z - offset.z + found->velocity.z;
            ADD_SCALED(*hit, 1.0f - best_time, found->velocity)
            break;
        }
        ADD_SCALED(*hit, radius, *normal)
        return ground_face_surface(nearest_face);
    }
    return 0;
}

f32 ground_below(const Vec *start, f32 fall, s32 filter, Vec *normal, Vec *velocity)
{
    Vec ray, hit, offset, turned, local_ray, unused;
    f32 time, best_time;
    Vehicle *solid, *found;
    const MeshFace *face, *nearest_face;
    const Vec *line_start, *line_step;

    ray.x = 0.0f;
    ray.y = fall;
    ray.z = 0.0f;
    if (fall >= -0.001)
        return 0.0f;
    rom_bank_select(BANK_COLLISION);
    best_time = ray_miss;
    found = 0;
    nearest_face = 0;

    for (solid = vehicle_visible_list; solid; solid = solid->next) {
        if (ray_sphere_test(start, &ray, &solid->position, solid->radius) <= 0.0f)
            continue;
        switch (solid->movement) {
        case MOVEMENT_NONE:
            line_start = start;
            line_step = &ray;
            break;
        case MOVEMENT_POSITION:
            VEC_SUB(offset, *start, solid->position);
            line_start = &offset;
            line_step = &ray;
            break;
        case MOVEMENT_PLACED:
        case MOVEMENT_FREE:
        default:
            mat_push_empty();
            mat_load(&solid->inverse);
            mat_apply(ray, &local_ray);
            translate_back(&solid->position);
            mat_apply(*start, &offset);
            mat_pop();
            line_start = &offset;
            line_step = &local_ray;
            break;
        }

        face = mesh_hit_line_filtered(solid->map, solid->mesh, line_start, line_step, &hit, &time,
                                      ground_filters[filter]);
        if (face && time < best_time) {
            best_time = time;
            nearest_face = face;
            found = solid;
        }
    }

    if (found) {
        switch (found->movement) {
        case MOVEMENT_NONE:
            *normal = nearest_face->normal;
            *velocity = found->velocity;
            break;
        case MOVEMENT_POSITION:
            *normal = nearest_face->normal;
            *velocity = found->velocity;
            break;
        case MOVEMENT_PLACED:
        case MOVEMENT_FREE:
            mat_push_empty();
            mat_load(&found->matrix);
            mat_apply(nearest_face->normal, normal);
            mat_pop();
            *velocity = found->velocity;
            break;
        default:
            mat_push_empty();
            mat_load(&found->matrix);
            mat_apply(nearest_face->normal, normal);
            {
                Vec end;

                end = *start;
                end.y += fall * best_time;
                VEC_SUB(offset, end, found->position);
            }
            mat_load(&found->spin_matrix);
            mat_apply(offset, &turned);
            mat_pop();
            velocity->x = turned.x - offset.x + found->velocity.x;
            velocity->y = turned.y - offset.y + found->velocity.y;
            velocity->z = turned.z - offset.z + found->velocity.z;
            break;
        }
        ground_face_surface(nearest_face);
        return fall * (1.0f - best_time);
    }
    return 0.0f;
}

s32 boss_part_hit_line(const Vec *start, const Vec *step, const BossPart *target, f32 *hit_time, Vec *normal)
{
    Vec hit, offset, local_step;
    f32 time;
    const MeshFace *face;

    rom_bank_select(BANK_COLLISION);
    mat_push_empty();
    mat_load(&target->inverse);
    mat_apply(*step, &local_step);
    translate_back(&target->place);
    mat_apply(*start, &offset);
    mat_pop();
    face = mesh_hit_line(target->collision.map, target->collision.mesh, &offset, &local_step, &hit,
        &time);
    if (face) {
        mat_push_empty();
        mat_load(&target->frame);
        mat_apply(face->normal, normal);
        mat_pop();
        *hit_time = time;
        return 1;
    }
    return 0;
}
