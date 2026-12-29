#include "translate.h"
#include "enemy.h"
#include "camera.h"
#include "light.h"
#include "path.h"
#include "task.h"
#include "game.h"
#include "ai.h"
#include "civilian.h"
#include "effect.h"
#include "message.h"
#include "movie.h"
#include "prop.h"
#include "ride.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"
#include "rom/culling.h"

#define ALCATRAZ_SPEECH 2

#define PATHS 6
#define LAST_PATH 5

#define BOSS_LEVEL 2

extern s32 alcatraz_ships_moving;
extern Vehicle *alcatraz_hovercraft;
extern s32 alcatraz_boss_timer;
extern const CameraPath *alcatraz_path;
extern s32 alcatraz_path_number;
extern u32 alcatraz_path_end;
extern u32 alcatraz_path_loop;
extern s32 alcatraz_intro_stopped;
extern s32 alcatraz_path_stopped;
extern f32 alcatraz_path_time;
extern f32 alcatraz_path_step;
extern Vehicle *alcatraz_ground_vehicle;
extern f32 alcatraz_time;
extern Vec alcatraz_circle_center;
extern Vec alcatraz_circle_position;
extern s32 alcatraz_circle_angle;
extern s32 alcatraz_circle_turn;
extern f32 alcatraz_circle_radius;
extern f32 alcatraz_circle_growth;

extern void ride_set_look_point(const Vec *);

void alcatraz_boss_start(void);
void alcatraz_boss_update(void);

void alcatraz_speech_start(void)
{
    speech_job_create(ALCATRAZ_SPEECH, 0);
}

void alcatraz_mark_on(void)
{
    ride_mark_on();
    ride_set_rate(1);
}

void alcatraz_mark_off(void)
{
    ride_mark_off();
    ride_set_rate(RIDE_RATE_START);
}

void alcatraz_ride_slow_down(void)
{
    ride_set_rate(4);
}

void alcatraz_remove_enemies(void)
{
    Enemy *enemy;

    for (enemy = enemy_list; enemy; enemy = enemy->older)
        enemy->flags = ACTOR_REMOVE;
}

s32 alcatraz_are_ships_moving(void)
{
    return alcatraz_ships_moving;
}

void alcatraz_boss_wait_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;

    if (alcatraz_boss_timer-- < 70) {
        enemy_send_all(MESSAGE_DROP_PARENT);
        task_delete(task);
    }
}

void alcatraz_hovercraft_attack_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;

    if (alcatraz_boss_timer-- < 330) {
        alcatraz_remove_enemies();
        enemy_create_id(-44.975452f, 63.06789f, -4.544092f, 0, 0, 0, alcatraz_hovercraft, ENEMY_HOVERCRAFT_CREW);
        enemy_create_id(-13.821203f, 63.06787f, 7.573481f, 0, 0, 0, alcatraz_hovercraft, ENEMY_HOVERCRAFT_CREW);
        task->run = alcatraz_boss_wait_run;
    }
}

void alcatraz_hovercraft_leave_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;

    if (alcatraz_boss_timer-- < 0) {
        alcatraz_remove_enemies();
        civilian_kill_all();
        ride_set_height_limits(F32_MAX, 100.0f);
        alcatraz_boss_start();
        task_delete(task);
    }
}

void alcatraz_hovercraft_start(void)
{
    alcatraz_hovercraft = alcatraz_create_hovercraft(alcatraz_are_ships_moving);
    alcatraz_boss_timer = 340;
    task_create_after(sizeof(Task), alcatraz_hovercraft_attack_run, game_task);
    alcatraz_create_bodies();
}

void alcatraz_boss_scene_start(void)
{
    alcatraz_ships_moving = 1;
    enemy_create_id(-29.398327f, 63.06789f, 1.5146945f, 0, 0, 0, alcatraz_hovercraft, ENEMY_HOVERCRAFT_LEADER);
    enemy_create_id(-44.975452f, 63.06789f, -4.544092f, 0, 0, 0, alcatraz_hovercraft, ENEMY_HOVERCRAFT_CREW);
    enemy_create_id(-13.821203f, 63.06787f, 7.573481f, 0, 0, 0, alcatraz_hovercraft, ENEMY_HOVERCRAFT_CREW);
    movie_start(MOVIE_ALCATRAZ_MIDDLE);
    speech_job_create(ALCATRAZ_SPEECH, 1);
    alcatraz_mark_on();
    alcatraz_boss_timer = 1160;
    task_create_after(sizeof(Task), alcatraz_hovercraft_leave_run, game_task);
}

void alcatraz_destroy_first_gun(void)
{
    alcatraz_destroy_gun(0);
}

void alcatraz_destroy_second_gun(void)
{
    alcatraz_destroy_gun(1);
}

void alcatraz_destroy_fourth_gun(void)
{
    alcatraz_destroy_gun(3);
}

void alcatraz_intro_path_stop(void)
{
    alcatraz_intro_stopped = 1;
}

void alcatraz_path_stop(void)
{
    alcatraz_path_stopped = 1;
}

void alcatraz_path_reset(void)
{
    alcatraz_path_number = 0;
}

void alcatraz_loop_path_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;

    alcatraz_path_time += alcatraz_path_step;
    if (alcatraz_path_time > alcatraz_path_end) {
        alcatraz_path_time = alcatraz_path_loop;
        if (alcatraz_path != alcatraz_loop_path) {
            alcatraz_path = alcatraz_loop_path;
            rom_bank_select(BANK_CULLING);
            alcatraz_path_end = alcatraz_path[PATH_END];
            alcatraz_path_loop = alcatraz_path[PATH_LOOP];
        }
    }
    ride_update_path(alcatraz_path, alcatraz_path_time, alcatraz_path_step, 0, PATH_LOOK_ONLY);
    if (alcatraz_path_stopped)
        task_delete(task);
}

void alcatraz_path_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;

    alcatraz_path_time += alcatraz_path_step;
    if (alcatraz_path_time > alcatraz_path_end || alcatraz_path_stopped) {
        if (alcatraz_path_number == LAST_PATH)
            wave_send_enemies_home();
        task_delete(task);
        return;
    }
    ride_update_path(alcatraz_path, alcatraz_path_time, alcatraz_path_step, 0, PATH_LOOK_ONLY);
}

void alcatraz_path_start_next(void)
{
    const CameraPath *paths[PATHS] = {
        alcatraz_path_0, alcatraz_path_1, alcatraz_path_2,
        alcatraz_path_3, alcatraz_path_4, alcatraz_path_5
    };
    void (*runs[PATHS])(Task *) = {
        alcatraz_loop_path_run, 0, alcatraz_path_run,
        alcatraz_path_run, alcatraz_path_run, alcatraz_path_run
    };
    f32 steps[PATHS] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.65f };

    alcatraz_path = paths[alcatraz_path_number];
    rom_bank_select(BANK_CULLING);
    alcatraz_path_end = alcatraz_path[PATH_END];
    alcatraz_path_loop = 0;
    alcatraz_path_time = 0.0f;
    alcatraz_path_step = steps[alcatraz_path_number];
    alcatraz_path_stopped = 0;
    if (alcatraz_path_number != 1) {
        ride_start_path(alcatraz_path, 0.0f, 1.0f);
        task_create_after(sizeof(Task), runs[alcatraz_path_number], game_task);
    }
    alcatraz_path_number++;
}

void alcatraz_intro_path_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;

    alcatraz_path_time += alcatraz_path_step;
    if (alcatraz_path_time > alcatraz_path_end || alcatraz_intro_stopped) {
        task_delete(task);
        return;
    }
    ride_update_path(alcatraz_path, alcatraz_path_time, alcatraz_path_step, 0, PATH_FULL);
}

void alcatraz_intro_path_start(void)
{
    alcatraz_path = alcatraz_intro_path;
    rom_bank_select(BANK_CULLING);
    alcatraz_path_end = alcatraz_path_loop = alcatraz_path[PATH_END];
    alcatraz_path_time = 0.0f;
    alcatraz_path_step = 6.0f;
    alcatraz_intro_stopped = 0;
    task_create_after(sizeof(Task), alcatraz_intro_path_run, game_task);
}

void alcatraz_check_end(void)
{
    if (stage_end_flags & STAGE_FINISHED)
        stage_next_state();
}

void alcatraz_update(void)
{
    f32 last_time;

    wave_script_run();
    last_time = alcatraz_time;
    alcatraz_time += FRAME_SECONDS;
    if (alcatraz_time > 30.0f && last_time < 30.0f)
        fog_blend_start(40.0f);
    alcatraz_check_end();
}

void alcatraz_circle_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    alcatraz_circle_position.x = alcatraz_circle_center.x
        - sin_angle(alcatraz_circle_angle) * alcatraz_circle_radius;
    alcatraz_circle_position.z = alcatraz_circle_center.z
        + cos_angle(alcatraz_circle_angle) * alcatraz_circle_radius;
    alcatraz_circle_position.y += 1.0f;
    alcatraz_circle_angle += alcatraz_circle_turn;
    alcatraz_circle_turn *= 0.98f;
    alcatraz_circle_radius += alcatraz_circle_growth;
    alcatraz_circle_growth *= 0.99;
}

void alcatraz_circle_start(Vec *center)
{
    ride_get_position(&alcatraz_circle_position);
    alcatraz_circle_radius = vec_distance_xz(center, &alcatraz_circle_position);
    alcatraz_circle_center = *center;
    ride_set_look_point(&alcatraz_circle_center);
    ride_set_move_point(&alcatraz_circle_position);
    ride_set_rate(RIDE_RATE_FAST);
    alcatraz_circle_angle = -atan2_angle(alcatraz_circle_position.x - center->x,
        alcatraz_circle_position.z - center->z);
    alcatraz_circle_turn = -512;
    alcatraz_circle_growth = 20.0f;
    task_create_after(sizeof(Task), alcatraz_circle_run, game_task);
}

void alcatraz_boss_start(void)
{
    stage_update_hook = alcatraz_boss_update;
    music_change_start(BGM_ALCATRAZ_BOSS, 120, 50);
    warning_job_create(3);
    enemy_create_id(1048.0f, -100.0f, -4120.0f, 0, 0, 0, 0, ENEMY_HEAVY);
    speech_job_create(ALCATRAZ_SPEECH, 2);
    ride_set_rate(3);
    ride_set_height_sway(0);
    alcatraz_fragment_burst_create();
}

void alcatraz_boss_update(void)
{
    if (enemy_and_boss_count(BOSS_LEVEL) == 0) {
        stage_end_flags |= STAGE_CLEAR;
        speech_job_stop(ALCATRAZ_SPEECH, 4);
        stage_update_hook = alcatraz_check_end;
    }
    alcatraz_check_end();
}

void alcatraz_start(void)
{
    scene_reset();
    draw_distance = 8000.0f;
    enemy_fatal_speed = 100.0f;
    ride_start();
    alcatraz_intro_path_start();
    ride_start();
    player_position = *ride_start_path(alcatraz_path, alcatraz_path_time, 1.0f);
    camera_start();
    light_select(LIGHT_ALCATRAZ);
    sound_play_music(BGM_ALCATRAZ);
    wave_script_start(WAVES_ALCATRAZ);
    time_limit = 21000;
    stage_step = 0;
    stage_update_hook = alcatraz_update;
    ride_set_height_limits(350.0f, 130.0f);
    ride_set_height(20.0f);
    alcatraz_path_reset();
    alcatraz_time = 0.0f;
    alcatraz_ships_moving = 0;

    alcatraz_ground_vehicle = vehicle_create(VEHICLE_ALCATRAZ_GROUND, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    alcatraz_create_gun_towers();
    alcatraz_create_warships(alcatraz_are_ships_moving);
    alcatraz_scenery_stop(alcatraz_ground_vehicle);
    alcatraz_show_briefing();
    water_near_create(&camera.position);
    water_far_create(&camera.position);
    stage_smoke_create();
    alcatraz_props_create();
    movie_start(MOVIE_ALCATRAZ_START);
}
