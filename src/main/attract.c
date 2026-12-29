#include "translate.h"
#include "enemy.h"
#include "camera.h"
#include "boss.h"
#include "task.h"
#include "message.h"
#include "settings.h"
#include "game.h"
#include "path.h"
#include "image.h"
#include "coin.h"
#include "effect.h"
#include "ground.h"
#include "layer.h"
#include "movie.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"
#include "tiles.h"
#include "rom/culling.h"
#include "rom/scroll.h"

typedef struct {
    s32 stage;
    void (*update)(void);
} Demo;

enum { SCENE_FIRST_LOADING };

/* Rows of the image with the texts about coins. */
enum { ROW_INSERT_COIN = 0, ROW_FREE_PLAY = 2, ROW_MORE_COINS = 4 };

/* Value of attract_test that shows the test image. */
#define TEST_CODE 17767

/* Frames of the scenes. */
#define FLIGHT_FRAMES 3600
#define DEMO_FRAMES 3600
#define RANKING_FRAMES 780
#define TITLE_FRAMES 600
#define LOADING_FRAMES 240
#define NOTICE_FRAMES 180
#define COIN_TITLE_FRAMES 1800

/* The title changes to the notice at this frame. */
#define NOTICE_START 480

#define TEXT_ROW 37
#define TITLE_TEXT_ROW 34
#define CREDIT_ROW 43

extern s32 attract_title_time;
extern s32 attract_path;
extern s32 attract_path_frame;
extern s32 attract_motion;
extern s32 attract_demo;
extern u16 attract_frame;
extern u16 attract_scene;
extern u16 attract_test;
extern u16 attract_test_page;
extern u16 title_image;
extern u16 test_image;
extern u16 credit_image;
extern u16 credit_digits_image;
extern u16 attract_unused_image1;
extern u16 coin_text_image;
extern u16 start_text_image;
extern u16 start_text_small_image;
extern u16 price_image;
extern u16 attract_unused_image2;
extern u16 attract_unused_image3;
extern u16 attract_unused_image4;
extern u16 corner_image;
extern u16 loading_image;
extern u16 notice_image;
extern u16 australia_image;
extern s32 attract_city_time;
extern s32 attract_load_wait;
extern s32 attract_load_stage;

extern void letters_set_size();
extern void letters_draw_on_sphere();
extern void line_draw();
extern void la_scenery_init(f32 *, s32 *);

void attract_vec_add(Vec *a, Vec *b, Vec *out)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

void attract_vec_difference(Vec *a, Vec *b, Vec *out)
{
    out->x = b->x - a->x;
    out->y = b->y - a->y;
    out->z = b->z - a->z;
}

void attract_next(void)
{
    image_free_all();
    stage_end_flags |= STAGE_FINISHED;
    attract_scene++;
}

void attract_credit_draw(s32 slot, s32 x, s32 y)
{
    s32 credit = coin_slot_state(slot);
    s32 whole = credit >> 24;
    s32 part = credit >> 16 & 0xFF;
    s32 coins = credit >> 8 & 0xFF;

    if (credit < 0) {
        image_draw_part(x + 5, y - 2, 0, ROW_FREE_PLAY, 14, 2, coin_text_image);
        return;
    }
    x += 6;
    image_draw(x, y, credit_image);
    x += 12;
    if (whole > 9) {
        image_draw_part(x, y, whole / 10 * 2, 0, 2, 2, credit_digits_image);
        x += 2;
        image_draw_part(x, y, whole % 10 * 2, 0, 2, 2, credit_digits_image);
    } else if (whole != 0 || coins <= 1) {
        image_draw_part(x, y, whole % 10 * 2, 0, 2, 2, credit_digits_image);
    }
    x += 2;
    if (coins > 1 && (part > 0 || whole == 0)) {
        x += 1;
        image_draw_part(x, y, part * 2, 0, 2, 2, credit_digits_image);
        x += 2;
        image_draw_part(x, y, 20, 0, 1, 2, credit_digits_image);
        x += 1;
        image_draw_part(x, y, coins * 2, 0, 2, 2, credit_digits_image);
    }
}

void attract_price_draw(void)
{
    s32 price;

    if (coin_slot_state(0) >= 0) {
        price = coin_start_cost(1);
        if (price > 1) {
            image_draw_part(21, 40, price * 2, 0, 2, 2, credit_digits_image);
            image_draw(23, 40, price_image);
        }
    }
}

s32 attract_can_start(s32 player)
{
    s32 credit = coin_slot_state(player);
    u32 whole;

    if (credit < 0)
        whole = FREE_PLAY_CREDITS;
    else
        whole = credit >> 24;
    return whole >= coin_start_cost(1);
}

s32 attract_coin_part(s32 player)
{
    s32 credit = coin_slot_state(player);
    s32 part = credit >> 16 & 0xFF;

    if (credit < 0)
        credit = FREE_PLAY_CREDITS;
    else
        credit >>= 24;
    if (credit > 0) {
        if ((u32)credit < coin_start_cost(1))
            part |= 1;
    }
    return part;
}

s32 attract_coins_per_credit(s32 player)
{
    return coin_slot_state(player) >> 8 & 0xFF;
}

const u16 attract_start_blink[8] = { 1, 1, 1, 1, 0, 1, 0, 1 };
const u16 attract_coin_blink[8] = { 1, 1, 1, 1, 1, 1, 0, 0 };
const u16 attract_credit_x[2] = { 6, 37 };
const u16 attract_part_credit_x[2] = { 1, 32 };
const u16 attract_start_x[2] = { 3, 34 };
const u16 attract_more_coins_x[2] = { 2, 33 };
const u16 attract_insert_coin_x[2] = { 7, 38 };

void attract_start_text_draw(s32 y)
{
    s32 i;

    if (coins_shared == 0) {
        attract_coins_per_credit(0);
        attract_credit_draw(0, 18, CREDIT_ROW);
        if (attract_can_start(0)) {
            if (attract_start_blink[attract_frame >> 3 & 7])
                image_draw(14, y, start_text_image);
        } else if (attract_coin_part(0)) {
            if (attract_coin_blink[attract_frame >> 3 & 7])
                image_draw_part(19, y, 0, ROW_MORE_COINS, 26, 2, coin_text_image);
        } else {
            if (attract_coin_blink[attract_frame >> 3 & 7])
                image_draw_part(22, y, 0, ROW_INSERT_COIN, 19, 2, coin_text_image);
        }
    } else {
        for (i = 0; i < 2; i++) {
            if (attract_coins_per_credit(i) == 1)
                attract_credit_draw(i, attract_credit_x[i], CREDIT_ROW);
            else
                attract_credit_draw(i, attract_part_credit_x[i], CREDIT_ROW);
            if (attract_can_start(i)) {
                if (attract_start_blink[attract_frame >> 3 & 7])
                    image_draw(attract_start_x[i], y, start_text_small_image);
            } else if (attract_coin_part(i)) {
                if (attract_coin_blink[attract_frame >> 3 & 7])
                    image_draw_part(attract_more_coins_x[i], y, 0, ROW_MORE_COINS, 26, 2, coin_text_image);
            } else {
                if (attract_coin_blink[attract_frame >> 3 & 7])
                    image_draw_part(attract_insert_coin_x[i], y, 0, ROW_INSERT_COIN, 19, 2, coin_text_image);
            }
        }
    }
}

void attract_images_load(void)
{
    rom_bank_select(BANK_SCROLL);
    attract_frame = 0;
    image_free_all();
    screen_images_reset();
    start_text_image = image_load(picture_press_start_button_34x2);
    credit_digits_image = image_load(picture_digits_credits);
    price_image = image_load(picture_credits_to_start);
    credit_image = image_load(picture_credits_11x2);
    start_text_small_image = image_load(picture_press_start_button_25x2);
    coin_text_image = image_load(picture_coin_messages_title);
    attract_unused_image3 = attract_unused_image4 = attract_unused_image2 = attract_unused_image1 = -1;
    corner_image = image_load(picture_copyright_sega_1998);
}

void attract_flight_init(void)
{
    attract_images_load();
    attract_path_frame = 0;
    camera_start();
    camera.mode = CAMERA_PATH;
    stage_load(1);
    vehicle_create(VEHICLE_LA_GROUND, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    vehicle_create(VEHICLE_LA_SCENERY, 0.0f, 0.0f, 0.0f, 0, 0, 0);
}

void attract_flight_run(void)
{
    Vec eye, target, unused;
    f32 roll, view;

    path_read_view(la_path_1, attract_path_frame, 1.0f, &eye, &target, &roll, &view);

    camera.position.x = eye.x;
    camera.position.y = eye.y;
    camera.position.z = eye.z;
    camera.aim.x = target.x;
    camera.aim.y = target.y;
    camera.aim.z = target.z;
    camera.zoom = view / 19.4f;

    attract_path_frame += 2;
    if (attract_path_frame >= FLIGHT_FRAMES)
        attract_path_frame = 0;

    attract_price_draw();
    attract_start_text_draw(TEXT_ROW);
    if (attract_path_frame > FLIGHT_FRAMES - 5)
        attract_next();
}

void attract_line_rotate(Vec *from, Vec *to, f32 sine, f32 cosine)
{
    f32 x, y;

    x = cosine * from->x + sine * from->y;
    y = -sine * from->x + cosine * from->y;
    from->x = x;
    from->y = y;
    x = cosine * to->x + sine * to->y;
    y = -sine * to->x + cosine * to->y;
    to->x = x;
    to->y = y;
}

void attract_lines_draw(void)
{
    Vec from, to;
    Vec corners[3] = { { 0.0f, 20.0f, 0.0f }, { 17.0f, -10.0f, 0.0f }, { -17.0f, -10.0f, 0.0f } };
    s32 group, line;
    f32 sine, cosine;

    SELECT_LAYER(layer_flash);
    flash_count += 90;
    for (group = 0; group < 2; group++) {
        if (group == 0) {
            sine = sin_angle(frame_count * 32);
            cosine = cos_angle(frame_count * 32);
        } else {
            sine = sin_angle(frame_count * 64);
            cosine = cos_angle(frame_count * 64);
        }

        for (line = 0; line < 3; line++) {
            from = corners[line];
            to = corners[(line + 1) % 3];
            from.y += group * 60 - 30;
            to.y += group * 60 - 30;
            from.z += sin_angle(frame_count * 64) * 50.0f + 120.0f;
            to.z += sin_angle(frame_count * 64) * 50.0f + 120.0f;
            attract_line_rotate(&from, &to, sine, cosine);
            line_draw(&from, &to, group + 2, 2.0);
        }

        for (line = -20; line <= 20; line += 2) {
            from.x = -100.0f;
            to.x = 100.0f;
            to.y = from.y = line * 4.0;
            from.z = sin_angle(frame_count * 128) * 50.0f + 100.0f + group * 80;
            to.z = sin_angle(frame_count * 128) * 50.0f + 100.0f + group * 80;
            attract_line_rotate(&from, &to, sine, cosine);
            if ((line / 2 & 3) == 3)
                line_draw(&from, &to, 0, 2.0);
            else
                line_draw(&from, &to, 0, 1.0);
        }

        for (line = -20; line <= 20; line += 2) {
            from.y = -100.0f;
            to.y = 100.0f;
            to.x = from.x = line * 4.0;
            from.z = sin_angle(frame_count * 128) * 50.0f + 60.0f + group * 80;
            to.z = sin_angle(frame_count * 128) * 50.0f + 60.0f + group * 80;
            attract_line_rotate(&from, &to, sine, cosine);
            if ((line / 2 & 3) == 3)
                line_draw(&from, &to, 0, 2.0);
            else
                line_draw(&from, &to, 0, 1.0);
        }
    }
    SELECT_LAYER(world_layer);
}

void attract_old_title_init(void)
{
    s32 i, id;

    attract_images_load();
    demo_floor_create();
    for (i = 0; i < 8; i++) {
        id = enemy_create_id(random_range(-18, 18), random_range(-12, 12), random_range(18, -10) - 65.0,
            random_range(-8192, 8192), random_range(-8192, 8192), random_range(-8192, 8192), 0, 6);
        enemy_find(id)->life = 16;
        message_send(id, MESSAGE_PLAY_MOTION, sizeof(s32))->value = 18;
        attract_motion = 19;
        message_send(id, MESSAGE_PUSH_MODE, sizeof(s32))->value = AI_NOMOVE;
    }
}

void attract_old_title_run(void)
{
    f32 x, y;
    Enemy *enemy;
    Boss *boss;

    attract_lines_draw();

    x = (stage_step % 240 - 120) / 4.0;
    letters_set_size(0.2);
    letters_set_font(2);
    letters_set_view(4096, 0);
    letters_draw_on_sphere("GUNBLADE 2", x, 0.0, 4.0);

    y = (stage_step % 120 - 60) / 3.0;
    letters_set_size(0.05);
    letters_set_font(4);
    letters_set_view(0, 4096);
    letters_draw_on_sphere("GUNBLADE 2", -8.0, y, 0.0);
    letters_draw_on_sphere("A Hard Gun Action", -8.0, y - 2.0f, 0.0);
    letters_draw_on_sphere("around           ", -8.0, y - 4.0f, 0.0);
    letters_set_font(1);
    letters_draw_on_sphere("--  Los Angels --", -8.0, y - 6.0f, 0.0);
    letters_set_font(4);
    letters_draw_on_sphere("    in 1998      ", -8.0, y - 9.0f, 0.0);
    letters_draw_on_sphere("SEGA AM3 PRESENTS", -8.0, y - 12.0f, 0.0);

    for (enemy = enemy_list; enemy; enemy = enemy->older) {
        if (enemy->motion)
            enemy->rotation.y += 64;
        if (!(enemy->state & FIGHTER_DEAD) && enemy->end_pose <= 0)
            motion_start(enemy, attract_motion);
    }
    for (boss = boss_list; boss; boss = boss->older)
        boss->rotation.y += 64;

    attract_price_draw();
    attract_start_text_draw(TEXT_ROW);
    if (++stage_step > 60)
        attract_next();
}

void attract_ranking_init(void)
{
    attract_images_load();
    ranking_init();
}

void attract_ranking_run(void)
{
    ranking_run(0);
    attract_price_draw();
    attract_start_text_draw(TEXT_ROW);
    if (++stage_step > RANKING_FRAMES)
        attract_next();
}

void attract_fade_end(void)
{
}

void attract_title_init(void)
{
    Job *fade;

    attract_images_load();
    sound_stop_effects();
    sound_stop_music();
    title_image = image_load(picture_title);
    tile_page_clear();
    notice_image = image_load(picture_parental_advisory);
    australia_image = image_load(IMAGE_FILE(australian_version_image));

    fade = fade_to_black_start(2, 0.5f);
    fade->wait = 540;
    fade->end = attract_fade_end;
}

void attract_title_run(void)
{
    if (game_country == USA && attract_title_time <= 0) {
        if (stage_step < NOTICE_START) {
            image_draw(BACK_COLUMN, 0, title_image);
            image_draw(44, 45, corner_image);
            attract_price_draw();
            attract_start_text_draw(TITLE_TEXT_ROW);
        } else {
            image_draw(0, 0, notice_image);
        }
    } else {
        image_draw(BACK_COLUMN, 0, title_image);
        image_draw(44, 45, corner_image);
        attract_price_draw();
        attract_start_text_draw(TITLE_TEXT_ROW);
        if (game_country == AUSTRALIA && stage_step < NOTICE_START)
            image_draw(13, 29, australia_image);
    }

    if (attract_test == TEST_CODE) {
        plane_set_mode(LAYER_FRONT, 0, 1, 0);
        plane_set_mode(LAYER_BACK, 0, 1, 0);
        image_draw(BACK_COLUMN, 0, test_image);
    }

    if (++stage_step > TITLE_FRAMES && !texture_list_position())
        attract_next();
}

Demo attract_demos[] = {
    { 1, los_angeles_start },
    { 2, vegas_start },
    { 4, alcatraz_start },
    { 0, 0 },
};

void attract_demo_init(void)
{
    stage_number = attract_demos[attract_demo].stage;
    stage_update_hook = attract_demos[attract_demo].update;
    stage_step = -1;
    player_demo_join(0);
    attract_images_load();
    ranking_init();

    attract_demo++;
    if (attract_demos[attract_demo].stage == 0)
        attract_demo = 0;
}

void attract_demo_run(void)
{
    stage_time_run(stage_update_hook);
    screen_display_on = 0;
    attract_price_draw();
    attract_start_text_draw(TEXT_ROW);
    image_draw(44, 45, corner_image);
    ranking_run(0);
    if (frame_count > DEMO_FRAMES + 50)
        attract_next();
    if (frame_count == DEMO_FRAMES)
        sound_fade_out(50);
}

void attract_city_update(void)
{
    attract_next();
}

void attract_city_start(void)
{
    scene_reset();
    game_flags |= GAME_STOP_SCENE;
    time_limit = TIME_LIMIT_NONE;
    stage_step = 0;
    light_select(LIGHT_LOS_ANGELES);
    stage_update_hook = attract_city_update;
    movie_start(MOVIE_OPENING);
}

void attract_city_init(void)
{
    stage_number = STAGE_LOS_ANGELES;
    stage_update_hook = attract_city_start;
    stage_step = -1;
    attract_images_load();
    cover_image_load();
    ranking_init();
    la_scenery_init((f32 *)&attract_path_frame, &attract_path);
    attract_city_time = 0;
    model_limit = 0;
    cover_draw(0);
    cover_draw(1);
}

void attract_city_run(void)
{
    stage_time_run(stage_update_hook);
    screen_display_on = 0;
    if (attract_city_time > 2500.0) {
        la_draw_demo_city(1);
    } else if (attract_city_time > 7) {
        la_draw_demo_city(0);
    } else {
        model_limit = 0;
        cover_draw(0);
        cover_draw(1);
    }

    attract_price_draw();
    attract_start_text_draw(TEXT_ROW);
    image_draw(44, 45, corner_image);
    if (frame_count > DEMO_FRAMES + 50)
        attract_next();
    attract_city_time++;
}

void attract_loading_open(void)
{
    tile_page_clear();
    image_free_all();
    rom_bank_select(BANK_SCROLL);
    loading_image = image_load(picture_sega_logo);
}

void attract_loading_init(void)
{
    attract_loading_open();
    attract_load_stage = attract_demos[attract_demo].stage;
    attract_load_wait = 2;
}

void attract_first_loading_init(void)
{
    attract_loading_open();
    attract_load_stage = 1;
    attract_load_wait = 2;
    sound_stop_effects();
    sound_stop_music();
}

void attract_loading_run(void)
{
    if (attract_load_wait > 0) {
        if (--attract_load_wait <= 0)
            stage_load(attract_load_stage);
    }
    if (stage_step > 2) {
        image_draw(0, 0, loading_image);
        if (stage_step > LOADING_FRAMES)
            attract_next();
    }
    stage_step++;
}

void attract_notice_init(void)
{
    tile_page_clear();
    image_free_all();
    rom_bank_select(BANK_SCROLL);
    notice_image = image_load(picture_parental_advisory);
}

void attract_notice_run(void)
{
    if (stage_step > 1)
        image_draw(0, 0, notice_image);
    if (stage_step > NOTICE_FRAMES)
        attract_next();
    stage_step++;
}

void attract_start(s32 scene)
{
    attract_scene = scene;
    attract_test_page = attract_test = 0;
    attract_demo = 0;
    attract_coin = 0;
    attract_title_time = 0;
}

void attract_reset(void)
{
    attract_scene = SCENE_FIRST_LOADING;
    attract_title_time = 0;
}

static __inline__ void start_scene(void)
{
    game_start_new();
    plane_pair_set_color(1, 0, 0, 0);
    plane_pair_set_color(4, 0, 0, 0);
    stage_step = 0;
}

void (*const attract_init_table[])(void) = {
    attract_first_loading_init,
    attract_title_init,
    attract_city_init,
    attract_loading_init,
    attract_title_init,
    attract_demo_init,
    0,
    attract_notice_init,
    0,
};

void (*const attract_run_table[])(void) = {
    attract_loading_run,
    attract_title_run,
    attract_city_run,
    attract_loading_run,
    attract_title_run,
    attract_demo_run,
    0,
    attract_notice_run,
    0,
};

void attract_run(void)
{
    s32 scene;

    if (attract_title_time > 0) {
        if (stage_step == -1) {
            start_scene();
            attract_title_init();
        }
        if (attract_coin) {
            coin_sound_play(attract_coin);
            attract_coin = 0;
            attract_title_time = COIN_TITLE_FRAMES;
            stage_step = 0;
        }
        game_flags |= GAME_END_VEHICLES;
        attract_title_run();
        if (--attract_title_time <= 0) {
            attract_next();
            attract_reset();
        }
    } else {
        scene = attract_scene;
        if (!attract_init_table[scene])
            attract_scene = SCENE_FIRST_LOADING;
        if (stage_step == -1) {
            start_scene();
            if (attract_init_table[attract_scene])
                attract_init_table[attract_scene]();
        }
        if (attract_run_table[attract_scene])
            attract_run_table[attract_scene]();
        else
            attract_scene = SCENE_FIRST_LOADING;
        if (scene != attract_scene)
            tile_page_clear();
        if (attract_coin) {
            attract_next();
            attract_reset();
            attract_title_time = COIN_TITLE_FRAMES;
        }
    }
    attract_frame++;
}
