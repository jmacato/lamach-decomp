#include "translate.h"
#include "ai.h"
#include "camera.h"
#include "light.h"
#include "pad.h"
#include "task.h"
#include "game.h"
#include "draw.h"
#include "effect.h"
#include "ground.h"
#include "layer.h"
#include "player.h"
#include "ride.h"
#include "shot.h"
#include "sound.h"
#include "stage.h"
#include "text.h"
#include "vector.h"
#include "matrix.h"

enum {
    BOSS_MOTION_STAND = 375,
    BOSS_MOTION_SLIDE = 382,
    BOSS_MOTION_JUMP_SHOT_END = 742,
    BOSS_MOTION_JUMP_SHOT = 743,
    BOSS_MOTION_JUMP = 744,
    BOSS_MOTION_CANNON_SHOT = 751,
    BOSS_MOTION_CANNON_AIM = 753,
    BOSS_MOTION_MISSILE_SHOT = 754,
    BOSS_MOTION_MISSILE_AIM = 756,
    BOSS_MOTION_BEAM_AIM = 757,
    BOSS_MOTION_BEAM_READY = 759,
    BOSS_MOTION_MOVE_BACK = 764,
    BOSS_MOTION_MOVE_FRONT = 765,
    BOSS_MOTION_LAND = 767,
    BOSS_MOTION_FLY = 768,
    BOSS_MOTION_CROUCH = 769,
    BOSS_MOTION_MOVE_RIGHT = 770,
    BOSS_MOTION_MOVE_LEFT = 772,
    BOSS_MOTION_RUSH1 = 775,
    BOSS_MOTION_RUSH1_READY = 776,
    BOSS_MOTION_RUSH2 = 777,
    BOSS_MOTION_RUSH2_READY = 778,
    BOSS_MOTION_CANNON_RISE = 779,
    BOSS_MOTION_MISSILE_RISE = 780,
    BOSS_MOTION_CANNON_HOVER = 782,
    BOSS_MOTION_MISSILE_HOVER = 783,
    BOSS_MOTION_BEAM_HOLD = 784,
    BOSS_MOTION_RECOIL = 786,
    BOSS_MOTION_DEAD = 787,
    BOSS_MOTION_CANNON_THROW = 788,
    BOSS_MOTION_MISSILE_THROW = 789,
    BOSS_MOTION_BEAM_THROW = 790,
    BOSS_MOTION_CANNON_END = 791,
    BOSS_MOTION_MISSILE_END = 792,
    BOSS_MOTION_BEAM_END = 793,
    BOSS_MOTION_DESCEND = 831,
    BOSS_MOTION_ASCEND = 832
};

enum { BOSS_SIDE_NONE = -1, BOSS_SIDE_FRONT, BOSS_SIDE_RIGHT, BOSS_SIDE_BACK, BOSS_SIDE_LEFT };

enum { ATTACK_READY, ATTACK_FIRE, ATTACK_END, ATTACK_STEPS };

enum { SHOOT_FIRST, SHOOT_FIRED, SHOOT_NEXT };

enum {
    WEAPON_NONE,
    WEAPON_CANNON,
    WEAPON_CANNON_LOST,
    WEAPON_MISSILE,
    WEAPON_MISSILE_LOST,
    WEAPON_BEAM
};

enum {
    MODEL_CANNON = 6463,
    MODEL_MISSILE,
    MODEL_BEAM,
    MODEL_LEFT_JETS = 6471,
    MODEL_RIGHT_SHIN = 6474,
    MODEL_RIGHT_JETS = 6480,
    MODEL_LEFT_SHIN = 6483
};

enum {
    LIMIT_CANNON,
    LIMIT_CANNON_DROP,
    LIMIT_MISSILE,
    LIMIT_LUNATIC,
    LIMIT_LAST_PHASE,
    LIMIT_UNUSED,
    LIMIT_DEAD,
    LIMIT_FULL,
    LIMIT_COUNT
};

enum { CHARGE_STOP = -1, CHARGE_DRAW = 0 };

#define GRAVITY (1.0 / 16.81)
#define DIVE_HEIGHT 95.0
#define HOVER_MIN 100.0
#define HOVER_MAX 104.0
#define WING_FRAMES 30

typedef struct {
    Task task;
    Vec position;
    Vec velocity;
    Angles spin;
    s32 model;
    u8 splashed;
    Matrix matrix;
    Vec offset;
    s16 life;
    s16 time;
} Weapon;

typedef struct {
    Task task;
    Matrix matrix;
    Vec position;
    s32 roll;
    s16 life;
    s16 frame;
    u32 frames;
} Flash;

extern s32 alcatraz_boss_side;
extern s32 alcatraz_boss_shots_left;
extern s32 alcatraz_boss_shot_state;
extern s32 alcatraz_boss_charge_time;
extern s32 alcatraz_boss_charge_frame;
extern u16 alcatraz_boss_flash_frames;
extern u16 alcatraz_boss_charge_frames1;
extern u16 alcatraz_boss_charge_frames2;
extern s32 alcatraz_boss_charge_unused;
extern f32 lunatic_dive_sink;
extern f32 lunatic_dive_start;
extern s32 lunatic_last_timer;
extern s32 lunatic_last_step;
extern f32 lunatic_jump_speed;
extern f32 lunatic_height;
extern Vec lunatic_position;
extern Vec lunatic_velocity;
extern s32 lunatic_attack_choice;
extern s32 lunatic_approach_side;
extern f32 heavy_sway;
extern f32 heavy_dive_start;
extern Vec heavy_position;
extern Vec heavy_velocity;
extern Vec heavy_offset;
extern s32 alcatraz_boss_recoil_life;
extern s32 alcatraz_boss_debug_flag;
extern s32 alcatraz_boss_life;
extern s32 alcatraz_boss_life_limits[LIMIT_COUNT];
extern s32 alcatraz_boss_armor_life;
extern s32 lunatic_started;
extern f32 alcatraz_boss_fade_time;
extern f32 alcatraz_boss_light_fade;
extern f32 alcatraz_boss_light_level;
extern s32 alcatraz_boss_aim_weapon;
extern s32 alcatraz_boss_life_bar;
extern s32 alcatraz_boss_invincible;
extern s32 alcatraz_boss_jets_open;
extern void camera_shake_up();
extern void ride_move_fast_to(Vec *);

void alcatraz_boss_charge(Enemy *boss, s32 time);
void alcatraz_boss_debug_print(Enemy *boss);

s32 alcatraz_boss_weapon = WEAPON_NONE;
s32 alcatraz_boss_armor = 1;
f32 alcatraz_boss_last_height = 0.0f;
f32 alcatraz_boss_flame_length = 0.0f;
s32 alcatraz_boss_wing_frame = 0;
s32 alcatraz_boss_flame_frame = 0;
s32 heavy_unused = 0;
s32 heavy_attacks_left = 0;
s32 heavy_special_step = 0;

#define FACE(v, p) (VEC_SUB(v, player_position, p), mat_face_inverse(-(v).x, -(v).y, (v).z))
#define ROTATE(x, y, z) { \
    s32 angle_y = y; \
\
    if ((u16)angle_y) \
        mat_rotate_y((u16)angle_y); \
    if (x) \
        mat_rotate_x(x); \
    if (z) \
        mat_rotate_z(z); \
}

static const s32 shot_motions[4][ATTACK_STEPS] = {
    { 738, 737, 736 },
    { 750, 749, 748 },
    { 735, 734, 733 },
    { 741, 740, 739 },
};
static const s32 flames[16] = {
    330, 331, 332, 333, 334, 335, 336, 337,
    338, 339, 340, 341, 342, 343, 344, 345,
};

#define FLAME(y, z, angle) \
    mat_push(); \
    mat_translate(0.0f, y, z); \
    mat_rotate_x(angle); \
    mat_scale(1.0f, alcatraz_boss_flame_length, 1.0f); \
    model_draw(flames[alcatraz_boss_flame_frame % 16]); \
    mat_pop()
#define FLAMES(z, angle) \
    if (alcatraz_boss_flame_length > 0.0 && alcatraz_boss_wing_frame == WING_FRAMES) { \
        FLAME(-24.0f, z, angle); \
        FLAME(-20.5f, z, angle); \
        FLAME(-17.0f, z, angle); \
        FLAME(-13.5f, z, angle); \
        FLAME(-10.0f, z, angle); \
        FLAME(-6.5f, z, angle); \
    }

void alcatraz_boss_draw(Enemy *boss)
{
    Vec place;
    Light *lamp;

    heavy_draw_spray(boss);
    if (boss->position.y < DIVE_HEIGHT && model_limit)
        layer_select(enemy_layer_normal);
    mat_push_empty();
    mat_load(&boss->parts[PART_RIGHT_SHIN].matrix);
    mat_translate(0.0f, 0.24f, -2.33f);
    model_draw(MODEL_RIGHT_SHIN);
    mat_pop();

    mat_push_empty();
    mat_load(&boss->parts[PART_LEFT_SHIN].matrix);
    mat_translate(0.0f, 0.24f, -2.33f);
    model_draw(MODEL_LEFT_SHIN);
    mat_pop();

    if (!(game_flags & GAME_STOP_ENEMIES)) {
        f32 rise = boss->position.y - alcatraz_boss_last_height;

        if (rise < -0.03 || boss->now_mode == LUNATIC_ATTACK_LAST || boss->now_mode == LUNATIC_DEAD
            || boss->now_mode == LUNATIC_CRISIS) {
            if (alcatraz_boss_flame_length > 0.1)
                alcatraz_boss_flame_length *= 0.8;
            else
                alcatraz_boss_flame_length = -1.0f;
        } else {
            alcatraz_boss_flame_length = square_root(VEC_DOT(boss->velocity, boss->velocity));
            alcatraz_boss_flame_length *= 0.2;
            if (alcatraz_boss_flame_length < 0.7)
                alcatraz_boss_flame_length = 0.7f;
            if (alcatraz_boss_flame_length > 1.4)
                alcatraz_boss_flame_length = 1.4f;
            if (rise > 0.05)
                alcatraz_boss_flame_length *= 1.8;
        }

        alcatraz_boss_last_height = boss->position.y;
        if (alcatraz_boss_jets_open == 1) {
            if (alcatraz_boss_wing_frame < WING_FRAMES)
                alcatraz_boss_wing_frame++;
        } else {
            if (alcatraz_boss_wing_frame > 0)
                alcatraz_boss_wing_frame--;
        }

        alcatraz_boss_flame_frame++;
    }

    {
        s32 left_x = (u16)(-6144 - alcatraz_boss_wing_frame * 14336 / WING_FRAMES);
        s32 left_y = (u16)-(alcatraz_boss_wing_frame * 16384 / WING_FRAMES);
        s32 left_z = (u16)(4096 - alcatraz_boss_wing_frame * 12288 / WING_FRAMES);
        s32 right_x = (u16)(alcatraz_boss_wing_frame * 14336 / WING_FRAMES + 6144);
        s32 right_y = (u16)(alcatraz_boss_wing_frame * 16384 / WING_FRAMES);
        s32 right_z = left_z;

        mat_push_empty();
        mat_load(&boss->parts[PART_CHEST].matrix);
        mat_translate(-8.8235f, 11.1f, -14.7048f);
        {
            s32 left_angle, right_angle;

            {
                Vec left, way;

                mat_apply(vec_zero, &left);
                mat_translate(17.647f, 0.0f, 0.0f);
                mat_apply(vec_zero, &place);
                VEC_SUB(way, place, left);
                left_angle = atan2_angle(-way.x, way.z) + 16384;
                left_angle &= 0xffff;
                mat_pop();
                mat_push_unit();
                TRANSLATE(left);
            }
            ROTATE(left_x, left_y + left_angle, left_z);
            model_draw(MODEL_LEFT_JETS);
            FLAMES(2.0f, 16384);
            mat_pop();
            mat_push_unit();
            TRANSLATE(place);
            right_angle = left_angle + 0x8000;
            ROTATE(right_x, right_y + right_angle, right_z);
            model_draw(MODEL_RIGHT_JETS);
            FLAMES(-2.0f, 49152);
            mat_pop();
        }
    }

    mat_push_empty();
    mat_load(&boss->parts[PART_RIGHT_HAND].matrix);
    mat_translate(-11.0f, -20.0f, 1.0f);

    switch (alcatraz_boss_weapon) {
    case WEAPON_CANNON:
        model_draw(MODEL_CANNON);
        break;

    case WEAPON_MISSILE:
        model_draw(MODEL_MISSILE);
        break;

    case WEAPON_BEAM:
        if (alcatraz_boss_aim_weapon == 1) {
            mat_apply(vec_zero, &place);
            mat_push_unit();
            TRANSLATE(place);
            FACE(place, boss->position);
            model_draw(MODEL_BEAM);
            mat_pop();
        } else {
            model_draw(MODEL_BEAM);
        }
        break;
    }

    mat_pop();

    place.x = 0.1095299f;
    place.y = 0.3577977f;
    place.z = 0.9273532f;
    mat_push_unit();
    mat_rotate_y(camera.rotation.y);
    mat_rotate_x(camera.rotation.x);
    mat_store(&camera.heading);
    mat_apply(place, &place);
    mat_pop();

    lamp = &light;
    lamp->enemy_direction = place;
    lamp->enemy_strength = alcatraz_boss_light_fade * 0.8;
    lamp->enemy_ambient = alcatraz_boss_light_level * 0.5137254 - 0.2;
    if (alcatraz_boss_life_bar > alcatraz_boss_life)
        alcatraz_boss_life_bar -= 2;
    boss_gauge_draw(2, 38, 20, alcatraz_boss_life_limits[LIMIT_FULL] - 100, alcatraz_boss_life_bar - 100);
    alcatraz_boss_charge(boss, CHARGE_DRAW);
    if (debug_page == 3)
        alcatraz_boss_debug_print(boss);
}

void alcatraz_boss_choose_motion(Enemy *boss)
{
    Vec way;
    f32 push, speed;
    s32 side, angle;

    way = boss->ai_vector;
    if (camera_path_target_velocity)
        VEC_ADD(way, way, *camera_path_target_velocity);
    push = vec_length(&way);
    speed = vec_length(&boss->velocity);
    if (boss->now_mode == HEAVY_UP_INWATER || boss->now_mode == HEAVY_UP) {
        if (boss->end_pose <= 0) {
            if (alcatraz_boss_weapon == WEAPON_CANNON)
                motion_start(boss, BOSS_MOTION_CANNON_RISE);
            else if (alcatraz_boss_weapon == WEAPON_MISSILE)
                motion_start(boss, BOSS_MOTION_MISSILE_RISE);
        }
    } else if (boss->now_mode == LUNATIC_UP_INWATER || boss->now_mode == LUNATIC_UP) {
        return;
    } else if (boss->now_mode == HEAVY_ATTACK_SPECIAL) {
        if (boss->end_pose <= 0) {
            if (alcatraz_boss_weapon == WEAPON_CANNON)
                motion_start(boss, BOSS_MOTION_CANNON_HOVER);
            else if (alcatraz_boss_weapon == WEAPON_MISSILE)
                motion_start(boss, BOSS_MOTION_MISSILE_HOVER);
        }
    } else if (boss->now_mode != LUNATIC_ATTACK_LAST) {
        if (boss->age < 2)
            alcatraz_boss_side = BOSS_SIDE_NONE;
        angle = (u16)(boss->rotation.y - boss->jump_speed);
        if (angle > 256 && angle < 32768) {
            side = BOSS_SIDE_RIGHT;
        } else if (angle > 32768) {
            side = BOSS_SIDE_LEFT;
        } else {
            boss->motion_stretch = 1.0f;
            VEC_SUB(way, boss->ai_vector, boss->goal_offset);
            if (square_root(way.x * way.x + way.z * way.z) < 0.01)
                way = boss->ai_vector;
            angle = ((s16)atan2_angle(-way.x, way.z) - boss->rotation.y) & 0xffff;
            if (angle > 8192 && angle < 24576)
                side = BOSS_SIDE_LEFT;
            else if (angle > 24576 && angle < 40960)
                side = BOSS_SIDE_BACK;
            else if (angle > 40960 && angle < 57344)
                side = BOSS_SIDE_RIGHT;
            else
                side = BOSS_SIDE_FRONT;
        }
        if (boss->end_pose > 0 && (!(MOTION_FLAGS(boss) & MF_FREE) || (MOTION_FLAGS(boss) & MF_LOCKED))) {
            if (boss->now_mode != HEAVY_MOVE)
                return;
            if (MOTION_FLAGS(boss) & MF_LOCKED)
                return;
            if (side == alcatraz_boss_side)
                return;
        }
        if (boss->now_mode == HEAVY_ATTACK || boss->now_mode == HEAVY_RUSH)
            boss->now_mode = HEAVY_MOVE;
        if (push * 4.0f < speed) {
            motion_start(boss, BOSS_MOTION_SLIDE);
        } else {
            switch (side) {
            case BOSS_SIDE_FRONT:
                motion_start(boss, BOSS_MOTION_MOVE_FRONT);
                break;
            case BOSS_SIDE_RIGHT:
                motion_start(boss, BOSS_MOTION_MOVE_RIGHT);
                break;
            case BOSS_SIDE_BACK:
                motion_start(boss, BOSS_MOTION_MOVE_BACK);
                break;
            case BOSS_SIDE_LEFT:
                motion_start(boss, BOSS_MOTION_MOVE_LEFT);
                break;
            case 4:
                motion_start(boss, 771);
                break;
            case 5:
                motion_start(boss, 773);
                break;
            }
        }
        alcatraz_boss_side = side;
    }
}

void alcatraz_boss_set_shot_motion(Enemy *boss, const s32 (*table)[ATTACK_STEPS], u32 step)
{
    Vec way;
    s32 angle, side;

    VEC_SUB(way, boss->ai_vector, boss->goal_offset);
    if (square_root(way.x * way.x + way.z * way.z) < 0.01)
        way = boss->ai_vector;
    angle = (s16)atan2_angle(-way.x, way.z);
    angle = (angle - boss->rotation.y) & 0xffff;
    if (angle > 8192 && angle < 24576)
        side = BOSS_SIDE_LEFT;
    else if (angle > 24576 && angle < 40960)
        side = BOSS_SIDE_BACK;
    else if (angle > 40960 && angle < 57344)
        side = BOSS_SIDE_RIGHT;
    else
        side = BOSS_SIDE_FRONT;
    if (step < ATTACK_STEPS)
        motion_start(boss, table[side][step]);
}

void alcatraz_boss_shoot(Enemy *boss, const s32 (*table)[ATTACK_STEPS], s32 shots, s32 type)
{
    Vec target;

    if (boss->ai_state == AI_YARARE) {
        boss->now_mode = HEAVY_YARARE;
        boss->ai_count = 0;
        alcatraz_boss_shots_left = 0;
        alcatraz_boss_shot_state = SHOOT_FIRST;
        return;
    }

    if (shots) {
        alcatraz_boss_shot_state = SHOOT_FIRST;
        alcatraz_boss_shots_left = shots;
        alcatraz_boss_set_shot_motion(boss, table, ATTACK_READY);
        sound_play(SE_ENEMY_ATTACK);
        return;
    }

    if (boss->end_pose <= 0
        && (alcatraz_boss_shot_state == SHOOT_FIRST || alcatraz_boss_shot_state == SHOOT_NEXT)) {
        boss->aim = player_position;
        boss->aim_velocity = player_velocity;
        target = boss->aim;
        VEC_INC_BY(target, player_direction, 4.0f);
        if (boss->distance > 15.0f)
            shot_create(&target, &boss->parts[PART_LEFT_HAND].pos, &boss->velocity, type, 0);
        alcatraz_boss_shots_left--;
        if (boss->now_mode == HEAVY_RUSH)
            boss->motion_stretch *= 0.8;
        if (alcatraz_boss_shots_left > 0)
            alcatraz_boss_set_shot_motion(boss, table, ATTACK_FIRE);
        else
            alcatraz_boss_set_shot_motion(boss, table, ATTACK_END);
        alcatraz_boss_shot_state = SHOOT_FIRED;
        return;
    }

    if (alcatraz_boss_shot_state == SHOOT_FIRED && boss->end_pose <= 0) {
        if (alcatraz_boss_shots_left > 0) {
            if (boss->now_mode == HEAVY_RUSH)
                boss->motion_stretch = 0.4f;
            else
                boss->motion_stretch = 0.5f;
            alcatraz_boss_set_shot_motion(boss, table, ATTACK_FIRE);
            boss->end_pose = 1;
            alcatraz_boss_shot_state = SHOOT_NEXT;
            return;
        }
        alcatraz_boss_shot_state = SHOOT_FIRST;
        if (boss->now_mode == HEAVY_ATTACK || boss->now_mode == HEAVY_RUSH)
            boss->now_mode = HEAVY_WAIT;
        return;
    }

    if (!(MOTION_FLAGS(boss) & MF_RECOIL) && !(MOTION_FLAGS(boss) & MF_AIM)) {
        if (boss->now_mode < LUNATIC_FLAG)
            boss->now_mode = HEAVY_WAIT;
        else
            boss->now_mode = LUNATIC_WAIT;
        alcatraz_boss_shots_left = 0;
    }
}

void alcatraz_boss_attack(Enemy *boss)
{
    s32 shots;

    if (active_player_count && player_safe_time <= 0) {
        switch (boss->now_mode) {
        case HEAVY_ATTACK:
            if (boss->ai_count > 0) {
                shots = 3;
                boss->motion_stretch = 0.5f;
                boss->ai_count = 0;
            } else {
                shots = 0;
            }
            break;
        case HEAVY_RUSH:
            if (boss->ai_count > 0) {
                shots = 5;
                boss->motion_stretch = 0.4f;
                boss->ai_count = 0;
            } else {
                shots = 0;
            }
            break;
        default:
            return;
        }
        alcatraz_boss_shoot(boss, shot_motions, shots, SHOT_FAST);
    }
}

void alcatraz_boss_weapon_run(Weapon *weapon)
{
    Vec place;

    if (!(game_flags & GAME_STOP_ENEMIES)) {
        if (weapon->life <= 0) {
            task_delete(weapon);
            return;
        }
        weapon->velocity.y -= GRAVITY;
        VEC_ADD(weapon->position, weapon->position, weapon->velocity);
        if (weapon->offset.y + weapon->position.y < DIVE_HEIGHT) {
            if (weapon->offset.y + weapon->position.y < -50.0) {
                task_delete(weapon);
                return;
            }
            if (!weapon->splashed) {
                place.x = weapon->offset.x + weapon->position.x;
                place.y = SEA_HEIGHT;
                place.z = weapon->offset.z + weapon->position.z;
                flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_WATER_ENTER_SPLASH, 1.0f);
                weapon->splashed = 1;
            }
        }
        weapon->life--;
        weapon->time++;
    }

    mat_push_unit();
    TRANSLATE(weapon->position);
    mat_push();
    mat_multiply(&weapon->matrix);
    mat_translate(-11.0f, -20.0f, 1.0f);
    mat_rotate_z((u16)(weapon->time * weapon->spin.z));
    mat_rotate_x((u16)(weapon->time * weapon->spin.x));
    mat_rotate_y((u16)(weapon->time * weapon->spin.y));
    model_draw(weapon->model);
    mat_pop();
    mat_pop();
}

void alcatraz_boss_weapon_create(s32 model, Matrix matrix, Vec *velocity, Vec *offset, s32 spin_x, s32 spin_y,
    s32 spin_z)
{
    Weapon *weapon;

    weapon = (Weapon *)task_create_last(sizeof(Weapon), alcatraz_boss_weapon_run);
    if (weapon) {
        weapon->matrix = matrix;
        weapon->position = vec_zero;
        weapon->velocity = *velocity;
        weapon->offset = *offset;
        weapon->spin.x = spin_x;
        weapon->spin.y = spin_y;
        weapon->spin.z = spin_z;
        weapon->model = model;
        weapon->splashed = 0;
        weapon->life = 150;
        weapon->time = 0;
    }
}

void alcatraz_boss_flash_run(Flash *flash)
{
    Vec place;

    if (flash->life == 0) {
        task_delete(flash);
        return;
    }

    mat_push_empty();
    mat_load(&flash->matrix);
    mat_apply(vec_zero, &place);
    mat_pop();

    mat_push_unit();
    TRANSLATE(place);
    FACE(place, flash->position);
    mat_translate(0.0f, -6.14f, 91.6f);
    mat_rotate_x(32768);
    mat_rotate_z(flash->roll);
    mat_scale(2.0f, 2.0f, 2.0f);
    model_draw(beam_ring_frames[flash->frame % (flash->frames - 1)]);
    mat_pop();

    if (!(game_flags & GAME_STOP_ENEMIES)) {
        flash->life--;
        flash->frame++;
        flash->roll = (flash->roll + 128) & 0xffff;
    }
}

void alcatraz_boss_flash_create(Matrix matrix, s32 life, s32 roll, Vec position)
{
    Flash *flash;

    flash = (Flash *)task_create_last(sizeof(Flash), alcatraz_boss_flash_run);
    if (flash) {
        flash->matrix = matrix;
        flash->position = position;
        flash->roll = roll;
        flash->life = life;
        flash->frames = life;
        flash->frame = 0;
    }
}

#define COUNT_FRAMES(count, list) for (count = 0; list[count] != -1; count++)

void alcatraz_boss_charge(Enemy *boss, s32 time)
{
    Matrix unused;
    Vec place;

    if (boss->now_mode == LUNATIC_DEAD)
        time = CHARGE_STOP;
    if (time == CHARGE_STOP) {
        alcatraz_boss_charge_time = 0;
        alcatraz_boss_charge_frame = 0;
        return;
    }

    if (time > 0) {
        alcatraz_boss_charge_time = time;
        alcatraz_boss_charge_frame = 0;
        COUNT_FRAMES(alcatraz_boss_flash_frames, beam_ring_frames);
        COUNT_FRAMES(alcatraz_boss_charge_frames1, beam_core_frames);
        COUNT_FRAMES(alcatraz_boss_charge_frames2, beam_frames);
        alcatraz_boss_charge_unused = 0;
        return;
    }

    if (alcatraz_boss_charge_time > 0) {
        mat_push_empty();
        mat_load(&boss->parts[PART_RIGHT_HAND].matrix);
        mat_apply(vec_zero, &place);
        mat_pop();
        mat_push_unit();
        TRANSLATE(place);
        FACE(place, boss->position);
        mat_translate(0.0f, -6.14f, 91.6f);
        mat_rotate_y(32768);
        model_draw(beam_frames[alcatraz_boss_charge_frame % (alcatraz_boss_charge_frames2 - 1)]);
        model_draw(beam_core_frames[alcatraz_boss_charge_frame % (alcatraz_boss_charge_frames1 - 1)]);
        mat_pop();
        if (alcatraz_boss_charge_frame % (alcatraz_boss_charge_time / 15 + 3) == 0)
            alcatraz_boss_flash_create(boss->parts[PART_RIGHT_HAND].matrix, alcatraz_boss_flash_frames,
                (alcatraz_boss_charge_frame & 31) * 2048, boss->position);
        if (!(game_flags & GAME_STOP_ENEMIES)) {
            alcatraz_boss_charge_time--;
            alcatraz_boss_charge_frame++;
        }
    }
}

#define FOOT_HEIGHT 7.0
#define STAND_HEIGHT(ground) \
    ((ground) + (boss->position.y - boss->parts[PART_RIGHT_FOOT].pos.y + FOOT_HEIGHT))

void alcatraz_boss_last_phase(Enemy *boss, Vec *position, Vec *velocity)
{
    Vec point;
    Vec start;
    Vec normal;
    f32 hit;
    Vehicle *solid;
    f32 scale;
    f32 old_x;

    switch (boss->now_mode) {
    case LUNATIC_DOWN:
        if (position->y < DIVE_HEIGHT) {
            point.x = 1000.0f;
            point.y = 300.0f;
            point.z = -3900.0f;
            ride_set_height_limits(200.0f, 100.0f);
            ride_move_fast_to(&point);
            boss->now_mode = LUNATIC_DOWN_INWATER;
            boss->ai_count = 30;
            point = *position;
            point.y = SEA_HEIGHT;
            flipbook_create(&point, &vec_zero, &vec_zero, FLIPBOOK_WATER_ENTER_SPLASH, 1.6f);
            sound_play(SE_WATER_FALL);
        }

        if (boss->ai_count <= 1) {
            if (boss->ai_count == 0) {
                lunatic_dive_start = boss->body_offset.y;
                lunatic_dive_sink = 0.0f;
                boss->ai_count++;
            }
            lunatic_dive_sink = lunatic_dive_start - boss->body_offset.y;
            if (boss->end_pose <= 0) {
                velocity->y = 2.0f;
                motion_start(boss, BOSS_MOTION_FLY);
                boss->ai_count++;
            }
        } else {
            if (boss->end_pose <= 0)
                motion_start(boss, BOSS_MOTION_FLY);
            velocity->y -= GRAVITY;
            lunatic_dive_sink *= 0.9;
        }

        VEC_ADD(*position, *position, *velocity);
        boss->position = *position;
        boss->position.y -= lunatic_dive_sink * 30.0f;
        break;

    case LUNATIC_DOWN_INWATER:
        if (boss->end_pose <= 0)
            motion_start(boss, BOSS_MOTION_FLY);
        if (--boss->ai_count >= 0) {
            alcatraz_boss_light_fade = (f32)boss->ai_count / 30.0;
            alcatraz_boss_light_level = (f32)boss->ai_count / 30.0;
        } else {
            alcatraz_boss_light_fade = 0.0f;
            alcatraz_boss_light_level = 0.0f;
        }

        if (boss->position.y < 0.0) {
            boss->ai_count = 40;
            position->x = boss->home.x;
            if (player_position.z < boss->home.z)
                position->z = player_position.z + 400.0f;
            else
                position->z = player_position.z - 400.0f;
            velocity->x = (position->x - boss->position.x) / 30.0f;
            velocity->y = (position->y - boss->position.y) / 30.0f;
            velocity->z = (position->z - boss->position.z) / 30.0f;
            *position = boss->position;
            boss->ai_count2 = -1;
            boss->now_mode = LUNATIC_ATTACK_INWATER;
            break;
        }

        velocity->y -= GRAVITY;
        VEC_ADD(*position, *position, *velocity);
        boss->position = *position;
        boss->velocity = vec_zero;
        break;

    case LUNATIC_ATTACK_INWATER:
        alcatraz_boss_light_fade = 0.0f;
        alcatraz_boss_light_level = 0.0f;
        if (boss->ai_count2 == -1) {
            point.x = 1174.0f;
            point.y = 110.0f;
            point.z = -4326.0f;
            VEC_SUB(point, point, *position);
            lunatic_dive_sink = square_root(VEC_DOT(point, point));
            lunatic_dive_sink *= 0.1;
            scale = 1.0f / lunatic_dive_sink;
            VEC_MUL(*velocity, point, scale);
            lunatic_last_timer = lunatic_dive_sink;
            boss->ai_count2 = 0;
        }

        if (--lunatic_last_timer > 0) {
            position->x += velocity->x;
            position->z += velocity->z;
        } else if (lunatic_last_timer == 0) {
            position->x = 1174.0f;
            position->z = -4326.0f;
            lunatic_last_timer = -1;
        } else {
            alcatraz_boss_weapon = WEAPON_BEAM;
            velocity->x = 0.0f;
            velocity->y = 4.474805f;
            velocity->z = 0.0f;
            boss->ai_count = 30;
            alcatraz_boss_fade_time = 30.0f;
            boss->now_mode = LUNATIC_UP_INWATER;
        }

        boss->position = *position;
        break;

    case LUNATIC_UP_INWATER:
        if (--boss->ai_count >= 0) {
            alcatraz_boss_light_fade = (alcatraz_boss_fade_time - boss->ai_count) / alcatraz_boss_fade_time;
            alcatraz_boss_light_level = (alcatraz_boss_fade_time - boss->ai_count) / alcatraz_boss_fade_time;
        }

        if (boss->position.y > SEA_HEIGHT) {
            point.x = 1127.0f;
            point.y = 135.0f;
            point.z = -4308.0f;
            ride_move_fast_to(&point);
            alcatraz_boss_invincible = 0;
            boss->now_mode = LUNATIC_UP;
            velocity->z = -1.3333334f;
            velocity->y = 5.176f;
            boss->ai_count = 150;
            boss->ai_count2 = 0;
            flipbook_create(&boss->position, &vec_zero, &vec_zero, FLIPBOOK_WATER_LEAVE_SPLASH, 5.0f);
            if (boss->end_pose <= 0)
                motion_start(boss, BOSS_MOTION_ASCEND);
            sound_play(SE_WATER_LEAVE);
            break;
        }

        VEC_ADD(*position, *position, *velocity);
        boss->position = *position;
        break;

    case LUNATIC_UP:
        if (--boss->ai_count <= 0) {
            velocity->z = 0.0f;
            lunatic_last_step = 0;
            boss->now_mode = LUNATIC_ATTACK_LAST;
            lunatic_last_timer = 500;
        }

        if (boss->ai_count2 == 0 && velocity->y < -3.1) {
            motion_start(boss, BOSS_MOTION_DESCEND);
            boss->ai_count2 = 1;
        }

        if (boss->end_pose <= 0)
            motion_start(boss, BOSS_MOTION_ASCEND);
        velocity->y -= GRAVITY;
        VEC_ADD(*position, *position, *velocity);
        boss->position = *position;
        break;

    case LUNATIC_ATTACK_LAST:
        point = vec_zero;
        point.y = -5000.0f;
        start = *position;
        start.y += velocity->y + GRAVITY + 2.0;
        if (ground_hit_line(&start, &point, &hit, &normal, &solid, FACES_FOR_ENEMIES)) {
            Matrix unused;

            VEC_MUL(point, point, hit);
            VEC_ADD(point, point, *position);
            if (lunatic_last_step == 0 && point.y < boss->parts[PART_RIGHT_FOOT].pos.y - FOOT_HEIGHT - 2.0) {
                velocity->y -= GRAVITY;
            } else {
                velocity->y = 0.0f;
                position->y = STAND_HEIGHT(point.y);
                if (lunatic_last_step == 0) {
                    lunatic_last_step = 1;
                    sound_play(SE_WATER_BOSS_LAND_1);
                    sound_play(SE_WATER_BOSS_LAND_2);
                    camera_shake_up(40.0);
                }
            }
        }

        if (lunatic_last_step == 1) {
            if (boss->end_pose <= 0) {
                motion_start(boss, BOSS_MOTION_BEAM_READY);
                alcatraz_boss_jets_open = 0;
                lunatic_last_step = 2;
            }
        } else if (lunatic_last_step == 2) {
            if (boss->end_pose <= 0) {
                alcatraz_boss_charge(boss, 180);
                sound_play(SE_WATER_BOSS_CHARGE);
                motion_start(boss, BOSS_MOTION_BEAM_AIM);
                boss->end_pose = 1;
                lunatic_last_step = 3;
                alcatraz_boss_aim_weapon = 1;
            }
        } else if (lunatic_last_step >= 3 && lunatic_last_step <= 183) {
            if (boss->end_pose <= 0) {
                motion_start(boss, BOSS_MOTION_BEAM_AIM);
                boss->end_pose = 1;
            }
            lunatic_last_step++;
        } else if (lunatic_last_step == 184) {
            alcatraz_boss_aim_weapon = 0;
            if (boss->end_pose <= 0) {
                motion_start(boss, BOSS_MOTION_BEAM_AIM);
                point = player_position;
                mat_push_empty();
                mat_load(&boss->parts[PART_RIGHT_HAND].matrix);
                mat_apply(vec_zero, &start);
                mat_pop();
                mat_push_unit();
                TRANSLATE(start);
                VEC_SUB(start, player_position, boss->position);
                mat_face_inverse(-start.x, start.y, start.z);
                mat_translate(0.0f, -6.14f, 91.6f);
                mat_apply(vec_zero, &start);
                mat_pop();
                shot_create(&point, &start, &vec_zero, SHOT_FIRE, 0);
                lunatic_last_step++;
            }
        } else if (lunatic_last_step == 185) {
            point = camera.position;
            VEC_INC_BY(point, player_direction, 4.0f);
            mat_push_empty();
            mat_load(&boss->parts[PART_RIGHT_HAND].matrix);
            mat_translate(0.0f, -6.14f, 91.6f);
            mat_multiply(&camera.heading);
            mat_apply(vec_zero, &start);
            mat_pop();
            lunatic_last_step++;
        } else if (lunatic_last_step == 186) {
            if (boss->end_pose <= 0)
                motion_start(boss, BOSS_MOTION_BEAM_HOLD);
        }

        if (boss->life <= alcatraz_boss_life_limits[LIMIT_DEAD]) {
            game_flags |= GAME_HIDE_PLAYERS | GAME_HIDE_EFFECTS;
            boss->now_mode = LUNATIC_DEAD;
            boss->ai_count = 0;
            player_gun_enable(0);
        }

        VEC_ADD(*position, *position, *velocity);
        boss->position = *position;
        if (--lunatic_last_timer <= 0) {
            lunatic_last_timer = 500;
            boss->ai_count = 0;
            lunatic_last_step = 1;
        }
        break;

    case LUNATIC_CRISIS:
        if (boss->life <= alcatraz_boss_life_limits[LIMIT_DEAD]) {
            game_flags |= GAME_HIDE_PLAYERS | GAME_HIDE_EFFECTS;
            boss->now_mode = LUNATIC_DEAD;
            boss->ai_count = 0;
            player_gun_enable(0);
        }

        point = vec_zero;
        point.y = -5000.0f;
        start = *position;
        start.y += velocity->y + GRAVITY + 2.0;
        if (ground_hit_line(&start, &point, &hit, &normal, &solid, FACES_FOR_ENEMIES)) {
            VEC_MUL(point, point, hit);
            VEC_ADD(point, point, *position);
            if (point.y < boss->parts[PART_RIGHT_FOOT].pos.y - FOOT_HEIGHT - 2.0) {
                velocity->y -= GRAVITY;
                lunatic_last_step = 1;
            } else {
                velocity->y = 0.0f;
                position->y = STAND_HEIGHT(point.y);
                lunatic_last_step = 0;
            }
        }

        if (boss->ai_count == 0) {
            if (boss->end_pose <= 0) {
                motion_start(boss, BOSS_MOTION_BEAM_END);
                boss->ai_count++;
            }
        } else if (boss->ai_count == 1) {
            if (boss->end_pose <= 0) {
                if (boss->life >= alcatraz_boss_life_limits[LIMIT_LAST_PHASE])
                    boss->life = alcatraz_boss_life_limits[LIMIT_LAST_PHASE] - 1;
                motion_start(boss, BOSS_MOTION_BEAM_THROW);
                VEC_SUB(point, player_position, boss->position);
                VEC_MUL(point, point, 1.0 / boss->distance);
                old_x = point.x;
                point.x = point.z * 2.8;
                point.z -= old_x * 2.8;
                VEC_ADD(point, point, boss->ai_vector);
                point.y = 1.0f;
                alcatraz_boss_weapon_create(MODEL_BEAM, boss->parts[PART_RIGHT_HAND].matrix, &point,
                    &boss->parts[PART_RIGHT_HAND].pos, 65280, 0, 65280);
                alcatraz_boss_weapon++;
                boss->ai_count++;
            }
        } else if (boss->ai_count == 2) {
            if (boss->end_pose <= 0) {
                boss->motion_stretch = 1.0f;
                motion_start(boss, BOSS_MOTION_CROUCH);
                boss->ai_count++;
            } else {
                velocity->y = 0.0f;
                position->y = STAND_HEIGHT(point.y);
                lunatic_last_step = 0;
            }
        } else if (boss->ai_count == 3) {
            if (boss->end_pose <= 0) {
                motion_start(boss, BOSS_MOTION_FLY);
                velocity->y = 3.0f;
                boss->ai_count++;
            } else {
                velocity->y = 0.0f;
                position->y = STAND_HEIGHT(point.y);
                lunatic_last_step = 0;
            }
        } else if (boss->ai_count == 4) {
            velocity->y -= GRAVITY;
            if (boss->end_pose <= 0)
                motion_start(boss, BOSS_MOTION_FLY);
            if (lunatic_last_step == 0)
                boss->ai_count++;
        } else if (boss->ai_count == 5) {
            boss->motion_stretch = 1.3f;
            motion_start(boss, BOSS_MOTION_LAND);
            boss->ai_count = 2;
        } else {
            boss->now_mode = LUNATIC_WAIT;
        }

        VEC_ADD(*position, *position, *velocity);
        boss->position = *position;
        break;

    case LUNATIC_DEAD:
        lunatic_last_step = 1;
        point = vec_zero;
        point.y = -5000.0f;
        start = *position;
        start.y += velocity->y + GRAVITY + 2.0;
        if (ground_hit_line(&start, &point, &hit, &normal, &solid, FACES_FOR_ENEMIES)) {
            VEC_MUL(point, point, hit);
            VEC_ADD(point, point, *position);
            if (point.y < boss->parts[PART_RIGHT_FOOT].pos.y - FOOT_HEIGHT - 2.0) {
                velocity->y -= GRAVITY;
                lunatic_last_step = 1;
            } else {
                velocity->y = 0.0f;
                position->y = STAND_HEIGHT(point.y);
                lunatic_last_step = 0;
            }
        }

        if (boss->ai_count == 0) {
            if (alcatraz_boss_weapon == WEAPON_BEAM) {
                VEC_SUB(point, player_position, boss->position);
                VEC_MUL(point, point, 0.5 / boss->distance);
                old_x = point.x;
                point.x = point.z * 4.0;
                point.z -= old_x * 4.0;
                VEC_ADD(point, point, boss->ai_vector);
                point.y = 1.0f;
                alcatraz_boss_weapon_create(MODEL_BEAM, boss->parts[PART_RIGHT_HAND].matrix, &point,
                    &boss->parts[PART_RIGHT_HAND].pos, 65280, 0, 65280);
                alcatraz_boss_weapon++;
                boss->end_pose = 1;
            }
            if (boss->end_pose <= 0) {
                alcatraz_boss_jets_open = 1;
                motion_start(boss, BOSS_MOTION_DEAD);
                if (lunatic_last_step == 1)
                    boss->end_pose = 1;
                else
                    boss->ai_count++;
            }
        } else {
            velocity->y = 0.0f;
            position->y = STAND_HEIGHT(point.y);
            if (boss->ai_count == 183)
                alcatraz_circle_start(&boss->parts[PART_HEAD].pos);
            if (enemy_large_explosion_update(boss, 0.8)) {
                alcatraz_circle_start(&boss->parts[PART_HEAD].pos);
                boss->flags |= ACTOR_REMOVE;
            }
            if (boss->end_pose <= 0)
                boss->end_pose = 1;
            boss->ai_count++;
        }

        VEC_ADD(*position, *position, *velocity);
        boss->position = *position;
        break;

    default:
        boss->now_mode = LUNATIC_WAIT;
        break;
    }

    boss->ai_vector = vec_zero;
    boss->velocity = vec_zero;
}

#define ANGLE_TO_PLAYER \
    (s16)atan2_angle(boss->position.x - player_position.x, player_position.z - boss->position.z)

void alcatraz_boss_lunatic_ai(Enemy *boss)
{
    Vec target, place;
    s32 next = 0;
    s32 done;

    alcatraz_boss_light_fade = 1.0f;
    alcatraz_boss_light_level = 1.0f;
    if (lunatic_started == 0) {
        lunatic_jump_speed = 0.0f;
        lunatic_height = boss->velocity.y;
        lunatic_started = 1;
    }

    done = 0;
    if (alcatraz_boss_weapon == WEAPON_MISSILE_LOST
        && alcatraz_boss_life <= alcatraz_boss_life_limits[LIMIT_LAST_PHASE])
        alcatraz_boss_invincible = 1;
    switch (boss->now_mode) {
    case LUNATIC_WAIT:
        ride_set_height_limits(120.0f, 100.0f);
        boss->ai_count = 0;
        boss->now_mode = LUNATIC_ESCAPE;
        break;

    case LUNATIC_CHOICE_ATTACK:
        if (lunatic_attack_choice > 4) {
            if (lunatic_attack_choice == 5)
                next = 2;
            else if (lunatic_attack_choice == 6)
                next = 1;
            else if (lunatic_attack_choice == 7)
                next = 0;
            lunatic_attack_choice = next + 2;
        } else {
            next = random_next() % 2;
            if (next == 0 && lunatic_attack_choice == 2)
                next = 1;
            else if (next == 1 && lunatic_attack_choice == 3)
                next = 2;
            lunatic_attack_choice += 2 + next;
        }

        if (next == 0) {
            boss->now_mode = LUNATIC_APPROACH;
            boss->ai_count2 = 2;
        } else if (next == 1)
            boss->now_mode = LUNATIC_BIGJUMP;
        else if (next == 2)
            boss->now_mode = LUNATIC_ZIGZAG;
        break;

    case LUNATIC_ZIGZAG:
        if (boss->ai_count == 0) {
            if (boss->position.x > -boss->position.z + boss->home.x + boss->home.z) {
                lunatic_velocity.x = (boss->home.x - 400.0 - boss->position.x) / 3.0 / 60.0 * 0.9;
                lunatic_velocity.z = (boss->home.z - 400.0 - boss->position.z) / 3.0 / 60.0 * 0.9;
            } else {
                lunatic_velocity.x = (boss->home.x + 400.0 - boss->position.x) / 3.0 / 60.0 * 0.9;
                lunatic_velocity.z = (boss->home.z + 400.0 - boss->position.z) / 3.0 / 60.0 * 0.9;
            }
            place = boss->position;
            place.y = SEA_HEIGHT;
            flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_WATER_LEAVE_SPLASH, 1.0f);
            sound_play(SE_WATER_SWIM);
            lunatic_jump_speed = 1.5f;
            boss->ai_count2 = 60;
            boss->ai_count3 = 0;
            boss->ai_count++;
        } else if (boss->ai_count <= 6) {
            boss->ai_vector = vec_zero;
            alcatraz_boss_debug_flag = 0;
            if (boss->ai_count % 2 == 1) {
                boss->ai_vector.x = lunatic_velocity.x * 1.4;
                boss->ai_vector.z = lunatic_velocity.z * -0.4;
            } else {
                boss->ai_vector.z = lunatic_velocity.z * 1.4;
                boss->ai_vector.x = lunatic_velocity.x * -0.4;
            }
            if (--boss->ai_count2 < 0) {
                boss->ai_count++;
                boss->ai_count2 = 60;
                if (boss->ai_count <= 6) {
                    place = boss->position;
                    place.y = SEA_HEIGHT;
                    if (boss->ai_count % 2 == 1) {
                        boss->ai_vector.x = lunatic_velocity.x * 1.4 * 10.0;
                        boss->ai_vector.z = lunatic_velocity.z * -0.4 * 10.0;
                    } else {
                        boss->ai_vector.z = lunatic_velocity.z * 1.4 * 10.0;
                        boss->ai_vector.x = lunatic_velocity.x * -0.4 * 10.0;
                    }
                    sound_play(SE_WATER_SWIM);
                    lunatic_jump_speed = 1.5f;
                }
                if (boss->ai_count == 3)
                    boss->ai_count3 = 4;
            }
            switch (boss->ai_count3) {
            case 4:
                alcatraz_boss_set_shot_motion(boss, shot_motions, ATTACK_READY);
                boss->ai_count3--;
                break;
            case 3:
            case 2:
                if (boss->end_pose <= 0) {
                    alcatraz_boss_set_shot_motion(boss, shot_motions, ATTACK_FIRE);
                    place = boss->aim;
                    VEC_INC_BY(place, player_direction, 4.0f);
                    place.y -= 15.0;
                    shot_create(&place, &boss->parts[PART_LEFT_HAND].pos, &boss->velocity, SHOT_FAST, 0);
                    boss->ai_count3--;
                }
                break;
            case 1:
                if (boss->end_pose <= 0) {
                    alcatraz_boss_set_shot_motion(boss, shot_motions, ATTACK_END);
                    place = boss->aim;
                    VEC_INC_BY(place, player_direction, 4.0f);
                    place.y -= 15.0;
                    shot_create(&place, &boss->parts[PART_LEFT_HAND].pos, &boss->velocity, SHOT_FAST, 0);
                    boss->ai_count3--;
                }
                break;
            }
        } else {
            boss->ai_count = 0;
            boss->now_mode = LUNATIC_ESCAPE;
        }
        break;

    case LUNATIC_BIGJUMP:
        if (boss->ai_count == 0) {
            s32 turn;

            if (boss->distance < 600.0f)
                boss->ai_count = 1;
            turn = (ANGLE_TO_PLAYER - boss->rotation.y) & 0xffff;
            if (turn > 1024 && turn < 32768)
                boss->rotation.y += 1024;
            else if (turn > 32768 && turn < 64512)
                boss->rotation.y -= 1024;
            else
                boss->rotation.y = turn;
            boss->rotation.y &= 0xffff;
            VEC_SUB(lunatic_velocity, player_position, boss->position);
            VEC_MUL(lunatic_velocity, lunatic_velocity, 8.0f / boss->distance);
            lunatic_velocity.y = 0.0f;
            boss->ai_vector = lunatic_velocity;
        } else if (boss->ai_count == 1) {
            boss->motion_stretch = 0.8f;
            motion_start(boss, BOSS_MOTION_CROUCH);
            boss->ai_count = 2;
            boss->ai_vector = vec_zero;
        } else if (boss->ai_count == 2) {
            if (boss->end_pose <= 0) {
                boss->motion_stretch = 0.3f;
                motion_start(boss, BOSS_MOTION_JUMP);
                lunatic_jump_speed = 5.0f;
                boss->ai_count = 3;
                boss->ai_count2 = 150;
                boss->ai_count3 = 0;
                place = boss->position;
                place.y = SEA_HEIGHT;
                flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_WATER_LEAVE_SPLASH, 2.4f);
                sound_play(SE_WATER_SPLASH);
            }
            boss->ai_vector = vec_zero;
        } else if (boss->ai_count == 3) {
            if (--boss->ai_count2 <= 2)
                boss->ai_count = 4;
            if (boss->end_pose <= 0) {
                boss->motion_stretch = 0.8f;
                if (boss->ai_count2 <= 94) {
                    ride_set_height_limits(160.0f, 100.0f);
                    switch (boss->ai_count3) {
                    case 0:
                    case 1:
                        target = boss->aim;
                        VEC_INC_BY(target, player_velocity, 15.0f);
                        shot_create(&target, &boss->parts[PART_LEFT_HAND].pos, &vec_zero, SHOT_JUMP, 0);
                        motion_start(boss, BOSS_MOTION_JUMP_SHOT);
                        boss->ai_count3++;
                        break;
                    case 2:
                        target = boss->aim;
                        VEC_INC_BY(target, player_velocity, 15.0f);
                        shot_create(&target, &boss->parts[PART_LEFT_HAND].pos, &vec_zero, SHOT_JUMP, 0);
                        motion_start(boss, BOSS_MOTION_JUMP_SHOT_END);
                        boss->ai_count3++;
                        break;
                    default:
                        motion_start(boss, BOSS_MOTION_FLY);
                        break;
                    }
                } else
                    motion_start(boss, BOSS_MOTION_FLY);
            }
            VEC_ADD(target, player_position, player_velocity);
            VEC_SUB(target, target, boss->position);
            VEC_MUL(lunatic_velocity, target, 0.95 / boss->ai_count2);
            boss->ai_vector = lunatic_velocity;
            VEC_ADD(boss->ai_vector, boss->ai_vector, player_velocity);
        } else if (boss->ai_count == 4) {
            if (lunatic_height < 105.0f) {
                boss->ai_count = 0;
                place = boss->position;
                place.y = SEA_HEIGHT;
                flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_WATER_ENTER_SPLASH, 2.4f);
                sound_play(SE_WATER_DIVE);
                ride_set_height_limits(120.0f, 100.0f);
                boss->now_mode = LUNATIC_ESCAPE;
            }
            VEC_MUL(lunatic_velocity, lunatic_velocity, 0.95);
            boss->ai_vector = lunatic_velocity;
        }
        break;

    case LUNATIC_APPROACH:
        if (boss->ai_count == 0) {
            boss->rotation.y = ANGLE_TO_PLAYER;
            if (boss->distance < 120.0f)
                boss->ai_count = 1;
            boss->ai_count2 = 0;
            VEC_SUB(lunatic_velocity, player_position, boss->position);
            VEC_MUL(lunatic_velocity, lunatic_velocity, 8.0f / boss->distance);
            lunatic_velocity.y = 0.0f;
            boss->ai_vector = lunatic_velocity;
        } else if (boss->ai_count == 1) {
            boss->rotation.y = ANGLE_TO_PLAYER;
            if (random_next() % 2 == 0) {
                motion_start(boss, BOSS_MOTION_RUSH2_READY);
                lunatic_velocity.y = -1.0f;
            } else {
                motion_start(boss, BOSS_MOTION_RUSH1_READY);
                lunatic_velocity.y = 1.0f;
            }
            place = boss->position;
            place.y = SEA_HEIGHT;
            flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_WATER_LEAVE_SPLASH, 1.0f);
            sound_play(SE_WATER_LEAVE);
            boss->ai_vector = vec_zero;
            boss->ai_count = 2;
            boss->ai_count2 = 30;
        } else if (boss->ai_count == 2) {
            boss->rotation.y = ANGLE_TO_PLAYER;
            if (--boss->ai_count2 < 0) {
                if (lunatic_velocity.y < 0.0f) {
                    VEC_SUB(lunatic_velocity, player_position, boss->position);
                    VEC_MUL(lunatic_velocity, lunatic_velocity, 6.0f / boss->distance);
                    lunatic_velocity.z = -lunatic_velocity.z;
                    lunatic_approach_side = 0;
                } else {
                    VEC_SUB(lunatic_velocity, player_position, boss->position);
                    VEC_MUL(lunatic_velocity, lunatic_velocity, 6.0f / boss->distance);
                    lunatic_velocity.x = -lunatic_velocity.x;
                    lunatic_approach_side = 1;
                }
                lunatic_velocity.y = 0.0f;
                lunatic_jump_speed = 2.0f;
                boss->ai_count = 3;
            }
            boss->ai_vector = vec_zero;
        } else if (boss->ai_count == 3) {
            if (boss->end_pose <= 0) {
                if (lunatic_approach_side == 0)
                    motion_start(boss, BOSS_MOTION_RUSH2);
                else
                    motion_start(boss, BOSS_MOTION_RUSH1);
                boss->ai_count = 4;
            }
            boss->ai_vector.x = lunatic_velocity.x;
            boss->ai_vector.z = lunatic_velocity.z;
        } else if (boss->ai_count == 4) {
            if (lunatic_jump_speed == 0.0) {
                place = boss->position;
                place.y = SEA_HEIGHT;
                flipbook_create(&place, &boss->velocity, &vec_zero, FLIPBOOK_WATER_ENTER_SPLASH, 1.0f);
                sound_play(SE_WATER_FALL);
            }
            if (boss->end_pose <= 0) {
                boss->ai_count = 0;
                boss->now_mode = LUNATIC_ESCAPE;
            }
            boss->ai_vector = vec_zero;
        } else {
            boss->ai_count = 0;
            boss->now_mode = LUNATIC_ESCAPE;
        }

        boss->ai_vector.x += player_velocity.x * 0.95;
        boss->ai_vector.z += player_velocity.z * 0.95;
        break;

    case LUNATIC_ESCAPE:
        if (time_limit - scene_time > 900 && alcatraz_boss_weapon == WEAPON_MISSILE_LOST
            && boss->life <= alcatraz_boss_life_limits[LIMIT_LAST_PHASE]) {
            boss->ai_vector = vec_zero;
            boss->ai_count = 0;
            lunatic_velocity = vec_zero;
            boss->now_mode = LUNATIC_LAST_MOVE;
            break;
        }

        if (boss->ai_count == 0) {
            if (boss->position.x > -boss->position.z + boss->home.x + boss->home.z) {
                lunatic_position.x = boss->home.x - 400.0;
                lunatic_position.z = boss->home.z - 400.0;
                lunatic_velocity.x = (lunatic_position.x - boss->position.x) / 70.0;
                lunatic_velocity.z = (lunatic_position.z - boss->position.z) / 70.0;
            } else {
                lunatic_position.x = boss->home.x + 400.0;
                lunatic_position.z = boss->home.z + 400.0;
                lunatic_velocity.x = (lunatic_position.x - boss->position.x) / 70.0;
                lunatic_velocity.z = (lunatic_position.z - boss->position.z) / 70.0;
            }
            lunatic_velocity.y = 0.0f;
            boss->ai_count = 82;
            boss->ai_count2 = 2;
            boss->motion_stretch = 0.5f;
            sound_play(SE_WATER_ATTACK);
            alcatraz_boss_set_shot_motion(boss, shot_motions, ATTACK_READY);
            ride_set_height_limits(120.0f, 100.0f);
        } else if (--boss->ai_count > 1) {
            if (boss->end_pose <= 0) {
                boss->motion_stretch = 0.5f;
                target = boss->aim;
                VEC_INC_BY(target, player_direction, 4.0f);
                shot_create(&target, &boss->parts[PART_LEFT_HAND].pos, &boss->velocity, SHOT_NORMAL, 0);
                switch (boss->ai_count2) {
                case 2:
                    alcatraz_boss_set_shot_motion(boss, shot_motions, ATTACK_FIRE);
                    boss->ai_count2--;
                    break;
                case 1:
                    alcatraz_boss_set_shot_motion(boss, shot_motions, ATTACK_END);
                    boss->ai_count2--;
                    break;
                }
            }
            if (boss->distance > 800.0f) {
                if (boss->ai_count2 <= 0)
                    boss->ai_count = 2;
                else
                    boss->ai_vector = vec_zero;
            } else
                boss->ai_vector = lunatic_velocity;
        } else {
            boss->ai_count = 0;
            boss->now_mode = LUNATIC_CHOICE_ATTACK;
        }
        break;

    case LUNATIC_LAST_MOVE:
        if (boss->ai_count == 0) {
            f32 length;

            lunatic_velocity.x = 1100.0f;
            lunatic_velocity.y = 100.0f;
            lunatic_velocity.z = -4100.0f;
            VEC_SUB(lunatic_velocity, lunatic_velocity, boss->position);
            length = square_root(lunatic_velocity.x * lunatic_velocity.x
                + lunatic_velocity.z * lunatic_velocity.z);
            VEC_MUL(lunatic_velocity, lunatic_velocity, 9.0f / length);
            boss->ai_count = (s32)(length / 9.0f) + 2;
        } else if (--boss->ai_count > 1) {
            boss->ai_vector.x = lunatic_velocity.x;
            boss->ai_vector.z = lunatic_velocity.z;
        } else if (boss->ai_count == 1) {
            boss->ai_vector = vec_zero;
            boss->velocity = vec_zero;
            boss->ai_count = -2;
        } else if (boss->ai_count < -1) {
            VEC_SUB(target, player_position, boss->position);
            VEC_MUL(target, target, 0.1 / boss->distance);
            lunatic_position.x = boss->position.x + target.x;
            lunatic_position.y = boss->position.y;
            lunatic_position.z = boss->position.z + target.z;
            lunatic_velocity.x *= 0.2;
            lunatic_velocity.y = 0.0f;
            lunatic_velocity.z *= 0.2;
            boss->ai_vector = vec_zero;
            boss->now_mode = LUNATIC_DOWN;
            boss->ai_count = 0;
            motion_start(boss, BOSS_MOTION_CROUCH);
        }
        break;

    case LUNATIC_UP:
    case LUNATIC_ATTACK_LAST:
    case LUNATIC_CRISIS:
    case LUNATIC_DEAD:
        alcatraz_boss_invincible = 0;
    case LUNATIC_DOWN:
    case LUNATIC_DOWN_INWATER:
    case LUNATIC_ATTACK_INWATER:
    case LUNATIC_UP_INWATER:
        alcatraz_boss_last_phase(boss, &lunatic_position, &lunatic_velocity);
        done = 1;
        break;

    case LUNATIC_JUMP:
    case LUNATIC_STRAIGHT:
    case LUNATIC_REAR:
    case LUNATIC_AVOID:
        break;

    case LUNATIC_YARARE:
    default:
        boss->now_mode = LUNATIC_WAIT;
        break;
    }

    if (done == 0) {
        if (lunatic_height + lunatic_jump_speed < 100.0 && lunatic_jump_speed <= 0.0) {
            lunatic_height = boss->position.y = 100.0f;
            lunatic_jump_speed = 0.0f;
        } else {
            lunatic_jump_speed -= GRAVITY;
            lunatic_height += lunatic_jump_speed;
            boss->position.y = lunatic_height;
            boss->velocity.y = boss->ai_vector.y = 0.0f;
        }
    }
}

#define NEXT_WEAPON_DUE \
    ((alcatraz_boss_weapon == WEAPON_NONE && boss->life <= alcatraz_boss_life_limits[LIMIT_CANNON]) || \
     (alcatraz_boss_weapon <= WEAPON_CANNON_LOST && boss->life <= alcatraz_boss_life_limits[LIMIT_MISSILE]))
#define SHOOT(type, number) ({ \
    Vec muzzle; \
\
    mat_apply(heavy_offset, &muzzle); \
    shot_create(&player_position, &muzzle, &boss->velocity, type, number); \
})

void alcatraz_boss_heavy_ai(Enemy *boss)
{
    Vec way;
    Vec target;
    Vec start;
    s32 limit;

    if (boss->age <= 3) {
        heavy_unused = 0;
        boss->now_mode = HEAVY_START;
        heavy_attacks_left = 0;
        boss->ai_count2 = 0;
        alcatraz_boss_weapon = WEAPON_NONE;
        boss->age++;
    }

    alcatraz_boss_light_fade = 1.0f;
    alcatraz_boss_light_level = 1.0f;
    if (NEXT_WEAPON_DUE)
        alcatraz_boss_invincible = 1;
    VEC_SUB(way, boss->position, player_position);

    switch (boss->now_mode) {
    case HEAVY_WAIT:
        VEC_ADD(boss->ai_vector, boss->ai_vector, vec_zero);
        if (boss->distance < 4000.0f) {
            boss->ai_count = 0;
            boss->now_mode = HEAVY_MOVE;
        }
        break;

    case HEAVY_YARARE:
        boss->now_mode = HEAVY_MOVE;
    case HEAVY_MOVE:
        if (boss->distance > 1800.0f)
            boss->now_mode = HEAVY_WAIT;
        if (alcatraz_boss_recoil_life - alcatraz_boss_life > 30) {
            motion_start(boss, BOSS_MOTION_RECOIL);
            alcatraz_boss_recoil_life = alcatraz_boss_life;
        }

        if (time_limit - scene_time > 600) {
            heavy_sway = sin_angle(boss->ai_count2 * 64);
            if (NEXT_WEAPON_DUE) {
                if (heavy_sway > -0.05 || heavy_sway < 0.05) {
                    VEC_SUB(target, player_position, boss->position);
                    VEC_MUL(target, target, 0.1 / boss->distance);
                    heavy_position.x = boss->position.x + target.x;
                    heavy_position.y = boss->position.y;
                    heavy_position.z = boss->position.z + target.z;
                    heavy_velocity.x = boss->velocity.x;
                    heavy_velocity.y = 0.0f;
                    heavy_velocity.z = boss->velocity.z;
                    boss->ai_vector.y = 0.0f;
                    boss->ai_vector.x = 0.0f;
                    boss->ai_vector.z = 0.0f;
                    alcatraz_boss_invincible = 1;
                    alcatraz_boss_jets_open = 1;
                    boss->now_mode = HEAVY_DOWN;
                    boss->ai_count = 0;
                    heavy_dive_start = boss->body_offset.y;
                    heavy_sway = 0.0f;
                    motion_start(boss, BOSS_MOTION_CROUCH);
                    return;
                }
            }
        }

        if (heavy_sway > 0.8) {
            if (--heavy_attacks_left > 0) {
                boss->now_mode = HEAVY_ATTACK;
                boss->ai_count = 1;
            }
        } else if (heavy_sway < -0.95) {
            if (--heavy_attacks_left > 0) {
                boss->now_mode = HEAVY_RUSH;
                boss->ai_count = 1;
            }
        } else {
            heavy_attacks_left = 3;
        }
    case HEAVY_ATTACK:
    case HEAVY_RUSH:
        {
            s32 angle;
            s32 turn;

            VEC_SUB(way, boss->position, player_position);
            angle = (s16)atan2_angle(way.x, -way.z);
            turn = (angle - boss->rotation.y) & 0xffff;
            if (turn > 1024 && turn < 32768)
                boss->rotation.y += 1024;
            else if (turn > 32768 && turn < 64512)
                boss->rotation.y -= 1024;
            else
                boss->rotation.y = angle;
            boss->rotation.y = angle;
        }

        VEC_MUL(boss->ai_vector, way, 1.0f / boss->distance);
        heavy_sway = sin_angle(boss->ai_count2 * 256) * 2.0;
        boss->ai_vector.x -= heavy_sway;
        boss->ai_vector.z += heavy_sway;
        heavy_sway = sin_angle(boss->ai_count2 * 64) * 2.0;
        boss->ai_vector.x -= heavy_sway;
        boss->ai_vector.z -= heavy_sway;
        if (boss->position.x > boss->home.x + 500.0f)
            boss->ai_vector.x -= 1.5;
        else if (boss->position.x < boss->home.x - 500.0f)
            boss->ai_vector.x += 1.5;
        if (boss->position.z > boss->home.z + 500.0f)
            boss->ai_vector.z -= 1.5;
        else if (boss->position.z < boss->home.z - 500.0f)
            boss->ai_vector.z += 1.5;
        if (boss->position.y < HOVER_MIN)
            boss->ai_vector.y = 1.0f;
        else if (boss->position.y > HOVER_MAX)
            boss->ai_vector.y = -1.0f;
        else
            boss->ai_vector.y = 0.0f;
        boss->ai_count2++;
        break;

    case HEAVY_DOWN:
        if (heavy_position.y < DIVE_HEIGHT) {
            boss->now_mode = HEAVY_DOWN_INWATER;
            boss->ai_count = 30;
            target = heavy_position;
            target.y = SEA_HEIGHT;
            flipbook_create(&target, &vec_zero, &vec_zero, FLIPBOOK_WATER_ENTER_SPLASH, 1.6f);
            sound_play(SE_WATER_FALL);
        }

        if (boss->ai_count == 0) {
            heavy_sway = heavy_dive_start - boss->body_offset.y;
            if (boss->end_pose <= 0) {
                heavy_velocity.y = 2.0f;
                if (boss->end_pose <= 0)
                    motion_start(boss, BOSS_MOTION_FLY);
                boss->ai_count++;
            }
        } else if (boss->ai_count > 0) {
            if (boss->end_pose <= 0)
                motion_start(boss, BOSS_MOTION_FLY);
            heavy_velocity.y -= GRAVITY;
            heavy_sway *= 0.9;
        }

        VEC_ADD(heavy_position, heavy_position, heavy_velocity);
        boss->position = heavy_position;
        boss->position.y -= heavy_sway * 30.0f;
        break;

    case HEAVY_DOWN_INWATER:
        if (boss->end_pose <= 0)
            motion_start(boss, BOSS_MOTION_FLY);
        if (--boss->ai_count >= 0) {
            alcatraz_boss_light_fade = (f32)boss->ai_count / 30.0;
            alcatraz_boss_light_level = (f32)boss->ai_count / 30.0;
        } else {
            alcatraz_boss_light_fade = 0.0f;
            alcatraz_boss_light_level = 0.0f;
        }

        if (boss->position.y < 0.0) {
            ride_set_height_limits(150.0f, 140.0f);
            ride_set_rate(2);
            heavy_position.x = boss->home.x;
            heavy_position.y = 0.0f;
            heavy_position.z = boss->home.z;
            boss->ai_count = 110;
            boss->ai_count2 = -1;
            boss->now_mode = HEAVY_ATTACK_INWATER;
            break;
        }

        heavy_velocity.y -= GRAVITY;
        VEC_ADD(heavy_position, heavy_position, heavy_velocity);
        boss->position = heavy_position;
        boss->velocity = vec_zero;
        break;

    case HEAVY_ATTACK_INWATER:
        alcatraz_boss_light_fade = 0.0f;
        alcatraz_boss_light_level = 0.0f;
        if (--boss->ai_count < 0) {
            Vec place;

            place = vec_zero;
            place.x = -sin_angle(player_angles.y) * 280.0 * 2.0;
            place.z = cos_angle(player_angles.y) * 280.0 * 2.0;
            VEC_ADD(place, place, player_position);
            place.y = 0.0f;
            heavy_position = place;
            boss->position = heavy_position;
            boss->now_mode = HEAVY_UP_INWATER;
            boss->ai_count = 60;
            boss->ai_count2 = 0;
            alcatraz_boss_fade_time = 60.0f;
            alcatraz_boss_weapon++;
            break;
        }

        if (boss->ai_count == 50) {
            Vec place;

            place = vec_zero;
            place.x = -sin_angle(player_angles.y) * 280.0 * 2.0;
            place.z = cos_angle(player_angles.y) * 280.0 * 2.0;
            VEC_ADD(place, place, player_position);
            place.y = 0.0f;
            if (place.z - boss->home.z > -(place.x - boss->home.x)) {
                place.x = boss->home.x + 280.0 / 1.41421356;
                place.z = boss->home.z + 280.0 / 1.41421356;
            } else {
                place.x = boss->home.x - 280.0 / 1.41421356;
                place.z = boss->home.z - 280.0 / 1.41421356;
            }
            heavy_position = place;
            boss->position = heavy_position;
        }

        boss->position = heavy_position;
        break;

    case HEAVY_UP_INWATER:
        if (--boss->ai_count >= 0) {
            alcatraz_boss_light_fade = (alcatraz_boss_fade_time
                - (f32)boss->ai_count) / alcatraz_boss_fade_time;
            alcatraz_boss_light_level = (alcatraz_boss_fade_time
                - (f32)boss->ai_count) / alcatraz_boss_fade_time;
        }

        if (boss->position.y > SEA_HEIGHT) {
            alcatraz_boss_invincible = 0;
            boss->now_mode = HEAVY_UP;
            flipbook_create(&boss->position, &vec_zero, &vec_zero, FLIPBOOK_WATER_LEAVE_SPLASH, 1.0f);
            sound_play(SE_WATER_LEAVE);
        }

        limit = active_player_count == 2 ? 86 : 43;
        if (++boss->ai_count2 < limit) {
            if (boss->ai_count2 % 7 == 0) {
                s32 number;
                f32 shift;

                if (boss->ai_count <= 42)
                    number = boss->ai_count2 / 7;
                else
                    number = (boss->ai_count2 - 43) / 7;
                target = start = boss->position;
                start.y = 30.0f;
                target.y = (f32)random_next() / 32767.0 * 60.0 + 90.0;
                VEC_SUB(heavy_offset, boss->position, player_position);
                VEC_MUL(heavy_offset, heavy_offset, 30.0f / boss->distance);
                target.x -= heavy_offset.x / 5.0f;
                target.z -= heavy_offset.z / 5.0f;
                way = player_velocity;
                VEC_MUL(way, way, 5.0f);
                if (number <= 2) {
                    start.x += heavy_offset.x * 0.8;
                    start.z += heavy_offset.z * 0.8;
                    target.x += heavy_offset.x * 0.8;
                    target.z += heavy_offset.z * 0.8;
                } else {
                    start.x -= heavy_offset.x * 0.8;
                    start.z -= heavy_offset.z * 0.8;
                    target.x -= heavy_offset.x * 0.8;
                    target.z -= heavy_offset.z * 0.8;
                }
                number = number % 3 - 1;
                start.x += (f64)(heavy_offset.z * (f32)number);
                start.z -= (f64)(heavy_offset.x * (f32)number);
                target.x += (f64)(heavy_offset.z * (f32)number);
                target.z -= (f64)(heavy_offset.x * (f32)number);
                shift = (random_next() / 32767 - 0.5) * 60.0;
                start.x = shift + start.x;
                target.x = shift + target.x;
                shift = (random_next() / 32767 - 0.5) * 60.0;
                start.z = shift + start.z;
                target.z = shift + target.z;
                shot_create(&target, &start, &way, SHOT_WINGED, 0);
            }
        }

        if (boss->ai_count2 > 60)
            boss->ai_vector.y = 3.0f;
        else
            boss->ai_vector.y = 0.0f;
        boss->ai_vector.x = player_velocity.x;
        boss->ai_vector.z = player_velocity.z;
        break;

    case HEAVY_UP:
        if (boss->position.y > 100.0) {
            ride_set_rate(3);
            ride_set_height_limits(150.0f, 140.0f);
            boss->now_mode = HEAVY_ATTACK_SPECIAL;
            boss->ai_count = 50;
            boss->ai_count3 = 0;
            boss->ai_vector.y = 0.0f;
            heavy_special_step = 0;
            heavy_offset = vec_zero;
            break;
        }

        boss->ai_vector.x = 0.0f;
        boss->ai_vector.z = 0.0f;
        boss->ai_vector.y = 1.2f;
        boss->velocity.x = 0.0f;
        boss->velocity.z = 0.0f;
        break;

    case HEAVY_ATTACK_SPECIAL:
        if (++boss->ai_count3 % 3 == 0)
            ride_set_rate(3);
        else
            ride_set_rate(2);
        VEC_ADD(boss->ai_vector, vec_zero, vec_zero);
        heavy_offset.z *= 0.9;
        heavy_offset.x *= 0.9;
        if (alcatraz_boss_weapon == WEAPON_CANNON || alcatraz_boss_weapon == WEAPON_CANNON_LOST) {
            boss->ai_vector.x = player_velocity.x * 0.6 + heavy_offset.x;
            boss->ai_vector.z = player_velocity.z * 0.6 + heavy_offset.z;
        } else if (alcatraz_boss_weapon == WEAPON_MISSILE || alcatraz_boss_weapon == WEAPON_MISSILE_LOST) {
            boss->ai_vector.x = player_velocity.x * 0.6 - player_velocity.z * 0.001 + heavy_offset.x;
            boss->ai_vector.z = player_velocity.z * 0.6 + player_velocity.x * 0.001 + heavy_offset.z;
        }

        boss->velocity.y = 0.0f;
        if (boss->ai_count < 0) {
            switch (alcatraz_boss_weapon) {
            case WEAPON_CANNON:
                if (boss->life < alcatraz_boss_life_limits[LIMIT_CANNON_DROP] && heavy_special_step <= 3)
                    heavy_special_step = 10;
                if (heavy_special_step == 0) {
                    boss->motion_stretch = 0.3f;
                    motion_start(boss, BOSS_MOTION_CANNON_AIM);
                    boss->ai_count2 = 40;
                    heavy_special_step += 3;
                } else if (heavy_special_step == 3 && boss->end_pose <= 0) {
                    if (--boss->ai_count2 > 0) {
                        boss->end_pose = 1;
                    } else {
                        boss->motion_stretch = 1.0f;
                        heavy_offset.x = 0.0f;
                        heavy_offset.y = -28.0f;
                        heavy_offset.z = 7.25f;
                        mat_push_empty();
                        mat_load(&boss->parts[PART_RIGHT_HAND].matrix);
                        {
                            Vec muzzle;

                            mat_apply(heavy_offset, &muzzle);
                            mat_pop();
                            shot_create(&player_position, &muzzle, &boss->velocity, SHOT_CANNON, 0);
                        }
                        VEC_SUB(heavy_offset, boss->position, player_position);
                        heavy_sway = square_root(heavy_offset.x * heavy_offset.x
                            + heavy_offset.z * heavy_offset.z);
                        VEC_MUL(heavy_offset, heavy_offset, 30.0f / heavy_sway);
                        motion_start(boss, BOSS_MOTION_CANNON_SHOT);
                        heavy_special_step++;
                    }
                } else if (heavy_special_step == 4 && boss->end_pose <= 0) {
                    motion_start(boss, BOSS_MOTION_CANNON_END);
                    heavy_special_step++;
                } else if (heavy_special_step == 5 && boss->end_pose <= 0) {
                    if (boss->life >= alcatraz_boss_life_limits[LIMIT_CANNON])
                        boss->life = alcatraz_boss_life_limits[LIMIT_CANNON] - 1;
                    motion_start(boss, BOSS_MOTION_CANNON_THROW);
                    VEC_SUB(heavy_offset, player_position, boss->position);
                    VEC_MUL(heavy_offset, heavy_offset, 2.0 / boss->distance);
                    heavy_sway = heavy_offset.x;
                    heavy_offset.x = heavy_offset.z * 1.5;
                    heavy_offset.z = heavy_offset.z - heavy_sway * 1.5;
                    VEC_ADD(heavy_offset, heavy_offset, boss->ai_vector);
                    heavy_offset.y = 0.8f;
                    alcatraz_boss_weapon_create(MODEL_CANNON, boss->parts[PART_RIGHT_HAND].matrix,
                        &heavy_offset, &boss->parts[PART_RIGHT_HAND].pos, 336, 256, 256);
                    alcatraz_boss_weapon++;
                    heavy_special_step++;
                } else if (heavy_special_step == 10) {
                    motion_start(boss, BOSS_MOTION_RECOIL);
                    VEC_SUB(heavy_offset, player_position, boss->position);
                    VEC_MUL(heavy_offset, heavy_offset, 2.0 / boss->distance);
                    heavy_sway = heavy_offset.x;
                    heavy_offset.x = heavy_offset.z;
                    heavy_offset.z = heavy_offset.z - heavy_sway;
                    VEC_ADD(heavy_offset, heavy_offset, boss->ai_vector);
                    heavy_offset.y = 0.8f;
                    alcatraz_boss_weapon_create(MODEL_CANNON, boss->parts[PART_RIGHT_HAND].matrix,
                        &heavy_offset, &boss->parts[PART_RIGHT_HAND].pos, 336, 256, 256);
                    alcatraz_boss_weapon++;
                    heavy_special_step++;
                }
                break;
            case WEAPON_MISSILE:
                if (boss->life < alcatraz_boss_life_limits[LIMIT_LUNATIC] && heavy_special_step <= 9)
                    heavy_special_step = 20;
                if (heavy_special_step == 0) {
                    motion_start(boss, BOSS_MOTION_MISSILE_AIM);
                    heavy_special_step++;
                    boss->ai_count2 = 40;
                } else if (heavy_special_step == 1 && boss->end_pose <= 0) {
                    if (--boss->ai_count2 > 0) {
                        boss->end_pose = 1;
                    } else {
                        s32 type;

                        type = active_player_count == 2 ? SHOT_NORMAL : SHOT_BOSS;
                        heavy_offset.x = -1.027f;
                        heavy_offset.y = -16.5f;
                        heavy_offset.z = 25.18f;
                        mat_push_empty();
                        mat_load(&boss->parts[PART_RIGHT_HAND].matrix);
                        SHOOT(type, 2);
                        heavy_offset.z = 17.92f;
                        SHOOT(type, 0);
                        heavy_offset.z = 10.66f;
                        SHOOT(type, 4);
                        mat_pop();
                        heavy_offset.x = 6.24f;
                        heavy_offset.y = -16.5f;
                        heavy_offset.z = 25.18f;
                        mat_push_empty();
                        mat_load(&boss->parts[PART_RIGHT_HAND].matrix);
                        SHOOT(type, 1);
                        heavy_offset.z = 17.92f;
                        SHOOT(type, 0);
                        heavy_offset.z = 10.66f;
                        SHOOT(type, 3);
                        mat_pop();
                        motion_start(boss, BOSS_MOTION_MISSILE_SHOT);
                        VEC_SUB(heavy_offset, boss->position, player_position);
                        heavy_sway = square_root(heavy_offset.x * heavy_offset.x
                            + heavy_offset.z * heavy_offset.z);
                        VEC_MUL(heavy_offset, heavy_offset, 10.0f / heavy_sway);
                        heavy_special_step = 3;
                    }
                } else if (heavy_special_step == 3 && boss->end_pose <= 0) {
                    boss->motion_stretch = 1.0f;
                    motion_start(boss, BOSS_MOTION_MISSILE_END);
                    heavy_special_step++;
                } else if (heavy_special_step == 4 && boss->end_pose <= 0) {
                    if (boss->life >= alcatraz_boss_life_limits[LIMIT_MISSILE])
                        boss->life = alcatraz_boss_life_limits[LIMIT_MISSILE] - 1;
                    motion_start(boss, BOSS_MOTION_MISSILE_THROW);
                    VEC_SUB(heavy_offset, player_position, boss->position);
                    VEC_MUL(heavy_offset, heavy_offset, 1.0 / boss->distance);
                    heavy_sway = heavy_offset.x;
                    heavy_offset.x = heavy_offset.z * 2.0;
                    heavy_offset.z = heavy_offset.z - heavy_sway * 2.0;
                    VEC_ADD(heavy_offset, heavy_offset, boss->ai_vector);
                    heavy_offset.y = -0.3f;
                    alcatraz_boss_weapon_create(MODEL_MISSILE, boss->parts[PART_RIGHT_HAND].matrix,
                        &heavy_offset, &boss->parts[PART_RIGHT_HAND].pos, 336, 256, 144);
                    alcatraz_boss_weapon++;
                    heavy_special_step++;
                } else if (heavy_special_step == 20) {
                    motion_start(boss, BOSS_MOTION_RECOIL);
                    VEC_SUB(heavy_offset, player_position, boss->position);
                    VEC_MUL(heavy_offset, heavy_offset, 1.0 / boss->distance);
                    heavy_sway = heavy_offset.x;
                    heavy_offset.x = heavy_offset.z * 2.0;
                    heavy_offset.z = heavy_offset.z - heavy_sway * 2.0;
                    VEC_ADD(heavy_offset, heavy_offset, boss->ai_vector);
                    heavy_offset.y = -0.3f;
                    alcatraz_boss_weapon_create(MODEL_MISSILE, boss->parts[PART_RIGHT_HAND].matrix,
                        &heavy_offset, &boss->parts[PART_RIGHT_HAND].pos, 336, 256, 144);
                    alcatraz_boss_jets_open = 0;
                    alcatraz_boss_weapon++;
                    heavy_special_step++;
                }
                break;
            case WEAPON_CANNON_LOST:
                ride_set_rate(3);
                ride_set_height_limits(120.0f, 100.0f);
                alcatraz_boss_recoil_life = alcatraz_boss_life;
                alcatraz_boss_jets_open = 0;
                boss->now_mode = HEAVY_WAIT;
                break;
            case WEAPON_MISSILE_LOST:
                ride_set_rate(3);
                ride_set_height_limits(120.0f, 100.0f);
                alcatraz_boss_jets_open = 1;
                boss->now_mode = LUNATIC_WAIT;
                break;
            }
        }

        boss->ai_count--;
        break;

    case HEAVY_START:
        boss->rotation.y = (player_angles.y - 32768) & 0xffff;
        if (boss->ai_count == 0) {
            alcatraz_boss_debug_flag = 0;
            alcatraz_boss_recoil_life = alcatraz_boss_life;
            boss->position.x = 1048.0f;
            boss->position.y = -100.0f;
            boss->position.z = -4120.0f;
            heavy_position = boss->position;
            heavy_velocity = vec_zero;
            boss->ai_vector = heavy_velocity;
            alcatraz_boss_light_fade = 0.0f;
            alcatraz_boss_light_level = 0.0f;
            boss->ai_count2 = 30;
            boss->ai_count = 1;
        } else if (boss->ai_count == 1) {
            if (--boss->ai_count2 >= 0) {
                alcatraz_boss_light_fade = (f32)(30 - boss->ai_count) / 30.0f;
                alcatraz_boss_light_level = (f32)(30 - boss->ai_count) / 30.0f;
            }
            if (boss->position.y > SEA_HEIGHT) {
                flipbook_create(&boss->position, &vec_zero, &vec_zero, FLIPBOOK_WATER_LEAVE_SPLASH, 1.6f);
                sound_play(SE_WATER_LEAVE);
                boss->ai_count = 2;
                boss->ai_count2 = 70;
            }
            boss->ai_vector.y = 3.0f;
        } else if (boss->ai_count == 2) {
            if (--boss->ai_count2 < 0) {
                alcatraz_boss_set_shot_motion(boss, shot_motions, ATTACK_READY);
                sound_play(SE_WATER_ATTACK);
                boss->ai_count = 3;
                boss->ai_count2 = 82;
                boss->ai_count3 = 2;
            }
            boss->ai_vector.x = 0.0f;
            boss->ai_vector.z = 0.0f;
            if (boss->end_pose <= 0)
                motion_start(boss, BOSS_MOTION_MOVE_FRONT);
            if (boss->position.y < HOVER_MIN)
                boss->ai_vector.y = 1.0f;
            else if (boss->position.y > HOVER_MAX)
                boss->ai_vector.y = -1.0f;
            else
                boss->ai_vector.y = 0.0f;
        } else if (boss->ai_count == 3) {
            if (boss->end_pose <= 0) {
                boss->motion_stretch = 0.5f;
                switch (boss->ai_count3) {
                case 2:
                    alcatraz_boss_set_shot_motion(boss, shot_motions, ATTACK_FIRE);
                    shot_create(&player_position, &boss->parts[PART_LEFT_HAND].pos, &boss->velocity,
                        SHOT_NORMAL, 0);
                    boss->ai_count3--;
                    break;
                case 1:
                    alcatraz_boss_set_shot_motion(boss, shot_motions, ATTACK_END);
                    shot_create(&player_position, &boss->parts[PART_LEFT_HAND].pos, &boss->velocity,
                        SHOT_NORMAL, 0);
                    boss->ai_count3--;
                    break;
                default:
                    motion_start(boss, BOSS_MOTION_MOVE_BACK);
                    break;
                }
            }
            if (--boss->ai_count2 <= 1) {
                boss->ai_count = 0;
                boss->now_mode = HEAVY_WAIT;
                boss->ai_vector.y = 0.0f;
                boss->ai_vector.x = 0.0f;
            }
            VEC_SUB(heavy_velocity, boss->home, boss->position);
            VEC_MUL(heavy_velocity, heavy_velocity, (f32)(0.9 / boss->ai_count2));
            heavy_velocity.y = 0.0f;
            boss->ai_vector = heavy_velocity;
            if (boss->position.y < HOVER_MIN)
                boss->ai_vector.y = 1.0f;
            else if (boss->position.y > HOVER_MAX)
                boss->ai_vector.y = -1.0f;
            else
                boss->ai_vector.y = 0.0f;
        } else {
            boss->now_mode = HEAVY_WAIT;
        }
        break;

    default:
        boss->now_mode = HEAVY_WAIT;
        break;
    }
}

#define DAMAGE(two_players, one_player) \
    if (active_player_count == 2) \
        alcatraz_boss_life -= two_players; \
    else \
        alcatraz_boss_life -= one_player

void alcatraz_boss_damage(Enemy *boss)
{
    s32 hits;
    s32 i;

    if (alcatraz_boss_invincible == 0) {
        if (boss->life != alcatraz_boss_life) {
            if (alcatraz_boss_armor <= 3) {
                DAMAGE(7, 9);
            } else if (alcatraz_boss_weapon > WEAPON_MISSILE_LOST) {
                DAMAGE(2, 3);
            } else {
                DAMAGE(9, 12);
            }
        } else {
            hits = 0;
            for (i = 0; i < PART_COUNT; i++) {
                Part *part = enemy_part_find(i, boss);

                if (part->health != 50) {
                    if (hits == 0) {
                        if (part->type == PART_LEFT_FOREARM) {
                            if (alcatraz_boss_armor == 1) {
                                DAMAGE(15, 18);
                            } else if (alcatraz_boss_weapon > WEAPON_MISSILE_LOST) {
                                DAMAGE(4, 6);
                            } else {
                                DAMAGE(19, 24);
                            }
                        } else {
                            if (alcatraz_boss_armor == 1) {
                                DAMAGE(7, 9);
                            } else if (alcatraz_boss_weapon > WEAPON_MISSILE_LOST) {
                                DAMAGE(2, 3);
                            } else {
                                DAMAGE(9, 12);
                            }
                        }
                        hits++;
                    }
                    part->health = 50;
                }
            }
        }
    }

    boss->life = alcatraz_boss_life;
}

void alcatraz_boss_armor_part_break(Part *part)
{
    s32 i, j;
    Vec place;

    if (part->state < PART_DESTROYED) {
        part->timer--;
        if (part->timer <= 0) {
            part->state = PART_DESTROYED;
            for (i = 0; i < 4; i++) {
                place = part->pos;
                for (j = 0; j < (s32)part->pos.x % 3 + 1; j++)
                    AXIS(place, i) += ((s32)part->pos.z % 9 + 1) * part->speed.x * 0.15;
                flipbook_create(&place, &part->speed, &vec_zero, FLIPBOOK_DEBRIS_BLAST,
                    (f32)((s32)part->pos.x % 7 + 3) * 2.0 * 0.1);
            }
            debris_create(0, 0, 2, &part->pos, &vec_zero, &vec_zero, 5.0f);
            enemy_part_models_set(part);
            part->mode = PART_STEADY;
            alcatraz_boss_jets_open = 1;
        }
    }
}

void alcatraz_boss_armor_break(Enemy *boss)
{
    s32 i;

    for (i = 0; i < PART_COUNT; i++) {
        alcatraz_boss_armor_part_break(enemy_part_find(i, boss));
        fragment_burst_create_up(&boss->center, 1.0f);
        sound_play(SE_WRECK_2);
        sound_play(SE_WRECK_6);
    }
}

void alcatraz_boss_init(Enemy *boss)
{
    alcatraz_boss_life_limits[LIMIT_DEAD] = 100;
    alcatraz_boss_life_limits[LIMIT_UNUSED] = 100;
    alcatraz_boss_life_limits[LIMIT_LAST_PHASE] = 268;
    alcatraz_boss_life_limits[LIMIT_LUNATIC] = 700;
    alcatraz_boss_life_limits[LIMIT_MISSILE] = 790;
    alcatraz_boss_life_limits[LIMIT_CANNON_DROP] = 1060;
    alcatraz_boss_life_limits[LIMIT_CANNON] = 1150;
    alcatraz_boss_life_limits[LIMIT_FULL] = 1420;
    alcatraz_boss_life = 1420;
    alcatraz_boss_life_bar = 1420;
    alcatraz_boss_armor_life = 700;
    alcatraz_boss_jets_open = 0;
    lunatic_started = 0;
    boss->home.x = 230.0f;
    boss->home.y = 100.0f;
    boss->home.z = -3500.0f;
    alcatraz_boss_aim_weapon = 0;
    alcatraz_boss_invincible = 0;
    alcatraz_boss_light_fade = alcatraz_boss_light_level = 1.0f;
    ride_set_rate(3);
    ride_set_height_limits(120.0f, 100.0f);
    alcatraz_boss_charge(boss, CHARGE_STOP);
    boss_gauge_reset();
}

void alcatraz_boss_move(Enemy *boss)
{
    Vec way;
    Vec away;
    f32 distance;
    Enemy *other;

    if (boss->life > alcatraz_boss_armor_life) {
        alcatraz_boss_armor = 1;
        if (boss->now_mode > LUNATIC_FLAG)
            boss->now_mode = HEAVY_WAIT;
    } else if (alcatraz_boss_armor) {
        alcatraz_boss_armor_break(boss);
        alcatraz_boss_armor = 0;
        alcatraz_boss_jets_open = 1;
    }

    if (boss->life < alcatraz_boss_life_limits[LIMIT_LUNATIC]) {
        if (boss->now_mode < LUNATIC_FLAG && boss->now_mode != HEAVY_ATTACK_SPECIAL)
            boss->now_mode = LUNATIC_WAIT;
    }

    if (boss->now_mode < LUNATIC_WAIT)
        alcatraz_boss_heavy_ai(boss);
    else
        alcatraz_boss_lunatic_ai(boss);
    for (other = enemy_list; other; other = other->older) {
        if (boss != other) {
            distance = enemy_distances[boss->index][other->index];
            if (distance < 3600.0f) {
                distance = vec_distance_xz_squared(&boss->position, &other->position);
                if (boss->fear > 5)
                    boss->fear -= 80;
                if (distance < 1600.0f) {
                    VEC_SUB(way, boss->center, other->center);
                    way = vec_unit(&way);
                    VEC_INC_BY(boss->ai_vector, way, 0.5);
                    if (boss->ai_state == AI_NOMOVE)
                        boss->ai_state = AI_MOVE;
                }
            }
        }
    }

    if (boss->distance < 20.0f) {
        away = boss->center;
        VEC_SUB(away, away, player_position);
        away.y = 0.0f;
        distance = 1.0f - vec_normalize(&away, &away) / 20.0f;
        if (distance < 0.0f)
            distance = 0.0f;
        VEC_ADD(boss->ai_vector, boss->ai_vector, away);
    }

    if (boss->now_mode != LUNATIC_DEAD)
        ai_fly_avoid_walls(boss);
    alcatraz_boss_choose_motion(boss);
    boss->jump_speed = boss->rotation.y;
    boss->goal_offset = boss->ai_vector;
}

void alcatraz_boss_stand(Enemy *boss)
{
    if (boss->end_pose <= 0) {
        text_locate(5, 30);
        boss->motion_stretch = 1.0f;
        boss->ai_count = 0;
        motion_start(boss, BOSS_MOTION_STAND);
    }
}

void alcatraz_boss_run(Enemy *boss)
{
    if (boss->age <= 3)
        alcatraz_boss_init(boss);
    alcatraz_boss_attack(boss);
    alcatraz_boss_move(boss);
    alcatraz_boss_stand(boss);
    alcatraz_boss_damage(boss);
    boss->goal = boss->position;
    boss->ai_state = AI_MOVE;
    if (pads[0].pressed & 4) {
        if (alcatraz_boss_weapon <= WEAPON_MISSILE) {
            boss->life = alcatraz_boss_life_limits[LIMIT_LUNATIC] - 2;
            alcatraz_boss_life = alcatraz_boss_life_limits[LIMIT_LUNATIC] - 2;
            alcatraz_boss_weapon = WEAPON_MISSILE_LOST;
        } else {
            boss->life = alcatraz_boss_life_limits[LIMIT_LAST_PHASE];
            alcatraz_boss_life = alcatraz_boss_life_limits[LIMIT_LAST_PHASE];
            boss->now_mode = LUNATIC_WAIT;
            alcatraz_boss_weapon = WEAPON_MISSILE_LOST;
        }
    }
}

char *alcatraz_boss_action_names[] = {
    "AI_NOMOVE",
    "AI_WAIT",
    "AI_MOVE",
    "AI_ATTACK",
    "AI_NIGE",
    "AI_FALL",
    "AI_YARARE",
    "AI_DEAD",
    "AI_LOOKFORWEAPON",
    "AI_YOKE",
};

char *alcatraz_boss_mode_names[] = {
    "HEAVY_WAIT",
    "HEAVY_YARARE",
    "HEAVY_MOVE",
    "HEAVY_DOWN",
    "HEAVY_DOWN_INWATER",
    "HEAVY_ATTACK_INWATER",
    "HEAVY_UP_INWATER",
    "HEAVY_UP",
    "HEAVY_ATTACK",
    "HEAVY_RUSH",
    "HEAVY_ATTACK_SPECIAL",
    "HEAVY_START",
    "MODE_12",
    "MODE_13",
    "MODE_14",
    "MODE_15",
    "MODE_16",
    "MODE_17",
    "MODE_18",
    "MODE_19",
    "LUNATIC_FLAG",
    "LUNATIC_YARARE",
    "LUNATIC_WAIT",
    "LUNATIC_CHOICE_ATTACK",
    "LUNATIC_ZIGZAG",
    "LUNATIC_JUMP",
    "LUNATIC_BIGJUMP",
    "LUNATIC_STRAIGHT",
    "LUNATIC_REAR",
    "LUNATIC_APPROACH",
    "LUNATIC_ESCAPE",
    "LUNATIC_AVOID",
    "LUNATIC_LAST_MOVE",
    "LUNATIC_DOWN",
    "LUNATIC_DOWN_INWATER",
    "LUNATIC_ATTACK_INWATER",
    "LUNATIC_UP_INWATER",
    "LUNATIC_UP",
    "LUNATIC_ATTACK_LAST",
    "LUNATIC_CRISIS",
    "LUNATIC_DEAD",
};

void alcatraz_boss_debug_print(Enemy *boss)
{
    text_locate(5, 6);
    text_printf("Life    : %d", boss->life);
    text_locate(5, 7);
    text_printf("NowPos  : X=%f, Y=%f, Z=%f", boss->position.x, boss->position.y, boss->position.z);
    text_locate(5, 8);
    text_printf("PlayPos : X=%f, Y=%f, Z=%f", player_position.x, player_position.y, player_position.z);
    text_locate(5, 9);
    text_printf("EmyV    : X=%f, Y=%f, Z=%f", boss->velocity.x, boss->velocity.y, boss->velocity.z);
    text_locate(5, 10);
    text_printf("AIVect  : X=%f, Y=%f, Z=%f", boss->ai_vector.x, boss->ai_vector.y, boss->ai_vector.z);
    text_locate(5, 11);
    text_printf("Dist    : %f", boss->distance);
    text_locate(5, 12);
    text_printf("angry   : %d", boss->angry);
    text_locate(5, 13);
    text_printf("fear    : %d", boss->fear);
    text_locate(5, 14);
    text_printf("AIcnt   : %d", boss->ai_count);
    text_locate(5, 15);
    text_printf("AIcnt2  : %d", boss->ai_count2);
    text_locate(5, 16);
    text_printf("AIcnt3  : %d", boss->ai_count3);
    text_locate(5, 17);
    text_printf("AISTATE : ");
    text_printf(alcatraz_boss_action_names[boss->ai_state]);
    text_locate(5, 18);
    text_printf("NOWMDOE : ");
    text_printf(alcatraz_boss_mode_names[boss->now_mode]);
    text_locate(5, 19);
    text_printf("EndPose : ");
    text_printf("%d", boss->end_pose);
    text_locate(5, 20);
    text_printf("armer   : ");
    text_printf("%d", alcatraz_boss_armor);
    text_locate(5, 21);
    text_printf("wep     : ");
    text_printf("%d", alcatraz_boss_weapon);
    text_locate(5, 22);
    text_printf("Limit   : ");
    text_printf("%3.2f", (f32)(time_limit - scene_time) / 60.0);
    text_locate(5, 31);
    text_printf("dbgflag = %d", alcatraz_boss_debug_flag);
}
