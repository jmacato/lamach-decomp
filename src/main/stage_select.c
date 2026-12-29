#include "translate.h"
#include "audit.h"
#include "image.h"
#include "matrix.h"
#include "player.h"
#include "camera.h"
#include "draw.h"
#include "layer.h"
#include "render.h"
#include "screen.h"
#include "settings.h"
#include "sound.h"
#include "stage.h"
#include "text.h"
#include "tiles.h"
#include "rom/scroll.h"
#include "vector.h"

#define PLAYING(i) ((players[i].flags & PLAYER_PLAYING) && !(players[i].flags & PLAYER_OUT))

/* The routes are in the order of their panels on the page. The last one opens after the other four. */
enum { ROUTE_LOS_ANGELES, ROUTE_ALCATRAZ, ROUTE_LAS_VEGAS, ROUTE_YOSEMITE, ROUTE_VALLEY_OF_FIRE, ROUTES };
#define ROUTE_NONE -1
#define OPEN_ROUTES 4
#define TEST_STAGES 10

enum { MODEL_NOTHING = 5884, MODEL_AIM_1 = 1836, MODEL_AIM_2 = 1969 };

/* The time runs down to the choice at 0 and then to the end of the briefing. */
#define SELECT_TIME 900
#define TRIGGER_TIME 890
#define FINAL_MISSION_TIME 240
#define BRIEFING_END -900

extern s32 stage_select_panel_x;
extern s32 stage_select_test_list_on;
extern s32 stage_select_trigger_free[2];
extern int stage_select_time;
extern s32 stage_select_route;
extern s32 stage_select_confirm_time;
extern s32 stage_select_test_choice;
extern s32 stage_select_test_done[];
extern s32 stage_select_route_done[];
extern u16 image_select_page;
extern u16 image_select_panels_lit[];
extern u16 image_select_panels_dark[];
extern u16 image_select_time_digits;
extern u16 image_select_level_lit;
extern u16 image_select_level_dark;
extern u16 image_select_completed;
extern u16 image_select_map_marks;
extern u16 image_select_shoot;
extern u16 image_select_final_mission;
extern u16 image_select_briefing;
extern u16 image_select_targets[];
extern u16 image_select_alert;
extern s32 stage_select_briefing_count;
extern s32 stage_select_briefing_page;
extern s32 stage_select_first_credits;
extern s32 stage_select_first_plays;

extern void fade_from_black_start();
extern void fade_from_white_start();

void stage_select_play_counts_set(void)
{
    stage_select_first_credits = bookkeeping.coins[0] + bookkeeping.coins[1] + bookkeeping.coins[2]
                                 + bookkeeping.coins[3];
    stage_select_first_plays = bookkeeping.games;
}

static const char test_stage_names[TEST_STAGES][24] = {
    "0 : Zero",
    "1 : LOSANGELS",
    "2 : LAS VEGAS",
    "3 : YOSEMITE",
    "4 : ALCATRAZ",
    "5 : VALLEY OF FIRE",
    "6 : TEST STAGE",
    "7 : TEST A",
    "8 : TEST B",
    "9 : TEST C",
};

s32 stage_select_voices[] = { 292, 308, 301, 315, 321 };

/* The order of the texts is Los Angeles, Las Vegas, Alcatraz, Yosemite and Valley of Fire. */
const char *stage_select_briefings[] = {
    "@1Los Angeles [Down Town]$2\n\n\nWe have received reports of\n"
        "military aggression in L.A.\nThey are a full_strength army,\nbut we have not settled on\n"
        "identification.$2\n\nYou are permitted\nabsolute destruction\nagainst unknown enemies.\n"
        "Your task is to extract\nthe President quickly.\n\nWe wish your success.$9$9$9$9",
    "@1Las Vegas [The strip]$2\n\n\nEnemy is advancing to Las Vegas.\nYour task is to bring\n"
        "the strip under control\nby striking enemy spike head.$2\n\n"
        "There are still some citizens left\nin the Strip area.\nUse caution not to\n"
        "harm the innocents\nwhen engaging the enemy.$2\n\nWe are sure you can do it.$9$9$9$9",
    "@1Alcatraz  [Military Prison]$2\n\n\nRequest of assistance\n"
        "from Alcatraz Military Prison.\nFriendly forces are acquiring\nheavy damages.$2\n\n"
        "Enemy are equipped with\nspecial diving apparatus.\nOther are on water_bikes.$2\n\n"
        "Activate immediately.$9$9$9$9",
    "@1Yosemite N.P.[underground]$2\n\n\nTheir identity has not been\nproved yet.\n"
        "But We have succeeded in finding\ntheir depot with\nour surveillance satellite.$2\n\n"
        "Your task is to destroy the enemy\ndepot completely.\nWatch out for enemy\n"
        "interception with\nheavy firearms.$2\n\nWe expect your best on\nthis mission.$9$9$9$9",
    "@2Valley of Fire [Altitude 6000 feet]$2\n\n\nThis Flying Aircraft is\nheavily armed.\n"
        "Watch out for their new AA_system.$2\n\nEnemy plans are to airborne\n"
        "all their arms to attack\nthe west coast area.\nTheir first objective\n"
        "seems to be LA.$2\n\nLaunch immediately to\npursuit and destroy.\n"
        "God bless you all.$9$9$9$9",
};

char *stage_select_code_text = "@1MISSION CODE NO.000000$9$9$9$9$9$9$9";
#define CODE_DIGITS 18

static const s32 first_credits_base = 125;
static const s32 first_plays_base = 250;

/* The mission code hides the coins and the plays since the start. Their digits alternate. */
void stage_select_mission_code_start(void)
{
    s32 count;
    s32 first_credits, first_plays;

    if (stage_number != STAGE_VALLEY_OF_FIRE) {
        count = bookkeeping.coins[0] + bookkeeping.coins[1] + bookkeeping.coins[2] + bookkeeping.coins[3];
        first_credits = stage_select_first_credits - first_credits_base;
        count -= first_credits;
        stage_select_code_text[CODE_DIGITS] = count % 10 + '0';
        count /= 10;
        stage_select_code_text[CODE_DIGITS + 2] = count % 10 + '0';
        count /= 10;
        stage_select_code_text[CODE_DIGITS + 4] = count % 10 + '0';

        first_plays = stage_select_first_plays - first_plays_base;
        count = bookkeeping.games - first_plays;
        stage_select_code_text[CODE_DIGITS + 1] = count % 10 + '0';
        count /= 10;
        stage_select_code_text[CODE_DIGITS + 3] = count % 10 + '0';
        count /= 10;
        stage_select_code_text[CODE_DIGITS + 5] = count % 10 + '0';

        text_job_create(21, 30, stage_select_code_text, 0)->wait = 320;
    }
}

void stage_select_routes_clear(void)
{
    s32 i;

    for (i = 0; i < TEST_STAGES; i++)
        stage_select_test_done[i] = 0;
    for (i = 0; i < ROUTES; i++)
        stage_select_route_done[i] = 0;
}

const Image *stage_select_lit_pictures[] = {
    picture_stage_card_los_angeles, picture_stage_card_alcatraz,
    picture_stage_card_las_vegas, picture_stage_card_yosemite,
};
const Image *stage_select_dark_pictures[] = {
    picture_stage_card_los_angeles_dark, picture_stage_card_alcatraz_dark,
    picture_stage_card_las_vegas_dark, picture_stage_card_yosemite_dark,
};
const Image *stage_select_target_pictures[] = {
    picture_stage_photo_los_angeles, picture_stage_photo_alcatraz,
    picture_stage_photo_las_vegas, picture_stage_photo_yosemite,
    picture_stage_photo_valley_of_fire,
};

void stage_select_start(void)
{
    s32 i;

    stage_select_test_list_on = 0;
    stage_select_route = ROUTE_NONE;
    stage_select_briefing_count = stage_select_briefing_page = 0;
    stage_select_trigger_free[0] = stage_select_trigger_free[1] = 0;
    stage_select_confirm_time = 30;
    stage_select_test_choice = 1;

    rom_bank_select(BANK_SCROLL);
    tile_page_clear();
    image_free_all();
    plane_set_mode(LAYER_FRONT, 0, 0, 0);
    plane_set_mode(LAYER_BACK, 0, 0, 0);

    image_select_page = image_load(picture_stage_map);
    for (i = 0; i < OPEN_ROUTES; i++) {
        image_select_panels_lit[i] = image_load(stage_select_lit_pictures[i]);
        image_select_panels_dark[i] = image_load(stage_select_dark_pictures[i]);
    }
    image_select_time_digits = image_load(picture_digits_orange_on_black);
    image_select_shoot = image_load(picture_shoot_to_select);
    image_select_level_lit = image_load(picture_stage_levels);
    image_select_level_dark = image_load(picture_stage_levels_dark);
    image_select_completed = image_load(picture_stage_completed_failed);
    image_select_map_marks = image_load(picture_stage_map_names);
    image_select_final_mission = image_load(picture_stage_card_valley_of_fire);
    if (game_country == JAPAN)
        image_select_briefing = image_load(picture_briefings_japanese);
    else
        image_select_briefing = image_load(picture_briefings_english);
    for (i = 0; i < ROUTES; i++)
        image_select_targets[i] = image_load(stage_select_target_pictures[i]);
    image_select_alert = image_load(picture_alert_destroy_target);
    letter_image_load();
    credit_images_load();

    for (i = 0; i < OPEN_ROUTES; i++) {
        if (stage_select_route_done[i] == 0)
            break;
    }
    if (i != OPEN_ROUTES) {
        sound_play_music(BGM_BRIEFING);
        sound_play(VOICE_BRIEFING);
        stage_select_time = SELECT_TIME;
    } else {
        stage_select_time = FINAL_MISSION_TIME;
    }
    fade_from_black_start(3, 0.3);
}

s32 stage_select_test_list_run(void)
{
    s32 choice;
    s32 i;

    if (stage_select_time > 0) {
        choice = -player_aim[0].x + AIM_RANGE_X;
        choice = choice * (TEST_STAGES - 1) / (s32)(2 * AIM_RANGE_X);
        if (choice < 0)
            choice = 0;
        if (choice > TEST_STAGES - 2)
            choice = TEST_STAGES - 2;

        for (i = 1; i < TEST_STAGES; i++) {
            if (!stage_select_test_done[i]) {
                text_locate(22, i * 2 + 12);
                text_printf("%c %s", choice == i - 1 ? '>' : ' ', test_stage_names[i]);
            }
        }
        stage_select_test_choice = choice + 1;
        stage_select_time--;

        for (i = 0; i < 2; i++) {
            if (fire_held[0] == 0 && stage_select_time < TRIGGER_TIME)
                stage_select_trigger_free[i] = 1;
            if (stage_select_trigger_free[i] && fire_held[0]
                && !stage_select_test_done[stage_select_test_choice])
                stage_select_time = 0;
        }
        if (stage_select_time <= 0)
            tile_page_clear();
    } else {
        text_locate(22, stage_select_test_choice * 2 + 12);
        text_printf("%s", test_stage_names[stage_select_test_choice]);
    }

    if (stage_select_time <= 0) {
        stage_select_confirm_time--;
        if (stage_select_confirm_time < 0) {
            stage_select_test_done[stage_select_test_choice] = 1;
            stage_choose_by_list(stage_select_test_choice);
            rom_bank_select(BANK_SCROLL);
            tile_page_clear();
            image_free_all();
            play_images_load();
            return stage_select_test_choice;
        }
    }
    return 0;
}

s32 stage_select_aim_models[] = { MODEL_AIM_1, MODEL_AIM_2 };
s32 stage_select_level_rows[] = { 0, 1, 2, 3 };
s32 stage_select_route_stages[] = {
    STAGE_LOS_ANGELES, STAGE_ALCATRAZ, STAGE_LAS_VEGAS, STAGE_YOSEMITE, STAGE_VALLEY_OF_FIRE,
};

void stage_select_panel_draw(s32 x, s32 y, s32 route, s32 blink, s32 done)
{
    s32 lit;

    lit = blink;
    if (done)
        lit = 0;
    image_draw(x, y, lit ? image_select_panels_lit[route] : image_select_panels_dark[route]);
    image_draw_part(x + 1, y + 33, 0, stage_select_level_rows[route] * 3, 13, 3,
                    lit ? image_select_level_lit : image_select_level_dark);
    if (done)
        image_draw_part(x + 9, y + 2, stage_is_completed(stage_select_route_stages[route]) ? 0 : 3, 0, 3, 13,
                        image_select_completed);
}

void stage_select_time_draw(s32 x, s32 y)
{
    s32 seconds, tens;

    seconds = stage_select_time / 60;
    if (seconds > 99)
        seconds = 99;
    if (seconds < 0)
        seconds = 0;

    tens = seconds / 10;
    if (tens) {
        if (tens == 1) {
            image_draw_part(x, y, 4, 0, 3, 5, image_select_time_digits);
            image_draw_part(x + 3, y, (seconds - 10) * 4, 0, 4, 5, image_select_time_digits);
        } else {
            image_draw_part(x, y, tens * 4, 0, 4, 5, image_select_time_digits);
            image_draw_part(x + 4, y, seconds % 10 * 4, 0, 4, 5, image_select_time_digits);
        }
    } else {
        image_draw_part(x + 2, y, seconds % 10 * 4, 0, 4, 5, image_select_time_digits);
    }
}

void stage_select_briefing_draw(s32 route)
{
    s32 width;

    if (route == ROUTE_ALCATRAZ)
        route = ROUTE_LAS_VEGAS;
    else if (route == ROUTE_LAS_VEGAS)
        route = ROUTE_ALCATRAZ;

    width = stage_select_briefing_count >> 2;
    if (width > 43)
        width = 43;
    image_draw_part(1, 38, 0, route * 9 + stage_select_briefing_page * 3 + 12, width, 3,
                    image_select_briefing);

    stage_select_briefing_count++;
    if (stage_select_briefing_count > 240 && stage_select_briefing_page < 2) {
        stage_select_briefing_count = 0;
        stage_select_briefing_page++;
    }
}

void stage_select_screen_draw(void)
{
    mat_push_unit();
    mat_translate(1000.0f, 1000.0f, 1000.0f);
    mat_scale(0.01f, 0.01f, 0.01f);
    model_draw(MODEL_NOTHING);
    mat_pop();
}

void stage_select_aim_draw(void)
{
    s32 i;
    s32 yaw, pitch;

    layers_init();
    SELECT_LAYER(world_layer);
    layer_set_mode(3, 0, 0, 0);
    layer_set_view(8.0f, 8.0f, 487.0f, 303.0f, 0.16929694f, -0.16929694f, 0.1308997f, -0.1308997f);
    layer_set_spotlight(0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    layer_create(10);

    SELECT_LAYER(1);
    layer_set_mode(3, 0, 0, 0);
    layer_set_view(8.0f, 8.0f, 487.0f, 303.0f, 0.33859387f, -0.33859387f, 0.2617994f, -0.2617994f);
    layer_set_spotlight(0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    stage_select_screen_draw();

    SELECT_LAYER(world_layer);
    stage_select_screen_draw();

    mat_push_unit();
    layer_set_matrix(0);
    mat_pop();
    for (i = 0; i < 2; i++) {
        if (PLAYING(i)) {
            mat_push_unit();
            yaw = -player_aim[i].y;
            if (yaw)
                mat_rotate_y(yaw);
            pitch = player_aim[i].x;
            if (pitch)
                mat_rotate_x(pitch);
            mat_translate(0.0f, 10.0f, 120.0f);
            mat_scale(0.64f, 0.8f, 0.8f);
            model_draw(stage_select_aim_models[i]);
            mat_pop();
        }
    }
}

static const s32 route_choices[ROUTES] = { 1, 4, 2, 3, 5 };
static const s32 map_mark_x[ROUTES] = { 40, 52, 24, 35, 56 };
static const s32 map_mark_y[ROUTES] = { 30, 21, 7, 10, 16 };
static const s32 target_x[ROUTES] = { 20, 20, 20, 20, 20 };
static const s32 unused_stage_select_table[5] = { 9, 13, 13, 13, 13 };

s32 stage_select_page_run(void)
{
    s32 aimed[2];
    s32 i;
    s32 n;

    for (i = 0; i < 2; i++) {
        if (PLAYING(i)) {
            n = MAX(MIN(3.0f, (player_aim[i].y + AIM_RANGE_Y) / (2 * AIM_RANGE_Y) * 4.0f), 0.0f);
            if (stage_select_route_done[n] == 0)
                aimed[i] = n;
            else
                aimed[i] = ROUTE_NONE;
        } else {
            aimed[i] = ROUTE_NONE;
        }
    }

    if (stage_select_time >= 0) {
        for (i = 0; i < OPEN_ROUTES; i++) {
            if (stage_select_route_done[i] == 0)
                break;
        }
        if (i == OPEN_ROUTES) {
            stage_select_route = i;
            if (stage_select_time < 210) {
                i = ABS(stage_select_time) % 56;
                if (i < 50) {
                    if (i == 0)
                        sound_play(SE_FINAL_MISSION);
                    image_draw_part(10, 20, 15, 0, 45, 6, image_select_final_mission);
                }
            }
            if (stage_select_time == 1)
                fade_from_black_start(3, 0.3);
        } else {
            image_draw(BACK_COLUMN, 0, image_select_page);
            stage_select_time_draw(52, 40);
            for (i = 1; i >= 0; i--) {
                if (aimed[i] >= 0) {
                    if (aimed[i] == ROUTE_ALCATRAZ)
                        image_draw_part(2, 38, 0, 6, 43, 3, image_select_briefing);
                    else if (aimed[i] == ROUTE_LAS_VEGAS)
                        image_draw_part(2, 38, 0, 3, 43, 3, image_select_briefing);
                    else
                        image_draw_part(2, 38, 0, aimed[i] * 3, 43, 3, image_select_briefing);
                }
            }

            if (stage_select_time < TRIGGER_TIME)
                stage_select_aim_draw();
            for (i = 0; i < OPEN_ROUTES; i++) {
                if (i == aimed[0] || i == aimed[1])
                    stage_select_panel_draw(i * 15 + 1, 1, i, ABS(stage_select_time) % 20 < 12,
                                            stage_select_route_done[i]);
                else
                    stage_select_panel_draw(i * 15 + 1, 1, i, 1, stage_select_route_done[i]);
            }

            for (i = 0; i < 2; i++) {
                if (PLAYING(i) && fire_held[i] == 0 && stage_select_time < TRIGGER_TIME)
                    stage_select_trigger_free[i] = 1;
            }
            if (ABS(stage_select_time) % 30 < 20)
                image_draw(BACK_COLUMN + 2, 42, image_select_shoot);
            for (i = 0; i < 2; i++) {
                if (PLAYING(i) && stage_select_trigger_free[i] != 0 && fire_held[i] != 0 && aimed[i] >= 0
                    && stage_select_route_done[aimed[i]] == 0) {
                    stage_select_route = aimed[i];
                    stage_select_time = 0;
                    sound_play(SE_STAGE_SELECT);
                }
            }
        }

        if (stage_select_time == 0) {
            s32 text;

            if (stage_select_route < 0) {
                if (aimed[0] >= 0) {
                    stage_select_route = aimed[0];
                } else if (aimed[1] >= 0) {
                    stage_select_route = aimed[1];
                } else {
                    for (i = 0; i < OPEN_ROUTES; i++) {
                        if (stage_select_route_done[i] == 0)
                            break;
                    }
                    stage_select_route = i;
                }
            }
            stage_select_confirm_time = 60;
            stage_choose_by_list(route_choices[stage_select_route]);
            fade_from_white_start(3, 0.3f);

            text = stage_select_route;
            if (text == ROUTE_ALCATRAZ)
                text = ROUTE_LAS_VEGAS;
            else if (text == ROUTE_LAS_VEGAS)
                text = ROUTE_ALCATRAZ;
            text_job_create(21, 12, stage_select_briefings[text], 0)->wait = 300;
            stage_select_mission_code_start();
        }
    } else if (stage_select_time > BRIEFING_END) {
        image_draw(BACK_COLUMN, 0, image_select_page);
        stage_select_time_draw(52, 40);
        stage_select_briefing_draw(stage_select_route);
        if (stage_select_panel_x < 2) {
            i = ABS(stage_select_time) % 56;
            if (i < 50 && stage_select_route != ROUTE_VALLEY_OF_FIRE)
                image_draw_part(16, 1, 0, 0, 45, 6, image_select_alert);
            if (stage_select_route != ROUTE_VALLEY_OF_FIRE)
                image_draw_part(16, 34, 0, 6, 45, 4, image_select_alert);
        }
        if (stage_select_time < -240)
            image_draw(target_x[stage_select_route] + BACK_COLUMN, 10,
                       image_select_targets[stage_select_route]);
        if (stage_select_time == -20)
            sound_play(stage_select_voices[stage_select_route]);

        if (stage_select_route == ROUTE_VALLEY_OF_FIRE) {
            image_draw_part(1, 1, 0, 0, 15, 37, image_select_final_mission);
            image_draw_part(16, 34, 15, 6, 45, 4, image_select_final_mission);
            i = ABS(stage_select_time) % 56;
            if (i < 50) {
                if (i == 0)
                    sound_play(SE_FINAL_MISSION);
                image_draw_part(16, 1, 15, 0, 45, 6, image_select_final_mission);
            }

            i = ABS(stage_select_time) % 20;
            n = MIN(3, ABS(stage_select_time) / 60);
            if (i < 10 && stage_select_time > -240) {
                if (i == 0)
                    sound_play(SE_ARROW_BLINK);
                image_draw_part(map_mark_x[stage_select_route] - 1 - n, map_mark_y[stage_select_route] + n,
                                15, 10, 3, 3, image_select_final_mission);
            }
        } else if (stage_select_confirm_time != 0) {
            stage_select_panel_draw(stage_select_route * 15 + 1, 1, stage_select_route,
                                    (stage_select_confirm_time & 7) < 4, 0);
            stage_select_panel_x = stage_select_route * 15 + 1;
            stage_select_confirm_time--;
        } else {
            stage_select_panel_draw(stage_select_panel_x, 1, stage_select_route, 1, 0);
            if (stage_select_panel_x > 1) {
                stage_select_panel_x--;
            } else {
                i = ABS(stage_select_time) % 20;
                if (i < 10 && stage_select_time > -240) {
                    s32 mark;

                    if (i == 0)
                        sound_play(SE_ARROW_BLINK);
                    mark = stage_select_route;
                    if (mark == ROUTE_LAS_VEGAS)
                        mark = ROUTE_ALCATRAZ;
                    else if (mark == ROUTE_ALCATRAZ)
                        mark = ROUTE_LAS_VEGAS;
                    image_draw_part(map_mark_x[mark] - 5, map_mark_y[mark], 0, mark * 4, 13, 4,
                                    image_select_map_marks);
                }
            }
        }
    } else if (stage_select_time == BRIEFING_END || texture_list_position()) {
        stage_select_route_done[stage_select_route] = 1;
        tile_page_clear();
    } else {
        rom_bank_select(BANK_SCROLL);
        image_free_all();
        play_images_load();
        return route_choices[stage_select_route];
    }
    stage_select_time--;
    return 0;
}

s32 stage_select_run(void)
{
    if (stage_select_test_list_on)
        return stage_select_test_list_run();
    return stage_select_page_run();
}
