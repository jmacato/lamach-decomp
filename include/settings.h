#ifndef SETTINGS_H
#define SETTINGS_H

#include "types.h"

enum { ALLWORLD, JAPAN, USA, EXPORT, AUSTRALIA, KOREA };

/* Settings.flags: items of the coin page that cannot be changed, and the type of the coin chutes. */
enum {
    LOCK_CHUTES = 1, LOCK_COST = 2, LOCK_PAIR_COST = 4, LOCK_MANUAL = 0x10,
    LOCK_ALL = LOCK_CHUTES | LOCK_COST | LOCK_PAIR_COST | LOCK_MANUAL,
    CHUTES_INDIVIDUAL = 0x80
};

/* Index of Settings.cost and Settings.pair_cost. */
enum { TO_START, TO_CONTINUE };

/* Settings.coinage: a row of the rate table, or one of these. */
enum { FREE_PLAY = 26, MANUAL_RATE = 27 };

enum { CABINET_STANDARD, CABINET_DELUXE };
enum { SHAKER_ON, SHAKER_OFF };

typedef struct {
    u8 max_y, min_y, max_x, min_x;
} Range;

typedef struct { Range gun[2]; } GunRanges;

typedef struct {
    u8 flags;
    u8 cost[2];
    u8 pair_cost[2];
    u8 need;
    u8 value[2];
    u8 bonus;
    u8 coinage;
    u8 country;
    u8 link;
    u16 packet;
    u8 cabinet;
    u8 limit;
    u8 spare1;
    u8 difficulty;
    u8 sound;
    u8 life;
    u8 gun_action;
    u8 shaker;
    u8 spare2[2];
    GunRanges ranges;
    u8 spare3[24];
} Settings;

typedef struct {
    u16 writes;
    Settings settings;
} SettingsCopy;

typedef struct {
    u8 id[6];
    u16 sum;
    s32 version;
    SettingsCopy copy[2];
} Eeprom;

extern Settings game_settings;
extern u16 settings_writes;
extern const Settings settings_default;
extern Eeprom settings_eeprom;

extern u8 settings_changed;
extern const u8 countries_allowed;
extern u8 settings_were_reset;

extern u8 settings_check_country(void);

extern s32 settings_save(void);

extern void settings_reset(void);

extern void settings_accept(void);

extern void settings_load(void);
#endif
