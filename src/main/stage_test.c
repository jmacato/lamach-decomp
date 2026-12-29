#include "translate.h"
#include "enemy.h"
#include "boss.h"
#include "camera.h"
#include "light.h"
#include "message.h"
#include "pad.h"
#include "prop.h"
#include "result.h"
#include "ai.h"
#include "civilian.h"
#include "effect.h"
#include "ground.h"
#include "menu.h"
#include "stage.h"
#include "text.h"
#include "rom/culling.h"

/* The state of a stage. It is -1 in the first frame. These stages count their groups of enemies with it. */
#define STATE_START -1
#define GROUPS 14

/* These functions count all enemies or persons, those that can still act, and those that are still alive. */
enum { COUNT_ALL, COUNT_ACTIVE, COUNT_ALIVE };

enum { TEST_MENU_LEAVE, TEST_MENU_STAGE_1 };

#define ENEMY_ADD(x, z, type) { \
    s32 angle = random_range(0, 0xFFFF); \
    enemy_create_id(x, 0.0f, z, 0, angle, 0, ground, type); \
}

#define PERSON_ADD(x, z) \
    civilian_create_id(x, 0.0f, z, 0, random_range(0, 0xFFFF), 0, ground, 3)

#define PERSON_ADD_WITH_MODE(x, z, mode) { \
    angle = random_range(0, 0xFFFF); \
    message_send(civilian_create_id(x, 0.0f, z, 0, angle, 0, ground, 3), MESSAGE_PUSH_MODE, 4)->value = mode; \
}

#define PROP_ADD(x, y, z, angle, type) \
    prop_create_id(x, y, z, 0, angle, 0, (Actor *)ground, type)

#define FOLLOWER_ADD(type) \
    boss_create(0.0f, 0.0f, 0.0f, 0, 0, 0, 0, type)->parent = (Actor *)leader

extern s32 stage_test_1_ground;
extern s32 stage_test_2_ground;
extern s32 stage_test_3_ground;
extern s32 stage_test_choice;
extern s32 stage_test_time;

void stage_test_1_run(void)
{
    Vehicle *ground;

    if (stage_step == STATE_START) {
        Boss *leader;
        Vec position, velocity;
        Angles rotation;

        scene_reset();
        enemy_motion_rate = 1.0f;
        stage_test_1_ground = test_ground_create();
        ground = vehicle_find(stage_test_1_ground);

        PROP_ADD(-40.0f, -20.0f, 300.0f, 0, PROP_BOMB);
        PROP_ADD(10.0f, 0.0f, 100.0f, 0x2000, PROP_BOMB);
        PROP_ADD(-70.0f, 0.0f, -80.0f, 0x1000, PROP_BOMB);
        PROP_ADD(10.0f, 0.0f, -60.0f, 0x7000, PROP_BOMB);
        PROP_ADD(190.0f, 0.0f, 120.0f, 0xE000, PROP_DRUM_1);
        PROP_ADD(200.0f, 0.0f, 50.0f, 0xF000, PROP_DRUM_1);
        PROP_ADD(190.0f, 0.0f, -20.0f, 0, PROP_DRUM_2);
        PROP_ADD(200.0f, 0.0f, -60.0f, 0, PROP_DRUM_2);
        PROP_ADD(110.0f, 0.0f, -30.0f, 0x1000, PROP_DRUM_3);
        PROP_ADD(112.0f, 0.0f, 80.0f, 0, PROP_DRUM_3);
        PROP_ADD(115.0f, 0.0f, 20.0f, 0xF000, PROP_DRUM_3);
        PROP_ADD(-110.0f, 0.0f, -210.0f, 0x3000, PROP_DRUM_4);
        PROP_ADD(-90.0f, 0.0f, -212.0f, 0x5000, PROP_DRUM_4);

        leader = boss_create(-200.0f, 200.0f, 0.0f, 0, 0, 0, 0, BOSS_YOSEMITE);
        FOLLOWER_ADD(BOSS_YOSEMITE_RIGHT_ARM);
        FOLLOWER_ADD(BOSS_YOSEMITE_LEFT_ARM);
        FOLLOWER_ADD(BOSS_YOSEMITE_RIGHT_LAUNCHER);
        FOLLOWER_ADD(BOSS_YOSEMITE_LEFT_LAUNCHER);

        rain_create(rain_drop, rain_splash, 23, 1000, ground, -500, -500, 500, 500);
        camera.vehicle = 0;
        camera.seat = vec_zero;
        vehicle_place_get(stage_test_1_ground, &position, &velocity, &rotation);
        player_position = position;
        player_position.y = 10.0f;
        player_position.z += -200.0f;
        camera_start();
        light_select(LIGHT_TEST_1);
        stage_step = 0;
        time_limit = 120 * 60;
    }

    if (pads[1].pressed & PAD_START) {
        Vec position = { 0.0f, 100.0f, 0.0f };
        Angles rotation;

        rotation.x = rotation.y = rotation.z = 0;
        crew_jump_out_soldiers(&position, &rotation);
    }

    if (enemy_count(COUNT_ACTIVE) <= 1) {
        if (++stage_step <= GROUPS) {
            f32 z = random_range(-180, 200);

            ground = vehicle_find(stage_test_1_ground);
            if (stage_step & 1) {
                ENEMY_ADD(-245.0f, z - 20.0, 1);
                ENEMY_ADD(-145.0f, z + 30.0, 1);
                ENEMY_ADD(-145.0f, z + 0.0, 13);
                ENEMY_ADD(-125.0f, z + 0.0, 13);
            } else {
                ENEMY_ADD(-245.0f, z - 20.0, 1);
                ENEMY_ADD(-145.0f, z + 30.0, 1);
                ENEMY_ADD(-145.0f, z + 0.0, 1);
                ENEMY_ADD(-125.0f, z + 0.0, 1);
            }
            if (civilian_count(COUNT_ALL) <= 0) {
                PERSON_ADD(0.0f, -180.0f);
                PERSON_ADD(120.0f, -135.0f);
                PERSON_ADD(20.0f, -155.0f);
                PERSON_ADD(100.0f, -75.0f);
            }
        } else if (enemy_count(COUNT_ALIVE) == 0) {
            stage_end_flags |= STAGE_CLEAR;
            stage_join_closed = 1;
        }
    }
    if (stage_end_flags & STAGE_FINISHED) {
        game_state = GAME_SELECT;
        scene_leave();
    }
}

void stage_test_2_run(void)
{
    Vehicle *ground;

    if (stage_step == STATE_START) {
        Vec position, velocity;
        Angles rotation;

        scene_reset();
        enemy_motion_rate = 1.0f;
        stage_test_2_ground = test_ground_create();
        ground = vehicle_find(stage_test_2_ground);

        PROP_ADD(-40.0f, -20.0f, 300.0f, 0, PROP_BOMB);
        PROP_ADD(10.0f, -10.0f, 100.0f, 0x2000, PROP_BOMB);
        PROP_ADD(-70.0f, -15.0f, -80.0f, 0x1000, PROP_BOMB);
        PROP_ADD(10.0f, -15.0f, -60.0f, 0x7000, PROP_BOMB);

        camera.vehicle = 0;
        camera.seat = vec_zero;
        vehicle_place_get(stage_test_2_ground, &position, &velocity, &rotation);
        player_position = position;
        player_position.y = 10.0f;
        player_position.z += -200.0f;
        camera_start();
        light_select(LIGHT_TEST_2);
        stage_step = 0;
        time_limit = 120 * 60;
    }

    if (enemy_count(COUNT_ACTIVE) <= 5) {
        if (++stage_step <= GROUPS) {
            f32 z = random_range(-200, 250);

            ground = vehicle_find(stage_test_2_ground);
            if (stage_step & 1) {
                ENEMY_ADD(165.0f, z + 20.0, 6);
                ENEMY_ADD(-45.0f, z - 20.0, 6);
                ENEMY_ADD(145.0f, z + 30.0, 6);
                ENEMY_ADD(125.0f, z + 20.0, 6);
                ENEMY_ADD(-15.0f, z - 20.0, 6);
                ENEMY_ADD(85.0f, z + 30.0, 6);
                ENEMY_ADD(140.0f, z + 30.0, 6);
                ENEMY_ADD(115.0f, z + 20.0, 6);
                ENEMY_ADD(-15.0f, z - 20.0, 6);
                ENEMY_ADD(75.0f, z + 30.0, 6);
                ENEMY_ADD(85.0f, z + 25.0, 6);
                ENEMY_ADD(140.0f, z + 35.0, 6);
                ENEMY_ADD(115.0f, z + 25.0, 6);
                ENEMY_ADD(-15.0f, z - 25.0, 6);
                ENEMY_ADD(75.0f, z + 35.0, 6);
            } else {
                ENEMY_ADD(-205.0f, z + 20.0, 6);
                ENEMY_ADD(-245.0f, z - 20.0, 6);
                ENEMY_ADD(-145.0f, z + 30.0, 6);
                ENEMY_ADD(-185.0f, z + 20.0, 6);
                ENEMY_ADD(-225.0f, z - 20.0, 6);
                ENEMY_ADD(-45.0f, z + 30.0, 6);
                ENEMY_ADD(-140.0f, z + 30.0, 6);
                ENEMY_ADD(-180.0f, z + 20.0, 6);
                ENEMY_ADD(-220.0f, z - 20.0, 6);
                ENEMY_ADD(-40.0f, z + 30.0, 6);
                ENEMY_ADD(-45.0f, z + 35.0, 6);
                ENEMY_ADD(-140.0f, z + 35.0, 6);
                ENEMY_ADD(-180.0f, z + 25.0, 6);
                ENEMY_ADD(-220.0f, z - 25.0, 6);
                ENEMY_ADD(-40.0f, z + 35.0, 6);
            }
        } else if (enemy_count(COUNT_ALIVE) == 0) {
            stage_end_flags |= STAGE_CLEAR;
            stage_join_closed = 1;
        }
    }
    if (stage_end_flags & (STAGE_TIME_OVER | STAGE_CLEAR))
        stage_join_closed = 1;
    if (stage_end_flags & STAGE_FINISHED) {
        game_state = GAME_NAME_ENTRY;
        scene_leave();
    }
}

void stage_test_3_run(void)
{
    Vehicle *ground;
    s32 angle;

    if (stage_step == STATE_START) {
        Vec position, velocity;
        Angles rotation;

        scene_reset();
        enemy_motion_rate = 1.0f;
        stage_test_3_ground = test_ground_create();
        ground = vehicle_find(stage_test_3_ground);

        PROP_ADD(-40.0f, -20.0f, 300.0f, 0, PROP_BOMB);
        PROP_ADD(10.0f, -10.0f, 100.0f, 0x2000, PROP_BOMB);
        PROP_ADD(-70.0f, -15.0f, -80.0f, 0x1000, PROP_BOMB);
        PROP_ADD(10.0f, -15.0f, -60.0f, 0x7000, PROP_BOMB);
        PROP_ADD(190.0f, 0.0f, 120.0f, 0xE000, PROP_DRUM_1);
        PROP_ADD(200.0f, 0.0f, 50.0f, 0xF000, PROP_DRUM_1);
        PROP_ADD(190.0f, 0.0f, -20.0f, 0, PROP_DRUM_2);
        PROP_ADD(200.0f, 0.0f, -60.0f, 0, PROP_DRUM_2);
        PROP_ADD(110.0f, 0.0f, -30.0f, 0x1000, PROP_DRUM_3);
        PROP_ADD(112.0f, 0.0f, 80.0f, 0, PROP_DRUM_3);
        PROP_ADD(115.0f, 0.0f, 20.0f, 0xF000, PROP_DRUM_3);
        PROP_ADD(-110.0f, 0.0f, -210.0f, 0x3000, PROP_DRUM_4);
        PROP_ADD(-90.0f, 0.0f, -212.0f, 0x5000, PROP_DRUM_4);

        camera.vehicle = 0;
        camera.seat = vec_zero;
        vehicle_place_get(stage_test_3_ground, &position, &velocity, &rotation);
        player_position = position;
        player_position.y = 10.0f;
        player_position.z += -200.0f;
        camera_start();
        light_select(LIGHT_TEST_1);
        stage_step = 0;
        time_limit = TIME_LIMIT_NONE;
    }

    camera.aim.x = axes[0].middle * 2 - 256;
    camera.aim.z = axes[2].middle * 4 - 512;
    camera.aim.y = axes[4].middle - 20;
    text_locate(10, 43);
    text_printf("%f %f %f", camera.aim.x, camera.aim.y, camera.aim.z);

    if (civilian_count(COUNT_ALL) <= 0) {
        stage_step++;
        angle = random_range(0, 0xFFFF);
        ground = vehicle_find(stage_test_3_ground);
        message_send(civilian_create_id(30.0f, 0.0f, 200.0f, 0, angle, 0, ground, 3), MESSAGE_PUSH_MODE,
            4)->value = AI_MODE_GUARD;
        PERSON_ADD_WITH_MODE(-120.0f, -135.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(-20.0f, 155.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(-40.0f, -185.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(0.0f, -200.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(120.0f, 135.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(20.0f, -155.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(100.0f, 75.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(70.0f, 135.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(100.0f, 175.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(-2.0f, -115.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(-85.0f, -120.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(90.0f, 130.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(-110.0f, 190.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(-12.0f, -110.0f, AI_MODE_GUARD);
        PERSON_ADD_WITH_MODE(85.0f, -140.0f, AI_MODE_GUARD);
    }
    if (stage_end_flags & STAGE_FINISHED) {
        game_state = GAME_SELECT;
        scene_leave();
    }
}

void stage_test_menu_run(void)
{
    s32 choice;

    if (stage_step == STATE_START) {
        scene_reset();
        screen_display_on = 0;
        player_gun_ready_set(0);
        player_gun_enable(0);
        stage_step = 0;
        time_limit = TIME_LIMIT_NONE;
        stage_test_choice = TEST_MENU_LEAVE;
        stage_test_time = 60;
        test_select_start(0);
    }

    if (--stage_test_time > 0) {
        choice = test_select_update(2, stage_test_time);
        if (choice) {
            stage_test_choice = choice;
            stage_test_time = 0;
        }
    }
    if (stage_test_time == 0)
        test_select_end(stage_test_choice);
    if (stage_test_time < -30) {
        switch (stage_test_choice) {
        case TEST_MENU_LEAVE:
            game_state = GAME_SELECT;
            scene_leave();
            break;
        case TEST_MENU_STAGE_1:
            stage_update_hook = stage_test_1_run;
            scene_end_objects();
            break;
        }
    }
}

void stage_test_start(void)
{
    s32 ground;
    Vec position, velocity;
    Angles rotation;

    if (stage_step == STATE_START) {
        scene_reset();
        ground = test_ground_create();
        rain_create(rain_drop, rain_splash, 23, 1000, vehicle_find(ground), -500, -500, 500, 500);
        camera.vehicle = 0;
        camera.seat = vec_zero;
        vehicle_place_get(ground, &position, &velocity, &rotation);
        player_position = position;
        player_position.y = 10.0f;
        player_position.z += -200.0f;
        stage_step = 0;
    }
}
