#include "translate.h"
#include "task.h"
#include "result.h"
#include "image.h"
#include "layer.h"
#include "light.h"
#include "matrix.h"
#include "screen.h"
#include "settings.h"
#include "sound.h"
#include "tiles.h"
#include "vector.h"

#define LARGER(a, b) ((a) > (b) ? (a) : (b))

#define NOISE_CELLS 256
#define NO_RANK_IMAGE 10
#define RANK_TIME 0x4000
#define SPEECH_SIZE 4

enum { SHAKE_FRONT = 1, SHAKE_BACK = 2 };
enum {
    COUNT_LOS_ANGELES, COUNT_ALCATRAZ, COUNT_LAS_VEGAS, COUNT_YOSEMITE, COUNT_VALLEY_OF_FIRE, COUNT_TOTAL,
    COUNT_END
};

typedef struct {
    Job job;
    u16 gunners;
    u16 time;
    s32 step[2];
    StageResult goal[2];
    StageResult now[2];
} StageResultJob;

typedef struct {
    Job job;
    u16 gunners;
    u16 time;
    u16 state;
    FinalResult goal[2];
    FinalResult now[2];
} FinalResultJob;

typedef struct {
    Job job;
    s32 value;
    s32 factor;
    s32 slot;
    s32 x;
    s32 y;
    s32 row;
    u16 unused;
    u16 digits[8];
} PointsJob;

typedef struct {
    Job job;
    s32 x;
    s32 y;
    u16 time;
    u16 stage;
} MessageJob;

typedef struct {
    Job job;
    f32 time;
    f32 speed;
    s16 size;
    u16 shaken_layers;
} ShakeJob;

typedef struct {
    Job job;
    f32 time;
    f32 speed;
} PictureJob;

typedef struct {
    Job job;
    s16 count;
    s16 time;
    s16 last_beep;
} WarningJob;

typedef struct {
    Job job;
    u16 frames[NOISE_CELLS];
    u16 side;
    u16 time;
} NoiseJob;

typedef struct {
    Job job;
    const char *text;
    s32 x;
    s32 y;
    s32 left;
    s32 top;
    s32 delay;
    u32 length;
    u32 wait;
} TextJob;

typedef struct {
    Job job;
    u16 unused;
    u16 number;
    u16 voice;
    u16 started;
    s32 time;
    s32 next;
    const s32 *subtitles;
} SpeechJob;

typedef struct {
    Job job;
    s32 x;
    s32 y;
    s32 count;
    s32 rank;
    u32 time;
} ComboJob;

typedef struct {
    Job job;
    s32 place;
    u32 time;
} TotalRankJob;

s32 count_step(s32 value)
{
    s32 step = value / 27;

    if (value >= 0)
        return step + 1;
    return step - 1;
}

void stage_result_job_update(StageResultJob *p)
{
    s32 i;

    if (p->time >= 20) {
        for (i = 0; i < 2; i++) {
            if (p->gunners >> i & 1 && p->time > 180 && p->now[i].points > 0) {
                s32 step = MIN(p->now[i].points, p->step[i]);

                p->now[i].score += step;
                p->now[i].points -= p->step[i];
                if (p->now[i].points < 0)
                    p->now[i].points = 0;
                if ((p->time & 3) == i * 2)
                    sound_play(SE_SCORE_COUNT);
            }
        }
    }

    front_pictures |= FRONT_RESULT;
    p->time += 2;
    if (p->time >= 420)
        model_limit = 0;

    if ((p->gunners & BOTH_GUNNERS) != BOTH_GUNNERS
        && ((p->gunners & GUNNER_1 && p->goal[0].rank >= 0 && p->goal[0].rank < 10)
            || (p->gunners & GUNNER_2 && p->goal[1].rank >= 0 && p->goal[1].rank < 10))) {
        if (p->time < RANK_TIME) {
            if (p->time >= 480)
                p->time += RANK_TIME;
        } else {
            if (p->time % 40 == 32)
                sound_play(SE_RANK_BLINK);
            if (p->time > RANK_TIME + 839) {
                front_pictures &= ~FRONT_RESULT;
                p->job.flags = JOB_END;
            }
        }
    } else if (p->time >= 480) {
        front_pictures &= ~FRONT_RESULT;
        p->job.flags = JOB_END;
    }
}

void stage_result_job_draw(StageResultJob *p)
{
    s32 ready = p->time >= 20;

    plane_scroll(LAYER_FRONT, 0, 0);
    plane_scroll(LAYER_BACK, 0, 0);
    stage_result_draw(&p->now[0], &p->now[1], p->time, ready, p->gunners);
}

Job *stage_result_job_create(StageResult *first, StageResult *second, s32 unused)
{
    s32 gunners = 0;
    StageResultJob *p = job_create(sizeof(StageResultJob));
    s32 i;

    p->job.flags |= JOB_ALWAYS;
    p->job.update = stage_result_job_update;
    p->job.draw = stage_result_job_draw;
    p->time = 0;
    if (first) {
        p->goal[0] = *first;
        gunners |= GUNNER_1;
    }
    if (second) {
        p->goal[1] = *second;
        gunners |= GUNNER_2;
    }
    for (i = 0; i < 2; i++) {
        p->now[i].unused[0] = 0;
        p->now[i].unused[1] = 0;
        p->now[i].unused[2] = 0;
        p->now[i].unused[3] = 0;
        p->now[i].unused[4] = 0;
        p->now[i].unused[5] = 0;
        p->now[i].total = p->goal[i].total;
        p->now[i].completed = p->goal[i].completed;
        p->now[i].seconds = p->goal[i].seconds;
        p->now[i].max_chain = p->goal[i].max_chain;
        p->now[i].damages = p->goal[i].damages;
        p->now[i].casualties = p->goal[i].casualties;
        p->now[i].points = p->goal[i].points;
        p->now[i].score = p->goal[i].score - p->goal[i].points;
        p->now[i].rank = p->goal[i].rank;
        p->step[i] = count_step(p->goal[i].points);
    }
    p->gunners = gunners;
    return &p->job;
}

#define COUNT_TO_GOAL(value) \
    step = count_step(p->goal[i].value); \
    if (p->goal[i].value < 0) \
        p->now[i].value = LARGER(p->now[i].value + step, p->goal[i].value); \
    else \
        p->now[i].value = MIN(p->now[i].value + step, p->goal[i].value); \
    if (p->now[i].value == p->goal[i].value) \
        done[i] = 1

void final_result_job_update(FinalResultJob *p)
{
    s32 done[2];
    s32 i;
    s32 step;

    if (p->time >= 80) {
        for (i = 0; i < 2; i++) {
            done[i] = 0;
            if (p->gunners >> i & 1) {
                switch (p->state) {
                case COUNT_LOS_ANGELES:
                    COUNT_TO_GOAL(los_angeles);
                    break;
                case COUNT_ALCATRAZ:
                    COUNT_TO_GOAL(alcatraz);
                    break;
                case COUNT_LAS_VEGAS:
                    COUNT_TO_GOAL(las_vegas);
                    break;
                case COUNT_YOSEMITE:
                    COUNT_TO_GOAL(yosemite);
                    break;
                case COUNT_VALLEY_OF_FIRE:
                    COUNT_TO_GOAL(valley_of_fire);
                    break;
                case COUNT_TOTAL:
                    if (p->goal[i].total < 0) {
                        step = MIN(count_step(p->goal[i].total) / 3, -1);
                        p->now[i].total = LARGER(p->now[i].total + step, p->goal[i].total);
                    } else {
                        step = LARGER(count_step(p->goal[i].total) / 3, 1);
                        p->now[i].total = MIN(p->now[i].total + step, p->goal[i].total);
                    }
                    if (p->now[i].total == p->goal[i].total)
                        done[i] = 1;
                    break;
                case COUNT_END:
                    break;
                }
                if (p->state < COUNT_END && (p->time & 3) == i)
                    sound_play(SE_SCORE_COUNT);
            }
        }
        switch (p->gunners & BOTH_GUNNERS) {
        case GUNNER_1:
            if (done[0])
                p->state++;
            break;
        case GUNNER_2:
            if (done[1])
                p->state++;
            break;
        case BOTH_GUNNERS:
            if (done[0] && done[1])
                p->state++;
            break;
        }
    }
    model_limit = 0;
    front_pictures |= FRONT_RESULT;
    if (++p->time >= 600) {
        front_pictures &= ~FRONT_RESULT;
        p->job.flags = JOB_END;
    }
}

void final_result_job_draw(FinalResultJob *p)
{
    s32 ready = p->time >= 20;

    plane_scroll(LAYER_FRONT, 0, 0);
    plane_scroll(LAYER_BACK, 0, 0);
    final_result_draw(&p->now[0], &p->now[1], p->time, ready, p->gunners);
}

Job *final_result_job_create(FinalResult *first, FinalResult *second)
{
    s32 gunners = 0;
    FinalResultJob *p = job_create(sizeof(FinalResultJob));
    s32 i, j;

    p->job.flags |= JOB_ALWAYS;
    p->job.update = final_result_job_update;
    p->job.draw = final_result_job_draw;
    p->time = 0;
    if (first) {
        p->goal[0] = *first;
        gunners |= GUNNER_1;
    }
    if (second) {
        p->goal[1] = *second;
        gunners |= GUNNER_2;
    }
    for (i = 0; i < 2; i++) {
        p->now[i].los_angeles = 0;
        p->now[i].las_vegas = 0;
        p->now[i].yosemite = 0;
        p->now[i].alcatraz = 0;
        p->now[i].valley_of_fire = 0;
        p->now[i].total = 0;
        for (j = 0; j < 5; j++)
            p->now[i].ranks[j] = p->goal[i].ranks[j];
    }
    p->gunners = gunners;
    p->state = COUNT_LOS_ANGELES;
    model_limit = 0;
    return &p->job;
}

void points_job_update(PointsJob *p)
{
    if (points_line_times[p->slot] == 0) {
        p->job.flags = JOB_END;
        points_line_rows[p->slot] = 0;
    } else if (points_line_rows[p->slot] == p->row) {
        points_line_times[p->slot]--;
    }
}

void points_job_draw(PointsJob *p)
{
    points_line_draw(p->x, p->y + p->row, p->value, p->factor, p->digits);
}

Job *points_job_create(s32 slot, s32 x, s32 y, s32 unused, s32 value, s32 factor)
{
    PointsJob *p;
    u16 *digits;
    s32 i;

    if (slot == -1) {
        for (i = 0; i < 2; i++)
            points_line_rows[i] = points_line_times[i] = 0;
        return 0;
    }

    p = job_create_last(sizeof(PointsJob));
    p->job.flags |= JOB_ALWAYS;
    p->job.update = points_job_update;
    p->job.draw = points_job_draw;
    p->unused = 0;

    points_line_rows[slot] += 2;
    if (points_line_rows[slot] >= 40)
        points_line_rows[slot] = 0;
    p->slot = slot;
    p->x = x;
    p->y = y;
    p->row = points_line_rows[slot];
    p->value = value;
    p->factor = LARGER(factor - 1, 0);
    if (p->factor > 18)
        p->factor = 19;

    number_split(value);
    digits = number_digits_get();
    for (i = 0; i < 8; i++)
        p->digits[i] = digits[i];

    points_line_times[slot] = 60;
    return &p->job;
}

void mission_complete_job_update(MessageJob *p)
{
    front_pictures |= FRONT_RESULT;
    if (++p->time >= 300) {
        front_pictures &= ~FRONT_RESULT;
        p->job.flags = JOB_END;
    }
}

void mission_complete_job_draw(MessageJob *p)
{
    mission_complete_draw(p->x, p->y);
}

Job *mission_complete_job_create(s32 x, s32 y)
{
    MessageJob *p = job_create_last(sizeof(MessageJob));

    p->job.flags |= JOB_ALWAYS;
    p->job.update = mission_complete_job_update;
    p->job.draw = mission_complete_job_draw;
    p->time = 0;
    p->x = x;
    p->y = y;
    return &p->job;
}

void mission_failed_job_update(MessageJob *p)
{
    front_pictures |= FRONT_RESULT;
    if (++p->time >= 130) {
        front_pictures &= ~FRONT_RESULT;
        p->job.flags = JOB_END;
    }
}

void mission_failed_job_draw(MessageJob *p)
{
    if (p->time > 45) {
        mission_failed_draw(p->x, p->y);
        if (p->time % 30 < 24 && stage_number != STAGE_VALLEY_OF_FIRE)
            try_next_stage_draw(p->x + 6, p->y + 10);
    } else {
        time_is_up_draw(p->x + 4, p->y);
    }
}

Job *mission_failed_job_create(s32 x, s32 y)
{
    MessageJob *p = job_create_last(sizeof(MessageJob));

    p->job.flags |= JOB_ALWAYS;
    p->job.update = mission_failed_job_update;
    p->job.draw = mission_failed_job_draw;
    p->time = 0;
    p->x = x;
    p->y = y;
    return &p->job;
}

void stage_title_job_update(MessageJob *p)
{
    bonus_popup_covers |= COVER_STAGE_TITLE;
    if (++p->time >= 260) {
        bonus_popup_covers &= ~COVER_STAGE_TITLE;
        p->job.flags = JOB_END;
    }
}

void stage_title_job_draw(MessageJob *p)
{
    Layer *layer = layer_get();

    stage_title_draw(p->x + BACK_COLUMN, p->y);
    if (p->time >= 40) {
        s32 time = p->time - 40;

        stage_text_draw(p->x + 1, p->y + 8, p->stage, time / 4);
    }
    layer->scroll_attenuation = 0;
    layer->scroll_fog = 0;
}

void stage_title_job_end(void)
{
    plane_set_mode(LAYER_BACK, 0, 1, 0);
}

void stage_title_job_create(s32 x, s32 y, s32 stage)
{
    MessageJob *p = job_create(sizeof(MessageJob));

    p->job.flags |= JOB_ALWAYS;
    p->job.update = stage_title_job_update;
    p->job.draw = stage_title_job_draw;
    p->job.end = stage_title_job_end;
    p->time = 0;
    p->x = x;
    p->y = y;
    p->stage = stage;
    model_limit = 0;
}

void layer_shake_job_update(ShakeJob *p)
{
    p->time += p->speed;
    if (p->time >= 1.0f)
        p->job.flags = JOB_END;
    if (p->shaken_layers & SHAKE_FRONT)
        plane_scroll(LAYER_FRONT, random_range(-p->size, p->size), random_range(-p->size, p->size));
    if (p->shaken_layers & SHAKE_BACK)
        plane_scroll(LAYER_BACK, random_range(-p->size, p->size), random_range(-p->size, p->size));
}

void layer_shake_job_end(ShakeJob *p)
{
    if (p->shaken_layers & SHAKE_FRONT)
        plane_scroll(LAYER_FRONT, 0, 0);
    if (p->shaken_layers & SHAKE_BACK)
        plane_scroll(LAYER_BACK, 0, 0);
}

void layer_shake_job_create(f32 seconds, s32 size, s32 shaken_layers)
{
    ShakeJob *p = job_create_last(sizeof(ShakeJob));

    p->job.update = layer_shake_job_update;
    p->job.draw = 0;
    p->job.end = layer_shake_job_end;
    p->speed = FRAME_SECONDS / seconds;
    p->time = -p->speed;
    p->size = size;
    p->shaken_layers = shaken_layers;
}

void picture_job_update(PictureJob *p)
{
    p->time += p->speed;
    if (p->time >= 1.0f)
        p->job.flags = JOB_END;
}

void ready_job_draw(void)
{
    ready_draw(16, 18);
}

Job *ready_job_create(f32 seconds)
{
    PictureJob *p = job_create_last(sizeof(PictureJob));

    p->job.update = picture_job_update;
    p->job.draw = ready_job_draw;
    p->speed = FRAME_SECONDS / seconds;
    p->time = -p->speed;
    return &p->job;
}

void fire_job_draw(void)
{
    fire_draw(16, 18);
}

Job *fire_job_create(f32 seconds)
{
    PictureJob *p = job_create_last(sizeof(PictureJob));

    p->job.update = picture_job_update;
    p->job.draw = fire_job_draw;
    p->speed = FRAME_SECONDS / seconds;
    p->time = -p->speed;
    return &p->job;
}

void warning_job_update(WarningJob *p)
{
    front_pictures |= FRONT_WARNING;
    if ((++p->time & 7) == 0 && --p->count <= 0) {
        front_pictures &= ~FRONT_WARNING;
        p->job.flags = JOB_END;
    }
}

void warning_job_draw(WarningJob *p)
{
    static const s16 beeps[8] = { 0, 0, 0, 2, 1, 0, 1, 1 };
    s16 beep = beeps[(u32)p->time >> 3 & 7];
    s16 phase = p->time % 20;

    if (phase <= 15)
        warning_draw(10, 19, p->time);
    if (beep != 0 && p->last_beep != beep && beep == 2)
        sound_play(SE_WARNING_BEEP);
    p->last_beep = beep;
}

Job *warning_job_create(s32 count)
{
    WarningJob *p = job_create_last(sizeof(WarningJob));

    p->job.update = warning_job_update;
    p->job.draw = warning_job_draw;
    p->last_beep = 0;
    p->time = 0;
    p->count = count * 8;
    sound_play(VOICE_WARNING);
    return &p->job;
}

void noise_job_update(NoiseJob *p)
{
    s32 i;

    bonus_popup_covers |= COVER_NOISE;
    for (i = 0; i < NOISE_CELLS; i++)
        p->frames[i] = (p->frames[i] + 1) & 3;
    if (++p->time >= 20) {
        bonus_popup_covers &= ~COVER_NOISE;
        p->job.flags = JOB_END;
    }
}

void noise_job_draw(NoiseJob *p)
{
    s32 row, column;
    s32 cell = 0;

    switch (p->side) {
    case 0:
    case BOTH_GUNNERS:
        for (row = 0; row < 16; row++)
            for (column = 0; column < 16; column++)
                noise_draw(column * 4 + BACK_COLUMN, row * 4, p->frames[cell++]);
        break;
    case GUNNER_1:
        for (row = 0; row < 16; row++)
            for (column = 0; column < 8; column++)
                noise_draw(column * 4 + BACK_COLUMN, row * 4, p->frames[cell++]);
        break;
    case GUNNER_2:
        for (row = 0; row < 16; row++)
            for (column = 0; column < 8; column++)
                noise_draw(column * 4 + BACK_COLUMN + 31, row * 4, p->frames[cell++]);
        break;
    }
    plane_scroll(LAYER_BACK, 0, 0);
}

void noise_job_end(void)
{
}

Job *noise_job_create(s32 side)
{
    NoiseJob *p = job_create_last(sizeof(NoiseJob));
    s32 i;

    p->job.flags |= JOB_ALWAYS;
    p->job.update = noise_job_update;
    p->job.draw = noise_job_draw;
    p->job.end = noise_job_end;
    p->time = 0;
    p->side = side;
    for (i = 0; i < NOISE_CELLS; i++)
        p->frames[i] = random_range(0, 3);
    return &p->job;
}

void text_job_update(TextJob *p)
{
    if (p->wait) {
        p->wait--;
        return;
    }
    switch (p->text[p->length]) {
    case '@':
        p->length++;
        break;
    case '$':
        p->length++;
        p->wait += (p->text[p->length++] - '0') * 10;
        return;
    case 0:
        p->job.flags = JOB_END;
        return;
    }
    p->length++;
    p->wait = p->delay;
}

void text_job_draw(TextJob *p)
{
    s32 i = 0;
    s32 x = p->x;
    s32 y = p->y;
    s32 row = 0;

    while (i < p->length) {
        switch (p->text[i]) {
        case '@':
            i++;
            row = p->text[i] - '0';
            i++;
            break;
        case '$':
            i += 2;
            break;
        case '\n':
            i++;
            x = p->x;
            y++;
            break;
        default:
            letter_image_draw(x++, y, p->text[i++], row);
            break;
        }
    }
    if ((p->wait & 7) < 6)
        letter_image_draw(x, y, '#', row);
}

Job *text_job_create(s32 x, s32 y, const char *text, s32 delay)
{
    TextJob *p = job_create_last(sizeof(TextJob));

    p->job.flags |= JOB_ALWAYS;
    p->job.update = text_job_update;
    p->job.draw = text_job_draw;
    p->text = text;
    p->x = p->left = x;
    p->y = p->top = y;
    p->length = 0;
    p->delay = p->wait = delay;
    return &p->job;
}

/* A voice for each speech, or 0. */
const s32 speech_voices_la[] = { 293, 294, 295, 296, 297, 298, 299, 0, 300 };
const s32 speech_voices_vegas[] = { 304, 305, 306, 307 };
const s32 speech_voices_alcatraz[] = { 311, 312, 313, 0, 314 };
const s32 speech_voices_yosemite[] = { 316, 317, 318, 319, 0, 320 };
const s32 speech_voices_valley[] = { 322, 323, 324, 325 };

/* Two subtitles for each speech: frames, picture row. The end is -1. */
const s32 speech_times_la_japan[][SPEECH_SIZE] = {
    { 174, 0, 230, 1 },
    { 160, 2, 132, 3 },
    { 106, 4, 150, 5 },
    { 190, 6, 120, 7 },
    { 150, 8, 120, 9 },
    { 103, 10, 190, 11 },
    { 180, 12, -1, -1 },
    { 120, 13, -1, -1 },
    { 204, 14, -1, -1 },
};
const s32 speech_times_vegas_japan[][SPEECH_SIZE] = {
    { 223, 0, -1, -1 },
    { 246, 1, -1, -1 },
    { 250, 2, -1, -1 },
    { 204, 3, -1, -1 },
};
const s32 speech_times_alcatraz_japan[][SPEECH_SIZE] = {
    { 215, 0, -1, -1 },
    { 205, 1, 170, 2 },
    { 180, 3, -1, -1 },
    { 120, 4, -1, -1 },
    { 90, 5, 120, 6 },
};
const s32 speech_times_yosemite_japan[][SPEECH_SIZE] = {
    { 106, 0, 78, 1 },
    { 211, 2, 71, 3 },
    { 131, 4, -1, -1 },
    { 240, 5, -1, -1 },
    { 120, 6, -1, -1 },
    { 204, 7, -1, -1 },
};
const s32 speech_times_valley_japan[][SPEECH_SIZE] = {
    { 120, 0, -1, -1 },
    { 120, 1, 120, 2 },
    { 325, 3, -1, -1 },
    { 204, 4, -1, -1 },
};
const s32 speech_times_la_english[][SPEECH_SIZE] = {
    { 174, 0, 230, 1 },
    { 160, 2, 132, 3 },
    { 106, 4, 150, 5 },
    { 190, 6, 120, 7 },
    { 270, 8, -1, -1 },
    { 103, 9, 190, 10 },
    { 180, 11, -1, -1 },
    { 120, 12, -1, -1 },
    { 204, 13, -1, -1 },
};
const s32 speech_times_vegas_english[][SPEECH_SIZE] = {
    { 223, 0, -1, -1 },
    { 246, 1, -1, -1 },
    { 250, 2, -1, -1 },
    { 204, 3, -1, -1 },
};
const s32 speech_times_alcatraz_english[][SPEECH_SIZE] = {
    { 215, 0, -1, -1 },
    { 205, 1, 170, 2 },
    { 180, 3, -1, -1 },
    { 120, 4, -1, -1 },
    { 184, 5, -1, -1 },
};
const s32 speech_times_yosemite_english[][SPEECH_SIZE] = {
    { 106, 0, 78, 1 },
    { 211, 2, 71, 3 },
    { 131, 4, -1, -1 },
    { 240, 5, -1, -1 },
    { 120, 6, -1, -1 },
    { 204, 7, -1, -1 },
};
const s32 speech_times_valley_english[][SPEECH_SIZE] = {
    { 120, 0, -1, -1 },
    { 120, 1, 120, 2 },
    { 325, 3, -1, -1 },
    { 144, 4, -1, -1 },
};

const u16 speech_counts[] = { 9, 9, 4, 4, 5, 6, 4, 9 };

const s32 *speech_times_japan[] = {
    speech_times_la_japan[0],
    speech_times_la_japan[0],
    speech_times_vegas_japan[0],
    speech_times_valley_japan[0],
    speech_times_alcatraz_japan[0],
    speech_times_yosemite_japan[0],
    speech_times_valley_japan[0],
    speech_times_la_japan[0],
};
const s32 *speech_times_english[] = {
    speech_times_la_english[0],
    speech_times_la_english[0],
    speech_times_vegas_english[0],
    speech_times_valley_english[0],
    speech_times_alcatraz_english[0],
    speech_times_yosemite_english[0],
    speech_times_valley_english[0],
    speech_times_la_english[0],
};
const s32 *speech_voices[] = {
    speech_voices_la,
    speech_voices_la,
    speech_voices_vegas,
    speech_voices_valley,
    speech_voices_alcatraz,
    speech_voices_yosemite,
    speech_voices_valley,
    speech_voices_la,
};

void speech_job_update(SpeechJob *p)
{
    if (p->started == 0) {
        if (speech_voices[stage_number][p->voice])
            sound_play(speech_voices[stage_number][p->voice]);
        p->started++;
    }
    if (--p->time == 0) {
        if (p->subtitles[++p->next] < 0 || p->next % SPEECH_SIZE == 0)
            p->job.flags = JOB_END;
        else
            p->time = p->subtitles[p->next++];
    }
}

void speech_job_draw(SpeechJob *p)
{
    if (!(p->job.flags & JOB_END) && p->subtitles[p->next] >= 0)
        subtitle_draw(0, 39, p->unused, p->subtitles[p->next], (u32)p->time >> 3);
}

Job *speech_job_create(s32 unused, s32 number)
{
    SpeechJob *p;

    if (speech_counts[stage_number] <= number)
        return 0;
    p = job_create_last(sizeof(SpeechJob));
    p->job.flags |= JOB_ALWAYS;
    p->job.update = speech_job_update;
    p->job.draw = speech_job_draw;
    p->unused = unused;
    p->number = number;
    if (game_country == JAPAN)
        p->subtitles = speech_times_japan[stage_number];
    else
        p->subtitles = speech_times_english[stage_number];
    p->next = number * SPEECH_SIZE;
    p->voice = number;
    p->time = p->subtitles[p->next++];
    p->started = 0;
    return &p->job;
}

void speech_job_stop(s32 unused, s32 number)
{
    speech_job_create(unused, number)->wait = 120;
}

void combo_job_update(ComboJob *p)
{
    if (p->time)
        p->time--;
    else
        p->job.flags = JOB_END;
}

void combo_job_draw(ComboJob *p)
{
    if (p->time % 26 < 20)
        combo_draw(p->x, p->y, p->count, p->rank);
}

s32 combo_side_x[] = { 3, 36 };

void combo_job_create(s32 player, s32 count)
{
    ComboJob *p = job_create_last(sizeof(ComboJob));

    p->job.flags |= JOB_ALWAYS;
    p->job.update = combo_job_update;
    p->job.draw = combo_job_draw;
    p->x = combo_side_x[player & 1];
    p->y = 33;
    p->count = count;

    if (count < 5)
        p->rank = 5;
    else if (count < 10)
        p->rank = 4;
    else if (count < 15)
        p->rank = 3;
    else if (count < 20)
        p->rank = 2;
    else
        p->rank = count < 25;

    p->time = 150;
}

void total_rank_job_update(TotalRankJob *p)
{
    if (p->time < 300)
        p->time++;
    else
        p->job.flags = JOB_END;
}

void total_rank_job_draw(TotalRankJob *p)
{
    s32 place;
    s32 phase;

    if (p->time < 240) {
        place = p->place;
        phase = p->time % 40;
        if (phase == 32)
            sound_play(SE_RANK_BLINK);
        if (phase >= 32)
            place = NO_RANK_IMAGE;
        total_rank_draw(place);
    } else {
        total_rank_draw(p->place);
    }
}

Job *total_rank_job_create(s32 place)
{
    TotalRankJob *p;

    if (place > 9)
        return 0;
    p = job_create_last(sizeof(TotalRankJob));
    p->job.flags |= JOB_ALWAYS;
    p->job.update = total_rank_job_update;
    p->job.draw = total_rank_job_draw;
    p->place = place;
    p->time = 0;
    return &p->job;
}
