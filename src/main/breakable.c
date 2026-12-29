#include "translate.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "vehicle.h"
#include "task.h"
#include "heap.h"
#include "game.h"
#include "model.h"
#include "ai.h"
#include "draw.h"
#include "effect.h"
#include "player.h"
#include "render.h"
#include "shot.h"
#include "sound.h"
#include "view.h"
#include "vector.h"

typedef struct {
    u16 count;
    u16 state;
    Vec position;
    Vec speed;
    Angles16 angle;
    Angles16 spin;
    f32 x[4];
    f32 y[4];
    f32 z[4];
} Piece;

typedef struct {
    Memory *next;
    s32 address;
    s32 model_radius;
    s32 size;
    s32 shape;
    u16 count;
    u16 state;
    u16 type;
    Vec origin;
    Vec power;
    Vec turn;
    f32 radius;
    f32 growth;
    f32 limit;
    f32 alpha;
    u16 frame;
    Polygon *polygons;
    Piece *pieces;
    const ShapeMap *map;
    const MeshFace *faces;
} Breakable;

typedef struct {
    Memory *next;
    s32 address;
    s32 model_radius;
    s32 size;
    s32 broken_size;
    u16 count;
    u16 state;
    u16 polygon_count;
    u16 vertex_count;
    f32 alpha;
    Polygon *polygons;
    Polygon *broken;
    Piece *pieces;
    Vec *vertices;
    Vec *normals;
    u16 *counts;
    f32 u, v;
    const ShapeMap *vehicle_map;
    const MeshFace *vehicle_mesh;
    const ShapeMap *map;
    const MeshFace *faces;
} Window;

typedef struct {
    Memory *next;
    s32 shape;
    s32 size;
    u16 count;
    u16 state;
    Vec normal;
    Polygon *polygons;
    Piece *pieces;
    f32 alpha;
    const ShapeMap *vehicle_map;
    const MeshFace *vehicle_mesh;
    const ShapeMap *map;
    const MeshFace *faces;
    u8 pad[24];
} Pane;

typedef struct {
    Memory *next;
    s32 address;
    s32 model_radius;
    s32 size;
    u16 polygon_count;
    u16 vertex_count;
    Polygon *polygons;
    Vec *vertices;
    Vec *normals;
    u16 *counts;
    f32 u, v;
    f32 distance;
    f32 cosine;
    s32 (*ready)(void);
    u8 pad[8];
} Mirror;

typedef struct {
    Vec position;
    Vec speed;
    Angles16 angle;
    Angles16 spin;
    u16 state;
    s32 shape;
    s32 model_radius;
} Fragment;

typedef struct {
    Memory *next;
    Vec position;
    Angles16 angle;
    f32 pad1[2];
    Vec start;
    Angles16 start_angle;
    f32 pad2[2];
    u16 count;
    u16 state;
    u16 step;
    f32 time;
    f32 last;
    f32 speed;
    Fragment *parts;
    const ShapeMap *map;
    const MeshFace *faces;
    s32 (*ready)(void);
} Tower;

typedef struct {
    Job job;
    u16 frame;
    Vec position;
    Vec size;
    Vec growth;
} Effect;

extern s32 shape_upload(void *data, s32 size);
extern void explosion_create();

void breakable_break(Vehicle *vehicle, Vec origin, Vec power, Vec turn, f32 alpha);

#define MODEL_TOWER 4111
#define MODEL_TOWER_BASE 4112

/* states of the objects */
enum { WHOLE, BROKEN, GONE };

/* states of a piece */
enum { PIECE_RESTS, PIECE_FLIES, PIECE_LIES };
#define PIECE_BOUNCED 0x8000

#define TOWER_X -1130.0f
#define TOWER_Y -3200.0f
#define TOWER_Z 5200.0f

#define STEP_TIME 0.07
#define NO_BLAST 1000.0f
#define LAST_STEP 2000.0f

static const f32 unit = 2048.0f;
static const f32 glass_break_range = 75.0f;
static const f32 piece_gravity = -0.030491138f;
static const f32 glass_min_alpha = 0.01f;
static const Vec no_speed = { 0.0f, 0.0f, 0.0f };
static const Angles16 no_spin = { 0, 0, 0 };

Vec breakable_up = { 0.0f, 1.0f, 0.0f };

#define SIGN(x) ((x) < 0.0f ? -1.0f : 1.0f)

#define OPACITY(alpha) ((alpha) <= 1.0f ? ((u32)((alpha) * 31.0f) & 63) << 18 : MODE_ALPHA)

/* A polygon takes over up to 4 vertices of the one before. */
#define COUNT_VERTICES(count, flags) \
    count = (flags) & POLYGON_QUAD ? 4 : 3; \
    if ((flags) & 1) \
        count--; \
    if ((flags) & 2) \
        count--; \
    if ((flags) & 4) \
        count--; \
    if ((flags) & 8) \
        count--

#define LOAD_PIECE(piece, vertex, count) \
{ \
    f32 x, y, z, corners; \
    Vec corner; \
\
    z = 0.0f; \
    y = 0.0f; \
    x = 0.0f; \
    for (j = 0; j < count; j++, vertex++) { \
        f32 vx = vertex->x; \
        f32 vy = vertex->y; \
        f32 vz = vertex->z; \
\
        mat_apply_xyz(vx / unit, vy / unit, vz / unit, &corner.x, &corner.y, &corner.z); \
        piece->x[j] = corner.x; \
        piece->y[j] = corner.y; \
        piece->z[j] = corner.z; \
        x += piece->x[j]; \
        y += piece->y[j]; \
        z += piece->z[j]; \
    } \
    corners = count; \
    x /= corners; \
    y /= corners; \
    z /= corners; \
    piece->position.x = x; \
    piece->position.y = y; \
    piece->position.z = z; \
    for (j = 0; j < count; j++) { \
        piece->x[j] -= x; \
        piece->y[j] -= y; \
        piece->z[j] -= z; \
    } \
    piece->speed.x = piece->speed.y = piece->speed.z = 0.0f; \
    piece->angle.x = piece->angle.y = piece->angle.z = 0; \
    piece->spin.x = piece->spin.y = piece->spin.z = 0; \
}

#define LOAD_VERTICES(vertex, count, point, normal) \
{ \
    for (j = 0; j < count; j++, vertex++, point++, normal++) { \
        point->x = (f32)vertex->x / unit; \
        point->y = (f32)vertex->y / unit; \
        point->z = (f32)vertex->z / unit; \
        normal->x = (f32)vertex->normal_x / 128.0f; \
        normal->y = (f32)vertex->normal_y / 128.0f; \
        normal->z = (f32)vertex->normal_z / 128.0f; \
    } \
}

#define MOVE_VERTICES(piece, vertex, corner) \
{ \
    mat_unit(); \
    TRANSLATE(piece->position); \
    ROTATE_ZYX(piece->angle); \
    for (j = 0; j < piece->count; j++, vertex++) { \
        mat_apply_xyz(piece->x[j], piece->y[j], piece->z[j], &corner.x, &corner.y, &corner.z); \
        vertex->x = corner.x * unit; \
        vertex->y = corner.y * unit; \
        vertex->z = corner.z * unit; \
    } \
}

#define BOUNCE(piece, face, hit, time, center, loss) \
{ \
    factor = VEC_DOT(piece->speed, face->normal) * -2.0f; \
    piece->speed.x = (factor * face->normal.x + piece->speed.x) * loss; \
    piece->speed.y = (factor * face->normal.y + piece->speed.y) * loss; \
    piece->speed.z = (factor * face->normal.z + piece->speed.z) * loss; \
    factor = 1.0f - time; \
    piece->position.x = factor * piece->speed.x + hit.x - center.x; \
    piece->position.y = factor * piece->speed.y + hit.y - center.y; \
    piece->position.z = factor * piece->speed.z + hit.z - center.z; \
    VEC_INC(piece->angle, piece->spin); \
    piece->speed.y += piece_gravity; \
}

#define FLY(piece, drag) \
{ \
    VEC_INC(piece->position, piece->speed); \
    VEC_INC(piece->angle, piece->spin); \
    piece->speed.x *= drag; \
    piece->speed.z *= drag; \
    piece->speed.y += piece_gravity; \
}

#define SCATTER(piece) \
{ \
    piece->speed.x = break_random() * SIGN(piece->position.x) * 1.2f + 0.5f; \
    piece->speed.y = break_random() * SIGN(piece->position.y) * 0.2f + 0.2f; \
    piece->speed.z = break_random() * -1.2f + 0.5f; \
    piece->spin.x = random_range(-1820, 1820); \
    piece->spin.y = random_range(-1820, 1820); \
    piece->spin.z = random_range(-1820, 1820); \
}

f32 break_random(void)
{
    return random_next() / 32768.0f;
}

static __inline__ f32 spread(void)
{
    return break_random() * 0.7f + 0.3f;
}

s32 polygon_list_count(Polygon *polygon)
{
    s32 count = 0;
    Polygon *last;
    u32 corners;

    do {
        last = polygon;
        COUNT_VERTICES(corners, polygon->flags);
        SKIP_POLYGON(polygon, corners);
        count++;
    } while (!(last->surface & SURFACE_LAST));
    return count;
}

s32 polygon_list_vertex_count(Polygon *polygon)
{
    s32 count = 0;
    Polygon *last;
    u32 corners;

    do {
        last = polygon;
        COUNT_VERTICES(corners, polygon->flags);
        SKIP_POLYGON(polygon, corners);
        count += corners;
    } while (!(last->surface & SURFACE_LAST));
    return count;
}

Polygon *polygon_list_copy(const s32 *from, u32 count)
{
    s32 *copy = heap_alloc(count * sizeof(s32));
    s32 *to = copy;
    u32 i;

    for (i = 0; i < count; i++)
        *to++ = *from++;
    return (Polygon *)copy;
}

#define LAST_FRAME 1000
#define FRAME_GROWS 0x8000

static const s32 frames[] = { LAST_FRAME };

void vehicle_mark_removed(Vehicle *vehicle)
{
    vehicle->flags |= VEHICLE_DELETE;
}

void break_effect_update(Effect *effect)
{
    s32 frame = effect->frame;

    if (frames[frame & 0x7FFF] != LAST_FRAME) {
        if (frame & FRAME_GROWS) {
            effect->frame = frame + 1;
            VEC_INC(effect->size, effect->growth);
            effect->frame &= 0x7FFF;
        }
    } else {
        vehicle_mark_removed((Vehicle *)effect);
    }
}

void break_effect_draw(Effect *effect)
{
}

void break_effect_create(Vec *position, Vec *growth)
{
    Effect *effect = job_create_last(sizeof(Effect));

    effect->job.update = break_effect_update;
    effect->job.draw = break_effect_draw;
    effect->position = *position;
    effect->growth = *growth;
    effect->size.x = effect->size.y = effect->size.z = 1.0f;
    effect->frame = 0;
}

void breakable_load(Vehicle *vehicle, const Polygon *polygons, s32 size)
{
    Breakable *object;
    Polygon *polygon;
    Vertex *vertex;
    Piece *piece;
    u32 count, i, j;

    rom_bank_select(BANK_CULLING);
    object = vehicle->task.memory;
    object->polygons = polygon_list_copy((const s32 *)polygons, size);
    object->count = polygon_list_count(object->polygons);
    object->pieces = heap_alloc(object->count * sizeof(Piece));
    polygon = object->polygons;
    piece = object->pieces;
    for (i = 0; i < object->count; i++, piece++) {
        COUNT_VERTICES(count, polygon->flags);
        polygon->surface |= SURFACE_DOUBLE_SIDED;
        vertex = POLYGON_VERTICES(polygon);
        piece->count = count;
        piece->state = PIECE_RESTS;
        LOAD_PIECE(piece, vertex, count);
        polygon = NEXT_POLYGON(vertex);
    }
}

void breakable_update(Vehicle *vehicle)
{
    Breakable *object = vehicle->task.memory;
    Vec work, position, hit;

    if (object) {
        switch (object->state) {
        case WHOLE:
            if (vehicle->health <= 0) {
                static const Vec turn = { 8.0f, 8.0f, 8.0f };
                static const Vec power = { 1.6f, 1.6f, 1.6f };
                Vec zero = { 0.0f, 0.0f, 0.0f };
                Vec place, unused;
                Vec up = { 0.0f, 1.0f, 0.0f };

                breakable_break(vehicle, zero, power, turn, 3.0f);
                switch (object->type) {
                case BREAKABLE_EXPLODE:
                case BREAKABLE_EXPLODE_KEEP:
                    VEC_ADD(place, vehicle->position, object->origin);
                    blast_create(&vehicle->position, 8, 40.0f, 60.0f, vehicle->player);
                    explosion_create(&place, &up, 1.0);
                    sound_play(SE_CAR_EXPLOSION);
                    smoke_column_create(&vehicle->position, &breakable_up,
                        (f32)random_range(0, 100) / 300.0 + 0.8,
                        2100);
                    score_add(vehicle->player, 100, &vehicle->position);
                    break;
                case BREAKABLE_BREAK:
                case BREAKABLE_BREAK_KEEP:
                    sound_play(SE_GLASS_BREAK);
                    score_add(vehicle->player, 80, &vehicle->position);
                    break;
                }
                vehicle->map = 0;
                vehicle->mesh = 0;
            }
            break;
        case BROKEN: {
            Polygon *polygon;
            Vertex *vertex;
            Piece *piece;
            const MeshFace *face;
            u32 opacity, i, j;
            s32 visible;
            f32 radius, x, y, z, factor, time;

            opacity = OPACITY(object->alpha);
            visible = view_has_point_or_near(&vehicle->position, 0.0f, 50.0f);
            mat_push();
            rom_bank_select(BANK_COLLISION);
            vehicle->rotation.x = vehicle->rotation.y = vehicle->rotation.z = 0;
            polygon = object->polygons;
            piece = object->pieces;
            radius = object->radius * object->radius;
            for (i = 0; i < object->count; i++) {
                if ((polygon->mode & MODE_ALPHA) > opacity)
                    polygon->mode = (polygon->mode & ~MODE_ALPHA) | opacity;
                vertex = POLYGON_VERTICES(polygon);
                x = piece->position.x - object->origin.x;
                y = piece->position.y - object->origin.y;
                z = piece->position.z - object->origin.z;
                switch ((u8)piece->state) {
                case PIECE_RESTS:
                    work.x = x * x;
                    work.y = y * y;
                    work.z = z * z;
                    if (work.x + work.z < radius && object->origin.y <= piece->position.y) {
                        MOVE_VERTICES(piece, vertex, position);
                    } else {
                        vertex += piece->count;
                    }
                    if (work.x + work.y + work.z < radius) {
                        piece->speed.x += spread() * object->power.x * SIGN(x);
                        piece->speed.y += spread() * object->power.y * SIGN(y);
                        piece->speed.z += spread() * object->power.z * SIGN(z);
                        piece->state = PIECE_FLIES;
                    }
                    break;
                case PIECE_FLIES:
                    if (visible) {
                        MOVE_VERTICES(piece, vertex, work);
                    }
                    VEC_ADD(position, piece->position, vehicle->position);
                    work.x = piece->speed.x;
                    work.y = piece->speed.y;
                    work.z = piece->speed.z;
                    if ((i & 1) == (object->frame & 1) && object->map
                            && (face = mesh_hit_line_simple(object->map, object->faces, &position,
                                &work, &hit, &time))) {
                        BOUNCE(piece, face, hit, time, vehicle->position, 0.7f);
                        piece->state |= PIECE_BOUNCED;
                    } else {
                        FLY(piece, 0.98);
                    }
                    break;
                case PIECE_LIES:
                    vertex += piece->count;
                    break;
                }
                polygon = NEXT_POLYGON(vertex);
                piece++;
            }
            mat_pop();
            object->radius += object->growth;
            object->frame++;
            if (object->alpha == float_zero) {
                object->state = GONE;
                if (object->type != BREAKABLE_BREAK_KEEP && object->type != BREAKABLE_EXPLODE_KEEP)
                    vehicle_mark_removed(vehicle);
            }
            object->alpha -= FRAME_SECONDS;
            if (object->alpha < float_zero)
                object->alpha = float_zero;
            break;
        }
        case GONE:
            break;
        }
    }
}

void breakable_draw(Vehicle *vehicle)
{
    Breakable *object = vehicle->task.memory;
    s32 model_radius;

    if (object == 0 || object->state == GONE)
        return;
    model_radius = object->model_radius;
    switch (object->state) {
    case WHOLE:
        object->address = object->shape;
        if (!view_has_point_or_near(&vehicle->position, -0.75f, 50.0f))
            return;
        break;
    case BROKEN:
        if (!view_has_point_or_near(&vehicle->position, 0.0f, 50.0f))
            return;
        object->address = shape_upload(object->polygons, object->size);
        model_radius = 0;
        break;
    }
    if (model_limit) {
        mat_push();
        TRANSLATE(vehicle->position);
        ROTATE_ZYX(vehicle->rotation);
        node_draw_model(object->address, model_radius, 0);
        mat_pop();
    }
}

void breakable_break(Vehicle *vehicle, Vec origin, Vec power, Vec turn, f32 alpha)
{
    Breakable *object = vehicle->task.memory;
    Piece *piece;
    s32 i;

    if (object == 0)
        return;
    object->alpha = alpha;
    object->origin = origin;
    object->radius = float_zero;
    object->power = power;
    object->frame = 0;
    object->growth = 1.5f;
    VEC_MUL(object->turn, turn, 2);
    object->limit = break_random() * 0.5f + 1.0f;
    object->state = BROKEN;
    piece = object->pieces;
    for (i = 0; i < object->count; piece++, i++) {
        piece->spin.x = (break_random() - 0.5f) * object->turn.x * 32768.0 / 180.0;
        piece->spin.y = (break_random() - 0.5f) * object->turn.y * 32768.0 / 180.0;
        piece->spin.z = (break_random() - 0.5f) * object->turn.z * 32768.0 / 180.0;
    }
}

void breakable_start(Vehicle *vehicle)
{
}

void breakable_stop(Vehicle *vehicle)
{
    Breakable *object = vehicle->task.memory;

    if (object) {
        if (object->pieces)
            heap_free(object->pieces);
        if (object->polygons)
            heap_free(object->polygons);
    }
}

Vehicle *breakable_init(Vehicle *vehicle, s32 shape, const Polygon *polygons, s32 model_radius, s32 size, s32 type,
    const ShapeMap *map, const MeshFace *faces)
{
    Breakable *object = heap_alloc(sizeof(Breakable));

    object->next = 0;
    vehicle->task.memory = object;
    object->shape = shape;
    object->model_radius = model_radius;
    object->size = size;
    object->state = WHOLE;
    object->type = type;
    mat_push_unit();
    ROTATE_ZYX(vehicle->rotation);
    breakable_load(vehicle, polygons, size);
    mat_pop();
    object->map = map;
    object->faces = faces;
    return vehicle;
}

void glass_window_load(Vehicle *vehicle, const Polygon *polygons, s32 size, const Polygon *broken, s32 broken_size)
{
    static const f32 sizes[] = { 16.0f, 32.0f, 64.0f, 128.0f, 256.0f, 512.0f, 1024.0f, 2048.0f };
    Window *window;
    Polygon *polygon;
    Vertex *vertex;
    Piece *piece;
    Vec *point, *normal;
    u32 i, j, count;

    rom_bank_select(BANK_CULLING);
    window = vehicle->task.memory;
    window->polygons = polygon_list_copy((const s32 *)polygons, size);
    window->polygon_count = polygon_list_count(window->polygons);
    window->vertex_count = polygon_list_vertex_count(window->polygons);
    window->vertices = heap_alloc(window->vertex_count * sizeof(Vec));
    window->normals = heap_alloc(window->vertex_count * sizeof(Vec));
    window->counts = heap_alloc(window->polygon_count * sizeof(u16));
    window->broken = polygon_list_copy((const s32 *)broken, broken_size);
    window->count = polygon_list_count(window->broken);
    window->pieces = heap_alloc(window->count * sizeof(Piece));
    polygon = window->broken;
    piece = window->pieces;
    for (i = 0; i < window->count; i++, piece++) {
        COUNT_VERTICES(count, polygon->flags);
        polygon->surface |= SURFACE_DOUBLE_SIDED;
        vertex = POLYGON_VERTICES(polygon);
        piece->count = count;
        LOAD_PIECE(piece, vertex, count);
        polygon = NEXT_POLYGON(vertex);
    }
    polygon = window->polygons;
    point = window->vertices;
    normal = window->normals;
    window->u = sizes[SIZE_WIDTH(polygon->size)];
    window->v = sizes[SIZE_HEIGHT(polygon->size)];
    for (i = 0; i < window->polygon_count; i++) {
        COUNT_VERTICES(count, polygon->flags);
        vertex = POLYGON_VERTICES(polygon);
        window->counts[i] = count;
        LOAD_VERTICES(vertex, count, point, normal);
        polygon = NEXT_POLYGON(vertex);
    }
}

void glass_window_update(Vehicle *vehicle)
{
    Window *window = vehicle->task.memory;
    Piece *piece;
    Polygon *polygon;
    Vertex *vertex;
    const MeshFace *face;
    u32 opacity, i, j;
    f32 factor, time;
    Vec work, position, hit;

    if (window) {
        opacity = OPACITY(window->alpha);
        switch (window->state) {
        case WHOLE:
            if (vehicle->health <= 0) {
                window->state = BROKEN;
                piece = window->pieces;
                for (i = 0; i < window->count; i++, piece++) {
                    SCATTER(piece);
                }
                window->alpha = 3.0f;
                vehicle->map = 0;
                vehicle->mesh = 0;
                sound_play(SE_WINDOW_BREAK);
            } else {
                if (vec_distance_squared(&vehicle->position, &player_position) < 250000.0f
                        && view_has_point(&vehicle->position, -0.8f)) {
                    vehicle->map = window->vehicle_map;
                    vehicle->mesh = window->vehicle_mesh;
                } else {
                    vehicle->map = 0;
                    vehicle->mesh = 0;
                }
                mesh_reflect_view(window->polygons, window->vertices, window->normals, window->counts,
                    &vehicle->position, (Angles16 *)&vehicle->rotation, window->polygon_count,
                    window->vertex_count, window->u, window->v, -2.0f);
            }
            break;
        case BROKEN:
            mat_push();
            rom_bank_select(BANK_COLLISION);
            vehicle->rotation.x = vehicle->rotation.y = vehicle->rotation.z = 0;
            polygon = window->broken;
            piece = window->pieces;
            for (i = 0; i < window->count; i++) {
                if ((polygon->mode & MODE_ALPHA) > opacity)
                    polygon->mode = (polygon->mode & ~MODE_ALPHA) | opacity;
                vertex = POLYGON_VERTICES(polygon);
                MOVE_VERTICES(piece, vertex, work);
                VEC_ADD(position, piece->position, vehicle->position);
                work.x = piece->speed.x;
                work.y = piece->speed.y;
                work.z = piece->speed.z;
                if (window->map && (face = mesh_hit_line(window->map, window->faces, &position, &work, &hit,
                        &time))) {
                    BOUNCE(piece, face, hit, time, vehicle->position, 0.6f);
                } else {
                    FLY(piece, 0.97);
                }
                polygon = NEXT_POLYGON(vertex);
                piece++;
            }
            mat_pop();
            if (window->alpha == float_zero) {
                window->state = GONE;
                vehicle_mark_removed(vehicle);
            }
            break;
        }
        window->alpha -= FRAME_SECONDS;
        if (window->alpha < float_zero)
            window->alpha = float_zero;
    }
}

void glass_window_draw(Vehicle *vehicle)
{
    Window *window = vehicle->task.memory;
    s32 model_radius;

    if (window == 0)
        return;
    model_radius = window->model_radius;
    if (window->state == WHOLE) {
        window->address = shape_upload(window->polygons, window->size);
        if (!view_has_point(&vehicle->position, -0.8f))
            return;
    } else {
        window->address = shape_upload(window->broken, window->broken_size);
        model_radius = 0;
    }
    if (model_limit) {
        mat_push();
        TRANSLATE(vehicle->position);
        ROTATE_ZYX(vehicle->rotation);
        node_draw_model(window->address, model_radius, 0);
        mat_pop();
    }
}

void glass_window_start(Vehicle *vehicle)
{
}

void glass_window_stop(Vehicle *vehicle)
{
    Window *window = vehicle->task.memory;

    if (window) {
        if (window->pieces)
            heap_free(window->pieces);
        if (window->broken)
            heap_free(window->broken);
        if (window->counts)
            heap_free(window->counts);
        if (window->normals)
            heap_free(window->normals);
        if (window->vertices)
            heap_free(window->vertices);
        if (window->polygons)
            heap_free(window->polygons);
    }
}

Vehicle *glass_window_init(Vehicle *vehicle, const Polygon *polygons, const Polygon *broken, s32 model_radius,
    s32 size, s32 broken_size, const ShapeMap *vehicle_map, const MeshFace *vehicle_mesh, const ShapeMap *map,
    const MeshFace *faces)
{
    Window *window = heap_alloc(sizeof(Window));

    window->next = 0;
    vehicle->task.memory = window;
    window->model_radius = model_radius;
    window->size = size;
    window->broken_size = broken_size;
    window->state = WHOLE;
    mat_push_unit();
    ROTATE_ZYX(vehicle->rotation);
    glass_window_load(vehicle, polygons, size, broken, broken_size);
    mat_pop();
    window->vehicle_map = vehicle_map;
    window->vehicle_mesh = vehicle_mesh;
    window->map = map;
    window->faces = faces;
    return vehicle;
}

void glass_pane_load(Vehicle *vehicle, const Polygon *polygons, s32 size)
{
    static const f32 sizes[] = { 16.0f, 32.0f, 64.0f, 128.0f, 256.0f, 512.0f, 1024.0f, 2048.0f };
    Pane *pane;
    Polygon *polygon;
    Vertex *vertex;
    Piece *piece;
    u32 count, i, j;

    rom_bank_select(BANK_CULLING);
    pane = vehicle->task.memory;
    pane->polygons = polygon_list_copy((const s32 *)polygons, size);
    pane->count = polygon_list_count(pane->polygons);
    pane->pieces = heap_alloc(pane->count * sizeof(Piece));
    polygon = pane->polygons;
    piece = pane->pieces;
    for (i = 0; i < pane->count; i++, piece++) {
        COUNT_VERTICES(count, polygon->flags);
        polygon->surface |= SURFACE_DOUBLE_SIDED;
        vertex = POLYGON_VERTICES(polygon);
        piece->count = count;
        LOAD_PIECE(piece, vertex, count);
        polygon = NEXT_POLYGON(vertex);
    }
}

void glass_pane_update(Vehicle *vehicle)
{
    Pane *pane = vehicle->task.memory;
    Piece *piece;
    Polygon *polygon;
    Vertex *vertex;
    const MeshFace *face;
    u32 opacity, i, j;
    f32 factor, time;
    Vec work, position, hit;

    if (pane == 0)
        return;
    opacity = OPACITY(pane->alpha);
    switch (pane->state) {
    case WHOLE:
        if (vehicle->health <= 0) {
            pane->state = BROKEN;
            piece = pane->pieces;
            for (i = 0; i < pane->count; i++, piece++) {
                SCATTER(piece);
            }
            pane->alpha = 3.0f;
            vehicle->map = 0;
            vehicle->mesh = 0;
            sound_play(SE_WINDOW_BREAK);
        } else {
            VEC_SUB(work, vehicle->position, player_position);
            if (VEC_DOT(pane->normal, work) < 0.0f) {
                factor = VEC_DOT(work, work);
                if (factor < 1000000.0f && view_has_point(&vehicle->position, -0.8f)) {
                    vehicle->map = pane->vehicle_map;
                    vehicle->mesh = pane->vehicle_mesh;
                } else {
                    vehicle->map = 0;
                    vehicle->mesh = 0;
                }
            }
        }
        break;
    case BROKEN:
        mat_push();
        rom_bank_select(BANK_COLLISION);
        vehicle->rotation.x = vehicle->rotation.y = vehicle->rotation.z = 0;
        polygon = pane->polygons;
        piece = pane->pieces;
        for (i = 0; i < pane->count; piece++, i++) {
            if ((polygon->mode & MODE_ALPHA) > opacity)
                polygon->mode = (polygon->mode & ~MODE_ALPHA) | opacity;
            vertex = POLYGON_VERTICES(polygon);
            MOVE_VERTICES(piece, vertex, work);
            VEC_ADD(position, piece->position, vehicle->position);
            work.x = piece->speed.x;
            work.y = piece->speed.y;
            work.z = piece->speed.z;
            if (pane->map && (face = mesh_hit_line(pane->map, pane->faces, &position, &work, &hit, &time))) {
                BOUNCE(piece, face, hit, time, vehicle->position, 0.6f);
            } else {
                FLY(piece, 0.97);
            }
            polygon = NEXT_POLYGON(vertex);
        }
        mat_pop();
        if (pane->alpha == float_zero) {
            pane->state = GONE;
            vehicle_mark_removed(vehicle);
        }
        break;
    }
    pane->alpha -= FRAME_SECONDS;
    if (pane->alpha < float_zero)
        pane->alpha = float_zero;
}

void glass_pane_draw(Vehicle *vehicle)
{
    Pane *pane = vehicle->task.memory;
    Vec offset;

    if (pane == 0)
        return;
    if (pane->state == WHOLE) {
        VEC_SUB(offset, vehicle->position, player_position);
        if (VEC_DOT(pane->normal, offset) < 0.0f && view_has_point(&vehicle->position, -0.8f)) {
            mat_push();
            TRANSLATE(vehicle->position);
            ROTATE_ZYX(vehicle->rotation);
            model_draw(pane->shape);
            mat_pop();
        }
    } else if (model_limit) {
        mat_push();
        TRANSLATE(vehicle->position);
        ROTATE_ZYX(vehicle->rotation);
        node_draw_model(shape_upload(pane->polygons, pane->size), 0, 0);
        mat_pop();
    }
}

void glass_pane_stop(Vehicle *vehicle)
{
    Pane *pane = vehicle->task.memory;

    if (pane) {
        if (pane->pieces)
            heap_free(pane->pieces);
        if (pane->polygons)
            heap_free(pane->polygons);
    }
}

Vehicle *glass_pane_init(Vehicle *vehicle, s32 shape, const Polygon *polygons, s32 size, const ShapeMap *vehicle_map,
    const MeshFace *vehicle_mesh, const ShapeMap *map, const MeshFace *faces)
{
    static const Vec forward = { 0.0f, 0.0f, -1.0f };
    Pane *pane = heap_alloc(sizeof(Pane));

    pane->next = 0;
    vehicle->task.memory = pane;
    pane->size = size;
    pane->shape = shape;
    pane->state = WHOLE;
    mat_push_unit();
    ROTATE_ZYX(vehicle->rotation);
    mat_apply(forward, &pane->normal);
    glass_pane_load(vehicle, polygons, size);
    mat_pop();
    pane->vehicle_map = vehicle_map;
    pane->vehicle_mesh = vehicle_mesh;
    pane->map = map;
    pane->faces = faces;
    return vehicle;
}

Vehicle *yosemite_tower_start(Vehicle *vehicle)
{
    static const Vec position = { TOWER_X, TOWER_Y, TOWER_Z };
    static const Angles16 angle = { 0, 0, 0 };
    static const Vec start = { TOWER_X, TOWER_Y, TOWER_Z };
    static const Angles16 start_angle = { 0, 0, 0 };
    Tower *tower = heap_alloc(sizeof(Tower));

    tower->next = 0;
    vehicle->task.memory = tower;
    tower->count = 0;
    tower->state = WHOLE;
    tower->parts = 0;
    tower->position = position;
    tower->angle = angle;
    tower->start = start;
    tower->start_angle = start_angle;
    tower->map = 0;
    tower->faces = 0;
    tower->ready = 0;
    return vehicle;
}

void yosemite_tower_stop(Vehicle *vehicle)
{
    Tower *tower = vehicle->task.memory;

    heap_free(tower->parts);
}

void yosemite_tower_update(Vehicle *vehicle)
{
    /* heights of the blasts that break the parts, one for each step */
    static const f32 heights[] = {
        350.0f, 330.0f, 310.0f, 290.0f, 270.0f, 250.0f, NO_BLAST, 230.0f, 210.0f, 190.0f, NO_BLAST, 170.0f,
        150.0f, 130.0f, 110.0f, 90.0f, 70.0f, 50.0f, NO_BLAST, 30.0f, 10.0f, -10.0f, -30.0f, -50.0f, NO_BLAST,
        -70.0f, -90.0f, NO_BLAST, -110.0f, NO_BLAST, -130.0f, -150.0f, NO_BLAST, -170.0f, -190.0f, -210.0f,
        -230.0f, NO_BLAST, -250.0f, -270.0f, -290.0f, -310.0f, NO_BLAST, -330.0f, -350.0f, -370.0f, -390.0f,
        NO_BLAST, -410.0f, -430.0f, -440.0f, NO_BLAST, LAST_STEP
    };
    Tower *tower = vehicle->task.memory;
    Fragment *part;
    s32 i, blast, step;
    Vec offset, center, size;

    switch (tower->state) {
    case WHOLE:
        if (tower->ready && tower->ready()) {
            tower->state = BROKEN;
            for (part = tower->parts, i = 0; i < tower->count; i++, part++) {
                part->state = PIECE_RESTS;
                part->speed = no_speed;
                part->spin = no_spin;
            }
            tower->time = tower->speed = float_zero;
            tower->last = -1.0f;
            tower->step = 0;
        }
        break;
    case BROKEN:
        step = tower->time / STEP_TIME;
        blast = 0;
        if (step != (s32)(tower->last / STEP_TIME)) {
            step = tower->step;
            if (heights[step] < LAST_STEP) {
                if (heights[step] < NO_BLAST) {
                    offset.x = break_random() * 100.0f - 50.0f;
                    offset.z = break_random() * 100.0f - 50.0f;
                    center.x = tower->position.x + offset.x + (offset.x < 0.0f ? -60.0f : 60.0f);
                    center.y = tower->position.y + heights[step] + 1200.0f;
                    center.z = tower->position.z + offset.z + (offset.z < 0.0f ? -60.0f : 60.0f);
                    size.x = size.y = size.z = break_random() * 0.3 + 0.9f;
                    blast = 1;
                }
                tower->step++;
            }
        }
        for (part = tower->parts, i = 0; i < tower->count; i++, part++) {
            switch (part->state) {
            case PIECE_RESTS:
                if (blast) {
                    offset.x = part->position.x;
                    offset.z = part->position.z;
                    offset.y = part->position.y + tower->position.y - center.y;
                    if (offset.y * offset.y < 400.0) {
                        part->speed.x = break_random() * SIGN(offset.x);
                        part->speed.y = break_random() * SIGN(offset.y);
                        part->speed.z = break_random() * SIGN(offset.z);
                        part->spin.x = random_range(-145, 145);
                        part->spin.y = random_range(-145, 145);
                        part->spin.z = random_range(-145, 145);
                        part->state = PIECE_FLIES;
                    }
                }
                break;
            case PIECE_FLIES:
                VEC_ADD(offset, part->position, tower->position);
                VEC_INC(part->position, part->speed);
                VEC_INC(part->angle, part->spin);
                break;
            }
        }
        tower->position.y += tower->speed;
        tower->speed += piece_gravity * 0.2;
        tower->last = tower->time;
        tower->time += FRAME_SECONDS;
        if (tower->time >= 10.0f) {
            tower->state = GONE;
            vehicle_mark_removed(vehicle);
        }
        break;
    }
}

void yosemite_tower_draw(Vehicle *vehicle)
{
    Tower *tower = vehicle->task.memory;
    Fragment *part;
    s32 i;
    Vec unused;

    switch (tower->state) {
    case WHOLE:
        mat_push();
        TRANSLATE(tower->position);
        model_draw(MODEL_TOWER);
        model_draw(MODEL_TOWER_BASE);
        mat_pop();
        break;
    case BROKEN:
        mat_push();
        TRANSLATE(tower->start);
        model_draw(MODEL_TOWER_BASE);
        mat_pop();
        if (model_limit) {
            mat_push();
            part = tower->parts;
            TRANSLATE(tower->position);
            for (i = 0; i < tower->count; i++, part++) {
                mat_push();
                TRANSLATE(part->position);
                ROTATE_ZYX(part->angle);
                node_draw_model(part->shape, part->model_radius, 0);
                mat_pop();
            }
            mat_pop();
        }
        break;
    }
}

Vehicle *yosemite_tower_set_parts(Vehicle *vehicle, const ObjectPlace *places, s32 (*ready)(void),
    const ShapeMap *vehicle_map, const MeshFace *vehicle_mesh, const ShapeMap *map, const MeshFace *faces)
{
    Tower *tower = vehicle->task.memory;
    s32 count, i;

    for (count = 0; places[count].kind; count++)
        ;
    tower->count = count;
    tower->parts = heap_alloc(count * sizeof(Fragment));
    tower->map = map;
    tower->faces = faces;
    tower->ready = ready;
    for (i = 0; i < count; i++, places++) {
        VEC_SUB(tower->parts[i].position, places->position, tower->position);
        tower->parts[i].angle.x = places->rotation.x;
        tower->parts[i].angle.y = places->rotation.y;
        tower->parts[i].angle.z = places->rotation.z;
        tower->parts[i].shape = places->shape;
        tower->parts[i].model_radius = places->model_radius;
    }
    if (vehicle_map)
        vehicle->map = vehicle_map;
    if (vehicle_mesh)
        vehicle->mesh = vehicle_mesh;
    return vehicle;
}

void mirror_load(Vehicle *vehicle, const Polygon *polygons, s32 size)
{
    static const f32 sizes[] = { 16.0f, 32.0f, 64.0f, 128.0f, 256.0f, 512.0f, 1024.0f, 2048.0f };
    Mirror *mirror;
    Polygon *polygon;
    Vertex *vertex;
    Vec *point, *normal;
    u32 i, j, count;

    rom_bank_select(BANK_CULLING);
    mirror = vehicle->task.memory;
    mirror->polygons = polygon_list_copy((const s32 *)polygons, size);
    mirror->polygon_count = polygon_list_count(mirror->polygons);
    mirror->vertex_count = polygon_list_vertex_count(mirror->polygons);
    mirror->vertices = heap_alloc(mirror->vertex_count * sizeof(Vec));
    mirror->normals = heap_alloc(mirror->vertex_count * sizeof(Vec));
    mirror->counts = heap_alloc(mirror->polygon_count * sizeof(u16));
    polygon = mirror->polygons;
    point = mirror->vertices;
    normal = mirror->normals;
    mirror->u = sizes[SIZE_WIDTH(polygon->size)];
    mirror->v = sizes[SIZE_HEIGHT(polygon->size)];
    for (i = 0; i < mirror->polygon_count; i++) {
        COUNT_VERTICES(count, polygon->flags);
        polygon->pattern |= PATTERN_MIRROR_U | PATTERN_MIRROR_V;
        vertex = POLYGON_VERTICES(polygon);
        mirror->counts[i] = count;
        LOAD_VERTICES(vertex, count, point, normal);
        polygon = NEXT_POLYGON(vertex);
    }
}

void mirror_update(Vehicle *vehicle)
{
    Mirror *mirror = vehicle->task.memory;
    f32 x, y, z, distance;

    if (mirror == 0)
        return;
    if (mirror->ready && !mirror->ready())
        return;
    x = (camera.position.x - vehicle->position.x) * camera_direction.x;
    y = (camera.position.y - vehicle->position.y) * camera_direction.y;
    z = (camera.position.z - vehicle->position.z) * camera_direction.z;
    if (x + y + z < 0.0f) {
        distance = FAST_SQRT(x * x + y * y + z * z);
        if (x / distance + y / distance + z / distance < mirror->cosine && distance <= mirror->distance)
            mesh_reflect_view(mirror->polygons, mirror->vertices, mirror->normals, mirror->counts,
                &vehicle->position, (Angles16 *)&vehicle->rotation, mirror->polygon_count,
                mirror->vertex_count, mirror->u, mirror->v, -2.0f);
    }
}

void mirror_draw(Vehicle *vehicle)
{
    Mirror *mirror = vehicle->task.memory;

    if (mirror == 0)
        return;
    if (mirror->ready && !mirror->ready())
        return;
    if (view_has_point(&vehicle->position, mirror->cosine)) {
        mirror->address = shape_upload(mirror->polygons, mirror->size);
        mat_push();
        TRANSLATE(vehicle->position);
        ROTATE_ZYX(vehicle->rotation);
        node_draw_model(mirror->address, mirror->model_radius, 0);
        mat_pop();
    }
}

void mirror_start(Vehicle *vehicle)
{
}

void mirror_stop(Vehicle *vehicle)
{
    Mirror *mirror = vehicle->task.memory;

    if (mirror) {
        if (mirror->counts)
            heap_free(mirror->counts);
        if (mirror->normals)
            heap_free(mirror->normals);
        if (mirror->vertices)
            heap_free(mirror->vertices);
        if (mirror->polygons)
            heap_free(mirror->polygons);
    }
}

Vehicle *mirror_init(Vehicle *vehicle, const Polygon *polygons, s32 model_radius, s32 size, f32 cosine,
    s32 (*ready)(void))
{
    Mirror *mirror = heap_alloc(sizeof(Mirror));

    mirror->next = 0;
    vehicle->task.memory = mirror;
    mirror->model_radius = model_radius;
    mirror->size = size;
    mirror->distance = 3000.0f;
    mirror->cosine = cosine;
    mirror->ready = ready;
    mirror_load(vehicle, polygons, size);
    return vehicle;
}
