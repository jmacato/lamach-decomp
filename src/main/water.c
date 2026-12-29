#include "translate.h"
#include "camera.h"
#include "matrix.h"
#include "model.h"
#include "vector.h"
#include "task.h"
#include "game.h"
#include "enemy.h"
#include "render.h"
#include "rom/culling.h"

#define MAX_POLYGONS 512
#define MAX_CORNERS 2048

typedef struct {
    Task task;
    s32 spare;
    s32 radius;
    s32 size;
    u16 polygon_count;
    u16 corner_count;
    Polygon polygons[MAX_POLYGONS];
    Vec points[MAX_CORNERS];
    Vec normals[MAX_POLYGONS];
    u16 own_corners[MAX_POLYGONS];
    f32 texture_width;
    f32 texture_height;
    f32 wave_length;
    f32 wave_height;
    Vec position;
    u32 time;
} Water;

#define NEAR_SIZE 392
#define NEAR_RADIUS 8234
#define NEAR_TILES 4

#define FAR_SIZE 200
#define FAR_RADIUS 10397
#define FAR_TILE 4.5

#define MODEL_SEA 41
#define SEA_SIZE 4000.0

#define TILE_SIZE 170.0
#define WATER_HEIGHT 70.0f

/* the near water is only drawn while the camera is below this height */
#define NEAR_WATER_LIMIT 300.0

#define COUNT_CORNERS(corners, polygon) { \
    u32 flags = (polygon)->flags; \
    \
    corners = (flags & POLYGON_QUAD) ? 4 : 3; \
    if (flags & 1) \
        corners--; \
    if (flags & 2) \
        corners--; \
    if (flags & 4) \
        corners--; \
    if (flags & 8) \
        corners--; \
}

u32 *water_copy_words(u32 *to, const u32 *from, u32 count)
{
    u32 *next = to;
    u32 i;

    for (i = 0; i < count; i++)
        *next++ = *from++;
    return to;
}

s32 water_count_polygons(const Polygon *polygon)
{
    s32 count = 0;
    const Polygon *last;
    s32 corners;

    do {
        last = polygon;
        COUNT_CORNERS(corners, polygon);
        polygon++;
        polygon = (const Polygon *)((const Vertex *)polygon + corners);
        count++;
    } while (!(last->surface & SURFACE_LAST));
    return count;
}

s32 water_count_corners(const Polygon *polygon)
{
    s32 count = 0;
    const Polygon *last;
    s32 corners;

    do {
        last = polygon;
        COUNT_CORNERS(corners, polygon);
        polygon++;
        polygon = (const Polygon *)((const Vertex *)polygon + corners);
        count += corners;
    } while (!(last->surface & SURFACE_LAST));
    return count;
}

void water_load_model(Water *water, const Polygon *model, s32 radius, s32 size)
{
    static const f32 sizes[8] = { 16.0f, 32.0f, 64.0f, 128.0f, 256.0f, 512.0f, 1024.0f, 2048.0f };
    Polygon *polygon;
    Vec *point;
    Vec *normal;
    Vertex *corner;
    u32 i, j, corners;

    water->radius = radius;
    water->size = size;
    water->wave_length = 3000.0f;
    water->wave_height = 0.5f;

    rom_bank_select(BANK_CULLING);
    water_copy_words((u32 *)water->polygons, (const u32 *)model, size);
    water->polygon_count = water_count_polygons(water->polygons);
    water->corner_count = water_count_corners(water->polygons);

    polygon = water->polygons;
    point = water->points;
    normal = water->normals;
    water->texture_width = sizes[SIZE_WIDTH(polygon->size)];
    water->texture_height = sizes[SIZE_HEIGHT(polygon->size)];
    for (i = 0; i < water->polygon_count; i++) {
        COUNT_CORNERS(corners, polygon);
        polygon->pattern |= PATTERN_MIRROR_V | PATTERN_MIRROR_U;
        corner = POLYGON_VERTICES(polygon);
        water->own_corners[i] = corners;
        for (j = 0; j < corners; j++, corner++, point++, normal++) {
            point->x = (f32)corner->x / 2048.0f;
            point->y = (f32)corner->y / 2048.0f;
            point->z = (f32)corner->z / 2048.0f;
            normal->x = (f32)corner->normal_x / 128.0f;
            normal->y = (f32)corner->normal_y / 128.0f;
            normal->z = (f32)corner->normal_z / 128.0f;
        }
        polygon = (Polygon *)corner;
    }
}

void water_scroll_texture(Polygon *polygon, Vec *points, Vec *normals, const u16 *own_corners, u16 polygons, s32 time)
{
    Vertex *corner;
    s32 i, j;
    s32 now = time * 6;
    s32 last;

    if (time > 0)
        last = (time - 1) * 6;
    else
        last = 0;
    now %= 4096;
    last %= 4096;
    for (i = 0; i < polygons; i++, own_corners++) {
        corner = POLYGON_VERTICES(polygon);
        for (j = 0; j < *own_corners; j++, corner++) {
            corner->u -= last;
            corner->v -= last;
            corner->u += now;
            corner->v += now;
        }
        polygon = (Polygon *)corner;
    }
}

#define UPDATE_WATER(water) { \
    if (!(game_flags & GAME_STOP_SHOTS)) { \
        for (i = 0; i <= 2; i++) \
            AXIS(water->position, i) = (f32)((s32)AXIS(camera.position, i) / 170) * TILE_SIZE; \
        water->time += 256; \
    } \
    water_scroll_texture(water->polygons, water->points, water->normals, water->own_corners, water->polygon_count, \
        water->time >> 8); \
}

void water_near_run(Water *water)
{
    s32 i, j;
    s32 list;
    Matrix unused;

    if (game_flags & GAME_END_EFFECTS) {
        task_delete(water);
        return;
    }
    UPDATE_WATER(water);

    list = shape_upload(water->polygons, NEAR_SIZE);
    if (camera.position.y < NEAR_WATER_LIMIT) {
        for (i = -NEAR_TILES; i <= NEAR_TILES; i++) {
            for (j = -NEAR_TILES; j <= NEAR_TILES; j++) {
                u32 angle;

                angle = water->time
                    + ((i * TILE_SIZE / 2.0 + water->position.x / TILE_SIZE * TILE_SIZE) * TILE_SIZE / 2.0
                    + j * TILE_SIZE / 2.0 + water->position.z / TILE_SIZE * TILE_SIZE);
                mat_push_unit();
                mat_translate(i * TILE_SIZE + water->position.x / TILE_SIZE * TILE_SIZE, WATER_HEIGHT,
                    j * TILE_SIZE + water->position.z / TILE_SIZE * TILE_SIZE);
                mat_scale(1.0f, (sin_angle(angle) + 1.0) * 0.4 + 1.0, 1.0f);
                node_draw_model(list, NEAR_RADIUS, 0);
                mat_pop();
            }
        }
    }
}

void water_far_run(Water *water)
{
    s32 i, j;
    s32 list;
    Matrix unused;

    if (game_flags & GAME_END_EFFECTS) {
        task_delete(water);
        return;
    }
    UPDATE_WATER(water);

    list = shape_upload(water->polygons, FAR_SIZE);
    for (i = -3; i <= 2; i++) {
        for (j = -3; j <= 2; j++) {
            u32 angle;

            if ((i < -1 || i > 1) || (j < -1 || j > 1) || camera.position.y >= NEAR_WATER_LIMIT) {
                angle = water->time + ((i * TILE_SIZE / 2.0 + water->position.x) * TILE_SIZE / 2.0
                    + j * TILE_SIZE / 2.0 + water->position.z);
                mat_push_unit();
                mat_translate(i * TILE_SIZE * FAR_TILE + water->position.x + TILE_SIZE / 2.0, WATER_HEIGHT,
                    j * TILE_SIZE * FAR_TILE + water->position.z + TILE_SIZE / 2.0);
                mat_scale(1.0f, (sin_angle(angle) + 1.0) * 0.4 + 1.0, 1.0f);
                node_draw_model(list, FAR_RADIUS, 0);
                mat_pop();
            }
        }
    }

    for (i = -3; i <= 3; i++) {
        for (j = -3; j <= 3; j++) {
            if (i || j || camera.position.y >= NEAR_WATER_LIMIT) {
                mat_push_unit();
                mat_translate(i * SEA_SIZE, WATER_HEIGHT + 0.1f, j * SEA_SIZE);
                model_draw_far(MODEL_SEA);
                mat_pop();
            }
        }
    }
}

void water_far_create(const Vec *position)
{
    Water *water = (Water *)task_create_last(sizeof(Water), water_far_run);

    if (water) {
        water->position = *position;
        water->time = 0;
        rom_bank_select(BANK_CULLING);
        water_load_model(water, alcatraz_water_1, FAR_RADIUS, FAR_SIZE);
    }
}

void water_near_create(const Vec *position)
{
    Water *water = (Water *)task_create_last(sizeof(Water), water_near_run);

    if (water) {
        water->position = *position;
        water->time = 0;
        rom_bank_select(BANK_CULLING);
        water_load_model(water, alcatraz_water_0, NEAR_RADIUS, NEAR_SIZE);
    }
}
