#include "translate.h"
#include "enemy.h"
#include "light.h"
#include "path.h"
#include "task.h"
#include "game.h"
#include "ai.h"
#include "camera.h"
#include "message.h"
#include "movie.h"
#include "prop.h"
#include "ride.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"
#include "rom/culling.h"

#define VALLEY_SPEECH 4

#define PATHS 4

extern Vec valley_flight_position;
extern s32 valley_flight_timer;
extern const CameraPath *valley_path;
extern s32 valley_path_number;
extern u32 valley_path_end;
extern s32 valley_path_stopped;
extern s32 valley_path_mode;
extern f32 valley_path_time;
extern f32 valley_path_step;
extern Vehicle *valley_airship_hatch;
extern Vehicle *valley_airship;
extern Vehicle *valley_airship_bridge;

extern void ride_set_look_point(const Vec *);
extern void ride_move_fast_to(Vec *);
extern void aircraft_jet_flame_create();

void valley_alarm_enemies(void)
{
    sound_play(SE_TANK_STOP);
    enemy_send_all(MESSAGE_CALM_DOWN);
}

void valley_check_end(void)
{
    if (stage_end_flags & STAGE_FINISHED)
        stage_next_state();
}

void valley_update(void)
{
    wave_script_run();
    valley_check_end();
}

void valley_end_flight_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;

    valley_flight_position.y += 0.15f;
    valley_flight_position.x -= 0.35f;
    valley_flight_position.z += 2.8f;
    ride_move_fast_to(&valley_flight_position);
    if (valley_flight_timer-- <= 0) {
        stage_end_flags |= STAGE_CLEAR;
        speech_job_stop(VALLEY_SPEECH, 3);
        task_delete(task);
    }
}

void valley_end_flight_start(void)
{
    static const Vec start = { -100.12689f, 208.8337f, -617.263f };
    static const Vec look_point = { -0.12689f, 103.861f, -527.6174f };
    Enemy *enemy;

    for (enemy = enemy_list; enemy; enemy = enemy->older)
        enemy_die(enemy);
    valley_flight_position = start;
    task_create_after(sizeof(Task), valley_end_flight_run, game_task);
    ride_set_look_point(&look_point);
    valley_flight_timer = 600;
    player_gun_enable(0);
    joining_closed = 1;
    stage_update_hook = valley_check_end;
}

void valley_fly_low(void)
{
    ride_set_height_limits(27.70501f, -50.0f);
}

void valley_fly_high(void)
{
    ride_set_height_limits(300.0f, -50.0f);
}

void valley_fly_very_high(void)
{
    ride_set_height_limits(300.0f, 150.0f);
}

void valley_set_floor_distance(void)
{
    ride_set_floor_distance(30.0f);
}

void valley_start_siren(void)
{
    aircraft_hatch_set(1);
    sound_repeat_start(SE_AIRSHIP_HATCH_ALARM, 60, 5);
}

void valley_leave_path(void)
{
    ride_release();
    ride_set_height_limits(27.70501f, -50.0f);
    ride_set_move_point(path_target);
}

void valley_path_reset(void)
{
    valley_path_number = 0;
}

void valley_path_stop(void)
{
    valley_path_stopped = 1;
}

void valley_path_join(void)
{
    valley_path_step = 1.0f;
    valley_path_mode = PATH_FULL;
    ride_join_path(&valley_path_time, valley_path_time + 50.0f);
}

void valley_path_slow_down_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (valley_path_time > 835.0f) {
        if (valley_path_mode)
            valley_path_step = 0.0f;
        task_delete(task);
    }
}

void valley_path_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;

    valley_path_time += valley_path_step;
    if (valley_path_time > valley_path_end || valley_path_stopped) {
        task_delete(task);
        return;
    }
    ride_update_path(valley_path, valley_path_time, valley_path_step, 0, valley_path_mode);
}

void valley_path_start_next(void)
{
    const CameraPath *paths[PATHS] = { valley_path_0, valley_path_1, valley_path_2, valley_path_3 };
    f32 steps[PATHS] = { 1.0f, 3.0f, 1.0f, 1.0f };

    valley_path = paths[valley_path_number];
    rom_bank_select(BANK_CULLING);
    valley_path_end = valley_path[PATH_END];
    valley_path_time = 0.0f;
    valley_path_step = steps[valley_path_number];
    valley_path_mode = PATH_LOOK_ONLY;
    valley_path_stopped = 0;
    ride_start_path(valley_path, 0.0f, 1.0f);
    task_create_after(sizeof(Task), valley_path_run, game_task);
    if (valley_path_number == 0)
        task_create_last(sizeof(Task), valley_path_slow_down_run);
    valley_path_number++;
}

void valley_start(void)
{
    static const Vec look_point = { -0.828372f, -114.739f, 1459.11f };

    scene_reset();
    stage_end_flags |= STAGE_IS_LAST;
    ride_start();
    player_position.x = 0.0f;
    player_position.y = -1000.0f;
    player_position.z = 7000.0f;
    player_angles.x = 0;
    player_angles.y = 0x8000;
    player_angles.z = 0;
    valley_path_reset();
    camera_start();
    light_select(LIGHT_VALLEY_OF_FIRE);
    sound_play_music(BGM_VALLEY_OF_FIRE);
    wave_script_start(WAVES_VALLEY);
    ride_set_look_point(&look_point);
    time_limit = 21600;
    stage_step = 0;
    stage_update_hook = valley_update;
    draw_distance = 10000.0f;

    valley_airship_hatch = vehicle_create(VEHICLE_AIRCRAFT, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    valley_airship = vehicle_create(VEHICLE_AIRCRAFT_HULL, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    valley_airship_bridge = vehicle_create(VEHICLE_AIRCRAFT_CORE, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    aircraft_start(valley_airship_bridge);
    aircraft_mission_show();
    {
        s32 i;
        Vec turrets[4] = {
            { 225.0f, 158.5f, 540.0f }, { -225.0f, 158.5f, 540.0f },
            { 225.0f, 135.0f, 830.0f }, { -225.0f, 135.0f, 830.0f }
        };

        for (i = 0; i < COUNT(turrets); i++)
            prop_create_id(turrets[i].x, turrets[i].y, turrets[i].z, 0, 0, 0,
                (Actor *)valley_airship, PROP_SHIP_GUN_LARGE);
    }
    {
        s32 i;
        Vec turrets[7] = {
            { 175.0f, 55.0f, 55.0f }, { -175.0f, 55.0f, 55.0f },
            { 135.0f, 85.0f, 1070.0f }, { -135.0f, 85.0f, 1070.0f },
            { 135.0f, 85.0f, 1150.0f }, { -135.0f, 85.0f, 1150.0f },
            { 0.0f, 150.0f, -440.0f }
        };

        for (i = 0; i < COUNT(turrets); i++)
            prop_create_id(turrets[i].x, turrets[i].y, turrets[i].z, 0, 0, 0,
                (Actor *)valley_airship, PROP_SHIP_GUN_MEDIUM);
    }
    {
        s32 i;
        Vec turrets[8] = {
            { 103.0f, 126.0f, -160.0f }, { -103.0f, 126.0f, -160.0f },
            { 105.0f, 130.0f, -80.0f }, { -105.0f, 130.0f, -80.0f },
            { 101.0f, 135.5f, 40.0f }, { -101.0f, 135.5f, 40.0f },
            { 101.0f, 135.5f, 120.0f }, { -101.0f, 135.5f, 120.0f }
        };
        f32 rolls[8] = { 35.0f, -35.0f, 35.0f, -35.0f, 35.0f, -35.0f, 35.0f, -35.0f };

        for (i = 0; i < COUNT(turrets); i++)
            prop_create_id(turrets[i].x, turrets[i].y, turrets[i].z, 0, 0, rolls[i] * 32768.0 / 180.0,
                (Actor *)valley_airship, PROP_SHIP_GUN_SMALL);
    }
    {
        s32 i;
        Vec flames[5] = {
            { 1300.0f, 97.0f, 1050.0f }, { -1300.0f, 97.0f, 1050.0f },
            { 960.0f, -108.0f, 950.0f }, { -960.0f, -108.0f, 950.0f },
            { 0.0f, 513.0f, 1600.0f }
        };

        for (i = 0; i < COUNT(flames); i++)
            aircraft_jet_flame_create(&flames[i], random_range(0, 20));
    }
    movie_start(MOVIE_VALLEY_START);
}
