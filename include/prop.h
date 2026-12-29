#ifndef PROP_H
#define PROP_H

#include "enemy.h"

/* The kinds of props. The numbers 20 to 31 are objects of the stages that only fall over. */
enum {
    PROP_ENEMY_PART = 0,
    PROP_TEST = 1,
    PROP_BOMB = 2,
    PROP_DRUM_1 = 3,
    PROP_DRUM_2 = 4,
    PROP_DRUM_3 = 5,
    PROP_DRUM_4 = 6,
    PROP_BIG_BIKE = 7,
    PROP_BIKE = 8,
    PROP_FAST_BIKE = 9,
    PROP_GUN_TURRET = 10,
    PROP_DROPPED = 11,
    PROP_LAUNCHER = 12,
    PROP_WATER_BIKE = 13,
    PROP_BOMB_WITH_SHADOW = 14,
    PROP_SHIP_GUN_LARGE = 16,
    PROP_SHIP_GUN_MEDIUM = 17,
    PROP_SHIP_GUN_SMALL = 18,
    PROP_BASKET_1 = 20,
    PROP_BASKET_2 = 21,
    PROP_NEWSPAPER_BOX_1 = 22,
    PROP_NEWSPAPER_BOX_2 = 23,
    PROP_NEWSPAPER_BOX_3 = 24,
    PROP_ROBOT = 25,
    PROP_BARREL_1 = 27,
    PROP_BARREL_2 = 28,
    PROP_BENCH = 29,
    PROP_BIN = 30,
    PROP_PLANTER = 31,
    PROP_CASE = 32,
    PROP_BONUS_CAR = 33
};

/* Prop.flags */
enum { PROP_HIDDEN = 1, PROP_REMOVE = 2 };

/* Prop.state */
enum { PROP_NO_HIT = 2 };

/* PropKind.flags */
enum { PROP_IS_WEAPON = 1, PROP_DRAW_ALWAYS = 2, PROP_DRAW_FAR = 4 };

typedef struct Prop Prop;

struct Prop {
    ACTOR(Prop, ())
    s32 model;
    u16 type;
    u16 state;
    u16 weapon;
    s16 life;
    s16 wait;
    s16 player;
    Vec center;
    f32 radius;
    Vec center2;
    f32 radius2;
    s16 last_life;
    u16 unused_1;
    u16 unused_2;
};

typedef struct {
    s32 model;
    s32 unused_models[3];
    void (*update)(Prop *);
    void (*draw)(Prop *);
    void (*start)();
    void (*end)();
    s16 life;
    s16 score;
    f32 height;
    f32 size;
    f32 mass;
    Vec inertia;
    Vec center;
    f32 radius;
    Vec center2;
    f32 radius2;
    u16 flags;
} PropKind;

extern Prop *prop_list;
extern const PropKind prop_kinds[];

extern s32 prop_editor_id;
extern s32 prop_editor_index;

extern void prop_model_draw(Prop *prop);
extern void prop_model_shadow_draw(Prop *prop);
extern void prop_tumble_update(Prop *prop);
extern void prop_upright_update_moving(Prop *prop);
extern void prop_tumble_update_moving(Prop *prop);
extern void prop_bomb_update(Prop *prop);
extern void prop_mount_update(Prop *prop);
extern void prop_gun_mount_update(Prop *prop);
extern void prop_gun_mount_draw(Prop *prop);
extern void prop_launcher_update(Prop *prop);
extern void prop_launcher_draw(Prop *prop);
extern void prop_held_update(Prop *prop);
extern void prop_held_draw(Prop *prop);
extern void prop_list_init(void);
extern Prop *prop_create(f32 x, f32 y, f32 z, s32 turn_x, s32 turn_y, s32 turn_z, Actor *owner, s32 type);
extern s32 prop_create_id(f32 x, f32 y, f32 z, s32 turn_x, s32 turn_y, s32 turn_z, Actor *owner, s32 type);
extern s32 prop_create_from_part();

extern void aircraft_turret_draw(Prop *prop);
extern void aircraft_turret_update(Prop *prop);
extern void aircraft_large_turret_start(Prop *prop);
extern void aircraft_medium_turret_start(Prop *prop);
extern void aircraft_small_turret_start(Prop *prop);
extern void aircraft_breakable_update(Prop *prop);
extern void aircraft_breakable_draw(Prop *prop);
extern void la_bonus_car_draw(Prop *prop);
extern void la_bonus_car_update(Prop *prop);
extern void la_bonus_car_start(Prop *prop);

extern void la_props_create(void);
extern void alcatraz_props_create(void);
extern void vegas_props_create(void);

extern void prop_debris_create();
extern void prop_debris_init(void);
#endif
