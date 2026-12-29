#include "translate.h"
#include "enemy.h"
#include "fabs.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "player.h"
#include "pad.h"
#include "game.h"
#include "ai.h"
#include "civilian.h"
#include "draw.h"
#include "ground.h"
#include "image.h"
#include "layer.h"
#include "light.h"
#include "render.h"
#include "ride.h"
#include "shot.h"
#include "vector.h"
#include "matrix.h"

/* Parts of the view in radians, for zoom 1. */
#define SEEN_WIDTH 0.305
#define SEEN_HEIGHT 0.245
#define MISSED_WIDTH 1.0
#define MISSED_HEIGHT 0.7
#define VIEW_WIDTH 0.33859387f
#define VIEW_HEIGHT 0.2617994f

/* Frames of the target lock. */
#define LOCK_START 60
#define LOCK_MAX 240

/* Frames after a dodge that make the next one start late. */
#define CHARGE_MAX 120

/* The buttons and the lever of the test pad. */
enum {
    PAD_TURN = 1,
    PAD_LIFT = 2,
    PAD_FAST = 4
};

/* Buttons of the mouse. */
enum { MOUSE_LEFT = 1, MOUSE_RIGHT, MOUSE_BOTH };

extern Vec player_turn_start;
extern Matrix *camera_first_matrix;
extern s32 layer_sky;
extern Vec player_push;
extern u16 right_lever_pressed;
extern Vec player_turn_speed;
extern s32 dodge_roll_step;
extern s32 dodge_roll_done;
extern f32 target_turn_rate;
extern s32 shake_side_time;
extern s32 shake_up_time;
extern f32 shake_up_size;

extern void layer_set_scroll_distance();

#define MATRIX_APPLY(out, mat, a) \
    (out).x = (a).x * (mat).turn[0] + (a).y * (mat).turn[3] + (a).z * (mat).turn[6] + (mat).pos.x, \
    (out).y = (a).x * (mat).turn[1] + (a).y * (mat).turn[4] + (a).z * (mat).turn[7] + (mat).pos.y, \
    (out).z = (a).x * (mat).turn[2] + (a).y * (mat).turn[5] + (a).z * (mat).turn[8] + (mat).pos.z

static __inline__ void pitch(s32 angle)
{
    if (angle)
        mat_rotate_x(angle);
}

static __inline__ void yaw(s32 angle)
{
    if (angle)
        mat_rotate_y(angle);
}

static __inline__ void roll(s32 angle)
{
    if (angle)
        mat_rotate_z(angle);
}

void camera_view_point(const Vec *place, Vec *out)
{
    mat_push_empty();
    mat_load(&camera.matrix);
    mat_apply(*place, out);
    mat_pop();
}

void camera_view_angles(const Vec *place, Vec *out)
{
    Vec view;

    camera_view_point(place, &view);
    out->y = -atan2_radians(view.x, view.z);
    mat_push_unit();
    yaw(TO_ANGLE(-out->y));
    mat_apply(view, &view);
    mat_pop();
    out->x = atan2_radians(view.y, view.z);
    out->z = 0.0f;
}

s32 camera_screen_point(const Vec *place, s32 *x, s32 *y)
{
    static const f32 half_width = 248.0f;
    static const f32 half_height = 192.0f;
    Vec view;
    f32 tan_x = camera_tan_x;
    f32 tan_y = camera_tan_y;
    const Matrix *matrix = &camera.matrix;
    f32 edge;

    MATRIX_APPLY(view, *matrix, *place);
    if (view.z > 1.0f) {
        edge = tan_x * view.z;
        if (edge < 1e-5f)
            *x = 0;
        else if (view.x >= 0.0f)
            *x = (s32)(view.x / edge * half_width + 0.5f) + half_width;
        else
            *x = (s32)(view.x / edge * half_width - 0.5f) + half_width;
        edge = tan_y * view.z;
        if (edge < 1e-5f)
            *y = 0;
        else if (view.y >= 0.0f)
            *y = (s32)(-view.y / edge * half_height + 0.5f) + half_height;
        else
            *y = (s32)(-view.y / edge * half_width - 0.5f) + half_height;
        return 1;
    }
    *x = *y = 0;
    return 0;
}

void player_view_angles(const Vec *place, Vec *out)
{
    Vec view;

    mat_push_unit();
    yaw(-player_angles.y);
    mat_translate(-player_position.x, -player_position.y, -player_position.z);
    mat_apply(*place, &view);
    mat_pop();
    out->y = -atan2_radians(view.x, view.z);
    out->x = atan2_radians(view.y, FAST_SQRT(view.x * view.x + view.z * view.z))
        - (f32)(player_angles.x * PI / 32768.0);
    out->z = 0.0f;
}

s32 camera_sees(const Vec *place)
{
    Vec view;
    f32 angle;

    camera_view_point(place, &view);
    angle = -atan2_radians(view.x, view.z);
    if (angle < camera.zoom * -SEEN_WIDTH || angle > camera.zoom * SEEN_WIDTH)
        return 0;
    angle = atan2_radians(view.y, square_root(view.x * view.x + view.z * view.z));
    if (angle < camera.zoom * -SEEN_HEIGHT || angle > camera.zoom * SEEN_HEIGHT)
        return 0;
    return 1;
}

s32 camera_misses(const Vec *place)
{
    Vec view;
    f32 angle;

    camera_view_point(place, &view);
    angle = -atan2_radians(view.x, view.z);
    if (angle < camera.zoom * -MISSED_WIDTH || angle > camera.zoom * MISSED_WIDTH)
        return 1;
    angle = atan2_radians(view.y, square_root(view.x * view.x + view.z * view.z));
    if (angle < camera.zoom * -MISSED_HEIGHT || angle > camera.zoom * MISSED_HEIGHT)
        return 1;
    return 0;
}

s32 camera_sees_center(const Vec *place)
{
    Vec view;
    f32 angle;
    f32 limit = stages_played * 0.1 + 0.23;

    if (limit > 0.27)
        limit = 0.27f;
    camera_view_point(place, &view);
    angle = -atan2_radians(view.x, view.z);
    if (angle < -limit * camera.zoom * camera.aspect || angle > limit * camera.zoom * camera.aspect)
        return 0;
    angle = atan2_radians(view.y, square_root(view.x * view.x + view.z * view.z));
    if (angle < camera.zoom * -0.21 * camera.aspect || angle > camera.zoom * 0.21 * camera.aspect)
        return 0;
    return 1;
}

s32 camera_line_clear(const Vec *place, s32 id)
{
    Vec ray, normal;
    f32 time;
    Vehicle *wall;

    VEC_SUB(ray, *place, camera.position);
    if (ground_hit_line(&camera.position, &ray, &time, &normal, &wall, FACES_FOR_CAMERA))
        return 0;
    time = ray_find_other(&camera.position, &ray, id);
    if (time >= 0.0f && time <= 1.0)
        return 0;
    return 1;
}

void player_drift_clear(void)
{
    Matrix unused;

    player_drift = vec_zero;
}

s32 camera_near_seat(f32 range)
{
    Vec position, velocity;
    Angles rotation;
    s32 near;

    if (vehicle_place_get(camera.vehicle, &position, &velocity, &rotation)) {
        mat_push_unit();
        TRANSLATE(position);
        mat_rotate_yxz(&rotation);
        mat_apply(camera.seat, &position);
        mat_pop();
        if (range > vec_distance_xz_squared(&player_position, &position))
            near = 1;
        else
            near = 0;
    } else {
        near = 0;
    }
    return near;
}

void camera_start(void)
{
    Vec forward;

    camera.mode = CAMERA_FOLLOW;
    player_turn_start = vec_zero;
    player_turn_speed = player_turn_start;
    player_drift_clear();
    player_velocity = vec_zero;
    camera.position = player_position;
    camera.velocity = player_drift;
    camera.rotation.x = player_angles.x;
    camera.rotation.y = player_angles.y;
    camera.rotation.z = player_angles.z;
    mat_push_unit();
    forward.x = 0.0f;
    forward.y = 0.0f;
    forward.z = 100.0f;
    yaw(camera.rotation.y);
    pitch(camera.rotation.x);
    roll(camera.rotation.z);
    mat_apply(forward, &forward);
    VEC_ADD(camera.aim, camera.position, forward);
    camera.goal = camera.aim;
    ride_init();
}

void camera_start_fixed(void)
{
    camera.mode = CAMERA_FIXED;
    player_position.x = 0.0f;
    player_position.y = 10.0f;
    player_position.z = -100.0f;
    player_angles.x = player_angles.y = player_angles.z = 0;
    player_turn_speed = vec_zero;
    player_drift_clear();
    player_velocity = vec_zero;
    camera.position = player_position;
    camera.velocity = player_drift;
    camera.rotation.x = player_angles.x;
    camera.rotation.y = player_angles.y;
    camera.rotation.z = player_angles.z;
}

void camera_init(void)
{
    camera.position = vec_zero;
    camera.velocity = camera.position;
    camera.rotation.x = 0;
    camera.rotation.y = 0;
    camera.rotation.z = 0;
    camera.spin.x = 0;
    camera.spin.y = 0;
    camera.spin.z = 0;
    camera.zoom = 1.7f;
    camera.spare1 = 1.0f;
    camera.spare2 = 0.0f;
    camera.aspect = 1.0f;
    camera.distance = 40.0f;
    camera.low = 5.0f;
    camera.height = 5.0f;
    camera.damping = 0.0f;
    camera.high = 1000.0f;
    camera.drag = 0.01f;
    camera.spare3 = 3.0f;
    camera.spring = 0.002f;
    camera.seat_pull = 0.0f;
    camera.gain_y = 0.3f;
    camera.gain_x = 0.15f;
    mat_push_unit();
    mat_store(&camera.matrix);
    mat_pop();

    camera.friction = 0.1f;
    camera.turn = vec_zero;
    camera.aim = vec_zero;
    camera.target = 0;
    camera.lock = 0;
    camera.wait = 0;
    camera.old_aim = vec_zero;
    camera.goal = vec_zero;
    camera.next = 0;
    camera.spare4 = 0;
    camera.side = SIDE_NONE;
    camera.timer = 0;
    camera.frame = 0;
    camera.speed = 0.0f;
    camera.charge = 0;
    camera.delay = 0;
    camera.vehicle = 0;
    camera.seat = vec_zero;
    camera.left = 0;
    camera.top = 0;
    if (tile_page_whole) {
        camera.right = 639;
        camera.bottom = 479;
    } else {
        camera.right = 495;
        camera.bottom = 383;
    }
    camera.angle_x = camera.angle_y = 0.0f;

    sight_room = 0;
    sight_count = 0;
    overlay_layer = 0;
    flash_room = 0;
    flash_count = 0;
    layer_flash = 0;
    effect_layer_budget = 0;
    effect_layer_count = 0;
    effect_layer = 0;
    mark_room = 0;
    mark_count = 0;
    layer_mark = 0;
    enemy_models_left = 0;
    enemy_models_drawn = 0;
    enemy_layer_normal = 0;
    enemy_hit_models_left = 0;
    enemy_hit_models_drawn = 0;
    enemy_layer_hit = 0;
    extra_room = 0;
    extra_count = 0;
    layer_extra = 0;

    player_position = vec_zero;
    player_velocity = player_drift = player_turn_start = vec_zero;
    player_angles.x = player_angles.y = player_angles.z = 0;
    player_turn_speed = vec_zero;
    path_eye = 0;
    path_target = 0;
    camera_path_velocity = 0;
    camera_path_target_velocity = 0;
    light_select(LIGHT_DEFAULT);
    camera_start_fixed();
    shake_side_time = 0;
    shake_up_time = 0;
    shake_up_size = 0.0f;
}

#define PART_OF_VIEW(part) ({ limit = camera.zoom; limit *= (part); limit; })

#define NO_SCORE -10000.0f

s32 camera_target_find(Vec *out)
{
    Vec angles;
    Enemy *target;
    Enemy *second;
    Enemy *enemy;
    f32 best_score, second_score;
    f32 score, distance;
    f64 limit;

    target = 0;
    second = 0;
    best_score = NO_SCORE;
    for (enemy = enemy_list; enemy; enemy = enemy->older) {
        if ((enemy->state & FIGHTER_DEAD) && enemy->dead_time > 10)
            continue;
        if (enemy->flags & (ACTOR_ASLEEP | ACTOR_REMOVE))
            continue;
        score = 1.0f;
        if (enemy->motion && (MOTION_FLAGS(enemy) & MF_AIM))
            score += 50.0f;
        player_view_angles(&enemy->center, &angles);
        if (word_fabs(angles.x) < camera.zoom * 0.3)
            score += 30.0f;
        if (word_fabs(angles.y) < PART_OF_VIEW(0.7))
            score += 10.0f;
        if (word_fabs(angles.y) < PART_OF_VIEW(0.35))
            score += 20.0f;
        score -= enemy->unseen_time * 5;
        score += 100.0 / (vec_distance(&camera.aim, &enemy->center) + 10.0);
        if (score > best_score) {
            best_score = score;
            target = enemy;
        }
    }

    if (best_score > NO_SCORE) {
        second_score = NO_SCORE;
        for (enemy = civilian_list; enemy; enemy = enemy->older) {
            if (enemy->state & (FIGHTER_DEAD | FIGHTER_BLINK))
                continue;
            if (enemy->flags & (ACTOR_ASLEEP | ACTOR_REMOVE))
                continue;
            distance = vec_distance(&camera.aim, &enemy->center);
            if (distance < 1.0 || camera.lock > 120) {
                best_score += 10000.0f;
                continue;
            }
            score = 0.0f;
            player_view_angles(&enemy->center, &angles);
            if (word_fabs(angles.x) < camera.zoom * 0.3)
                score = 29.0f;
            score += 200.0 / (distance + 10.0);
            if (score > second_score) {
                second_score = score;
                second = enemy;
            }
        }

        if (second_score > best_score)
            target = second;
        *out = target->center;
        return target->id;
    }
    *out = camera.aim;
    return 0;
}

void camera_target_update(void)
{
    Enemy *enemy;
    f32 distance;
    Vec angles;

    if (camera.wait > 0)
        camera.wait--;
    camera.next = camera_target_find(&camera.goal);
    target_turn_rate = 1.0f;

    if ((enemy = enemy_find(camera.target)) || (enemy = civilian_find(camera.target))) {
        if (!(enemy->state & FIGHTER_DEAD) && !(enemy->flags & (ACTOR_ASLEEP | ACTOR_REMOVE))
            && (enemy->unseen_time < 120 || camera.target == camera.next)) {
            VEC_SCALE(camera.aim, 7.0f);
            VEC_INC(camera.aim, enemy->center);
            camera.aim.y += 3.0f;
            VEC_DIVIDE(camera.aim, 8.0f);
            vec_distance_xz_squared(&player_position, &camera.aim);
            target_turn_rate = (1.0 / (enemy->motion_stretch * enemy_motion_rate_time) + 1.0) / 2.0;
            camera.lock += 2;
            if (camera.lock > LOCK_MAX)
                camera.lock = LOCK_MAX;
            if (enemy->kind == ACTOR_ENEMY) {
                camera.goal = camera.aim;
                camera.next = camera.target;
            } else {
                camera.target = camera.next;
            }
            return;
        }
        if (enemy) {
            VEC_INC(camera.aim, enemy->center);
            camera.aim.y += 3.0f;
            VEC_DIVIDE(camera.aim, 2.0f);
            if (enemy->unseen_time > 60)
                camera.lock = 0;
        }
    }

    distance = vec_distance_squared(&player_position, &camera.aim);
    if (distance < 100.0f * 100.0f)
        camera.lock--;
    if (distance < 60.0f * 60.0f)
        camera.lock--;
    if (distance < 25.0f * 25.0f)
        camera.lock -= 2;
    if (camera.mode == CAMERA_FOLLOW)
        camera.lock--;
    if (camera.next) {
        player_view_angles(&camera.goal, &angles);
        if (angles.y < camera.zoom * -0.6 || angles.y > camera.zoom * 0.6)
            camera.lock--;
    }
    camera.lock -= 2;

    if (camera.lock < 0 && camera.next) {
        camera.target = camera.next;
        if ((enemy = enemy_find(camera.target)) || (enemy = civilian_find(camera.target)))
            enemy->unseen_time = 0;
        camera.wait = 30;
        camera.lock = LOCK_START;
    }
}

void player_follow(void)
{
    Vec push, pull, brake, direction, heading, position, velocity, unused, tow;
    Angles rotation;
    Enemy *enemy = enemy_find(camera.target);
    f32 distance = vec_distance_xz(&camera.goal, &player_position);
    f32 speed = vec_length(&player_velocity);
    f32 spring, force, friction;

    VEC_SUB(pull, camera.goal, player_position);
    pull.y = 0.0f;
    direction = vec_unit(&pull);

    spring = camera.spring;
    if (camera.mode != CAMERA_FOLLOW)
        spring /= 3.0f;
    if (distance > camera.distance * 1.5) {
        if (distance > camera.distance * 2.0f)
            distance = camera.distance * 2.0f;
        force = (distance - camera.distance) * spring;
    } else if (distance < camera.distance) {
        force = (distance - camera.distance) * spring;
        if (distance < camera.distance * 0.7)
            force = (distance - camera.distance) * spring * 2.0f;
    } else {
        force = (distance - camera.distance) * spring / 20.0f;
    }
    VEC_MUL(pull, direction, force);

    tow = vec_zero;
    if (camera.mode == CAMERA_FOLLOW || (enemy && enemy->unseen_time > 0)) {
        if (camera.vehicle && camera.seat_pull != 0.0f) {
            if (vehicle_place_get(camera.vehicle, &position, &velocity, &rotation)) {
                mat_push_unit();
                TRANSLATE(position);
                mat_rotate_yxz(&rotation);
                mat_apply(camera.seat, &position);
                mat_pop();
                VEC_SUB(tow, position, player_position);
                tow.y = 0.0f;
                VEC_SCALE(tow, camera.seat_pull);
            }
        }
    }

    friction = -speed * camera.drag;
    heading = vec_unit(&player_velocity);
    VEC_MUL(brake, heading, friction);

    VEC_ADD(push, pull, brake);
    VEC_INC(push, tow);
    VEC_INC(player_push, push);
    VEC_INC(player_velocity, push);
}

/* The roll goes on for 48 frames, and each step is for two of them. */
#define ROLL_FRAMES 48

s16 dodge_roll_steps[] = {
    2048, 1024, 768, 512, 256, 128, 112, 104, 96, 88, 80, 72, 64, 56, 48, 44, 40, 36, 32, 28, 24,
    20, 16, 8, 0, 0,
};

void player_dodge_roll(void)
{
    Matrix unused;

    vec_distance_xz(&camera.goal, &player_position);
    vec_length(&player_velocity);
    VEC_SCALE(player_velocity, 0.96);
    if (dodge_roll_done == 0) {
        dodge_roll_step++;
        player_angles.z -= dodge_roll_steps[dodge_roll_step / 2] / 2 * camera.side;
        if (dodge_roll_step > ROLL_FRAMES)
            dodge_roll_done = 1;
    }
}

void player_long_dodge_roll(void)
{
    Matrix unused;

    vec_distance_xz(&camera.goal, &player_position);
    vec_length(&player_velocity);
    VEC_SCALE(player_velocity, 0.97);
    if (dodge_roll_done == 0) {
        dodge_roll_step++;
        player_angles.z -= dodge_roll_steps[dodge_roll_step / 2] / 2 * camera.side;
        if (dodge_roll_step > ROLL_FRAMES)
            dodge_roll_done = 1;
    }
}

void player_wait(void)
{
}

void player_brake(void)
{
    Vec brake;

    player_follow();
    brake.x = player_velocity.x * -0.02;
    brake.y = 0.0f;
    brake.z = player_velocity.z * -0.02;
    VEC_INC(player_push, brake);
    VEC_INC(player_velocity, brake);
    camera.damping *= 0.96;
    player_angles.z *= 0.99;
}

void player_move(void)
{
    Vec aim, before, after, delta, unused[2], next;
    u32 count;
    Enemy *enemy;
    f32 rate;

    player_view_angles(&camera.aim, &before);
    if (camera.mode == CAMERA_FOLLOW)
        player_follow();
    else if (camera.mode == CAMERA_DODGE)
        player_dodge_roll();
    else if (camera.mode == CAMERA_LONG_DODGE)
        player_long_dodge_roll();
    else if (camera.mode == CAMERA_BRAKE)
        player_brake();
    else if (camera.mode == CAMERA_WAIT)
        player_wait();
    else
        player_velocity = vec_zero;

    count = 0;
    for (enemy = enemy_list; enemy; enemy = enemy->older) {
        if (!(enemy->state & FIGHTER_DEAD) && !(enemy->flags & ACTOR_ASLEEP)) {
            count++;
            if (vec_distance_squared(&player_position, &enemy->center) < 20.0f * 20.0f)
                player_velocity.y += 0.2f;
        }
    }

    camera.height = camera.low * 1000.0 / (count * count + count * 2 + 100);
    camera.height = (camera.height + camera.aim.y) / 2.0f;
    if (camera.height > camera.high)
        camera.height = camera.high;
    if (camera.height < camera.low)
        camera.height = camera.low;

    {
        Vec start, touch, normal, ground, move, push;
        f32 time, depth;
        Vehicle *wall;

        VEC_ADD(move, player_velocity, player_drift);
        if (ground_hit_sphere(&player_position, &move, 3.0f, FACES_FOR_PLAYERS, &touch, &normal, &ground)) {
            f32 speed = vec_dot(&normal, &player_velocity);

            VEC_MUL(push, normal, -1.0f * speed);
            if (camera.aim.y > player_position.y)
                push.y += 0.5f;
            VEC_INC(player_velocity, push);
            VEC_INC(player_push, push);
            VEC_ADD(next, player_position, player_velocity);
            if (camera.mode == CAMERA_DODGE || camera.mode == CAMERA_LONG_DODGE) {
                camera.timer /= 2;
                camera.speed /= -8.0f;
            }
        } else {
            VEC_SCALE(move, 32.0f);
            if (ground_hit_line(&player_position, &move, &time, &normal, &wall, FACES_FOR_PLAYERS)) {
                f32 speed = vec_dot(&normal, &player_velocity) * -0.2f;

                VEC_MUL(push, normal, speed);
                push.y += 0.2;
                VEC_INC(player_velocity, push);
                VEC_INC(player_push, push);
                if (camera.mode == CAMERA_DODGE || camera.mode == CAMERA_LONG_DODGE)
                    camera.timer *= 0.9f;
            }
            VEC_ADD(next, player_position, player_velocity);
        }

        start = next;
        depth = ground_below(&start, -camera.low - camera.high, FACES_FOR_PLAYERS, &normal, &ground);
        if (depth >= 0.0f) {
            if (player_velocity.y > 0.0f)
                player_velocity.y = 0.0f;
            player_velocity.y -= gravity / 2.0f;
        } else if (depth >= -camera.high) {
            player_velocity.y -= gravity * (depth + camera.high - camera.height) / camera.low / 16.0f;
            player_velocity.y *= 0.95f;
            player_velocity.y -= (depth + camera.high) * camera.damping;
        }
        player_position = next;
    }

    aim = camera.aim;
    player_view_angles(&aim, &after);
    VEC_SUB(delta, after, before);
    VEC_INC(camera.turn, delta);
    rate = 1.0 - camera.friction * camera.zoom;
    VEC_MUL(delta, camera.turn, rate);
    player_angles.x += TO_ANGLE(delta.x);
    player_angles.y += TO_ANGLE(delta.y);
    camera.turn = vec_zero;
}

void player_turn(void)
{
    Vec angles;
    f32 distance;
    f32 rate_y, rate_x;
    f32 angle, step_x, step_y;

    distance = vec_distance(&camera.aim, &player_position);
    rate_y = camera.gain_y * 80.0 / (distance + 40.0f);
    distance += 80.0f;
    rate_x = distance * camera.gain_x / 100.0f;
    if (camera.mode == CAMERA_BRAKE) {
        rate_y *= 1.2;
        rate_x *= 1.2;
    }
    player_view_angles(&camera.aim, &angles);
    angle = angles.x;
    if (word_fabs(angles.y) > camera.zoom * 0.33)
        angle /= 2.0f;
    step_x = rate_x * target_turn_rate / camera.zoom;
    player_turn_speed.x = (angle * step_x + player_turn_speed.x * 7.0f) / 8.0f;
    angle = angles.y;
    step_y = rate_y * target_turn_rate / camera.zoom;
    player_turn_speed.y = (angle * step_y + player_turn_speed.y * 7.0f) / 8.0f;
}

void camera_turn(void)
{
    Vec angles;
    f32 distance;
    f32 rate_y, rate_x, step;
    Camera *view;

    distance = vec_distance(&camera.aim, &camera.position);
    rate_y = camera.gain_y * 400.0 / (distance + 6.0);
    distance += 200.0f;
    rate_x = distance * camera.gain_x / 200.0f;
    camera_view_angles(&camera.aim, &angles);
    view = &camera;
    step = angles.x;
    if (word_fabs(angles.y) > view->zoom * 0.33)
        step /= 4.0f;
    step *= rate_x / camera.zoom;
    camera.rotation.x += TO_ANGLE(step);
    step = angles.y;
    step *= rate_y * target_turn_rate / camera.zoom;
    camera.rotation.y += TO_ANGLE(step);
}

void camera_debug_move(void)
{
    Vec front = {0.0f, 0.0f, 1.0f};
    Vec right = {1.0f, 0.0f, 0.0f};
    u16 pad = pads[1].held;
    s32 lift = pad & PAD_LIFT;
    s32 speed = pad & PAD_FAST ? 8 : 1;
    s32 turn = pad & PAD_TURN;

    if (turn) {
        if (pad & PAD_UP)
            camera.rotation.x -= speed * 64;
        if (pad & PAD_DOWN)
            camera.rotation.x += speed * 64;
        if (pad & PAD_RIGHT)
            camera.rotation.y -= speed * 64;
        if (pad & PAD_LEFT)
            camera.rotation.y += speed * 64;
    } else {
        if (lift) {
            if (pad & PAD_UP)
                camera.position.y += speed;
            if (pad & PAD_DOWN)
                camera.position.y -= speed;
        } else {
            mat_push_unit();
            yaw(camera.rotation.y);
            mat_apply(front, &front);
            mat_apply(right, &right);
            mat_pop();
            if (pad & PAD_UP)
                VEC_INC_BY(camera.position, front, speed);
            if (pad & PAD_DOWN)
                VEC_INC_BY(camera.position, front, -speed);
        }
        if (pad & PAD_RIGHT)
            VEC_INC_BY(camera.position, right, speed);
        if (pad & PAD_LEFT)
            VEC_INC_BY(camera.position, right, -speed);
    }

    {
        Vec move;
        f32 x, y;
        s32 button, other;
        const f32 speed = 100.0f;
        const f32 angle = 90.0f;

        trackball_read_speed(&x, &y, &button, &other);
        switch (button) {
        case MOUSE_RIGHT:
            camera.rotation.x += DEGREES(y * angle);
            camera.rotation.y += DEGREES(-x * angle);
            camera.rotation.z = 0;
            break;
        case MOUSE_LEFT:
            mat_push_unit();
            move.x = move.y = 0.0f;
            move.z = -y * speed;
            yaw(camera.rotation.y);
            pitch(camera.rotation.x);
            mat_apply(move, &move);
            VEC_INC(camera.position, move);
            camera.rotation.z = 0;
            mat_pop();
            break;
        case MOUSE_BOTH:
            mat_push_unit();
            yaw(camera.rotation.y);
            move.x = x * speed;
            move.y = y * speed;
            move.z = 0.0f;
            mat_apply(move, &move);
            VEC_INC(camera.position, move);
            camera.rotation.z = 0;
            mat_pop();
            break;
        }
    }

    if (turn && lift && speed == 8) {
        player_position = camera.position;
        player_angles.x = camera.rotation.x;
        player_angles.y = camera.rotation.y;
        player_angles.z = camera.rotation.z;
        player_velocity = vec_zero;
    }
}

void camera_side_direction(Vec *out, s32 degrees, f32 length)
{
    Vec direction;

    VEC_SUB(direction, camera.aim, player_position);
    direction.y = 0.0f;
    direction = vec_unit(&direction);
    mat_push_unit();
    yaw(DEGREES(degrees));
    mat_apply(direction, &direction);
    mat_pop();
    VEC_MUL(*out, direction, length);
}

void camera_mode_update(void)
{
    Vec push;

    camera.frame++;
    vec_distance(&camera.position, &camera.aim);
    switch (camera.mode) {
    case CAMERA_FOLLOW:
        players[0].flags &= ~PLAYER_DODGING;
        players[1].flags &= ~PLAYER_DODGING;
        dodge_roll_step = 0;
        dodge_roll_done = 0;
        player_angles.z = player_angles.z * 0.99;
        camera.damping = 0.0f;
        camera.delay = 0;
        if (camera.side != SIDE_NONE) {
            if (camera.side == SIDE_LEFT && !levers_held[0])
                camera.side = SIDE_NONE;
            if (camera.side == SIDE_RIGHT && !levers_held[1])
                camera.side = SIDE_NONE;
        } else if (camera.charge > 10) {
            camera.charge -= 2;
        }
        if (camera.side == SIDE_NONE && (levers_held[0] || levers_held[1])) {
            camera.delay = camera.charge / 20;
            camera.charge = 0;
            camera.mode = CAMERA_DODGE;
            camera.lock /= 2;
            camera.timer = 60;
            camera.frame = 0;
            players[0].flags |= PLAYER_DODGING;
            players[1].flags |= PLAYER_DODGING;
            if (levers_held[0])
                camera.side = SIDE_LEFT;
            else
                camera.side = SIDE_RIGHT;
            camera.speed = 0.2f;
            camera.damping = 0.002f;
        }
        break;
    case CAMERA_DODGE:
        if (camera.delay == 0) {
            camera_side_direction(&push, camera.side * 50, 8.0f);
            VEC_INC(player_velocity, push);
            player_push.x += push.x / -8.0f;
            player_push.y += push.y / -8.0f;
            player_push.z += push.z / -8.0f;
        } else if (camera.delay < 0) {
            camera_side_direction(&push, camera.side * 15, camera.speed);
            VEC_INC(player_velocity, push);
        }
        if (camera.timer-- <= 0) {
            camera.mode = CAMERA_BRAKE;
            camera.frame = 0;
            if (active_player_count > 1)
                camera.timer = 70;
            else
                camera.timer = 60;
        }
        if (camera.side == SIDE_LEFT && !levers_held[0]) {
            camera.mode = CAMERA_BRAKE;
            camera.frame = 0;
            camera.timer = 40;
        }
        if (camera.side == SIDE_RIGHT && !levers_held[1]) {
            camera.mode = CAMERA_BRAKE;
            camera.frame = 0;
            camera.timer = 40;
        }
        camera.delay--;
        break;
    case CAMERA_LONG_DODGE:
        if (camera.delay > 0)
            camera.delay = 0;
        if (camera.delay == 0) {
            camera_side_direction(&push, camera.side * 50, 8.0f);
            VEC_INC(player_velocity, push);
            player_push.x += push.x / -8.0f;
            player_push.y += push.y / -8.0f;
            player_push.z += push.z / -8.0f;
        } else if (camera.delay < 0) {
            camera_side_direction(&push, camera.side * 15, camera.speed);
            VEC_INC(player_velocity, push);
        }
        if (camera.timer-- <= 0) {
            camera.mode = CAMERA_BRAKE;
            camera.frame = 0;
            if (active_player_count > 1)
                camera.timer = 90;
            else
                camera.timer = 80;
        }
        if ((camera.side == SIDE_LEFT && right_lever_pressed)
            || (camera.side == SIDE_RIGHT && lean_pressed[0])) {
            camera.delay = 0;
            camera.timer = 120;
            player_velocity.y += 3.0f;
            camera.damping = 0.0f;
            camera_side_direction(&push, 0, 1.0f);
            VEC_INC(player_velocity, push);
            camera.mode = CAMERA_BRAKE;
        }
        if (camera.side == SIDE_LEFT && !levers_held[0]) {
            camera.mode = CAMERA_BRAKE;
            camera.frame = 0;
            camera.timer = 70;
        }
        if (camera.side == SIDE_RIGHT && !levers_held[1]) {
            camera.mode = CAMERA_BRAKE;
            camera.frame = 0;
            camera.timer = 70;
        }
        camera.delay--;
        break;
    case CAMERA_WAIT:
        camera_side_direction(&push, 0, 0.05f);
        VEC_INC(player_velocity, push);
        if (camera.timer-- <= 0) {
            camera.mode = CAMERA_BRAKE;
            camera.frame = 0;
            if (active_player_count > 1)
                camera.timer = 160;
            else
                camera.timer = 140;
        }
        break;
    case CAMERA_BRAKE:
        players[0].flags &= ~PLAYER_DODGING;
        players[1].flags &= ~PLAYER_DODGING;
        if ((camera.side == SIDE_LEFT && right_lever_pressed) || (camera.side == SIDE_RIGHT && lean_pressed[0]))
            camera.timer /= 2;
        if (camera.timer-- <= 0) {
            camera.mode = CAMERA_FOLLOW;
            camera.timer = 0;
            camera.frame = 0;
            camera.delay = 0;
            camera.charge = CHARGE_MAX;
            if (!levers_held[1] && !levers_held[0])
                camera.side = SIDE_NONE;
        }
        break;
    }
}

void camera_long_dodge(void)
{
    camera.mode = CAMERA_LONG_DODGE;
    camera.timer += 20;
}

/* A model far outside the view, so that no layer is empty. */
#define LAYER_MARK_MODEL 5884

void camera_layer_mark_draw(void)
{
    mat_push_unit();
    mat_translate(camera.position.x + 1000.0f, camera.position.y + 1000.0f, camera.position.z + 1000.0f);
    mat_scale(0.01f, 0.01f, 0.01f);
    model_draw(LAYER_MARK_MODEL);
    mat_pop();
}

#define LAYER_OPEN(layer, count, extra, priority) \
    if (count > 0) { \
        layer = layer_create(count + extra); \
        SELECT_LAYER(layer); \
        layer_set_mode(priority, 0, 0, 0); \
        camera_layer_mark_draw(); \
        SELECT_LAYER(world_layer); \
    }

#define LAYER_VIEW(x, y) layer_set_view(left, top, right, bottom, x, -(x), y, -(y))

#define EFFECTS_MAX 160

void camera_layers_open(void)
{
    s32 left, top, right, bottom;
    f32 width, height, shake_x, shake_y;
    f32 wide, high, angle_x, angle_y;

    shake_y = 0.0f;
    mat_init();
    mat_unit();
    camera_first_matrix = mat_current();
    layers_init();
    world_layer = 0;
    SELECT_LAYER(0);
    layer_set_mode(1, 0, 0, 0);
    layer_set_scroll_distance(0.0);
    camera_layer_mark_draw();

    overlay_layer = world_layer;
    sight_room = sight_count;
    LAYER_OPEN(overlay_layer, sight_room, 2, 3);
    sight_count = 0;

    layer_mark = world_layer;
    mark_room = mark_count;
    LAYER_OPEN(layer_mark, mark_room, 2, 2);
    mark_count = 0;

    enemy_layer_normal = world_layer;
    enemy_models_left = enemy_models_drawn;
    LAYER_OPEN(enemy_layer_normal, enemy_models_left, 2, 1);
    enemy_models_drawn = 0;

    enemy_layer_hit = world_layer;
    enemy_hit_models_left = enemy_hit_models_drawn;
    LAYER_OPEN(enemy_layer_hit, enemy_hit_models_left, 2, 1);
    enemy_hit_models_drawn = 0;

    effect_layer = world_layer;
    effect_layer_budget = effect_layer_count;
    if (effect_layer_budget > EFFECTS_MAX)
        effect_layer_budget = EFFECTS_MAX;
    if (effect_layer_count > 0) {
        effect_layer = layer_create(effect_layer_budget + 2);
        SELECT_LAYER(effect_layer);
        layer_set_mode(1, 0, 0, 0);
        camera_layer_mark_draw();
        SELECT_LAYER(world_layer);
    }
    effect_layer_count = 10;

    layer_extra = world_layer;
    extra_room = extra_count;
    if (extra_room > 0) {
        layer_extra = layer_create(extra_room + 1);
        SELECT_LAYER(layer_extra);
        layer_set_mode(1, 0, 0, 0);
        SELECT_LAYER(world_layer);
    }
    extra_count = 0;

    layer_flash = world_layer;
    flash_room = flash_count;
    LAYER_OPEN(layer_flash, flash_room, 1, 1);
    flash_count = 0;

    width = camera.zoom * VIEW_WIDTH;
    if (shake_side_time > 0) {
        switch (shake_side_time & 3) {
        case 1:
            shake_x = width * 0.05;
            break;
        case 0:
        case 2:
            shake_x = 0.0f;
            break;
        default:
            shake_x = width * -0.05;
            break;
        }
        shake_side_time--;
    } else {
        shake_side_time = 0;
        shake_x = 0.0f;
    }

    height = camera.zoom * VIEW_HEIGHT;
    if (shake_up_time > 0) {
        switch (shake_up_time) {
        case 14:
            shake_y = -shake_up_size * height;
            break;
        case 12:
        case 16:
            shake_y = height * shake_up_size;
            break;
        case 10:
            shake_y = -shake_up_size * height;
            break;
        case 6:
            shake_y = -shake_up_size / 2.0f * height;
            break;
        case 5:
        case 7:
        case 9:
        case 11:
        case 13:
        case 15:
            shake_y = 0.0f;
            break;
        case 4:
            shake_y = -shake_up_size / 2.0f * height;
            break;
        case 2:
            shake_y = -shake_up_size / 2.0f * height;
            break;
        case 1:
        case 3:
        case 8:
            shake_y = shake_up_size / 2.0f * height;
            break;
        }
        shake_up_time--;
    } else {
        shake_up_time = 0;
        shake_y = 0.0f;
    }

    left = camera.left;
    top = camera.top;
    right = camera.right;
    bottom = camera.bottom;
    if (camera.angle_x > 1.0f) {
        wide = VIEW_WIDTH;
        angle_x = camera.angle_x * PI / 180.0;
    } else {
        wide = VIEW_WIDTH;
        angle_x = camera.zoom * wide + shake_x;
    }
    if (camera.angle_y > 1.0f) {
        high = VIEW_HEIGHT;
        angle_y = camera.angle_y * PI / 180.0;
    } else {
        high = VIEW_HEIGHT;
        angle_y = camera.zoom * high + shake_y;
    }

    SELECT_LAYER(layer_flash);
    LAYER_VIEW(angle_x, angle_y);
    SELECT_LAYER(overlay_layer);
    LAYER_VIEW(wide, high);
    SELECT_LAYER(enemy_layer_hit);
    LAYER_VIEW(angle_x, angle_y);
    SELECT_LAYER(enemy_layer_normal);
    LAYER_VIEW(angle_x, angle_y);
    SELECT_LAYER(layer_mark);
    LAYER_VIEW(angle_x, angle_y);
    SELECT_LAYER(effect_layer);
    LAYER_VIEW(angle_x, angle_y);
    SELECT_LAYER(layer_extra);
    LAYER_VIEW(angle_x, angle_y);
    SELECT_LAYER(world_layer);
    LAYER_VIEW(angle_x, angle_y);

    camera_tan_x = tan_angle(camera.zoom * 3531.0f);
    camera_tan_y = tan_angle(camera.zoom * 2730.0f);
    path_eye = 0;
    path_target = 0;
    camera_path_velocity = 0;
    camera_path_target_velocity = 0;
}

Vec view_forward = { 0.0f, 0.0f, 1.0f };
Vec player_forward = { 0.0f, 0.0f, 1.0f };
Vec camera_forward = { 0.0f, 0.0f, 1.0f };

void camera_run(void)
{
    Vec unused;

    if (loading_active == 0) {
        vehicle_visible_collect();
        if (!(game_flags & GAME_STOP_SCENE) && camera.mode != CAMERA_FIXED && camera.mode != CAMERA_PATH) {
            ride_update();
            camera.position = player_position;
            camera.velocity = player_velocity;
            player_angles.x += TO_ANGLE(player_turn_speed.x);
            player_angles.y += TO_ANGLE(player_turn_speed.y);
            player_angles.z += TO_ANGLE(player_turn_speed.z);
            camera.rotation.x = player_angles.x;
            camera.rotation.y = player_angles.y;
            camera.rotation.z = player_angles.z;
            mat_push_unit();
            yaw(player_angles.y);
            pitch(player_angles.x);
            mat_apply(view_forward, &player_direction);
        } else {
            Vec turn;

            if (camera.mode == CAMERA_PATH && !(game_flags & GAME_STOP_SCENE)) {
                camera_view_angles(&camera.aim, &turn);
                camera.rotation.x += TO_ANGLE(turn.x);
                camera.rotation.y += TO_ANGLE(turn.y);
                camera.rotation.z += TO_ANGLE(turn.z);
            }
            camera.velocity = player_drift;
            mat_push_unit();
            yaw(player_angles.y);
            pitch(player_angles.x);
            mat_apply(player_forward, &player_direction);
        }
        mat_pop();

        mat_push_unit();
        yaw(camera.rotation.y);
        pitch(camera.rotation.x);
        mat_store(&camera.heading);
        mat_apply(camera_forward, &camera_direction);

        mat_unit();
        TRANSLATE(camera.position);
        yaw(camera.rotation.y);
        pitch(camera.rotation.x);
        roll(camera.rotation.z);
        mat_store(&camera.pose);
        mat_pop();

        mat_push_unit();
        roll(-camera.rotation.z);
        pitch(-camera.rotation.x);
        yaw(-camera.rotation.y);
        SELECT_LAYER(layer_sky);
        layer_set_matrix(0);
        SELECT_LAYER(world_layer);
        light_update();
        fog_update();
        mat_translate(-camera.position.x, -camera.position.y, -camera.position.z);
        SELECT_LAYER(effect_layer);
        layer_set_matrix(0);
        SELECT_LAYER(enemy_layer_hit);
        layer_set_matrix(0);
        SELECT_LAYER(enemy_layer_normal);
        layer_set_matrix(0);
        SELECT_LAYER(layer_mark);
        layer_set_matrix(0);
        SELECT_LAYER(layer_extra);
        layer_set_matrix(0);
        SELECT_LAYER(world_layer);
        layer_set_matrix(0);
        mat_store(&camera.matrix);
        mat_pop();

        camera.rotation.x = (s16)camera.rotation.x;
        camera.rotation.y = (s16)camera.rotation.y;
        camera.rotation.z = (s16)camera.rotation.z;
    }
}

void camera_target_hit(void)
{
}

void camera_target_release(Enemy *enemy)
{
    if (enemy->kind == ACTOR_ENEMY)
        enemy->unseen_time = 1;
}

void camera_shake_side(void)
{
    shake_side_time = 30;
}

void camera_shake_up(f32 force)
{
    shake_up_time = 20;
    shake_up_size = force / 1000.0f;
}
