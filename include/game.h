#ifndef GAME_H
#define GAME_H

#include "types.h"

/* The mode that the game is in, and what the objects of each kind may do. */

/* game_state */
enum {
    GAME_LOADING,
    GAME_ATTRACT,
    GAME_SELECT,
    GAME_PLAY,
    GAME_NAME_ENTRY,
    GAME_ENDING,
    GAME_OVER,
    GAME_RESTART
};

/*
 * game_flags, one bit for each kind of object.
 * END: the objects delete themselves. STOP: they do not move, but they are drawn.
 * HIDE: they do not move and are not drawn.
 */
enum {
    GAME_END_PROPS = 0x1,
    GAME_END_PLAYERS = 0x2,
    GAME_END_VEHICLES = 0x4,
    GAME_END_ENEMIES = 0x8,
    GAME_END_PEOPLE = 0x10,
    GAME_END_EFFECTS = 0x20,
    GAME_END_SHOTS = 0x40,
    GAME_END_SCENE = 0x80,
    GAME_END_ALL = 0xFF,

    GAME_STOP_PROPS = 0x100,
    GAME_STOP_PLAYERS = 0x200,
    GAME_STOP_VEHICLES = 0x400,
    GAME_STOP_ENEMIES = 0x800,
    GAME_STOP_PEOPLE = 0x1000,
    GAME_STOP_EFFECTS = 0x2000,
    GAME_STOP_SHOTS = 0x4000,
    GAME_STOP_SCENE = 0x8000,
    GAME_STOP_ALL = 0xFF00,

    GAME_HIDE_PROPS = 0x10000,
    GAME_HIDE_PLAYERS = 0x20000,
    GAME_HIDE_VEHICLES = 0x40000,
    GAME_HIDE_ENEMIES = 0x80000,
    GAME_HIDE_PEOPLE = 0x100000,
    GAME_HIDE_EFFECTS = 0x200000
};

/* How the scene ended. */
enum {
    STAGE_TIME_OVER = 2,
    STAGE_CLEAR = 4,
    STAGE_IS_LAST = 8,
    STAGE_FINISHED = 16,
    STAGE_DECIDED = STAGE_TIME_OVER | STAGE_CLEAR
};

/* stage_number */
enum {
    STAGE_LOS_ANGELES = 1,
    STAGE_LAS_VEGAS,
    STAGE_VALLEY_OF_FIRE,
    STAGE_ALCATRAZ,
    STAGE_YOSEMITE,
    STAGE_TEST
};

/* The banks of the data ROM, for rom_bank_select. */
enum {
    BANK_CULLING,
    BANK_MOTION,
    BANK_SCROLL,
    BANK_COLLISION,
    BANK_OPENING,
    BANK_OTHER_DATA
};

extern u8 game_country;
extern const u8 game_page_bar_tiles[];
extern s32 debug_page;
extern s32 debug_mode;
extern u32 game_tick;
extern s32 stage_step;
extern s32 joining_closed;
extern s32 play_time_before;
extern s32 debug_freeze;
extern s32 actor_last_id;
extern s32 combat_frozen;
extern void (*stage_update_hook)(void);
extern s32 stage_clear_bonus;
extern s32 game_paused;
extern s32 game_state;
extern s32 gun_fired_timer;
extern s32 loading_active;
extern s16 start_lives;
extern s32 game_flags;
extern s32 frame_parity;
extern s32 aiming_count;
extern s32 play_time;
extern s32 credit_image_set;
extern s32 ending_missed;
extern s32 shaker_requests[2];
extern s32 attract_coin;
extern s32 stage_number;

extern void scene_reset(void);
extern void game_start_new(void);
extern void scene_end_objects(void);
extern void scene_leave(void);
extern void game_loop(void);

extern void attract_start();
extern void attract_reset(void);
extern void attract_run(void);

extern s32 loading_screen_run();

extern void game_over_start(void);
extern s32 game_over_run();

extern s32 string_length(const u8 *text);

extern u8 *string_copy(u8 *to, const u8 *from);

extern s32 random_next(void);
#endif
