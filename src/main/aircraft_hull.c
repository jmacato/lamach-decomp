#include "translate.h"
#include "task.h"
#include "vehicle.h"
#include "game.h"
#include "draw.h"
#include "screen.h"
#include "stage.h"
#include "view.h"
#include "matrix.h"

enum {
    MODEL_INNER_PROPELLER = 391,
    MODEL_MIDDLE_PROPELLER = 3572,
    MODEL_OUTER_PROPELLER = 4538
};

#define PROPELLERS 6
#define PROPELLER_SPEED 1820

/* The places of the digits in aircraft_mission_text. */
#define LIMIT_DIGITS 73

extern s32 aircraft_propeller_angles[PROPELLERS];
extern f32 aircraft_spin;

extern Job *fade_from_black_start(s32, f32);

void aircraft_spin_update(void)
{
    mat_push();
    mat_translate(0.0f, 0.0f, 0.0f);
    mat_scale(200.0f, 200.0f, 200.0f);
    mat_pop();
    aircraft_spin += 10.0f;
}

void aircraft_propellers_draw(void)
{
    static const Vec places[PROPELLERS] = {
        { 415.0f, 135.0f, 347.0f }, { -415.0f, 135.0f, 347.0f },
        { 715.0f, 125.0f, 511.0f }, { -715.0f, 125.0f, 511.0f },
        { 1015.0f, 115.0f, 664.0f }, { -1015.0f, 115.0f, 664.0f }
    };
    static const s32 models[PROPELLERS] = {
        MODEL_INNER_PROPELLER, MODEL_INNER_PROPELLER, MODEL_MIDDLE_PROPELLER,
        MODEL_MIDDLE_PROPELLER, MODEL_OUTER_PROPELLER, MODEL_OUTER_PROPELLER
    };
    s32 i;

    for (i = 0; i < PROPELLERS; i++) {
        if (view_has_point_or_near(&places[i], -0.3f, 300.0f)) {
            mat_push();
            TRANSLATE(places[i]);
            if (aircraft_propeller_angles[i])
                mat_rotate_z(aircraft_propeller_angles[i]);
            model_draw(models[i]);
            mat_pop();
        }
        aircraft_propeller_angles[i] += PROPELLER_SPEED;
    }
}

void aircraft_hull_draw(Vehicle *vehicle)
{
    mat_push();
    mat_translate(0.0f, 0.0f, 0.0f);
    model_draw_address(0x612AA);
    mat_pop();
    aircraft_propellers_draw();
}

char *aircraft_mission_text =
    "$2DATE:09 AUGUST 2025\nTIME OVER TARGET: 19:30HOURS\n\n"
    "OPERATION TIME LIMIT 000SEC$6";

void aircraft_mission_show(void)
{
    if (game_state == GAME_PLAY) {
        aircraft_mission_text[LIMIT_DIGITS] = time_limit / 6000 + '0';
        aircraft_mission_text[LIMIT_DIGITS + 1] = time_limit / 600 % 10 + '0';
        aircraft_mission_text[LIMIT_DIGITS + 2] = time_limit / 60 % 10 + '0';
        stage_title_job_create(3, 15, 1);
        fade_from_black_start(2, 0.7f);
        text_job_create(14, 26, aircraft_mission_text, 1)->wait = 30;
    }
    aircraft_spin = 0.0f;
}
