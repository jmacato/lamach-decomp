#include "translate.h"
#include "enemy.h"
#include "boss.h"
#include "light.h"
#include "path.h"
#include "message.h"
#include "game.h"
#include "ai.h"
#include "camera.h"
#include "prop.h"
#include "ride.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"
#include "vector.h"

enum {
    BATTLE_APPROACH,
    BATTLE_ATTACK,
    BATTLE_FINISH,
    BATTLE_OVER
};

#define JUMP_OUT_DISTANCE 20.0f
#define FINISH_LIFE 140
#define FINISH_TIME 100.0f

extern s32 la_boss_path_number;
extern f32 la_boss_path_time;
extern f32 la_boss_path_speed;
extern const CameraPath *la_boss_path;
extern s32 la_boss_path_end;
extern s32 la_boss_id;

void crew_jump_out_both(s32 kind, Vec *position, Angles *rotation)
{
    Enemy *enemy;
    Vec direction;
    s32 angle;

    angle = rotation->y - QUARTER_TURN;
    direction.x = -sin_angle(angle);
    direction.y = 0.0f;
    direction.z = cos_angle(angle);
    enemy = enemy_create(position->x + direction.x * JUMP_OUT_DISTANCE, position->y,
        position->z + direction.z * JUMP_OUT_DISTANCE, 0, rotation->y - QUARTER_TURN, 0, 0, kind);
    message_send(enemy->id, MESSAGE_PUSH_MODE, sizeof(Vec))->value = AI_MODE_FALL;
    enemy->velocity = direction;

    angle = rotation->y + QUARTER_TURN;
    direction.x = -sin_angle(angle);
    direction.y = 0.0f;
    direction.z = cos_angle(angle);
    enemy = enemy_create(position->x + direction.x * JUMP_OUT_DISTANCE, position->y,
        position->z + direction.z * JUMP_OUT_DISTANCE, 0, rotation->y + QUARTER_TURN, 0, 0, kind);
    message_send(enemy->id, MESSAGE_PUSH_MODE, sizeof(s32))->value = AI_MODE_FALL;
    enemy->velocity = direction;
}

void crew_jump_out_one(s32 kind, Vec *position, Angles *rotation)
{
    Enemy *enemy;
    Vec direction;
    s32 angle = rotation->y - QUARTER_TURN;

    direction.x = -sin_angle(angle);
    direction.y = 0.0f;
    direction.z = cos_angle(angle);
    enemy = enemy_create(position->x + direction.x * JUMP_OUT_DISTANCE, position->y,
        position->z + direction.z * JUMP_OUT_DISTANCE, 0, rotation->y - QUARTER_TURN, 0, 0, kind);
    message_send(enemy->id, MESSAGE_PUSH_MODE, sizeof(Vec))->value = AI_MODE_FALL;
    enemy->velocity = direction;
}

void crew_jump_out_soldiers(Vec *position, Angles *rotation)
{
    crew_jump_out_both(ENEMY_SOLDIER, position, rotation);
}

const u32 la_boss_approach_path[] = {
#include "assets/00109EB8.inc"
};
const u32 la_boss_finish_path[] = {
#include "assets/0010FC8C.inc"
};

void la_boss_battle_update(void)
{
    Boss *boss;

    if (game_flags & GAME_STOP_SCENE)
        return;

    switch (stage_step) {
    case BATTLE_APPROACH:
        if (la_boss_path_time > 1000.0f)
            stage_step = BATTLE_ATTACK;
        la_boss_path_time += la_boss_path_speed;
        ride_update_path(la_boss_path, la_boss_path_time, la_boss_path_speed, 0, PATH_FULL);
        break;
    case BATTLE_ATTACK:
        boss = boss_find(la_boss_id);
        if (boss && boss->life < FINISH_LIFE) {
            stage_step = BATTLE_FINISH;
            la_boss_path = la_boss_finish_path;
            la_boss_path_time = 0.0f;
            la_boss_path_speed = 1.0f;
            ride_join_path(&la_boss_path_time, FINISH_TIME);
        }
        break;
    case BATTLE_FINISH:
        la_boss_path_time += la_boss_path_speed;
        ride_update_path(la_boss_path, la_boss_path_time, la_boss_path_speed, 0, PATH_FULL);
        if (!boss_find(la_boss_id)) {
            speech_job_stop(0, 8);
            stage_end_flags |= STAGE_CLEAR;
            stage_step = BATTLE_OVER;
        }
        break;
    default:
        stage_end_flags |= STAGE_CLEAR;
        break;
    }

    los_angeles_boss_check_end();
}

void la_boss_battle_start(void)
{
    Boss *leader;
    Boss *engine;

    la_boss_path = la_boss_approach_path;
    rom_bank_select(BANK_CULLING);
    la_boss_path_end = la_boss_path[PATH_END];
    la_boss_path_time = 0.0f;
    la_boss_path_speed = 1.0f;
    player_position = *ride_start_path(la_boss_path, 0.0f, 1.0f);
    camera_start();
    ride_set_rate(RIDE_RATE_DEFAULT);
    light_select(LIGHT_LOS_ANGELES_BOSS);

    if (path_target) {
        leader = boss_create(path_target->x, path_target->y + 400.0f, path_target->z + 200.0f,
            0, 0, 0, 0, BOSS_AIRCRAFT);
        la_boss_id = leader->id;
        engine = boss_create(0.0f, 0.0f, 0.0f, 0, 0, 0, 0, BOSS_AIRCRAFT_RIGHT_ENGINE);
        engine->parent = (Actor *)leader;
        engine->target_rank = -1;
        engine = boss_create(0.0f, 0.0f, 0.0f, 0, 0, 0, 0, BOSS_AIRCRAFT_LEFT_ENGINE);
        engine->parent = (Actor *)leader;
        engine->target_rank = -1;
    }

    stage_step = BATTLE_APPROACH;
    stage_update_hook = la_boss_battle_update;
    music_change_start(1, 120, 50);
    warning_job_create(3);
    la_boss_path_number = 10;
    la_scenery_init(&la_boss_path_time, &la_boss_path_number);
    la_boss_traffic_start();
}

void la_boss_battle_test(void)
{
    scene_reset();
    vehicle_create(VEHICLE_LA_GROUND, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    vehicle_create(VEHICLE_LA_SCENERY, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    light_select(LIGHT_LOS_ANGELES);
    la_boss_battle_start();
}

void la_street_props_create(void)
{
    f32 x;

    for (x = 500.0f; x < 630.0f; x += 25.0f)
        prop_create_id(x, 6.0f, -2350.0f, 0, 0, 8192, 0, PROP_BOMB_WITH_SHADOW);
    for (x = 500.0f; x < 630.0f; x += 25.0f)
        prop_create_id(x, 6.0f, -2250.0f, 0, 0, 8192, 0, PROP_BOMB_WITH_SHADOW);
}
