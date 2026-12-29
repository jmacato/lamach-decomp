#include "translate.h"
#include "enemy.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "task.h"
#include "draw.h"
#include "effect.h"
#include "ground.h"
#include "game.h"
#include "layer.h"
#include "sound.h"
#include "vector.h"

typedef struct {
    Task task;
    s32 slot;
    Matrix matrix;
    s16 frame;
    s16 time;
    s16 limit;
} Flash;

extern void camera_shake_up();
extern void mat_store_position(Matrix *);

enum {
    MODEL_ENEMY_MARK = 1355,
    MODEL_LEFT_WING = 2509,
    MODEL_RIGHT_WING = 2542,
    MODEL_BIG_WINGS = 2934,
    MODEL_PERSON_MARK = 4391,
    MODEL_NONE = 6528
};

#define FULL_TURN 0x10000
#define STREAK_FRAMES 16

#define ROTATE_X(v) { u32 angle = v; if (angle) mat_rotate_x(angle); }
#define ROTATE_Y(v) { u32 angle = v; if (angle) mat_rotate_y(angle); }
#define ROTATE_Z(v) { u32 angle = v; if (angle) mat_rotate_z(angle); }

#define LENGTH(v) FAST_SQRT((v).x * (v).x + (v).y * (v).y + (v).z * (v).z)

const s32 jet_flame_models[] = {
    330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342, 343, 344, 345,
};
const s32 jet_boost_outer_models[] = {
    372, 373, 374, 375, 376, 377, 378, 379, 380, 381, 382, 383, 384, 385,
};
const s32 jet_boost_inner_models[] = {
    386, 387, 362, 363, 364, 365, 366, 367, 368, 369, 370, 371,
};
const s32 jet_brake_models[] = {
    1676, MODEL_NONE, 1677, MODEL_NONE, 1678, MODEL_NONE, 1679, MODEL_NONE,
    1680, MODEL_NONE, 1681, MODEL_NONE, 1682, MODEL_NONE, 1683, MODEL_NONE,
};
const s32 flash_streak_models[] = {
    1364, 1365, 1366, 1367, 1368, 1369, 1370, 1371, 1372, 1373, 1374, 1375, 1376, 1377, 1378, 1379,
};
const s32 bike_flame_models[] = {
    392, 393, 394, 395, 396, 397, 398, 399, 400, 401,
};
const s32 bike_lift_flame_models[] = {
    402, 403, 404, 405, 406, 407, 408, 409, 410, 411, 392, 393, 394, 395, 396, 397, 398, 399, 400,
    401,
};
const s32 bike_belly_flame_models[] = {
    1666, 1667, 1668, 1669, 1670, 1671, 1672, 1673, 1674, 1675, 278, 279, 280, 281, 282, 283, 284,
    285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303,
    304, 305, 306, 307,
};

void ground_effect_show(Enemy *enemy, s32 effect, s32 angle, f32 size)
{
    Matrix matrix = mat_identity;

    if (enemy->ground) {
        mat_push_unit();
        mat_translate(enemy->position.x, enemy->position.y - enemy->altitude, enemy->position.z);
        if (angle)
            mat_rotate_y(angle);
        mat_translate(frame_count % 7 * 0.3, 1.0 - (f32)(frame_count & 7) * 0.1, -5.0f);
        mat_scale(size, size, size);
        mat_store(&matrix);
        mat_pop();
        flipbook_create_at(&matrix, &vec_zero, effect);
    }
}

void ground_effect_show_scaled(Enemy *enemy, s32 effect, s32 angle, const Vec *size)
{
    Matrix matrix = mat_identity;

    if (enemy->ground) {
        mat_push_unit();
        mat_translate(enemy->position.x, enemy->position.y - enemy->altitude - 5.0, enemy->position.z);
        if (angle)
            mat_rotate_y(angle);
        mat_translate(frame_count % 7 * 0.3, 1.0 - (f32)(frame_count & 7) * 0.1, -5.0f);
        mat_scale(size->x, size->y, size->z);
        mat_store(&matrix);
        mat_pop();
        flipbook_create_at(&matrix, &vec_zero, effect);
    }
}

void ground_effect_show_at(const Vec *position, s32 effect, s32 angle, const Vec *size)
{
    Matrix matrix = mat_identity;

    mat_push_unit();
    mat_translate(position->x, position->y, position->z);
    if (angle)
        mat_rotate_y(angle);
    mat_scale(size->x, size->y, size->z);
    mat_store(&matrix);
    mat_pop();
    flipbook_create_at(&matrix, &vec_zero, effect);
}

void flash_streak_run(Flash *flash)
{
    if (game_flags & GAME_END_EFFECTS || flash->frame >= STREAK_FRAMES) {
        model_node_free(flash->slot);
        task_delete(flash);
        return;
    }
    model_node_draw_effect(flash_streak_models[flash->frame], flash->slot);
    if (!(game_flags & GAME_STOP_SHOTS)) {
        if (++flash->time > flash->limit) {
            flash->time = 0;
            flash->frame++;
        }
    }
}

void flash_streak_create(const Vec *start, const Vec *offset, Vec *path)
{
    s32 slot;
    Flash *flash;
    Angles rotation;
    Vec center;

    if (path_target) {
        slot = model_node_alloc();
        if (slot >= 0) {
            flash = (Flash *)task_create_last(sizeof(Flash), flash_streak_run);
            if (flash) {
                vec_to_angles(path, &rotation);
                center = *start;
                center.x += path->x / 2.0f;
                center.y += path->y / 2.0f;
                center.z += path->z / 2.0f;
                mat_push_empty();
                mat_load(mat_make_translation(center.x, center.y, center.z));
                if (rotation.y)
                    mat_rotate_y(rotation.y);
                if (rotation.x)
                    mat_rotate_x(rotation.x);
                if (offset)
                    mat_translate(offset->x, offset->y, offset->z);
                mat_scale(3.0f, 3.0f, vec_length(path) / 8.0f);
                flash->slot = slot;
                mat_store(&flash->matrix);
                model_node_set_matrix(flash->slot, 0);
                mat_pop();
                flash->frame = 0;
                flash->time = 0;
                flash->limit = 1;
                return;
            }
            model_node_free(slot);
        }
    }
}

void enemy_raise_dust(Enemy *enemy)
{
    Vec size;
    Angles rotation;
    Vec velocity;
    f32 speed;

    if (enemy->ground) {
        if (enemy->ground == GROUND_WATER) {
            if (frame_count & 3)
                return;
            velocity = enemy->velocity;
            vec_to_angles(&velocity, &rotation);
            speed = vec_length(&enemy->velocity) / 5.0;
            size.x = speed * 0.1 + 1.5;
            size.y = speed * 0.1 + 1.5;
            size.z = speed * 0.1 + 1.5;
            ground_effect_show_scaled(enemy, FLIPBOOK_WATER_WAKE, rotation.y, &size);
            size.x = speed * 0.02 + 1.0;
            size.y = speed * 0.02 + 1.0;
            size.z = speed * 0.1 + 1.0;
            ground_effect_show_scaled(enemy, FLIPBOOK_WATER_WAKE_FOAM, rotation.y, &size);
            return;
        }
        if (!(frame_count & 3)) {
            ground_effect_show(enemy, FLIPBOOK_MOVE_DUST_1, (s32)enemy->position.z % 11 * 9994, 1.0f);
            ground_effect_show(enemy, FLIPBOOK_MOVE_DUST_2, (s32)enemy->position.z % 9 * 12544, 1.0f);
            ground_effect_show(enemy, FLIPBOOK_MOVE_DUST_3, (s32)enemy->position.z % 13 * 6157, 1.0f);
        }
    }
}

void bike_rider_draw_spray(Enemy *enemy)
{
    f32 speed;
    Vec size;

    if (!(game_flags & GAME_STOP_EFFECTS)) {
        if (!(frame_count & 3)) {
            if (enemy->ground) {
                speed = vec_length(&enemy->velocity) / 5.0;
                size.x = speed * 0.2 + 1.0;
                size.y = speed * 0.2 + 1.3;
                size.z = speed * 0.2 + 1.0;
                ground_effect_show_scaled(enemy, FLIPBOOK_WATER_WAKE, enemy->rotation.y, &size);
                size.x = speed * 0.2 + 1.0;
                size.y = speed * 0.2 + 1.0;
                size.z = speed * 0.5 + 1.0;
                ground_effect_show_scaled(enemy, FLIPBOOK_WATER_WAKE_FOAM, enemy->rotation.y, &size);
            }
        }
    }
}

void jet_pack_draw(Enemy *enemy)
{
    Matrix matrix;
    f32 size;
    s32 flame;
    s32 jet;

    if (MOTION_FLAGS(enemy) & MF_FLY) {
        size = vec_length(&enemy->ai_vector) / 2.0 + 1.0;
        if (enemy->flame_time > 0) {
            flame = jet_boost_inner_models[enemy->flame_time];
            if ((u32)(enemy->flame_time - 1) > 9)
                enemy->flame_time = 0;
        } else {
            flame = MODEL_NONE;
        }
        if (enemy->ai_vector.z > 0.2)
            jet = jet_brake_models[frame_count & 15];
        else
            jet = MODEL_NONE;
        if (!(game_flags & GAME_STOP_EFFECTS)) {
            matrix = mat_identity;
            if (enemy->last_flame < size + 0.2 || enemy->last_flame > size - 0.2)
                enemy->wing_angle -= 0.3;
            if (size > 1.0)
                enemy->wing_angle += 0.25;
            if (size > 2.0)
                enemy->wing_angle += 0.2;
            if (enemy->flame_time > 0)
                enemy->wing_angle += 0.1;
            if (enemy->wing_angle > 2.5)
                enemy->wing_angle = 2.5f;
            if (enemy->wing_angle < 0.0)
                enemy->wing_angle = 0.0f;
            enemy->last_flame = size;
            if ((enemy->flame_time == 13 || enemy->flame_time == 1014) && enemy->ground) {
                mat_push_empty();
                mat_load(&enemy->shadow_matrix);
                mat_translate(enemy->position.x, 0.0f, enemy->position.z);
                mat_translate(0.0f, 1.0f, 0.0f);
                mat_store_position(&matrix);
                mat_pop();
                if (enemy->ground)
                    flipbook_create_at(&matrix, &vec_zero, FLIPBOOK_STEP_DUST);
            }
            if (enemy->flame_time == 9)
                sound_play(SE_VEGAS_LANDING);
            if (enemy->flame_time)
                enemy->flame_time++;
            if (enemy->flame_time == 0 && enemy->ai_vector.y > 0.28)
                enemy->flame_time++;
            enemy_raise_dust(enemy);
        }
        mat_push_empty();
        mat_load(&enemy->parts[PART_CHEST].matrix);
        mat_push();
        mat_translate(1.992f, -1.289f, -3.359f);
        ROTATE_Z(size * 48.0f);
        if (enemy->flame_time > 0) {
            mat_push();
            mat_scale(0.7f, frame_count % 10 * 0.4 + 0.5, 0.7f);
            model_draw_effect(flame);
            mat_pop();
            mat_push();
            mat_scale(1.6f, size * 0.01 + 2.0, 1.6f);
            model_draw_effect(jet_boost_outer_models[frame_count & 15]);
            mat_pop();
        } else {
            mat_scale(size * 0.01 + 1.0, size * 0.02 + 1.0, size * 0.01 + 1.0);
            model_draw_effect(jet_flame_models[frame_count & 15]);
        }
        mat_pop();
        mat_push();
        mat_translate(-1.992f, -1.289f, -3.359f);
        ROTATE_Z(size * 48.0f);
        if (enemy->flame_time > 0) {
            mat_push();
            mat_scale(0.7f, size * 0.4 + 0.5, 0.7f);
            model_draw_effect(flame);
            mat_pop();
            mat_push();
            mat_scale(1.6f, size * 0.01 + 2.0, 1.6f);
            model_draw_effect(jet_boost_outer_models[frame_count & 15]);
            mat_pop();
        } else {
            mat_scale(size * 0.01 + 1.0, size * 0.02 + 1.0, size * 0.01 + 1.0);
            model_draw_effect(jet_flame_models[frame_count & 15]);
        }
        mat_pop();
        mat_push();
        mat_translate(0.0f, 0.391f, 3.514f);
        mat_rotate_x(25342);
        model_draw_effect(jet);
        mat_pop();
        mat_push();
        mat_translate(-3.47f, 3.74f, -3.1191f);
        ROTATE_Z((enemy->wing_angle * 0.6 + 1.0) * 0.04616 * 65536.0);
        ROTATE_X((1.0 - (enemy->wing_angle * 0.8 + 1.0) * 0.02515) * 65536.0);
        ROTATE_Y((1.0 - enemy->wing_angle * 0.02422 * 0.8) * 65536.0);
        model_draw(MODEL_LEFT_WING);
        mat_pop();
        mat_push();
        mat_translate(3.47f, 3.74f, -3.1191f);
        ROTATE_Z((1.0 - (enemy->wing_angle * 0.6 + 1.0) * 0.04616) * 65536.0);
        ROTATE_X((1.0 - (enemy->wing_angle * 0.8 + 1.0) * 0.02515) * 65536.0);
        ROTATE_Y(enemy->wing_angle * 0.02422 * 0.8 * 65536.0);
        model_draw(MODEL_RIGHT_WING);
        mat_pop();
        mat_pop();
    }
}

void bike_rider_draw_flames(Enemy *enemy)
{
    f32 size;
    f32 rise;
    s32 flame;
    s32 jet;

    if (MOTION_FLAGS(enemy) & MF_FLY) {
        size = vec_length(&enemy->ai_vector) / 2.0 + 1.0;
        flame = bike_flame_models[frame_count % 10];
        jet = bike_lift_flame_models[frame_count % 10];
        if (!(game_flags & GAME_STOP_EFFECTS)) {
            Matrix matrix;

            matrix = mat_identity;
            if (enemy->flame_time == 13 && enemy->ground) {
                mat_push_empty();
                mat_load(&enemy->shadow_matrix);
                mat_translate(enemy->position.x, 0.0f, enemy->position.z);
                mat_translate(0.0f, 1.0f, 0.0f);
                mat_store_position(&matrix);
                mat_pop();
                if (enemy->ground)
                    flipbook_create_at(&matrix, &vec_zero, FLIPBOOK_STEP_DUST);
            }
            if (enemy->flame_time)
                enemy->flame_time++;
            enemy_raise_dust(enemy);
        }
        mat_push_unit();
        translate(&enemy->position);
        mat_rotate_yxz(&enemy->rotation);
        if (enemy->ai_vector.y > 0.0) {
            rise = enemy->ai_vector.y;
        } else {
            rise = -enemy->ai_vector.y;
        }
        mat_push();
        mat_translate(0.0f, 0.0f, -9.6894f);
        if (enemy->flame_time > 0) {
            mat_scale(size * 0.2 + 1.2, size * 0.2 + 1.2, size + 1.3);
        } else {
            mat_scale(size * 0.1 + 0.8, size * 0.1 + 0.8, size * 0.15 + 1.0);
        }
        mat_rotate_x(0xC000);
        model_draw_effect(flame);
        mat_pop();
        mat_push();
        mat_translate(5.3783f, -1.5981f, -4.9456f);
        mat_scale(0.7f, 0.7f, rise + 0.5);
        mat_rotate_x(0x2800);
        model_draw_effect(jet);
        mat_pop();
        mat_push();
        mat_translate(-5.3783f, -1.5981f, -4.9456f);
        mat_scale(0.7f, 0.7f, rise + 0.5);
        mat_rotate_x(0x2800);
        model_draw_effect(jet);
        mat_pop();
        mat_pop();
    }
}

void foot_jets_draw(Enemy *enemy)
{
    s32 model;

    model = bike_flame_models[frame_count % 10];
    mat_push_empty();
    mat_load(&enemy->parts[PART_RIGHT_FOOT].matrix);
    mat_translate(0.0f, 3.2f, -1.64f);
    mat_rotate_x(53739);
    mat_rotate_z(64225);
    mat_scale(0.7f, 0.64f, 0.7f);
    model_draw(model);
    mat_pop();
    mat_push_empty();
    mat_load(&enemy->parts[PART_LEFT_FOOT].matrix);
    mat_translate(0.0f, 3.2f, -1.64f);
    mat_rotate_x(53739);
    mat_rotate_z(1310);
    mat_scale(0.7f, 0.64f, 0.7f);
    model_draw(model);
    mat_pop();
    if (frame_count % 5 == 0) {
        if (LENGTH(enemy->ai_vector) > 0.5) {
            ground_effect_show(enemy, FLIPBOOK_WATER_SPRAY_1, random_range(0, FULL_TURN), 1.0f);
            ground_effect_show(enemy, FLIPBOOK_WATER_SPRAY_2, random_range(0, FULL_TURN), 1.0f);
            ground_effect_show(enemy, FLIPBOOK_WATER_SPRAY_3, random_range(0, FULL_TURN), 1.0f);
        }
    }
    if (!(frame_count & 7)) {
        if (LENGTH(enemy->ai_vector) > 0.5)
            flipbook_create_at(&enemy->parts[PART_LEFT_FOOT].matrix, &vec_zero, FLIPBOOK_WATER_MIST);
    }
}

void enemy_draw_nothing(void)
{
}

void enemy_draw_splash(Enemy *enemy)
{
    Vec position;

    position = enemy->position;
    position.y = SEA_HEIGHT;
    if (enemy->velocity.y < -0.5) {
        if (enemy->position.y < SEA_HEIGHT - enemy->velocity.y / 2.0
                && enemy->position.y > enemy->velocity.y / 2.0 + SEA_HEIGHT) {
            if (enemy->life > 0)
                flipbook_create(&position, &vec_zero, &vec_zero, FLIPBOOK_WATER_ENTER_SPLASH, 1.0f);
        }
    }
    if (enemy->velocity.y > 0.5) {
        if (enemy->position.y < enemy->velocity.y / 2.0 + SEA_HEIGHT
                && enemy->position.y > SEA_HEIGHT - enemy->velocity.y / 2.0) {
            if (enemy->life > 0)
                flipbook_create(&position, &vec_zero, &vec_zero, FLIPBOOK_WATER_LEAVE_SPLASH, 1.0f);
        }
    }
}

void big_bike_draw_flames(Enemy *enemy)
{
    s32 models[4];

    models[0] = bike_flame_models[frame_count % 10];
    models[1] = bike_flame_models[(frame_count + 4) % 10];
    models[2] = bike_belly_flame_models[frame_count % 10];
    mat_push_unit();
    translate(&enemy->position);
    mat_rotate_yxz(&enemy->rotation);
    mat_push();
    mat_translate(-9.1f, -1.2f, -27.9f);
    mat_rotate_x(0xC000);
    mat_scale(1.5f, 1.0f, 1.5f);
    model_draw(models[0]);
    mat_pop();
    mat_push();
    mat_translate(9.1f, -1.2f, -27.9f);
    mat_rotate_x(0xC000);
    mat_scale(1.5f, 1.0f, 1.5f);
    model_draw(models[0]);
    mat_pop();
    mat_push();
    mat_translate(-11.0f, 0.948f, 11.09f);
    mat_rotate_z(5461);
    mat_scale(2.5f, 0.6f, 2.5f);
    model_draw(models[1]);
    mat_pop();
    mat_push();
    mat_translate(11.0f, 0.948f, 11.09f);
    mat_rotate_z(60075);
    mat_scale(2.5f, 0.6f, 2.5f);
    model_draw(models[1]);
    mat_pop();
    mat_push();
    mat_translate(0.0f, -5.47f, -6.56f);
    model_draw(models[2]);
    mat_pop();
    mat_pop();
    enemy_raise_dust(enemy);
}

void enemy_show_ground_ring(Enemy *enemy, f32 z)
{
    f32 width = enemy->altitude + 3.0;
    f32 height = enemy->altitude + 1.0;
    Matrix matrix = mat_identity;

    mat_push_empty();
    mat_translate(0.0f, 0.0f, z);
    mat_multiply(&enemy->shadow_matrix);
    mat_translate(enemy->position.x, 0.1f, enemy->position.z);
    mat_scale(width, height, width);
    mat_store_position(&matrix);
    mat_pop();
    flipbook_create_at(&matrix, &vec_zero, FLIPBOOK_STEP_DUST);
}

#define DRAW_MARK(scale, model) { \
    f32 size; \
    \
    if (model_limit) \
        layer_select(layer_mark); \
    mat_push_unit(); \
    mat_translate(enemy->position.x, enemy->position.y + 8.0, enemy->center.z); \
    mat_multiply(&camera.heading); \
    size = scale; \
    mat_scale(size, size, size); \
    model_draw(model); \
    mat_pop(); \
    mark_count++; \
    if (model_limit) \
        layer_select(world_layer); \
}

void enemy_draw_mark(Enemy *enemy)
{
    Vec path;
    f32 distance;

    path = camera.position;
    VEC_DEC(path, enemy->position);
    distance = LENGTH(path);
    if (distance < 200.0)
        DRAW_MARK(distance * 0.015 + 0.5, MODEL_ENEMY_MARK)
}

void person_draw_mark(Enemy *enemy)
{
    Vec path;
    f32 distance;

    path = camera.position;
    VEC_DEC(path, enemy->position);
    distance = LENGTH(path);
    if (distance < 500.0)
        DRAW_MARK(distance * 0.015 + 0.5, MODEL_PERSON_MARK)
}

void landing_dust_create(const Vec *position)
{
    s32 i;
    Matrix matrices[16];

    mat_push_unit();
    mat_translate(position->x, position->y + 1.0, position->z);
    mat_scale(10.0f, 8.0f, 10.0f);
    for (i = 0; i < 16; i++) {
        s32 angle = random_range(0, FULL_TURN);

        if (angle)
            mat_rotate_y(angle);
        mat_store(&matrices[i]);
    }
    mat_pop();
    for (i = 0; i < 16; i++) {
        flipbook_create_at(&matrices[i], &vec_zero, FLIPBOOK_WATER_BLAST_1);
        flipbook_create_at(&matrices[i], &vec_zero, FLIPBOOK_WATER_BLAST_2);
        flipbook_create_at(&matrices[i], &vec_zero, FLIPBOOK_WATER_BLAST_3);
    }
    camera_shake_up(60.0);
}

void heavy_draw_spray(Enemy *enemy)
{
    Vec position;
    Vec size;
    Angles rotation;
    Vec velocity;
    f32 speed;

    position = enemy->position;
    position.y = SEA_HEIGHT;
    if (!(game_flags & GAME_STOP_EFFECTS)) {
        if (!(frame_count & 3)) {
            if (enemy->ground == GROUND_WATER) {
                velocity = enemy->velocity;
                vec_to_angles(&velocity, &rotation);
                speed = vec_length(&enemy->velocity) / 5.0;
                if (speed > 0.1) {
                    size.x = speed * 0.5 + 2.0;
                    size.y = speed * 1.5 + 0.3;
                    size.z = speed * 0.5 + 4.0;
                    ground_effect_show_scaled(enemy, FLIPBOOK_WATER_STREAM, rotation.y, &size);
                    size.x = speed * 0.2 + 2.0;
                    size.y = speed * 0.2 + 2.0;
                    size.z = speed * 0.6 + 1.0;
                    ground_effect_show_scaled(enemy, FLIPBOOK_WATER_WAKE_FOAM, rotation.y, &size);
                } else {
                    size.x = 0.8f;
                    size.y = 0.6f;
                    size.z = 0.8f;
                    ground_effect_show_scaled(enemy, FLIPBOOK_WATER_STREAM, rotation.y, &size);
                }
            }
        }
        if (enemy->velocity.y < -0.5) {
            if (enemy->position.y < SEA_HEIGHT - enemy->velocity.y / 2.0
                    && enemy->position.y > enemy->velocity.y / 2.0 + SEA_HEIGHT)
                flipbook_create(&position, &vec_zero, &vec_zero, FLIPBOOK_WATER_ENTER_SPLASH, 1.0f);
        }
        if (enemy->velocity.y > 0.5) {
            if (enemy->position.y < enemy->velocity.y / 2.0 + SEA_HEIGHT
                    && enemy->position.y > SEA_HEIGHT - enemy->velocity.y / 2.0)
                flipbook_create(&position, &vec_zero, &vec_zero, FLIPBOOK_WATER_LEAVE_SPLASH, 1.0f);
        }
    }
}

void carrier_show_spray(Vec *base, f32 time, const Angles *rotation)
{
    Vec size;
    Vec position;
    s32 angle;
    u32 i;

    if (game_flags & GAME_STOP_EFFECTS)
        return;
    position = *base;
    angle = rotation->y;
    angle -= 0x4000;
    if (frame_count % 6 == 0) {
        if ((time > 0.0 && time < 233.0) || time > 489.0) {
            size.x = 5.0f;
            size.y = 2.0f;
            size.z = 10.0f;
            ground_effect_show_at(&position, FLIPBOOK_WATER_STREAM, angle, &size);
        }
    }
    if (frame_count % 5 == 0) {
        if ((time > 265.0 && time < 339.0) || (time > 350.0 && time < 470.0)) {
            Vec offsets[4] = {
                { 50.0f, 0.0f, 25.0f },
                { -50.0f, 0.0f, 25.0f },
                { 50.0f, 0.0f, -25.0f },
                { -50.0f, 0.0f, -25.0f },
            };

            size.x = 3.0f;
            size.y = 3.0f;
            size.z = 3.0f;
            for (i = 0; i < 4; i++) {
                position = *base;
                VEC_INC(position, offsets[i]);
                ground_effect_show_at(&position, FLIPBOOK_WATER_SPRAY_1, random_range(0, FULL_TURN), &size);
                ground_effect_show_at(&position, FLIPBOOK_WATER_SPRAY_2, random_range(0, FULL_TURN), &size);
                ground_effect_show_at(&position, FLIPBOOK_WATER_SPRAY_3, random_range(0, FULL_TURN), &size);
            }
        }
    }
    if (time == 489.0)
        flipbook_create(base, &vec_zero, &vec_zero, FLIPBOOK_WATER_ENTER_SPLASH, 7.0f);
}

void skid_effect_show(const Vec *position, const Vec *velocity)
{
    Matrix matrix;

    mat_push_unit();
    translate(velocity);
    mat_face_inverse(velocity->x, velocity->y, velocity->z);
    mat_store(&matrix);
    mat_pop();
    if (!(frame_count & 7)) {
        if (LENGTH(*velocity) > 0.5)
            flipbook_create_at(&matrix, &vec_zero, FLIPBOOK_WATER_MIST);
    }
}

void big_jet_pack_draw(Enemy *enemy)
{
    Matrix matrix;
    f32 size;
    s32 flame;

    if (MOTION_FLAGS(enemy) & MF_FLY) {
        size = vec_length(&enemy->ai_vector) / 2.0 + 1.0;
        if (enemy->flame_time > 0) {
            flame = jet_boost_inner_models[enemy->flame_time];
            if ((u32)(enemy->flame_time - 1) > 9)
                enemy->flame_time = 0;
        } else {
            flame = MODEL_NONE;
        }
        if (!(game_flags & GAME_STOP_EFFECTS)) {
            matrix = mat_identity;
            if (enemy->last_flame < size + 0.2 || enemy->last_flame > size - 0.2)
                enemy->wing_angle -= 0.3;
            if (size > 1.0)
                enemy->wing_angle += 0.25;
            if (size > 2.0)
                enemy->wing_angle += 0.2;
            if (enemy->flame_time > 0)
                enemy->wing_angle += 0.1;
            if (enemy->wing_angle > 2.5)
                enemy->wing_angle = 2.5f;
            if (enemy->wing_angle < 0.0)
                enemy->wing_angle = 0.0f;
            enemy->last_flame = size;
            if (enemy->flame_time == 9)
                sound_play(SE_VEGAS_LANDING);
            if (enemy->flame_time)
                enemy->flame_time++;
            if (enemy->flame_time == 0 && enemy->ai_vector.y > 0.28)
                enemy->flame_time++;
        }
        mat_push_empty();
        mat_load(&enemy->parts[PART_CHEST].matrix);
        mat_push();
        mat_translate(-3.98f, -2.72f, -4.618f);
        ROTATE_Z(size * 48.0f);
        if (enemy->flame_time > 0) {
            mat_push();
            mat_scale(0.7f, frame_count % 10 * 0.4 + 0.5, 0.7f);
            model_draw_effect(flame);
            mat_pop();
            mat_push();
            mat_scale(1.6f, size * 0.01 + 2.0, 1.6f);
            model_draw_effect(jet_boost_outer_models[frame_count & 15]);
            mat_pop();
        } else {
            mat_scale(size * 0.01 + 1.0, size * 0.02 + 1.0, size * 0.01 + 1.0);
            model_draw_effect(jet_flame_models[frame_count & 15]);
        }
        mat_pop();
        mat_push();
        mat_translate(3.98f, -2.72f, -4.618f);
        ROTATE_Z(size * 48.0f);
        if (enemy->flame_time > 0) {
            mat_push();
            mat_scale(0.7f, size * 0.4 + 0.5, 0.7f);
            model_draw_effect(flame);
            mat_pop();
            mat_push();
            mat_scale(1.6f, size * 0.01 + 2.0, 1.6f);
            model_draw_effect(jet_boost_outer_models[frame_count & 15]);
            mat_pop();
        } else {
            mat_scale(size * 0.01 + 1.0, size * 0.02 + 1.0, size * 0.01 + 1.0);
            model_draw_effect(jet_flame_models[frame_count & 15]);
        }
        mat_pop();
        mat_push();
        mat_translate(0.0f, 3.201f, -3.212f);
        ROTATE_X((1.0 - (enemy->wing_angle * 0.8 + 1.0) * 0.08) * 65536.0);
        model_draw(MODEL_BIG_WINGS);
        mat_push();
        mat_translate(-8.52f, -10.78f, -1.14f);
        mat_scale(size * 0.01 + 1.0, size * 0.02 + 1.0, size * 0.01 + 1.0);
        model_draw_effect(jet_flame_models[frame_count & 15]);
        mat_pop();
        mat_push();
        mat_translate(8.52f, -10.78f, -1.14f);
        mat_scale(size * 0.01 + 1.0, size * 0.02 + 1.0, size * 0.01 + 1.0);
        model_draw_effect(jet_flame_models[frame_count & 15]);
        mat_pop();
        mat_pop();
        mat_pop();
    }
}
