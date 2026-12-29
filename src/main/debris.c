#include "translate.h"
#include "enemy.h"
#include "fast_sqrt.h"
#include "boss.h"
#include "task.h"
#include "game.h"
#include "ai.h"
#include "draw.h"
#include "effect.h"
#include "ground.h"
#include "vector.h"
#include "matrix.h"

typedef struct {
    Task task;
    s32 model;
    u16 bounces;
    u16 smokes;
    f32 size;
    u32 life;
    u32 smoke_period;
    u32 smoke_end;
    f32 smoke_size;
    s16 count;
    f32 drag;
    Vec position;
    Vec velocity;
    Matrix matrix;
    Matrix spin;
} Debris;

typedef struct {
    s32 model;
    f32 size;
} DebrisKind;

/* Debris in the water of Alcatraz has no smoke. */
#define ALCATRAZ_WATER 80.0

#define MODEL_FRAGMENT 6528

/* Effects of the smoke trail. A long period uses the slow ones. */
#define LONG_PERIOD 12

enum { DEBRIS_PLAIN, DEBRIS_SMOKING, DEBRIS_BOUNCING };

/* The first sizes are chosen by chance. */
#define RANDOM_SIZES 3

#define VEC_LENGTH(a) FAST_SQRT((a).x * (a).x + (a).y * (a).y + (a).z * (a).z)

/* Heavy things keep their speed longer. */
#define DRAG(size) (1.0 - 0.015 / (size))

static __inline__ void rotate_x(s32 angle)
{
    if (angle)
        mat_rotate_x(angle);
}

static __inline__ void rotate_y(s32 angle)
{
    if (angle)
        mat_rotate_y(angle);
}

static __inline__ void rotate_z(s32 angle)
{
    if (angle)
        mat_rotate_z(angle);
}

#define SMOKE(debris, kind, size) flipbook_create(&debris->position, &vec_zero, &vec_zero, kind, size)

void debris_run(Debris *debris)
{
    Vec normal;
    f32 time;
    Vehicle *hit;
    f32 bounce;

    if ((game_flags & GAME_END_EFFECTS) || debris->life == 0) {
        task_delete(debris);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS) {
        return;
    }
    debris->life--;
    debris->count++;
    if (debris->bounces) {
        if (ground_hit_line(&debris->position, &debris->velocity, &time, &normal, &hit, FACES_FOR_SHOTS)) {
            if (debris->smokes) {
                debris->life = 0;
            } else {
                bounce = (1.0f - time) * 0.01;
                bounce = vec_dot(&debris->velocity, &normal) * -1.5;
                VEC_INC_BY(debris->velocity, normal, bounce);
            }
        }
    }
    if (debris->smokes && debris->life &&
        !(stage_number == STAGE_ALCATRAZ && debris->position.y < ALCATRAZ_WATER)) {
        if ((debris->count + 4) % debris->smoke_period == 0 && debris->life > debris->smoke_end) {
            random_range(80, 120);
            if (debris->smoke_period > LONG_PERIOD) {
                SMOKE(debris, FLIPBOOK_FIRE_CLOUD_SLOW, debris->smoke_size * 5.6);
            } else {
                SMOKE(debris, FLIPBOOK_FIRE_CLOUD, debris->smoke_size * 5.6);
            }
        }
        if ((debris->count + 1) % debris->smoke_period == 0 && debris->life > debris->smoke_end) {
            if (debris->smoke_period > LONG_PERIOD) {
                SMOKE(debris, FLIPBOOK_BIG_BLAST_CLOUD_SLOW, debris->smoke_size * 1.2);
            } else {
                SMOKE(debris, FLIPBOOK_SMOKE_CLOUD, debris->smoke_size * 1.2);
            }
        }
    }
    VEC_INC(debris->position, debris->velocity);
    VEC_SCALE(debris->velocity, debris->drag);
    debris->velocity.y -= gravity;
    {
        Vec unused[2];

        mat_push_empty();
        mat_load(&debris->matrix);
        mat_multiply(&debris->spin);
        mat_store(&debris->matrix);
        mat_pop();
    }
}

#define TUMBLE(debris) \
    mat_push_unit(); \
    rotate_y(random_range(-32767, 32767)); \
    rotate_x(random_range(-32767, 32767)); \
    rotate_z(random_range(-32767, 32767)); \
    mat_store(&debris->matrix); \
    mat_pop(); \
    mat_push_unit(); \
    rotate_y((f32)random_range(-2048, 2048) / debris->size); \
    rotate_x((f32)random_range(-2048, 2048) / debris->size); \
    rotate_z((f32)random_range(-2048, 2048) / debris->size); \
    mat_store(&debris->spin); \
    mat_pop()

DebrisKind debris_kinds[][4] = {
    { { 2705, 1.0f }, { 2706, 1.0f }, { 2707, 1.0f }, { 2707, 1.0f } },
    { { 5901, 3.0f }, { 5902, 4.0f }, { 5903, 5.0f }, { 5903, 6.0f } },
    { { 5901, 3.0f }, { 5902, 4.0f }, { 5903, 5.0f }, { 5903, 6.0f } },
};

void debris_create(s32 kind, s32 size, s32 count, Vec *position, Vec *direction, Vec *velocity, f32 force)
{
    s32 i;
    f32 speed;
    Debris *debris;

    for (i = 0; i < count; i++) {
        if (size < RANDOM_SIZES)
            size = random_range(0, RANDOM_SIZES - 1);
        else
            size = RANDOM_SIZES;
        if (debris_kinds[kind][size].size > 0.0f) {
            debris = task_create_before(sizeof(Debris), debris_run, effect_layer_task);
            if (debris) {
                debris->model = debris_kinds[kind][size].model;
                debris->size = debris_kinds[kind][size].size;
                debris->smoke_period = 8;
                debris->smoke_end = 12;
                debris->smoke_size = 1.0f;
                switch (kind) {
                case DEBRIS_SMOKING:
                    debris->life = random_range(18, 40);
                    debris->bounces = 0;
                    debris->smokes = 1;
                    break;
                case DEBRIS_BOUNCING:
                    debris->life = random_range(5, 40);
                    debris->bounces = 1;
                    debris->smokes = 1;
                    break;
                default:
                    debris->life = 40;
                    debris->bounces = 0;
                    debris->smokes = 0;
                    break;
                }
                debris->count = 0;
                debris->position = *position;
                debris->velocity.x = direction->x + random_range(-32, 32) / 128.0;
                debris->velocity.y = direction->y + random_range(0, 48) / 128.0;
                debris->velocity.z = direction->z + random_range(-32, 32) / 128.0;
                speed = force / debris->size;
                VEC_SCALE(debris->velocity, speed);
                debris->velocity.x += velocity->x / 2.0f;
                debris->velocity.y += velocity->y / 2.0f;
                debris->velocity.z += velocity->z / 2.0f;
                debris->drag = DRAG(debris->size);
                TUMBLE(debris);
            }
        }
    }
}

void debris_create_smoking(Vec *position, Vec *direction, s32 smoke_period, s32 smoke_end, s32 life,
    f32 smoke_size, f32 force)
{
    f32 speed;
    s32 size = random_range(0, RANDOM_SIZES - 1);
    Debris *debris;

    if (debris_kinds[DEBRIS_SMOKING][size].size > 0.0f) {
        debris = task_create_before(sizeof(Debris), debris_run, effect_layer_task);
        if (debris) {
            debris->model = debris_kinds[DEBRIS_SMOKING][size].model;
            debris->size = debris_kinds[DEBRIS_SMOKING][size].size;
            debris->smoke_period = smoke_period;
            if ((u32)smoke_period < 2)
                debris->smoke_period = 2;
            debris->smoke_end = smoke_end;
            debris->smoke_size = smoke_size;
            debris->life = life;
            debris->bounces = 0;
            debris->smokes = 1;
            debris->count = 0;
            debris->position = *position;
            debris->velocity.x = direction->x + random_range(-48, 48) / 128.0;
            debris->velocity.y = direction->y + random_range(-48, 48) / 128.0;
            debris->velocity.z = direction->z + random_range(-48, 48) / 128.0;
            speed = force / debris->size;
            VEC_SCALE(debris->velocity, speed);
            debris->velocity.x += vec_zero.x / 2.0f;
            debris->velocity.y += vec_zero.y / 2.0f;
            debris->velocity.z += vec_zero.z / 2.0f;
            debris->drag = DRAG(debris->size);
            TUMBLE(debris);
        }
    }
}

void debris_create_enemy_part(Part *part, Vec *velocity)
{
    Debris *debris;

    debris = task_create_before(sizeof(Debris), debris_run, effect_layer_task);
    if (debris) {
        debris->model = part->models[0];
        debris->size = part->mass;
        debris->life = 30;
        debris->count = 0;
        debris->position = part->pos;
        debris->velocity = *velocity;
        debris->smoke_period = 8;
        debris->smoke_end = 12;
        debris->smoke_size = 1.0f;
        debris->bounces = 0;
        debris->smokes = 1;
        debris->drag = DRAG(debris->size);
        mat_store(&debris->matrix);
        mat_push_unit();
        mat_store(&debris->spin);
        mat_pop();
    }
}

void debris_create_enemy_parts(Part *part, Vec *velocity)
{
    Vec angle = part->angle;
    Part *child;

    mat_rotate_zyx_radians(&angle);
    debris_create_enemy_part(part, velocity);
    for (child = part->child; child; child = child->next) {
        mat_push();
        debris_create_enemy_parts(child, velocity);
        mat_pop();
    }
}

void debris_blow_off_enemy_part(Part *part)
{
    Vec v;

    if (part && part->owner->kind == ACTOR_ENEMY) {
        v = part->pos;
        VEC_DEC(v, part->owner->center);
        VEC_DIVIDE(v, 3.0f);
        v.y += 1.5;
        VEC_INC(v, part->speed);
        mat_push_unit();
        debris_create_enemy_parts(part, &v);
        mat_pop();
    }
}

void debris_piece_run(Debris *debris)
{
    Vec normal;
    f32 time, bounce;
    Vehicle *hit;

    if ((game_flags & GAME_END_ENEMIES) || debris->life == 0) {
        task_delete(debris);
        return;
    }
    if (!(game_flags & GAME_STOP_ENEMIES)) {
        debris->life--;
        debris->count++;
        if (debris->bounces &&
            ground_hit_line(&debris->position, &debris->velocity, &time, &normal, &hit, FACES_FOR_SHOTS)) {
            if (debris->smokes) {
                debris->life = 0;
            } else {
                bounce = (1.0f - time) * 0.01;
                bounce = vec_dot(&debris->velocity, &normal) * -1.5;
                VEC_INC_BY(debris->velocity, normal, bounce);
            }
        }
        if (debris->smokes && debris->life) {
            if (((debris->count + 4) & 15) == 0 && debris->life > 12) {
                random_range(80, 120);
                SMOKE(debris, FLIPBOOK_FIRE_CLOUD, debris->size * 0.2);
            }
            if (((debris->count + 1) & 15) == 0 && debris->life > 12)
                flipbook_create(&debris->position, &vec_zero, 0, FLIPBOOK_SMOKE_CLOUD, debris->size * 0.03);
        }
        VEC_INC(debris->position, debris->velocity);
        VEC_SCALE(debris->velocity, debris->drag);
        if (stage_number == STAGE_LAS_VEGAS) {
            Vec unused;
            volatile s32 unused2;

            debris->velocity.y -= gravity * 3.0;
            VEC_SCALE(debris->velocity, 0.97);
            if (debris->position.y < 0.0f && debris->velocity.y < 0.0f) {
                debris->velocity.x *= 0.5;
                debris->velocity.y *= -0.5;
                debris->velocity.z *= 0.5;
            }
        } else {
            debris->velocity.y -= gravity;
        }
        mat_push_empty();
        mat_load(&debris->matrix);
        mat_multiply(&debris->spin);
        rotate_z(debris->velocity.x * 16.0f);
        mat_store(&debris->matrix);
        mat_pop();
    }
    mat_push_unit();
    TRANSLATE(debris->position);
    mat_multiply(&debris->matrix);
    model_draw(debris->model);
    mat_pop();
}

void debris_create_boss_part(BossPart *piece, Vec *velocity)
{
    Debris *debris;

    debris = task_create_before(sizeof(Debris), debris_piece_run, effect_layer_task);
    if (debris) {
        debris->model = piece->model;
        debris->size = FAST_SQRT(piece->radius);
        debris->life = 40;
        debris->count = 0;
        debris->position = piece->place;
        debris->velocity = *velocity;
        debris->bounces = 1;
        debris->smokes = 1;
        debris->drag = DRAG(debris->size);
        mat_store(&debris->matrix);
        mat_push_unit();
        rotate_z(TO_ANGLE(piece->owner->spin.z));
        rotate_y(TO_ANGLE(piece->owner->spin.y));
        rotate_x(TO_ANGLE(piece->owner->spin.x));
        mat_store(&debris->spin);
        mat_pop();
    }
}

void debris_create_fragment(BossPart *piece, Vec *velocity)
{
    Debris *debris;

    debris = task_create_before(sizeof(Debris), debris_piece_run, effect_layer_task);
    if (debris) {
        debris->model = MODEL_FRAGMENT;
        debris->size = VEC_LENGTH(*velocity) * 100.0;
        debris->life = 30;
        debris->count = 0;
        debris->position = piece->place;
        debris->velocity = *velocity;
        debris->bounces = 1;
        debris->smokes = 1;
        debris->drag = DRAG(debris->size);
        mat_store(&debris->matrix);
        mat_push_unit();
        mat_store(&debris->spin);
        mat_pop();
    }
}

void debris_blow_off_boss_part(BossPart *piece, s32 small)
{
    Vec v;
    BossPart unused;
    Vec unused2 = vec_zero;
    f32 length;
    s32 i;

    if (piece) {
        if (!small) {
            v = piece->place;
            VEC_DEC(v, piece->owner->center);
            length = VEC_LENGTH(v);
            VEC_DIVIDE(v, length);
            VEC_SCALE(v, FAST_SQRT(FAST_SQRT(piece->radius)) / 2.0);
            for (i = 0; i < 3; i++)
                AXIS(v, i) += random_range(-100, 100) * 0.0005 * length;
            for (i = 0; i < 3; i++)
                AXIS(v, i) += AXIS(piece->owner->velocity, i);
            mat_push_unit();
            debris_create_boss_part(piece, &v);
        } else {
            for (i = 0; i < 3; i++) {
                AXIS(v, i) = random_range(80, 100) * 0.04;
                if (random_range(0, 1))
                    AXIS(v, i) = -AXIS(v, i);
                AXIS(v, i) += AXIS(piece->owner->velocity, i);
            }
            for (i = 0; i < 3; i++)
                AXIS(v, i) += AXIS(piece->owner->velocity, i);
            mat_push_unit();
            debris_create_fragment(piece, &v);
        }
        mat_pop();
    }
}

void debris_create_lasting(BossPart *piece, Vec *velocity, s32 whole)
{
    Debris *debris;

    debris = task_create_before(sizeof(Debris), debris_piece_run, effect_layer_task);
    if (debris) {
        if (whole)
            debris->model = piece->model;
        else
            debris->model = MODEL_FRAGMENT;
        debris->size = FAST_SQRT(piece->radius);
        debris->life = 600;
        debris->count = 0;
        debris->position = piece->place;
        debris->velocity = *velocity;
        debris->bounces = 0;
        debris->smokes = 0;
        debris->drag = DRAG(debris->size);
        mat_store(&debris->matrix);
        mat_push_unit();
        rotate_z(TO_ANGLE(piece->owner->spin.z));
        rotate_y(TO_ANGLE(piece->owner->spin.y));
        rotate_x(TO_ANGLE(piece->owner->spin.x));
        mat_store(&debris->spin);
        mat_pop();
    }
}

#define BLOW_OFF(piece, speed, whole) \
{ \
    Vec v = vec_zero; \
    Vec unused = v; \
    s32 i; \
    \
    if (piece) { \
        v = piece->place; \
        VEC_DEC(v, piece->owner->center); \
        VEC_SCALE(v, speed); \
        for (i = 0; i < 3; i++) \
            AXIS(v, i) += AXIS(piece->owner->velocity, i); \
        mat_push_unit(); \
        mat_load(&piece->frame); \
        debris_create_lasting(piece, &v, whole); \
        mat_pop(); \
    } \
}

void debris_scatter_boss_part(BossPart *piece)
{
    BLOW_OFF(piece, 0.025, 1)
}

void debris_scatter_fragment(BossPart *piece)
{
    BLOW_OFF(piece, 0.025, 0)
}

void debris_scatter_boss_part_slowly(BossPart *piece)
{
    BLOW_OFF(piece, 0.02, 1)
}
