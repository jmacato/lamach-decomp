#include "translate.h"
#include "enemy.h"
#include "boss.h"
#include "ai.h"
#include "camera.h"
#include "game.h"
#include "ride.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"

#define FAR 3.40282347e38
#define TIME_LIMIT 10800

extern void ride_set_height_limits();

void boss_chain_test_update(void)
{
    ride_set_height_limits(FAR, boss_count(ENEMY_COUNT_ALIVE) * 10.0f * (sin_angle(play_time << 5) + 1.0f) + 50.0f);
    if (boss_count(ENEMY_COUNT_ALIVE) <= 0)
        stage_end_flags |= STAGE_CLEAR;
    if (stage_end_flags & STAGE_FINISHED)
        stage_next_state();
}

void boss_chain_test_create(void)
{
    Boss *first, *second, *third, *fourth, *fifth, *sixth, *seventh;
    f32 x, y, z;

    stage_update_hook = boss_chain_test_update;
    x = 0.0f;
    y = 1000.0f;
    z = 4000.0f;

    first = boss_create(x, y - 70.0f, z, 0, 0, 0, 0, BOSS_WALKER);
    second = boss_create(x + 100.0f, y + 10.0f, z + 80.0f, 0, 0, 0, 0, BOSS_WALKER);
    second->parent = (Actor *)first;
    third = boss_create(x - 100.0f, y, z + 160.0f, 0, 0, 0, 0, BOSS_WALKER);
    third->parent = (Actor *)second;
    fourth = boss_create(x, y, z + 30.0f + 240.0f, 0, 0, 0, 0, BOSS_WALKER);
    fourth->parent = (Actor *)third;
    fifth = boss_create(x + 100.0f, y - 60.0f, z + 300.0f, 0, 0, 0, 0, BOSS_WALKER);
    fifth->parent = (Actor *)fourth;
    sixth = boss_create(x - 100.0f, y + 40.0f, z + 360.0f, 0, 0, 0, 0, BOSS_WALKER);
    sixth->parent = (Actor *)fifth;
    seventh = boss_create(x, y - 30.0f, z + 420.0f, 0, 0, 0, 0, BOSS_WALKER);
    seventh->parent = (Actor *)sixth;

    music_change_start(3, 120, 50);
    warning_job_create(3);
}

void boss_chain_test_start(void)
{
    scene_reset();
    ride_start();
    player_position = vec_zero;
    player_position.z = 5000.0f;
    camera_start();
    light_select(LIGHT_LAS_VEGAS);
    sound_play_music(BGM_LAS_VEGAS);
    wave_script_start(3);
    ride_set_height_limits(FAR, 50.0);

    time_limit = TIME_LIMIT;
    stage_step = 0;
    stage_update_hook = boss_chain_test_update;
    vehicle_create(VEHICLE_VEGAS_GROUND, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    vegas_boss_start();
}
