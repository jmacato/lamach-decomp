#ifndef SHOT_H
#define SHOT_H

#include "task.h"
#include "actor.h"

typedef struct Shot Shot;

/* Shot.type, the index of shot_types. 0 is no shot. */
enum {
    SHOT_NORMAL = 1,
    SHOT_TWIN,
    SHOT_SHELL,
    SHOT_BOSS,
    SHOT_FAST,
    SHOT_CANNON,
    SHOT_SPIN,
    SHOT_WINGED,
    SHOT_LAUNCHER,
    SHOT_FIRE,
    SHOT_LARGE,
    SHOT_PROP_GUN,
    SHOT_JUMP = 14,
    SHOT_TYPES
};

struct Shot {
    Task task;
    u16 type;
    u16 passed;
    Vec position;
    Vec velocity;
    Vec drift;
    Angles angle;
    Angles trail[8];
    f32 speed;
    f32 distance;
    s16 life;
    s16 age;
    u16 burst;
    Shot *newer;
    Shot *older;
    s16 health;
    f32 radius;
    s16 wing;
    f32 limit;
};

extern Shot *shot_list;

extern f32 ray_miss;

extern f32 ray_sphere_test(const Vec *start, const Vec *direction, const Vec *center, f32 radius);
extern f32 player_bullet_hit(Vec *start, Vec *direction, Vec *power, Vec *normal, s32 damage, s32 player,
    Actor **target);
extern f32 ray_find_other(Vec *start, Vec *direction, s32 id);

extern void shot_list_init(void);
extern void shot_create();

extern void blast_create(Vec *position, s32 time, f32 near, f32 far, s32 owner);

extern void explosion_sound_play();
#endif
