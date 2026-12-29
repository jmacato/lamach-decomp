#include "translate.h"
#include "fast_sqrt.h"
#include "ai.h"
#include "boss.h"
#include "camera.h"
#include "prop.h"
#include "light.h"
#include "game.h"
#include "civilian.h"
#include "effect.h"
#include "ground.h"
#include "mesh.h"
#include "message.h"
#include "player.h"
#include "shot.h"
#include "sound.h"
#include "stage.h"
#include "vector.h"

typedef struct {
    s32 fear_limit;
    s32 angry_limit;
    s32 attack_chance;
    s32 quick_attack_chance;
    s32 crowd_factor;
    s32 aim_time;
    f32 time_scale;
    f32 shot_speed;
} AiLevel;

extern s32 ai_fear_limit;
extern s32 ai_angry_limit;
extern s32 ai_attack_chance;
extern s32 ai_quick_attack_chance;
extern s32 ai_attack_pause;
extern s32 ai_crowd_factor;
extern f32 ai_time_scale;
extern s32 ai_aim_time;
extern s32 cling_time;

#define RIDES_VEHICLE(p) ((p)->parent && (p)->parent->kind == ACTOR_VEHICLE)

/* The enemy can start a new motion. */
#define READY(p) ((p)->end_pose <= 0 || ((MOTION_FLAGS(p) & MF_FREE) && !(MOTION_FLAGS(p) & MF_LOCKED)))

#define LIMIT_MOTION_TIME(low, high) \
    if (p->motion_stretch < low) { \
        p->motion_stretch = low; \
    } \
    if (p->motion_stretch > high) { \
        p->motion_stretch = high; \
    }

static __inline__ void rotate_y(s32 angle)
{
    if (angle) {
        mat_rotate_y(angle);
    }
}

/* An enemy attacks after its idle time plus the seconds of play pass the value of the stage. */
s32 stage_quiet_times[] = {
    0, 450, 100, 350, 250, 200, 0,
};

s32 ai_wants_attack(Enemy *p)
{
    s32 limit;
    s32 result;

    limit = 2000.0f / enemy_kinds[p->type].weight * (attackers_last_frame * ai_crowd_factor + 1)
          + ai_attack_pause / (active_player_count + enemy_kinds[p->type].weight) * 2.0f;
    result = 0;
    if (active_player_count > 1) {
        limit /= 3;
    }
    if (p->id == camera.target) {
        limit /= 16;
    }
    if (p->parent && p->parent->id == camera.target) {
        limit /= 8;
    }
    if (random_range(0, limit * (250.0 / (p->distance + 200.0f))) < ai_attack_chance + p->age / 6) {
        result = 1;
    }
    if (p->angry > ai_angry_limit) {
        result = 1;
    }
    if (attackers_last_frame > active_player_count * 2 - 1 + attack_pause_short + stages_played / 2
        && p->angry < 600 && p->id != camera.target) {
        result = 0;
    }

    if (active_player_count > 1) {
        if (play_time / 60 + p->age < stage_quiet_times[stage_number] * 0.7) {
            result = 0;
        }
    } else {
        if (play_time / 60 + p->age < stage_quiet_times[stage_number]) {
            result = 0;
        }
    }
    if (result) {
        ai_attack_pause += enemy_wait_rate * 2000.0f - attack_pause_short * 400;
    }
    return result;
}

s32 ai_wants_quick_attack(Enemy *p)
{
    s32 limit;
    s32 result;

    limit = 2000.0f / enemy_kinds[p->type].weight * (attackers_last_frame * ai_crowd_factor + 1)
          + ai_attack_pause / (enemy_kinds[p->type].weight + 1.0f) * 2.0f;
    result = 0;
    if ((MOTION_FLAGS(p) & (MF_TURN_MOVE | MF_FREE)) && !(MOTION_FLAGS(p) & MF_LOCKED)) {
        if (active_player_count > 1) {
            limit *= 0.7;
        }
        if (p->id == camera.target) {
            limit /= 16;
        }
        if (p->parent && p->parent->id == camera.target) {
            limit /= 8;
        }
        if (random_range(0, limit) < ai_quick_attack_chance + p->angry / 8) {
            result = 1;
        }
        if (attackers_last_frame > active_player_count * 2 - 1 + attack_pause_short + stages_played / 2
            && p->angry < 600 && p->id != camera.target) {
            result = 0;
        }
        if (p->angry > ai_angry_limit) {
            result = 1;
        }
    }

    if (active_player_count > 1) {
        if (play_time / 60 + p->age < stage_quiet_times[stage_number] * 0.7) {
            result = 0;
        }
    } else {
        if (play_time / 60 + p->age < stage_quiet_times[stage_number]) {
            result = 0;
        }
    }
    if (result) {
        ai_attack_pause += enemy_wait_rate * 2000.0f - attack_pause_short * 400;
    }
    return result;
}

void ai_attack_pause_add(void)
{
    ai_attack_pause += enemy_wait_rate * 5000.0f - attack_pause_short * 1000;
}

AiLevel ai_levels[] = {
    { 180, 500, 330, 12, 12, 12, 1.2f, 0.95f },
    { 200, 460, 360, 16, 11, 10, 1.1f, 1.0f },
    { 220, 430, 380, 20, 10, 9, 1.0f, 1.0f },
    { 250, 400, 400, 25, 9, 8, 1.0f, 1.0f },
    { 270, 380, 440, 28, 8, 7, 0.96f, 1.0f },
    { 290, 360, 480, 32, 7, 7, 0.93f, 1.05f },
    { 310, 340, 520, 35, 7, 6, 0.9f, 1.1f },
    { 330, 320, 560, 38, 6, 5, 0.86f, 1.15f },
    { 350, 300, 600, 42, 6, 5, 0.82f, 1.2f },
    { 370, 280, 630, 46, 5, 4, 0.78f, 1.23f },
    { 385, 260, 640, 48, 5, 4, 0.76f, 1.27f },
    { 400, 250, 660, 50, 5, 4, 0.74f, 1.3f },
    { 430, 220, 700, 55, 4, 3, 0.7f, 1.35f },
    { 460, 180, 750, 60, 4, 3, 0.66f, 1.4f },
    { 500, 140, 800, 65, 3, 2, 0.62f, 1.45f },
    { 550, 100, 850, 70, 2, 2, 0.55f, 1.5f },
};

void ai_level_set(s32 rank, s32 stage)
{
    s32 level = rank / 32;

    if (level < 0) {
        level = 0;
    }
    if (level > 15) {
        level = 15;
    }
    if (stage < 0) {
        stage = 0;
    }
    if (stage > 7) {
        difficulty += 32;
        difficulty_rank = 0;
        stage = 7;
    }

    ai_attack_pause = 0;
    ai_fear_limit = ai_levels[level].fear_limit + stage * 40;
    ai_angry_limit = ai_levels[level].angry_limit - stage * 20;
    ai_attack_chance = ai_levels[level].attack_chance + stage * 40 + stages_played * 40;
    ai_quick_attack_chance = ai_levels[level].quick_attack_chance + stage * 2 + stages_played * 5;
    ai_crowd_factor = ai_levels[level].crowd_factor - stage / 3;
    ai_aim_time = ai_levels[level].aim_time;
    ai_time_scale = ai_levels[level].time_scale - stage * 0.015;
    shot_speed_rate = ai_levels[level].shot_speed;
}

/* A shot with a negative number passes the player. */
void ai_fire_gun(const Vec *target, Enemy *p, s32 number)
{
    shot_create(target, &p->parts[PART_RIGHT_HAND].muzzle, &p->velocity, SHOT_NORMAL, number);
}

void ai_fire_water_bike_gun(const Vec *target, Enemy *p, s32 number)
{
    shot_create(target, &p->parts[PART_RIGHT_HAND].muzzle, &p->velocity, SHOT_LARGE, number);
}

void ai_fire_arm_guns(const Vec *target, Enemy *p, s32 number)
{
    shot_create(target, p->shots & 1 ? &p->parts[PART_LEFT_FOREARM].muzzle
        : &p->parts[PART_RIGHT_FOREARM].muzzle,
                &p->velocity, SHOT_LAUNCHER, number);
}

void ai_fire_launcher(const Vec *target, Enemy *p, s32 number)
{
    shot_create(target, &p->parts[PART_RIGHT_HAND].muzzle, &p->velocity, SHOT_LAUNCHER, number);
}

void ai_fire_rifle(const Vec *target, Enemy *p, s32 number)
{
    shot_create(target, &p->parts[PART_RIGHT_HAND].muzzle, &p->velocity, SHOT_SHELL, number);
}

void ai_fire_two_guns(const Vec *target, Enemy *p, s32 number)
{
    if (number < 0) {
        shot_create(target, &p->parts[PART_LEFT_HAND].muzzle, &p->velocity, SHOT_NORMAL, -1);
        shot_create(target, &p->parts[PART_RIGHT_HAND].muzzle, &p->velocity, SHOT_NORMAL, -2);
    } else if (p->shots > 0) {
        shot_create(target, &p->parts[PART_RIGHT_HAND].muzzle, &p->velocity, SHOT_NORMAL, 1);
        shot_create(target, &p->parts[PART_LEFT_HAND].muzzle, &p->velocity, SHOT_NORMAL, 2);
    } else {
        shot_create(target, &p->parts[PART_RIGHT_HAND].muzzle, &p->velocity, SHOT_NORMAL, 3);
        shot_create(target, &p->parts[PART_LEFT_HAND].muzzle, &p->velocity, SHOT_NORMAL, 4);
    }
}

void ai_fire_chest_missiles(const Vec *target, Enemy *p)
{
    Vec right = { 3.46f, 9.6759f, 11.9186f };
    Vec left = { -3.46f, 9.6759f, 11.9186f };
    Vec from_right;
    Vec from_left;

    mat_push_empty();
    mat_load(&p->parts[PART_CHEST].matrix);
    mat_apply(right, &from_right);
    mat_apply(left, &from_left);
    mat_pop();
    shot_create(target, &from_right, &p->velocity, SHOT_TWIN, p->shots * 2 + 1);
    shot_create(target, &from_left, &p->velocity, SHOT_TWIN, p->shots * 2 + 2);
    p->burst--;
}

/* The time of an attack is shorter for a near or angry enemy. */
#define SET_ATTACK_TIME(p, two_players) \
    do { \
        (p)->motion_stretch = (p)->distance / 300.0 + 0.9 + enemy_count(ENEMY_COUNT_ALIVE) / 10.0; \
        (p)->motion_stretch *= ai_time_scale; \
        if ((p)->angry > ai_angry_limit / 2) { \
            (p)->motion_stretch *= 0.9; \
        } \
        if ((p)->angry > ai_angry_limit) { \
            (p)->motion_stretch *= 0.9; \
        } \
        if ((p)->angry > ai_angry_limit * 1.5) { \
            (p)->motion_stretch *= 0.9; \
        } \
        if ((p)->angry > ai_angry_limit * 2) { \
            (p)->motion_stretch *= 0.9; \
        } \
        if ((p)->id == camera.target) { \
            (p)->motion_stretch *= 0.9; \
        } \
        if (active_player_count > 1) { \
            (p)->motion_stretch *= (two_players); \
        } \
        if (path_target) { \
            (p)->motion_stretch += 0.2; \
        } \
    } while (0)

#define SET_AIM_TIME(p) \
    { \
        if (active_player_count > 1) { \
            (p)->aim_time = 0; \
        } else { \
            (p)->aim_time = ai_aim_time; \
        } \
        if ((p)->angry > ai_angry_limit / 2) { \
            (p)->aim_time *= 0.7; \
        } \
        if ((p)->angry > ai_angry_limit) { \
            (p)->aim_time *= 0.7; \
        } \
        if ((p)->distance < 80.0f) { \
            (p)->aim_time += 2; \
        } \
        if ((p)->distance < 50.0f) { \
            (p)->aim_time += 2; \
        } \
    }

void ai_shoot(Enemy *p, s32 draw, s32 aim, s32 recoil, s32 finish, void (*fire)())
{
    Vec target, way, old_way;

    if (MOTION_FLAGS(p) & MF_RECOIL) {
        p->ai_state = AI_ATTACK;
        if (p->shots > 0 && p->end_pose <= 0) {
            p->motion_stretch *= 0.9;
            motion_start(p, aim);
            p->end_pose = 1;
            if (active_player_count > 1) {
                p->aim_time = 0;
            } else {
                p->aim_time = ai_aim_time;
            }
        }
    } else if (MOTION_FLAGS(p) & MF_AIM) {
        p->ai_state = AI_ATTACK;
        if (p->end_pose <= 0) {
            if (p->unseen_time || !camera_sees_center(&p->parts[PART_CHEST].pos)) {
                p->motion_stretch = 1.0f;
                motion_start(p, finish);
                p->shots = 0;
                return;
            }
            p->aim_time--;
            if (p->aim_time > 0) {
                p->end_pose = 1;
                p->frame_time = 1.0f;
            } else if (p->distance > 18.0f) {
                p->shots--;
                ai_attack_pause_add();
                if (p->shots <= 0) {
                    p->aim = player_position;
                    p->aim_velocity = player_velocity;
                }
                target = p->aim;
                VEC_INC_BY(target, player_direction, 2.0f);
                fire(&target, p, 0);
                if (p->shots <= 0) {
                    motion_start(p, finish);
                    p->angry = 0;
                    p->fear += ai_fear_limit;
                } else {
                    motion_start(p, recoil);
                }
            }
        }
    }

    if (p->ai_state == AI_NOMOVE && p->shots > 0 && p->unseen_time < 40) {
        if (p->on_screen || random_range(0, 1000) < 300) {
            if ((p->end_pose <= 0 && ai_wants_attack(p)) || ai_wants_quick_attack(p)) {
                way = vec_zero;
                old_way = way;
                way.x = -sin_angle(p->rotation.y);
                way.z = cos_angle(p->rotation.y);
                SET_ATTACK_TIME(p, 0.6);
                p->ai_state = AI_ATTACK;
                motion_start(p, draw);
                sound_play(SE_ENEMY_ATTACK);
                SET_AIM_TIME(p);
            }
        } else if (p->end_pose <= 0 && random_range(0, 100) < 20) {
            VEC_SUB(way, p->position, player_position);
            if (vec_dot(&way, &player_direction) < 0.0f) {
                target = player_position;
                VEC_INC_BY(target, player_direction, 100.0f);
                fire(&target, p, -1);
            }
        }
    }
}

void ai_shoot_rapid(Enemy *p, s32 again, s32 finish, void (*fire)())
{
    Vec target, way, old_way;

    if (p->motion == again) {
        p->ai_state = AI_ATTACK;
        if (p->end_pose <= 0) {
            if (p->unseen_time || !camera_sees_center(&p->parts[PART_CHEST].pos)) {
                p->motion_stretch = 1.0f;
                p->end_pose = 0;
                p->shots = 0;
                return;
            }
            p->aim_time--;
            if (p->aim_time > 0) {
                p->end_pose = 1;
                p->frame_time = 1.0f;
            } else if (p->distance > 18.0f) {
                p->shots--;
                ai_attack_pause_add();
                p->aim = player_position;
                p->aim_velocity = player_velocity;
                target = p->aim;
                VEC_INC(target, player_direction);
                fire(&target, p, 0);
                if (p->shots <= 0) {
                    motion_start(p, finish);
                } else {
                    motion_start(p, again);
                }
            }
        }
    }
    if (p->motion == finish) {
        p->ai_state = AI_ATTACK;
    }

    if (p->ai_state == AI_NOMOVE && p->shots > 0 && p->unseen_time < 40) {
        if (p->on_screen || random_range(0, 1000) < 300) {
            if ((p->end_pose <= 0 && ai_wants_attack(p)) || ai_wants_quick_attack(p)) {
                way = vec_zero;
                old_way = way;
                way.x = -sin_angle(p->rotation.y);
                way.z = cos_angle(p->rotation.y);
                SET_ATTACK_TIME(p, 0.66);
                p->ai_state = AI_ATTACK;
                motion_start(p, again);
                p->end_pose = 1;
                sound_play(SE_ENEMY_ATTACK);
                SET_AIM_TIME(p);
            }
        } else if (p->end_pose <= 0 && random_range(0, 100) < 20) {
            VEC_SUB(way, p->position, player_position);
            if (vec_dot(&way, &player_direction) < 0.0f) {
                target = player_position;
                VEC_INC_BY(target, player_direction, 100.0f);
                fire(&target, p, -1);
            }
        }
    }
}

void ai_attack_throw(Enemy *p)
{
    p->motion_stretch = 1.0f;
    if (p->parts[PART_RIGHT_HAND].weapon >= 0 && p->parts[PART_RIGHT_HAND].held < 0) {
        p->motion_stretch = 1.5f;
    }
    if (MOTION_FLAGS(p) & MF_AIM) {
        p->ai_state = AI_ATTACK;
        if (p->end_pose <= 0) {
            motion_start(p, MOTION_THROW_END);
            prop_create_from_part(&p->parts[PART_RIGHT_HAND], p, 0);
        }
    }
    if (p->ai_state == AI_NOMOVE && p->unseen_time < 40 && p->end_pose <= 0 && p->on_screen) {
        p->ai_state = AI_ATTACK;
        motion_start(p, MOTION_THROW);
    }
}

void ai_attack_strike(Enemy *p)
{
    p->motion_stretch = 1.0f;
    if (MOTION_FLAGS(p) & MF_AIM) {
        p->ai_state = AI_ATTACK;
        if (p->end_pose <= 0) {
            motion_start(p, MOTION_STRIKE_END);
        }
    }
    if (p->ai_state == AI_NOMOVE && p->unseen_time < 40 && p->end_pose <= 0 && p->on_screen) {
        p->ai_state = AI_ATTACK;
        motion_start(p, MOTION_STRIKE);
    }
}

void ai_attack_lunge(Enemy *p)
{
    s32 aim_time;
    void (*fire)() = ai_fire_gun;

    aim_time = ai_aim_time;
    ai_aim_time = 0;
    ai_shoot(p, MOTION_LUNGE_SHOT, MOTION_LUNGE_SHOT, MOTION_LUNGE_END, MOTION_LUNGE_END, fire);
    ai_aim_time = aim_time;
}

/* The styles of an attack (Enemy.attack_style). */
enum {
    ATTACK_KNEEL = 1,
    ATTACK_STAND,
    ATTACK_STEP_BACK,
    ATTACK_STRIKE
};

enum {
    ATTACK_LEAN = 2,
    ATTACK_DIVE_SIDE,
    ATTACK_DIVE_BACK,
    ATTACK_DIVE_RIGHT,
    ATTACK_DIVE_LEFT
};

void ai_attack_gun(Enemy *p)
{
    void (*fire)() = ai_fire_gun;
    s32 style = p->attack_style;

    if (style == 0) {
        if (p->distance > 250.0f || p->distance < 40.0f) {
            style = ATTACK_STAND;
        } else {
            style = p->distance > 150.0f ? ATTACK_KNEEL : ATTACK_STEP_BACK;
        }
    }
    p->attack_style = style;
    switch (style) {
    case ATTACK_KNEEL:
        ai_shoot(p, MOTION_KNEEL_DRAW, MOTION_KNEEL_AIM, MOTION_KNEEL_AIM, MOTION_KNEEL_FINISH, fire);
        break;
    case ATTACK_STAND:
        ai_shoot(p, MOTION_STAND_DRAW, MOTION_STAND_AIM, MOTION_STAND_AIM, MOTION_STAND_FINISH, fire);
        break;
    case ATTACK_STEP_BACK:
        ai_shoot(p, MOTION_STEP_BACK_DRAW, MOTION_STAND_AIM, MOTION_STAND_AIM, MOTION_STAND_FINISH, fire);
        break;
    case ATTACK_STRIKE:
        ai_attack_strike(p);
        break;
    }
}

void ai_shoot_dive(Enemy *p, s32 draw, s32 aim, s32 recoil, s32 finish, void (*fire)())
{
    Vec target, way, old_way;

    if (MOTION_FLAGS(p) & MF_AIM) {
        p->ai_state = AI_ATTACK;
        if (p->end_pose <= 0) {
            if (p->unseen_time || !camera_sees_center(&p->parts[PART_CHEST].pos)) {
                p->motion_stretch = 1.0f;
                motion_start(p, finish);
                p->shots = 0;
                return;
            }
            p->aim_time--;
            if (p->aim_time > 0) {
                p->end_pose = 1;
                p->frame_time = 1.0f;
            } else if (p->distance > 15.0f) {
                p->shots--;
                ai_attack_pause_add();
                if (p->shots <= 0) {
                    p->aim = player_position;
                    p->aim_velocity = player_velocity;
                }
                target = p->aim;
                VEC_INC_BY(target, player_direction, 4.0f);
                fire(&target, p, 0);
                motion_start(p, finish);
                p->angry = 0;
                p->fear += ai_fear_limit;
            }
        }
    }

    if (p->ai_state == AI_NOMOVE && p->shots > 0 && p->unseen_time < 40) {
        if (p->on_screen || random_range(0, 1000) < 300) {
            if ((p->end_pose <= 0 && ai_wants_attack(p)) || ai_wants_quick_attack(p)) {
                way = vec_zero;
                old_way = way;
                way.x = -sin_angle(p->rotation.y);
                way.z = cos_angle(p->rotation.y);
                p->motion_stretch = 1.0f;
                p->ai_state = AI_ATTACK;
                motion_start(p, draw);
                sound_play(SE_ENEMY_ATTACK);
                p->aim_time = 0;
            }
        }
    }
}

void ai_attack_dive(Enemy *p)
{
    void (*fire)() = ai_fire_gun;
    Vec push = { 0.0f, 0.0f, 1.0f };

    mat_push_unit();
    if (p->attack_style == ATTACK_DIVE_SIDE) {
        p->attack_style = random_range(ATTACK_DIVE_RIGHT, ATTACK_DIVE_LEFT);
    }

    switch (p->attack_style) {
    case ATTACK_DIVE_BACK:
        rotate_y(random_range(-ANGLE_DEG(45) / 2, ANGLE_DEG(45) / 2) + p->rotation.y + ANGLE_DEG(180));
        mat_apply(push, &push);
        ai_shoot_dive(p, MOTION_DIVE_BACK, MOTION_DIVE_BACK, MOTION_DIVE_BACK_SHOT, MOTION_DIVE_BACK_SHOT,
                      fire);
        VEC_SCALE(push, 2.0f);
        break;
    case ATTACK_DIVE_RIGHT:
        rotate_y(p->rotation.y - ANGLE_DEG(90));
        mat_apply(push, &push);
        ai_shoot_dive(p, MOTION_DIVE_RIGHT, MOTION_DIVE_RIGHT, MOTION_DIVE_RIGHT_SHOT, MOTION_DIVE_RIGHT_SHOT,
                      fire);
        break;
    case ATTACK_DIVE_LEFT:
        rotate_y(p->rotation.y + ANGLE_DEG(90));
        mat_apply(push, &push);
        ai_shoot_dive(p, MOTION_DIVE_LEFT, MOTION_DIVE_LEFT, MOTION_DIVE_LEFT_SHOT, MOTION_DIVE_LEFT_SHOT,
                      fire);
        break;
    }

    if (p->ai_state == AI_ATTACK && p->end_pose <= 0) {
        p->motion_stretch = 1.0f;
        switch (p->motion) {
        case MOTION_DIVE_RIGHT_SHOT:
            motion_start(p, MOTION_DIVE_RIGHT_LAND);
            break;
        case MOTION_DIVE_LEFT_SHOT:
            motion_start(p, MOTION_DIVE_LEFT_LAND);
            break;
        case MOTION_DIVE_BACK_SHOT:
            motion_start(p, MOTION_DIVE_BACK_LAND);
            break;
        }
        p->ai_state = AI_WAIT;
        p->attack_style = 0;
        p->ai_vector = vec_zero;
    } else {
        p->ai_vector = push;
    }
    mat_pop();
}

void ai_attack_dive_gun(Enemy *p)
{
    void (*fire)() = ai_fire_gun;
    s32 style = p->attack_style;

    if (style == 0) {
        if (p->distance > 300.0f) {
            style = ATTACK_KNEEL;
        } else if (p->distance > 150.0f || p->distance < 35.0f) {
            style = ATTACK_LEAN;
        } else if (p->distance < 70.0f) {
            style = ATTACK_DIVE_BACK;
        } else {
            style = random_range(0, 10) > 5 ? ATTACK_DIVE_SIDE : ATTACK_LEAN;
        }
    }
    p->attack_style = style;
    switch (style) {
    case ATTACK_KNEEL:
        ai_shoot(p, MOTION_KNEEL_DRAW, MOTION_KNEEL_AIM, MOTION_KNEEL_AIM, MOTION_KNEEL_FINISH, fire);
        break;
    case ATTACK_LEAN:
        ai_shoot(p, MOTION_LEAN_DRAW, MOTION_LEAN_AIM, MOTION_LEAN_RECOIL, MOTION_LEAN_FINISH, fire);
        break;
    default:
        ai_attack_dive(p);
        break;
    }
}

void ai_attack_launcher(Enemy *p)
{
    void (*fire)() = ai_fire_launcher;
    s32 style = p->attack_style;

    if (style == 0) {
        if (p->distance > 100.0f || p->distance < 40.0f) {
            style = ATTACK_STAND;
        } else {
            style = ATTACK_KNEEL;
        }
    }
    p->attack_style = style;
    switch (style) {
    case ATTACK_KNEEL:
        ai_shoot(p, MOTION_LAUNCHER_KNEEL_DRAW, MOTION_LAUNCHER_KNEEL_AIM, MOTION_LAUNCHER_KNEEL_RECOIL,
                 MOTION_LAUNCHER_KNEEL_FINISH, fire);
        break;
    case ATTACK_STAND:
        ai_shoot(p, MOTION_LAUNCHER_STAND_DRAW, MOTION_LAUNCHER_STAND_AIM, MOTION_LAUNCHER_STAND_RECOIL,
                 MOTION_LAUNCHER_STAND_FINISH, fire);
        break;
    }
}

void ai_attack_rifle(Enemy *p)
{
    void (*fire)() = ai_fire_rifle;
    s32 style = p->attack_style;

    if (style == 0) {
        if (p->distance > 250.0f || p->distance < 40.0f) {
            style = ATTACK_STAND;
        } else {
            style = random_range(0, 10) < 4 ? ATTACK_STAND : ATTACK_KNEEL;
        }
    }
    p->attack_style = style;
    switch (style) {
    case ATTACK_KNEEL:
        ai_shoot(p, MOTION_RIFLE_KNEEL_DRAW, MOTION_RIFLE_KNEEL_AIM, MOTION_RIFLE_KNEEL_RECOIL,
                 MOTION_RIFLE_KNEEL_FINISH, fire);
        break;
    case ATTACK_STAND:
        ai_shoot(p, MOTION_RIFLE_STAND_DRAW, MOTION_RIFLE_STAND_AIM, MOTION_RIFLE_STAND_RECOIL,
                 MOTION_RIFLE_STAND_FINISH, fire);
        break;
    }
}

void ai_attack_water_gun(Enemy *p)
{
    void (*fire)() = ai_fire_gun;

    if (p->ground && p->ground != GROUND_WATER) {
        ai_shoot(p, MOTION_SHORE_AIM, MOTION_SHORE_AIM, MOTION_SHORE_RECOIL, MOTION_SHORE_RECOIL, fire);
    } else {
        ai_shoot(p, MOTION_SWIM_AIM, MOTION_SWIM_AIM, MOTION_SWIM_RECOIL, MOTION_SWIM_RECOIL, fire);
    }
}

void ai_attack_flyer_gun(Enemy *p)
{
    void (*fire)() = ai_fire_gun;

    ai_shoot(p, MOTION_FLYER_DRAW, MOTION_FLYER_AIM, MOTION_FLYER_RECOIL, MOTION_FLYER_FINISH, fire);
}

void ai_attack_arm_guns(Enemy *p)
{
    void (*fire)() = ai_fire_arm_guns;

    ai_shoot_rapid(p, MOTION_ARM_GUNS_AIM, MOTION_ARM_GUNS_FINISH, fire);
}

void ai_attack_air_bike_gun(Enemy *p)
{
    void (*fire)() = ai_fire_gun;

    ai_shoot(p, MOTION_AIR_BIKE_AIM, MOTION_AIR_BIKE_AIM, MOTION_AIR_BIKE_RECOIL,
             MOTION_AIR_BIKE_RECOIL, fire);
}

void ai_attack_water_bike_gun(Enemy *p)
{
    void (*fire)() = ai_fire_water_bike_gun;

    ai_shoot(p, MOTION_WATER_BIKE_AIM, MOTION_WATER_BIKE_AIM, MOTION_WATER_BIKE_RECOIL,
             MOTION_WATER_BIKE_RECOIL, fire);
}

void ai_attack_two_guns(Enemy *p)
{
    void (*fire)() = ai_fire_two_guns;

    if (p->attack_style == 0) {
        p->ai_state = AI_ATTACK;
        p->attack_style = 1;
        motion_start(p, MOTION_SLIDE_LOW);
        return;
    }
    if (p->end_pose <= 0) {
        if (MOTION_FLAGS(p) & MF_TURN_MOVE) {
            p->ai_state = AI_NOMOVE;
        }
        p->angry += 1000;
        ai_shoot(p, MOTION_TWO_GUNS_DRAW, MOTION_TWO_GUNS_AIM, MOTION_TWO_GUNS_RECOIL,
                 MOTION_TWO_GUNS_FINISH, fire);
    }
}

void ai_attack_chest_missiles(Enemy *p)
{
    void (*fire)() = ai_fire_chest_missiles;

    if (p->attack_style == 0) {
        if (p->distance > 600.0f || p->unseen_time || !camera_sees_center(&p->center)) {
            return;
        }
        p->ai_state = AI_ATTACK;
        if (p->burst <= 0) {
            if (p->motion == MOTION_THROW_OFF_LAUNCHER) {
                Prop *launcher;

                if (p->time <= p->length / 4) {
                    return;
                }
                launcher = prop_create(p->parts[PART_CHEST].pos.x, p->parts[PART_CHEST].pos.y,
                                       p->parts[PART_CHEST].pos.z, p->rotation.x, p->rotation.y,
                                       p->rotation.z, 0, PROP_DROPPED);
                launcher->parent = (Actor *)p;
                launcher->velocity.y = 0.9f;
                launcher->spin.x = 0.1f;
                p->parts[PART_CHEST].weapon = -1;
                p->now_mode = 1;
                enemy_weapon_choose(p);
            } else {
                motion_start(p, MOTION_THROW_OFF_LAUNCHER);
            }
        } else {
            p->attack_style = 1;
            motion_start(p, MOTION_SLIDE_LOW);
        }
        return;
    }

    if (p->end_pose <= 0 && !p->unseen_time && camera_sees_center(&p->center)) {
        if (MOTION_FLAGS(p) & MF_TURN_MOVE) {
            p->ai_state = AI_NOMOVE;
        }
        p->angry += 500;
        ai_shoot(p, MOTION_CHEST_DRAW, MOTION_CHEST_AIM, MOTION_CHEST_RECOIL, MOTION_CHEST_FINISH, fire);
    }
}

void ai_attack_rider_gun(Enemy *p)
{
    void (*fire)() = ai_fire_gun;

    ai_shoot(p, MOTION_RIDER_DRAW, MOTION_RIDER_AIM, MOTION_RIDER_RECOIL, MOTION_RIDER_FINISH, fire);
}

void ai_attack(Enemy *p)
{
    if (active_player_count && player_safe_time <= 0
            && (p->ai_state == AI_NOMOVE || p->ai_state == AI_ATTACK)) {
        switch (p->weapon) {
        case AI_WEAPON_THROW:
            ai_attack_throw(p);
            break;
        case AI_WEAPON_GUN:
            ai_attack_gun(p);
            break;
        case AI_WEAPON_FLYER_GUN:
            ai_attack_flyer_gun(p);
            break;
        case AI_WEAPON_AIR_BIKE_GUN:
            ai_attack_air_bike_gun(p);
            break;
        case AI_WEAPON_CHEST_MISSILES:
            ai_attack_chest_missiles(p);
            break;
        case AI_WEAPON_TWO_GUNS:
            ai_attack_two_guns(p);
            break;
        case AI_WEAPON_RIDER_GUN:
            ai_attack_rider_gun(p);
            break;
        case AI_WEAPON_DIVE_GUN:
            ai_attack_dive_gun(p);
            break;
        case AI_WEAPON_LUNGE_GUN:
            ai_attack_lunge(p);
            break;
        case AI_WEAPON_WATER_GUN:
            ai_attack_water_gun(p);
            break;
        case AI_WEAPON_LAUNCHER:
            ai_attack_launcher(p);
            break;
        case AI_WEAPON_RIFLE:
            ai_attack_rifle(p);
            break;
        case AI_WEAPON_WATER_BIKE_GUN:
            ai_attack_water_bike_gun(p);
            break;
        case AI_WEAPON_ARM_GUNS:
            ai_attack_arm_guns(p);
            break;
        case AI_WEAPON_NONE:
            break;
        }
    }
}

void ai_avoid_walls(Enemy *p)
{
    Vec probe;
    Vec normal;
    Vec ground;
    Vec move;
    Vec ray;
    f32 fraction;
    Vehicle *wall;
    f32 strength;

    move = p->ai_vector;
    VEC_INC(move, p->ground_velocity);
    VEC_MUL(ray, move, 40.0f);
    if (p->ai_state != AI_YOKE && p->ai_state != AI_YARARE
        && ground_hit_line(&p->center, &ray, &fraction, &normal, &wall, FACES_FOR_ENEMIES)) {
        VEC_INC_BY(p->push, normal, 0.2);
        p->push_time = 20;
        VEC_DEC(move, wall->velocity);
        strength = (1.0f - fraction) * vec_length(&move) * 1.5;
        VEC_INC_BY(p->ai_vector, normal, strength);
        p->angry = p->angry + strength * 300.0f;
        if (MOTION_FLAGS(p) & MF_FLY) {
            if (normal.y > -0.1f) {
                p->ai_vector.y += 0.3;
            } else {
                p->ai_vector.y -= 1.0f;
            }
            if (p->ai_state == AI_LOOKFORWEAPON) {
                if (--p->life <= 0) {
                    enemy_die(p);
                }
            }
        }
    } else if (!(MOTION_FLAGS(p) & MF_FLY)) {
        move = vec_unit(&p->ai_vector);
        probe = p->position;
        probe.x = p->position.x + move.x * 20.0f;
        probe.y = p->position.y;
        probe.z = p->position.z + move.z * 20.0f;
        probe.y += p->body_offset.y;
        if (ground_below(&probe, -(p->body_offset.y + 15.0f), FACES_FOR_WALKERS, &normal, &ground) >= 0.0f
            || normal.y < 0.7) {
            p->angry += 200;
            VEC_SCALE(p->velocity, 0.5);
            p->ai_vector = vec_zero;
            if (p->ai_state == AI_LOOKFORWEAPON) {
                if (--p->life <= 0) {
                    enemy_die(p);
                }
            }
        }
    }
}

void ai_fly_avoid_walls(Enemy *p)
{
    Vec position;
    Vec normal;
    Vec unused;
    Vec move;
    Vec ray;
    f32 fraction;
    Vehicle *wall;
    f32 strength;
    f32 length;

    position = p->position;
    move = p->ai_vector;
    VEC_INC(move, p->ground_velocity);
    length = vec_length(&move);
    if (length < 1.0) {
        if (length < 0.01) {
            length = 1.0f;
        } else {
            length = 1.0f / length;
        }
        VEC_MUL(move, move, length);
    }

    ray.x = move.x * 20.0f;
    ray.z = move.z * 20.0f;
    ray.y = move.y * 10.0f;
    VEC_MUL(ray, move, 20.0f);
    if (p->ai_state != AI_YOKE && p->ai_state != AI_YARARE
        && ground_hit_line(&p->center, &ray, &fraction, &normal, &wall, FACES_FOR_ENEMIES)) {
        VEC_INC_BY(p->push, normal, 0.12);
        p->push_time = 20;
        VEC_DEC(move, wall->velocity);
        strength = (1.0f - fraction) * vec_length(&move) * 1.2;
        if (!(MOTION_FLAGS(p) & MF_TURN_SLOW) && camera_path_target_velocity) {
            strength *= 2.0f;
        }
        VEC_INC_BY(p->ai_vector, normal, strength);

        VEC_SUB(move, player_position, p->position);
        move = vec_unit(&move);
        length = vec_dot(&move, &normal);
        VEC_INC_BY(move, normal, length);
        VEC_INC_BY(p->ai_vector, move, 2.0f);
        p->angry = p->angry + strength * 400.0f;
        if (MOTION_FLAGS(p) & MF_FLY) {
            if (normal.y > -0.1f) {
                p->ai_vector.y += 1.0f;
            } else {
                p->ai_vector.y -= 1.0f;
            }
        }
    }
}

void ai_water_bike_avoid_walls(Enemy *p)
{
    Vec position;
    Vec normal;
    Vec unused;
    Vec move;
    Vec ray;
    f32 fraction;
    Vehicle *wall;
    f32 scale;

    position = p->position;
    move = p->ai_vector;
    VEC_INC_BY(move, p->ground_velocity, 0.1);
    scale = vec_length(&move);
    if (scale < 1.0) {
        if (scale < 0.01) {
            scale = 1.0f;
        } else {
            scale = 1.0f / scale;
        }
        VEC_MUL(move, move, scale);
    }

    VEC_MUL(ray, move, 40.0f);
    if (ground_hit_line(&p->position, &ray, &fraction, &normal, &wall, FACES_FOR_ENEMIES)) {
        f32 strength;

        VEC_DEC(move, wall->velocity);
        strength = (1.0f - fraction) * vec_length(&move) * 1.5;
        VEC_INC_BY(p->ai_vector, normal, strength);
    }
}

void ai_avoid_edges(Enemy *p)
{
    Vec probe;
    Vec normal;
    Vec ground;
    Vec move;
    Vec unused;

    probe = p->position;
    move = p->ai_vector;
    move = vec_unit(&move);
    VEC_INC_BY(probe, move, 10.0f);
    if (!(MOTION_FLAGS(p) & MF_FLY)) {
        probe.y += p->body_offset.y;
        if (ground_below(&probe, -(p->body_offset.y + 10.0f), FACES_FOR_WALKERS, &normal, &ground) >= 0.0f) {
            p->angry += 200;
            VEC_SCALE(p->ai_vector, -0.1);
        }
    }
}

void ai_walk_steer(Enemy *p, f32 speed)
{
    Vec way, ahead;
    Enemy *other;
    f32 distance, amount, length;

    if (p->grounded && (p->index & 7) == ((frame_count + 4) & 7)) {
        if (p->ai_state == AI_WAIT) {
            p->ai_vector = vec_zero;
        } else if (p->ai_state == AI_MOVE || p->ai_state == AI_NIGE || p->ai_state == AI_LOOKFORWEAPON) {
            p->ai_vector = vec_zero;
            VEC_SUB(way, p->goal, p->position);
            way.y = 0.0f;
            distance = vec_normalize(&way, &way);
            if (p->ai_state == AI_MOVE) {
                if (distance > 20.0f) {
                    p->ai_vector = way;
                }
            } else if (p->ai_state == AI_NIGE) {
                if (distance > 10.0f) {
                    p->ai_vector = way;
                }
            } else if (p->ai_state == AI_LOOKFORWEAPON) {
                p->ai_vector = way;
            }
            if (p->distance < 50.0f) {
                VEC_SCALE(p->ai_vector, 0.5);
            }
        } else if (p->ai_state == AI_ATTACK) {
            if ((MOTION_FLAGS(p) & MF_AIM) && p->time * 2 < p->length) {
                ahead = player_position;
                VEC_INC_BY(ahead, player_direction, 40.0f);
                VEC_INC_BY(ahead, player_velocity, 40.0f);
                VEC_DEC(ahead, p->position);
                ahead.y = 0.0f;
                amount = vec_normalize(&ahead, &ahead) / 30.0f - 0.5;
                if (amount > 1.0f) {
                    amount = 1.0f;
                }
                if (amount < 0.5) {
                    amount = 0.0f;
                }
                VEC_MUL(p->ai_vector, ahead, amount);
            }
        }

        VEC_MUL(p->ai_vector, p->ai_vector, speed);
        length = vec_length(&p->ai_vector);
        for (other = enemy_list; other; other = other->older) {
            f32 range, push;

            if (p == other) {
                continue;
            }
            range = enemy_distances[p->index][other->index];
            if (other->state & FIGHTER_DEAD) {
                if (!(range < 4900.0f)) {
                    continue;
                }
                p->fear += 250;
                p->angry = p->angry * 0.95;
                VEC_SUB(way, p->center, other->center);
                way.y = 0.0f;
                push = 1.0f - vec_normalize(&way, &way) / 70.0f;
                if (push < 0.2) {
                    push = 0.0f;
                }
            } else {
                if (!(range < 2500.0f)) {
                    continue;
                }
                range = vec_distance_xz_squared(&p->position, &other->position);
                if (p->fear > 5) {
                    p->fear -= 50;
                }
                if (!(range < 1600.0f)) {
                    continue;
                }
                VEC_SUB(way, p->center, other->center);
                way.y = 0.0f;
                push = 1.0f - vec_normalize(&way, &way) / 40.0f;
                if (push < 0.2) {
                    push = 0.0f;
                }
            }
            VEC_INC_BY(p->ai_vector, way, push);
            if (p->ai_state == AI_NOMOVE) {
                p->ai_state = AI_MOVE;
            }
        }

        p->ai_vector = vec_unit(&p->ai_vector);
        VEC_MUL(p->ai_vector, p->ai_vector, length);
        VEC_INC(p->ai_vector, p->push);
        ai_avoid_walls(p);
    }
}

void ai_walk_move(Enemy *p)
{
    Vec unused;
    f32 speed;

    ai_walk_steer(p, 1.0f);
    if (READY(p)) {
        speed = vec_length(&p->ai_vector);
        if (!(speed < 0.2)) {
            if (p->ai_state == AI_NIGE) {
                p->motion_stretch = 0.8 / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_RUN_LOW);
            } else if (p->ai_state == AI_LOOKFORWEAPON) {
                p->motion_stretch = 0.8 / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_RUN_FOR_WEAPON);
            } else if (speed < 0.6) {
                p->motion_stretch = 0.5 / (speed + 0.2);
                LIMIT_MOTION_TIME(0.4, 1.5)
                if (p->fear <= 10) {
                    motion_start(p, MOTION_WALK);
                } else {
                    motion_start(p, MOTION_WALK_LOW);
                }
            } else {
                p->motion_stretch = 0.9 / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_RUN);
            }
        }
    }

    if (!p->grounded && !(MOTION_FLAGS(p) & MF_FLY)) {
        if (p->velocity.y < gravity * -20.0f) {
            p->modes[2] = p->modes[1];
            p->modes[1] = p->modes[0];
            p->modes[0] = AI_MODE_LAND;
        }
    }
}

void ai_rifle_move(Enemy *p)
{
    Vec unused;
    f32 speed;

    ai_walk_steer(p, 1.0f);
    if (READY(p)) {
        speed = vec_length(&p->ai_vector);
        if (!(speed < 0.2)) {
            if (p->ai_state == AI_NIGE) {
                p->motion_stretch = 1.0f / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_RIFLE_RUN_LOW);
            } else if (p->ai_state == AI_LOOKFORWEAPON) {
                p->motion_stretch = 1.0f / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_RUN_FOR_WEAPON);
            } else if (speed < 0.6) {
                p->motion_stretch = 0.63 / (speed + 0.2);
                LIMIT_MOTION_TIME(0.5, 2.0f)
                if (p->fear <= 10) {
                    motion_start(p, MOTION_RIFLE_WALK);
                } else {
                    motion_start(p, MOTION_RIFLE_WALK_LOW);
                }
            } else {
                p->motion_stretch = 1.0 / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_RIFLE_RUN);
            }
        }
    }

    if (!p->grounded && !(MOTION_FLAGS(p) & MF_FLY)) {
        p->modes[2] = p->modes[1];
        p->modes[1] = p->modes[0];
        p->modes[0] = AI_MODE_LAND;
    }
}

void ai_wade_move(Enemy *p)
{
    Vec unused;
    f32 speed;

    ai_walk_steer(p, 0.5f);
    if (READY(p)) {
        speed = vec_length(&p->ai_vector);
        if (!(speed < 0.2)) {
            if (p->ai_state == AI_NIGE) {
                p->motion_stretch = 1.0f / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_WADE_FAST);
            } else if (p->ai_state == AI_LOOKFORWEAPON) {
                p->motion_stretch = 1.0f / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_RUN_FOR_WEAPON);
            } else if (speed < 0.6) {
                p->motion_stretch = 0.63 / (speed + 0.2);
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_WADE);
            } else {
                p->motion_stretch = 1.0 / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_WADE_FAST);
            }
        }
    }
}

void ai_creep_move(Enemy *p)
{
    Vec unused;
    f32 speed;

    ai_walk_steer(p, 1.5f);
    if (!READY(p)) {
        return;
    }
    speed = vec_length(&p->ai_vector);
    if (speed < 0.1) {
        return;
    }

    if (p->ai_state == AI_NIGE) {
        p->motion_stretch = 1.8 / speed;
        LIMIT_MOTION_TIME(0.5, 2.0f)
        motion_start(p, MOTION_CREEP_FAST);
    } else if (p->ai_state == AI_LOOKFORWEAPON) {
        p->motion_stretch = 1.8 / speed;
        LIMIT_MOTION_TIME(0.5, 2.0f)
        motion_start(p, MOTION_RUN_FOR_WEAPON);
    } else if (speed < 1.0) {
        p->motion_stretch = 1.0 / (speed + 0.2);
        LIMIT_MOTION_TIME(0.5, 2.0f)
        motion_start(p, MOTION_CREEP);
    } else {
        p->motion_stretch = 1.8 / speed;
        LIMIT_MOTION_TIME(0.5, 2.0f)
        motion_start(p, MOTION_CREEP_FAST);
    }
}

void ai_slide_move(Enemy *p)
{
    Vec way;
    Vec ahead;
    Enemy *other;
    f32 amount;
    f32 speed;
    f32 old_speed;
    f32 bank;
    s32 turn;

    if (p->grounded && (p->index & 7) == ((frame_count + 4) & 7)) {
        if (p->ai_state == AI_WAIT) {
            p->ai_vector = vec_zero;
        } else if (p->ai_state == AI_MOVE) {
            p->ai_vector = vec_zero;
            VEC_SUB(way, p->goal, p->position);
            way.y = 0.0f;
            amount = vec_normalize(&way, &way) / 8.0f;
            if (amount < 0.5) {
                amount = 0.0f;
            }
            if (amount > 4.0f) {
                amount = 4.0f;
            }
            VEC_MUL(p->ai_vector, way, amount);
        } else if ((p->ai_state == AI_ATTACK && (MOTION_FLAGS(p) & MF_TURN_MOVE)) || (MOTION_FLAGS(p) & MF_AIM)) {
            ahead = player_velocity;
            amount = -vec_dot(&ahead, &player_direction);
            VEC_INC_BY(ahead, player_direction, amount);
            ahead = vec_unit(&ahead);
            VEC_SCALE(ahead, 120.0f);
            VEC_INC(ahead, player_position);
            if (p->now_mode != 0) {
                VEC_INC_BY(ahead, player_direction, 60.0f);
            } else {
                VEC_INC_BY(ahead, player_direction, 180.0f);
            }
            VEC_DEC(ahead, p->position);
            ahead.y = 0.0f;
            amount = vec_normalize(&ahead, &ahead) / 8.0f;
            if (amount > 3.0f) {
                amount = 3.0f;
            }
            if (p->id != camera.target) {
                amount *= 0.7f;
            }
            VEC_MUL(p->ai_vector, ahead, amount);
        }

        for (other = enemy_list; other; other = other->older) {
            if (p != other) {
                amount = enemy_distances[p->index][other->index];
                if (amount < 4900.0f) {
                    amount = vec_distance_xz_squared(&p->position, &other->position);
                    if (p->fear > 5) {
                        p->fear -= 50;
                    }
                    if (amount < 2500.0f) {
                        VEC_SUB(way, p->center, other->center);
                        way.y = 0.0f;
                        way = vec_unit(&way);
                        VEC_INC(p->ai_vector, way);
                        if (p->ai_state == AI_NOMOVE) {
                            p->ai_state = AI_MOVE;
                        }
                    }
                }
            }
        }

        ai_avoid_walls(p);
        VEC_INC(p->ai_vector, p->push);
    }

    if (!READY(p)) {
        return;
    }
    speed = vec_length(&p->ai_vector);
    old_speed = vec_length(&p->velocity);
    p->motion_stretch = 1.0f;
    if (old_speed > 1.0f && speed < 0.2) {
        motion_start(p, MOTION_SLIDE_STOP);
        return;
    }
    if (speed < 0.1) {
        return;
    }

    bank = p->spin.y * -8.0f * (speed * 4.0f + 2.0f);
    if (bank < -0.785) {
        turn = -2;
    } else if (bank < -0.3925) {
        turn = -1;
    } else if (bank < 0.3925) {
        turn = 0;
    } else if (bank < 0.785) {
        turn = 1;
    } else {
        turn = 2;
    }
    if (speed < 1.0 || old_speed > speed) {
        switch (turn) {
        case -2:
        case -1:
            motion_start(p, MOTION_SLIDE_LEFT);
            break;
        case 0:
            motion_start(p, MOTION_SLIDE);
            break;
        case 1:
        case 2:
            motion_start(p, MOTION_SLIDE_RIGHT);
            break;
        }
    } else {
        switch (turn) {
        case -2:
        case -1:
            motion_start(p, MOTION_SLIDE_FAST_LEFT);
            break;
        case 0:
            motion_start(p, MOTION_SLIDE_FAST);
            break;
        case 1:
        case 2:
            motion_start(p, MOTION_SLIDE_FAST_RIGHT);
            break;
        }
    }
}

void ai_vehicle_move(Enemy *p)
{
    Vec way;
    f32 amount;

    VEC_SUB(way, p->goal, p->position);
    way.y = 0.0f;
    amount = vec_normalize(&way, &way) / 32.0f;
    VEC_MUL(p->ai_vector, way, amount);
    ai_avoid_edges(p);
}

enum {
    YOKE_NONE,
    YOKE_JUMP,
    YOKE_ROLL,
    YOKE_DUCK
};

void ai_yoke_end(Enemy *p)
{
    switch (p->motion) {
    case MOTION_JUMP_BACK:
        motion_start(p, MOTION_JUMP_BACK_LAND);
        break;
    case MOTION_JUMP_RIGHT:
        motion_start(p, MOTION_JUMP_RIGHT_LAND);
        break;
    case MOTION_JUMP_LEFT:
        motion_start(p, MOTION_JUMP_LEFT_LAND);
        break;
    case MOTION_JUMP_FORWARD:
        motion_start(p, MOTION_JUMP_FORWARD_LAND);
        break;
    case MOTION_ROLL_BACK:
        motion_start(p, MOTION_ROLL_BACK_END);
        break;
    case MOTION_ROLL_LEFT:
        motion_start(p, MOTION_ROLL_LEFT_END);
        break;
    case MOTION_ROLL_RIGHT:
        motion_start(p, MOTION_ROLL_RIGHT_END);
        break;
    case MOTION_ROLL_FORWARD:
        motion_start(p, MOTION_ROLL_FORWARD_END);
        break;
    case MOTION_KNEEL_ROLL_BACK:
        motion_start(p, MOTION_KNEEL_ROLL_BACK_END);
        break;
    case MOTION_KNEEL_ROLL_LEFT:
        motion_start(p, MOTION_KNEEL_ROLL_LEFT_END);
        break;
    case MOTION_KNEEL_ROLL_RIGHT:
        motion_start(p, MOTION_KNEEL_ROLL_RIGHT_END);
        break;
    case MOTION_KNEEL_ROLL_FORWARD:
        motion_start(p, MOTION_KNEEL_ROLL_FORWARD_END);
        break;
    }
    p->ai_vector = vec_zero;
    p->ai_state = AI_WAIT;
}

void ai_yoke_jump(Enemy *p)
{
    s32 angle;

    p->motion_stretch = 1.0f;
    p->fear = p->fear / 2;
    p->angry += ai_angry_limit;
    p->ai_state = AI_YOKE;
    VEC_SUB(p->ai_vector, p->position, last_hit_position);
    p->ai_vector.y = 0.0f;
    p->ai_vector = vec_unit(&p->ai_vector);
    VEC_MUL(p->ai_vector, p->ai_vector, 2.0f);
    ai_avoid_walls(p);

    angle = ((s16)atan2_angle(-p->ai_vector.x, p->ai_vector.z) - p->rotation.y) & 0xFFFF;
    if (angle > ANGLE_DEG(45) && angle < ANGLE_DEG(135)) {
        motion_start(p, MOTION_JUMP_LEFT);
    } else if (angle >= ANGLE_DEG(135) && angle < ANGLE_DEG(225)) {
        motion_start(p, MOTION_JUMP_BACK);
    } else if (angle >= ANGLE_DEG(225) && angle < ANGLE_DEG(315)) {
        motion_start(p, MOTION_JUMP_RIGHT);
    } else {
        motion_start(p, MOTION_JUMP_FORWARD);
    }
    sound_play(SE_ENEMY_DODGE);
}

void ai_yoke_roll(Enemy *p)
{
    s32 angle;

    p->motion_stretch = 1.0f;
    p->fear = 0;
    p->angry += ai_angry_limit;
    p->ai_state = AI_YOKE;
    VEC_SUB(p->ai_vector, p->position, last_hit_position);
    p->ai_vector.y = 0.0f;
    p->ai_vector = vec_unit(&p->ai_vector);
    VEC_SCALE(p->ai_vector, 1.5);
    ai_avoid_walls(p);

    angle = ((s16)atan2_angle(-p->ai_vector.x, p->ai_vector.z) - p->rotation.y) & 0xFFFF;
    if (angle > 0 && angle < ANGLE_DEG(135)) {
        if (MOTION_FLAGS(p) & MF_LOW) {
            motion_start(p, MOTION_KNEEL_ROLL_LEFT);
        } else {
            motion_start(p, MOTION_ROLL_LEFT);
        }
    } else if (angle > ANGLE_DEG(135) && angle < ANGLE_DEG(225)) {
        if (MOTION_FLAGS(p) & MF_LOW) {
            motion_start(p, MOTION_KNEEL_ROLL_BACK);
        } else {
            motion_start(p, MOTION_ROLL_BACK);
        }
    } else {
        if (MOTION_FLAGS(p) & MF_LOW) {
            motion_start(p, MOTION_KNEEL_ROLL_RIGHT);
        } else {
            motion_start(p, MOTION_ROLL_RIGHT);
        }
    }
    sound_play(SE_ENEMY_DODGE);
}

void ai_yoke_duck(Enemy *p)
{
    p->motion_stretch = 1.0f;
    p->angry += ai_angry_limit;
    p->ai_state = AI_YOKE;
    motion_start(p, MOTION_DUCK);
    p->ai_vector = vec_zero;
}

void ai_yoke_rifle(Enemy *p)
{
    s32 yoke = YOKE_NONE;
    s32 limit = ai_fear_limit + enemy_kinds[p->type].range;
    f32 distance;

    if (p->ai_state == AI_YOKE && p->end_pose <= 0) {
        ai_yoke_end(p);
        return;
    }

    if (p->ai_state == AI_NOMOVE && p->angry < ai_angry_limit * 2 && p->fear > limit * 0.7) {
        distance = vec_distance_squared(&p->position, &last_hit_position);
        if (distance < 900.0f || (distance < 6400.0f && p->fear > limit)) {
            yoke = YOKE_JUMP;
        } else if (p->fear > limit * 2) {
            yoke = YOKE_DUCK;
        }
    }
    if ((MOTION_FLAGS(p) & MF_AIM) && p->angry < ai_angry_limit && p->fear > limit
        && vec_distance_squared(&p->position, &last_hit_position) < 3600.0f) {
        yoke = YOKE_JUMP;
    }

    switch (yoke) {
    case YOKE_JUMP:
        ai_yoke_jump(p);
        break;
    case YOKE_DUCK:
        ai_yoke_duck(p);
        break;
    }
}

void ai_yoke_guard(Enemy *p)
{
    s32 yoke = YOKE_NONE;
    s32 limit = ai_fear_limit + enemy_kinds[p->type].range / 2;
    f32 distance;

    if (p->ai_state == AI_YOKE && p->end_pose <= 0) {
        ai_yoke_end(p);
        return;
    }

    if (p->ai_state == AI_NOMOVE && p->angry < ai_angry_limit * 2 && p->fear > limit * 0.7) {
        distance = vec_distance_squared(&p->position, &last_hit_position);
        if (distance < 400.0f) {
            yoke = YOKE_JUMP;
        } else if (distance < 3600.0f && p->fear > limit) {
            yoke = YOKE_ROLL;
        }
    }
    if ((MOTION_FLAGS(p) & MF_AIM) && p->angry < ai_angry_limit && p->fear > limit
        && vec_distance_squared(&p->position, &last_hit_position) < 1600.0f) {
        yoke = YOKE_ROLL;
    }

    switch (yoke) {
    case YOKE_JUMP:
        ai_yoke_jump(p);
        break;
    case YOKE_ROLL:
        ai_yoke_roll(p);
        break;
    }
}

void ai_yoke_near(Enemy *p)
{
    s32 duck = 0;
    s32 limit = ai_fear_limit + enemy_kinds[p->type].range;

    if (p->ai_state == AI_YOKE && p->end_pose <= 0) {
        ai_yoke_end(p);
        return;
    }
    if (p->ai_state == AI_NOMOVE && p->angry < ai_angry_limit * 2 && p->fear > limit * 0.5
        && vec_distance_squared(&p->position, &last_hit_position) < 8100.0f) {
        duck = 1;
    }
    if (duck) {
        ai_yoke_duck(p);
    }
}

void ai_yoke_shore(Enemy *p)
{
    s32 jump = 0;
    s32 limit = ai_fear_limit + enemy_kinds[p->type].range;

    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_MOVE) {
        if (p->angry < ai_angry_limit * 2 && p->fear > limit * 0.7
            && vec_distance_squared(&p->position, &last_hit_position) < 3600.0f) {
            if (p->fear > limit) {
                jump = 1;
            } else {
                jump = 0;
            }
        }
    }
    if (MOTION_FLAGS(p) & MF_AIM) {
        if (p->angry < ai_angry_limit && p->fear > limit
            && vec_distance_squared(&p->position, &last_hit_position) < 900.0f) {
            jump = 1;
        }
    }
    if (jump) {
        ai_yoke_jump(p);
    }
}

void ai_yoke_flip(Enemy *p)
{
    Vec push;
    s32 flip = 0;
    s32 limit = ai_fear_limit + enemy_kinds[p->type].range;
    f32 distance;
    s32 angle;

    if (p->ai_state == AI_YOKE) {
        p->ai_vector = vec_unit(&p->ai_vector);
    }
    if (p->ai_state == AI_YOKE && p->end_pose <= 0) {
        switch (p->motion) {
        case MOTION_FLIP_LEFT:
            motion_start(p, MOTION_FLIP_LEFT_LAND);
            break;
        case MOTION_FLIP_RIGHT:
            motion_start(p, MOTION_FLIP_RIGHT_LAND);
            break;
        case MOTION_FLIP_BACK:
            motion_start(p, MOTION_FLIP_BACK_LAND);
            break;
        case MOTION_JUMP_FORWARD:
            motion_start(p, MOTION_JUMP_FORWARD_LAND);
            break;
        }
        p->ai_vector = vec_zero;
        p->ai_state = AI_WAIT;
        return;
    }

    if (p->ai_state == AI_NOMOVE && p->fear > limit * 0.5) {
        distance = vec_distance_squared(&p->position, &last_hit_position);
        if (distance < 900.0f) {
            flip = 1;
        } else if (distance < 3600.0f) {
            if (p->fear > limit) {
                flip = 1;
            }
        }
    }

    if (flip) {
        p->motion_stretch = 1.0f;
        p->fear = p->fear / 2;
        p->angry += ai_angry_limit;
        p->ai_state = AI_YOKE;
        VEC_SUB(p->ai_vector, p->position, last_hit_position);
        p->ai_vector.y = 0.0f;
        push = vec_unit(&p->ai_vector);
        p->ai_vector = push;
        ai_avoid_walls(p);
        angle = ((s16)atan2_angle(-p->ai_vector.x, p->ai_vector.z) - p->rotation.y) & 0xFFFF;
        if (angle > ANGLE_DEG(45) && angle < ANGLE_DEG(135)) {
            motion_start(p, MOTION_FLIP_LEFT);
        } else if (angle >= ANGLE_DEG(135) && angle < ANGLE_DEG(225)) {
            motion_start(p, MOTION_FLIP_BACK);
        } else if (angle >= ANGLE_DEG(225) && angle < ANGLE_DEG(315)) {
            motion_start(p, MOTION_FLIP_RIGHT);
        } else {
            motion_start(p, MOTION_JUMP_FORWARD);
        }
        sound_play(SE_ENEMY_DODGE);
    }
}

enum {
    FLY_FORWARD,
    FLY_RIGHT,
    FLY_BACK,
    FLY_LEFT,
    FLY_DOWN,
    FLY_UP
};

void ai_fly_motion(Enemy *p)
{
    Vec unused;
    Vec way;
    f32 speed;
    f32 old_speed;
    s32 angle;
    s32 side;
    s32 change;

    if (!READY(p)) {
        return;
    }
    way = p->ai_vector;
    if (camera_path_target_velocity) {
        VEC_INC(way, *camera_path_target_velocity);
    }
    speed = vec_length(&way);
    old_speed = vec_length(&p->velocity);
    if (speed < 0.3) {
        return;
    }

    p->motion_stretch = 1.0f;
    angle = ((s16)atan2_angle(-way.x, way.z) - p->rotation.y) & 0xFFFF;
    if (angle > ANGLE_DEG(45) && angle < ANGLE_DEG(135)) {
        side = FLY_LEFT;
    } else if (angle > ANGLE_DEG(135) && angle < ANGLE_DEG(225)) {
        side = FLY_BACK;
    } else if (angle > ANGLE_DEG(225) && angle < ANGLE_DEG(315)) {
        side = FLY_RIGHT;
    } else {
        side = FLY_FORWARD;
    }
    if (way.x * way.x + way.z * way.z < way.y * way.y / 4.0f) {
        if (way.y < 0.0f) {
            side = FLY_DOWN;
        } else {
            side = FLY_UP;
        }
    }

    if (speed * 4.0f < old_speed) {
        change = -1;
    } else if (speed > old_speed * 4.0f) {
        change = 1;
    } else {
        change = 0;
    }

    if (change < 0) {
        motion_start(p, MOTION_FLY_BRAKE);
    } else if (change == 0) {
        switch (side) {
        case FLY_FORWARD:
            motion_start(p, MOTION_FLY_FORWARD);
            break;
        case FLY_RIGHT:
            motion_start(p, MOTION_FLY_RIGHT);
            break;
        case FLY_BACK:
            motion_start(p, MOTION_FLY_BACK);
            break;
        case FLY_LEFT:
            motion_start(p, MOTION_FLY_LEFT);
            break;
        case FLY_DOWN:
            motion_start(p, MOTION_FLY_DOWN);
            break;
        case FLY_UP:
            motion_start(p, MOTION_FLY_UP);
            break;
        }
    } else {
        switch (side) {
        case FLY_FORWARD:
            motion_start(p, MOTION_START_FORWARD);
            break;
        case FLY_RIGHT:
            motion_start(p, MOTION_START_RIGHT);
            break;
        case FLY_BACK:
            motion_start(p, MOTION_START_BACK);
            break;
        case FLY_LEFT:
            motion_start(p, MOTION_START_LEFT);
            break;
        case FLY_DOWN:
            motion_start(p, MOTION_START_DOWN);
            break;
        case FLY_UP:
            motion_start(p, MOTION_START_UP);
            break;
        }
    }
}

#define LEAVE_PLAYER(range) \
    if (p->distance < 20.0f) { \
        away = p->center; \
        VEC_DEC(away, player_position); \
        away.y = 0.0f; \
        amount = 1.0f - vec_normalize(&away, &away) / range; \
        if (amount < 0.0f) { \
            amount = 0.0f; \
        } \
        VEC_INC(p->ai_vector, away); \
    }

#define LEAVE_NEIGHBOURS() \
    for (other = enemy_list; other; other = other->older) { \
        if (p != other) { \
            amount = enemy_distances[p->index][other->index]; \
            if (amount < 4900.0f) { \
                amount = vec_distance_xz_squared(&p->position, &other->position); \
                if (p->fear > 40) { \
                    p->fear -= 40; \
                } \
                if (amount < 2500.0f) { \
                    VEC_SUB(way, p->center, other->center); \
                    way = vec_unit(&way); \
                    VEC_INC_BY(p->ai_vector, way, 1.5); \
                    if (p->ai_state == AI_NOMOVE) { \
                        p->ai_state = AI_MOVE; \
                    } \
                } \
            } \
        } \
    }

static __inline__ void lean_into_turn(Enemy *p, f32 speed)
{
    f32 angle;

    if (!(MOTION_FLAGS(p) & MF_AIM)) {
        angle = p->spin.y * -8.0f;
        angle = angle * 2.0f + speed * angle;
        if (angle < -1.57) {
            angle = -1.57f;
        }
        if (angle > 1.57) {
            angle = 1.57f;
        }
        p->rotation.z = ((s32)(angle * 32768.0 / 3.14159265) + p->rotation.z * 7) / 8;
        p->rotation.z = (s16)p->rotation.z;
    }
}

void ai_fly_move(Enemy *p)
{
    Vec way;
    Vec away;
    f32 amount;
    Enemy *other;

    if ((p->index & 3) == ((frame_count + 4) & 3)) {
        if (p->ai_state == AI_MOVE || p->ai_state == AI_NIGE || p->ai_state == AI_WAIT
                || p->ai_state == AI_ATTACK) {
            VEC_SUB(way, p->goal, p->position);
            way.x -= p->ai_vector.x * 6.0f;
            way.y -= p->ai_vector.y * 6.0f;
            way.z -= p->ai_vector.z * 6.0f;
            amount = vec_normalize(&way, &way);
            if (amount < 70.0f) {
                amount /= 2.0f;
            }
            if (amount < 160.0f) {
                amount /= 2.0f;
            }
            amount /= 4.0f;
            if (camera_path_target_velocity) {
                if (amount > 6.0f) {
                    amount = 6.0f;
                }
            } else {
                if (amount > 4.0f) {
                    amount = 4.0f;
                }
            }
            if (p->id != camera.target) {
                amount *= 0.7f;
            }
            p->ai_vector.x = amount * way.x;
            p->ai_vector.y = amount * way.y / 4.0f;
            p->ai_vector.z = amount * way.z;
            VEC_INC_BY(p->ai_vector, player_velocity, 0.2);
        }

        for (other = enemy_list; other; other = other->older) {
            if (p != other) {
                amount = enemy_distances[p->index][other->index];
                if (amount < 3600.0f) {
                    amount = vec_distance_xz_squared(&p->position, &other->position);
                    if (p->fear > 5) {
                        p->fear -= 80;
                    }
                    if (amount < 1600.0f) {
                        VEC_SUB(way, p->center, other->center);
                        way = vec_unit(&way);
                        way.y = 0.0f;
                        VEC_INC_BY(p->ai_vector, way, 0.5);
                        if (p->ai_state == AI_NOMOVE) {
                            p->ai_state = AI_MOVE;
                        }
                    }
                }
            }
        }

        LEAVE_PLAYER(20.0f)
        p->ai_vector.x += p->push.x * 0.2;
        p->ai_vector.z += p->push.z * 0.2;
        p->ai_vector.y += p->push.y * 0.1;
        ai_fly_avoid_walls(p);
    }
    ai_fly_motion(p);
}

/* The roll angles where a bike changes its motion. */
#define BANK_SOFT 0x1000
#define BANK_HARD 0x3000
#define BANK_HARDEST 0x3800

void ai_air_bike_move(Enemy *p)
{
    Vec way;
    Vec away;
    f32 amount;
    f32 speed;
    f32 old_speed;
    Enemy *other;

    if ((p->index & 3) == ((frame_count + 4) & 3)) {
        if (p->ai_state == AI_MOVE || p->ai_state == AI_NIGE || p->ai_state == AI_WAIT
                || p->ai_state == AI_ATTACK) {
            VEC_SUB(way, p->goal, p->position);
            amount = vec_normalize(&way, &way);
            if (amount < 80.0f) {
                amount /= 6.0f;
            } else if (amount < 150.0f) {
                amount /= 4.0f;
            } else {
                amount /= 2.0f;
            }
            if (MOTION_FLAGS(p) & (MF_AIM | MF_RECOIL)) {
                amount /= 10.0f;
                if (amount > 4.0f) {
                    amount = 4.0f;
                }
            } else {
                amount /= 8.0f;
                if (amount > 6.0f) {
                    amount = 6.0f;
                }
            }
            if (p->id != camera.target) {
                amount *= 0.5f;
            }
            VEC_MUL(p->ai_vector, way, amount);
            if (p->ai_vector.y > 0.0f) {
                p->ai_vector.y /= 2.0f;
            }
        }

        LEAVE_NEIGHBOURS()
        LEAVE_PLAYER(40.0f)
        VEC_INC(p->ai_vector, p->push);
        ai_fly_avoid_walls(p);
    }

    way = p->ai_vector;
    if (camera_path_target_velocity) {
        VEC_INC(way, *camera_path_target_velocity);
    }
    speed = vec_length(&way);
    old_speed = vec_length(&p->velocity);
    lean_into_turn(p, old_speed);

    if (READY(p)) {
        Vec unused;

        p->motion_stretch = 1.0f;
        if (p->rotation.z < -BANK_HARD && old_speed > 5.0f) {
            if (p->motion == MOTION_AIR_BIKE_HARD_LEFT || p->motion == MOTION_AIR_BIKE_HARD_LEFT_2) {
                motion_start(p, MOTION_AIR_BIKE_LEFT);
            } else if (p->rotation.z > -BANK_HARDEST) {
                motion_start(p, MOTION_AIR_BIKE_HARD_LEFT);
            } else {
                motion_start(p, MOTION_AIR_BIKE_HARD_LEFT_2);
            }
        } else if (p->rotation.z < -BANK_SOFT) {
            motion_start(p, MOTION_AIR_BIKE_LEFT);
        } else if (p->rotation.z < BANK_SOFT) {
            if (speed < old_speed * 4.0f) {
                motion_start(p, MOTION_AIR_BIKE);
            } else {
                motion_start(p, MOTION_AIR_BIKE_FAST);
            }
        } else if (p->rotation.z < BANK_HARD || old_speed < 5.0f) {
            motion_start(p, MOTION_AIR_BIKE_RIGHT);
        } else if (p->motion == MOTION_AIR_BIKE_HARD_RIGHT || p->motion == MOTION_AIR_BIKE_HARD_RIGHT_2) {
            motion_start(p, MOTION_AIR_BIKE_RIGHT);
        } else if (p->rotation.z < BANK_HARDEST) {
            motion_start(p, MOTION_AIR_BIKE_HARD_RIGHT);
        } else {
            motion_start(p, MOTION_AIR_BIKE_HARD_RIGHT_2);
        }
    }
}

void ai_water_bike_move(Enemy *p)
{
    Vec way;
    Vec away;
    f32 amount;
    f32 speed;
    Enemy *other;

    if ((p->index & 3) == ((frame_count + 4) & 3)) {
        if (p->ai_state == AI_MOVE || p->ai_state == AI_NIGE || p->ai_state == AI_WAIT
                || p->ai_state == AI_ATTACK) {
            VEC_SUB(way, p->goal, p->position);
            amount = vec_normalize(&way, &way);
            if (amount < 80.0f) {
                amount /= 6.0f;
            } else if (amount < 150.0f) {
                amount /= 4.0f;
            } else {
                amount /= 2.0f;
            }
            amount /= 12.0f;
            if (amount > 3.0f) {
                amount = 3.0f;
            }
            if (p->id != camera.target) {
                amount *= 0.8f;
            }
            VEC_MUL(p->ai_vector, way, amount);
        }

        LEAVE_NEIGHBOURS()
        LEAVE_PLAYER(40.0f)
        VEC_INC(p->ai_vector, p->push);
        ai_water_bike_avoid_walls(p);
    }

    way = p->ai_vector;
    if (camera_path_target_velocity) {
        VEC_INC(way, *camera_path_target_velocity);
    }
    vec_length(&way);
    speed = vec_length(&p->velocity);
    lean_into_turn(p, speed);

    if (READY(p)) {
        Vec unused;

        p->motion_stretch = 1.0f;
        if (p->rotation.z < -BANK_HARD && speed > 5.0f) {
            if (p->motion == MOTION_WATER_BIKE_HARD_LEFT || p->motion == MOTION_WATER_BIKE_HARD_LEFT_2) {
                motion_start(p, MOTION_WATER_BIKE_LEFT);
            } else if (p->rotation.z > -BANK_HARDEST) {
                motion_start(p, MOTION_WATER_BIKE_HARD_LEFT);
            } else {
                motion_start(p, MOTION_WATER_BIKE_HARD_LEFT_2);
            }
        } else if (p->rotation.z < -BANK_SOFT) {
            motion_start(p, MOTION_WATER_BIKE_LEFT);
        } else if (p->rotation.z < BANK_SOFT) {
            motion_start(p, MOTION_WATER_BIKE);
        } else if (p->rotation.z < BANK_HARD || speed < 5.0f) {
            motion_start(p, MOTION_WATER_BIKE_RIGHT);
        } else if (p->motion == MOTION_WATER_BIKE_HARD_RIGHT || p->motion == MOTION_WATER_BIKE_HARD_RIGHT_2) {
            motion_start(p, MOTION_WATER_BIKE_RIGHT);
        } else if (p->rotation.z < BANK_HARDEST) {
            motion_start(p, MOTION_WATER_BIKE_HARD_RIGHT);
        } else {
            motion_start(p, MOTION_WATER_BIKE_HARD_RIGHT_2);
        }
    }
}

void ai_guard_wait(Enemy *p)
{
    s32 choice;

    if (p->end_pose <= 0 && p->ai_state != AI_FALL) {
        if (p->fear == 0 && p->distance > 150.0f) {
            p->motion_stretch = 1.0f;
            switch (p->motion) {
            case MOTION_POINT_START:
                motion_start(p, MOTION_POINT);
                break;
            case MOTION_RADIO_START:
                motion_start(p, MOTION_RADIO);
                break;
            case MOTION_BECKON_START:
                motion_start(p, MOTION_BECKON);
                break;
            case MOTION_SHOULDER_GUN_START:
                motion_start(p, MOTION_SHOULDER_GUN);
                break;
            default:
                choice = random_range(0, 100);
                if (choice < 25) {
                    motion_start(p, MOTION_RADIO_START);
                } else if (choice < 50) {
                    motion_start(p, MOTION_SHOULDER_GUN_START);
                } else if (choice < 75 && enemy_count(ENEMY_COUNT_ALIVE) >= 2) {
                    motion_start(p, MOTION_POINT_START);
                } else {
                    motion_start(p, MOTION_BECKON_START);
                }
                break;
            }
        } else {
            p->motion_stretch = 1.0f;
            switch (random_range(0, 1)) {
            case 0:
                motion_start(p, MOTION_WAIT_KNEEL);
                break;
            case 1:
                motion_start(p, MOTION_WAIT_STAND);
                break;
            }
        }
        p->ai_state = AI_WAIT;
    }
}

void ai_rifle_wait(Enemy *p)
{
    if (p->end_pose <= 0 && p->ai_state != AI_FALL) {
        p->motion_stretch = 1.0f;
        if (random_range(0, 100) < 50) {
            motion_start(p, MOTION_RIFLE_KNEEL_WAIT);
        } else {
            motion_start(p, MOTION_RIFLE_STAND_WAIT);
        }
        p->ai_state = AI_WAIT;
    }
}

void ai_creep_wait(Enemy *p)
{
    if (p->end_pose <= 0) {
        p->motion_stretch = 1.0f;
        motion_start(p, MOTION_CREEP_WAIT);
        p->ai_state = AI_WAIT;
    }
}

void ai_shore_wait(Enemy *p)
{
    if (p->end_pose <= 0) {
        p->motion_stretch = 1.0f;
        if (p->fear == 0) {
            switch (random_range(0, 3)) {
            case 0:
                motion_start(p, MOTION_ALERT);
                break;
            case 1:
                motion_start(p, MOTION_ALERT_2);
                break;
            case 2:
                motion_start(p, MOTION_WAIT_KNEEL);
                break;
            case 3:
                motion_start(p, MOTION_WAIT_STAND);
                break;
            }
        } else {
            switch (random_range(0, 3)) {
            case 0:
                motion_start(p, MOTION_RADIO);
                break;
            case 1:
                motion_start(p, MOTION_BECKON);
                break;
            case 2:
                motion_start(p, MOTION_ALERT_3);
                break;
            case 3:
                motion_start(p, MOTION_ALERT_4);
                break;
            }
        }
        p->ai_state = AI_WAIT;
    }
}

void ai_slide_wait(Enemy *p)
{
    if (p->end_pose <= 0 && p->ai_state != AI_FALL) {
        p->motion_stretch = 1.0f;
        motion_start(p, MOTION_SLIDE);
    }
}

void ai_fly_wait(Enemy *p)
{
    if (p->end_pose <= 0) {
        p->motion_stretch = 1.0f;
        p->ai_state = AI_WAIT;
        motion_start(p, MOTION_HOVER);
    }
}

void ai_air_bike_wait(Enemy *p)
{
    if (p->end_pose <= 0) {
        p->motion_stretch = 1.0f;
        p->ai_state = AI_WAIT;
        motion_start(p, MOTION_AIR_BIKE);
    }
}

void ai_water_bike_wait(Enemy *p)
{
    if (p->end_pose <= 0) {
        p->motion_stretch = 1.0f;
        p->ai_state = AI_WAIT;
        motion_start(p, MOTION_WATER_BIKE);
    }
}

static __inline__ f32 is_near(Enemy *p, Enemy *other)
{
    f32 *distances = enemy_distances[p->index];

    if (distances[other->index] < 225.0f) {
        return 1.0f;
    }
    return 0.0f;
}

void ai_look_for_weapon(Enemy *p)
{
    Prop *prop;
    Enemy *person;
    f32 best;
    f32 distance;

    if (p->weapon < 0 && !(MOTION_FLAGS(p) & MF_LOCKED)) {
        p->ai_state = AI_LOOKFORWEAPON;
        p->goal = p->position;
    }
    if (p->ai_state != AI_LOOKFORWEAPON) {
        return;
    }

    p->goal = player_position;
    best = ray_miss;
    p->motion_stretch = 1.0f;
    for (prop = prop_list; prop; prop = prop->older) {
        if (prop_kinds[prop->type].flags & PROP_IS_WEAPON) {
            distance = vec_distance_xz_squared(&p->center, &prop->position);
            if (distance < best) {
                if (distance < 100.0f) {
                    enemy_take_prop(p, prop);
                    p->motion_stretch = 1.0f;
                    if (prop->type == PROP_ENEMY_PART) {
                        motion_start(p, MOTION_PICK_UP_TURN);
                    } else {
                        motion_start(p, MOTION_PICK_UP);
                    }
                    p->ai_state = AI_WAIT;
                    p->angry += 1000;
                    p->fear = p->fear / 2;
                    break;
                }
                best = distance;
                p->goal = prop->position;
            }
        }
    }

    for (person = civilian_list; person; person = person->older) {
        distance = is_near(p, person);
        if (distance != 0.0f) {
            distance = vec_distance_xz_squared(&p->position, &person->position);
            if (distance < best) {
                if (distance < 49.0f) {
                    enemy_take_hostage(p, person);
                    p->motion_stretch = 2.0f;
                    motion_start(p, MOTION_PICK_UP);
                    p->ai_state = AI_WAIT;
                    p->angry += 1000;
                    p->fear = p->fear / 2;
                    break;
                }
                best = distance;
                p->goal = person->position;
            }
        }
    }
}

void ai_none(Enemy *p)
{
}

static __inline__ void guard_home(Enemy *p, s32 spread, s32 wide_spread)
{
    f32 distance;

    distance = vec_distance_xz_squared(&p->position, &p->home);
    if (distance < 25600.0f || (p->end_pose <= 0 && random_range(0, 1000) < 10)) {
        ai_attack(p);
    }

    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_MOVE) {
        if (camera.target == p->id) {
            p->goal = p->home;
            p->ai_state = AI_MOVE;
        } else if (distance < 14400.0f && p->fear < ai_fear_limit * 2) {
            p->goal = player_position;
            p->goal.x += player_direction.x * 60.0f;
            p->goal.z += player_direction.z * 60.0f;
            p->ai_state = AI_MOVE;
        } else {
            p->goal = p->home;
            p->goal.x += player_direction.x * 150.0f;
            p->goal.z += player_direction.z * 150.0f;
            p->ai_state = AI_NIGE;
        }
        if (p->end_pose <= 0) {
            p->goal_offset.x = random_range(-spread, spread) + random_range(-spread, spread);
            p->goal_offset.z = random_range(-spread, spread) + random_range(-spread, spread);
            if (random_range(0, 100) < 10) {
                p->goal_offset.x = random_range(-wide_spread, wide_spread);
                p->goal_offset.z = random_range(-wide_spread, wide_spread);
            }
        }
        VEC_INC(p->goal, p->goal_offset);
    }

    ai_look_for_weapon(p);
    ai_walk_move(p);
    ai_yoke_guard(p);
    ai_guard_wait(p);
}

void ai_guard(Enemy *p)
{
    guard_home(p, 30, 200);
}

void ai_guard_near(Enemy *p)
{
    if (vec_distance_xz_squared(&p->position, &p->home) < 40000.0f
        || (p->end_pose <= 0 && random_range(0, 1000) < 10)) {
        ai_attack(p);
    }

    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_MOVE) {
        if (camera.target == p->id) {
            p->goal = p->home;
        } else {
            p->goal = player_position;
            p->goal.x += player_direction.x * 60.0f;
            p->goal.z += player_direction.z * 60.0f;
            VEC_INC(p->goal, p->home);
            VEC_DIVIDE(p->goal, 2.0f);
        }
        p->ai_state = AI_MOVE;
        if (p->end_pose <= 0) {
            p->goal_offset.x = random_range(-40, 40);
            p->goal_offset.z = random_range(-40, 40);
        }
        VEC_INC(p->goal, p->goal_offset);
    }

    ai_look_for_weapon(p);
    ai_walk_move(p);
    ai_yoke_near(p);
    ai_guard_wait(p);
}

void ai_rifle_guard(Enemy *p)
{
    f32 distance;

    distance = vec_distance_xz_squared(&p->position, &p->home);
    if (distance < 25600.0f || (p->end_pose <= 0 && random_range(0, 1000) < 10)) {
        ai_attack(p);
    }
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_MOVE) {
        if (camera.target == p->id) {
            p->goal = p->home;
            p->ai_state = AI_MOVE;
        } else if (distance < 14400.0f && p->fear < ai_fear_limit * 2) {
            p->goal = player_position;
            p->goal.x += player_direction.x * 60.0f;
            p->goal.z += player_direction.z * 60.0f;
            p->ai_state = AI_MOVE;
        } else {
            p->goal = p->home;
            p->ai_state = AI_NIGE;
        }
        VEC_INC_BY(p->goal, player_direction, 60.0f);
    }

    ai_look_for_weapon(p);
    ai_rifle_move(p);
    ai_yoke_rifle(p);
    ai_rifle_wait(p);
}

void ai_guard_wide(Enemy *p)
{
    guard_home(p, 80, 300);
}

void ai_stand(Enemy *p)
{
    if (p->age < 300) {
        p->age = 300;
    }
    ai_attack(p);
    ai_look_for_weapon(p);
    ai_walk_move(p);
    ai_guard_wait(p);
}

void ai_launcher_guard(Enemy *p)
{
    if (RIDES_VEHICLE(p)) {
        mat_push_unit();
        translate(&p->parent->position);
        mat_multiply(&((Vehicle *)p->parent)->matrix);
        mat_apply(p->home, &p->position);
        VEC_INC(p->position, p->parent->velocity);
        p->velocity = p->parent->velocity;
        p->ai_vector = p->velocity;
        mat_pop();
        ai_attack(p);
        ai_guard_wait(p);
        if (((Vehicle *)p->parent)->health <= 0) {
            enemy_die(p);
        }
    } else {
        p->goal = p->home;
        ai_attack(p);
        ai_walk_move(p);
        ai_guard_wait(p);
    }
}

void ai_hunt_people(Enemy *p)
{
    Vec way;

    ai_attack(p);
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_MOVE) {
        if (civilian_list) {
            way = civilian_list->position;
            VEC_DEC(way, p->position);
            vec_normalize(&way, &way);
            p->goal = civilian_list->position;
            VEC_INC_BY(p->goal, way, -10.0f);
        } else {
            p->goal = p->home;
        }
        p->ai_state = AI_MOVE;
    }
    ai_look_for_weapon(p);
    ai_walk_move(p);
    ai_guard_wait(p);
}

/* The steps of an enemy that jumps on the aircraft of the players (Enemy.now_mode). */
enum {
    CLING_NONE,
    CLING_LEAP_START,
    CLING_LEAP,
    CLING_HOLD,
    CLING_STRIKE
};

void ai_cling(Enemy *p)
{
    Vec offset = { 0.0f, -12.0f, 14.0f };
    f32 distance;

    p->motion_stretch = 1.0f;
    mat_push_unit();
    mat_rotate_y(camera.rotation.y);
    mat_rotate_x(camera.rotation.x / 2);
    mat_apply(offset, &offset);
    mat_pop();

    switch (p->now_mode) {
    case CLING_LEAP: {
        Vec way;

        way = player_position;
        VEC_INC(way, offset);
        VEC_DEC(way, p->position);
        distance = vec_length(&way);
        if (distance < 10.0f) {
            p->jump_speed = 0.0f;
            p->now_mode = CLING_HOLD;
        }
        way = vec_unit(&way);
        distance += 10.0f;
        distance /= 20.0f;
        VEC_INC_BY(p->position, way, distance);
        VEC_INC(p->position, player_velocity);
        p->position.y += p->jump_speed;
        p->jump_speed *= 0.9;
        p->ai_vector = vec_zero;
        p->velocity = vec_zero;
        break;
    }
    case CLING_HOLD:
        p->position = player_position;
        p->motion_stretch = 1.0f;
        VEC_INC(p->position, offset);
        p->ai_vector = vec_zero;
        p->velocity = player_velocity;
        if (p->motion == MOTION_CLING) {
            p->now_mode = CLING_STRIKE;
        } else {
            motion_start(p, MOTION_CLING);
        }
        break;
    case CLING_STRIKE:
        p->position = player_position;
        VEC_INC(p->position, offset);
        p->ai_vector = vec_zero;
        p->velocity = player_velocity;
        p->motion_stretch = 1.0f;
        if (p->end_pose <= 0) {
            if (active_player_count > 0) {
                if (MOTION_FLAGS(p) & MF_AIM) {
                    if (p->motion == MOTION_CLING_STRIKE_LEFT) {
                        player_damage_side(1);
                        motion_start(p, MOTION_CLING_STRIKE_LEFT_END);
                    } else {
                        player_damage_side(0);
                        motion_start(p, MOTION_CLING_STRIKE_RIGHT_END);
                    }
                } else {
                    if (random_range(0, 10) < 5) {
                        motion_start(p, MOTION_CLING_STRIKE_LEFT);
                    } else {
                        motion_start(p, MOTION_CLING_STRIKE_RIGHT);
                    }
                }
            } else {
                motion_start(p, MOTION_CLING);
            }
        }
        break;
    }

    cling_time += 2;
    p->ai_state = AI_ATTACK;
}

void ai_leap_on_player(Enemy *p)
{
    Vec front = { 0.0f, 0.0f, 1.0f };
    f32 facing;

    mat_push_unit();
    rotate_y(p->rotation.y);
    mat_apply(front, &front);
    mat_pop();
    facing = vec_dot(&front, &player_direction);

    switch (p->now_mode) {
    case CLING_NONE:
        if (facing < 0.0f && cling_time == 0 && p->on_screen && p->distance > 50.0f && p->distance < 100.0f
            && camera_sees_center(&p->center)) {
            p->now_mode = CLING_LEAP_START;
            p->ai_count = 0;
            cling_time += 2;
            return;
        }

        p->ai_count = 0;
        p->now_mode = CLING_NONE;
        p->goal = player_position;
        VEC_INC_BY(p->goal, player_direction, 120.0f);
        if (p->end_pose <= 0) {
            p->goal_offset.x = random_range(-60, 60);
            p->goal_offset.z = random_range(-60, 60);
        }
        VEC_INC(p->goal, p->goal_offset);
        ai_yoke_flip(p);
        if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
            p->ai_state = AI_MOVE;
        }
        ai_creep_move(p);
        ai_creep_wait(p);
        return;
    case CLING_LEAP_START:
        cling_time += 2;
        p->motion_stretch = 1.0f;
        if (p->motion != MOTION_LEAP_ON) {
            motion_start(p, MOTION_LEAP_ON);
        } else if (++p->ai_count > 12) {
            p->ai_count = 0;
            p->now_mode = CLING_LEAP;
            p->jump_speed = 4.0f;
        }
        return;
    }
    ai_cling(p);
}

void ai_fly_on_player(Enemy *p)
{
    if (p->now_mode == CLING_NONE) {
        if (cling_time == 0 && p->on_screen && p->distance > 10.0f && p->distance < 400.0f
            && camera_sees_center(&p->center)) {
            motion_start(p, MOTION_LEAP_ON);
            cling_time += 2;
            p->now_mode = CLING_LEAP;
            p->ai_count = 0;
            return;
        }

        p->ai_count = 0;
        p->now_mode = CLING_NONE;
        p->goal = player_position;
        p->goal.x += player_direction.x * 30.0f;
        p->goal.z += player_direction.z * 30.0f;
        if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
            p->ai_state = AI_MOVE;
        }
        ai_fly_move(p);
        ai_fly_wait(p);
        return;
    }
    ai_cling(p);
}

void ai_slide(Enemy *p)
{
    if (p->age < 80) {
        p->age = 80;
    }
    ai_attack(p);
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_MOVE || p->ai_state == AI_NIGE) {
        if (p->end_pose <= 0) {
            p->goal_offset.x = random_range(-80, 80);
            p->goal_offset.z = random_range(-80, 80);
        }
        if (camera.target == p->id) {
            p->goal = p->home;
            p->goal.x += p->goal_offset.x / 2.0f;
            p->goal.z += p->goal_offset.z / 2.0f;
        } else {
            p->goal = player_position;
            p->goal.x += player_direction.x * 200.0f + p->goal_offset.x;
            p->goal.z += player_direction.z * 200.0f + p->goal_offset.z;
        }
        p->ai_state = AI_MOVE;
    }
    ai_slide_move(p);
    ai_slide_wait(p);
}

void ai_slide_home(Enemy *p)
{
    if (p->age < 80) {
        p->age = 80;
    }
    p->angry = 1000;
    if (p->motion == MOTION_SLIDE_LOW) {
        p->frame_time = 0.0f;
        p->end_pose = 0;
    }
    ai_attack(p);
    p->goal = p->home;
    p->ai_vector = p->home;
    VEC_DEC(p->ai_vector, p->position);
    p->ai_vector.y = 0.0f;
    if (vec_length_squared(&p->ai_vector) < 100.0f) {
        p->ai_vector = vec_zero;
    }
    VEC_DIVIDE(p->ai_vector, 16.0f);
    ai_slide_wait(p);
}

void ai_vehicle_walk(Enemy *p)
{
    if (RIDES_VEHICLE(p)) {
        mat_push_unit();
        translate(&p->parent->position);
        mat_multiply(&((Vehicle *)p->parent)->matrix);
        VEC_DEC(p->home, p->ground_velocity);
        mat_apply(p->home, &p->goal);
        mat_pop();
        ai_attack(p);
        ai_vehicle_move(p);
        ai_guard_wait(p);
        if (p->grounded == 0) {
            if (p->ai_count++ > 20) {
                p->modes[0] = AI_MODE_VEHICLE_SLIP_OFF;
            }
        } else {
            p->ai_count = 0;
        }
    } else {
        ai_guard(p);
    }
}

void ai_vehicle_slip_off(Enemy *p)
{
    if (RIDES_VEHICLE(p) && p->grounded) {
        Vec offset = { -0.15f, 0.0f, 0.0f };

        mat_push_unit();
        rotate_y(p->parent->rotation.y);
        mat_apply(offset, &offset);
        mat_pop();
        VEC_INC(p->velocity, offset);
    } else {
        enemy_die(p);
    }
    if (MOTION_FLAGS(p) & MF_FLY) {
        p->flags |= ACTOR_REMOVE;
    }
}

void ai_vehicle_fixed(Enemy *p)
{
    if (RIDES_VEHICLE(p)) {
        mat_push_unit();
        translate(&p->parent->position);
        mat_multiply(&((Vehicle *)p->parent)->matrix);
        mat_apply(p->home, &p->goal);
        p->position = p->goal;
        mat_pop();
    }
    ai_guard_wait(p);
}

void ai_fly_ahead(Enemy *p)
{
    Vec goal;
    f32 distance;

    ai_attack(p);
    if (camera.target == p->id) {
        p->goal = p->home;
    } else {
        VEC_SUB(goal, camera.aim, player_position);
        goal = vec_unit(&goal);
        if (p->on_screen == 0 || p->ai_state != AI_ATTACK) {
            distance = 300.0f;
        } else {
            distance = 50.0f;
        }
        VEC_MUL(goal, goal, distance);
        VEC_INC(goal, player_position);
        p->goal = goal;
        p->goal.y = player_position.y - 5.0f;
    }
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
        p->ai_state = AI_MOVE;
    }
    ai_fly_move(p);
    ai_fly_wait(p);
}

void ai_fly_free(Enemy *p)
{
    Vec goal;
    f32 spread;
    f32 distance;

    ai_attack(p);
    spread = 1.0f;
    goal = camera.aim;
    VEC_DEC(goal, player_position);
    goal.y /= 8.0f;
    goal = vec_unit(&goal);
    if (MOTION_FLAGS(p) & MF_AIM) {
        switch (random_range(0, 7)) {
        case 0:
        case 1:
        case 2:
        case 3:
            spread = 0.4f;
            distance = 60.0f;
            break;
        case 4:
        case 5:
            spread = 1.0f;
            distance = 120.0f;
            break;
        default:
            spread = 0.2f;
            distance = 40.0f;
            break;
        }
    } else if (MOTION_FLAGS(p) & MF_RECOIL) {
        if (p->time * 3 < p->length * 2) {
            distance = 80.0f;
        } else {
            distance = -40.0f;
        }
    } else {
        distance = 60.0f;
    }
    VEC_MUL(goal, goal, distance);
    if (p->ai_state == AI_ATTACK) {
        VEC_INC_BY(goal, player_position, 0.8);
        VEC_INC_BY(goal, p->home, 0.2);
    } else {
        VEC_INC_BY(goal, player_position, 0.5);
        VEC_INC_BY(goal, p->home, 0.5);
    }
    if (p->end_pose <= 0) {
        p->goal_offset.x = random_range(-80, 80);
        p->goal_offset.z = random_range(-80, 80);
        if (MOTION_FLAGS(p) & MF_AIM) {
            VEC_MUL(p->goal_offset, p->goal_offset, spread);
        }
    }
    VEC_INC(goal, p->goal_offset);
    p->goal = goal;
    p->goal.y -= 30.0f;
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
        p->ai_state = AI_MOVE;
    }
    ai_fly_move(p);
    ai_fly_wait(p);
}

void ai_fly_far_free(Enemy *p)
{
    Vec goal;
    f32 spread;
    f32 distance;

    ai_attack(p);
    spread = 1.0f;
    goal = camera.aim;
    VEC_DEC(goal, player_position);
    goal.y /= 8.0f;
    goal = vec_unit(&goal);
    if (MOTION_FLAGS(p) & MF_AIM) {
        switch (random_range(0, 7)) {
        case 0:
        case 1:
        case 2:
        case 3:
            spread = 0.4f;
            distance = 60.0f;
            break;
        case 4:
        case 5:
            spread = 0.7f;
            distance = 100.0f;
            break;
        default:
            spread = 0.3f;
            distance = 30.0f;
            break;
        }
    } else if (MOTION_FLAGS(p) & MF_RECOIL) {
        distance = 120.0f;
    } else {
        distance = 180.0f;
    }
    VEC_MUL(goal, goal, distance);
    if (p->ai_state == AI_ATTACK) {
        VEC_INC_BY(goal, player_position, 0.8);
        VEC_INC_BY(goal, p->home, 0.2);
    } else {
        VEC_INC_BY(goal, player_position, 0.5);
        VEC_INC_BY(goal, p->home, 0.5);
    }
    if (p->end_pose <= 0) {
        p->goal_offset.x = random_range(-70, 70);
        p->goal_offset.z = random_range(-70, 70);
        if (MOTION_FLAGS(p) & MF_AIM) {
            VEC_MUL(p->goal_offset, p->goal_offset, spread);
        }
    }
    VEC_INC(goal, p->goal_offset);
    p->goal = goal;
    p->goal.y -= 10.0f;
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
        p->ai_state = AI_MOVE;
    }
    ai_fly_move(p);
    ai_fly_wait(p);
}

void ai_follow(Enemy *p)
{
    Enemy *leader;

    ai_attack(p);
    leader = (Enemy *)actor_find(p->leader);
    if (leader) {
        p->goal = leader->position;
        if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
            p->ai_state = AI_MOVE;
        }
    } else {
        p->leader = 0;
        p->modes[0] = p->modes[1];
        p->modes[1] = p->modes[2];
    }
    ai_fly_move(p);
    ai_fly_wait(p);
}

void ai_air_bike_free(Enemy *p)
{
    Vec unused;
    f32 distance;

    ai_attack(p);
    if (camera.target == p->id) {
        p->goal = p->home;
        if (p->goal.y > player_position.y) {
            p->goal.y = player_position.y;
        }
    } else {
        if (p->on_screen == 0 || p->ai_state != AI_ATTACK) {
            distance = 200.0f;
        } else {
            distance = 50.0f;
        }
        p->goal = player_position;
        VEC_INC_BY(p->goal, player_direction, distance);
        p->goal.y = player_position.y - 50.0f;
    }
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
        p->ai_state = AI_MOVE;
    }
    ai_air_bike_move(p);
    ai_air_bike_wait(p);
}

void ai_air_bike_beside_camera(Enemy *p)
{
    s32 distance;

    ai_attack(p);
    if (path_target) {
        if (p->end_pose <= 0) {
            p->goal_offset.x += random_range(-20, 20);
            p->goal_offset.z += random_range(-20, 20);
            p->goal_offset.y += random_range(-20, 10);
        }
        p->goal = *path_target;
        VEC_INC(p->goal, p->goal_offset);
        distance = p->on_screen ? 50 : 100;
        if (MOTION_FLAGS(p) & (MF_AIM | MF_RECOIL)) {
            p->goal = player_position;
        }
        p->goal.x += player_direction.x * distance;
        p->goal.z += player_direction.z * distance;
        if (p->goal.y > player_position.y) {
            p->goal.y = player_position.y;
        }
    }
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
        p->ai_state = AI_MOVE;
    }
    ai_air_bike_move(p);
    ai_air_bike_wait(p);
}

void ai_air_bike(Enemy *p)
{
    if (path_target) {
        ai_air_bike_beside_camera(p);
    } else {
        ai_air_bike_free(p);
    }
}

void ai_water_bike_free(Enemy *p)
{
    Vec unused;
    f32 distance;

    ai_attack(p);
    if (camera.target == p->id) {
        p->goal = p->home;
        p->ground_velocity.y = 80.0f;
    } else {
        if (p->on_screen == 0 || p->ai_state != AI_ATTACK) {
            distance = 200.0f;
        } else {
            distance = 50.0f;
        }
        p->goal = player_position;
        VEC_INC_BY(p->goal, player_direction, distance);
        p->ground_velocity.y = 90.0f;
    }
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
        p->ai_state = AI_MOVE;
    }
    ai_water_bike_move(p);
    ai_water_bike_wait(p);
}

void ai_water_bike_beside_camera(Enemy *p)
{
    s32 distance;

    ai_attack(p);
    if (path_target) {
        if (p->end_pose <= 0) {
            p->goal_offset.x += random_range(-20, 20);
            p->goal_offset.z += random_range(-20, 20);
            p->goal_offset.y += random_range(-20, 10);
        }
        p->goal = *path_target;
        VEC_INC(p->goal, p->goal_offset);
        distance = p->on_screen ? 50 : 80;
        if (MOTION_FLAGS(p) & (MF_AIM | MF_RECOIL)) {
            VEC_INC(p->goal, player_position);
            VEC_DIVIDE(p->goal, 2.0f);
        }
        p->goal.x += player_direction.x * distance;
        p->goal.z += player_direction.z * distance;
        p->ground_velocity.y = 90.0f;
    }
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
        p->ai_state = AI_MOVE;
    }
    ai_water_bike_move(p);
    ai_water_bike_wait(p);
}

void ai_water_bike(Enemy *p)
{
    f32 speed;

    if (path_target) {
        ai_water_bike_beside_camera(p);
    } else {
        ai_water_bike_free(p);
    }
    p->ai_vector.y = p->velocity.y;
    if (p->position.y < 83.5) {
        p->velocity.y += 0.05;
        p->velocity.y *= 0.9;
    } else if (p->position.y < 85.5) {
        if (p->velocity.y < 0.0f) {
            p->velocity.y -= gravity;
        } else {
            speed = FAST_SQRT(p->velocity.x * p->velocity.x + p->velocity.z * p->velocity.z);
            p->velocity.y += (speed + 1.0f) * 0.05 / 3.0;
        }
        p->velocity.y *= 0.95;
    } else {
        p->velocity.y -= gravity;
    }
}

Vec formation_places[8] = {
    { 0.0f, 0.0f, 0.0f },
    { -30.0f, 0.0f, -20.0f },
    { 30.0f, 0.0f, -20.0f },
    { -60.0f, 0.0f, -20.0f },
    { -60.0f, 0.0f, -20.0f },
    { -90.0f, 0.0f, -40.0f },
    { 90.0f, 0.0f, -40.0f },
    { 0.0f, 20.0f, -60.0f },
};

void ai_fly_formation(Enemy *p)
{
    Enemy *other;
    s32 place;
    s32 distance;

    ai_attack(p);
    if (path_target) {
        if (p->ai_count++ == 0) {
            place = 0;
            for (other = enemy_list; other; other = other->older) {
                if (other == p) {
                    break;
                }
                place++;
            }
            place &= 7;
            mat_push_unit();
            rotate_y(enemy_formation_angle);
            mat_apply(formation_places[place], &p->goal_offset);
            mat_pop();
        } else if (p->ai_count > p->index + 180) {
            p->ai_count = 0;
        }
        p->goal = *path_target;
        VEC_INC(p->goal, p->goal_offset);
        if (p->on_screen) {
            distance = 30;
        } else {
            distance = 80;
        }
        if (MOTION_FLAGS(p) & (MF_AIM | MF_RECOIL)) {
            p->goal = player_position;
        }
        p->goal.x += player_direction.x * distance;
        p->goal.z += player_direction.z * distance;
        if (p->goal.y > player_position.y) {
            p->goal.y = (p->goal.y + player_position.y) / 2.0f;
        }
    }
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
        p->ai_state = AI_MOVE;
    }
    ai_fly_move(p);
    ai_fly_wait(p);
}

void ai_fly(Enemy *p)
{
    if (path_target) {
        ai_fly_formation(p);
    } else {
        ai_fly_free(p);
    }
}

void ai_fly_far(Enemy *p)
{
    if (path_target) {
        ai_fly_formation(p);
    } else {
        ai_fly_far_free(p);
    }
}

void ai_flyer_on_ground(Enemy *p)
{
    f32 speed;

    if (enemy_count(ENEMY_COUNT_ALIVE) <= 2 || p->age > 1200 || (p->age > 60 && camera_path_target_velocity)) {
        p->type = ENEMY_JET_PACK;
        p->motion_stretch = 1.0f;
        motion_start(p, MOTION_FLYER_TAKE_OFF);
        p->modes[0] = enemy_kinds[p->type].mode;
        p->hit_motions = enemy_kinds[p->type].hit_motions;
        return;
    }
    if (p->end_pose <= 0) {
        p->goal = p->home;
        p->goal.x += random_range(-80, 80);
        p->goal.z += random_range(-80, 80);
    }
    p->ai_state = AI_MOVE;
    ai_walk_steer(p, 1.0f);
    if (READY(p)) {
        speed = vec_length(&p->ai_vector);
        if (!(speed < 0.2)) {
            p->motion_stretch = 0.9 / speed;
            LIMIT_MOTION_TIME(0.5, 2.0f)
            motion_start(p, MOTION_FLYER_RUN);
        }
    }
    ai_guard_wait(p);
}

void ai_boss_rider(Enemy *p)
{
    if (p->parent) {
        if (p->now_mode != 0) {
            Vec behind = { 0.0f, 0.0f, -100.0f };

            ai_attack(p);
            mat_push_unit();
            mat_rotate_yxz(&p->parent->rotation);
            mat_apply(behind, &behind);
            mat_pop();
            VEC_INC(behind, p->parent->position);
            p->goal = player_position;
            VEC_INC_BY(p->goal, player_direction, 40.0f);
            VEC_SCALE(p->goal, 2.0f);
            VEC_INC(p->goal, behind);
            VEC_DIVIDE(p->goal, 3.0f);
            if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
                p->ai_state = AI_MOVE;
            }
            ai_fly_move(p);
            ai_fly_wait(p);
        } else {
            ai_guard_wait(p);
            if (p->parent) {
                mat_push_unit();
                translate(&p->parent->position);
                mat_rotate_yxz(&p->parent->rotation);
                mat_apply(p->goal_offset, &p->position);
                p->velocity = p->parent->velocity;
                mat_pop();
                if (((Boss *)p->parent)->work == 0) {
                    p->now_mode = 1;
                    p->frame_time = 0.0f;
                }
            }
        }
        if (((Boss *)p->parent)->life <= 0) {
            p->life = 0;
            enemy_die(p);
        }
    }
}

void ai_pilot(Enemy *p)
{
    Vec way;
    Vec unused;
    Enemy *other;
    f32 amount;
    f32 speed;
    f32 old_speed;
    s32 range;

    way.x = -sin_angle(p->rotation.y);
    way.y = 0.0f;
    way.z = cos_angle(p->rotation.y);
    if (vec_dot(&player_direction, &way) < 0.0f) {
        p->ai_count2++;
    } else {
        p->ai_count /= 2;
    }

    if (path_target) {
        p->ground_velocity = *path_target;
    } else {
        if (camera.target == p->id) {
            p->goal = p->home;
            p->goal.y = player_position.y - 15.0f;
        } else {
            p->ai_count += 256;
            range = (sin_angle(p->ai_count) + 2.0f) * 40.0f + 80.0f;
            p->goal = player_position;
            VEC_INC_BY(p->goal, player_direction, range);
            p->goal.y = player_position.y - 15.0f;
        }
        p->goal.x += player_direction.x * 150.0f;
        p->goal.z += player_direction.z * 150.0f;
    }
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_NIGE) {
        p->ai_state = AI_MOVE;
    }

    if ((p->index & 3) == ((frame_count + 4) & 3)) {
        if (p->ai_state == AI_MOVE || p->ai_state == AI_NIGE || p->ai_state == AI_WAIT
                || p->ai_state == AI_ATTACK) {
            VEC_SUB(way, p->goal, p->position);
            amount = vec_normalize(&way, &way);
            if (amount < 60.0f) {
                amount /= 8.0f;
            } else if (amount < 100.0f) {
                amount /= 4.0f;
            } else {
                amount /= 2.0f;
            }
            amount /= 20.0f;
            if (amount > 2.0f) {
                amount = 2.0f;
            }
            if (p->on_screen == 0) {
                amount *= 2.0f;
            }
            if (p->id != camera.target) {
                amount *= 0.7f;
            }
            way.y /= 8.0f;
            VEC_MUL(p->ai_vector, way, amount);
        } else {
            p->ai_vector = vec_zero;
        }

        for (other = enemy_list; other; other = other->older) {
            if (p != other) {
                if (p->parent && p->parent->id == p->id) {
                    continue;
                }
                amount = enemy_distances[p->index][other->index];
                if (amount < 3600.0f) {
                    amount = vec_distance_xz_squared(&p->position, &other->position);
                    if (p->fear > 5) {
                        p->fear -= 80;
                    }
                    if (amount < 1600.0f) {
                        VEC_SUB(way, p->center, other->center);
                        way.y = 0.0f;
                        way = vec_unit(&way);
                        VEC_INC_BY(p->ai_vector, way, 0.5);
                        if (p->ai_state == AI_NOMOVE) {
                            p->ai_state = AI_MOVE;
                        }
                    }
                }
            }
        }

        p->ai_vector.x += p->push.x * 5.0f;
        p->ai_vector.z += p->push.z * 5.0f;
        p->ai_vector.y += p->push.y * 0.5;
        ai_fly_avoid_walls(p);
        p->ai_vector.x *= 0.5;
        p->ai_vector.z *= 0.5;
        p->ai_vector.y *= 0.2;
    }

    speed = vec_length(&p->ai_vector);
    old_speed = vec_length(&p->velocity);
    if (READY(p)) {
        p->motion_stretch = 1.0f;
        if (p->spin.y < -0.02) {
            motion_start(p, MOTION_PILOT_RIGHT);
        } else if (p->spin.y < 0.02) {
            if (speed > old_speed * 2.0f) {
                motion_start(p, MOTION_PILOT_FAST);
            } else {
                motion_start(p, MOTION_PILOT);
            }
        } else {
            motion_start(p, MOTION_PILOT_LEFT);
        }
    }
    if (p->end_pose <= 0) {
        p->motion_stretch = 1.0f;
        p->ai_state = AI_WAIT;
        motion_start(p, MOTION_PILOT);
    }
}

void ai_passenger(Enemy *p)
{
    if (p->parent && p->parent->kind == ACTOR_ENEMY) {
        if (((Enemy *)p->parent)->life <= 0) {
            p->life = 0;
            enemy_total_add(ENEMY_KILLED);
            enemy_die(p);
            p->parent = 0;
            return;
        }
        p->position = p->parent->position;
        p->velocity = p->parent->velocity;
        p->spin = p->parent->spin;
        p->rotation.x = p->parent->rotation.x;
        p->rotation.y = p->parent->rotation.y;
        p->rotation.z = p->parent->rotation.z;
    }

    ai_attack(p);
    if (p->end_pose <= 0) {
        p->motion_stretch = 1.0f;
        p->ai_state = AI_WAIT;
        motion_start(p, MOTION_PASSENGER);
    }
}

void ai_runaway(Enemy *p)
{
    Vec way;
    f32 distance;
    f32 speed;

    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_MOVE || p->ai_state == AI_NIGE) {
        if (p->fear < ai_fear_limit) {
            p->ai_state = AI_MOVE;
            if (p->end_pose <= 0) {
                p->goal = p->home;
                p->goal.x += random_range(-60, 60);
                p->goal.z += random_range(-60, 60);
            }
        } else {
            distance = p->distance * 0.8;
            VEC_MUL(way, player_direction, distance);
            VEC_INC(way, player_position);
            VEC_DEC(way, p->position);
            way.y = 0.0f;
            way = vec_unit(&way);
            VEC_SCALE(way, 80.0f);
            VEC_SUB(p->goal, p->position, way);
            p->ai_state = AI_NIGE;
        }
    }

    ai_walk_steer(p, 0.8f);
    if (READY(p)) {
        speed = vec_length(&p->ai_vector);
        if (!(speed < 0.1)) {
            if (p->ai_state == AI_NIGE) {
                p->motion_stretch = 0.8 / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_RUNAWAY_RUN);
            } else if (p->ai_state == AI_LOOKFORWEAPON) {
                p->motion_stretch = 1.0f / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_RUN_FOR_WEAPON);
            } else if (speed < 0.6) {
                p->motion_stretch = 0.5 / (speed + 0.2);
                LIMIT_MOTION_TIME(0.4, 1.5)
                motion_start(p, MOTION_RUNAWAY_WALK);
            } else {
                p->motion_stretch = 0.9 / speed;
                LIMIT_MOTION_TIME(0.5, 2.0f)
                motion_start(p, MOTION_RUNAWAY_RUN);
            }
        }
    }

    if (p->end_pose <= 0) {
        p->motion_stretch = 500.0 / (p->fear + 500);
        motion_start(p, MOTION_RUNAWAY_WAIT);
    }
    if (p->age > 7200) {
        enemy_die(p);
    }
}

void ai_fall(Enemy *p)
{
    if (p->motion != MOTION_FALL) {
        motion_set(p, MOTION_FALL);
    }
    if (++p->ai_count > 20) {
        p->modes[0] = p->modes[1];
        p->modes[1] = p->modes[2];
        p->ai_count = 0;
    }
}

void ai_land(Enemy *p)
{
    p->ai_vector = vec_zero;
    if (p->grounded) {
        p->modes[0] = p->modes[1];
        p->modes[1] = p->modes[2];
        p->motion_stretch = 1.0f;
        motion_start(p, MOTION_GET_UP);
    }
}

void ai_swim(Enemy *p)
{
    s32 angle;
    f32 limit;

    if (p->ground && p->ground != GROUND_WATER) {
        p->modes[0] = AI_MODE_SHORE;
        motion_start(p, MOTION_FALL);
        return;
    }
    if (p->age < 500) {
        p->age = 500;
    }

    limit = gravity * -95.0f;
    if (p->velocity.y <= limit) {
        p->velocity.y = limit;
    }
    p->velocity.x *= 1.01;
    p->velocity.z *= 1.01;

    if (p->position.y <= 50.0f) {
        if (p->on_screen && p->distance < 400.0f) {
            if (p->distance < 120.0f) {
                angle = random_range(-ANGLE_DEG(45), ANGLE_DEG(45))
                      + random_range(-ANGLE_DEG(45), ANGLE_DEG(45));
                mat_push_unit();
                rotate_y(angle);
                mat_apply(p->velocity, &p->velocity);
                mat_pop();
                p->position.y = 50.7f;
            } else {
                Vec way;

                p->position.y = 50.5f;
                way = player_position;
                VEC_DEC(way, p->position);
                way = vec_unit(&way);
                VEC_INC_BY(p->velocity, way, 4.0f);
            }
            p->ai_state = AI_NOMOVE;
            p->angry += 1000;
            p->velocity.y = 1.5f;
        } else {
            p->position.y = 52.0f;
            p->velocity.y = 0.0f;
            p->velocity = player_position;
            VEC_DEC(p->velocity, p->position);
            p->velocity = vec_unit(&p->velocity);
            motion_start(p, MOTION_SWIM);
        }
        {
            Vec way;

            way = p->home;
            VEC_DEC(way, p->position);
            VEC_INC_BY(p->velocity, way, 0.002);
        }
    }

    if (p->position.y < 70.0f) {
        Vec way;

        way = p->velocity;
        way.y = 0.0f;
        way = vec_unit(&way);
        VEC_SCALE(way, 2.0f);
        p->velocity.x = way.x;
        p->velocity.z = way.z;
        if (p->velocity.y > 0.0f) {
            p->velocity.y += 0.08;
        }
    }

    if (p->ai_state == AI_ATTACK || p->velocity.y > 0.0f) {
        ai_attack(p);
        if (p->ai_state != AI_ATTACK && p->velocity.y > 0.0f) {
            p->velocity.y *= 0.9;
        }
    }

    if (p->end_pose <= 0) {
        if (p->position.y < 80.0f) {
            motion_start(p, MOTION_SWIM);
        } else {
            motion_start(p, MOTION_LEAP);
        }
    }
    if (p->position.y >= 80.0f && p->motion == MOTION_SWIM) {
        motion_start(p, MOTION_LEAP);
    }

    {
        Vec probe;
        Vec normal;
        Vec ground;

        probe = p->position;
        VEC_INC_BY(probe, p->velocity, 2.0f);
        probe.y += 50.0f;
        if (ground_below(&probe, -50.0f, FACES_FOR_WALKERS, &normal, &ground) < 0.0f
            && last_hit_side != AI_SIDE_WATER) {
            VEC_SCALE(p->velocity, -1.0f);
            p->ai_vector = vec_zero;
        }
    }
}

void ai_shore(Enemy *p)
{
    if (!p->ground || p->ground == GROUND_WATER) {
        p->modes[0] = AI_MODE_SWIM;
        return;
    }
    ai_attack(p);
    if (p->ai_state == AI_NOMOVE || p->ai_state == AI_MOVE) {
        p->goal = p->home;
        p->ai_state = AI_MOVE;
        if (p->end_pose <= 0) {
            p->goal.x += random_range(-80, 80);
            p->goal.z += random_range(-80, 80);
        }
    }
    ai_wade_move(p);
    ai_yoke_shore(p);
    ai_shore_wait(p);
}

void ai_float(Enemy *p)
{
    p->velocity = vec_zero;
    p->position = p->home;
    if (p->now_mode == 0 && p->position.y < 300.0f) {
        p->position.y += 0.1;
        if (p->position.y > 300.0f) {
            p->now_mode = 1;
        }
    } else {
        p->position.y -= 0.1;
        if (p->position.y < 200.0f) {
            p->now_mode = 0;
        }
    }
}

void ai_turret(Enemy *p)
{
    Angles angles;
    Vec way;

    if (p->end_pose <= 0) {
        p->motion_stretch = 1.0f;
        motion_start(p, MOTION_TURRET);
        p->ai_state = AI_WAIT;
    }

    p->now_mode = 0;
    if (p->ai_state != AI_YARARE) {
        if (++p->ai_count == 120 || p->ai_count == 150 || p->ai_count == 180) {
            p->now_mode = 1;
        }
        if (p->ai_count > 80) {
            way = player_position;
            VEC_DEC(way, p->position);
            way.y -= 15.0f;
            vec_to_angles(&way, &angles);
            p->ai_count2 = (p->ai_count2 * 3 + angles.x) / 4;
        }
        if (p->ai_count > 180) {
            p->ai_count = 0;
        }
        if (p->unseen_time) {
            p->now_mode = 0;
        }
    }
}

void ai_guard_on_screen(Enemy *p)
{
    if (p->on_screen == 0) {
        p->flags = ACTOR_REMOVE;
    } else {
        ai_guard(p);
    }
}

void ai_empty(void)
{
}

void ai_boss_gunner(Enemy *p)
{
    s32 health;
    f32 speed;

    if (p->parent && p->parent->kind == ACTOR_BOSS) {
        Boss *boss = (Boss *)p->parent;
        Vec offset = { 0.0f, -8.0f, 73.0f };
        Vec push = { 0.0f, 1.5f, 2.0f };

        mat_push_unit();
        rotate_y(boss->rotation.y);
        mat_apply(push, &push);
        mat_pop();
        p->position = boss->position;
        mat_push_unit();
        rotate_y(boss->rotation.y);
        mat_apply(offset, &offset);
        mat_pop();
        VEC_INC(p->position, offset);
        p->velocity = vec_zero;
        p->rotation.x = boss->rotation.x;
        p->rotation.y = boss->rotation.y;
        p->rotation.z = boss->rotation.z;
        p->velocity = vec_zero;

        if (boss->life > 0) {
            health = p->life;
            p->life = enemy_kinds[p->type].life;
            boss->life += (health - p->life) * 10;
        } else {
            p->life = 0;
            p->velocity = push;
            enemy_die(p);
        }
    }

    if (p->end_pose <= 0) {
        speed = 300.0 / (p->age + 300);
        if (p->motion == MOTION_AIR_BIKE_AIM) {
            shot_create(player_position, &p->parts[PART_RIGHT_HAND].muzzle, &p->velocity, SHOT_NORMAL, 0);
            p->motion_stretch = speed;
            motion_start(p, MOTION_AIR_BIKE_RECOIL);
        } else if (p->motion == MOTION_AIR_BIKE_RECOIL) {
            p->motion_stretch = speed;
            motion_start(p, MOTION_AIR_BIKE);
        } else {
            p->motion_stretch = speed;
            motion_start(p, MOTION_AIR_BIKE_AIM);
        }
    }
}

void ai_jump_down(Enemy *p)
{
    p->grounded = 0;
    if (p->ai_count == 0) {
        p->goal_offset = p->position;
        p->jump_velocity = p->velocity;
        p->jump_velocity.y = 0.2f;
        p->home = p->position;
        p->motion_stretch = 1.5f;
        p->ai_state = AI_WAIT;
        motion_start(p, MOTION_JUMP_DOWN);
        p->ai_count2 = random_range(30, 33);
    }
    if (p->ai_count++ < p->ai_count2) {
        p->jump_velocity.x *= 0.6;
        p->jump_velocity.z *= 0.6;
        p->jump_velocity.y -= gravity;
        VEC_INC(p->goal_offset, p->jump_velocity);
        p->position = p->goal_offset;
        return;
    }

    p->home = p->position;
    p->home.z -= 40.0f;
    p->velocity = p->jump_velocity;
    p->ai_count = 0;
    p->age = -100;
    p->modes[0] = AI_MODE_STAND;
}

void ai_vehicle_jumper(Enemy *p)
{
    if (RIDES_VEHICLE(p)) {
        mat_push_unit();
        translate(&p->parent->position);
        mat_multiply(&((Vehicle *)p->parent)->matrix);
        VEC_DEC(p->home, p->ground_velocity);
        mat_apply(p->home, &p->goal);
        p->position = p->goal;
        mat_pop();
        p->motion_stretch = 1.0f;
        if (p->end_pose <= 0) {
            motion_start(p, MOTION_WAIT_KNEEL);
            p->spin.y += random_range(-2, 2) / 500.0;
        }
    } else {
        p->ai_count = 0;
        p->modes[0] = AI_MODE_JUMP_DOWN;
    }
}

void ai_vehicle_ride(Enemy *p)
{
    if (RIDES_VEHICLE(p)) {
        mat_push_unit();
        translate(&p->parent->position);
        mat_multiply(&((Vehicle *)p->parent)->matrix);
        VEC_DEC(p->home, p->ground_velocity);
        mat_apply(p->home, &p->goal);
        p->position = p->goal;
        mat_pop();
        if (p->end_pose <= 0) {
            p->motion_stretch = 1.0f;
            motion_start(p, MOTION_CIVILIAN_CALM);
        }
    }
}

/* The speed over the ground goes to ai_vector, slower with a larger slip. */
#define SLIDE(p, ground, slip) \
    { \
        s32 steps = slip; \
        p->velocity.x = ((p->velocity.x - ground.x) * (steps - 1) + p->ai_vector.x) / steps + ground.x; \
        p->velocity.y = ground.y; \
        p->velocity.z = ((p->velocity.z - ground.z) * (steps - 1) + p->ai_vector.z) / steps + ground.z; \
    }

void enemy_ground_update(Enemy *p)
{
    f32 height;
    Vec from;
    Vec normal;
    Vec ground;
    Vec way;

    if (p->motion) {
        from = p->position;
        from.y += 15.0f;
        height = ground_below(&from, -138.0f, FACES_FOR_ENEMIES, &normal, &ground);
        if (height < 0.0f) {
            if (p->visible && normal.y > 0.5f) {
                f32 plane;
                f32 light_x;
                f32 light_y;
                f32 light_z;
                f32 dot;

                plane = -(normal.x * from.x + (from.y - 138.0f - height) * normal.y + normal.z * from.z);
                light_x = -light.direction.x;
                light_y = -light.direction.y;
                light_z = -light.direction.z;
                if (light_y < 0.0) {
                    light_y = -light_y;
                }
                dot = light_x * normal.x + light_y * normal.y + light_z * normal.z;
                if (dot * dot < 0.01) {
                    p->ground = GROUND_NONE;
                } else {
                    plane = -plane / dot;
                    p->shadow_matrix.turn[0] = 1.0f - light_x * normal.x / dot;
                    p->shadow_matrix.turn[3] = -normal.y * light_x / dot;
                    p->shadow_matrix.turn[6] = -normal.z * light_x / dot;
                    p->shadow_matrix.pos.x = plane * light_x;
                    p->shadow_matrix.turn[1] = -normal.x * light_y / dot;
                    p->shadow_matrix.turn[4] = 1.0f - light_y * normal.y / dot;
                    p->shadow_matrix.turn[7] = -normal.z * light_y / dot;
                    p->shadow_matrix.pos.y = plane * light_y + 0.1;
                    p->shadow_matrix.turn[2] = -normal.x * light_z / dot;
                    p->shadow_matrix.turn[5] = -normal.y * light_z / dot;
                    p->shadow_matrix.turn[8] = 1.0f - light_z * normal.z / dot;
                    p->shadow_matrix.pos.z = plane * light_z;
                    p->ground = last_hit_surface;
                }
                p->altitude = height + 3.0f + 120.0f;
            } else {
                p->ground = GROUND_NONE;
            }
            if (last_hit_surface == GROUND_WATER && !(MOTION_FLAGS(p) & MF_FLY)) {
                height = 0.0f;
            }
        } else {
            p->ground = GROUND_NONE;
        }

        height += 120.0f;
        if (height < 0.0f) {
            if (last_hit_side) {
                if (MOTION_FLAGS(p) & MF_HIT) {
                    enemy_total_add(ENEMY_KILLED);
                }
                enemy_die(p);
            }
            if (!(MOTION_FLAGS(p) & MF_FLY) || p->velocity.y < 0.0f) {
                p->position.y -= height + 3.0f;
                p->center.y -= height + 3.0f;
            }
            if (!(MOTION_FLAGS(p) & MF_FLY)) {
                f32 speed_squared;

                VEC_SUB(way, p->velocity, ground);
                speed_squared = VEC_DOT(way, way);
                if (p->kind == ACTOR_CIVILIAN) {
                    speed_squared *= 4.0f;
                }
                if (p->grounded == 0 && speed_squared >= enemy_fatal_speed) {
                    p->stiff_time = 6;
                    if (MOTION_FLAGS(p) & MF_HIT) {
                        enemy_total_add(ENEMY_KILLED);
                    }
                    enemy_die(p);
                } else {
                    if (MOTION_FLAGS(p) & MF_SLIDE) {
                        SLIDE(p, ground, 32)
                    } else if (MOTION_FLAGS(p) & MF_HIT) {
                        SLIDE(p, ground, 6)
                    } else {
                        s32 slip;

                        if (MOTION_FLAGS(p) & (MF_AIM | MF_HALF_SLIP)) {
                            slip = enemy_kinds[p->type].slip / 2;
                        } else {
                            slip = enemy_kinds[p->type].slip;
                        }
                        SLIDE(p, ground, slip < 1 ? 1 : slip)
                    }
                    p->ground_velocity = ground;
                    p->grounded = 1;
                }
                if (normal.y < 0.5f) {
                    p->velocity.x += normal.x / 16.0f;
                    p->velocity.z += normal.z / 16.0f;
                }
            }
        } else {
            if (!(MOTION_FLAGS(p) & MF_FLY)) {
                p->velocity.x *= 0.96;
                p->velocity.z *= 0.96;
                p->velocity.y -= gravity;
                if (p->velocity.y < gravity * -100.0f && p->ground == GROUND_NONE) {
                    p->stiff_time = 0;
                    enemy_die(p);
                }
                p->ai_vector = vec_zero;
            }
            p->grounded = 0;
        }

        if (height < 20.0f) {
            if (!(MOTION_FLAGS(p) & MF_FLY)) {
                return;
            }
            if (last_hit_surface == GROUND_WATER) {
                if (height < 3.0f) {
                    if (p->ai_vector.y <= 0.0f) {
                        p->ai_vector.y = 0.0f;
                    }
                    if (p->velocity.y <= 0.0f) {
                        p->velocity.y /= 2.0f;
                    }
                }
            } else {
                if (p->ai_vector.y <= 0.05) {
                    p->ai_vector.y = 0.05f;
                }
                if (p->velocity.y <= 0.0f) {
                    p->velocity.y /= 2.0f;
                }
            }
        }

        if (MOTION_FLAGS(p) & MF_FLY) {
            s32 drag;
            s32 height_drag;

            drag = enemy_kinds[p->type].drag;
            if (drag > 1 && MOTION_FLAGS(p) & (MF_AIM | MF_HIT)) {
                drag /= 2;
            }
            height_drag = drag / 2;
            if (height_drag < 1) {
                height_drag = 1;
            }
            p->ground_velocity = camera_path_target_velocity ? *camera_path_target_velocity : vec_zero;
            p->velocity.x = ((drag - 1) * p->velocity.x + (p->ai_vector.x + p->ground_velocity.x)) / drag;
            p->velocity.y = ((height_drag - 1) * p->velocity.y
                + (p->ai_vector.y + p->ground_velocity.y)) / height_drag;
            p->velocity.z = ((drag - 1) * p->velocity.z + (p->ai_vector.z + p->ground_velocity.z)) / drag;
        }
    }
}

void enemy_move(Enemy *p)
{
    Vec from;
    Vec hit;
    Vec normal;
    Vec wall_velocity;
    Vec way;
    f32 speed_squared;
    f32 strength;

    if (p->motion == MOTION_NONE) {
        return;
    }

    from = p->position;
    from.y += 12.0;
    if (ground_hit_sphere(&from, &p->velocity, 4.0f, FACES_FOR_ENEMIES, &hit, &normal, &wall_velocity)
        && ((MOTION_FLAGS(p) & MF_FLY) || normal.y < 0.5)) {
        p->position = hit;
        p->position.y -= 12.0;
        mat_push_unit();
        mat_rotate_y(p->rotation.y);
        mat_apply(p->body_offset, &way);
        mat_pop();
        VEC_ADD(p->center, p->position, way);

        VEC_SUB(way, p->velocity, wall_velocity);
        speed_squared = VEC_DOT(way, way);
        if (p->kind == ACTOR_CIVILIAN) {
            speed_squared *= 4.0f;
        }
        if (p->state & FIGHTER_DEAD) {
            return;
        }
        if (speed_squared > enemy_fatal_speed) {
            p->stiff_time = 1;
            debris_create(0, 0, 12, &p->center, &vec_zero, &vec_zero, 2.0f);
            if (MOTION_FLAGS(p) & MF_HIT) {
                enemy_total_add(ENEMY_KILLED);
            }
            enemy_die(p);
            return;
        }

        if (!(MOTION_FLAGS(p) & MF_FLY)) {
            normal.y = 0.0f;
            normal = vec_unit(&normal);
        }
        {
            Vec speed;

            speed = p->velocity;
            VEC_DEC(speed, wall_velocity);
            strength = -vec_dot(&speed, &normal) * 1.2 + 0.5;
        }
        VEC_INC_BY(p->velocity, normal, strength);
        p->position.x += normal.x / 4.0f;
        p->position.z += normal.z / 4.0f;
        p->center.x += normal.x / 4.0f;
        p->center.z += normal.z / 4.0f;
        p->ai_vector = vec_zero;
        if (MOTION_FLAGS(p) & MF_FLY) {
            p->velocity.y += 0.15;
            p->ai_vector.y += 0.2;
        }
        p->ai_vector.x += normal.x / 2.0f;
        p->ai_vector.z += normal.z / 2.0f;
        p->fear = p->fear / 2;
        p->angry += 800;
        p->end_pose = 0;
        p->ai_state = AI_WAIT;
        p->push = normal;
        p->push_time = 80;
        return;
    }

    VEC_INC(p->position, p->velocity);
    VEC_INC(p->center, p->velocity);
}

void ai_update(Enemy *p)
{
    p->old_center = p->center;
    if (!(enemy_kinds[p->type].flags & KIND_NOT_MOVED)) {
        enemy_move(p);
        enemy_ground_update(p);
    }
    VEC_INC(p->goal, p->ground_velocity);
    VEC_INC(p->home, p->ground_velocity);
    motion_run(p);

    enemy_move_draw(p);
    if (p->breaking != 0 && enemy_parts_break_run(p->parts) == 0) {
        p->breaking = 0;
    }
    VEC_INC(p->aim, p->aim_velocity);

    if (MOTION_FLAGS(p) & MF_HIT) {
        VEC_SCALE(p->ai_vector, 0.8);
        p->ai_state = AI_YARARE;
    } else if (!(MOTION_FLAGS(p) & MF_LOCKED)) {
        p->ai_state = AI_NOMOVE;
    }
    if (MOTION_FLAGS(p) & MF_STILL) {
        p->ai_vector = vec_zero;
    } else if (MOTION_FLAGS(p) & MF_LOW) {
        VEC_SCALE(p->ai_vector, 0.5);
    } else if (MOTION_FLAGS(p) & (MF_AIM | MF_FREE | MF_RECOIL)) {
        if (!(MOTION_FLAGS(p) & MF_FLY)) {
            VEC_SCALE(p->ai_vector, 0.7);
        }
    } else if (!(MOTION_FLAGS(p) & MF_TURN_MOVE) && !(MOTION_FLAGS(p) & MF_FLY)) {
        if (p->ai_state != AI_YOKE) {
            VEC_SCALE(p->ai_vector, 0.9);
        } else {
            VEC_SCALE(p->ai_vector, 0.99);
        }
    }

    if (!(p->state & FIGHTER_DEAD)) {
        switch (p->modes[0]) {
        case AI_MODE_NONE:
            ai_none(p);
            break;
        case AI_MODE_GUARD:
            ai_guard(p);
            break;
        case AI_MODE_STAND:
            ai_stand(p);
            break;
        case AI_MODE_FLY_AHEAD:
            ai_fly_ahead(p);
            break;
        case AI_MODE_FLY_FREE:
            ai_fly_free(p);
            break;
        case AI_MODE_FOLLOW:
            ai_follow(p);
            break;
        case AI_MODE_AIR_BIKE_FREE:
            ai_air_bike_free(p);
            break;
        case AI_MODE_VEHICLE_WALK:
            ai_vehicle_walk(p);
            break;
        case AI_MODE_FLY:
            ai_fly(p);
            break;
        case AI_MODE_AIR_BIKE:
            ai_air_bike(p);
            break;
        case AI_MODE_VEHICLE_FIXED:
            ai_vehicle_fixed(p);
            break;
        case AI_MODE_SLIDE:
            ai_slide(p);
            break;
        case AI_MODE_BOSS_RIDER:
            ai_boss_rider(p);
            break;
        case AI_MODE_PILOT:
            ai_pilot(p);
            break;
        case AI_MODE_PASSENGER:
            ai_passenger(p);
            break;
        case AI_MODE_FALL:
            ai_fall(p);
            break;
        case AI_MODE_LAND:
            ai_land(p);
            break;
        case AI_MODE_SLIDE_HOME:
            ai_slide_home(p);
            break;
        case AI_MODE_HUNT_PEOPLE:
            ai_hunt_people(p);
            break;
        case AI_MODE_VEHICLE_SLIP_OFF:
            ai_vehicle_slip_off(p);
            break;
        case AI_MODE_LEAP_ON_PLAYER:
            ai_leap_on_player(p);
            break;
        case AI_MODE_FLY_ON_PLAYER:
            ai_fly_on_player(p);
            break;
        case AI_MODE_SWIM:
            ai_swim(p);
            break;
        case AI_MODE_SHORE:
            ai_shore(p);
            break;
        case AI_MODE_HEAVY:
            alcatraz_boss_run(p);
            break;
        case AI_MODE_GUARD_NEAR:
            ai_guard_near(p);
            break;
        case AI_MODE_GUARD_WIDE:
            ai_guard_wide(p);
            break;
        case AI_MODE_FLOAT:
            ai_float(p);
            break;
        case AI_MODE_TURRET:
            ai_turret(p);
            break;
        case AI_MODE_FLYER_ON_GROUND:
            ai_flyer_on_ground(p);
            break;
        case AI_MODE_RIFLE_GUARD:
            ai_rifle_guard(p);
            break;
        case AI_MODE_WATER_BIKE:
            ai_water_bike(p);
            break;
        case AI_MODE_LAUNCHER_GUARD:
            ai_launcher_guard(p);
            break;
        case AI_MODE_GUARD_ON_SCREEN:
            ai_guard_on_screen(p);
            break;
        case AI_MODE_RUNAWAY:
            ai_runaway(p);
            break;
        case AI_MODE_BOSS_GUNNER:
            ai_boss_gunner(p);
            break;
        case AI_MODE_VEHICLE_RIDE:
            ai_vehicle_ride(p);
            break;
        case AI_MODE_FLY_FAR:
            ai_fly_far(p);
            break;
        case AI_MODE_VEHICLE_JUMPER:
            ai_vehicle_jumper(p);
            break;
        case AI_MODE_JUMP_DOWN:
            ai_jump_down(p);
            break;
        }
    }

    if (p->ai_state == AI_ATTACK) {
        if (MOTION_FLAGS(p) & MF_AIM) {
            aiming_count++;
        }
        if (p->unseen_time > 2) {
            p->aim = player_position;
            p->aim_velocity = vec_zero;
        }
    } else {
        p->shots = p->burst;
        p->attack_style = 0;
        p->aim_time = 0;
    }
    p->aim_velocity = player_velocity;
    VEC_ADD(p->aim, player_position, player_velocity);
    VEC_INC(p->aim, player_drift);
    if (p->ai_state != AI_YOKE && p->ai_state != AI_YARARE) {
        p->angry = p->angry * 0.99;
        if (p->angry < 0) {
            p->angry = 0;
        }
    }
    if (p->ai_state == AI_ATTACK) {
        p->angry = p->angry * 0.95;
    }
    if (p->ai_state == AI_WAIT) {
        p->angry += 30;
    }
    p->fear = p->fear * 0.99;
    if (p->fear < 0) {
        p->fear = 0;
    }
    if (p->id != camera.target) {
        p->fear = p->fear * 0.99;
    }
    if (p->on_screen == 0) {
        p->fear = 0;
    }
    if (p->push_time > 0) {
        p->push_time--;
        VEC_SCALE(p->push, 0.95);
        if (p->push_time <= 0) {
            p->push = vec_zero;
        }
    }
}

void cling_time_update(s32 hit)
{
    if (hit) {
        cling_time = 0;
    } else if (!(game_flags & GAME_STOP_ENEMIES) && cling_time > 0) {
        cling_time--;
    }
    if (cling_time > 50) {
        cling_time = 50;
    }
}

s32 cling_is_active(void)
{
    return cling_time > 40;
}

void ai_attack_pause_update(void)
{
    if (ai_attack_pause > 30000) {
        ai_attack_pause = 30000;
    }
    if (active_player_count > 1) {
        ai_attack_pause *= 0.9;
    } else {
        ai_attack_pause *= 0.95;
    }
}
