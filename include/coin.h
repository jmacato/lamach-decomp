#ifndef COIN_H
#define COIN_H

#include "menu.h"
#include "settings.h"

typedef struct {
    u8 credit;
    u8 need;
    u8 value;
    u8 bonus;
    u8 coins;
    u8 bonus_coins;
    u8 meter_timer;
    u8 meter_pulses;
} Slot;

typedef struct {
    Slot slot[4];
    u8 free_play;
    u8 common;
    u8 individual;
    u8 service_count;
    u8 service_timer;
    u8 limit;
} Coins;

extern Coins coin_state;

/* Values of coin_event: a new credit, or a coin that is a part of a credit. */
enum { COIN_EVENT_CREDIT = 1, COIN_EVENT_COIN = 255 };

extern u8 coin_event;

/* The credits that a page shows in free play. */
#define FREE_PLAY_CREDITS 9999

extern s32 coin_slot_state(s32 player);

extern void coin_meter_update(s32 meter);

extern void coin_meters_update(void);

extern void coin_insert(s32 chute, s32 on);

extern void coin_update(void);

extern s32 coin_start_cost(u32 seats);

extern s32 coin_continue_cost(u32 seats);

extern s32 coin_use_credits();

extern void coin_init(s32 cold);
#endif
