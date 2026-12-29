#ifndef LIGHT_H
#define LIGHT_H

#include "types.h"

typedef struct {
    Vec position;
    f32 radius;
    f32 distance;
    f32 ambient, attenuation, start, scroll_fog, scroll_attenuation;
    f32 red, green, blue;
    f32 seconds;
} Fog;

typedef struct {
    Vec direction;
    f32 strength;
    f32 ambient;
    Vec enemy_direction;
    f32 enemy_strength;
    f32 enemy_ambient;
    const Fog *fog;
    u8 view;
    f32 flash_strength;
    s32 flash;
    s32 dark;
    s32 spot_time;
} Light;

/* Bits of Light.view: the direction is already seen from the camera. */
#define SUN_IN_VIEW 1
#define ENEMY_LIGHT_IN_VIEW 2

/* Numbers for light_select() */
enum {
    LIGHT_DEFAULT,
    LIGHT_TEST_1,
    LIGHT_TEST_2,
    LIGHT_YOSEMITE,
    LIGHT_LOS_ANGELES,
    LIGHT_LAS_VEGAS,
    LIGHT_LOS_ANGELES_BOSS,
    LIGHT_YOSEMITE_BOSS,
    LIGHT_LAS_VEGAS_BOSS,
    LIGHT_ALCATRAZ,
    LIGHT_VALLEY_OF_FIRE,
    LIGHT_YOSEMITE_START,
    LIGHT_UNUSED
};

/* Colors of the spotlight. */
enum { SPOT_RED = 4, SPOT_YELLOW = 6, SPOT_OFF = 7 };

extern Light light;
extern const Fog fog_los_angeles[32];
extern const Fog fog_attract[32];
extern const Fog fog_yosemite[32];
extern const Fog fog_alcatraz[32];
extern const Fog fog_valley_of_fire[32];
extern const Fog fog_spare[32];

extern s16 light_halved;
extern s32 model_limit;
extern s32 fog_locked;
extern s32 explosion_glow_time;
extern Vec explosion_glow_position;

extern void light_select();
extern f32 light_update(void);
extern void fog_update(void);
#endif
