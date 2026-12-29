#include "translate.h"
#include "boss.h"
#include "light.h"
#include "path.h"
#include "task.h"
#include "game.h"
#include "ai.h"
#include "camera.h"
#include "civilian.h"
#include "effect.h"
#include "movie.h"
#include "prop.h"
#include "ride.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"
#include "rom/culling.h"
#include "vector.h"

extern Vehicle **vegas_helicopter_slots[];
extern Vehicle *vegas_helicopters[];
extern Vec vegas_helicopter_center;
extern const CameraPath *vegas_path;
extern u32 vegas_path_end;
extern s32 vegas_path_stopped;
extern s32 vegas_path_mode;
extern f32 vegas_path_time;
extern f32 vegas_path_step;
extern s32 vegas_doors_open;
extern Vehicle **vegas_boss_carriers;
extern s32 vegas_boss_ids[];
extern s32 vegas_boss_timer;
extern s32 vegas_helicopter_timer;
extern s32 vegas_helicopter_wave;

extern void ride_set_look_point(const Vec *);

#define VEGAS_SPEECH 1

#define FIRST_WAVE_ENEMY 33
#define LATER_WAVE_ENEMY 13

#define BOSS_COUNT 5

void vegas_speech_start(void)
{
    speech_job_create(VEGAS_SPEECH, 1);
}

void vegas_path_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;

    vegas_path_time += vegas_path_step;
    if (vegas_path_time > vegas_path_end || vegas_path_stopped) {
        task_delete(task);
        return;
    }
    ride_update_path(vegas_path, vegas_path_time, vegas_path_step, 0, vegas_path_mode);
}

void vegas_path_start(void)
{
    vegas_path = vegas_path_0;
    rom_bank_select(BANK_CULLING);
    vegas_path_end = vegas_path[PATH_END];
    vegas_path_time = 0.0f;
    vegas_path_step = 4.0f;
    vegas_path_mode = PATH_LOOK_ONLY;
    vegas_path_stopped = 0;
    ride_start_path(vegas_path, 0.0f, 1.0f);
    task_create_after(sizeof(Task), vegas_path_run, game_task);
}

s32 vegas_are_doors_open(void)
{
    return vegas_doors_open;
}

void vegas_check_end(void)
{
    if (stage_end_flags & STAGE_FINISHED)
        stage_next_state();
}

void vegas_boss_update(void)
{
    Vec position;
    Boss *boss;
    f32 distance;
    f32 bottom;
    f32 nearest = F32_MAX;

    ride_get_position(&position);
    for (boss = boss_list; boss; boss = boss->older) {
        distance = vec_distance_xz(&position, &boss->center);
        if (distance < nearest)
            nearest = distance;
    }
    if (nearest < 800.0f)
        bottom = boss->center.y + 130.0f;
    else
        bottom = boss->center.y;
    ride_set_height_limits(F32_MAX, bottom);

    if (boss_count(2) <= 0) {
        stage_end_flags |= STAGE_CLEAR;
        speech_job_stop(VEGAS_SPEECH, 3);
        stage_update_hook = vegas_check_end;
    }
    vegas_check_end();
}

/* each boss hangs below its helicopter until its drop time */
void vegas_boss_carry(void)
{
    Vehicle **carrier = vegas_boss_carriers;
    s32 i;

    for (i = 0; i < BOSS_COUNT; carrier++, i++) {
        Boss *boss = boss_find(vegas_boss_ids[i]);

        if (boss) {
            s32 drop_times[BOSS_COUNT] = { 40, 27, 22, 0, 7 };

            if (vegas_boss_timer > drop_times[i]) {
                boss->position = (*carrier)->position;
                boss->position.y -= 120.0;
                boss->velocity = vec_zero;
            }
        }
    }
    if (!(game_flags & GAME_STOP_SCENE) && vegas_boss_timer-- <= 0)
        stage_update_hook = vegas_boss_update;
    vegas_boss_update();
    ride_set_height_limits(300.0f, 100.0f);
}

void vegas_boss_start(void)
{
    Vehicle **carrier;
    Boss *boss;
    Boss *last;
    s32 i;

    vegas_boss_carriers = vegas_create_boss_helicopters(vegas_are_doors_open, 1.0f);
    light_select(LIGHT_LAS_VEGAS_BOSS);
    carrier = vegas_boss_carriers;
    for (i = 0; i < BOSS_COUNT; carrier++, i++) {
        boss = boss_create((*carrier)->position.x, 1000.0f, (*carrier)->position.z, 0, 0, 0, 0, BOSS_WALKER);
        vegas_boss_ids[i] = boss->id;
        if (i > 0)
            boss->parent = (Actor *)last;
        last = boss;
    }
    vegas_boss_timer = 200;
    stage_update_hook = vegas_boss_carry;
    music_change_start(3, 120, 50);
    warning_job_create(3);
    speech_job_create(VEGAS_SPEECH, 2);
    vegas_boss_started = 1;
}

void vegas_update(void)
{
    if (wave_script_run()) {
        civilian_kill_all();
        ride_set_height_limits(F32_MAX, 100.0f);
        ride_limit_move_point();
        vegas_boss_start();
    }
    vegas_check_end();
}

void vegas_helicopters_update(void)
{
    f32 drop_times[3][4] = {
        { 250.0f, 240.0f, 230.0f, 260.0f },
        { 600.0f, 640.0f, 620.0f, 620.0f },
        { 390.0f, 380.0f, 350.0f, 310.0f },
    };
    s32 i;
    s32 done = 1;
    s32 count = 0;
    Vec *target = 0;

    if (!(game_flags & GAME_STOP_SCENE))
        vegas_helicopter_timer++;
    if (vegas_doors_open != 1) {
        if (vegas_helicopter_timer > drop_times[vegas_helicopter_wave][2] - 60.0f) {
            vegas_doors_open = 1;
            if (vegas_helicopter_wave == 0)
                speech_job_create(VEGAS_SPEECH, 0);
        }
    }

    vegas_helicopter_center = vec_zero;
    for (i = 0; i < 4; i++) {
        if (*vegas_helicopter_slots[i] && vegas_helicopters[i]) {
            if (vegas_helicopter_timer > drop_times[vegas_helicopter_wave][i]) {
                if (vegas_helicopter_wave == 0) {
                    if (i & 1)
                        crew_jump_out_both(FIRST_WAVE_ENEMY, &vegas_helicopters[i]->position,
                            &vegas_helicopters[i]->rotation);
                    else
                        crew_jump_out_one(FIRST_WAVE_ENEMY, &vegas_helicopters[i]->position,
                            &vegas_helicopters[i]->rotation);
                } else {
                    crew_jump_out_one(LATER_WAVE_ENEMY, &vegas_helicopters[i]->position,
                        &vegas_helicopters[i]->rotation);
                }
                vegas_helicopters[i] = 0;
            }
            done = 0;
            VEC_INC(vegas_helicopter_center, vegas_helicopters[i]->position);
            if (target == 0)
                target = &vegas_helicopters[i]->position;
            count++;
        }
    }

    if (done) {
        vegas_doors_open = 0;
        stage_update_hook = vegas_update;
        ride_set_look_point(0);
        ride_set_move_point(0);
        ride_set_height_limits(F32_MAX, 20.0f);
        vegas_helicopter_wave++;
    } else {
        f32 scale = 1.0f / count;

        VEC_SCALE(vegas_helicopter_center, scale);
        ride_set_look_point(target);
    }

    if (vegas_helicopter_timer < 180)
        ride_set_height_limits((180 - play_time) * (180 - play_time) * 0.005f + 150.0f, -F32_MAX);
    vegas_check_end();
}

void vegas_start_helicopters(Vehicle **vehicles, s32 count)
{
    Vec center = { 0.0f, 200.0f, 0.0f };
    s32 i;

    for (i = 0; i < count; vehicles++, i++) {
        vegas_helicopter_slots[i] = vehicles;
        vegas_helicopters[i] = *vehicles;
    }
    vegas_helicopter_center = center;
    ride_set_move_point(&vegas_helicopter_center);
    vegas_doors_open = 0;
    stage_update_hook = vegas_helicopters_update;
    vegas_helicopter_timer = 0;
}

void vegas_start_second_helicopters(void)
{
    vegas_start_helicopters(vegas_create_second_helicopters(vegas_are_doors_open, 0.5f), 4);
}

void vegas_start_third_helicopters(void)
{
    vegas_start_helicopters(vegas_create_third_helicopters(vegas_are_doors_open, 1.0f), 3);
}

void vegas_start_first_helicopters(void)
{
    stage_update_hook = vegas_helicopters_update;
    vegas_helicopter_wave = 0;
    vegas_start_helicopters(vegas_create_first_helicopters(vegas_are_doors_open, 1.0f), 4);
    vegas_props_create();
}

void vegas_start(void)
{
    Vehicle *ground;

    scene_reset();
    ride_start();
    player_position.x = -11.0f;
    player_position.y = 230.0f;
    player_position.z = -55.0f;
    player_angles.x = -3464;
    player_angles.y = 0;
    player_angles.z = 0;
    camera_start();
    light_select(LIGHT_LAS_VEGAS);
    sound_play_music(BGM_LAS_VEGAS);
    wave_script_start(WAVES_VEGAS);

    time_limit = 21600;
    stage_step = 0;
    stage_update_hook = vegas_start_first_helicopters;

    ground = vehicle_create(VEHICLE_VEGAS_GROUND, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    vegas_create_street_lights();
    vegas_create_parked_cars(ground);
    vegas_show_briefing();
    vegas_create_trucks();
    stage_smoke_create();
    movie_start(MOVIE_VEGAS_START);
    vegas_boss_started = 0;
}
