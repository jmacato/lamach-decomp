#include "translate.h"
#include "enemy.h"
#include "fabs.h"
#include "camera.h"
#include "boss.h"
#include "task.h"
#include "game.h"
#include "path.h"
#include "ai.h"
#include "ground.h"
#include "player.h"
#include "ride.h"
#include "tiles.h"
#include "vector.h"

#define CLEAR_DETOUR() (ride_side_first = ride_side_ranges[0] = ride_side_ranges[1] = ride_side_ranges[2] = \
    ride_side_ranges[3] = ride_height_ranges[0] = ride_height_ranges[1] = 0)

#define ADD_ABOVE(value, limit, amount) do { if ((value) > (limit)) (value) += (amount); } while (0)
#define TAKE_BEST(score, enemy) do { best_score = (score); best_enemy = (enemy); } while (0)

enum { TARGET_ENEMY, TARGET_BOSS, TARGET_NONE };
enum { DETOUR_NONE, DETOUR_HEIGHT, DETOUR_SIDE };

typedef struct {
    Vec position;
    Angles rotation;
    Vec velocity;
    Vec push;
    f32 drag;
    f32 scale;
    f32 speed;
    u8 spare[4];
    f32 gap;
    s32 heading;
    s32 pitch_speed;
    s32 yaw_speed;
    s32 yaw_force;
} Ride;

typedef struct {
    f32 scale;
    f32 drag;
} Rate;

typedef struct {
    f32 *time;
    f32 length;
    f32 end;
    Vec position;
    Vec velocity;
} Join;

typedef struct {
    Task task;
    s32 time;
    s32 length;
    f32 *target;
    f32 step;
    f32 start_speed;
} Ease;

typedef struct {
    Vec position;
    s32 number;
} Key;

extern Vec ride_aim_point;
extern u32 ride_side_count;
extern Vec ride_side_point;
extern s32 ride_side_angle;
extern Vec ride_height_point;
extern Vec ride_start_eye_speed;
extern Vec ride_start_target_speed;
extern Vec ride_path_eye_speed;
extern Vec ride_path_target_speed;
extern Vec ride_local_eye;
extern Vec ride_local_target;
extern Vec ride_fast_point;
extern Vec ride_slow_point;
extern const Rate *ride_rate;
extern Rate ride_default_rate;
extern u32 ride_rate_mode;
extern u32 ride_last_rate_mode;
extern Ride ride_state;
extern s32 ride_idle_time;
extern s32 ride_blocked_time;
extern s32 ride_target_kind;
extern s32 ride_target_id;
extern s32 ride_look_id;
extern Enemy *ride_target;
extern Enemy *ride_look_enemy;
extern s32 ride_turn_wait;
extern s32 ride_command;
extern s32 ride_command_time;
extern f32 ride_max_speed;
extern s32 ride_sway_angle;
extern s32 ride_spare_flag;
extern s32 ride_max_turn;
extern f32 ride_look_ahead;
extern s32 ride_spare_count;
extern const Vec *ride_look_point;
extern Vec *ride_move_point;
extern f32 ride_top;
extern f32 ride_bottom;
extern s32 ride_look_at_path;
extern s32 ride_mark;
extern f32 ride_height;
extern s32 ride_height_sway;
extern s32 ride_move_point_limited;
extern s32 ride_brake;
extern f32 ride_floor_distance;
extern s32 ride_side_first;
extern s32 ride_detour;
extern s32 ride_side_ranges[4];
extern s32 ride_height_ranges[2];
extern void (*ride_steer_hook)(void);
extern void (*ride_move_hook)(void);
extern Vec ride_forward;
extern f32 ride_path_fov;
extern f32 ride_path_roll;
extern Vec ride_path_eyes[2];
extern Vec ride_path_targets[2];
extern s32 ride_path_index;
extern f32 ride_target_distance;
extern Join ride_join;
extern Word ride_test_path[35];
extern f32 ride_test_path_time;
extern Vec *ride_path_target;
extern Vec ride_drift_look;
extern Vec ride_drift_look_speed;
extern Vec ride_drift_place;
extern Vec ride_drift_speed;

void ride_apply(void);
void ride_steer(void);
void ride_move_free(void);
void ride_move_on_path(void);
void ride_set_gap(f32 gap);
void ride_set_max_speed(f32 speed);
Vec *ride_find_side_way(Vec *from, Vec *to);
Vec *ride_find_height_way(Vec *from, Vec *to);
void ride_make_test_path(void);
void ride_set_look_point(const Vec *position);
void ride_clear_height_limits(void);
void ride_steer_on_path(void);

static __inline__ s32 is_blocked(Vec *from, Vec *to, s32 mask)
{
    Vec way, normal;
    f32 hit_time;
    Vehicle *vehicle;

    VEC_SUB(way, *to, *from);
    return ground_hit_line(from, &way, &hit_time, &normal, &vehicle, mask);
}

static const Ride start_state = { { 0.0f, 0.0f, 0.0f } };

static const Rate rates[RIDE_RATE_COUNT] = {
    { 0.0003f, 0.01f },
    { 0.0004f, 0.005f },
    { 0.0f, 0.01f },
    { 0.0006f, 0.019f },
    { 0.0003f, 0.03f },
    { 0.00045f, 0.011f },
    { 0.0006f, 0.019f },
    { 0.0002f, 0.005f },
    { 0.0004f, 0.008f },
    { 0.0001f, 0.0f },
    { 0.02f, 0.9f },
    { 0.0002f, 0.01f },
};

void ride_clear_enemies_run(Task *task)
{
    game_flags &= ~GAME_END_ENEMIES;
    enemy_list = 0;
    task_delete(task);
}

void ride_init(void)
{
    ride_state = start_state;
    ride_state.position = player_position;
    ride_state.rotation = player_angles;
    ride_set_rate(RIDE_RATE_START);
}

void ride_start(void)
{
    ride_steer_hook = ride_steer;
    ride_move_hook = ride_move_free;
    ride_turn_wait = 0;
    ride_target = 0;
    ride_look_enemy = 0;
    ride_target_id = -1;
    ride_look_id = -1;
    ride_look_point = ride_move_point = 0;
    ride_command = 0;
    ride_command_time = 0;
    ride_sway_angle = 0;
    ride_spare_count = 0;
    ride_move_point_limited = 0;
    ride_brake = 0;
    ride_idle_time = 0;
    CLEAR_DETOUR();

    ride_set_max_speed(18.518518f);
    ride_set_max_turn(256);
    ride_set_gap(30.0f);
    ride_clear_height_limits();
    ride_set_look_at_path(0);
    ride_set_height(0.0f);
    ride_set_height_sway(1);
    ride_set_floor_distance(10.0f);
    plane_set_mode(2, 0, 1, 0);

    ride_spare_flag = 0;
    if (ride_default_rate.scale <= 1e-5f || ride_default_rate.scale > 10.0f)
        ride_default_rate.scale = rates[RIDE_RATE_DEFAULT].scale;
    if (ride_default_rate.drag <= 1e-5f || ride_default_rate.drag > 10.0f)
        ride_default_rate.drag = rates[RIDE_RATE_DEFAULT].drag;
    ride_make_test_path();
}

void ride_update(void)
{
    Vec forward = { 0.0f, 0.0f, 1.0f };

    mat_push_unit();
    mat_turn_y(ride_state.rotation.y);
    mat_turn_x(ride_state.rotation.x);
    mat_apply(forward, &ride_forward);
    mat_pop();
    ride_detour = DETOUR_NONE;
    ride_steer_hook();
    ride_apply();
}

void ride_new_target(void)
{
}

void ride_set_zoom(void)
{
    camera.zoom = 1.7f;
}

void ride_apply(void)
{
    player_position = ride_state.position;
    player_angles = ride_state.rotation;
    player_velocity = ride_state.velocity;
    if (ride_look_enemy) {
        camera.aim = ride_look_enemy->position;
        camera.target = ride_look_enemy->id;
    }
    ride_set_zoom();
}

Enemy *ride_choose_enemy(void)
{
    Vec forward = { 0.0f, 0.0f, 1.0f };
    Vec view;
    f32 best_score = -4000.0f;
    Enemy *best_enemy = 0;
    Enemy *leader = 0;
    s32 first_order = 0x7FFFFFFF;
    s32 leader_first = 1;
    Enemy *enemy;
    f32 distance, score;

    mat_push_unit();
    mat_turn_y(ride_state.yaw_speed * 6 + ride_state.rotation.y);
    mat_turn_x(ride_state.pitch_speed * 6 + ride_state.rotation.x);
    mat_apply(forward, &view);
    mat_pop();

    for (enemy = (Enemy *)boss_list; enemy; enemy = enemy->older) {
        if (enemy->target_rank >= 0 && enemy->target_rank < first_order) {
            first_order = enemy->target_rank;
            leader = enemy;
        }
    }

    for (enemy = enemy_list; enemy; enemy = enemy->older) {
        if (enemy->target_rank >= 0 && enemy->life > 0) {
            Vec direction, way, aim_point;

            aim_point = enemy->parts[3].pos;
            VEC_INC_BY(aim_point, enemy->velocity, 6.0f);
            VEC_SUB(way, aim_point, ride_state.position);
            distance = vec_normalize(&way, &direction);
            score = vec_dot(&direction, &view) - enemy->target_rank * 6.0f;
            ADD_ABOVE(score, 0.94f, 2.0f);
            if (distance > 200.0f)
                score -= 2.0f;
            if (enemy->type == ENEMY_TURRET_GUNNER)
                score -= 2000.0f;
            if (score > best_score) {
                TAKE_BEST(score, enemy);
                if (best_enemy->target_rank < first_order)
                    leader_first = 0;
            }
        }
    }
    if (leader_first && leader)
        best_enemy = leader;

    if (best_enemy) {
        if (ride_target_id != best_enemy->id) {
            ride_turn_wait = 10;
            if (best_enemy == leader || best_enemy->type == ENEMY_TURRET_GUNNER ||
                best_enemy->type == ENEMY_BIG_BIKE_RIDER || best_enemy->type == ENEMY_BIG_BIKE_GUNNER)
                ride_set_gap(150.0f);
            else
                ride_set_gap(30.0f);
        }
        ride_target_id = best_enemy->id;
    } else {
        ride_target_id = -1;
    }
    return best_enemy;
}

Enemy *ride_find_target(s32 id)
{
    Enemy *enemy = (Enemy *)boss_find(id);

    if (enemy)
        return enemy;
    enemy = enemy_find(id);
    return enemy;
}

void ride_steer(void)
{
    Vec relative_speed;
    const Vec *target;
    Enemy *old_target;

    relative_speed = vec_zero;
    ride_target = ride_find_target(ride_target_id);
    if (ride_target == 0 || ride_target->unseen_time > 30) {
        old_target = ride_target;
        ride_target = ride_choose_enemy();
        ride_look_id = ride_target_id;
        if (ride_target && ride_target != old_target) {
            camera_target_release(ride_target);
            ride_new_target();
        }
    }
    if (ride_target) {
        VEC_SUB(relative_speed, ride_target->velocity, ride_state.velocity);
        if (ride_target->kind == ACTOR_BOSS)
            ride_target_kind = TARGET_BOSS;
        else
            ride_target_kind = TARGET_ENEMY;
    } else {
        ride_target_kind = TARGET_NONE;
    }

    ride_move_hook();

    if ((ride_look_at_path || ride_blocked_time > 0) && path_target) {
        target = path_target;
        ride_look_enemy = 0;
    } else if (ride_move_hook == ride_move_on_path && enemy_and_boss_count(0) == 0 && path_target) {
        target = path_target;
        ride_look_enemy = 0;
    } else {
        ride_look_enemy = ride_find_target(ride_look_id);
        if (ride_look_enemy == 0) {
            ride_look_id = ride_target_id;
            ride_look_enemy = ride_target;
        }
        if (ride_look_enemy) {
            if (ride_look_enemy->kind == ACTOR_BOSS) {
                ride_aim_point = ((Boss *)ride_look_enemy)->center;
            } else if (ride_look_enemy->kind == ACTOR_ENEMY) {
                ride_aim_point = ride_look_enemy->parts[3].pos;
                if (path_target) {
                    Vec enemy_speed;

                    VEC_SUB(enemy_speed, ride_look_enemy->velocity, ride_state.velocity);
                    VEC_INC_BY(ride_aim_point, enemy_speed, 10.0f);
                }
            } else {
                ride_aim_point = ride_look_enemy->position;
            }
            VEC_INC_BY(ride_aim_point, relative_speed, 6.0f);
        } else {
            ride_aim_point = ride_state.position;
            VEC_INC_BY(ride_aim_point, ride_state.velocity, 10.0f);
        }
        target = &ride_aim_point;
    }
    if (ride_look_point)
        target = ride_look_point;

    ride_state.heading = -atan2_angle(ride_state.velocity.x, ride_state.velocity.z);
    {
        Vec forward = { 0.0f, 0.0f, 1.0f };
        Vec direction, way, view;
        f32 distance, length, facing, turn, factor;
        s32 angle;

        distance = vec_distance_xz(target, &ride_state.position);
        ride_target_distance = distance;
        mat_push_unit();
        mat_turn_y(ride_state.yaw_speed * 6 + ride_state.rotation.y);
        mat_turn_x(ride_state.pitch_speed * 6 + ride_state.rotation.x);
        mat_apply(forward, &view);
        mat_pop();
        VEC_SUB(way, *target, ride_state.position);
        length = vec_normalize(&way, &direction);
        facing = vec_dot(&direction, &view);

        if (ride_turn_wait <= 0) {
            angle = (s16)(-atan2_angle(target->x - ride_state.position.x, target->z - ride_state.position.z) -
                ride_state.rotation.y);
            turn = length * 0.25f + 70.0f;
            if (turn > 400.0f)
                turn = 400.0f;
            turn *= 1.0f + __builtin_abs(ride_state.rotation.x) * 0.0001f;
            turn = (angle / turn - ride_state.yaw_force) * 0.1f;
            if (ride_look_point || ride_detour == DETOUR_SIDE) {
                if (turn < 1.0f) {
                    if (turn > 0.2f)
                        turn = 1.0f;
                }
            }
            ride_state.yaw_force += turn;
            if (__builtin_abs(ride_state.yaw_force) > 3) {
                f32 force, half;

                turn = cos_angle(ride_state.rotation.x);
                factor = __builtin_fabs(turn);
                force = ride_state.yaw_force;
                half = factor * 0.5f;
                factor = half + 0.5f;
                ride_state.yaw_force = force * factor;
            }
            if (ride_state.yaw_force > ride_max_turn)
                ride_state.yaw_force = ride_max_turn;
            if (ride_state.yaw_force < -ride_max_turn)
                ride_state.yaw_force = -ride_max_turn;
        } else {
            ride_state.yaw_force = 0;
            ride_turn_wait--;
        }
        ride_state.yaw_speed += ride_state.yaw_force;
        ride_state.rotation.y += ride_state.yaw_speed;

        turn = facing * facing - 0.88f;
        if (turn < 0.0f)
            turn = 0.0f;
        else if (distance < 200.0f)
            turn += (200.0 - distance) * 0.001f * turn;
        ride_state.yaw_speed -= ride_state.yaw_speed *
            (__builtin_abs(ride_state.yaw_speed) * (factor = 0.000175f) + turn);

        if (ride_turn_wait <= 0) {
            angle = (s16)(atan2_angle(target->y - ride_state.position.y,
                vec_distance_xz(&ride_state.position, target)) - ride_state.rotation.x);
            if (distance < 100.0f)
                angle >>= 7;
            else
                angle >>= 8;
        } else {
            angle = 0;
        }
        ride_state.pitch_speed = (s32)(ride_state.pitch_speed * 0.85f) + angle;
        ride_state.rotation.x += ride_state.pitch_speed;

        angle = ride_state.speed * 4.0f + 20.0f;
        ride_sway_angle += angle;
        ride_state.rotation.z += (-ride_state.yaw_force * 48 - sin_angle(ride_sway_angle) * 4864.0f -
            ride_state.rotation.z) * 0.03125f;
    }
}

void ride_move_free(void)
{
    Vec *target, *way_point;
    f32 distance, slow_down, pull, height, gap;
    s32 angle;

    if (ride_move_point) {
        Vec way, normal;
        f32 hit_time;
        Vehicle *vehicle;

        target = ride_move_point;
        VEC_SUB(way, *target, ride_state.position);
        if (ground_hit_line(&ride_state.position, &way, &hit_time, &normal, &vehicle, FACES_FOR_PLAYERS))
            ride_blocked_time++;
        else
            ride_blocked_time = 0;
    } else if (ride_target) {
        Vec way, normal;
        f32 hit_time;
        Vehicle *vehicle;

        if (ride_target_kind == TARGET_ENEMY)
            target = &ride_target->parts[3].pos;
        else if (ride_target_kind == TARGET_BOSS)
            target = &((Boss *)ride_target)->center;
        else
            target = &ride_target->position;
        if (ride_target_kind != TARGET_BOSS) {
            VEC_SUB(way, *target, ride_state.position);
            if (ground_hit_line(&ride_state.position, &way, &hit_time, &normal, &vehicle, FACES_FOR_SHOTS))
                ride_blocked_time++;
            else
                ride_blocked_time = 0;
        } else {
            ride_blocked_time = 0;
        }
        ride_idle_time = 0;
    } else {
        ride_blocked_time = -1;
        target = &ride_state.position;
        if (enemy_and_boss_count(0)) {
            ride_idle_time++;
            if (ride_idle_time > 300) {
                game_flags |= GAME_END_ENEMIES;
                task_create_last(sizeof(Task), ride_clear_enemies_run);
            }
        }
    }

    ride_detour = DETOUR_NONE;
    if (ride_blocked_time <= 0) {
        CLEAR_DETOUR();
    } else {
        if ((way_point = ride_find_height_way(&ride_state.position, target)) != 0) {
            target = way_point;
            ride_detour = DETOUR_HEIGHT;
        } else if ((way_point = ride_find_side_way(&ride_state.position, target)) != 0) {
            target = way_point;
            ride_detour = DETOUR_SIDE;
        }
    }

    distance = vec_distance_xz(target, &ride_state.position);
    slow_down = vec_distance_xz(target, &ride_state.position);
    if (slow_down < 100.0f) {
        if (slow_down < 30.0f)
            slow_down = 10.0f;
        slow_down *= ride_state.drag * 0.01f;
        slow_down = 1.0f - slow_down;
    } else {
        slow_down = 1.0f - ride_state.drag;
    }
    VEC_SCALE(ride_state.velocity, slow_down);
    ride_state.push = vec_zero;
    if (ride_blocked_time != 0)
        gap = 0.0f;
    else if (ride_rate_mode > RIDE_RATE_LAST_NORMAL)
        gap = 3.0f;
    else
        gap = ride_state.gap;

    if (ride_command_time) {
        ride_command_time--;
        if (ride_command_time == 0)
            ride_command = 0;
    }

    pull = distance - gap;
    if (pull > 0.0f || ride_state.gap > 100.0f) {
        angle = -atan2_angle(target->x - ride_state.position.x, target->z - ride_state.position.z);
        if (pull > 400.0f || ride_detour == DETOUR_SIDE)
            pull = 400.0f;
        pull *= ride_state.scale;
        ride_state.push.x = -sin_angle(angle) * pull;
        ride_state.push.z = cos_angle(angle) * pull;
    }

    if (ride_move_point || ride_detour == DETOUR_HEIGHT) {
        height = target->y;
        if (ride_move_point_limited) {
            if (height > ride_top)
                height = ride_top;
            if (height < ride_bottom)
                height = ride_bottom;
        }
    } else {
        if (ride_height_sway && (ride_target_id & 1) && ride_target_kind == TARGET_ENEMY)
            height = (sin_angle(ride_sway_angle) * (distance + 50.0f) + distance) * 0.1f +
                ride_height + target->y;
        else
            height = sin_angle(ride_sway_angle) * 10.0f + ride_height + target->y;
        if (height > ride_top)
            height = ride_top;
        if (height < ride_bottom)
            height = ride_bottom;
    }
    height -= ride_state.position.y;
    if (height > 0.0f)
        ride_state.push.y = height * ride_state.scale;
    else if (height < -5.0f)
        ride_state.push.y = height * ride_state.scale * 0.33333334f;
    VEC_INC(ride_state.velocity, ride_state.push);

    if (ride_brake) {
        if (ride_blocked_time == 0) {
            Vec ahead = ride_state.position;
            Vec way, normal;
            f32 hit_time;
            Vehicle *vehicle;

            VEC_INC_BY(ahead, ride_state.velocity, 10.0f);
            VEC_SUB(way, *target, ahead);
            if (ground_hit_line(&ahead, &way, &hit_time, &normal, &vehicle, FACES_FOR_SHOTS)) {
                VEC_SCALE(ride_state.velocity, 0.9f);
            }
        }
    }

    ride_state.speed = vec_length(&ride_state.velocity);
    if (ride_state.speed > ride_max_speed) {
        f32 ratio = ride_max_speed / ride_state.speed;

        VEC_SCALE(ride_state.velocity, ratio);
        ride_state.speed = ride_max_speed;
    }

    if (ride_blocked_time < 600) {
        Vec way, normal;
        f32 hit_time;
        Vehicle *vehicle;

        if (!ride_move_point && !ride_detour) {
            f32 reach = 50.0f;

            if (ride_blocked_time > 120)
                reach += (f32)(ride_blocked_time - 120);
            if (reach > 200.0f)
                reach = 200.0f;
            way.x = reach * ride_forward.x;
            way.y = reach * ride_forward.y;
            way.z = reach * ride_forward.z;
            if (ground_hit_line(&ride_state.position, &way, &hit_time, &normal, &vehicle, FACES_FOR_PLAYERS)) {
                f32 push = 0.1f;

                VEC_INC_BY(ride_state.velocity, normal, push);
            }

            switch (game_tick & 3) {
            case 0:
            case 2:
                way = vec_zero;
                way.y = -ride_floor_distance;
                break;
            case 1:
                way.x = -sin_angle(ride_state.rotation.y + 0x4000) * 50.0f;
                way.z = cos_angle(ride_state.rotation.y + 0x4000) * 50.0f;
                way.y = 0.0f;
                break;
            case 3:
                way.x = -sin_angle(ride_state.rotation.y - 0x4000) * 50.0f;
                way.z = cos_angle(ride_state.rotation.y - 0x4000) * 50.0f;
                way.y = 0.0f;
                break;
            }
            if (ground_hit_line(&ride_state.position, &way, &hit_time, &normal, &vehicle, FACES_FOR_PLAYERS)) {
                VEC_INC_BY(ride_state.velocity, normal, 0.1f);
            }
        }

        VEC_MUL(way, ride_state.velocity, 60.0f);
        if (ground_hit_line(&ride_state.position, &way, &hit_time, &normal, &vehicle, FACES_FOR_PLAYERS)) {
            f32 force = -(vec_dot(&ride_state.velocity, &normal) * (1.0f - hit_time));

            VEC_INC_BY(ride_state.velocity, normal, force);
        }
    }
    VEC_INC(ride_state.position, ride_state.velocity);
}

void ride_check_blocked(void)
{
    Vec way, normal;
    f32 hit_time;
    Vehicle *vehicle;
    Enemy *enemy = ride_find_target(ride_look_id);

    if (enemy) {
        VEC_SUB(way, enemy->position, ride_state.position);
        if (ground_hit_line(&ride_state.position, &way, &hit_time, &normal, &vehicle, FACES_FOR_PLAYERS))
            ride_blocked_time++;
        else
            ride_blocked_time = 0;
    } else {
        ride_blocked_time = 1;
    }
}

void ride_move_on_path(void)
{
    if (path_eye) {
        ride_state.position = *path_eye;
        ride_state.velocity = *camera_path_velocity;
        ride_state.speed = vec_length(&ride_state.velocity);
        if (stage_number == STAGE_LOS_ANGELES)
            ride_check_blocked();
    } else {
        ride_move_free();
    }
}

void ride_move_to_path(void)
{
    Vec old_position, speed;
    f32 left, done;

    if (path_eye) {
        if (*ride_join.time > ride_join.end) {
            ride_move_hook = ride_move_on_path;
            ride_move_on_path();
            return;
        }
        old_position = ride_state.position;
        left = (ride_join.end - *ride_join.time) / ride_join.length;
        done = 1.0f - left;
        if (ride_join.end == 450.0f)
            ride_join.position = old_position;
        speed.x = done * camera_path_velocity->x;
        speed.y = done * camera_path_velocity->y;
        speed.z = done * camera_path_velocity->z;
        VEC_INC_BY(speed, ride_join.velocity, left);
        VEC_INC(ride_join.position, speed);
        ride_state.position.x = done * path_eye->x;
        ride_state.position.y = done * path_eye->y;
        ride_state.position.z = done * path_eye->z;
        VEC_INC_BY(ride_state.position, ride_join.position, left);
        VEC_SUB(ride_state.velocity, ride_state.position, old_position);
        ride_state.speed = vec_length(&ride_state.velocity);
        if (stage_number == STAGE_LOS_ANGELES)
            ride_check_blocked();
        return;
    }
    ride_move_free();
}

void ride_join_path(f32 *time, f32 end)
{
    ride_join.time = time;
    ride_join.end = end;
    ride_join.length = end - *time;
    ride_join.position = ride_state.position;
    ride_join.velocity = ride_state.velocity;
    if (ride_join.velocity.y < 0.0f)
        ride_join.velocity.y = 0.0f;
    ride_move_hook = ride_move_to_path;
}

void ride_get_position(Vec *position)
{
    *position = ride_state.position;
}

f32 ride_get_speed(void)
{
    return ride_state.speed;
}

s32 ride_get_blocked_time(void)
{
    return ride_blocked_time;
}

void ride_mark_on(void)
{
    ride_mark = 1;
}

void ride_mark_off(void)
{
    ride_mark = 0;
}

void ride_set_gap(f32 gap)
{
    ride_state.gap = gap;
}

void ride_set_rate(u32 mode)
{
    mode = MIN(mode, RIDE_RATE_SLOW);
    ride_rate = &rates[mode];
    ride_state.scale = rates[mode].scale;
    ride_state.drag = rates[mode].drag;
    if (mode <= RIDE_RATE_LAST_NORMAL)
        ride_last_rate_mode = mode;
    ride_rate_mode = mode;
}

void ride_set_max_speed(f32 speed)
{
    ride_max_speed = speed;
}

void ride_set_max_turn(s32 speed)
{
    ride_max_turn = speed;
}

void ride_set_spare_flag(s32 on)
{
    if (on)
        ride_spare_flag = 1;
    else
        ride_spare_flag = 0;
}

void ride_set_target(s32 id)
{
    ride_target_id = id;
    ride_look_id = id;
}

s32 ride_try_side_point(Vec *from, Vec *to, Vec *position, s32 *count)
{
    if (!is_blocked(from, position, FACES_FOR_PLAYERS) && !is_blocked(position, to, FACES_FOR_SHOTS))
        return 1;
    (*count)++;
    return 0;
}

s32 ride_try_height_point(Vec *from, Vec *to, Vec *position, s32 *count)
{
    if (is_blocked(from, position, FACES_FOR_PLAYERS)) {
        if (*count > 1)
            (*count)--;
    } else if (!is_blocked(position, to, FACES_FOR_SHOTS)) {
        return 1;
    } else {
        (*count)++;
    }
    return 0;
}

Vec *ride_find_side_way(Vec *from, Vec *to)
{
    u32 count;
    u32 i;
    s32 angle;
    s32 *range;

    count = __builtin_abs(ride_state.rotation.x) > 0x3000 ? 4 : 2;
    if (count == ride_side_count)
        count += ride_side_first;
    else
        ride_side_first = 0;
    ride_side_count = count;
    range = ride_side_ranges;
    angle = -atan2_angle(to->x - from->x, to->z - from->z);
    for (i = ride_side_first; i < count; i++) {
        s32 turns[8] = { 0x4000, 0xC000, 0x8000, 0, 0x4000, 0xC000, 0x8000, 0 };
        f32 distance = *range;

        if (distance > 400.0f)
            distance = 400.0f;
        ride_side_angle = angle + turns[i];
        ride_side_point.x = from->x - sin_angle(ride_side_angle) * distance;
        ride_side_point.z = cos_angle(ride_side_angle) * distance + from->z;
        ride_side_point.y = to->y;
        if (*range == 0)
            *range = 1;
        if (ride_try_side_point(from, to, &ride_side_point, range)) {
            ride_side_first = i & 3;
            return &ride_side_point;
        }
        range++;
    }
    return 0;
}

Vec *ride_find_height_way(Vec *from, Vec *to)
{
    s32 *range = ride_height_ranges;
    u32 i;

    for (i = 0; i < 2; range++, i++) {
        f32 side[2] = { 1.0f, -1.0f };
        f32 distance = MIN(*range, 400) * side[i];

        ride_height_point.x = from->x;
        ride_height_point.z = from->z;
        ride_height_point.y = from->y + distance;
        if (*range == 0)
            *range = 1;
        if (ride_try_height_point(from, to, &ride_height_point, range))
            return &ride_height_point;
    }
    return 0;
}

void ride_set_command(s32 value)
{
    ride_command = value;
    ride_command_time = 6;
}

void ride_make_test_path(void)
{
    static const Key keys[7] = {
        { { -1116.1328f, -972.82904f, 2425.577f }, 0 },
        { { -1132.1328f, -974.82904f, 2628.577f }, 1 },
        { { -1140.9941f, -972.8009f, 2988.2625f }, 2 },
        { { -1121.2731f, -1093.3115f, 3312.7488f }, 3 },
        { { -1133.2087f, -1133.5493f, 4795.238f }, 4 },
        { { -1386.0f, -1500.5493f, 4822.238f }, 5 },
        { { -133.20874f, -1433.5493f, 4795.238f }, 9999 },
    };
    Word *out;
    s32 i;

    ride_test_path_time = 0.0f;
    out = ride_test_path;
    (out++)->i = -16;
    (out++)->i = 5;
    (out++)->i = 5;
    (out++)->i = 60;
    for (i = 0; i < 5; i++)
        (out++)->f = keys[i].position.x;
    for (i = 0; i < 5; i++)
        (out++)->f = keys[i].position.y;
    for (i = 0; i < 5; i++)
        (out++)->f = keys[i].position.z;
    for (i = 0; i < 5; i++)
        (out++)->f = keys[i].position.x;
    for (i = 0; i < 5; i++)
        (out++)->f = keys[i].position.y;
    for (i = 0; i < 5; i++)
        (out++)->f = keys[i].position.z + 100.0f;
    out->f = 30.0f;
}

void ride_ease_run(Ease *ease)
{
    if (game_flags & GAME_END_SCENE) {
        task_delete(&ease->task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;
    if (ease->time-- < 0) {
        task_delete(&ease->task);
        return;
    }
    *ease->target += (-cos_angle((u32)(ease->time << 16) / (u32)ease->length) + 1.0f) * ease->step;
}

void ride_ease_start(f32 distance, f32 *target, s32 time)
{
    Ease *ease;

    ease = task_create_after(sizeof(Ease), ride_ease_run, camera_task);
    if (ease) {
        ease->time = time;
        ease->length = time;
        ease->step = distance / vec_length(&ride_state.velocity) / (u32)time;
        ease->target = target;
        ease->start_speed = vec_length(&ride_state.velocity);
    }
}

void ride_set_look_ahead(f32 time)
{
    ride_look_ahead = time;
}

Vec *ride_start_path(const CameraPath *path, f32 time, f32 step)
{
    ride_move_hook = ride_move_on_path;
    ride_set_look_ahead(0.0f);
    ride_path_index = 0;
    path_read_view(path, time + step, 0.0f, &ride_path_eyes[1], &ride_path_targets[1],
        &ride_path_roll, &ride_path_fov);
    path_read_view(path, time, 0.0f, &ride_path_eyes[0], &ride_path_targets[0],
        &ride_path_roll, &ride_path_fov);
    VEC_SUB(ride_start_eye_speed, ride_path_eyes[1], ride_path_eyes[0]);
    VEC_SUB(ride_start_target_speed, ride_path_targets[1], ride_path_targets[0]);
    path_target = &ride_path_targets[0];
    camera_path_target_velocity = &ride_start_target_speed;
    return &ride_path_eyes[0];
}

Vec *ride_get_path_target(void)
{
    return ride_path_target;
}

void ride_update_path(const CameraPath *path, f32 time, f32 step, s32 eye_only, s32 mode)
{
    Vec *last_eye, *last_target, *eye, *target;
    Vec unused;
    f32 fov, roll;

    rom_bank_select(BANK_CULLING);
    if (path != 0 && time >= 0.0f) {
        last_eye = &ride_path_eyes[ride_path_index];
        last_target = &ride_path_targets[ride_path_index];
        ride_path_index ^= 1;
        eye = &ride_path_eyes[ride_path_index];
        target = &ride_path_targets[ride_path_index];
        if (eye_only) {
            path_read_view(path, time, 0.0f, eye, &unused, &ride_path_roll, &fov);
            path_read_view(path, time + ride_look_ahead, 0.0f, target, &unused, &roll, &fov);
        } else {
            path_read_view(path, time, 0.0f, eye, target, &ride_path_roll, &fov);
            if (ride_look_ahead != 0.0f)
                path_read_view(path, time + ride_look_ahead, 0.0f, &unused, target, &roll, &fov);
        }
        VEC_SUB(ride_path_eye_speed, *eye, *last_eye);
        VEC_SUB(ride_path_target_speed, *target, *last_target);
        if ((mode & ~PATH_EYE_ONLY) == PATH_FULL) {
            path_eye = eye;
            camera_path_velocity = &ride_path_eye_speed;
        }
        if (!(mode & PATH_EYE_ONLY)) {
            path_target = target;
            camera_path_target_velocity = &ride_path_target_speed;
            ride_path_target = target;
        }
    }
}

f32 ride_update_local_path(f32 time, f32 step, const CameraPath *path, Matrix *matrix)
{
    Vec eye, target;
    Vec *eye_now, *target_now;

    if (path) {
        eye_now = &ride_path_eyes[ride_path_index];
        target_now = &ride_path_targets[ride_path_index];
        mat_push_unit();
        mat_translate(eye_now->x, eye_now->y, eye_now->z);
        mat_face_inverse(target_now->x - eye_now->x, target_now->y - eye_now->y, target_now->z - eye_now->z);
        mat_store(matrix);
        time = path_read_view(path, time, step, &eye, &target, &ride_path_roll, &ride_path_fov);
        mat_apply(eye, &ride_local_eye);
        mat_apply(target, &ride_local_target);
        camera.zoom = ride_path_fov * 0.025773196f;
        path_eye = &ride_local_eye;
        path_target = &ride_local_target;
        mat_pop();
        return time;
    }
}

s32 ride_is_ready(void)
{
    return 1;
}

void ride_clear_look_point(void)
{
    ride_set_look_point(0);
}

void ride_set_look_point(const Vec *position)
{
    ride_look_point = position;
}

void ride_set_move_point(Vec *position)
{
    ride_move_point = position;
}

void ride_move_fast_to(Vec *position)
{
    ride_fast_point = *position;
    ride_set_move_point(&ride_fast_point);
    ride_set_rate(RIDE_RATE_FAST);
}

void ride_move_slow_to(Vec *position)
{
    ride_slow_point = *position;
    ride_set_move_point(&ride_slow_point);
    ride_set_rate(RIDE_RATE_SLOW);
}

void ride_release(void)
{
    ride_clear_look_point();
    ride_set_move_point(0);
    ride_set_rate(ride_last_rate_mode);
}

void ride_set_look_at_path(s32 on)
{
    ride_look_at_path = on;
}

void ride_set_brake(s32 on)
{
    ride_brake = on;
}

void ride_limit_move_point(void)
{
    ride_move_point_limited = 1;
}

void ride_clear_height_limits(void)
{
    ride_set_height_limits(F32_MAX, -F32_MAX);
}

void ride_set_height_limits(f32 top, f32 bottom)
{
    ride_top = top;
    ride_bottom = bottom;
}

void ride_set_floor_distance(f32 height)
{
    ride_floor_distance = height;
}

void ride_set_height_sway(s32 on)
{
    ride_height_sway = on;
}

void ride_set_height(f32 height)
{
    ride_height = height;
}

void ride_fly_level(void)
{
    ride_height = 0.0f;
}

void ride_fly_above(void)
{
    ride_height = 20.0f;
}

void ride_fly_high(void)
{
    ride_height = 50.0f;
}

void ride_drift_run(Task *task)
{
    if (game_flags & GAME_END_SCENE) {
        task_delete(task);
        return;
    }
    VEC_SCALE(ride_drift_look_speed, 0.92f);
    VEC_SCALE(ride_drift_speed, 0.95f);
    VEC_INC(ride_drift_look, ride_drift_look_speed);
    VEC_INC(ride_drift_place, ride_drift_speed);
}

void ride_drift_start(Vec *position, Vec *velocity)
{
    ride_move_hook = ride_move_free;
    ride_drift_look = ride_drift_place = *position;
    ride_drift_look_speed = ride_drift_speed = *velocity;
    ride_set_look_point(&ride_drift_look);
    ride_set_move_point(&ride_drift_place);
    task_create_after(sizeof(Task), ride_drift_run, camera_task);
}

Vec *ride_start_fixed_path(const CameraPath *path, f32 time, f32 step)
{
    Vec *eye = ride_start_path(path, time, step);

    ride_steer_hook = ride_steer_on_path;
    player_status_show(0);
    return eye;
}

void ride_end_fixed_path(void)
{
    ride_steer_hook = ride_steer;
    player_status_show(1);
}

void ride_steer_on_path(void)
{
    f32 height;

    ride_move_hook();
    if (path_target) {
        ride_state.rotation.y = -atan2_angle(path_target->x - path_eye->x, path_target->z - path_eye->z);
        height = path_target->y - path_eye->y;
        ride_state.rotation.x = atan2_angle(height, vec_distance_xz(&ride_state.position, path_target));
        ride_state.rotation.z = ride_path_roll;
    }
}
