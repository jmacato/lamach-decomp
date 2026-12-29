#include "translate.h"
#include "fast_sqrt.h"
#include "enemy.h"
#include "light.h"
#include "vehicle.h"
#include "boss.h"
#include "path.h"
#include "task.h"
#include "game.h"
#include "message.h"
#include "movie.h"
#include "ai.h"
#include "camera.h"
#include "effect.h"
#include "prop.h"
#include "render.h"
#include "ride.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"
#include "rom/culling.h"
#include "vector.h"

typedef struct {
    u32 time;
    void (*call)(void);
} StageEvent;

/* One leg of the ride. The camera slows down from start to end, waits, and goes on at next. */
typedef struct {
    u32 start;
    u32 end;
    u32 pause;
    u32 next;
} RideLeg;

extern Vec los_angeles_boss_eye;
extern s32 los_angeles_boss_view_angle;
extern s32 los_angeles_boss_view_side;
extern u32 los_angeles_helicopter_1_time;
extern const CameraPath *los_angeles_ride_path;
extern s32 los_angeles_ride_part;
extern s32 los_angeles_ride_end;
extern f32 los_angeles_ride_speed;
extern f32 los_angeles_ride_new_speed;
extern f32 los_angeles_ride_step;
extern f32 los_angeles_ride_step_max;
extern f32 los_angeles_ride_step_up;
extern f32 los_angeles_ride_time;
extern f32 los_angeles_ride_next_time;
extern s32 los_angeles_ride_flags;
extern s32 los_angeles_waves_on;
extern s32 los_angeles_ride_pause;
extern const RideLeg *los_angeles_ride_leg;
extern f32 los_angeles_look_ahead;
extern s32 los_angeles_ride_can_go_on;
extern Vehicle **los_angeles_helicopter_1;
extern Vehicle **los_angeles_helicopter_2;
extern Vehicle *los_angeles_stage_vehicle;
extern s32 los_angeles_hatches_open;
extern s32 los_angeles_boss_view_timer;
extern Boss *los_angeles_boss;
extern f32 los_angeles_boss_radius;
extern s32 los_angeles_boss_view_far;
extern s32 los_angeles_path_view_end;
extern s32 los_angeles_path_view_on;
extern Vec los_angeles_tower_position;
extern const StageEvent *los_angeles_next_event;

extern void ride_set_look_point(const Vec *);
extern void la_scenery_init(f32 *, s32 *);

void los_angeles_check_end(void);
void los_angeles_select_path(s32 index);
void los_angeles_ride_speed_update(void);
void los_angeles_vehicles_create(void);

#define NEVER 0xFFFFFFFF
#define NO_LIMIT 0x7FFFFFFF
#define WAVES_TIME 400
#define PART_2_TIME 4000

/* a bit of los_angeles_ride_flags */
enum { RIDE_BRAKES = 4 };

s32 los_angeles_hatches_are_open(void)
{
    return los_angeles_hatches_open;
}

s32 los_angeles_hatches_stay_closed(void)
{
    return 0;
}

void los_angeles_kill_enemies(void)
{
    Enemy *enemy;

    for (enemy = enemy_list; enemy; enemy = enemy->older) {
        enemy_die(enemy);
    }
}

void los_angeles_remove_soldiers(void)
{
    Enemy *enemy;

    for (enemy = enemy_list; enemy; enemy = enemy->older) {
        if (enemy->type == ENEMY_SOLDIER) {
            enemy->flags = ACTOR_REMOVE;
        }
    }
}

void los_angeles_remove_fliers(void)
{
    Enemy *enemy;

    for (enemy = enemy_list; enemy; enemy = enemy->older) {
        if (enemy->type == ENEMY_JET_PACK || enemy->type == ENEMY_BIKE_RIDER) {
            enemy->flags = ACTOR_REMOVE;
        }
    }
}

void los_angeles_scene_draw(Vehicle *vehicle)
{
    node_draw_list(NODES_LA_BACKGROUND, 0);
}

void los_angeles_boss_check_end(void)
{
    los_angeles_check_end();
}

void los_angeles_check_end(void)
{
    if (stage_end_flags & STAGE_FINISHED)
        stage_next_state();
}

void los_angeles_boss_camera_step_back(void)
{
    los_angeles_boss_view_far = 1;
}

const RideLeg los_angeles_ride_legs[] = {
    { NEVER, 30, NO_LIMIT, 70 },
    { NEVER, 300, NO_LIMIT, WAVES_TIME },
    { 900, 960, NO_LIMIT, 750 },
    { NEVER, PART_2_TIME, 1, PART_2_TIME },
};

/* The start and the end of the leg after the last leg. */
const u32 los_angeles_ride_legs_end[] = { NEVER, NEVER };

void los_angeles_boss_camera_run(Task *task)
{
    f32 distance;

    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;
    if (los_angeles_boss_view_far == 0 && los_angeles_boss_view_timer-- < 0) {
        s32 angles[2] = { 0xC000, 0xA000 };

        los_angeles_boss_view_angle = angles[los_angeles_boss_view_side & 1];
        los_angeles_boss_view_side ^= 1;
        los_angeles_boss_view_timer = (random_next() & 0xFF) + 120;
    }
    distance = los_angeles_boss_radius + 20.0f;
    if (los_angeles_boss_view_far)
        distance += 70.0f;
    los_angeles_boss_view_far = 0;
    los_angeles_boss_eye.x = -sin_angle(los_angeles_boss_view_angle) * distance;
    los_angeles_boss_eye.z = cos_angle(los_angeles_boss_view_angle) * distance;
    los_angeles_boss_eye.y = 0.0f;
    VEC_INC(los_angeles_boss_eye, los_angeles_boss->center);
    ride_move_slow_to(&los_angeles_boss_eye);
}

void los_angeles_boss_wait_run(Task *task)
{
    Boss *boss;
    f32 radius;

    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (game_flags & GAME_STOP_SCENE)
        return;
    for (boss = boss_list; boss; boss = boss->older) {
        if (boss->target_rank >= 0) {
            los_angeles_boss = boss;
            radius = FAST_SQRT(boss->radius);
            los_angeles_boss_radius = radius;
            los_angeles_boss_view_timer = -1;
            ride_set_look_point(&boss->center);
            task->run = los_angeles_boss_camera_run;
            return;
        }
    }
}

void los_angeles_before_boss(void)
{
    wave_cue_run(los_angeles_ride_time);
    if (enemy_count(0) <= 0) {
        ride_set_height_limits(F32_MAX, 0.0f);
        ride_set_look_at_path(0);
        task_create_last(sizeof(Task), los_angeles_boss_wait_run);
        speech_job_create(0, 6);
        stage_step = 0;
        stage_update_hook = la_boss_battle_start;
        return;
    }
    los_angeles_check_end();
}

void los_angeles_set_path_view(s32 on, s32 limit)
{
    ride_set_look_at_path(on);
    los_angeles_path_view_on = on;
    los_angeles_path_view_end = limit;
}

void los_angeles_look_at_enemies(void)
{
    los_angeles_set_path_view(0, NO_LIMIT);
}

void los_angeles_look_along_path(void)
{
    los_angeles_set_path_view(1, NO_LIMIT);
}

void los_angeles_end_pause(void)
{
    if (los_angeles_ride_pause > 0)
        los_angeles_ride_pause = 1;
}

void los_angeles_stop_waves(void)
{
    if (los_angeles_ride_next_time < WAVES_TIME)
        los_angeles_waves_on = 0;
}

void los_angeles_ride(void)
{
    f32 value, rate;

    if (!(game_flags & GAME_STOP_SCENE) && ride_is_ready()) {
        if (los_angeles_ride_pause <= 0) {
            los_angeles_ride_speed_update();
            los_angeles_ride_time += los_angeles_ride_speed;
            if (!(los_angeles_ride_flags & RIDE_BRAKES)
                    && los_angeles_ride_time >= los_angeles_ride_leg->start) {
                los_angeles_ride_new_speed = 0.1f;
                value = (los_angeles_ride_speed - los_angeles_ride_new_speed)
                    / ((los_angeles_ride_leg->end - los_angeles_ride_time)
                    / ((los_angeles_ride_speed + los_angeles_ride_new_speed) * 0.5f));
                rate = __builtin_fabs(value);
                los_angeles_ride_step = rate;
                los_angeles_ride_flags |= RIDE_BRAKES;
            }
            if (los_angeles_ride_time >= los_angeles_ride_leg->end) {
                los_angeles_ride_pause = los_angeles_ride_leg->pause;
                los_angeles_ride_next_time = los_angeles_ride_leg->next;
                los_angeles_ride_leg++;
                if (los_angeles_ride_next_time == WAVES_TIME) {
                    wave_send_enemies_home();
                    if (los_angeles_waves_on == 0) {
                        los_angeles_waves_on = 1;
                        los_angeles_ride_pause = 0;
                    }
                }
            } else {
                ride_set_look_ahead(los_angeles_look_ahead);
                ride_update_path(los_angeles_ride_path, los_angeles_ride_time, los_angeles_ride_speed, 0,
                    los_angeles_ride_flags & RIDE_BRAKES);
            }
        } else {
            los_angeles_ride_pause--;
            if (enemy_count(0) <= 0 && los_angeles_ride_can_go_on)
                los_angeles_ride_pause = 0;
            if (los_angeles_ride_pause <= 0) {
                los_angeles_ride_time = los_angeles_ride_next_time;
                los_angeles_ride_speed = 0.0f;
                los_angeles_ride_step = los_angeles_ride_step_max;
                los_angeles_ride_new_speed = 1.0f;
                los_angeles_ride_flags &= ~RIDE_BRAKES;
                if (los_angeles_ride_leg->end == PART_2_TIME) {
                    los_angeles_ride_part = 1;
                    los_angeles_select_path(1);
                    speech_job_create(0, 4);
                    wave_script_start(WAVES_LA_PART_2);
                }
                if (los_angeles_ride_leg->end == NEVER) {
                    ride_set_height_limits(F32_MAX, 800.0f);
                    ride_clear_look_point();
                    enemy_send_all_value(MESSAGE_PUSH_MODE, AI_MODE_HUNT_PEOPLE);
                    la_remove_street_objects();
                    stage_update_hook = los_angeles_before_boss;
                    speech_job_create(0, 5);
                    movie_start(MOVIE_LA_BOSS);
                    return;
                }
                ride_start_path(los_angeles_ride_path, los_angeles_ride_time, los_angeles_ride_speed);
                value = los_angeles_ride_time + 50.0f;
                ride_join_path(&los_angeles_ride_time, value);
            }
        }
        wave_cue_run(los_angeles_ride_time);
        if (los_angeles_waves_on)
            wave_script_run();
    }
    los_angeles_check_end();
}

void los_angeles_look_at_tower_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (!(game_flags & GAME_STOP_SCENE)
            && (los_angeles_ride_time > 3810.0f || *los_angeles_helicopter_2 == 0)) {
        Vec place = { 0.881285f, 747.1287f, 2855.104f };

        los_angeles_tower_position = place;
        ride_set_look_point(&los_angeles_tower_position);
        task_delete(task);
    }
}

void los_angeles_look_back_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (!(game_flags & GAME_STOP_SCENE)) {
        los_angeles_look_ahead -= 0.5f;
        if (los_angeles_look_ahead < -50.0f) {
            los_angeles_remove_fliers();
            wave_script_stop();
            task_delete(task);
        }
    }
}

void los_angeles_look_at_helicopter_2(void)
{
    enemy_send_all(MESSAGE_CALM_DOWN);
    task_create_last(sizeof(Task), los_angeles_look_back_run);
    ride_set_look_point(&(*los_angeles_helicopter_2)->position);
    task_create_last(sizeof(Task), los_angeles_look_at_tower_run);
}

void los_angeles_helicopter_2_create(void)
{
    los_angeles_helicopter_2 = la_create_helicopter(los_angeles_hatches_stay_closed, 2.0f, 1);
}

void los_angeles_helicopter_1_warning(void)
{
    sound_play(SE_MOVIE_LA_3_STOP);
    speech_job_create(0, 2);
}

void los_angeles_ride_slow(void)
{
    los_angeles_ride_new_speed = 0.75f;
}

void los_angeles_ride_fast(void)
{
    los_angeles_ride_new_speed = 1.0f;
}

void los_angeles_ride_speed_up(void)
{
    los_angeles_ride_new_speed = 1.0f;
    los_angeles_ride_step = 0.005f;
}

void los_angeles_helicopter_1_scene(void)
{
    speech_job_create(0, 1);
    movie_start(MOVIE_LA_MIDDLE);
}

void los_angeles_speech_3(void)
{
    speech_job_create(0, 3);
}

const StageEvent los_angeles_events[] = {
    { 70, los_angeles_ride_speed_up },
    { 70, los_angeles_helicopter_1_scene },
    { 230, los_angeles_helicopter_1_warning },
    { 350, los_angeles_speech_3 },
    { 540, los_angeles_ride_slow },
    { 730, los_angeles_remove_soldiers },
    { 900, los_angeles_ride_fast },
    { 1100, la_remove_start_place },
    { 3700, los_angeles_helicopter_2_create },
    { 3750, los_angeles_look_at_helicopter_2 },
    { NEVER, 0 },
};

void los_angeles_events_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (los_angeles_ride_time >= los_angeles_next_event->time) {
        los_angeles_next_event->call();
        los_angeles_next_event++;
        if (los_angeles_next_event->time == NEVER)
            task_delete(task);
    }
}

void los_angeles_events_create(void)
{
    los_angeles_next_event = los_angeles_events;
    task_create_after(sizeof(Task), los_angeles_events_run, game_task);
}

void los_angeles_helicopter_1_done(void)
{
    ride_set_look_point(0);
    los_angeles_ride_can_go_on = 1;
    los_angeles_hatches_open = 0;
}

void los_angeles_helicopter_1_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    if (los_angeles_ride_can_go_on == 0 && *los_angeles_helicopter_1 == 0) {
        los_angeles_helicopter_1_done();
        task_delete(task);
        return;
    }
    if (los_angeles_helicopter_1) {
        if (game_flags & GAME_STOP_SCENE)
            return;
        if (los_angeles_helicopter_1_time++ > 490) {
            crew_jump_out_soldiers(&(*los_angeles_helicopter_1)->position,
                &(*los_angeles_helicopter_1)->rotation);
            enemy_home_set_all(&(*los_angeles_helicopter_1)->position);
            los_angeles_helicopter_1_done();
            task_delete(task);
        }
        if (los_angeles_helicopter_1_time == 400)
            los_angeles_hatches_open = 1;
    } else if (los_angeles_ride_time >= 630.0f) {
        enemy_motion_rate = 1.0f;
        la_remove_wrecks();
        la_remove_bodies();
        la_create_start_place(los_angeles_stage_vehicle);
        la_street_props_create();
        la_change_traffic();
        los_angeles_helicopter_1 = la_create_helicopter(los_angeles_hatches_are_open, 1.0f, 0);
        ride_set_look_point(&(*los_angeles_helicopter_1)->position);
        los_angeles_ride_can_go_on = 0;
        los_angeles_hatches_open = 0;
        los_angeles_helicopter_1_time = 0;
    }
}

void los_angeles_helicopter_1_create(void)
{
    los_angeles_helicopter_1 = 0;
    task_create_after(sizeof(Task), los_angeles_helicopter_1_run, game_task);
}

void los_angeles_start(void)
{
    scene_reset();
    enemy_motion_rate = 1.5f;
    la_scenery_init(&los_angeles_ride_time, &los_angeles_ride_part);
    ride_start();
    los_angeles_ride_part = 0;
    los_angeles_select_path(0);
    los_angeles_ride_time = 0.0f;
    player_position = *ride_start_path(los_angeles_ride_path, 0.0f, 1.0f);
    camera_start();
    light_select(LIGHT_LOS_ANGELES);
    sound_play_music(BGM_LOS_ANGELES);
    draw_distance = 10000.0f;
    los_angeles_helicopter_1_create();
    los_angeles_events_create();
    time_limit = 14400;
    stage_step = 0;
    stage_update_hook = los_angeles_ride;
    los_angeles_vehicles_create();
    los_angeles_ride_new_speed = los_angeles_ride_speed = 0.5f;
    los_angeles_ride_step_max = 0.0033333334f;
    los_angeles_ride_step_up = los_angeles_ride_step_max * 0.016666668f;
    los_angeles_ride_step = los_angeles_ride_step_max;
    los_angeles_ride_flags = 2;
    los_angeles_ride_can_go_on = 1;
    los_angeles_waves_on = 1;
    ride_set_height_limits(800.0f, 0.0f);
    ride_set_rate(RIDE_RATE_DEFAULT);
    ride_set_max_turn(2048);
    los_angeles_set_path_view(0, NO_LIMIT);
    los_angeles_ride_pause = 0;
    los_angeles_look_ahead = 10.0f;
    los_angeles_ride_leg = los_angeles_ride_legs;
    wave_script_start(WAVES_LA_PART_1);
    la_props_create();
}

void los_angeles_select_path(s32 index)
{
    const CameraPath *paths[5] = {
        la_path_0, la_path_1, la_path_2, la_path_3, la_path_4,
    };

    los_angeles_ride_path = paths[index];
    rom_bank_select(BANK_CULLING);
    los_angeles_ride_end = los_angeles_ride_path[PATH_END];
}

void los_angeles_ride_speed_update(void)
{
    if (los_angeles_ride_step < los_angeles_ride_step_max) {
        los_angeles_ride_step += los_angeles_ride_step_up;
        if (los_angeles_ride_step > los_angeles_ride_step_max)
            los_angeles_ride_step = los_angeles_ride_step_max;
    }
    if (los_angeles_ride_speed < los_angeles_ride_new_speed) {
        los_angeles_ride_speed += los_angeles_ride_step;
        if (los_angeles_ride_speed > los_angeles_ride_new_speed)
            los_angeles_ride_speed = los_angeles_ride_new_speed;
    } else if (los_angeles_ride_speed > los_angeles_ride_new_speed) {
        los_angeles_ride_speed -= los_angeles_ride_step;
    }
}

void los_angeles_vehicles_create(void)
{
    los_angeles_stage_vehicle = vehicle_create(VEHICLE_LA_GROUND, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    la_create_sign();
    la_create_traffic();
    la_traffic_start();
    la_create_street_objects();
    la_create_posts();
    la_create_bodies();
    la_show_briefing();
    stage_smoke_create();
    la_bonus_car_create(los_angeles_stage_vehicle);
    speech_job_create(0, 0);
    movie_start(MOVIE_LA_START);
}
