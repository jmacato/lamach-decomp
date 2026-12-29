#ifndef SCREEN_H
#define SCREEN_H

#include "types.h"
#include "result.h"

extern s32 letter_models_1[];
extern s32 letter_models_2[];
extern s32 letter_models_3[];
extern s32 letter_models_4[];
extern s32 letter_models_5[];
extern s32 front_pictures;
extern s32 bonus_popup_covers;
extern s32 points_line_rows[];
extern s32 points_line_times[];

extern Job *stage_result_job_create(StageResult *first, StageResult *second, s32 unused);
extern Job *final_result_job_create(FinalResult *first, FinalResult *second);
extern Job *points_job_create(s32 slot, s32 x, s32 y, s32 unused, s32 value, s32 factor);
extern Job *mission_complete_job_create(s32 x, s32 y);
extern Job *mission_failed_job_create(s32 x, s32 y);
extern void stage_title_job_create();
extern void layer_shake_job_create(f32 seconds, s32 size, s32 shaken_layers);
extern Job *ready_job_create(f32 seconds);
extern Job *fire_job_create(f32 seconds);
extern Job *warning_job_create();
extern Job *noise_job_create();
extern Job *text_job_create();
extern Job *speech_job_create();
extern void speech_job_stop();
extern void combo_job_create();
extern Job *total_rank_job_create(s32 place);

extern void staff_roll_set_ending();
extern void staff_roll_start(void);
extern s32 staff_roll_run(void);

extern void stage_select_play_counts_set(void);
extern void stage_select_routes_clear(void);
extern void stage_select_start(void);
extern s32 stage_select_run(void);

extern void letters_init(void);
extern void letters_set_font();
extern void letters_set_view();
#endif
