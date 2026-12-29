#include "translate.h"
#include "enemy.h"
#include "boss.h"
#include "menu.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "pad.h"
#include "task.h"
#include "heap.h"
#include "game.h"
#include "ai.h"
#include "draw.h"
#include "effect.h"
#include "ground.h"
#include "player.h"
#include "shot.h"
#include "sound.h"
#include "system.h"
#include "text.h"
#include "vector.h"

#define SPARK_LIMIT 128

/* Kinds of spark showers. A hit enemy gives its life as the kind, so 0 is the last hit. */
enum {
    SPARKS_KILL = 0,
    SPARKS_LAST_LIFE = 1,
    SPARKS_HIT = 16,
    SPARKS_ARMOR = 32,
    SPARKS_DEATH = 40
};

enum {
    SPARK_COLOR_KILL = 0,
    SPARK_COLOR_PLAYER1 = 1,
    SPARK_COLOR_PLAYER2 = 2,
    SPARK_COLOR_NONE = 3,
    SPARK_COLOR_SURFACE = 16,
    SPARK_COLOR_ARMOR = 32
};

typedef struct { Vec position, velocity; } Spark;

typedef struct {
    Task task;
    Vec position;
    Vec velocity;
    Vec normal;
    f32 size;
    s16 count;
    s32 color;
    s16 time;
    s16 life;
    f32 floor;
    Spark *sparks;
} Shower;

typedef struct {
    Task task;
    Vec position;
    Vec velocity;
    Vec normal;
    f32 size;
    f32 distance;
    s16 period;
    s16 life;
    s16 time;
    Angles rotation;
    s32 model;
} Effect;

typedef struct {
    Task task;
    Vec position;
    Vec velocity;
    Matrix matrix;
    f32 size;
    s16 life;
    s16 time;
} Blast;

extern s32 spark_count;
extern u16 output_test_timer;

extern void camera_shake_up();
extern void flipbook_create_turned();
extern void flipbook_create_fixed();

void spark_shower_run(Shower *shower)
{
    s32 surface[20] = {
        2432, 2413, 2414, 2415, 2416, 2417, 2418, 2419, 2420, 2421,
        2422, 2423, 2424, 2425, 2426, 2427, 2428, 2429, 2430, 2431,
    };
    s32 player1[20] = {
        2665, 2666, 2667, 2668, 2669, 2670, 2671, 2672, 2673, 2674,
        2675, 2676, 2677, 2678, 2679, 2680, 2681, 2682, 2683, 2684,
    };
    s32 player2[20] = {
        2685, 2686, 2687, 2688, 2689, 2690, 2691, 2692, 2693, 2694,
        2695, 2696, 2697, 2698, 2699, 2700, 2701, 2702, 2703, 2704,
    };
    s32 armor[20] = {
        1530, 1531, 1532, 1533, 1534, 1535, 1536, 1537, 1538, 1539,
        1540, 1541, 1542, 1543, 1544, 1545, 1546, 1547, 1548, 1549,
    };
    s32 *models;
    s32 model;
    f32 size;
    Spark *spark;
    Spark *end;

    if ((game_flags & GAME_END_EFFECTS) || shower->life <= 0) {
        spark_count -= shower->count;
        if (shower->sparks)
            heap_free(shower->sparks);
        task_delete(shower);
        return;
    }
    if (!(game_flags & GAME_STOP_EFFECTS)) {
        shower->life--;
        shower->time++;
        VEC_INC(shower->position, shower->velocity);
    }
    switch (shower->color) {
    case SPARK_COLOR_PLAYER1:
        models = player1;
        break;
    case SPARK_COLOR_PLAYER2:
        models = player2;
        break;
    case SPARK_COLOR_KILL:
    case SPARK_COLOR_ARMOR:
        models = armor;
        break;
    case SPARK_COLOR_NONE:
    default:
        models = surface;
        break;
    }
    if (!models)
        return;
    if (shower->time / 4 > 19)
        model = models[19];
    else
        model = models[shower->time / 4];
    if (!(game_flags & GAME_STOP_EFFECTS) && (shower->life & 21) == 21 && shower->count > 2) {
        shower->count--;
        spark_count--;
    }
    end = shower->sparks + shower->count;
    size = (shower->life + 40) * 0.17f / 100.0f + shower->size;
    if (size < 0.1)
        size = 0.1f;
    mat_push_unit();
    for (spark = shower->sparks; spark < end; spark++) {
        f32 x, y, z, flat, length;

        mat_push_unit();
        x = -spark->velocity.x;
        y = -spark->velocity.y;
        z = -spark->velocity.z;
        flat = x * x + z * z;
        length = FAST_SQRT(y * y + flat);
        flat = FAST_SQRT(flat);
        translate(&spark->position);
        if (flat > 0.001)
            mat_rotate_y_sin_cos(-x / flat, z / flat);
        if (length > 0.001) {
            mat_rotate_x_sin_cos(y / length, flat / length);
            mat_scale(1.0f, 1.0f, length);
        } else
            mat_scale(1.0f, 1.0f, 0.1f);
        if (model_limit) {
            mat_scale(size, size, 1.5f - (100 - shower->time) / 100);
            model_draw(model);
        }
        mat_pop();
        if (!(game_flags & GAME_STOP_EFFECTS)) {
            VEC_SCALE(spark->velocity, 0.97);
            spark->velocity.y -= gravity * 10.0;
            VEC_INC(spark->position, spark->velocity);
            if (stage_number == STAGE_LOS_ANGELES || stage_number == STAGE_LAS_VEGAS) {
                if (spark->position.y < 0.0f && spark->velocity.y < 0.0f)
                    spark->velocity.y *= -0.8;
            } else {
                if (spark->position.y < shower->floor && spark->velocity.y < 0.0f && shower->normal.y > 0.9)
                    spark->velocity.y *= -0.8;
            }
        }
    }
    mat_pop();
}

#define CAMERA_DISTANCE(v) \
    FAST_SQRT(((v).x - camera.position.x) * ((v).x - camera.position.x) \
        + ((v).y - camera.position.y) * ((v).y - camera.position.y) \
        + ((v).z - camera.position.z) * ((v).z - camera.position.z))

#define NEAR 60.0
#define FAR 200.0

/* Makes a hit smaller near the camera and larger far from it, so that it stays visible. */
#define FIT_SIZE(size, distance, near_rate, rate, far_rate) \
    if (distance < NEAR) \
        size *= distance / NEAR * near_rate; \
    else if (distance < FAR) \
        size += (distance - NEAR) / NEAR * rate * size; \
    else \
        size *= (distance - FAR) / NEAR * far_rate + (1.0 + (FAR - NEAR) / NEAR * rate)

#define RANDOM_TURN() random_range(0, 65536)
#define SPARK_SPEED() ((random_range(-128, 128) + random_range(-128, 128)) * scale)

#define START_SHOWER(shower) \
    shower->position.x = place->x - velocity->x; \
    shower->position.y = place->y - velocity->y; \
    shower->position.z = place->z - velocity->z; \
    shower->velocity = *velocity; \
    shower->normal = *normal; \
    shower->time = 0; \
    shower->floor = place->y; \
    shower->sparks = 0; \
    shower->size = (CAMERA_DISTANCE(shower->position) - 50.0f) * 0.0005

#define LIMIT_SHOWER(shower) \
    if (spark_count + shower->count > SPARK_LIMIT) { \
        shower->count = SPARK_LIMIT - spark_count; \
        if (shower->count <= 0) \
            shower->count = 2; \
        spark_count += shower->count; \
    } else \
        spark_count += shower->count

#define BOUNCE() \
    bounce = vec_unit(direction); \
    VEC_INC(bounce, bounce); \
    along = vec_dot(&bounce, normal) * -2.0f + 0.5; \
    bounce.x += along * normal->x; \
    bounce.y += along * normal->y; \
    bounce.z += along * normal->z

#define SPRAY(shower) \
    for (i = 0; i < shower->count; i++, spark++) { \
        spark->position = *place; \
        spark->velocity.x = SPARK_SPEED(); \
        spark->velocity.y = SPARK_SPEED() * 3.0; \
        spark->velocity.z = SPARK_SPEED(); \
        VEC_INC(spark->velocity, bounce); \
        VEC_INC_BY(spark->velocity, *velocity, 0.8f); \
        VEC_INC(spark->position, spark->velocity); \
    }

void spark_shower_create_small(Vec *place, Vec *direction, Vec *velocity, Vec *normal)
{
    Vec bounce;
    Shower *shower;
    Spark *spark;
    f32 along;
    f32 scale;
    s32 i;

    shower = task_create_before(sizeof(Shower), spark_shower_run, effect_layer_task);
    if (shower) {
        START_SHOWER(shower);
        shower->count = 10;
        LIMIT_SHOWER(shower);
        shower->sparks = spark = heap_alloc(shower->count * sizeof(Spark));
        scale = 0.015625f;
        shower->color = SPARK_COLOR_SURFACE;
        BOUNCE();
        if (spark) {
            SPRAY(shower)
            shower->life = 100;
        } else {
            shower->life = 0;
        }
    }
}

void spark_shower_create(Vec *place, Vec *direction, Vec *velocity, Vec *normal, s32 kind, s32 player)
{
    Vec bounce;
    Shower *shower;
    Spark *spark;
    f32 along;
    f32 scale;
    s32 i;

    shower = task_create_before(sizeof(Shower), spark_shower_run, effect_layer_task);
    if (shower) {
        START_SHOWER(shower);
        if (kind == SPARKS_ARMOR) {
            if (player_count > 1)
                shower->count = 15;
            else
                shower->count = 20;
            scale = 0.0390625f;
            shower->color = SPARK_COLOR_ARMOR;
        } else if (kind != SPARKS_KILL) {
            shower->count = 8;
            scale = 0.009375f;
            shower->color = SPARK_COLOR_PLAYER1 + player;
        } else {
            shower->count = 40;
            scale = 0.03125f;
            shower->color = SPARK_COLOR_KILL;
        }
        LIMIT_SHOWER(shower);
        shower->sparks = spark = heap_alloc(shower->count * sizeof(Spark));
        BOUNCE();
        if (spark) {
            SPRAY(shower)
            if (kind == SPARKS_LAST_LIFE)
                shower->life = 30;
            else
                shower->life = 100;
        } else {
            shower->life = 0;
        }
    }
}

void spark_hit_create(Vec *place, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    Vec bounce;
    Vec front = *place;
    Shower *shower;
    Spark *spark;
    f32 along;
    f32 scale;
    s32 i;
    s32 j;

    for (j = 0; j < 3; j++)
        AXIS(front, j) += AXIS(*normal, j) * 10.0 * size;
    flipbook_create(&front, velocity, &vec_zero, FLIPBOOK_SPARK_HIT, size * 2.0);
    shower = task_create_before(sizeof(Shower), spark_shower_run, effect_layer_task);
    if (shower) {
        START_SHOWER(shower);
        shower->count = 20;
        scale = size * 0.015625f;
        shower->color = SPARK_COLOR_SURFACE;
        LIMIT_SHOWER(shower);
        shower->sparks = spark = heap_alloc(shower->count * sizeof(Spark));
        BOUNCE();
        if (spark) {
            SPRAY(shower)
            shower->life = 60;
        } else {
            shower->life = 0;
        }
    }
}

void fire_trail_run(Effect *fire)
{
    Vec place;
    f32 scale;

    if ((game_flags & GAME_END_EFFECTS) || fire->life == 0) {
        task_delete(fire);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    fire->velocity.y -= gravity;
    VEC_SCALE(fire->velocity, 0.95);
    VEC_INC(fire->position, fire->velocity);
    place = fire->position;
    if (((fire->time + 8) & 15) == 0) {
        scale = (f32)random_range(80, 120) * 0.01;
        flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD, fire->size * 8.0 * scale);
    }
    if (((fire->time + 1) & 15) == 0)
        flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_SMOKE_CLOUD, fire->size * 2.0);
    fire->time++;
    fire->life--;
}

void fire_trail_create(Vec *place, Vec *velocity, f32 size, s32 life)
{
    Effect *fire;

    fire = task_create_before(sizeof(Effect), fire_trail_run, effect_layer_task);
    if (fire) {
        fire->position = *place;
        fire->velocity = *velocity;
        fire->size = size;
        fire->life = life;
        fire->time = 0;
    }
}

void boss_blast_run(Blast *blast)
{
    Vec place;
    f32 scale;
    s32 i;

    if ((game_flags & GAME_END_EFFECTS) || blast->life == 0) {
        task_delete(blast);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    blast->velocity.y -= gravity * 2.0 / 3.0;
    for (i = 0; i < 3; i++)
        AXIS(blast->position, i) += AXIS(blast->velocity, i);
    place = blast->position;
    for (i = 0; i < 3; i++)
        AXIS(place, i) += (f32)random_range(-50, 50) * 0.1;
    if (((blast->time + 8) & 15) == 0) {
        scale = (f32)random_range(80, 120) * 0.01;
        flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD, blast->size * 4.0 * scale);
    }
    if (((blast->time + 1) & 15) == 0)
        flipbook_create(&place, &vec_zero, 0, FLIPBOOK_SMOKE_CLOUD, blast->size);
    switch (blast->time) {
    case 9:
        camera_shake_up(40.0);
        break;
    case 12:
        sound_play(SE_PROP_DESTROY);
        break;
    case 25:
        sound_play(SE_EXPLOSION_LATE_1);
        break;
    }
    blast->time++;
    blast->life--;
}

void boss_blast_create(Boss *boss, f32 size)
{
    Blast *blast;
    s32 i;

    blast = task_create_before(sizeof(Blast), boss_blast_run, effect_layer_task);
    if (blast) {
        blast->position = boss->center;
        blast->position.y += 1.0;
        blast->velocity = boss->velocity;
        blast->size = size;
        blast->life = 180;
        blast->time = 0;
    }
    sound_play(SE_BOSS_BLAST);
    for (i = 0; i < boss->part_count; i++)
        debris_scatter_boss_part(&boss->parts[i]);
}

void boss_blast_create_short(Boss *boss, f32 size)
{
    Blast *blast;
    s32 i;

    blast = task_create_before(sizeof(Blast), boss_blast_run, effect_layer_task);
    if (blast) {
        blast->position = boss->center;
        blast->position.y += 1.0;
        blast->velocity = boss->velocity;
        VEC_SCALE(blast->velocity, 0.7);
        blast->size = size;
        blast->life = 80;
        blast->time = 0;
    }
    sound_play(SE_BOSS_BLAST);
    for (i = 0; i < boss->part_count; i++)
        debris_scatter_boss_part_slowly(&boss->parts[i]);
}

void boss_blast_create_silent(Boss *boss, f32 size)
{
    Blast *blast;
    s32 i;

    blast = task_create_before(sizeof(Blast), boss_blast_run, effect_layer_task);
    if (blast) {
        blast->position = boss->center;
        blast->position.y += 1.0;
        blast->velocity = boss->velocity;
        blast->size = size;
        blast->life = 180;
        blast->time = 0;
    }
    for (i = 0; i < boss->part_count; i++)
        debris_scatter_fragment(&boss->parts[i]);
}

void boss_back_blast_run(Blast *blast)
{
    Vec place;

    if ((game_flags & GAME_END_EFFECTS) || blast->life == 0) {
        task_delete(blast);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    place = blast->position;
    switch (blast->time) {
    case 8:
    case 24:
    case 40:
        flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD, blast->size * 4.0);
        break;
    case 1:
    case 16:
    case 32:
        flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_SMOKE_CLOUD, blast->size);
        break;
    case 6:
        sound_play(SE_EXPLOSION_LATE_1);
        break;
    case 9:
        sound_play(SE_EXPLOSION_LATE_2);
        break;
    }
    blast->position.x += blast->velocity.x * blast->size / 2.0;
    blast->position.y += blast->velocity.y * blast->size / 2.0;
    blast->position.z += blast->velocity.z * blast->size / 2.0;
    blast->time++;
    blast->life--;
}

void boss_back_blast_create(Boss *boss, f32 size)
{
    Blast *blast;
    f32 speed;

    blast = task_create_before(sizeof(Blast), boss_back_blast_run, effect_layer_task);
    if (blast) {
        blast->position = boss->center;
        blast->position.y += 1.0;
        blast->velocity = boss->velocity;
        speed = FAST_SQRT(VEC_DOT(blast->velocity, blast->velocity)) + 0.1;
        VEC_SCALE(blast->velocity, -1.0 / speed);
        blast->size = size;
        blast->life = 300;
        blast->time = 0;
    }
}

void explosion_large_run(Effect *explosion)
{
    Vec place = explosion->position;
    Vec velocity;
    f32 radius;
    f32 rate;
    s32 i;

    if ((game_flags & GAME_END_EFFECTS) || explosion->life == 0) {
        task_delete(explosion);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    switch (explosion->time) {
    case 1:
        flipbook_create(&explosion->position, &vec_zero, &vec_zero, FLIPBOOK_BIG_BLAST, explosion->size * 1.5);
        flipbook_create(&explosion->position, &vec_zero, &vec_zero, FLIPBOOK_EXPLOSION_FLASH,
            explosion->size * 8.0);
        break;
    case 5:
        flipbook_create(&explosion->position, &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD, explosion->size * 5.0);
        break;
    case 6:
        flipbook_create(&explosion->position, &vec_zero, 0, FLIPBOOK_BIG_BLAST_CLOUD, explosion->size * 1.2);
        break;
    case 7:
        for (i = 0; i < 3; i++) {
            velocity.x = (f32)random_range(-24, 24) * 0.25;
            velocity.y = (f32)random_range(8, 24) * 0.25;
            velocity.z = (f32)random_range(-24, 24) * 0.25;
            fire_trail_create(&explosion->position, &velocity, 1.3f, 30);
        }
        break;
    case 8:
        radius = 10.0f;
        rate = 2.5f;
        break;
    case 9:
        camera_shake_up(30.0);
        break;
    case 10:
        sound_play(SE_CAR_EXPLOSION);
        break;
    case 16:
        sound_play(SE_EXPLOSION_LATE_3);
        break;
    }
    explosion->time++;
    explosion->life--;
}

void explosion_large_create(Vec *place, f32 size)
{
    Effect *explosion;

    explosion = task_create_before(sizeof(Effect), explosion_large_run, effect_layer_task);
    if (explosion) {
        explosion->position = *place;
        explosion->size = size;
        explosion->life = 90;
        explosion->time = 0;
    }
}

void fire_trail_create_small(Vec *place, Vec *velocity, f32 size)
{
    fire_trail_create(place, velocity, size * 2.0, 40);
}

s32 enemy_explosion_update(Enemy *enemy)
{
    s32 done = 0;

    if (stage_number == STAGE_VALLEY_OF_FIRE && enemy->dead_time > 44)
        VEC_INC(enemy->position, valley_effect_drift);
    if (enemy->dead_time == 1)
        sound_play(SE_ENEMY_KILL);
    if (enemy->dead_time == 6)
        flipbook_create(&enemy->position, &vec_zero, &vec_zero, FLIPBOOK_DEBRIS_BLAST, 3.0f);
    if (enemy->dead_time == 8)
        flipbook_create(&enemy->parts[PART_WAIST].pos, &enemy->velocity, &vec_zero, FLIPBOOK_WRECK_SPARK, 0.7f);
    if (enemy->dead_time == 12)
        flipbook_create(&enemy->parts[PART_WAIST].pos, &enemy->velocity, &vec_zero, FLIPBOOK_WRECK_SPARK, 1.0f);
    if (enemy->dead_time == 15)
        flipbook_create(&enemy->parts[PART_WAIST].pos, &enemy->velocity, &vec_zero, FLIPBOOK_WRECK_SPARK, 0.7f);
    if (enemy->dead_time == 20)
        flipbook_create(&enemy->parts[PART_WAIST].pos, &enemy->velocity, &vec_zero, FLIPBOOK_EXPLOSION_FIRE, 0.5f);
    if (enemy->dead_time == 22)
        flipbook_create(&enemy->center, &enemy->velocity, &vec_zero, FLIPBOOK_WRECK_SPARK, 1.0f);
    if (enemy->dead_time == 34)
        flipbook_create(&enemy->parts[PART_WAIST].pos, &enemy->velocity, &vec_zero, FLIPBOOK_DEBRIS_BLAST, 2.0f);
    if (enemy->dead_time == 36)
        flipbook_create(&enemy->center, &enemy->velocity, &vec_zero, FLIPBOOK_WRECK_SPARK, 0.8f);
    if (enemy->dead_time == 40)
        flipbook_create(&enemy->center, &enemy->velocity, &vec_zero, FLIPBOOK_WRECK_SPARK, 1.2f);
    if (enemy->dead_time == 42)
        flipbook_create(&enemy->position, &vec_zero, &vec_zero, FLIPBOOK_EXPLOSION_FLASH, 3.0f);
    if (enemy->dead_time == 54) {
        flipbook_create(&enemy->position, &vec_zero, 0, FLIPBOOK_BOSS_BLAST, 1.2f);
        blast_create(&enemy->position, 16, 0.1f, 30.0f, enemy->last_player);
    }
    if (enemy->dead_time >= 60) {
        flipbook_create(&enemy->position, &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD, 4.0f);
        explosion_sound_play(&enemy->position);
        camera_shake_up(15.0);
        if (enemy->grounded) {
            debris_blow_off_enemy_part(&enemy->parts[PART_RIGHT_ARM]);
            debris_blow_off_enemy_part(&enemy->parts[PART_RIGHT_THIGH]);
            debris_blow_off_enemy_part(&enemy->parts[PART_LEFT_FOREARM]);
            debris_blow_off_enemy_part(&enemy->parts[PART_LEFT_SHIN]);
        } else {
            debris_blow_off_enemy_part(&enemy->parts[PART_RIGHT_THIGH]);
            debris_blow_off_enemy_part(&enemy->parts[PART_RIGHT_SHIN]);
            debris_blow_off_enemy_part(&enemy->parts[PART_LEFT_SHIN]);
            debris_blow_off_enemy_part(&enemy->parts[PART_RIGHT_FOREARM]);
            debris_blow_off_enemy_part(&enemy->parts[PART_LEFT_ARM]);
        }
        done = 1;
    }
    return done;
}

void explosion_run(Effect *explosion)
{
    Vec unused;
    f32 scale;

    if ((game_flags & GAME_END_EFFECTS) || explosion->life == 0) {
        task_delete(explosion);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    VEC_SCALE(explosion->velocity, 0.95);
    VEC_INC(explosion->position, explosion->velocity);
    if ((explosion->time & 7) == 0) {
        scale = (f32)random_range(80, 120) * 0.01;
        flipbook_create(&explosion->position, &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD,
            explosion->size * 6.0 * scale);
    }
    if (((explosion->time + 1) & 7) == 0)
        flipbook_create(&explosion->position, &vec_zero, 0, FLIPBOOK_SMOKE_CLOUD, explosion->size * 1.5);
    if (explosion->time == 8)
        camera_shake_up(40.0);
    explosion->time++;
    explosion->life--;
}

void explosion_create(Vec *place, Vec *velocity, f32 size)
{
    Effect *explosion;

    explosion = task_create_before(sizeof(Effect), explosion_run, effect_layer_task);
    if (explosion) {
        explosion->position = *place;
        explosion->velocity = *velocity;
        explosion->velocity.y += 3.0;
        explosion->size = size;
        explosion->life = 60;
        explosion->time = 0;
    }
    flipbook_create(place, &vec_zero, &vec_zero, FLIPBOOK_PROP_BLAST, size);
    flipbook_create(&explosion->position, &vec_zero, &vec_zero, FLIPBOOK_PROP_BLAST_SMOKE, size);
}

void explosion_create_low(Vec *place, Vec *velocity, f32 size)
{
    Effect *explosion;

    explosion = task_create_before(sizeof(Effect), explosion_run, effect_layer_task);
    if (explosion) {
        explosion->position = *place;
        explosion->velocity = *velocity;
        explosion->velocity.y += 0.1;
        explosion->size = size;
        explosion->life = 60;
        explosion->time = 0;
    }
    flipbook_create(place, &vec_zero, &vec_zero, FLIPBOOK_PROP_BLAST, size);
}

#define EXPLODE_AT(n) \
    place = places[n]; \
    flipbook_create_fixed(&place, &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD, 4.0); \
    flipbook_create_fixed(&place, &vec_zero, &vec_zero, FLIPBOOK_SMOKE_CLOUD, 1.2)

void ship_chain_explosion_run(Effect *explosion)
{
    Vec place;
    Vec places[14] = {
        { 5.8f, 94.5f, -543.1f },
        { 9.8f, 104.5f, -561.0f },
        { 2.8f, 104.5f, -561.0f },
        { -7.4f, 104.0f, -571.0f },
        { -2.4f, 104.0f, -571.0f },
        { -1.7f, 106.0f, -587.0f },
        { 3.7f, 106.0f, -587.0f },
        { 9.6f, 111.0f, -596.0f },
        { 6.6f, 111.0f, -596.0f },
        { -7.3f, 108.0f, -601.0f },
        { -2.3f, 108.0f, -601.0f },
        { -0.3f, 103.0f, -610.0f },
        { 1.3f, 103.0f, -610.0f },
        { 2.3f, 105.0f, -620.0f },
    };

    if ((game_flags & GAME_END_EFFECTS) || explosion->life == 0) {
        task_delete(explosion);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    switch (explosion->time) {
    case 2:
        EXPLODE_AT(0);
        camera_shake_up(40.0);
        break;
    case 7:
        EXPLODE_AT(1);
        break;
    case 8:
        EXPLODE_AT(2);
        break;
    case 27:
        EXPLODE_AT(3);
        break;
    case 28:
        EXPLODE_AT(4);
        break;
    case 32:
        EXPLODE_AT(5);
        break;
    case 33:
        EXPLODE_AT(6);
        break;
    case 37:
        EXPLODE_AT(7);
        break;
    case 38:
        EXPLODE_AT(8);
        break;
    case 47:
        EXPLODE_AT(9);
        break;
    case 48:
        EXPLODE_AT(10);
        break;
    case 52:
        EXPLODE_AT(11);
        break;
    case 53:
        EXPLODE_AT(12);
        break;
    case 54:
        EXPLODE_AT(13);
        break;
    case 55:
        EXPLODE_AT(14);
        break;
    }
    explosion->time++;
    explosion->life--;
}

void ship_chain_explosion_create(f32 distance)
{
    Effect *explosion;

    explosion = task_create_before(sizeof(Effect), ship_chain_explosion_run, effect_layer_task);
    if (explosion) {
        explosion->distance = distance;
        explosion->life = 60;
        explosion->time = 0;
    }
}

void fragment_burst_create_up(Vec *place, f32 size)
{
    Vec up = { 0.0f, 0.2f, 0.0f };
    s32 i;

    if (size > 10.0)
        size = 1.0f;
    for (i = 0; i < 4; i++)
        debris_create_smoking(place, &up, size * 8.0f, size * 4.0f, size * 30.0f, size, 20.0f);
}

void fragment_burst_create(Vec *place, Vec *direction, f32 size)
{
    Vec velocity = *direction;
    Vec unit;
    s32 i;

    unit = vec_unit(&velocity);
    VEC_SCALE(velocity, 0.3);
    for (i = 0; i < 5; i++)
        debris_create_smoking(place, &velocity, size * 8.0f, size * 4.0f, size * 30.0f, size, 20.0f);
}

void fragment_burst_create_large(Vec *place, Vec *direction, f32 size)
{
    Vec velocity = *direction;
    Vec unit;
    s32 i;

    unit = vec_unit(&velocity);
    VEC_SCALE(velocity, 0.3);
    for (i = 0; i < 4; i++)
        debris_create_smoking(place, &velocity, 6, 5, 30, size, size * 20.0);
}

void armor_hit_create(Vec *place, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    Vec front;
    f32 distance;

    distance = CAMERA_DISTANCE(*place);
    FIT_SIZE(size, distance, 1.0, 0.05, 0.03);
    front = *place;
    if (stage_number == STAGE_VALLEY_OF_FIRE) {
        front.z -= 4.0;
        flipbook_create_fixed(&front, velocity, &vec_zero, FLIPBOOK_SPARK_HIT, size * 0.6);
    } else {
        VEC_INC_BY(front, *normal, 5.0);
        flipbook_create(&front, velocity, &vec_zero, FLIPBOOK_SPARK_HIT, size * 2.0);
        spark_shower_create(place, velocity, velocity, normal, SPARKS_ARMOR, 0);
    }
}

void armor_hit_create_colored(Vec *place, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    Vec front;
    f32 distance;
    s32 i;

    distance = CAMERA_DISTANCE(*place);
    size *= 0.8;
    FIT_SIZE(size, distance, 1.0, 0.05, 0.03);
    front = *place;
    for (i = 0; i < 3; i++)
        AXIS(front, i) += AXIS(*normal, i) * 5.0 * size;
    flipbook_create(&front, velocity, &vec_zero, FLIPBOOK_METAL_HIT, size * 2.0);
    spark_shower_create(place, velocity, velocity, normal, SPARKS_HIT, 0);
    spark_shower_create(place, velocity, velocity, normal, SPARKS_HIT, 1);
}

void hit_ring_create(Vec *place, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    Vec front = *place;

    front.y += 0.1;
    flipbook_create_turned(&front, velocity, normal, FLIPBOOK_DUST_HIT, size * 0.7, 0, RANDOM_TURN());
    spark_shower_create_small(place, direction, velocity, normal);
}

void ground_hit_create_far(Vec *place, Vec *direction, Vec *velocity, Vec *normal, f32 size, f32 distance)
{
    Vec base;
    Vec unused_places[5];
    Vec top;
    f32 width;
    f32 scale;

    FIT_SIZE(size, distance, 1.0, 0.05, 0.1);
    width = size + 0.3;
    scale = 1.5f;
    base = *place;
    base.y += 0.3;
    flipbook_create_turned(&base, velocity, normal, FLIPBOOK_GROUND_HIT_BASE, width * 3.0 * scale, 0, RANDOM_TURN());
    flipbook_create_turned(&base, velocity, normal, FLIPBOOK_GROUND_HIT_BASE, width * 2.5 * scale, 0, RANDOM_TURN());
    flipbook_create_turned(&base, velocity, normal, FLIPBOOK_GROUND_HIT_1, size * 2.0, 0, RANDOM_TURN());
    flipbook_create_turned(&base, velocity, normal, FLIPBOOK_GROUND_HIT_2, size * 2.0, 0, RANDOM_TURN());
    flipbook_create_turned(&base, velocity, normal, FLIPBOOK_GROUND_HIT_3, size * 2.0, 0, RANDOM_TURN());
    flipbook_create_turned(&base, velocity, normal, FLIPBOOK_GROUND_HIT_LOW, size * 1.0 * scale, 0,
        RANDOM_TURN());
    flipbook_create(&base, velocity, normal, FLIPBOOK_GROUND_HIT_NEAR, size * 1.0 * scale);
    top = base;
    base.y += 0.1;
    flipbook_create(&top, velocity, normal, FLIPBOOK_GROUND_HIT_FLASH, width * 1.5 * scale);
    flipbook_create_turned(&top, velocity, normal, FLIPBOOK_GROUND_HIT_TOP, width * 1.5 * scale, 0,
        RANDOM_TURN());
    if (normal->y > 0.7) {
        base.y += (f32)((s32)(top.x * 10.0) % 100) * 0.01 + 2.0 + (f32)((s32)(top.z * 10.0) % 100) * 0.01;
        flipbook_create(&top, velocity, normal, FLIPBOOK_GROUND_HIT_RISE, size * 3.0 * scale);
    }
}

void ground_hit_run(Effect *hit)
{
    Vec unused;

    if ((game_flags & GAME_END_EFFECTS) || hit->life == 0) {
        task_delete(hit);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    if (hit->time == 0) {
        flipbook_create_turned(&hit->position, &hit->velocity, &hit->normal, FLIPBOOK_GROUND_HIT_BASE,
            hit->size * 3.5, 0, RANDOM_TURN());
        flipbook_create(&hit->position, &hit->velocity, &hit->normal, FLIPBOOK_GROUND_HIT_NEAR, hit->size * 3.0);
        if (hit->normal.y > 0.8)
            flipbook_create_turned(&hit->position, &hit->velocity, &hit->normal, FLIPBOOK_GROUND_HIT_DUST,
                hit->size * 1.2, 0, RANDOM_TURN());
    }
    if (hit->distance > 60.0 && hit->time == 0) {
        flipbook_create(&hit->position, &hit->velocity, &hit->normal, FLIPBOOK_GROUND_HIT_FAR_CLOUD, hit->size * 1.5);
        flipbook_create(&hit->position, &hit->velocity, &hit->normal, FLIPBOOK_GROUND_HIT_FAR_GLOW, hit->size * 3.8);
    }
    hit->time++;
    hit->life--;
}

void ground_hit_create_near(Vec *place, Vec *direction, Vec *velocity, Vec *normal, f32 size, f32 distance)
{
    Effect *hit;

    FIT_SIZE(size, distance, 0.5, 0.06, 0.1);
    size *= 0.65;
    size += 0.1;
    hit = task_create_before(sizeof(Effect), ground_hit_run, effect_layer_task);
    if (hit) {
        hit->position = *place;
        hit->position.y += 1.0;
        hit->velocity = *velocity;
        hit->normal = *normal;
        hit->size = size;
        hit->distance = distance;
        hit->life = 30;
        hit->time = 0;
    }
}

void ground_hit_create(Vec *place, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    f32 x;
    f32 z;
    f32 distance;

    x = place->x - camera.position.x;
    z = place->z - camera.position.z;
    distance = square_root(x * x + z * z);
    if (distance < 280.0)
        ground_hit_create_near(place, direction, velocity, normal, size, distance);
    else if (normal->y > 0.8 && distance < 320.0)
        ground_hit_create_near(place, direction, velocity, normal, size, distance);
    else
        ground_hit_create_far(place, direction, velocity, normal, size, distance);
}

void hit_puff_create(Vec *place, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    flipbook_create(place, velocity, normal, FLIPBOOK_SOFT_HIT, size * 2.0);
}

void water_hit_create(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    Vec place = *position;
    Vec offset = place;
    f32 distance;

    VEC_DEC(offset, camera.position);
    distance = vec_length(&offset);
    FIT_SIZE(size, distance, 0.5, 0.03, 0.01);
    size *= 0.5;
    if (stage_number == STAGE_LOS_ANGELES)
        flipbook_create(&place, velocity, normal, FLIPBOOK_TOWN_WATER_HIT, size * 1.6);
    else {
        flipbook_create(&place, velocity, normal, FLIPBOOK_WATER_HIT_SPLASH, size * 1.6);
        flipbook_create(&place, velocity, normal, FLIPBOOK_WATER_HIT_FOAM, size * 1.6);
        flipbook_create(&place, velocity, normal, FLIPBOOK_WATER_HIT_LATE_FOAM, size * 2.0);
    }
}

#define SMOKE_FADE_TIME 180

#define DRIFT() ((f32)(random_range(0, 20) - 10) * 0.025 * smoke->size)
#define FADE() ((f32)(smoke->life / 180.0 + 0.05))

void smoke_column_run(Effect *smoke)
{
    if ((game_flags & GAME_END_VEHICLES) || smoke->life == 0) {
        task_delete(smoke);
        return;
    }
    if (smoke->life > SMOKE_FADE_TIME) {
        smoke->velocity.x = DRIFT();
        smoke->velocity.y = (f64)smoke->size * smoke->size + DRIFT();
        smoke->velocity.z = DRIFT();
    } else {
        smoke->velocity.x = DRIFT() * FADE();
        smoke->velocity.y = (f64)smoke->size * smoke->size + DRIFT() * FADE();
        smoke->velocity.z = DRIFT() * FADE();
    }
    if (!(game_flags & GAME_STOP_EFFECTS)) {
        if (smoke->life > SMOKE_FADE_TIME) {
            if (smoke->time % smoke->period == 0)
                flipbook_create(&smoke->position, &smoke->velocity, &smoke->normal, FLIPBOOK_THIN_SMOKE,
                    smoke->size * 2.5 * smoke->size);
        } else {
            if (smoke->time % (smoke->period + (s16)(smoke->life / 100)) == 0)
                flipbook_create(&smoke->position, &smoke->velocity, &smoke->normal, FLIPBOOK_THIN_SMOKE,
                    smoke->size * 2.5 * smoke->size * (f32)(smoke->life / 180.0));
        }
        smoke->life--;
        smoke->time++;
    }
}

void smoke_column_create(Vec *place, Vec *normal, f32 size, s16 life)
{
    Effect *smoke;

    smoke = task_create_before(sizeof(Effect), smoke_column_run, effect_layer_task);
    if (smoke) {
        smoke->position = *place;
        smoke->velocity = vec_zero;
        smoke->normal = *normal;
        smoke->period = 8;
        smoke->size = size;
        smoke->life = life;
        smoke->time = 0;
    }
}

void smoke_column_create_dense(Vec *place, Vec *normal, f32 size, s16 life)
{
    Effect *smoke;

    smoke = task_create_before(sizeof(Effect), smoke_column_run, effect_layer_task);
    if (smoke) {
        smoke->position = *place;
        smoke->velocity = vec_zero;
        smoke->normal = *normal;
        smoke->period = 4;
        smoke->size = size;
        smoke->life = life;
        smoke->time = 0;
    }
}

void spinning_flash_run(Blast *flash)
{
    Matrix turned;

    if ((game_flags & GAME_END_VEHICLES) || flash->life == 0) {
        task_delete(flash);
        return;
    }
    mat_push_unit();
    mat_load(&flash->matrix);
    mat_rotate_z(flash->life * 4864);
    mat_store(&turned);
    mat_pop();
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    if (flash->time == 0)
        flipbook_create_at(&flash->matrix, &vec_zero, FLIPBOOK_BEAM_CORE, flash->size);
    if (flash->time % 20 == 0 && flash->time < 160)
        flipbook_create_at(&flash->matrix, &vec_zero, FLIPBOOK_BEAM, flash->size * 1.2);
    if (!(flash->time & 1) && flash->time < 130)
        flipbook_create_at(&turned, &vec_zero, FLIPBOOK_BEAM_RING, flash->size * 1.7);
    flash->time++;
    flash->life--;
}

void spinning_flash_create(Matrix *matrix)
{
    Blast *flash;
    Vec unused;

    flash = task_create_before(sizeof(Blast), spinning_flash_run, effect_layer_task);
    if (flash) {
        mem_move(&flash->matrix, matrix, sizeof(Matrix));
        flash->size = 1.0f;
        flash->life = 200;
        flash->time = 0;
    }
}

s32 enemy_large_explosion_update(Enemy *enemy)
{
    Vec place, direction;
    s32 done = 0;
    s32 i;

    direction.x = 0.0f;
    direction.y = 1.0f;
    direction.z = 0.0f;
    place = enemy->position;
    place.x += (f32)random_range(-100, 100) * 0.2;
    place.y += (f32)random_range(-100, 100) * 0.5;
    place.z += (f32)random_range(-100, 100) * 0.2;
    enemy->dead_time++;
    if (enemy->dead_time < 60 && enemy->dead_time % 20 == 0)
        spark_shower_create(&enemy->position, &vec_zero, &vec_zero, &direction, SPARKS_ARMOR, 0);
    if (enemy->dead_time < 60 && enemy->dead_time % 26 == 0)
        spark_shower_create(&enemy->position, &vec_zero, &vec_zero, &direction, SPARKS_ARMOR, 1);
    if (enemy->dead_time == 1) {
        spark_shower_create(&enemy->position, &vec_zero, &vec_zero, &direction, SPARKS_DEATH, 0);
        sound_play(SE_BOSS_BLAST);
        camera_shake_up(40.0);
    }
    if (enemy->dead_time == 72)
        flipbook_create(&enemy->position, &vec_zero, &vec_zero, FLIPBOOK_EXPLOSION_FLASH, 5.0f);
    if (enemy->dead_time == 74) {
        enemy->position.y += 10.0;
        flipbook_create(&enemy->position, &vec_zero, &vec_zero, FLIPBOOK_BIG_BLAST, 4.0f);
        enemy->position.y -= 10.0;
    }
    if (enemy->dead_time == 80) {
        flipbook_create(&enemy->position, &vec_zero, 0, FLIPBOOK_BOSS_BLAST, 1.8f);
        blast_create(&enemy->position, 16, 0.1f, 30.0f, enemy->last_player);
    }
    if (enemy->dead_time == 88) {
        flipbook_create(&enemy->position, &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD, 4.0f);
        explosion_sound_play(&enemy->position);
        camera_shake_up(40.0);
        direction.x = 0.0f;
        direction.y = 0.8f;
        direction.z = 0.0f;
        for (i = 0; i < 6; i++)
            debris_create_smoking(&enemy->position, &direction, 8, 8, 30, 1.3f, 7.0f);
        sound_play(SE_WRECK_2);
    }
    if (enemy->dead_time == 138) {
        explosion_sound_play(&enemy->position);
        direction.x = 0.0f;
        direction.y = 0.1f;
        direction.z = 0.0f;
        for (i = 0; i < 8; i++)
            debris_create_smoking(&enemy->position, &direction, 6, 6, 16, 1.5f, 70.0f);
        sound_play(SE_WRECK_5);
        sound_play(SE_WRECK_3);
    }
    if (enemy->dead_time == 168) {
        Vec unit;

        direction = camera.position;
        VEC_DEC(direction, enemy->position);
        unit = vec_unit(&direction);
        if (direction.y < 0.0)
            direction.y *= -1.0;
        VEC_SCALE(direction, 0.001);
        for (i = 0; i < 8; i++)
            debris_create_smoking(&enemy->position, &direction, 13, 13, 60, 3.0f, 25.0f);
        sound_play(SE_BOSS_BLAST);
        sound_play(SE_WRECK_6);
        sound_play(SE_WRECK_1);
    }
    if (enemy->dead_time > 260)
        done = 1;
    return done;
}

#define JITTER(v, range, size) \
    (v).x += (f32)random_range(-100, 100) * (range) * (size); \
    (v).y += (f32)random_range(-100, 100) * (range) * (size); \
    (v).z += (f32)random_range(-100, 100) * (range) * (size)

void burning_wreck_run(Effect *wreck)
{
    Vec normal;
    Vec place;
    f32 depth;
    Vehicle *hit;
    f32 scale;

    if ((game_flags & GAME_END_EFFECTS) || wreck->life == 0) {
        task_delete(wreck);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    wreck->time++;
    wreck->life--;
    if (ground_hit_line(&wreck->position, &wreck->velocity, &depth, &normal, &hit, FACES_FOR_SHOTS)) {
        wreck->life = 0;
        wreck->velocity.y *= -0.6;
        fragment_burst_create(&wreck->position, &wreck->velocity, wreck->size);
        sound_play(SE_WRECK_LAND_1);
        sound_play(SE_WRECK_LAND_2);
        camera_shake_up(40.0);
        return;
    }
    place = wreck->position;
    wreck->velocity.y -= gravity * 2.0f;
    VEC_SCALE(wreck->velocity, 0.98);
    VEC_INC(wreck->position, wreck->velocity);
    JITTER(place, 0.05, wreck->size);
    if (((wreck->time + 4) & 15) == 0) {
        scale = (f32)random_range(80, 120) * 0.01;
        flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD, wreck->size * 5.6);
    }
    if (((wreck->time + 1) & 15) == 0)
        flipbook_create(&place, &vec_zero, 0, FLIPBOOK_SMOKE_CLOUD, wreck->size * 1.2);
    if (((wreck->time + 8) & 15) == 0)
        flipbook_create(&wreck->position, &vec_zero, 0, FLIPBOOK_THIN_SMOKE, wreck->size * 1.5);
    mat_push_unit();
    translate(&wreck->position);
    if (wreck->rotation.z)
        mat_rotate_z(wreck->rotation.z);
    if (wreck->rotation.y)
        mat_rotate_y(wreck->rotation.y);
    if (wreck->rotation.x)
        mat_rotate_x(wreck->rotation.x);
    if (wreck->model)
        model_draw(wreck->model);
    mat_pop();
}

void burning_wreck_create(Vec *place, Angles *rotation, Vec *velocity, s32 model, f32 size)
{
    Effect *wreck;

    wreck = task_create_before(sizeof(Effect), burning_wreck_run, effect_layer_task);
    if (wreck) {
        wreck->position = *place;
        wreck->velocity = *velocity;
        wreck->normal = *velocity;
        wreck->rotation.x = rotation->x;
        wreck->rotation.y = rotation->y;
        wreck->rotation.z = rotation->z;
        wreck->model = model;
        wreck->size = size;
        wreck->life = 180;
        wreck->time = 0;
    }
    sound_play(SE_WRECK_3);
    sound_play(SE_WRECK_4);
    fragment_burst_create(place, velocity, 1.0f);
}

void alcatraz_fragment_burst_create(void)
{
    Vec up = { 0.0f, 0.4f, 0.0f };
    Vec place = { 909.0f, 92.0f, -4523.0f };
    s32 i;

    sound_play(SE_WRECK_3);
    sound_play(SE_WRECK_4);
    for (i = 0; i < 6; i++)
        debris_create_smoking(&place, &up, 9, 10, 40, 3.0f, 40.0f);
}

void flicker_fire_run(Effect *fire)
{
    Vec place;

    if ((game_flags & GAME_END_EFFECTS) || fire->life == 0) {
        task_delete(fire);
        return;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    place = fire->position;
    fire->life--;
    fire->time++;
    place.x += random_range(-100, 100) * 0.03 * fire->size;
    place.y += random_range(-100, 100) * 0.03 * fire->size;
    place.z += random_range(-100, 100) * 0.03 * fire->size;
    if (!(fire->time & 3))
        flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_WRECK_SPARK, fire->size * 2.0);
}

void flicker_fire_create(Vec *place, f32 size)
{
    Effect *fire;

    fire = task_create_before(sizeof(Effect), flicker_fire_run, effect_layer_task);
    if (fire) {
        fire->position = *place;
        fire->size = size;
        fire->life = 60;
        fire->time = 0;
    }
}

void fire_and_smoke_draw(Vec *position, f32 size)
{
    Vec place = *position;
    f32 scale;

    JITTER(place, 0.05, size);
    if (((frame_count + 4) & 15) == 0) {
        scale = (f32)random_range(80, 120) * 0.01;
        flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD, size * 5.6);
    }
    if (((frame_count + 16) & 31) == 0)
        flipbook_create(&place, &vec_zero, 0, FLIPBOOK_SMOKE_CLOUD, size * 1.2);
    if (((frame_count + 8) & 15) == 0)
        flipbook_create(position, &vec_zero, 0, FLIPBOOK_THIN_SMOKE, size * 1.5);
}

void spark_count_reset(void)
{
    spark_count = 0;
}

void spark_count_show(void)
{
    text_locate(5, 12);
    text_printf("L:%d", spark_count);
}

enum {
    OUTPUT_EXIT = 4,
    OUTPUT_ITEMS = 5
};

#define DONE_TIME 60

const Label output_test_title[] = {
    { 24, 8, 0, "OUTPUT TEST\n" },
};
const char *const output_test_items[] = {
    "START LAMP LEFT  \n\n", "START LAMP RIGHT \n\n", "GUN ACTION LEFT  \n\n",
    "GUN ACTION RIGHT \n\n", "EXIT             \n\n",
};
static const u8 outputs[4] = { 4, 8, 16, 32 };

void output_test_done_show(s32 x, s32 y)
{
    text_highlight_on();
    text_locate(x, y);
    text_printf("Done");
    text_highlight_off();
}

void output_test_done_clear(s32 x, s32 y, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        text_locate(x, y + i * 2);
        text_printf("    ");
    }
}

s32 output_test_page(s32 start)
{
    if (start) {
        menu_state.item = OUTPUT_EXIT;
        output_test_timer = 0;
        labels_draw(output_test_title, 1);
        menu_draw_label(OUTPUT_ITEMS);
        menu_draw_list(25, 14, menu_state.item, output_test_items, OUTPUT_ITEMS);
        menu_draw_cursor(23, 14, menu_state.item);
    } else {
        if (pads[4].pressed & PAD_SERVICE) {
            output_test_timer = 0;
            menu_state.item = menu_next_item(23, 14, menu_state.item, output_test_items, OUTPUT_EXIT);
        }
        if (pads[4].pressed & PAD_TEST) {
            if (menu_state.item == OUTPUT_EXIT)
                return 1;
            output_test_timer = DONE_TIME;
        }
        if (output_test_timer) {
            output_port.bits |= outputs[menu_state.item];
            output_test_done_show(17, menu_state.item * 2 + 14);
            output_test_timer--;
        } else {
            output_port.bits = 0;
            output_test_done_clear(17, 14, OUTPUT_ITEMS);
        }
    }
    return 0;
}
