#include "translate.h"
#include "camera.h"
#include "player.h"
#include "pad.h"
#include "task.h"
#include "game.h"
#include "settings.h"
#include "ai.h"
#include "coin.h"
#include "image.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"
#include "system.h"

extern u16 start_held[2];
extern u16 start_pressed_copy[2];
extern u16 start_pressed[2];
extern u16 fire_pressed[2];
extern u16 lean_pressed_2p[2];
extern s32 start_forced[2];
extern PlayTimer play_counters[2];
extern s32 player_hit_counts[2];
extern s32 continue_time;

#define IS_ALIVE(player) ((players[player].flags & (PLAYER_PLAYING | PLAYER_OUT)) == PLAYER_PLAYING)

/* The stage is clear or its time is over. */
#define STAGE_IS_OVER (stage_end_flags & STAGE_DECIDED)

/* The signs that are on the screen in this frame. */
#define SIGNS_OF_FRAME 0xFFFF

/* Pad.held and Pad.pressed */
#define PAD_LEAN_LEFT 2
#define PAD_LEAN_RIGHT 4
#define PAD_DEBUG_STEP 0x10
#define PAD_DEBUG_STOP 0x20
#define PAD_DEBUG_SLOWER 0x40
#define PAD_DEBUG_FASTER 0x80

#define SECONDS(n) ((n) * 60)

#define CONTINUE_TIME SECONDS(20)

#define BLINK_FRAME (game_tick & 63)

void player_status_show(s32 on)
{
    if (on) {
        screen_display_on = 1;
        player_gun_enable(1);
    } else {
        screen_display_on = 0;
        player_gun_enable(0);
    }
}

s32 player_can_start(s32 player)
{
    s32 coins = coin_slot_state(player);
    u32 credits;

    if (coins < 0) {
        credits = FREE_PLAY_CREDITS;
    } else {
        credits = coins >> 24;
    }
    return credits >= coin_start_cost(1);
}

s32 player_can_continue(s32 player)
{
    s32 coins = coin_slot_state(player);
    u32 credits;

    if (coins < 0) {
        credits = FREE_PLAY_CREDITS;
    } else {
        credits = coins >> 24;
    }
    return credits >= coin_continue_cost(1);
}

s32 player_has_coin(s32 player)
{
    s32 coins = coin_slot_state(player);

    if (coins >= 0) {
        return ((coins >> 24) != 0) | (((coins >> 16) & 0xFF) != 0);
    }
    return 1;
}

void start_prompt_draw(s32 player)
{
    s32 x;
    s32 y;

    if (stage_join_closed || joining_closed || game_state == GAME_ATTRACT) {
        return;
    }
    if (player == 0) {
        x = 3;
        y = 45;
    } else {
        x = 35;
        y = 45;
    }
    if (active_player_count == 0) {
        y = 30;
    }

    if (players[player].flags & PLAYER_PLAYING) {
        if ((players[player].flags & PLAYER_OUT) && stage_join_closed == 0 && joining_closed == 0) {
            if (player_can_continue(player)) {
                if (BLINK_FRAME < 48) {
                    press_start_draw(x, y);
                }
            } else if (player_has_coin(player)) {
                if (BLINK_FRAME < 32) {
                    insert_more_coins_draw(x, y);
                } else {
                    credits_draw(x, y, player);
                }
            } else if (active_player_count == 0) {
                if (BLINK_FRAME < 32) {
                    insert_coin_draw(x, y);
                } else {
                    credits_draw(x, y, player);
                }
            } else {
                if (BLINK_FRAME < 32) {
                    insert_coin_draw(x, y);
                } else {
                    player_over_draw(x, y);
                }
            }
        }
    } else if (stage_join_closed == 0 && joining_closed == 0) {
        if (player_can_start(player)) {
            if (BLINK_FRAME < 48) {
                press_start_draw(x, y);
            }
        } else if (player_has_coin(player)) {
            if (BLINK_FRAME < 32) {
                insert_more_coins_draw(x, y);
            } else {
                credits_draw(x, y, player);
            }
        } else if (active_player_count == 0) {
            if (BLINK_FRAME < 32) {
                insert_coin_draw(x, y);
            } else {
                credits_draw(x, y, player);
            }
        } else {
            if (BLINK_FRAME < 32) {
                insert_coin_draw(x, y);
            }
        }
    }
}

void start_lamp_update(s32 player)
{
    s32 lamp;
    s32 on;

    lamp = player ? 3 : 2;
    on = 0;
    if (players[player].flags & PLAYER_PLAYING) {
        if ((players[player].flags & PLAYER_OUT) && stage_join_closed == 0 && joining_closed == 0) {
            if (player_can_continue(player)) {
                if (BLINK_FRAME < 48) {
                    on = 1;
                } else {
                    on = 0;
                }
            }
        }
    } else if (stage_join_closed == 0 && joining_closed == 0) {
        if (player_can_start(player)) {
            if (BLINK_FRAME < 48) {
                on = 1;
            }
        }
    }
    if (on) {
        output_port.bits |= 1 << lamp;
    } else {
        output_port.bits &= ~(1 << lamp);
    }
}

void start_prompts_update(void)
{
    start_prompt_draw(0);
    start_prompt_draw(1);
    start_lamp_update(0);
    start_lamp_update(1);
}

/* The voice starts before the number of seconds is correct. */
#define VOICE_TIME(seconds) (SECONDS(seconds) + 40)

void time_left_draw(void)
{
    s32 time;

    time = time_limit - play_time;
    if (time < 0) {
        time = 0;
    }
    if (screen_display_on != 0 && time_limit <= SECONDS(999)) {
        time_draw(23, 1, time / 60.0f);
        if (play_time != play_time_before) {
            if (time == VOICE_TIME(30)) {
                sound_play(VOICE_TIME_30);
            } else if (time == SECONDS(30) + 10) {
                sound_play(SE_TIME_ALARM);
            } else if (time == VOICE_TIME(20)) {
                sound_play(VOICE_TIME_20);
            } else if (time == SECONDS(20) + 10) {
                sound_play(SE_TIME_ALARM);
            } else if (time == VOICE_TIME(10)) {
                sound_play(VOICE_COUNTDOWN_10);
            } else if (time == VOICE_TIME(9)) {
                sound_play(VOICE_COUNTDOWN_9);
            } else if (time == VOICE_TIME(8)) {
                sound_play(VOICE_COUNTDOWN_8);
            } else if (time == VOICE_TIME(7)) {
                sound_play(VOICE_COUNTDOWN_7);
            } else if (time == VOICE_TIME(6)) {
                sound_play(VOICE_COUNTDOWN_6);
            } else if (time == VOICE_TIME(5)) {
                sound_play(VOICE_COUNTDOWN_5);
            } else if (time == VOICE_TIME(4)) {
                sound_play(VOICE_COUNTDOWN_4);
            } else if (time == VOICE_TIME(3)) {
                sound_play(VOICE_COUNTDOWN_3);
            } else if (time == VOICE_TIME(2)) {
                sound_play(VOICE_COUNTDOWN_2);
            } else if (time == VOICE_TIME(1)) {
                sound_play(VOICE_COUNTDOWN_1);
            } else {
                time = 0;
            }
        }
    }
}

const u16 score_columns[] = {
    0, 39,
};
const u16 lives_columns[] = {
    0, 60,
};

/* Has no effect in the release version. */
#define DEBUG_POINT do { } while (0)

void player_score_draw(s32 player)
{
    if (screen_display_on) {
        score_draw(score_columns[player], 1, players[player].score, player);
        DEBUG_POINT;
        if (players[player].lives > 0) {
            DEBUG_POINT;
            lives_draw(player, lives_columns[player], 4, players[player].lives, players[player].lives_max);
        }
    }
}

void player_damage_sign_draw(s32 player)
{
    if (screen_display_on && !STAGE_IS_OVER && players[player].damage_time > 0
            && !(players[player].flags & PLAYER_OUT)) {
        if ((players[player].damage_time & 7) <= 4) {
            if (player_count > 1) {
                recover_text_draw(player * 31 + 2, 20, ((players[player].damage_time & 1) + 1) | 0x80000000);
            } else {
                recover_text_draw(19, 20, ((players[player].damage_time & 1) + 1) | 0x80000000);
            }
        }
    }
}

void continue_count_draw(s32 player)
{
    Vec unused[2];
    s32 seconds;

    if (screen_display_on) {
        front_pictures |= FRONT_CONTINUE;
        switch (player) {
        case 0:
        case 1:
            if (continue_time > SECONDS(15) && !STAGE_IS_OVER && ((continue_time / 4) & 1)) {
                continue_side_draw(player * 31 + 3, 20);
            }
            if (continue_time % SECONDS(4) == 0) {
                if (player == 0) {
                    sound_play(VOICE_CONTINUE_1);
                } else {
                    sound_play(VOICE_CONTINUE_2);
                }
            }
            break;
        case 2:
            seconds = continue_time / 60;
            if (seconds < 0) {
                seconds = 0;
            }
            continue_countdown_draw(12, 19, seconds);
            if (continue_time % SECONDS(4) == 0) {
                if (continue_time % SECONDS(8) == 0) {
                    if (players[0].flags & PLAYER_OUT) {
                        sound_play(VOICE_CONTINUE_1);
                    }
                } else {
                    if (players[1].flags & PLAYER_OUT) {
                        sound_play(VOICE_CONTINUE_2);
                    }
                }
            }
            break;
        }
    }
}

void player_leave(s32 player)
{
    s32 i;

    if (players[player].flags & (PLAYER_PLAYING | PLAYER_DEMO)) {
        continue_time = 0;
        if (play_counters[player].state == PLAY_TIMER_RUNNING || play_counters[player].state == PLAY_TIMER_RESUMED) {
            play_timer_stop(1, &play_counters[player]);
        }
        play_counters[player].state = PLAY_TIMER_READY;
        players[player].flags = 0;
        players[player].lives = 0;
        players[player].damage_time = 0;
        players[player].score = -1;
        if (players[player].weapon) {
            task_delete(players[player].weapon);
            players[player].weapon = 0;
        }
    }

    player_count = 0;
    active_player_count = 0;
    for (i = 0; i < 2; i++) {
        if (players[i].flags & PLAYER_PLAYING) {
            player_count++;
            if (!(players[i].flags & PLAYER_OUT)) {
                active_player_count++;
            }
        }
    }
}

void player_die(s32 player)
{
    if ((players[player].flags & PLAYER_PLAYING) && (players[player].flags & ~PLAYER_OUT)) {
        play_timer_stop(1, &play_counters[player]);
        players[player].flags |= PLAYER_OUT;
        players[player].lives = 0;
        continue_time = CONTINUE_TIME;
        active_player_count--;
        difficulty_lower();
        sound_play(VOICE_PLAYER_OUT);
    }
    if (active_player_count == 0) {
        slow_motion_rate = 9;
        game_flags |= GAME_END_SHOTS;
    }
}

void player_damage(s32 player, s32 unused)
{
    Vec front = { 0.0f, 0.0f, 1.0f };
    Vec unused_places[2];

    if (debug_page != 2 && camera.mode != -1 && (players[player].flags & PLAYER_PLAYING)
        && !(players[player].flags & PLAYER_DEMO) && screen_display_on != 0
                && player_safe_time <= SECONDS(2)) {
        if (STAGE_IS_OVER) {
            players[player].damage_time = 0;
            players[player].flags &= ~PLAYER_HURT;
        } else if (!(players[player].flags & PLAYER_HURT)) {
            Vec push = { 0.0f, 0.0f, 1.0f };

            player_safe_time = SECONDS(4);
            players[player].lives--;
            players[player].damages++;
            camera_shake_side();
            player_hit_counts[player] = 0;
            enemy_feelings_clear();
            difficulty_rank /= 2;
            difficulty_time_reset();
            ai_level_set(difficulty, difficulty_rank);

            if (players[player].lives > 0) {
                players[player].flags |= PLAYER_HURT;
                players[player].damage_time = SECONDS(2);
                if (players[player].lives == 1) {
                    sound_play(VOICE_LAST_LIFE);
                } else {
                    sound_play(VOICE_LIFE_LOST);
                }
                if (active_player_count == 2) {
                    noise_job_create(player + 1);
                } else {
                    noise_job_create(3);
                }
                layer_shake_job_create(0.7f, 20, 1);
                sound_play(SE_PLAYER_HIT);
                if (player == 0) {
                    sound_play(SE_PLAYER_HIT_1);
                } else {
                    sound_play(SE_PLAYER_HIT_2);
                }
            } else {
                player_die(player);
            }
        }
    }
}

void player_damage_side(s32 right)
{
    if (right) {
        if (IS_ALIVE(1)) {
            player_damage(1, 0);
        } else if (IS_ALIVE(0)) {
            player_damage(0, 0);
        }
    } else {
        if (IS_ALIVE(0)) {
            player_damage(0, 0);
        } else if (IS_ALIVE(1)) {
            player_damage(1, 0);
        }
    }
}

void player_continue(s32 player)
{
    if ((players[player].flags & PLAYER_PLAYING) && (players[player].flags & PLAYER_OUT)) {
        play_timer_resume(1, &play_counters[player]);
        players[player].flags = PLAYER_PLAYING;
        players[player].lives = start_lives;
        players[player].damage_time = 0;
        continue_time = 0;
        player_gun_init(players[player].weapon);
        active_player_count++;
        slow_motion_rate = 0;
        game_flags &= ~GAME_END_SHOTS;
        player_safe_time = SECONDS(5);
        if ((players[1 - player].flags & PLAYER_PLAYING) && (players[1 - player].flags & PLAYER_OUT)) {
            continue_time = CONTINUE_TIME;
        }
        sound_play(SE_PLAYER_JOIN);
        players[player].score = players[player].score;
    }
}

void player_join(s32 player)
{
    if (players[player].flags & (PLAYER_PLAYING | PLAYER_DEMO)) {
        player_leave(player);
    }
    if (players[1 - player].flags & PLAYER_DEMO) {
        player_leave(1 - player);
    }

    play_timer_start(1, &play_counters[player], player);
    players[player].flags = PLAYER_PLAYING;
    players[player].lives = start_lives;
    players[player].damage_time = 0;
    continue_time = 0;
    players[player].weapon = player_gun_create(player);
    players[player].score = 0;
    players[player].stage_score = 0;
    players[player].time = 0;
    players[player].max_chain = 0;
    players[player].damages = 0;
    players[player].casualties = 0;
    player_count++;
    active_player_count++;
    slow_motion_rate = 0;
    game_flags &= ~GAME_END_SHOTS;
    player_safe_time = SECONDS(2);
    if ((players[1 - player].flags & PLAYER_PLAYING) && (players[1 - player].flags & PLAYER_OUT)) {
        continue_time = CONTINUE_TIME;
    }
    if (player_count > 1) {
        sound_play(SE_PLAYER_JOIN);
    }
}

void player_demo_join(s32 player)
{
    if (players[player].flags & (PLAYER_PLAYING | PLAYER_DEMO)) {
        player_leave(player);
    }
    players[player].flags = PLAYER_DEMO;
    players[player].lives = start_lives;
    players[player].damage_time = 0;
    players[player].weapon = player_gun_demo_create(player);
    players[player].score = 0;
    players[player].stage_score = 0;
    players[player].time = 0;
    players[player].max_chain = 0;
    players[player].damages = 0;
    players[player].casualties = 0;
    continue_time = 0;
    player_safe_time = SECONDS(1);
    active_player_count++;
    slow_motion_rate = 0;
    game_flags &= ~GAME_END_SHOTS;
}

void players_clear(void)
{
    s32 i;

    player_leave(0);
    player_leave(1);
    for (i = 0; i < 2; i++) {
        players[i].flags = 0;
        players[i].lives_max = 7;
        players[i].lives = 0;
        players[i].damage_time = 0;
        players[i].score = -1;
    }
    continue_time = 0;
    player_drift = vec_zero;
    player_count = 0;
    active_player_count = 0;
}

void players_init(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        players[i].weapon = 0;
    }
    start_forced[0] = start_forced[1] = 0;
    players_clear();
}

void coin_sound_play(s32 credit_added)
{
    if (credit_added == 1) {
        sound_play(SE_CREDIT);
    } else {
        sound_play(SE_COIN);
    }
}

void players_update(void)
{
    s32 i;

    if (debug_mode != 0) {
        return;
    }
    if (player_safe_time > 0) {
        player_safe_time--;
    }
    if ((players[0].flags & PLAYER_PLAYING) || (players[1].flags & PLAYER_PLAYING)) {
        time_left_draw();
    }

    front_pictures &= ~SIGNS_OF_FRAME;
    for (i = 0; i < 2; i++) {
        if (players[i].flags & PLAYER_PLAYING) {
            if (game_state == GAME_SELECT || game_state == GAME_PLAY) {
                player_score_draw(i);
                if (players[i].damage_time > 0) {
                    players[i].damage_time--;
                    if (players[i].damage_time <= 0 || (players[i].flags & PLAYER_OUT)) {
                        players[i].flags &= ~PLAYER_HURT;
                    }
                    player_damage_sign_draw(i);
                } else {
                    players[i].flags &= ~PLAYER_HURT;
                }

                if ((players[i].flags & PLAYER_OUT) && stage_join_closed == 0 && joining_closed == 0) {
                    if (continue_time < SECONDS(17) && fire_pressed[i] != 0) {
                        continue_time -= SECONDS(1);
                        if (continue_time < -30) {
                            continue_time = -30;
                        }
                    }
                    if (coin_event != 0) {
                        continue_time = CONTINUE_TIME;
                    }
                    if (active_player_count == 0) {
                        if (continue_time <= -30) {
                            player_leave(i);
                        } else {
                            continue_count_draw(2);
                        }
                        if (player_count == 1 || i == 0) {
                            continue_time--;
                        }
                        if (continue_time < 0) {
                            slow_motion_rate = 60;
                        }
                    } else {
                        if (game_state == GAME_PLAY) {
                            continue_count_draw(i);
                            if (continue_time > SECONDS(15)) {
                                continue_time--;
                            } else {
                                front_pictures &= ~FRONT_CONTINUE;
                            }
                        } else {
                            front_pictures &= ~FRONT_CONTINUE;
                        }
                    }
                    if (start_pressed[i] != 0 && player_can_continue(i) != 0) {
                        player_continue(i);
                    }
                }
            }
        } else if (game_paused == 0) {
            if ((game_state == GAME_ATTRACT || game_state == GAME_PLAY || game_state == GAME_SELECT)
                && (stage_join_closed | joining_closed) == 0) {
                if (start_pressed[i] != 0 && player_can_start(i) != 0) {
                    player_join(i);
                }
            }
        }
    }

    if (coin_event != 0) {
        if (game_state == GAME_ATTRACT) {
            attract_coin = coin_event;
        } else {
            coin_sound_play(coin_event);
        }
        coin_event = 0;
    }
    score_popup_run();
    start_prompts_update();
}

f32 axis_scale(s32 min, s32 max, s32 value)
{
    f64 offset;

    if (max <= min) {
        return 0.0f;
    }
    offset = value - min;
    return (offset + offset) / (max - min) - 1.0;
}

void player_input_read(void)
{
    s32 i;
    const GunRanges *ranges;
    u16 held_1p;
    u16 held_2p;
    u16 pressed_1p;
    u16 pressed_2p;

    held_1p = pads[0].held;
    held_2p = pads[1].held;
    pressed_1p = pads[0].pressed;
    pressed_2p = pads[1].pressed;

    if (debug_mode == 0) {
        if (pressed_1p & PAD_DEBUG_STOP) {
            game_paused ^= 1;
        }
        if (pressed_1p & PAD_DEBUG_SLOWER) {
            slow_motion_rate++;
        }
        if (pressed_1p & PAD_DEBUG_FASTER) {
            slow_motion_rate--;
            if (slow_motion_rate < 0) {
                slow_motion_rate = 0;
            }
        }
        if (game_paused) {
            game_flags |= GAME_STOP_ALL;
        } else if (slow_motion_rate) {
            slow_motion_frame++;
            if (slow_motion_frame > slow_motion_rate) {
                slow_motion_frame = 0;
                game_flags &= ~GAME_STOP_ALL;
            } else {
                game_flags |= GAME_STOP_ALL;
            }
        } else if (debug_freeze) {
            game_flags |= GAME_STOP_ALL;
        } else {
            game_flags &= ~GAME_STOP_ALL;
        }
        if (combat_frozen) {
            game_flags |= GAME_STOP_ALL & ~(GAME_STOP_PEOPLE | GAME_STOP_EFFECTS);
        }
        if (pressed_1p & PAD_DEBUG_STEP) {
            game_flags &= ~GAME_STOP_ALL;
        }
    } else if (game_state == GAME_ATTRACT || game_state == GAME_SELECT || game_state == GAME_PLAY
               || game_state == GAME_NAME_ENTRY) {
        camera_debug_move();
    }

    if (slow_motion_rate && slow_motion_frame != 1) {
        fire_held[0] |= pads[0].held & PAD_TRIGGER;
        fire_held[1] |= pads[1].held & PAD_TRIGGER;
        levers_held[0] |= pads[0].held & PAD_LEAN_LEFT;
        levers_held[1] |= pads[0].held & PAD_LEAN_RIGHT;
        lean_pressed[0] |= pads[0].pressed & PAD_LEAN_LEFT;
        lean_pressed[1] |= pads[0].pressed & PAD_LEAN_RIGHT;
        lean_pressed_2p[0] |= pads[1].pressed & PAD_LEAN_LEFT;
        lean_pressed_2p[1] |= pads[1].pressed & PAD_LEAN_RIGHT;
    } else {
        fire_held[0] = pads[0].held & PAD_TRIGGER;
        fire_held[1] = pads[1].held & PAD_TRIGGER;
        levers_held[0] = pads[0].held & PAD_LEAN_LEFT;
        levers_held[1] = pads[0].held & PAD_LEAN_RIGHT;
        lean_pressed[0] = pads[0].pressed & PAD_LEAN_LEFT;
        lean_pressed[1] = pads[0].pressed & PAD_LEAN_RIGHT;
        lean_pressed_2p[0] = pads[1].pressed & PAD_LEAN_LEFT;
        lean_pressed_2p[1] = pads[1].pressed & PAD_LEAN_RIGHT;
    }
    fire_pressed[0] = pads[0].pressed & PAD_TRIGGER;
    fire_pressed[1] = pads[1].pressed & PAD_TRIGGER;
    start_pressed[0] = (pressed_1p & PAD_START) || start_forced[0];
    start_pressed[1] = (pressed_2p & PAD_START) || start_forced[1];
    start_forced[0] = start_forced[1] = 0;
    start_held[0] = held_1p & PAD_START;
    start_held[1] = held_2p & PAD_START;

    ranges = &game_settings.ranges;
    player_aim[0].x = axis_scale(ranges->gun[0].min_y, ranges->gun[0].max_y, axes[2].now)
        * AIM_RANGE_X;
    player_aim[0].y = axis_scale(ranges->gun[0].min_x, ranges->gun[0].max_x, axes[0].now)
        * AIM_RANGE_Y;
    player_aim[1].x = axis_scale(ranges->gun[1].min_y, ranges->gun[1].max_y, axes[3].now)
        * AIM_RANGE_X;
    player_aim[1].y = axis_scale(ranges->gun[1].min_x, ranges->gun[1].max_x, axes[1].now)
        * AIM_RANGE_Y;

    for (i = 0; i < 2; i++) {
        start_pressed_copy[i] = start_pressed[i];
        if (players[i].flags & PLAYER_OUT) {
            fire_held[i] = 0;
        }
        if (player_count == 0) {
            fire_held[i] = lean_pressed[i] = lean_pressed_2p[i] = 0;
        }
    }
}

void player_input_clear(void)
{
    fire_held[0] = fire_held[1] = 0;
    lean_pressed[0] = lean_pressed[1] = 0;
    lean_pressed_2p[0] = lean_pressed_2p[1] = 0;
}
