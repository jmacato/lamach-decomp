#include "translate.h"
#include "fast_sqrt.h"
#include "enemy.h"
#include "camera.h"
#include "light.h"
#include "vehicle.h"
#include "boss.h"
#include "zone.h"
#include "path.h"
#include "task.h"
#include "message.h"
#include "game.h"
#include "ai.h"
#include "civilian.h"
#include "ground.h"
#include "movie.h"
#include "ride.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"
#include "rom/culling.h"
#include "vector.h"

extern s32 yosemite_car_1_is_open;
extern s32 yosemite_car_3_is_open;
extern s32 yosemite_car_5_is_open;
extern Vec yosemite_boss_eye;
extern f32 yosemite_last_ride_speed;
extern f32 yosemite_ride_speed_step;
extern const CameraPath *yosemite_ride_path;
extern Vehicle *yosemite_scenes[3];
extern f32 yosemite_ride_speed;
extern s32 yosemite_guns_on;
extern f32 yosemite_ride_time;
extern f32 yosemite_look_ahead;
extern u32 yosemite_ride_end;
extern s32 yosemite_boss_dead;
extern Vehicle **yosemite_cars;
extern u32 yosemite_open_cars;
extern s32 yosemite_hatch_timer;
extern Boss *yosemite_boss;
extern Vec yosemite_boss_first_eye;
extern s32 yosemite_boss_time;
extern f32 yosemite_boss_distance;
extern s32 yosemite_boss_view_angle;
extern Vec yosemite_end_target;
extern Vec yosemite_end_target_speed;
extern Vec yosemite_end_eye;
extern Vec yosemite_end_eye_speed;

extern void ride_set_look_point(const Vec *);

void yosemite_boss_fight(void);
void yosemite_car_group_create(s32 group);
void yosemite_vehicles_create(void);
void yosemite_hatch_timer_run(void);
Boss *yosemite_boss_create(void);

/* yosemite_scenes */
enum { SCENE_DEPOT, SCENE_RIDE, SCENE_RAILWAY };

/* steps of the train ride */
enum {
    TRAIN_BEGIN,
    TRAIN_JET_PACKS,
    TRAIN_LOOK_NEAR,
    TRAIN_CAR_5,
    TRAIN_CAR_5_FIGHT,
    TRAIN_CAR_3,
    TRAIN_CAR_3_FIGHT,
    TRAIN_CAR_1,
    TRAIN_CAR_1_FIGHT,
    TRAIN_SPEED_UP
};

#define PER_FRAME (1.0f / 60)

#define SEND(id, code, number) (message_send(id, code, sizeof(s32))->value = (number))
#define SEND_VEC(id, code, v) (message_send(id, code, sizeof(Vec))->vec = (v))
#define CREATE(kind) vehicle_create(kind, 0.0f, 0.0f, 0.0f, 0, 0, 0)
#define ADD_PART(kind) \
    part = boss_create(place.x, place.y, place.z, 0, 0, 0, 0, kind); \
    part->parent = (Actor *)boss; \
    part->target_rank = -1

void yosemite_speak_in_depot(void)
{
    speech_job_create(2, 2);
}

s32 yosemite_car_1_opens(void)
{
    if (yosemite_open_cars > 2) {
        if (yosemite_car_1_is_open == 0)
            sound_play(SE_TRAIN_HATCH_OPEN);
        yosemite_car_1_is_open = 1;
        return 1;
    }
    yosemite_car_1_is_open = 0;
    return 0;
}

s32 yosemite_car_3_opens(void)
{
    if (yosemite_open_cars > 1) {
        if (yosemite_car_3_is_open == 0)
            sound_play(SE_TRAIN_HATCH_OPEN);
        yosemite_car_3_is_open = 1;
        return 1;
    }
    yosemite_car_3_is_open = 0;
    return 0;
}

s32 yosemite_car_5_opens(void)
{
    if (yosemite_open_cars > 0) {
        if (yosemite_car_5_is_open == 0)
            sound_play(SE_TRAIN_HATCH_OPEN);
        yosemite_car_5_is_open = 1;
        return 1;
    }
    yosemite_car_5_is_open = 0;
    return 0;
}

s32 yosemite_guns_are_on(void)
{
    return yosemite_guns_on;
}

s32 yosemite_boss_is_dead(void)
{
    return yosemite_boss_dead;
}

void yosemite_set_state(void (*state)(void))
{
    stage_step = 0;
    stage_update_hook = state;
}

void yosemite_check_end(void)
{
    if (stage_end_flags & STAGE_FINISHED)
        stage_next_state();
}

const Zone yosemite_zones[] = {
    { { -2457.7993f, -4276.629f, 3098.7974f }, { 204.66052f, -265.62646f, 6600.931f }, 398776 },
    { { -2433.404f, -2390.1494f, 2130.9907f }, { 112.06445f, -754.2138f, 6463.8486f }, 399468 },
    { { -3146.7454f, -1604.9102f, 2123.2402f }, { 6040.2803f, -512.57526f, 2894.5498f }, 394186 },
    { { 3383.8594f, -1465.5015f, 968.8955f }, { 21901.914f, 927.53613f, 17991.676f }, 402582 },
    { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0 },
};

void yosemite_zones_draw(Vehicle *vehicle)
{
    zone_draw(yosemite_zones, &camera.position);
}

const u32 yosemite_unused_path[] = {
#include "assets/000F6234.inc"
};

void yosemite_boss_camera_run(Task *task)
{
    Vec free_eye = { -1403.0f, -1928.0f, 4640.0f };
    Vec position, to_boss, hit;
    f32 time;
    Vehicle *wall;

    if (game_flags & GAME_END_VEHICLES) {
        task_delete(task);
        return;
    }
    ride_get_position(&position);
    if (position.y < -2344.0f) {
        task_delete(task);
        return;
    }
    VEC_SUB(to_boss, yosemite_boss->center, position);
    if (ground_hit_line(&position, &to_boss, &time, &hit, &wall, FACES_FOR_PLAYERS)) {
        yosemite_boss_eye = free_eye;
        yosemite_boss_eye.y = position.y;
        ride_set_move_point(&yosemite_boss_eye);
    }
}

void yosemite_boss_start(void)
{
    yosemite_boss = yosemite_boss_create();
    yosemite_set_state(yosemite_boss_fight);
    yosemite_boss_view_angle = 0x4000;
    yosemite_boss_distance = FAST_SQRT(yosemite_boss->radius) * 2;
    ride_get_position(&yosemite_boss_first_eye);
    yosemite_boss_first_eye.x = yosemite_boss->center.x
        - sin_angle(yosemite_boss->rotation.y + yosemite_boss_view_angle) * yosemite_boss_distance;
    yosemite_boss_first_eye.z = yosemite_boss->center.z
        + cos_angle(yosemite_boss->rotation.y + yosemite_boss_view_angle) * yosemite_boss_distance;
    ride_set_move_point(&yosemite_boss_first_eye);
    ride_set_look_point(&yosemite_boss->center);
    task_create_before(sizeof(Task), yosemite_boss_camera_run, camera_task);
    yosemite_boss_time = 0;
    speech_job_create(2, 3);
}

void yosemite_end_camera_run(Task *task)
{
    if (game_flags & GAME_END_VEHICLES)
        task_delete(task);
    else if (!(game_flags & GAME_STOP_SCENE)) {
        VEC_INC(yosemite_end_target, yosemite_end_target_speed);
        VEC_SCALE(yosemite_end_target_speed, 0.99);
        VEC_INC(yosemite_end_eye, yosemite_end_eye_speed);
        VEC_SCALE(yosemite_end_eye_speed, 0.98);
    }
}

void yosemite_end_camera_start(void)
{
    Vec up = { 0.0f, 5.0f, 0.0f };

    yosemite_end_target = yosemite_boss->center;
    yosemite_end_target_speed = up;
    ride_get_position(&yosemite_end_eye);
    ride_set_look_point(&yosemite_end_target);
    ride_set_move_point(&yosemite_end_eye);
    VEC_SUB(yosemite_end_eye_speed, yosemite_end_eye, yosemite_end_target);
    yosemite_end_eye_speed = vec_unit(&yosemite_end_eye_speed);
    VEC_SCALE(yosemite_end_eye_speed, 5.0f);
    yosemite_end_eye_speed.y = -3.0f;
    task_create_last(sizeof(Task), yosemite_end_camera_run);
}

void yosemite_boss_fight(void)
{
    if (boss_count(2) <= 0) {
        stage_end_flags |= STAGE_CLEAR;
        yosemite_boss_dead = 1;
        yosemite_set_state(yosemite_check_end);
        yosemite_end_camera_start();
        speech_job_stop(2, 5);
    }
    yosemite_check_end();
}

void yosemite_depot_waves(void)
{
    if (wave_script_run())
        yosemite_boss_start();
    yosemite_check_end();
}

void yosemite_depot_ride(void)
{
    if (!(game_flags & GAME_STOP_SCENE))
        yosemite_ride_time += yosemite_ride_speed;
    if (yosemite_ride_time > 40.0f)
        yosemite_ride_speed += 0.02;
    if (stage_step == 0) {
        if (yosemite_ride_time > 100.0f) {
            wave_script_start(WAVES_YOSEMITE_DEPOT);
            ride_set_rate(7);
            yosemite_scenes[SCENE_DEPOT]->flags = 0;
            yosemite_scenes[SCENE_RAILWAY]->flags = VEHICLE_DELETE;
            yosemite_create_valley_drums(yosemite_scenes[SCENE_DEPOT]);
            yosemite_create_valley_crates(yosemite_scenes[SCENE_DEPOT]);
            stage_step++;
        }
    } else
        wave_script_run();
    if (yosemite_ride_time >= yosemite_ride_end) {
        ride_set_look_point(0);
        ride_set_brake(1);
        yosemite_set_state(yosemite_depot_waves);
    } else
        ride_update_path(yosemite_ride_path, yosemite_ride_time, yosemite_ride_speed, 1, PATH_EYE_ONLY);
    yosemite_check_end();
}

const Vec yosemite_unused_place = { -1130.442f, -1407.647f, 4873.173f };

void yosemite_depot_ride_start(void)
{
    yosemite_ride_speed = 0.3f;
    yosemite_ride_time = 0.0f;
    yosemite_ride_path = yosemite_depot_path;
    rom_bank_select(BANK_CULLING);
    yosemite_ride_end = yosemite_ride_path[PATH_END] - 50;
    ride_set_look_ahead(0.0f);
    ride_join_path(&yosemite_ride_time, 30.0f);
    yosemite_set_state(yosemite_depot_ride);
    sound_play(SE_DEPOT_RIDE);
    music_change_start(BGM_YOSEMITE_2, 120, 50);
    speech_job_create(2, 1);
}

void yosemite_train_waves(void)
{
    yosemite_draw_start_block();
    if (wave_script_run())
        yosemite_depot_ride_start();
    yosemite_check_end();
}

void yosemite_train_ride(void)
{
    Enemy *enemy;

    if (yosemite_ride_time == 202.0f)
        light_select(LIGHT_YOSEMITE);
    if (!(game_flags & GAME_STOP_SCENE))
        yosemite_ride_time += yosemite_ride_speed;
    ride_update_path(yosemite_ride_path, yosemite_ride_time, yosemite_ride_speed, 1, PATH_FULL);
    if (yosemite_guns_on == 0 && yosemite_ride_time > 1000.0f) {
        ride_ease_start(340.0f, &yosemite_ride_time, 120);
        yosemite_guns_on = 1;
    }
    if (yosemite_ride_time >= yosemite_ride_end) {
        yosemite_set_state(yosemite_train_waves);
        yosemite_ride_time = 9999.0f;
        sound_play_music(SE_TRAIN_STOP);
        yosemite_scenes[SCENE_RIDE]->flags = VEHICLE_DELETE;
        enemy_send_all_value(MESSAGE_PUSH_MODE, AI_MODE_VEHICLE_SLIP_OFF);
        civilian_kill_all();
        if (yosemite_open_cars == 0) {
            for (enemy = enemy_list; enemy; enemy = enemy->older)
                enemy_die(enemy);
        }
        yosemite_open_cars = 3;
        return;
    }
    if (yosemite_hatch_timer)
        yosemite_hatch_timer_run();

    switch (stage_step) {
    case TRAIN_BEGIN:
        stage_step++;
    case TRAIN_JET_PACKS: {
        Vec place, target;
        f32 roll, fov;

        path_read_view(yosemite_ride_path, yosemite_look_ahead + 200.0f, 0.0f, &place, &target, &roll, &fov);
        enemy_create_id(place.x, place.y, place.z, 0, 0, 0, 0, ENEMY_JET_PACK);
        enemy_create_id(place.x, place.y, place.z, 0, 0, 0, 0, ENEMY_JET_PACK);
        enemy_create_id(place.x, place.y, place.z, 0, 0, 0, 0, ENEMY_JET_PACK);
        stage_step++;
        break;
    }
    case TRAIN_LOOK_NEAR:
        if (yosemite_look_ahead > 10.0f) {
            yosemite_look_ahead -= 0.1f;
            ride_set_look_ahead(yosemite_look_ahead);
        }
        if (enemy_count(1) <= 0)
            stage_step++;
        break;
    case TRAIN_CAR_5:
        if (yosemite_guns_on) {
            yosemite_car_group_create(yosemite_open_cars);
            yosemite_hatch_timer = 150;
            ride_set_look_at_path(0);
            stage_step++;
        }
        break;
    case TRAIN_CAR_5_FIGHT:
        if (yosemite_hatch_timer == 0 && enemy_count(1) <= 0)
            stage_step++;
        break;
    case TRAIN_CAR_3:
        if (always_ready()) {
            yosemite_car_group_create(yosemite_open_cars);
            yosemite_hatch_timer = 100;
            ride_ease_start(340.0f, &yosemite_ride_time, 180);
            stage_step++;
        }
        break;
    case TRAIN_CAR_3_FIGHT:
        if (yosemite_hatch_timer == 0 && enemy_count(1) <= 0)
            stage_step++;
        break;
    case TRAIN_CAR_1:
        if (always_ready()) {
            yosemite_car_group_create(yosemite_open_cars);
            yosemite_hatch_timer = 1;
            ride_ease_start(340.0f, &yosemite_ride_time, 120);
            stage_step++;
        }
        break;
    case TRAIN_CAR_1_FIGHT:
        if (enemy_count(1) <= 0) {
            yosemite_last_ride_speed = 18.518518f / ride_get_speed();
            yosemite_ride_speed_step = (yosemite_last_ride_speed - yosemite_ride_speed) * PER_FRAME;
            stage_step++;
        }
        break;
    case TRAIN_SPEED_UP:
        if (yosemite_ride_speed < yosemite_last_ride_speed)
            yosemite_ride_speed += yosemite_ride_speed_step;
        break;
    }
    yosemite_check_end();
}

void yosemite_init(void)
{
    scene_reset();
    ride_start();
    yosemite_ride_time = 200.0f;
    player_position = *ride_start_path(yosemite_ride_path, 200.0f, yosemite_ride_speed);
    enemy_formation_angle = 0x6000;
    camera_start();
    sound_play_music(BGM_YOSEMITE);
    wave_script_start(WAVES_YOSEMITE_TRAIN);
    time_limit = 24000;
    yosemite_set_state(yosemite_train_ride);
    yosemite_vehicles_create();
    yosemite_boss_dead = 0;
    yosemite_look_ahead = 100.0f;
    ride_set_look_ahead(100.0f);
    ride_set_look_at_path(1);
    rom_bank_select(BANK_CULLING);
    yosemite_ride_end = yosemite_ride_path[PATH_END] - 300;
    yosemite_open_cars = 0;
    yosemite_hatch_timer = 0;
}

void yosemite_start_init(void)
{
    stage_update_hook = yosemite_init;
}

void yosemite_start_at_boss(void)
{
    Vec place = { -1160.0f, -2366.0f, 5810.0f };
    Vehicle *depot;

    scene_reset();
    ride_start();
    player_position = place;
    camera_start();
    light_select(LIGHT_YOSEMITE);
    sound_play_music(BGM_YOSEMITE);
    wave_script_start(WAVES_YOSEMITE_TRAIN);
    time_limit = 18000;
    CREATE(VEHICLE_YOSEMITE_ZONES);
    depot = CREATE(VEHICLE_YOSEMITE_DEPOT);
    depot->flags |= VEHICLE_HIDDEN;
    yosemite_scenes[SCENE_DEPOT] = depot;
    yosemite_scenes[SCENE_RIDE] = CREATE(VEHICLE_YOSEMITE_RIDE);
    yosemite_scenes[SCENE_RAILWAY] = CREATE(VEHICLE_YOSEMITE_RAILWAY);
    yosemite_create_tower(depot, yosemite_boss_is_dead);
    yosemite_boss_dead = 0;
    yosemite_scenes[SCENE_DEPOT]->flags = 0;
    yosemite_scenes[SCENE_RAILWAY]->flags = VEHICLE_DELETE;
    yosemite_scenes[SCENE_RIDE]->flags = VEHICLE_DELETE;
    yosemite_boss_start();
}

void yosemite_start_fast(void)
{
    yosemite_ride_path = yosemite_train_path;
    yosemite_ride_speed = 100.0f;
    yosemite_start_init();
}

void yosemite_start_after_train(void)
{
    yosemite_ride_path = yosemite_train_path;
    yosemite_ride_speed = 999.0f;
    yosemite_start_init();
}

void yosemite_start(void)
{
    yosemite_ride_path = yosemite_train_path;
    yosemite_ride_speed = 1.0f;
    yosemite_start_init();
}

void yosemite_car_group_create(s32 group)
{
    Vec aside = { -30.0f, 0.0f, 0.0f };
    Vehicle *car;
    s32 enemy_id;

    switch (group) {
    case 0: {
        Vec left = { -30.0f, 0.0f, 0.0f };

        car = yosemite_cars[5];
        enemy_id = enemy_create_id(0.0f, 0.0f, 10.0f, 0, 0, 0, car, ENEMY_TRAIN_SOLDIER);
        SEND(enemy_id, MESSAGE_SET_AIM_ORDER, 1);
        SEND_VEC(enemy_id, MESSAGE_MOVE_HOME, left);
        SEND_VEC(enemy_create_id(0.0f, 0.0f, 0.0f, 0, 0, 0, car, ENEMY_TRAIN_SOLDIER),
            MESSAGE_MOVE_HOME, left);
        enemy_id = enemy_create_id(10.0f, 0.0f, -20.0f, 0, 0, 0, car, ENEMY_TRAIN_SOLDIER);
        SEND_VEC(enemy_id, MESSAGE_MOVE_HOME, left);
        SEND(enemy_id, MESSAGE_SET_AIM_ORDER, 1);
        break;
    }
    case 1: {
        Vec left = { -30.0f, 0.0f, 0.0f };
        Vehicle *middle_car;
        s32 soldier_id;

        middle_car = yosemite_cars[3];
        soldier_id = enemy_create_id(20.0f, 0.0f, 20.0f, 0, 0, 0, middle_car, ENEMY_BROKEN_TRAIN_SOLDIER);
        SEND_VEC(soldier_id, MESSAGE_MOVE_HOME, left);
        SEND(soldier_id, MESSAGE_SET_AIM_ORDER, 1);
        soldier_id = enemy_create_id(0.0f, 0.0f, 0.0f, 0, 0, 0, middle_car, ENEMY_BROKEN_TRAIN_SOLDIER);
        SEND_VEC(soldier_id, MESSAGE_MOVE_HOME, left);
        SEND(soldier_id, MESSAGE_SET_AIM_ORDER, 1);
        SEND_VEC(enemy_create_id(0.0f, 0.0f, -10.0f, 0, 0, 0, middle_car, ENEMY_BROKEN_TRAIN_SOLDIER),
            MESSAGE_MOVE_HOME, left);
        soldier_id = enemy_create_id(0.0f, 0.0f, -20.0f, 0, 0, 0, middle_car, ENEMY_BROKEN_TRAIN_SOLDIER);
        SEND_VEC(soldier_id, MESSAGE_MOVE_HOME, left);
        SEND(soldier_id, MESSAGE_SET_AIM_ORDER, 1);
        break;
    }
    case 2:
        car = yosemite_cars[1];
        enemy_id = enemy_create_id(0.0f, 0.0f, 20.0f, 0, 0, 0, car, ENEMY_TRAIN_SOLDIER);
        SEND_VEC(enemy_id, MESSAGE_MOVE_HOME, aside);
        SEND(enemy_id, MESSAGE_SET_AIM_ORDER, 1);
        SEND_VEC(enemy_create_id(0.0f, 0.0f, 0.0f, 0, 0, 0, car, ENEMY_TRAIN_SOLDIER),
            MESSAGE_MOVE_HOME, aside);
        enemy_id = enemy_create_id(0.0f, 0.0f, -25.0f, 0, 0, 0, car, ENEMY_TRAIN_SOLDIER);
        SEND_VEC(enemy_id, MESSAGE_MOVE_HOME, aside);
        SEND(enemy_id, MESSAGE_SET_AIM_ORDER, 1);
        enemy_id = civilian_create_id(5.0f, 0.0f, -10.0f, 0, 0, 0, car, PERSON_6);
        SEND_VEC(enemy_id, MESSAGE_MOVE_HOME, aside);
        message_send(enemy_id, MESSAGE_PUSH_MODE, sizeof(Vec))->value = CIVILIAN_RIDE;
        enemy_id = civilian_create_id(5.0f, 0.0f, 10.0f, 0, 0, 0, car, PERSON_6);
        SEND_VEC(enemy_id, MESSAGE_MOVE_HOME, aside);
        message_send(enemy_id, MESSAGE_PUSH_MODE, sizeof(Vec))->value = CIVILIAN_RIDE;
        break;
    }
}

void yosemite_vehicles_create(void)
{
    Vehicle *depot, *railway;

    light_select(LIGHT_YOSEMITE_START);
    CREATE(VEHICLE_YOSEMITE_ZONES);
    depot = CREATE(VEHICLE_YOSEMITE_DEPOT);
    depot->flags |= VEHICLE_HIDDEN;
    yosemite_scenes[SCENE_DEPOT] = depot;
    yosemite_scenes[SCENE_RIDE] = CREATE(VEHICLE_YOSEMITE_RIDE);
    railway = CREATE(VEHICLE_YOSEMITE_RAILWAY);
    yosemite_scenes[SCENE_RAILWAY] = railway;
    yosemite_cars = yosemite_create_train(railway, 200.0f, yosemite_ride_speed,
        yosemite_car_1_opens, yosemite_car_3_opens, yosemite_car_5_opens, yosemite_guns_are_on);
    yosemite_guns_on = 0;
    yosemite_create_start_objects(railway);
    yosemite_create_tower(depot, yosemite_boss_is_dead);
    yosemite_show_briefing();
    movie_start(MOVIE_YOSEMITE_START);
    speech_job_create(2, 0);
}

void yosemite_hatch_timer_run(void)
{
    if (--yosemite_hatch_timer == 0)
        yosemite_open_cars++;
}

Boss *yosemite_boss_create(void)
{
    Vec place = { -1130.0f, -2380.0f, 5200.0f };
    Boss *boss, *part;

    boss = boss_create(place.x, place.y, place.z, 0, 0x7000, 0, 0, BOSS_YOSEMITE);
    ADD_PART(BOSS_YOSEMITE_RIGHT_ARM);
    ADD_PART(BOSS_YOSEMITE_LEFT_ARM);
    ADD_PART(BOSS_YOSEMITE_RIGHT_LAUNCHER);
    ADD_PART(BOSS_YOSEMITE_LEFT_LAUNCHER);
    music_change_start(BGM_YOSEMITE_BOSS, 120, 50);
    warning_job_create(3);
    light_select(LIGHT_YOSEMITE_BOSS);
    return boss;
}
