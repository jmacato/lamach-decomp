#include "translate.h"
#include "camera.h"
#include "player.h"
#include "pad.h"
#include "task.h"
#include "settings.h"
#include "game.h"
#include "matrix.h"
#include "ai.h"
#include "boss.h"
#include "chips.h"
#include "civilian.h"
#include "coin.h"
#include "effect.h"
#include "image.h"
#include "layer.h"
#include "message.h"
#include "prop.h"
#include "render.h"
#include "screen.h"
#include "shot.h"
#include "sound.h"
#include "stage.h"
#include "text.h"
#include "tiles.h"
#include "viewer.h"

extern s32 game_time;
extern s32 player_spare_counts[2];
extern s32 player_spare_tables[2][10];
extern f32 gravity_half;
extern u16 light_spare;
extern s32 scene_spare_number;
extern s32 scene_spare_count;
extern s32 frame_spare_count;
extern s32 game_loop_step;
extern s32 tile_spare_x;
extern s32 tile_spare_y;
extern s32 game_spare_flag;
extern s32 scene_spare_a;
extern s32 scene_spare_c;
extern s32 scene_spare_b;
extern s32 scene_spare_d;
extern s32 loading_step;
extern s32 game_over_time;
extern s32 selected_stage;
extern s32 tile_upload_pending;
extern u16 game_first_tile;
extern s32 scene_was_left;

extern s32 frame_draw_send(void);
extern s32 rank_find_place();
extern void name_entry_score_save();
extern void name_entry_start();
extern s32 name_entry_run();

/* Bits of the output port with the motors. */
#define MOTOR_GUN_1 0x10
#define MOTOR_GUN_2 0x20
#define MOTOR_POWER 0x80

#define MODEL_LAST 6527

#define PLAY_TIME_MAX (999 * 60)

void task_divider_run(void)
{
}

void scene_reset(void)
{
    s32 i, player;

    if (game_state != GAME_ENDING && game_state != GAME_ATTRACT)
        sound_stop_all();
    tile_page_clear();
    plane_set_mode(LAYER_FRONT, 0, 1, 0);
    plane_set_mode(LAYER_BACK, 0, 0, 0);
    plane_pair_set_color(1, 0, 0, 0);
    plane_pair_set_color(4, 0, 0, 0);
    plane_scroll(2, 0, 0);
    plane_scroll(0, 0, 0);
    camera_init();
    player_input_clear();
    message_clear();
    difficulty_time_reset();
    ai_level_set(difficulty, difficulty_rank);
    cling_time_update(1);
    enemy_motion_rate_time = 1.0f;
    enemy_wait_rate = 1.0f;
    enemy_motion_rate = 1.0f;
    actor_last_id = 16;
    enemy_totals_clear();
    enemy_hit_push_random();
    spark_count_reset();

    debug_freeze = 0;
    game_paused = 0;
    slow_motion_rate = 0;
    slow_motion_frame = 0;
    combat_frozen = 0;
    frame_parity = 0;
    viewer_active = 0;
    viewer_text_shown = 0;
    prop_editor_index = 0;
    scene_spare_a = 0;
    scene_spare_b = 0;
    prop_editor_id = 0;
    scene_spare_c = 0;
    scene_spare_d = 0;
    enemy_fatal_speed = 36.0f;
    draw_distance = 3000.0f;
    attack_pause_short = 1;
    gun_fired_timer = 0;
    aiming_count = 0;
    attackers_last_frame = 0;
    scene_spare_number = -1;
    stage_step = -1;
    game_flags = 0;
    stage_join_closed = 0;
    play_time = 0;
    play_time_before = -1;
    time_limit = TIME_LIMIT_NONE;

    stage_end_allow();
    score_popup_clear(0);
    score_popup_clear(1);
    screen_display_on = 1;
    player_gun_ready_set(1);
    player_gun_enable(1);
    light_spare = 0;
    light_halved = 0;
    explosion_glow_clear();
    palette_animation_init(stage_number);
    prop_debris_init();
    stage_end_flags = 0;
    stage_clear_bonus = 100000;
    for (i = 0; i <= 1; i++) {
        players[i].stage_score = 0;
        players[i].time = 0;
        players[i].max_chain = 0;
        players[i].damages = 0;
        players[i].casualties = 0;
    }
    for (player = 0; player <= 1; player++) {
        if (players[player].flags & PLAYER_PLAYING)
            player_gun_reset(players[player].weapon);
    }
    scene_spare_count = 0;
}

void scene_start(void)
{
    s32 i;

    if (game_state == GAME_LOADING || game_state == GAME_ATTRACT || game_settings.shaker)
        output_port.bits |= MOTOR_POWER;
    else
        output_port.bits &= ~MOTOR_POWER;
    stage_update_hook = 0;
    scene_time = 0;
    gravity = 0.030163128f;
    gravity_double = gravity + gravity;
    gravity_half = gravity / 2.0f;
    body_gravity = gravity * 1.2;
    body_lift = gravity * 0.3;
    for (i = 0; i <= 1; i++) {
        if (players[i].flags & PLAYER_PLAYING)
            player_gun_init(players[i].weapon);
    }
    scene_reset();
    screen_display_on = 0;
    player_gun_ready_set(0);
    player_gun_enable(0);
}

void game_start_new(void)
{
    s32 i;

    debug_page = 0;
    stage_results_clear();
    player_spare_counts[0] = player_spare_counts[1] = 0;
    for (i = 0; i < 10; i++)
        player_spare_tables[0][i] = player_spare_tables[1][i] = 0;
    ending_missed = 1;
    joining_closed = 0;
    name_entry_reset();
    game_tick = 0;
    frame_count = 0;
    game_time = 0;
    difficulty_start();
    start_lives = game_settings.life;
    if (start_lives == 0)
        start_lives = 1;
    players[0].score = players[1].score = 0;
    selected_stage = -1;
    stage_number = 0;
    stages_played = 0;
    stage_select_routes_clear();
    staff_roll_set_ending(2);
    scene_start();
}

void scene_end_objects(void)
{
    game_flags |= GAME_STOP_ALL | GAME_END_ALL;
    scene_spare_number = -1;
    stage_step = -1;
    screen_display_on = 0;
    player_gun_enable(0);
    scene_was_left = 1;
}

void scene_leave(void)
{
    stage_update_hook = 0;
    scene_end_objects();
}

void game_go_to_attract(void)
{
    players_clear();
    game_state = GAME_ATTRACT;
    scene_leave();
}

void game_frame_begin(void)
{
    s32 event;

    if (loading_active == 0) {
        camera_layers_open();
        enemy_count_update();
        civilian_count_update();
        enemy_distances_run();
        player_input_read();
        message_clear();
        frame_parity ^= 1;
        enemy_blink_phase = 0;
        attackers_last_frame = aiming_count;
        aiming_count = 0;
        if (gun_fired_timer > 0)
            gun_fired_timer--;
        frame_spare_count = 0;
        cling_time_update(0);
        ai_attack_pause_update();
        game_tick++;
        model_node_collect();
        players_update();
    } else {
        event = coin_event;
        if (event)
            coin_sound_play(event);
        coin_event = 0;
    }
    shaker_requests[0] = shaker_requests[1] = 0;
}

void gun_shaker_output(void)
{
    if (shaker_requests[0])
        output_port.bits |= MOTOR_GUN_1;
    else
        output_port.bits &= ~MOTOR_GUN_1;
    if (shaker_requests[1])
        output_port.bits |= MOTOR_GUN_2;
    else
        output_port.bits &= ~MOTOR_GUN_2;
    if (debug_page == 16)
        gamma_editor_run();
}

void game_colors_animate(void)
{
    if (!(game_flags & GAME_STOP_EFFECTS))
        palette_animation_run();
}

void mode_loading_run(void)
{
    if (loading_screen_run(loading_step++)) {
        game_state = GAME_ATTRACT;
        scene_leave();
    }
}

void mode_attract_run(void)
{
    if (stage_update_hook == 0) {
        if (stage_step == -1) {
            game_start_new();
            stage_update_hook = stage_update_none;
        }
    }
    attract_run();
    if (player_count > 0) {
        game_state = GAME_SELECT;
        attract_reset();
        scene_leave();
    } else if (stage_end_flags & STAGE_FINISHED) {
        game_go_to_attract();
    }
}

void mode_select_run(void)
{
    if (stage_update_hook == 0) {
        if (selected_stage < 0) {
            game_start_new();
            sound_play(SE_PLAYER_JOIN);
        } else {
            scene_start();
        }
        stage_select_start();
        stage_update_hook = stage_update_none;
    }
    selected_stage = stage_select_run();
    if (selected_stage > 0) {
        stage_choose_by_list(selected_stage);
        game_state = GAME_PLAY;
        difficulty_rank /= 2;
        scene_leave();
    }
}

void mode_play_run(void)
{
    if (stage_update_hook == 0) {
        scene_start();
        stage_function_install();
    }
    stage_time_run(stage_update_hook);
    if (active_player_count > 0 && (stage_end_flags & STAGE_DECIDED))
        stage_end();
    if (player_count <= 0) {
        game_state = GAME_OVER;
        scene_leave();
    }
}

void mode_name_entry_run(void)
{
    s32 rank;

    if (stage_update_hook == 0) {
        if (player_count == 1) {
            if ((players[0].flags & (PLAYER_PLAYING | PLAYER_OUT)) == PLAYER_PLAYING)
                rank = rank_find_place(players[0].score, TOTAL_RANK);
            else
                rank = rank_find_place(players[1].score, TOTAL_RANK);
        } else {
            rank = rank_find_place(players[0].score + players[1].score, TOTAL_RANK);
        }
        if (rank) {
            if (name_entry_is_empty() || player_count > 1) {
                scene_start();
                stage_update_hook = stage_update_none;
                joining_closed = 1;
                name_entry_start(-1);
            } else {
                name_entry_score_save(-1);
                joining_closed = 1;
                game_state = GAME_ENDING;
                return;
            }
        } else {
            joining_closed = 1;
            game_state = GAME_ENDING;
            return;
        }
    }
    if (name_entry_run(-1)) {
        game_state = GAME_ENDING;
        scene_leave();
    }
}

void mode_ending_run(void)
{
    if (stage_is_completed(STAGE_VALLEY_OF_FIRE)) {
        if (stage_update_hook == 0) {
            scene_start();
            stage_update_hook = stage_update_none;
            joining_closed = 1;
            staff_roll_start();
        }
        if (staff_roll_run() == 0)
            return;
        ending_missed = 0;
        game_state = GAME_OVER;
    } else {
        game_state = GAME_OVER;
        ending_missed = 1;
    }
    scene_leave();
}

void mode_game_over_run(void)
{
    if (stage_update_hook == 0) {
        scene_start();
        game_over_time = 0;
        stage_update_hook = stage_update_none;
        joining_closed = 1;
        game_over_start();
    }
    if (game_over_run(game_over_time++)) {
        game_state = GAME_RESTART;
        scene_leave();
        if (game_country == USA)
            attract_start(7);
    }
}

void mode_restart_run(void)
{
    joining_closed = 1;
    game_go_to_attract();
}

void (*const game_modes[])(void) = {
    mode_loading_run,
    mode_attract_run,
    mode_select_run,
    mode_play_run,
    mode_name_entry_run,
    mode_ending_run,
    mode_game_over_run,
    mode_restart_run,
};
const u8 bit_masks[] = { 0, 1, 2, 4, 8, 16, 32, 64 };

void game_run(void)
{
    if (game_state == GAME_LOADING)
        loading_active = 1;
    else
        loading_active = 0;
    game_frame_begin();
    if (debug_mode == 0) {
        if (game_state >= GAME_LOADING && game_state <= GAME_RESTART && game_modes[game_state])
            game_modes[game_state]();
        else
            game_state = GAME_LOADING;
    }
}

void enemy_marker_run(void)
{
}

void people_marker_run(void)
{
}

void tile_upload_vblank(void)
{
    if (tile_upload_pending) {
        tile_page_upload();
        tile_upload_pending = 0;
    }
}

void game_idle(void)
{
}

void model_drawing_stop(void)
{
    model_limit = 0;
}

void tile_screen_init(void)
{
    rom_bank_select(BANK_SCROLL);
    image_init();
    image_first_tile = 1024;
    vblank_set_handler(tile_upload_vblank);
    font_init();
    plane_set_mode(LAYER_FRONT, 0, 1, 0);
    plane_set_mode(LAYER_BACK, 0, 0, 0);
    plane_pair_set_color(1, 0, 0, 0);
    plane_pair_set_color(4, 0, 0, 0);
    text_select_plane(0);
    image_free_all();
    tile_page_clear();
    game_first_tile = image_first_tile = image_next_tile;
    tile_spare_x = tile_spare_y = 0;
}

void mat_plain_init(void)
{
    mat_push_unit();
    mat_store(&mat_identity);
    mat_pop();
}

void play_clock_run(void)
{
    SELECT_LAYER(world_layer);
    if (!(game_flags & GAME_STOP_SCENE) && !(stage_end_flags & STAGE_DECIDED)
        && camera.mode != -2 && camera.mode != -1 && player_gun_enabled()) {
        frame_count++;
        play_time_before = play_time;
        play_time++;
        if (play_time > PLAY_TIME_MAX)
            play_time = PLAY_TIME_MAX;
        scene_time++;
        game_time++;
    }
}

extern void attract_start(s32);

void game_init(void)
{
    debug_mode = 0;
    loading_active = 1;
    stage_number = 0;
    rom_bank = -1;
    rom_bank_select(BANK_CULLING);
    model_limit = 0;
    polygon_data_clear();
    texture_list_init();
    game_spare_flag = 0;
    task_delete_all();
    mat_init();
    render_init();
    mars_write_mode(0x40000);
    gamma_load(game_settings.cabinet);
    shape_memory_reset();
    mat_plain_init();
    viewer_init();
    tile_screen_init();
    model_node_init();
    texture_list_clear();
    stage_select_play_counts_set();
    screen_images_reset();

    game_task = task_create_last(sizeof(Task), game_run);
    task_create_last(sizeof(Task), task_divider_run);
    camera_task = task_create_last(sizeof(Task), camera_run);
    task_create_last(sizeof(Task), task_divider_run);
    enemy_task_place = task_create_last(sizeof(Task), enemy_marker_run);
    task_create_last(sizeof(Task), task_divider_run);
    civilian_task_place = task_create_last(sizeof(Task), people_marker_run);
    task_create_last(sizeof(Task), task_divider_run);
    effect_layer_task = task_create_last(sizeof(Task), effect_layer_run);
    task_create_last(sizeof(Task), play_clock_run);

    loading_step = 0;
    players_init();
    enemy_list_init();
    boss_list_init();
    civilian_list_init();
    prop_list_init();
    vehicle_list_init();
    shot_list_init();
    place_editor_clear();
    message_init();
    attract_start(0);
    motion_lengths_init();
    letters_init();
    rank_lists_load();
    game_state = GAME_LOADING;
    game_start_new();
    game_frame_begin();
    tile_upload_pending = 0;
    scene_was_left = 0;
}

void frame_load_show(s32 busy, s32 frame)
{
}

#define REWIND(time) \
    time -= 600; \
    if (time < 0) \
        time = 0;

s32 pause_switch = 0;

void game_loop(void)
{
    s32 busy;
    s32 frame;
    s32 waited;

    busy = 0;
    game_init();
    gamma_editor_init(game_settings.cabinet);
    render_frame_begin();
    frame = system_state.vblanks;
    for (;;) {
        game_loop_step = 0;
        game_loop_step = 1;
        frame_load_show(busy, frame);
        polygon_data_run();
        waited = 0;
        while (frame == system_state.vblanks)
            waited = 1;
        if (waited)
            texture_list_run();

        game_loop_step = 2;
        frame_draw_send();
        render_status_read();
        game_loop_step = 3;
        busy = flip_wait();
        tile_page_swap();
        tile_page_clear();
        tile_upload_pending = 1;
        model_limit = MODEL_LAST;
        render_frame_begin();
        frame = system_state.vblanks;
        if (loading_active == 0)
            shape_memory_release();
        game_colors_animate();

        game_loop_step = 4;
        if (!(run_flags & 0x80))
            task_run_all();

        if (pads[0].pressed & 4)
            pause_switch = (pause_switch + 1) & 1;
        if (pause_switch == 1 && !(pads[0].pressed & 2)) {
            game_paused = 1;
            tile_upload_pending = 0;
        } else {
            game_paused = 0;
        }
        if (pads[1].pressed & 8) {
            REWIND(scene_time)
            REWIND(play_time)
            REWIND(game_time)
            REWIND(play_time_before)
        }
        if (pads[1].pressed & 4)
            stage_end_flags |= STAGE_CLEAR;
        gun_shaker_output();
    }
}

s32 frame_draw_send(void)
{
    render_send_polygons();
    dma_wait();
    render_send_layers();
    render_send_matrices();
    render_send_nodes();
    render_start(0);
    return 0;
}
