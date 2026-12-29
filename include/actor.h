#ifndef ACTOR_H
#define ACTOR_H

#include "matrix.h"
#include "task.h"

typedef struct Actor Actor;

/* The start of Vehicle, Prop, Enemy and Boss. newer and older link the objects of one type.
   Parameters is (Vehicle *) or (), because the original calls have a prototype only for vehicles. */
#define ACTOR(Self, Parameters) \
    Task task; \
    u16 kind; \
    u16 id; \
    u16 flags; \
    Actor *parent; \
    Self *newer; \
    Self *older; \
    Vec position; \
    Angles rotation; \
    Vec velocity; \
    Vec spin; \
    void (*update)Parameters; \
    void (*draw)Parameters;

struct Actor {
    ACTOR(Actor, ())
};

/* The values of kind. */
enum {
    ACTOR_ENEMY = 1,
    ACTOR_CIVILIAN = 2,
    ACTOR_PROP = 3,
    ACTOR_VEHICLE = 4,
    ACTOR_BOSS = 5
};

/* Bits of flags. */
enum {
    ACTOR_ASLEEP = 1,
    ACTOR_REMOVE = 2
};

/* The start of Enemy and Boss. */
#define FIGHTER(Self) \
    ACTOR(Self, ()) \
    s32 type; \
    s32 state; \
    s32 age; \
    f32 distance; \
    Vec old_center; \
    u16 index; \
    s16 on_screen; \
    s16 visible; \
    s16 life; \
    s16 dead_time; \
    s16 unseen_time; \
    s16 safe_time; \
    u16 breaking;

/* Bits of state in Enemy. */
enum {
    FIGHTER_INVISIBLE = 1,
    FIGHTER_NO_HIT = 2,
    FIGHTER_BLINK = 4,
    FIGHTER_FROZEN = 8,
    FIGHTER_DEAD = 16
};
#endif
