#include "translate.h"
#include "player.h"
#include "task.h"
#include "result.h"
#include "image.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"

#define STAGES 10

extern s32 stage_end_mode;
extern s32 stage_end_count;
extern s32 stage_end_reset_flag;
extern s32 stage_end_player_count;
extern s32 stage_end_player_flags[];
extern s32 stage_end_game_place;
extern s32 stage_scores[][2];
extern s32 stage_completed[];
extern s32 stage_places[][2];

extern s32 rank_find_place();
extern void name_entry_score_save();
extern void name_entry_start();
extern s32 name_entry_run();
extern Job *fade_from_black_start();

/* Each of these numbers ends a sound that goes on, for example a rotor (116) or a tank (178). */
void stage_sounds_stop(s32 stage)
{
    switch (stage) {
    case STAGE_LOS_ANGELES:
        sound_play(SE_MOVIE_LA_3_STOP);
        sound_play(SE_MOVIE_HOVERCRAFT_STOP);
        sound_play(SE_HELICOPTER_STOP_122);
        sound_play(SE_HELICOPTER_STOP);
        sound_play(SE_BOSS_FLY_2_STOP);
        break;
    case STAGE_ALCATRAZ:
        sound_play(SE_MOVIE_HOVERCRAFT_STOP);
        break;
    case STAGE_LAS_VEGAS:
        sound_play(SE_HELICOPTER_STOP_122);
        sound_play(SE_HELICOPTER_STOP);
        sound_play(SE_TANK_STOP);
        break;
    case STAGE_YOSEMITE:
        sound_play(SE_TRAIN_STOP);
        sound_play(SE_BOSS_YOSEMITE_1_STOP);
        sound_play(SE_BOSS_YOSEMITE_2_STOP);
        break;
    case STAGE_VALLEY_OF_FIRE:
        sound_play(SE_1E08_STOP);
        sound_play(SE_1E12_STOP);
        sound_play(SE_TANK_STOP);
        break;
    }
}

void stage_end_leave(void)
{
    if (stage_end_flags & STAGE_FINISHED)
        stage_next_state();
}

void stage_results_clear(void)
{
    s32 i;

    for (i = 0; i < STAGES; i++) {
        stage_scores[i][0] = stage_scores[i][1] = 0;
        stage_places[i][0] = stage_places[i][1] = RANK_NONE;
    }
    stage_end_reset_flag = 1;
}

void stage_end_allow(void)
{
    stage_end_count = 0;
}

void stage_end_begin(void)
{
    if (player_count == 2) {
        stage_end_mode = 2;
    } else {
        if (players[0].flags & PLAYER_PLAYING)
            stage_end_mode = 0;
        else
            stage_end_mode = 1;
    }
    stage_end_player_count = player_count;
    stage_end_player_flags[0] = players[0].flags;
    stage_end_player_flags[1] = players[1].flags;
    player_status_show(0);
    stage_sounds_stop(stage_number);
    stage_update_hook = stage_end_leave;
}

void stage_end_finish(Job *job)
{
    game_flags |= GAME_END_ALL;
    stage_end_flags |= STAGE_FINISHED;
}

void stage_end_total_rank_show(Job *job)
{
    s32 rank;

    if (player_count == 1) {
        if ((players[0].flags & (PLAYER_PLAYING | PLAYER_OUT)) == PLAYER_PLAYING)
            rank = rank_find_place(players[0].score, TOTAL_RANK);
        else
            rank = rank_find_place(players[1].score, TOTAL_RANK);
    } else {
        rank = rank_find_place(players[0].score + players[1].score, TOTAL_RANK);
    }
    if (rank == 0) {
        stage_end_finish(job);
    } else {
        image_free_all();
        rom_bank_select(BANK_SCROLL);
        total_rank_images_load();
        total_rank_job_create(rank - 1)->end = stage_end_finish;
    }
}

void stage_end_final_result_start(void)
{
    FinalResult results[2];
    Job *job;
    s32 i;

    for (i = 0; i < 2; i++) {
        results[i].los_angeles = stage_scores[STAGE_LOS_ANGELES][i];
        results[i].las_vegas = stage_scores[STAGE_LAS_VEGAS][i];
        results[i].yosemite = stage_scores[STAGE_YOSEMITE][i];
        results[i].alcatraz = stage_scores[STAGE_ALCATRAZ][i];
        results[i].valley_of_fire = stage_scores[STAGE_VALLEY_OF_FIRE][i];
        results[i].total = results[i].los_angeles + results[i].las_vegas + results[i].yosemite
                           + results[i].alcatraz + results[i].valley_of_fire;
        results[i].ranks[0] = stage_places[STAGE_LOS_ANGELES][i];
        results[i].ranks[1] = stage_places[STAGE_LAS_VEGAS][i];
        results[i].ranks[2] = stage_places[STAGE_ALCATRAZ][i];
        results[i].ranks[3] = stage_places[STAGE_YOSEMITE][i];
        results[i].ranks[4] = stage_places[STAGE_VALLEY_OF_FIRE][i];
    }

    if (stage_end_player_count == 2)
        job = final_result_job_create(&results[0], &results[1]);
    else if ((stage_end_player_flags[0] & PLAYER_PLAYING) && !(stage_end_player_flags[1] & PLAYER_OUT))
        job = final_result_job_create(&results[0], 0);
    else
        job = final_result_job_create(0, &results[1]);
    job->end = stage_end_total_rank_show;
}

void stage_result_calculate(StageResult *results, s32 completed)
{
    s32 i;

    for (i = 0; i <= 1; i++) {
        results[i].seconds = players[i].time / 60;
        results[i].max_chain = players[i].max_chain;
        results[i].damages = players[i].damages;
        results[i].casualties = players[i].casualties;
        if ((stage_end_player_flags[i] & PLAYER_PLAYING) && !(stage_end_player_flags[i] & PLAYER_OUT)) {
            if (completed)
                results[i].points = stage_clear_bonus;
            else
                results[i].points = 0;
            results[i].points = results[i].seconds * 1000 + results[i].max_chain * 5000 + results[i].points;
            results[i].points = results[i].points + (results[i].damages * -5 + results[i].casualties * -10)
                                                   / 100.0 * results[i].points;
            if (results[i].points < 0)
                results[i].points = 0;
        } else {
            results[i].points = 0;
        }

        players[i].stage_score += results[i].points;
        results[i].score = players[i].stage_score;
        players[i].score += results[i].points;
        results[i].total = players[i].score;
        results[i].completed = completed;
    }

    stage_end_game_place = 0;
    results[0].rank = results[1].rank = RANK_NONE;
    if (stage_end_player_count == 1) {
        if ((stage_end_player_flags[0] & (PLAYER_PLAYING | PLAYER_OUT)) == PLAYER_PLAYING) {
            stage_end_game_place = rank_find_place(results[0].score, stage_number);
            if (stage_end_game_place)
                stage_places[stage_number][0] = results[0].rank = stage_end_game_place - 1;
        } else {
            stage_end_game_place = rank_find_place(results[1].score, stage_number);
            if (stage_end_game_place)
                stage_places[stage_number][1] = results[1].rank = stage_end_game_place - 1;
        }
    } else {
        stage_end_game_place = rank_find_place(results[0].score + results[1].score, stage_number);
        if (stage_end_game_place)
            stage_places[stage_number][0] = results[0].rank =
                stage_places[stage_number][1] = results[1].rank = stage_end_game_place - 1;
    }
}

void stage_end_fade_start(void)
{
    fade_from_black_start(2, 1.2f)->wait = 10;
}

void stage_end_after_result(Task *task)
{
    if (stage_end_flags & STAGE_IS_LAST) {
        stage_end_final_result_start();
    } else {
        game_flags |= GAME_END_ALL;
        stage_end_flags |= STAGE_FINISHED;
    }
}

void stage_end_name_entry_run(Task *task)
{
    if (name_entry_run(stage_number)) {
        game_flags &= ~GAME_END_ALL;
        rom_bank_select(BANK_SCROLL);
        image_free_all();
        play_images_load();
        stage_end_after_result(task);
        task_delete(task);
    }
}

void stage_end_name_entry_start(void)
{
    game_flags |= GAME_END_ALL;
    name_entry_start(stage_number);
    task_create_after(sizeof(Task), stage_end_name_entry_run, game_task);
}

void stage_end_result_done(Job *job)
{
    if (stage_end_game_place && name_entry_is_empty() && stage_end_player_count == 1) {
        stage_end_name_entry_start();
    } else {
        name_entry_score_save(stage_number);
        stage_end_after_result(&job->task);
    }
}

void stage_end_complete_result_start(void)
{
    StageResult results[2];
    Job *job;

    stage_result_calculate(results, 1);
    stage_scores[stage_number][0] = results[0].score;
    stage_scores[stage_number][1] = results[1].score;
    stage_completed[stage_number] = 1;
    if (stage_end_player_count == 2)
        job = stage_result_job_create(&results[0], &results[1], 0);
    else if ((stage_end_player_flags[0] & (PLAYER_PLAYING | PLAYER_OUT)) == PLAYER_PLAYING)
        job = stage_result_job_create(&results[0], 0, 0);
    else
        job = stage_result_job_create(0, &results[1], 0);
    stage_end_fade_start();
    job->wait = 5;
    job->end = stage_end_result_done;
}

s32 stage_complete_voices[] = { 332, 332, 333, 336, 334, 335, 336 };

void stage_end_complete_start(void)
{
    s32 i;

    if (stage_end_count == 0) {
        player_gun_enable(0);
        game_flags |= GAME_END_SHOTS;
        stage_end_begin();
        for (i = 0; i <= 1; i++) {
            if ((stage_end_player_flags[i] & PLAYER_PLAYING) && !(stage_end_player_flags[i] & PLAYER_OUT)
                && time_limit < TIME_LIMIT_NONE)
                players[i].time = time_limit - play_time;
        }
        mission_complete_job_create(4, 17)->end = stage_end_complete_result_start;
        if (stage_number <= 7)
            sound_play(stage_complete_voices[stage_number]);
        sound_play_music(BGM_STAGE_CLEAR);
    }
    slow_motion_rate = 1;
}

void stage_end_failed_result_start(void)
{
    StageResult results[2];
    Job *job;

    stage_result_calculate(results, 0);
    stage_scores[stage_number][0] = results[0].score;
    stage_scores[stage_number][1] = results[1].score;
    stage_completed[stage_number] = 0;
    if (stage_end_player_count == 2)
        job = stage_result_job_create(&results[0], &results[1], 0);
    else if ((stage_end_player_flags[0] & (PLAYER_PLAYING | PLAYER_OUT)) == PLAYER_PLAYING)
        job = stage_result_job_create(&results[0], 0, 0);
    else
        job = stage_result_job_create(0, &results[1], 0);
    stage_end_fade_start();
    job->wait = 5;
    job->end = stage_end_result_done;
}

s32 stage_failed_voices[] = { 338, 339, 340, 341, 342, 343 };

void stage_end_failed_start(void)
{
    if (stage_end_count == 0) {
        player_gun_enable(0);
        stage_end_begin();
        mission_failed_job_create(4, 15)->end = stage_end_failed_result_start;
        if (stage_number <= 6)
            sound_play(stage_failed_voices[stage_number]);
        sound_play_music(BGM_STAGE_FAILED);
    }
    game_flags |= GAME_STOP_ALL;
}

void stage_end(void)
{
    if (stage_end_flags & STAGE_IS_LAST)
        joining_closed = 1;
    if (stage_end_flags & STAGE_CLEAR)
        stage_end_complete_start();
    else
        stage_end_failed_start();
    stage_end_count++;
}

s32 stage_end_ready(void)
{
    return 1;
}

s32 stage_is_completed(s32 stage)
{
    return stage_completed[stage];
}
