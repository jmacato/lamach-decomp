#include "translate.h"
#include "image.h"
#include "result.h"
#include "coin.h"
#include "screen.h"
#include "stage.h"
#include "tiles.h"
#include "rom/scroll.h"
#include "vector.h"

/* The map of a layer is 128 columns wide. The left half and the right half are one screen each. */

/* The columns of a picture that are on the screen. */
#define CLIP(x, skip, width, size) \
    if (x < 0) { \
        skip = -x; \
        x = 0; \
    } else { \
        skip = 0; \
    } \
    if (x + size > SCREEN_COLUMNS) \
        width = size - x; \
    else \
        width = size - skip

#define NO_LETTER 255
#define NO_CELL 0xFFFF

typedef struct { u16 thousands, hundreds, tens, units, ten_thousands; } TimeDigits;
typedef struct { s32 first, count; } SubtitleRows;

extern TimeDigits time_places;
extern u16 unused_image_1;
extern u16 unused_image_2;
extern u16 unused_image_3;
extern u16 image_score_digits;
extern u16 image_life_plain;
extern u16 unused_image_4;
extern u16 image_score_digits_plain;
extern u16 unused_image_5;
extern u16 image_time_digits;
extern u16 image_score_labels;
extern u16 unused_image_6;
extern u16 image_time_digits_hurry;
extern u16 unused_image_7;
extern u16 unused_image_8;
extern u16 image_life;
extern u16 image_life_lost;
extern u16 image_continue;
extern u16 unused_image_9;
extern u16 image_continue_side;
extern u16 unused_image_10;
extern u16 image_continue_small;
extern u16 image_recover_text;
extern u16 image_game_over;
extern u16 image_popup_digits;
extern u16 image_stage_result;
extern u16 image_stage_result_2p;
extern u16 image_result_digits_large;
extern u16 image_result_digits_small;
extern u16 unused_image_11;
extern u16 image_title_rows;
extern u16 unused_image_12;
extern u16 unused_image_13;
extern u16 unused_image_14;
extern u16 unused_image_15;
extern u16 image_gunner_header;
extern u16 image_places;
extern u16 image_thin_digits;
extern u16 image_factors;
extern u16 image_mission_complete;
extern u16 image_mission_failed;
extern u16 image_mission_strip;
extern u16 image_try_next_stage;
extern u16 image_time_is_up;
extern u16 image_press_start;
extern u16 image_insert_coin;
extern u16 unused_image_16;
extern u16 image_credits;
extern u16 image_credit_digits;
extern u16 image_cover;
extern u16 image_extra_count;
extern u16 image_extra_digits;
extern u16 image_stage_title;
extern u16 image_stage_text;
extern u16 unused_image_17;
extern u16 unused_image_18;
extern u16 unused_image_19;
extern u16 image_score_rank;
extern u16 image_score_rank_digits;
extern u16 image_score_rank_places;
extern u16 image_ready;
extern u16 image_fire;
extern u16 unused_image_20;
extern u16 image_bonus_score_digits;
extern u16 image_bonus_digits;
extern u16 unused_image_21;
extern u16 unused_image_22;
extern u16 image_warning;
extern u16 image_noise;
extern u16 image_letters;
extern u16 image_final_result;
extern u16 image_rank_tabs;
extern u16 image_gauge;
extern u16 image_shield;
extern u16 image_copyright;
extern u16 image_subtitles;
extern u16 image_combo;
extern u16 image_combo_digits;
extern u16 image_combo_ranks;
extern u16 image_test_picture;
extern u16 image_total_rank_page;
extern u16 image_total_rank_places[];
extern u16 number_digits[8];
extern s32 bonus_popup_x;
extern s32 bonus_popup_y;
extern s32 bonus_popup_first;
extern s32 bonus_popup_time;
extern s32 bonus_popup_unused;
extern u16 bonus_popup_digits[];
extern u16 bonus_popup_factor;
extern s32 bonus_popup_direction;
extern s32 bonus_popup_negative;

void bonus_popup_draw(void);

void screen_images_reset(void)
{
    unused_image_1 = unused_image_2 = unused_image_3 = image_score_digits = image_life_plain = -1;
    unused_image_4 = image_score_digits_plain = unused_image_5 = -1;
    image_time_digits = image_score_labels = unused_image_6 = image_time_digits_hurry = -1;
    unused_image_7 = unused_image_8 = image_life = image_life_lost = -1;
    image_continue = unused_image_9 = image_continue_side = unused_image_10 = -1;
    image_continue_small = image_recover_text = image_game_over = image_popup_digits = -1;
    image_stage_result = image_stage_result_2p = image_result_digits_large = image_result_digits_small
        = unused_image_11 = -1;
    image_title_rows = unused_image_12 = unused_image_13 = unused_image_14 = unused_image_15 = -1;
    image_gunner_header = image_places = image_thin_digits = image_factors = image_mission_complete = -1;
    image_mission_failed = image_mission_strip = image_try_next_stage = image_time_is_up
        = image_press_start = -1;
    image_insert_coin = unused_image_16 = image_credits = image_credit_digits = image_cover
        = image_extra_count = -1;
    image_extra_digits = image_stage_title = image_stage_text = unused_image_17 = unused_image_18 = -1;
    unused_image_19 = image_score_rank = image_score_rank_digits = image_score_rank_places = image_ready
        = image_fire = -1;
    unused_image_20 = image_bonus_score_digits = image_bonus_digits = unused_image_21 = unused_image_22
        = image_warning = -1;
    image_noise = image_letters = image_final_result = image_rank_tabs = image_gauge = image_shield
        = image_copyright = -1;
    image_subtitles = image_combo = image_combo_digits = image_combo_ranks = image_test_picture = -1;
}

const s32 powers_of_ten[8] = {
    10000000, 1000000, 100000, 10000, 1000, 100, 10, 1,
};

s32 number_split(s32 value)
{
    s32 rest = MIN(value, 99999999);
    s32 first = 7;
    s32 i;

    for (i = 0; i < 8; i++) {
        s32 digit = rest / powers_of_ten[i];

        number_digits[i] = digit;
        rest -= digit * powers_of_ten[i];
        if (digit != 0 && first == 7)
            first = i;
    }
    if (value == 0)
        first = 6;
    return first;
}

u16 *number_digits_get(void)
{
    return number_digits;
}

void score_images_load(void)
{
    image_score_digits = image_load(picture_digits_score);
}

void factor_images_load(void)
{
    image_thin_digits = image_load(picture_digits_bonus_light_blue);
    image_factors = image_load(picture_bonus_multipliers);
}

void time_images_load(void)
{
    image_score_labels = image_load(picture_status_frame);
    image_time_digits = image_load(picture_digits_time_green);
    image_time_digits_hurry = image_load(picture_digits_time_red);
}

void life_images_load(void)
{
    image_life = image_load(picture_red_cross_on_white);
    image_life_lost = image_load(picture_shield_mask);
}

void continue_image_load(void)
{
    if (credit_image_set) {
        image_continue = image_load(picture_gun_blade2_portrait);
    } else {
        image_continue = image_load(picture_continue_countdown);
    }
}

void continue_side_image_load(void)
{
    image_continue_side = image_load(picture_continue_25x4);
}

void continue_small_image_load(void)
{
    image_continue_small = image_load(picture_continue_13x2);
}

void recover_image_load(void)
{
    image_recover_text = image_load(picture_damage_28x4);
}

void game_over_image_load(void)
{
    image_game_over = image_load(picture_game_over);
}

void stage_result_images_load(void)
{
    image_stage_result = image_load(picture_mission_total_one_player);
    image_stage_result_2p = image_load(picture_mission_total_two_players);
    image_result_digits_large = image_load(IMAGE_FILE(picture_digits_current_total_red));
    image_result_digits_small = image_load(IMAGE_FILE(picture_digits_small_current_total));
    image_gunner_header = image_load(picture_gunner_lines);
    image_places = image_load(picture_mission_ranking_places);
}

void final_result_images_load(void)
{
    image_final_result = image_load(picture_final_result);
    image_rank_tabs = image_load(picture_final_result_places);
}

void stage_end_images_load(void)
{
    image_try_next_stage = image_load(picture_try_next_stage_green_red);
    image_mission_complete = image_load(picture_mission_complete);
    image_mission_failed = image_load(picture_mission_failed);
    image_mission_strip = image_load(picture_try_next_stage);
    image_time_is_up = image_load(picture_time_is_up);
}

void letter_image_load(void)
{
    image_letters = image_load(picture_font_five_colors);
}

const Image *stage_title_pictures[] = {
    picture_stage_title_los_angeles, picture_stage_title_los_angeles,
    picture_stage_title_las_vegas, picture_stage_title_valley_of_fire,
    picture_stage_title_alcatraz, picture_stage_title_yosemite,
    picture_stage_title_valley_of_fire, picture_stage_title_los_angeles,
};

void stage_title_image_load(void)
{
    image_stage_title = image_load(stage_title_pictures[stage_number & 7]);
}

void stage_title_image_free(void)
{
}

void credit_images_load(void)
{
    image_press_start = image_load(picture_press_start_button_25x2);
    image_insert_coin = image_load(picture_coin_messages);
    image_credits = image_load(picture_credits_11x2);
    image_credit_digits = image_load(picture_digits_credits);
}

void credit_images_free(void)
{
}

void cover_image_free(void)
{
}

void cover_image_load(void)
{
    image_cover = image_load(picture_screen_black);
}

void ready_images_load(void)
{
    image_ready = image_load(picture_ready);
    image_fire = image_load(picture_fire);
}

void bonus_images_load(void)
{
    image_bonus_score_digits = image_load(picture_digits_yellow_comma_21x3);
    image_bonus_digits = image_load(picture_digits_bonus);
}

void bonus_images_free(void)
{
}

void warning_image_load(void)
{
    image_warning = image_load(picture_warning_framed);
}

void noise_image_load(void)
{
    image_noise = image_load(picture_noise);
}

void gauge_images_load(void)
{
    image_gauge = image_load(picture_shield_gauge);
    image_shield = image_load(picture_shield);
}

void copyright_image_load(void)
{
    image_copyright = image_load(picture_copyright_sega_1998);
}

void combo_images_load(void)
{
    image_combo = image_load(picture_chain_combos_rank);
    image_combo_digits = image_load(picture_digits_chain_combos);
    image_combo_ranks = image_load(picture_rank_letters_chain_combos);
}

const Image *place_pictures[] = {
    IMAGE_FILE(rank_1st_image), IMAGE_FILE(rank_2nd_image), IMAGE_FILE(rank_3rd_image), IMAGE_FILE(rank_4th_image),
    IMAGE_FILE(rank_5th_image), IMAGE_FILE(rank_6th_image), IMAGE_FILE(rank_7th_image), IMAGE_FILE(rank_8th_image),
    IMAGE_FILE(rank_9th_image), IMAGE_FILE(rank_10th_image),
};

void total_rank_images_load(void)
{
    s32 i;

    image_total_rank_page = image_load(IMAGE_FILE(total_ranking_image));
    for (i = 0; i < 10; i++)
        image_total_rank_places[i] = image_load(place_pictures[i]);
}

const Image *subtitle_pictures_japan[] = {
    picture_radio_text_japanese_los_angeles,
    picture_radio_text_japanese_los_angeles,
    picture_radio_text_japanese_las_vegas,
    picture_radio_text_japanese_valley_of_fire,
    picture_radio_text_japanese_alcatraz,
    picture_radio_text_japanese_yosemite,
    picture_radio_text_japanese_valley_of_fire,
    picture_radio_text_japanese_los_angeles,
};
const Image *subtitle_pictures_english[] = {
    picture_radio_text_english_los_angeles,
    picture_radio_text_english_los_angeles,
    picture_radio_text_english_las_vegas,
    picture_radio_text_english_valley_of_fire,
    picture_radio_text_english_alcatraz,
    picture_radio_text_english_yosemite,
    picture_radio_text_english_valley_of_fire,
    picture_radio_text_english_los_angeles,
};

void subtitle_image_load(void)
{
    if (game_country == JAPAN)
        image_subtitles = image_load(subtitle_pictures_japan[stage_number & 7]);
    else
        image_subtitles = image_load(subtitle_pictures_english[stage_number & 7]);
}

void play_images_load(void)
{
    plane_set_mode(LAYER_FRONT, 0, 1, -1);
    plane_set_mode(LAYER_BACK, 0, 1, -1);
    front_pictures = bonus_popup_covers = 0;
    score_images_load();
    time_images_load();
    life_images_load();
    continue_image_load();
    continue_side_image_load();
    continue_small_image_load();
    recover_image_load();
    stage_end_images_load();
    stage_result_images_load();
    stage_title_image_load();
    letter_image_load();
    cover_image_load();
    warning_image_load();
    noise_image_load();
    final_result_images_load();
    gauge_images_load();
    subtitle_image_load();
    combo_images_load();
    credit_images_load();
    bonus_popup_time = 0;
    image_popup_digits = image_load(picture_digits_multiply_pts_white_red);
    points_job_create(-1, 0, 0, 0, 0, 0);
    bonus_popup_unused = 0;
}

const u16 score_commas[] = {
    0, 1, 0, 0, 1, 0, 0, 0,
};

void score_draw(s32 x, s32 y, s32 value, s32 right)
{
    s32 i;
    s32 color;
    s32 first;

    if (right) {
        image_draw_part(x, y, 39, 0, 23, 3, image_score_labels);
        x += 19;
    } else {
        image_draw_part(x, y, 0, 0, 23, 3, image_score_labels);
        x += 20;
    }
    image_draw_part(x, y + 2, 21, 0, 3, 3, image_score_digits);
    i = 7;
    if (value < 0) {
        value = -value;
        color = 3;
    } else {
        color = 0;
    }
    first = number_split(MAX(value, 0));
    for (; i >= first; i--) {
        if (score_commas[i]) {
            x--;
            image_draw_part(x, y + 2, 20, color, 1, 3, image_score_digits);
        }
        x -= 2;
        image_draw_part(x, y + 2, number_digits[i] * 2, color, 2, 3, image_score_digits);
    }
    if (color)
        image_draw_part(x - 2, y + 2, 21, color, 2, 3, image_score_digits);
    bonus_popup_draw();
}

const u16 score_plain_commas[] = {
    0, 1, 0, 0, 1, 0, 0, 0,
};

void score_draw_plain(s32 x, s32 y, s32 value)
{
    s32 i;
    s32 first;

    image_draw(x + 15, y, image_score_digits_plain);
    x += 12;
    image_draw(x + 1, y + 3, image_life_plain);
    i = 7;
    first = number_split(value & 0x7FFFFFFF);
    for (; i >= first; i--) {
        if (score_plain_commas[i]) {
            image_draw_part(x, y + 2, 10, 0, 1, 3, image_score_digits);
            x--;
        }
        image_draw_part(x, y + 2, number_digits[i], 0, 1, 3, image_score_digits);
        x--;
    }
}

void time_draw(s32 x, s32 y, f32 time)
{
    s32 value;
    s32 image;
    s32 digit;

    time *= 100.0f;
    value = time;
    if (value > 1000)
        image = image_time_digits;
    else
        image = image_time_digits_hurry;

    if (value > 99999)
        value = 99999;
    digit = value / 10000;
    time_places.ten_thousands = digit;
    value %= 10000;
    digit = value / 1000;
    time_places.thousands = digit;
    value %= 1000;
    digit = value / 100;
    time_places.hundreds = digit;
    value %= 100;
    digit = value / 10;
    time_places.tens = digit;
    time_places.units = value % 10;

    image_draw_part(x, y, 23, 0, 16, 2, image_score_labels);
    digit = time_places.ten_thousands;
    if (digit) {
        if (digit == 1)
            image_draw_part(x + 1, y + 2, 3, 0, 3, 4, image);
        else
            image_draw_part(x + 1, y + 2, digit * 3, 0, 3, 4, image);
        image_draw_part(x + 4, y + 2, time_places.thousands * 3, 0, 3, 4, image);
    } else {
        digit = time_places.thousands;
        if (digit)
            image_draw_part(x + 4, y + 2, digit * 3, 0, 3, 4, image);
    }
    digit = time_places.hundreds;
    image_draw_part(x + 7, y + 2, digit * 3, 0, 3, 4, image);
    image_draw_part(x + 10, y + 2, 50, 0, 1, 1, image);
    digit = time_places.tens;
    image_draw_part(x + 10, y + 3, digit * 2 + 30, 1, 2, 3, image);
    digit = time_places.units;
    image_draw_part(x + 12, y + 3, digit * 2 + 30, 1, 2, 3, image);
    image_draw_part(x + 14, y + 2, 51, 0, 1, 1, image);
}

void lives_draw(s32 left, s32 x, s32 y, s32 count, s32 unused)
{
    s32 i;

    if (left) {
        x -= 4;
        for (i = 0; i < count; i++) {
            image_draw(x, y + 4, image_life);
            x -= 4;
        }
    } else {
        x += 2;
        for (i = 0; i < count; i++) {
            image_draw(x, y + 4, image_life);
            x += 4;
        }
    }
}

void continue_countdown_draw(s32 x, s32 y, s32 number)
{
    if (!(front_pictures & FRONT_FROM(FRONT_RESULT))) {
        image_draw_part(x, y, 0, 3, 42, 4, image_continue);
        if (number <= 9) {
            image_draw_part(x + 16, y + 6, number % 10 * 5, 7, 5, 4, image_continue);
        } else {
            image_draw_part(x + 14, y + 6, number / 10 * 5, 7, 5, 4, image_continue);
            image_draw_part(x + 19, y + 6, number % 10 * 5, 7, 5, 4, image_continue);
        }
    }
}

void continue_small_draw(s32 x, s32 y)
{
    image_draw_part(x, y, 0, 0, 25, 3, image_continue);
}

void player_over_draw(s32 x, s32 y)
{
    image_draw_part(x, y, 0, 6, 15, 2, image_insert_coin);
}

void continue_picture_draw(s32 x, s32 y)
{
    image_draw(x, y, image_continue);
}

void continue_side_draw(s32 x, s32 y)
{
    image_draw_part(x, y, 0, 0, 25, 3, image_continue);
}

void press_start_draw(s32 x, s32 y)
{
    image_draw(x, y, image_press_start);
}

void insert_coin_draw(s32 x, s32 y)
{
    image_draw_part(x + 2, y, 0, 0, 19, 2, image_insert_coin);
}

void insert_more_coins_draw(s32 x, s32 y)
{
    image_draw_part(x, y, 0, 4, 26, 2, image_insert_coin);
}

void credits_draw(s32 x, s32 y, s32 player)
{
    s32 packed;
    s32 credits, coins, coins_per_credit;

    packed = coin_slot_state(player);
    credits = packed >> 24;
    coins = (packed >> 16) & 255;
    coins_per_credit = (packed >> 8) & 255;
    if (packed >= 0) {
        x += 3;
        image_draw(x, y, image_credits);
        x += 12;
        if (credits > 9) {
            image_draw_part(x, y, credits / 10 * 2, 0, 2, 2, image_credit_digits);
            x += 2;
            image_draw_part(x, y, credits % 10 * 2, 0, 2, 2, image_credit_digits);
        } else if (credits || coins_per_credit <= 1) {
            image_draw_part(x, y, credits % 10 * 2, 0, 2, 2, image_credit_digits);
        }
        x += 2;
        if (coins_per_credit > 1) {
            if (coins > 0 || credits == 0) {
                x++;
                image_draw_part(x, y, coins * 2, 0, 2, 2, image_credit_digits);
                x += 2;
                image_draw_part(x, y, 20, 0, 1, 2, image_credit_digits);
                image_draw_part(x + 1, y, coins_per_credit * 2, 0, 2, 2, image_credit_digits);
            }
        }
    }
}

void recover_text_draw(s32 x, s32 y, s32 frame)
{
    if (!(front_pictures & COVER_ANY) && (frame & 3) < 3 && (frame & 15) < 12)
        image_draw(x, y, image_recover_text);
}

void game_over_draw(s32 x, s32 y)
{
    image_draw(x, y, image_game_over);
}

void bonus_popup_start(s32 x, s32 y, s32 value, s32 factor, s32 direction)
{
    s32 i;

    if (bonus_popup_covers & COVER_ANY)
        return;
    if (value < 0) {
        bonus_popup_negative = 1;
        value = -value;
    } else {
        bonus_popup_negative = 0;
    }
    bonus_popup_first = number_split(value);
    bonus_popup_x = -MAX(MIN(440, x - (8 - bonus_popup_first) * 8), 1);
    bonus_popup_y = -y;
    for (i = 0; i < 8; i++)
        bonus_popup_digits[i] = number_digits[i];
    bonus_popup_factor = factor;
    bonus_popup_time = 122;
    switch (direction) {
    case 1:
        bonus_popup_direction = 1;
        break;
    case 2:
        bonus_popup_direction = -1;
        break;
    default:
        bonus_popup_direction = 0;
        break;
    }
}

void bonus_popup_clear(void)
{
    bonus_popup_time = 0;
}

void bonus_popup_draw(void)
{
    s32 i;
    s32 x;
    s32 color;

    if (bonus_popup_covers & COVER_ANY)
        return;
    if (bonus_popup_time == 0)
        return;
    if (bonus_popup_time < 120) {
        plane_scroll(LAYER_BACK, (u16)bonus_popup_x, (u16)bonus_popup_y);
        i = bonus_popup_first;
        x = BACK_COLUMN;
        if (bonus_popup_negative) {
            color = 3;
            image_draw_part(x++, 0, 13, color, 1, 3, image_popup_digits);
        } else {
            color = 0;
        }
        for (; i < 8; i++)
            image_draw_part(x++, 0, bonus_popup_digits[i], color, 1, 3, image_popup_digits);
        if (bonus_popup_factor >= 10) {
            image_draw_part(x++, 0, 10, color, 1, 3, image_popup_digits);
            image_draw_part(x++, 0, bonus_popup_factor / 10, color, 1, 3, image_popup_digits);
            image_draw_part(x++, 0, bonus_popup_factor % 10, color, 1, 3, image_popup_digits);
        } else if (bonus_popup_factor > 1) {
            image_draw_part(x++, 0, 10, color, 2, 3, image_popup_digits);
            image_draw_part(x++, 0, bonus_popup_factor % 10, color, 1, 3, image_popup_digits);
        }
        image_draw_part(x, 0, 11, color, 2, 3, image_popup_digits);
        if (bonus_popup_time > 100)
            bonus_popup_y += 3;
        else if (bonus_popup_time > 70)
            bonus_popup_x += bonus_popup_direction;
    }
    bonus_popup_time--;
}

void title_row_draw(s32 x, s32 y, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++)
        image_draw(x++, y, image_title_rows);
}

const u16 number_commas[] = {
    0, 1, 0, 0, 1, 0, 0, 0,
};

void number_large_draw(s32 x, s32 y, s32 value)
{
    s32 image = image_result_digits_large;
    s32 color;
    s32 i;
    s32 first;

    if (value < 0) {
        value = -value;
        color = 0;
    } else {
        color = 2;
    }
    i = 7;
    first = number_split(value);
    x += 16;
    for (; i >= first; i--) {
        if (number_commas[i]) {
            x--;
            image_draw_part(x, y, 20, color, 1, 2, image);
        }
        x -= 2;
        image_draw_part(x, y, number_digits[i] * 2, color, 2, 2, image);
    }
    if (color == 0)
        image_draw_part(x - 2, y, 21, 0, 2, 2, image);
}

void mission_banner_draw(s32 x, s32 y, s32 completed, s32 both)
{
    s32 skip, width;

    if (x < 0) {
        skip = -x;
        x = 0;
    } else {
        skip = 0;
    }
    if (x + 55 > SCREEN_COLUMNS)
        width = x - 7;
    else
        width = 55 - skip;
    if (skip < 55) {
        if (completed)
            image_draw_part(x, y, skip, 0, width, 5, image_mission_complete);
        else
            image_draw_part(x, y, skip, 0, width, 5, image_mission_failed);
    }
}

const u16 result_commas_large[] = {
    0, 1, 0, 0, 1, 0, 0, 0,
};

void result_number_large_draw(s32 x, s32 y, s32 value, s32 sign)
{
    s32 image = image_result_digits_large;
    s32 color = 3;
    s32 i;
    s32 first;

    if (value < 0) {
        value = -value;
        color = 0;
    }
    i = 7;
    first = number_split(value);
    for (; i >= first; i--) {
        if (result_commas_large[i]) {
            x--;
            if (x >= 0 && x <= 61)
                image_draw_part(x + BACK_COLUMN, y, 33, color, 1, 3, image);
        }
        x -= 3;
        if (x >= -3 && x <= 61) {
            if (x < 0)
                image_draw_part(BACK_COLUMN, y, number_digits[i] * 3, color, x + 3, 3, image);
            else
                image_draw_part(x + BACK_COLUMN, y, number_digits[i] * 3, color, 3, 3, image);
        }
    }
    x -= 3;
    if ((sign && x <= 61) || color == 0)
        image_draw_part(x, y, 30, color, 3, 3, image);
}

const u16 result_commas_small[] = {
    0, 1, 0, 0, 1, 0, 0, 0,
};

void result_number_small_draw(s32 x, s32 y, s32 value, s32 comma)
{
    s32 image = image_result_digits_small;
    s32 base = 0;
    s32 i;
    s32 first;

    if (value < 0) {
        value = -value;
        base = 20;
    }
    i = 7;
    first = number_split(value);
    for (; i >= first; i--) {
        if (result_commas_small[i] && comma) {
            x--;
            if (x >= 0 && x <= 61)
                image_draw_part(x + BACK_COLUMN, y + 1, base / 20, 2, 1, 1, image);
        }
        x -= 2;
        if (x >= -1 && x <= 61) {
            if (x < 0)
                image_draw_part(x + 65, y, number_digits[i] * 2 + base, 1, 1, 2, image);
            else
                image_draw_part(x + BACK_COLUMN, y, number_digits[i] * 2 + base, 0, 2, 2, image);
        }
    }
    x -= 2;
    if (base == 20 && x >= 0)
        image_draw_part(x + BACK_COLUMN, y, 40, 0, 1, 2, image);
}

void current_total_large_draw(s32 x, s32 y)
{
    s32 skip, width;

    CLIP(x, skip, width, 28);
    if (skip < 28)
        image_draw_part(x + BACK_COLUMN, y, skip, 6, width, 2, image_result_digits_large);
}

void current_total_small_draw(s32 x, s32 y)
{
    s32 skip, width;

    CLIP(x, skip, width, 16);
    if (skip < 16)
        image_draw_part(x + BACK_COLUMN, y, skip, 3, width, 2, image_result_digits_small);
}

void gunner_header_draw(s32 x, s32 y, s32 gunner)
{
    s32 skip, width;

    CLIP(x, skip, width, SCREEN_COLUMNS);
    if (skip < SCREEN_COLUMNS)
        image_draw_part(x + BACK_COLUMN, y, skip, gunner * 2, width, 2, image_gunner_header);
}

void seconds_mark_draw(s32 x, s32 y)
{
    if (x < SCREEN_COLUMNS) {
        s32 width = x < 60 ? 3 : SCREEN_COLUMNS - x;

        image_draw_part(x + BACK_COLUMN, y, 5, 2, width, 1, image_result_digits_small);
    }
}

void mission_total_row_draw(s32 x, s32 y, s32 first, s32 second, s32 both)
{
    s32 left = x;
    s32 skip, width;

    CLIP(left, skip, width, SCREEN_COLUMNS);
    if (skip < SCREEN_COLUMNS) {
        if (both) {
            image_draw_part(left + BACK_COLUMN, y, skip, 12, width, 5, image_stage_result_2p);
            result_number_small_draw(x + 20, y + 2, first, 1);
            result_number_small_draw(x + 57, y + 2, second, 1);
        } else {
            image_draw_part(left + BACK_COLUMN, y, skip, 13, width, 5, image_stage_result);
            result_number_large_draw(x + 53, y + 1, first, 0);
        }
    }
}

void remaining_time_row_draw(s32 x, s32 y, s32 first, s32 second, s32 both)
{
    s32 left = x;
    s32 skip, width;

    CLIP(left, skip, width, SCREEN_COLUMNS);
    if (skip < SCREEN_COLUMNS) {
        if (both) {
            image_draw_part(left + BACK_COLUMN, y, skip, 21, width, 3, image_stage_result_2p);
            result_number_small_draw(x + 15, y, first, 0);
            seconds_mark_draw(x + 15, y + 1);
            result_number_small_draw(x + 53, y, second, 0);
            seconds_mark_draw(x + 53, y + 1);
        } else {
            image_draw_part(left + BACK_COLUMN, y, skip, 18, width, 3, image_stage_result);
            result_number_small_draw(x + 54, y, first, 0);
        }
    }
}

static __inline__ void small_row_draw(s32 x, s32 y, s32 first, s32 second, s32 both, s32 top)
{
    s32 left = x;
    s32 skip, width;

    CLIP(left, skip, width, SCREEN_COLUMNS);
    if (skip < SCREEN_COLUMNS) {
        if (both) {
            image_draw_part(left + BACK_COLUMN, y, skip, top + 3, width, 3, image_stage_result_2p);
            result_number_small_draw(x + 15, y, first, 0);
            result_number_small_draw(x + 53, y, second, 0);
        } else {
            image_draw_part(left + BACK_COLUMN, y, skip, top, width, 3, image_stage_result);
            result_number_small_draw(x + 54, y, first, 0);
        }
    }
}

void max_chain_row_draw(s32 x, s32 y, s32 first, s32 second, s32 both)
{
    small_row_draw(x, y, first, second, both, 21);
}

void damages_row_draw(s32 x, s32 y, s32 first, s32 second, s32 both)
{
    small_row_draw(x, y, first, second, both, 24);
}

void casualties_row_draw(s32 x, s32 y, s32 first, s32 second, s32 both)
{
    small_row_draw(x, y, first, second, both, 27);
}

void result_points_row_draw(s32 x, s32 y, s32 first, s32 second, s32 both)
{
    s32 left = x;
    s32 skip, width;

    CLIP(left, skip, width, SCREEN_COLUMNS);
    if (skip < SCREEN_COLUMNS) {
        if (both) {
            image_draw_part(left + BACK_COLUMN, y, skip, 34, width, 4, image_stage_result_2p);
            result_number_small_draw(x + 20, y, first, 1);
            result_number_small_draw(x + 57, y, second, 1);
        } else {
            image_draw_part(left + BACK_COLUMN, y, skip, 30, width, 5, image_stage_result);
            result_number_large_draw(x + 53, y + 1, first, 1);
        }
    }
}

void current_total_row_draw(s32 x, s32 y, s32 first, s32 second, s32 both)
{
    s32 left = x;
    s32 skip, width;

    CLIP(left, skip, width, SCREEN_COLUMNS);
    if (skip < SCREEN_COLUMNS) {
        if (both) {
            image_draw_part(left + BACK_COLUMN, y, skip, y, width, 3, image_stage_result_2p);
            current_total_small_draw(x + 23, y);
            result_number_small_draw(x + 20, y, first, 1);
            result_number_small_draw(x + 57, y, second, 1);
        } else {
            image_draw_part(left + BACK_COLUMN, y, skip, y, width, 3, image_stage_result);
            current_total_large_draw(x + 3, y);
            result_number_large_draw(x + 57, y, first, 0);
        }
    }
}

void result_page_strip_draw(s32 x, s32 y, s32 height, s32 both)
{
    s32 skip, width;

    CLIP(x, skip, width, SCREEN_COLUMNS);
    if (skip < SCREEN_COLUMNS)
        image_draw_part(x + BACK_COLUMN, y, skip, y, width, height,
                        both ? image_stage_result_2p : image_stage_result);
}

const u16 place_image_x[] = {
    0, 14, 28, 42, 0, 14, 28, 42, 0, 14,
};
const u16 place_image_y[] = {
    0, 0, 0, 0, 7, 7, 7, 7, 14, 14,
};
const u16 place_image_width[] = {
    14, 14, 14, 14, 14, 14, 14, 14, 14, 16,
};

void stage_result_draw(StageResult *first, StageResult *second, s32 time, s32 unused, s32 gunners)
{
    StageResult *result = gunners == GUNNER_1 ? first : second;
    s32 row = gunners - 1;
    s32 x = time * 2;
    s32 left = MIN(x, SCREEN_COLUMNS);
    s32 right = SCREEN_COLUMNS - left;

    if (gunners < BOTH_GUNNERS) {
        result_page_strip_draw(102 - MIN(x, 102), 0, 2, 0);
        result_page_strip_draw(left - SCREEN_COLUMNS, 2, 5, 0);
        mission_banner_draw(left - 59, 2, result->completed, 0);
        result_page_strip_draw(98 - MIN(x, 98), 7, 2, 0);
        result_page_strip_draw(80 - MIN(x, 80), 9, 1, 0);
        gunner_header_draw(108 - MIN(x, 108), 10, row);
        result_page_strip_draw(MIN(x, 94) - 94, 12, 1, 0);
        mission_total_row_draw(right, 13, result->score, 0, 0);
        remaining_time_row_draw(MIN(x, 70) - 70, 18, result->seconds, 0, 0);
        max_chain_row_draw(114 - MIN(x, 114), 21, result->max_chain, 0, 0);
        damages_row_draw(MIN(x, 88) - 88, 24, result->damages, 0, 0);
        casualties_row_draw(MIN(x, 104) - 104, 27, result->casualties, 0, 0);
        result_points_row_draw(96 - MIN(x, 96), 30, result->points, 0, 0);
        result_page_strip_draw(89 - MIN(x, 89), 35, 1, 0);
        current_total_row_draw(MIN(x, 86) - 86, 36, result->total - result->points, 0, 0);
        result_page_strip_draw(103 - MIN(x, 103), 39, 1, 0);
        result_page_strip_draw(MIN(x, 78) - 78, 40, 2, 0);
        result_page_strip_draw(108 - MIN(x, 108), 42, 2, 0);
        result_page_strip_draw(MIN(x, 90) - 90, 44, 3, 0);
        result_page_strip_draw(82 - MIN(x, 82), 47, 1, 0);
        if (time > 16384) {
            image_draw_part(0, 18, 0, 21, SCREEN_COLUMNS, 16, image_places);
            if (time % 40 < 32)
                image_draw_part(45, 22, place_image_x[result->rank], place_image_y[result->rank],
                                place_image_width[result->rank], 7, image_places);
        }
    } else {
        result_page_strip_draw(102 - MIN(x, 102), 0, 2, 1);
        result_page_strip_draw(left - SCREEN_COLUMNS, 2, 5, 1);
        mission_banner_draw(left - 59, 2, first->completed, 1);
        result_page_strip_draw(MIN(x, 102) - 102, 7, 2, 1);
        result_page_strip_draw(86 - MIN(x, 86), 9, 1, 1);
        result_page_strip_draw(MIN(x, 92) - 92, 10, 2, 1);
        mission_total_row_draw(right, 12, first->score, second->score, 1);
        result_page_strip_draw(MIN(x, 110) - 110, 17, 4, 1);
        remaining_time_row_draw(MIN(x, 70) - 70, 21, first->seconds, second->seconds, 1);
        max_chain_row_draw(78 - MIN(x, 78), 24, first->max_chain, second->max_chain, 1);
        damages_row_draw(MIN(x, 92) - 92, 27, first->damages, second->damages, 1);
        casualties_row_draw(MIN(x, 101) - 101, 30, first->casualties, second->casualties, 1);
        result_page_strip_draw(114 - MIN(x, 114), 33, 1, 1);
        result_points_row_draw(96 - MIN(x, 96), 34, first->points, second->points, 1);
        result_page_strip_draw(MIN(x, 110) - 110, 38, 1, 1);
        current_total_row_draw(MIN(x, 86) - 86, 39, first->total - first->points,
                               second->total - second->points, 1);
        result_page_strip_draw(93 - MIN(x, 93), 41, 1, 1);
        result_page_strip_draw(108 - MIN(x, 108), 42, 2, 1);
        result_page_strip_draw(MIN(x, 95) - 95, 44, 4, 1);
    }
}

void final_result_page_draw(s32 x, s32 y, s32 both)
{
    s32 skip, width;

    CLIP(x, skip, width, SCREEN_COLUMNS);
    if (skip < SCREEN_COLUMNS) {
        image_draw_part(x + BACK_COLUMN, y, skip, both ? 48 : 0, width, 48, image_final_result);
        if (both) {
            image_draw_part(x + BACK_COLUMN, y + 17, skip, 69, width, 3, image_final_result);
            image_draw_part(x + BACK_COLUMN, y + 21, skip, 65, width, 3, image_final_result);
        } else {
            image_draw_part(x + BACK_COLUMN, y + 18, skip, 23, width, 3, image_final_result);
            image_draw_part(x + BACK_COLUMN, y + 23, skip, 18, width, 3, image_final_result);
        }
    }
}

void points_mark_draw(s32 x, s32 y)
{
    if (x < SCREEN_COLUMNS) {
        s32 width = x < 60 ? 3 : SCREEN_COLUMNS - x;

        image_draw_part(x + BACK_COLUMN, y, 2, 2, width, 1, image_result_digits_small);
    }
}

void completed_mark_draw(s32 x, s32 y, s32 completed)
{
    if (x < SCREEN_COLUMNS) {
        s32 width = x < 53 ? 10 : SCREEN_COLUMNS - x;

        image_draw_part(x + BACK_COLUMN, y, 20, completed ? 0 : 2, width, 2, image_rank_tabs);
    }
}

const s32 rank_tab_x[] = {
    0, 4, 8, 12, 16, 0, 4, 8, 12, 16,
};
const s32 rank_tab_y[] = {
    0, 0, 0, 0, 0, 2, 2, 2, 2, 2,
};

void rank_tab_draw(s32 x, s32 y, s32 rank)
{
    if (rank <= 10) {
        if (x < SCREEN_COLUMNS) {
            s32 width = x < 59 ? 4 : SCREEN_COLUMNS - x;

            image_draw_part(x + BACK_COLUMN, y, rank_tab_x[rank], rank_tab_y[rank], width, 2,
                            image_rank_tabs);
        }
    }
}

void final_result_draw(FinalResult *first, FinalResult *second, s32 time, s32 unused, s32 gunners)
{
    s32 x;

    if (gunners < BOTH_GUNNERS) {
        FinalResult *result = gunners == GUNNER_1 ? first : second;
        s32 row = gunners - 1;

        x = SCREEN_COLUMNS - MIN(time, SCREEN_COLUMNS);
        final_result_page_draw(x, 0, 0);
        gunner_header_draw(x, 7, row);
        result_number_small_draw(x + 54, 14, result->los_angeles, 1);
        completed_mark_draw(x + 26, 14, stage_is_completed(STAGE_LOS_ANGELES));
        rank_tab_draw(x + 55, 12, result->ranks[0]);
        points_mark_draw(x + 54, 15);
        result_number_small_draw(x + 54, 19, result->alcatraz, 1);
        completed_mark_draw(x + 26, 19, stage_is_completed(STAGE_ALCATRAZ));
        rank_tab_draw(x + 55, 17, result->ranks[2]);
        points_mark_draw(x + 54, 20);
        result_number_small_draw(x + 54, 24, result->las_vegas, 1);
        completed_mark_draw(x + 26, 24, stage_is_completed(STAGE_LAS_VEGAS));
        rank_tab_draw(x + 55, 22, result->ranks[1]);
        points_mark_draw(x + 54, 25);
        result_number_small_draw(x + 54, 29, result->yosemite, 1);
        completed_mark_draw(x + 26, 29, stage_is_completed(STAGE_YOSEMITE));
        rank_tab_draw(x + 55, 27, result->ranks[3]);
        points_mark_draw(x + 54, 30);
        result_number_small_draw(x + 54, 34, result->valley_of_fire, 1);
        completed_mark_draw(x + 26, 34, stage_is_completed(STAGE_VALLEY_OF_FIRE));
        rank_tab_draw(x + 55, 32, result->ranks[4]);
        points_mark_draw(x + 54, 35);
        result_number_small_draw(x + 54, 40, result->total, 1);
        points_mark_draw(x + 54, 41);
    } else {
        x = SCREEN_COLUMNS - MIN(time, SCREEN_COLUMNS);
        final_result_page_draw(SCREEN_COLUMNS - MIN(time, SCREEN_COLUMNS), 0, 1);
        result_number_small_draw(x + 20, 14, first->los_angeles, 1);
        result_number_small_draw(x + 57, 14, second->los_angeles, 1);
        result_number_small_draw(x + 20, 18, first->alcatraz, 1);
        result_number_small_draw(x + 57, 18, second->alcatraz, 1);
        result_number_small_draw(x + 20, 22, first->las_vegas, 1);
        result_number_small_draw(x + 57, 22, second->las_vegas, 1);
        result_number_small_draw(x + 20, 26, first->yosemite, 1);
        result_number_small_draw(x + 57, 26, second->yosemite, 1);
        result_number_small_draw(x + 20, 30, first->valley_of_fire, 1);
        result_number_small_draw(x + 57, 30, second->valley_of_fire, 1);
        result_number_small_draw(x + 20, 38, first->total, 1);
        result_number_small_draw(x + 57, 38, second->total, 1);
    }
}

void points_line_draw(s32 x, s32 y, s32 value, s32 factor, u16 *digits)
{
    s32 i = number_split(value);

    if (factor > 0) {
        if (factor <= 8) {
            for (; i < 8; i++)
                image_draw_part(x + (i - 3), y, digits[i], 0, 1, 2, image_thin_digits);
            image_draw_part(x + (i - 3), y, 0, factor * 2, 4, 2, image_factors);
            image_draw_part(x + i, y, 0, 40, 4, 2, image_factors);
        } else {
            for (; i < 8; i++)
                image_draw_part(x + (i - 4), y, digits[i], 0, 1, 2, image_thin_digits);
            image_draw_part(x + (i - 4), y, 0, factor * 2, 4, 2, image_factors);
            image_draw_part(x + i, y, 0, 40, 4, 2, image_factors);
        }
    } else {
        for (; i < 8; i++)
            image_draw_part(x + i, y, digits[i], 0, 1, 2, image_thin_digits);
        image_draw_part(x + i, y, 0, 40, 4, 2, image_factors);
    }
}

void mission_complete_draw(s32 x, s32 y)
{
    image_draw(x, y, image_mission_complete);
}

void mission_failed_draw(s32 x, s32 y)
{
    image_draw(x, y, image_mission_failed);
}

void try_next_stage_draw(s32 x, s32 y)
{
    image_draw_part(x, y, 0, 0, 41, 4, image_try_next_stage);
}

void time_is_up_draw(s32 x, s32 y)
{
    image_draw(x, y, image_time_is_up);
}

void stage_title_draw(s32 x, s32 y)
{
    image_draw(x, y, image_stage_title);
}

const u16 unused_layout_1[] = {
    20, 20, 20, 20, 20, 20, 20, 20, 20, 20,
};
const u16 unused_layout_2[] = {
    0, 4, 8, 12, 16,
};
const u16 stage_text_x[] = {
    0, 2, 3, 5, 6, 8, 10, 12, NO_CELL,
};
const u16 stage_text_width[] = {
    2, 1, 2, 1, 2, 2, 2, 2, NO_CELL,
};
const u16 stage_text_name_x[][16] = {
    { 0, 2, 3, 5, 7, 9, 13, 15, 17, 19, 21, NO_CELL, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
    { 0, 2, 3, 5, 7, 9, 13, 15, 17, 19, 21, 23, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
    { 0, 2, 3, 5, 7, 9, 13, 15, 17, 19, 21, NO_CELL, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
    { 0, 2, 3, 5, 7, 9, 13, 15, 17, 19, 21, 23, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
    { 0, 2, 3, 5, 7, 9, 13, 15, 17, 19, 21, 23, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
    { 0, 2, 3, 5, 7, 9, 13, 15, 17, 19, 21, 23, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
};
const u16 stage_text_name_width[][16] = {
    { 2, 1, 2, 2, 2, 4, 2, 2, 2, 2, 2, NO_CELL, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
    { 2, 1, 2, 2, 2, 4, 2, 2, 2, 2, 2, 2, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
    { 2, 1, 2, 2, 2, 4, 2, 2, 2, 2, 2, NO_CELL, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
    { 2, 1, 2, 2, 2, 4, 2, 2, 2, 2, 2, 2, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
    { 2, 1, 2, 2, 2, 4, 2, 2, 2, 2, 2, 2, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
    { 2, 1, 2, 2, 2, 4, 2, 2, 2, 2, 2, 2, NO_CELL, NO_CELL, NO_CELL, NO_CELL },
};
const u16 stage_text_name_top[] = {
    3, 9, 6, 12, 15, 18,
};

void stage_text_draw(s32 x, s32 y, s32 stage, s32 count)
{
    s32 i;
    s32 drawn = 0;
    s32 row = y;

    for (i = 0; stage_text_x[i] != NO_CELL && drawn < count; drawn++, i++)
        image_draw_part(stage_text_x[i] + x, row,
                        stage_text_x[i], 0, stage_text_width[i], 3, image_stage_text);
    row += 4;
    for (i = 0; stage_text_name_x[stage][i] != NO_CELL && drawn < count; drawn++, i++)
        image_draw_part(stage_text_name_x[stage][i] + x, row,
                        stage_text_name_x[stage][i], stage_text_name_top[stage],
                        stage_text_name_width[stage][i], 3, image_stage_text);
}

const u8 letter_cells[] = {
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 26, 255, 44, 255, 255,
    255, 255, 255, 255, 255, 255, 39, 41, 38, 255, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 40, 255,
    255, 255, 255, 27, 255, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
    20, 21, 22, 23, 24, 25, 42, 255, 43, 255, 255, 255, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
    13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 255, 255, 255, 255, 255,
};

void letter_image_draw(s32 x, s32 y, s32 letter, s32 row)
{
    s32 column;

    if (row > 4 || letter > 127)
        return;
    column = letter_cells[letter & 127];
    if (column != NO_LETTER)
        image_draw_part(x, y, column, row, 1, 1, image_letters);
}

void cover_draw(s32 right)
{
    if (right)
        image_draw(BACK_COLUMN, 0, image_cover);
    else
        image_draw(0, 0, image_cover);
}

void cover_draw_end(void)
{
}

void extra_count_draw(s32 x, s32 y, u16 number)
{
    image_draw(x, y, image_extra_count);
    image_draw_part(x + 13, y, number / 10 * 3, 0, 3, 4, image_extra_digits);
    image_draw_part(x + 16, y, number % 10 * 3, 0, 3, 4, image_extra_digits);
}

void extra_count_draw_end(void)
{
}

void score_rank_draw(s32 x, s32 y, s32 value, s32 unused, s32 rank)
{
    s32 i;
    s32 first;
    s32 left;

    if (front_pictures & FRONT_FROM(FRONT_WARNING))
        return;
    rank = MIN(rank, 5);
    image_draw_part(x, y + 1, 0, 0, 17, 2, image_score_rank);
    image_draw_part(x, y + 4, 0, 2, 6, 2, image_score_rank);
    image_draw_part(x + 17, y, rank * 3, 0, 3, 3, image_score_rank_digits);
    image_draw_part(x + 20, y + 1, rank * 3, 3, 3, 2, image_score_rank_digits);
    i = 2;
    first = number_split(value);
    left = x + 6;
    for (; i < 8; i++) {
        if (i >= first)
            image_draw_part(left, y + 3, number_digits[i] * 2, 0, 2, 3, image_score_rank_places);
        left += 2;
    }
    image_draw_part(left, y + 3, 20, 0, 4, 3, image_score_rank_places);
}

void ready_draw(s32 x, s32 y)
{
    image_draw(x, y, image_ready);
}

void fire_draw(s32 x, s32 y)
{
    image_draw(x, y, image_fire);
}

const u16 bonus_commas[] = {
    0, 1, 0, 0, 1, 0, 0, 0,
};

void bonus_total_draw(s32 x, s32 y, s32 total, s32 factor, s32 score)
{
    s32 i;
    s32 left;
    s32 first;

    image_draw_part(x + 3, y, 0, 0, 5, 2, image_bonus_digits);
    i = 7;
    first = number_split(total);
    left = x + 16;
    for (; i >= first; i--) {
        if (bonus_commas[i]) {
            left--;
            image_draw_part(left, y, 16, 0, 1, 2, image_bonus_digits);
        }
        left--;
        image_draw_part(left, y, number_digits[i] + 5, 0, 1, 2, image_bonus_digits);
    }
    image_draw_part(x + 16, y, 15, 0, 1, 2, image_bonus_digits);
    if (factor < 10) {
        image_draw_part(x + 17, y, factor + 5, 0, 1, 2, image_bonus_digits);
    } else {
        image_draw_part(x + 17, y, factor / 10 + 5, 0, 1, 2, image_bonus_digits);
        image_draw_part(x + 18, y, factor % 10 + 5, 0, 1, 2, image_bonus_digits);
    }
    y += 3;
    i = 7;
    first = number_split(score);
    left = x + 16;
    for (; i >= first; i--) {
        if (bonus_commas[i]) {
            left--;
            image_draw_part(left, y, 20, 0, 1, 3, image_bonus_score_digits);
        }
        left -= 2;
        image_draw_part(left, y, number_digits[i] * 2, 0, 2, 3, image_bonus_score_digits);
    }
}

void extra_count_side_draw(s32 x, s32 y, s32 number)
{
    image_draw_part(x, y, 0, 0, 30, 4, image_extra_count);
    image_draw_part(x + 25, y, number / 10 * 2, 0, 2, 4, image_extra_digits);
    image_draw_part(x + 27, y, number % 10 * 2, 0, 2, 4, image_extra_digits);
}

void warning_draw(s32 x, s32 y, s32 time)
{
    if (front_pictures & FRONT_FROM(FRONT_CONTINUE))
        return;
    time = MIN(time, 21);
    image_draw_part(x + (21 - time), y, 21 - time, 0, time * 2, 6, image_warning);
}

void noise_draw(s32 x, s32 y, s32 frame)
{
    image_draw_part(x, y, frame * 4, 0, 4, 4, image_noise);
}

void life_gauge_draw(s32 x, s32 y, s32 width, s32 limit, s32 value)
{
    f32 ratio;
    s32 length;
    s32 part;
    s32 full;
    s32 i;

    if (front_pictures & FRONT_FROM(FRONT_CONTINUE))
        return;
    if (value < 0)
        value = 0;
    else if (value > limit)
        value = limit;
    ratio = (f32)value / (f32)limit;
    length = (f32)width * 8.0f * ratio;
    part = length % 8;
    full = length / 8;
    image_draw_part(x++, y, 0, 0, 1, 2, image_gauge);
    for (i = 0; i < full; i++)
        image_draw_part(x++, y, 1, 0, 1, 2, image_gauge);
    if (part) {
        image_draw_part(x++, y, 8 - part, 0, 1, 2, image_gauge);
        i++;
    }
    for (; i < width; i++)
        image_draw_part(x++, y, 9, 0, 1, 2, image_gauge);
    image_draw_part(x, y, 10, 0, 1, 2, image_gauge);
}

SubtitleRows subtitle_rows_la_japan[15] = {
    { 0, 2 },
    { 2, 2 },
    { 4, 2 },
    { 6, 1 },
    { 7, 1 },
    { 8, 1 },
    { 9, 2 },
    { 11, 1 },
    { 12, 2 },
    { 14, 1 },
    { 15, 1 },
    { 16, 2 },
    { 18, 2 },
    { 20, 1 },
    { 21, 2 },
};
SubtitleRows subtitle_rows_la_english[14] = {
    { 0, 2 },
    { 2, 2 },
    { 4, 2 },
    { 6, 1 },
    { 7, 1 },
    { 8, 1 },
    { 9, 2 },
    { 11, 1 },
    { 12, 2 },
    { 14, 1 },
    { 15, 1 },
    { 16, 2 },
    { 18, 1 },
    { 19, 2 },
};
SubtitleRows subtitle_rows_vegas_japan[4] = {
    { 0, 2 },
    { 2, 2 },
    { 4, 2 },
    { 6, 2 },
};
SubtitleRows subtitle_rows_vegas_english[4] = {
    { 0, 2 },
    { 2, 2 },
    { 4, 2 },
    { 6, 2 },
};
SubtitleRows subtitle_rows_alcatraz_japan[7] = {
    { 0, 2 },
    { 2, 2 },
    { 4, 2 },
    { 6, 2 },
    { 8, 1 },
    { 9, 1 },
    { 10, 2 },
};
SubtitleRows subtitle_rows_alcatraz_english[6] = {
    { 0, 2 },
    { 2, 2 },
    { 4, 2 },
    { 6, 1 },
    { 7, 1 },
    { 8, 2 },
};
SubtitleRows subtitle_rows_yosemite_japan[8] = {
    { 0, 1 },
    { 1, 1 },
    { 2, 2 },
    { 4, 1 },
    { 5, 1 },
    { 6, 2 },
    { 8, 1 },
    { 9, 2 },
};
SubtitleRows subtitle_rows_yosemite_english[8] = {
    { 0, 1 },
    { 1, 1 },
    { 2, 2 },
    { 4, 1 },
    { 5, 1 },
    { 6, 2 },
    { 8, 1 },
    { 9, 2 },
};
SubtitleRows subtitle_rows_valley_japan[6] = {
    { 0, 2 },
    { 2, 1 },
    { 3, 2 },
    { 5, 2 },
    { 7, 2 },
    { 8, 1 },
};
SubtitleRows subtitle_rows_valley_english[6] = {
    { 0, 2 },
    { 2, 1 },
    { 3, 1 },
    { 4, 2 },
    { 6, 2 },
    { 8, 1 },
};
SubtitleRows *subtitle_rows_japan[] = {
    subtitle_rows_la_japan,
    subtitle_rows_la_japan,
    subtitle_rows_vegas_japan,
    subtitle_rows_valley_japan,
    subtitle_rows_alcatraz_japan,
    subtitle_rows_yosemite_japan,
    subtitle_rows_valley_japan,
    subtitle_rows_la_japan,
};
SubtitleRows *subtitle_rows_english[] = {
    subtitle_rows_la_english,
    subtitle_rows_la_english,
    subtitle_rows_vegas_english,
    subtitle_rows_valley_english,
    subtitle_rows_alcatraz_english,
    subtitle_rows_yosemite_english,
    subtitle_rows_valley_english,
    subtitle_rows_la_english,
};

void subtitle_draw(s32 x, s32 y, s32 unused, s32 n, s32 time)
{
    if (game_country == JAPAN)
        image_draw_part(x, y, 0, subtitle_rows_japan[stage_number][n].first * 3,
                        56, subtitle_rows_japan[stage_number][n].count * 3, image_subtitles);
    else
        image_draw_part(x, y, 0, subtitle_rows_english[stage_number][n].first * 3,
                        56, subtitle_rows_english[stage_number][n].count * 3, image_subtitles);
}

void combo_draw(s32 x, s32 y, s32 number, s32 row)
{
    if (front_pictures & FRONT_RESULT)
        return;
    image_draw(x, y, image_combo);
    number = MIN(number, 99);
    if (number / 10)
        image_draw_part(x + 20, y, number / 10 * 2, 0, 2, 2, image_combo_digits);
    image_draw_part(x + 22, y, number % 10 * 2, 0, 2, 2, image_combo_digits);
    image_draw_part(x + 15, y + 2, row * 3, 0, 3, 2, image_combo_ranks);
}

const Image *const test_picture_table[] = {
    picture_status_frame, 0,
};

s32 test_picture_load(s32 n)
{
    if (test_picture_table[n] == 0)
        return 0;
    rom_bank_select(BANK_SCROLL);
    image_free_all();
    screen_images_reset();
    image_test_picture = image_load(test_picture_table[n]);
    return 1;
}

void test_picture_draw(s32 x, s32 y)
{
    image_draw(x, y, image_test_picture);
}

void total_rank_draw(s32 n)
{
    image_draw(BACK_COLUMN, 0, image_total_rank_page);
    if (n < 10)
        image_draw(12, 16, image_total_rank_places[n]);
}
