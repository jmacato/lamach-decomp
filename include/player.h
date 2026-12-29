#ifndef PLAYER_H
#define PLAYER_H

#include "types.h"
#include "task.h"

typedef struct {
    Task task;
    Vec position;
    Angles rotation;
    s16 hits;
    s16 timer;
    s16 kind;
    s16 player;
    s16 delay;
    u16 fired;
    s16 idle;
    u16 time;
    u16 spare1;
    u16 spare2;
} Gun;

typedef struct {
    s32 flags;
    s16 lives_max;
    s16 lives;
    s16 damage_time;
    Gun *weapon;
    s32 score;
    s32 stage_score;
    s32 time;
    s32 max_chain;
    s32 damages;
    s32 casualties;
} Player;

/* Bits of flags. */
enum {
    PLAYER_PLAYING = 1,
    PLAYER_HURT = 2,
    PLAYER_DODGING = 4,
    PLAYER_OUT = 8,
    PLAYER_DEMO = 32
};

/* The limits of player_aim, as angles. */
#define AIM_RANGE_X 2731.0f
#define AIM_RANGE_Y 3532.0f

extern Player players[2];

/* The direction of a gun: x is up, y is to the side. */
typedef struct { f32 x, y; } Aim;

extern Aim player_aim[2];

extern const s32 part_scores[];
extern s16 screen_display_on;
extern u16 fire_held[2];
extern s32 slow_motion_frame;
extern u16 lean_pressed[2];
extern s32 stage_join_closed;
extern s16 player_count;
extern s32 slow_motion_rate;
extern s16 player_safe_time;

extern void score_popup_clear();
extern void score_popup_run(void);
extern void score_add_prop();
extern void score_add_prop_silent();
extern void score_add();
extern void score_enemy_combo_grow();
extern void score_enemy_hit();
extern void score_enemy_defeated();
extern void score_friend_hit();
extern void score_boss_hit();
extern void score_boss_defeated();

extern void player_status_show();
extern void player_damage_side();
extern void player_demo_join();
extern void players_clear(void);
extern void players_init(void);
extern void coin_sound_play();
extern void players_update(void);
extern void player_input_read(void);
extern void player_input_clear(void);

extern s32 player_gun_enabled(void);
extern void player_gun_enable();
extern void player_gun_ready_set();
extern void player_gun_reset();
extern void player_gun_init();
extern Gun *player_gun_create();
extern Gun *player_gun_demo_create();
extern void player_hits_keep();
extern void player_hits_add();
extern s32 player_hits_get();

extern void auto_aim_reset(void);
extern void auto_aim_update();

extern void target_mark_close_draw();
extern void target_mark_attack_draw();
extern void target_mark_boss_draw();
extern void target_mark_time_draw();
#endif
