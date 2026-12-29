#include "translate.h"
#include "player.h"
#include "result.h"
#include "ai.h"
#include "boss.h"
#include "stage.h"

#define GUNNER_PLAYS(i) ((players[i].flags & PLAYER_PLAYING) && (players[i].flags & ~PLAYER_OUT))

#define DIFFICULTY_HIGH 256
#define DIFFICULTY_STEP 32
#define MANY_LIVES 3

/* The time between two steps is this number of frames divided by the lives and the players. */
#define STEP_FRAMES 240
#define FASTEST_RATE 0.65
#define RATE_STEP 0.97

extern u8 difficulty_setting;
extern void (*stage_function)(void);
extern u32 difficulty_timer;

void stage_load(s32 stage)
{
    if (stage == stage_number && stage + 1 == texture_list_current())
        return;

    stage_number = stage;
    stage_graphics_load(stage + 1);
    stages_played++;
}

void stage_function_install(void)
{
    stage_update_hook = stage_function;
}

void (*stage_list_functions[])(void) = {
    0, los_angeles_start, vegas_start, yosemite_start, alcatraz_start, valley_start, stage_test_start,
        boss_chain_test_start,
    yosemite_start_after_train, yosemite_start_at_boss,
};

s32 stage_list_numbers[] = {
    0, STAGE_LOS_ANGELES, STAGE_LAS_VEGAS, STAGE_YOSEMITE, STAGE_ALCATRAZ, STAGE_VALLEY_OF_FIRE, STAGE_TEST,
    STAGE_LAS_VEGAS, STAGE_YOSEMITE, STAGE_YOSEMITE,
};

void stage_choose_by_list(s32 number)
{
    stage_function = stage_list_functions[number];
    stage_load(stage_list_numbers[number]);
}

void (*stage_functions[])(void) = {
    0, los_angeles_start, vegas_start, valley_start, alcatraz_start, yosemite_start, yosemite_start,
};

void stage_choose(s32 stage)
{
    stage_function = stage_functions[stage];
    stage_load(stage);
}

void stage_next_state(void)
{
    scene_leave();
    switch (stage_number) {
    case STAGE_VALLEY_OF_FIRE:
        game_state = GAME_NAME_ENTRY;
        break;
    case 0:
    case STAGE_LOS_ANGELES:
    case STAGE_LAS_VEGAS:
    case STAGE_ALCATRAZ:
    case STAGE_YOSEMITE:
    case STAGE_TEST:
        game_state = GAME_SELECT;
        break;
    }
}

void difficulty_time_reset(void)
{
    enemy_motion_rate_time = 1.0f;
    enemy_wait_rate = 1.0f;
    difficulty_timer = 0;
}

void difficulty_start(void)
{
    difficulty = difficulty_setting;
    difficulty_rank = 0;
    difficulty_time_reset();
}

void difficulty_lower(void)
{
    if (difficulty > DIFFICULTY_HIGH)
        difficulty -= DIFFICULTY_STEP;
    if (difficulty >= DIFFICULTY_STEP)
        difficulty -= DIFFICULTY_STEP;
    else
        difficulty = 0;
    if (difficulty + DIFFICULTY_STEP < difficulty_setting)
        difficulty = difficulty_setting - DIFFICULTY_STEP;

    difficulty_rank = 0;
    difficulty_time_reset();
}

void difficulty_raise_by_lives(s32 step)
{
    s32 lives = 0;
    s32 i, count;

    for (i = 0, count = 0; i < 2; i++) {
        if (GUNNER_PLAYS(i)) {
            lives += players[i].lives;
            count++;
        }
    }
    if (count > 1)
        lives /= count;
    if (lives >= MANY_LIVES)
        step++;

    difficulty_rank += step;
    if (difficulty_rank <= 0)
        difficulty_rank = 0;
    difficulty_time_reset();
    ai_level_set(difficulty, difficulty_rank);
}

void difficulty_time_update(void)
{
    s32 lives = 0;
    s32 i, count;

    if (!(game_flags & (GAME_STOP_ENEMIES | GAME_HIDE_ENEMIES))
        && !(stage_end_flags & (STAGE_TIME_OVER | STAGE_CLEAR)) && game_state == GAME_PLAY) {
        for (i = 0, count = 0; i < 2; i++) {
            if (GUNNER_PLAYS(i)) {
                lives += players[i].lives;
                count++;
            }
        }
        if (count > 0)
            lives /= count;
        if (lives <= 0)
            lives = 1;

        lives += active_player_count;
        count = STEP_FRAMES / lives;
        if (++difficulty_timer > count) {
            if (enemy_motion_rate_time > FASTEST_RATE) {
                enemy_motion_rate_time *= RATE_STEP;
                enemy_wait_rate *= RATE_STEP;
            } else {
                difficulty_raise_by_lives(1);
            }
            difficulty_timer = 0;
        }
    }
}

void stage_time_run(void (*update)(void))
{
    difficulty_time_update();
    if (update)
        update();
    if (play_time >= time_limit)
        stage_end_flags |= STAGE_TIME_OVER;
}

void stage_update_none(void)
{
}
