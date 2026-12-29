#ifndef GROUND_H
#define GROUND_H

#include "types.h"
#include "boss.h"

/* The surface of a face, the result of ground_hit_line. It is the index of hit_effects.
   Shots do not hit the last three. */
enum {
    GROUND_NONE,
    GROUND_DUST1,
    GROUND_DUST2,
    GROUND_DUST3,
    GROUND_METAL,
    GROUND_DUST4,
    GROUND_PUFF,
    GROUND_WATER,
    GROUND_SPARKS,
    GROUND_SILENT,
    GROUND_FOR_ENEMIES,
    GROUND_FOR_PLAYERS,
    GROUND_FOR_BOTH
};

extern s32 ground_hit_line(const Vec *start, const Vec *step, f32 *hit_time, Vec *normal, Vehicle **hit_solid,
    s32 filter);
extern s32 ground_hit_sphere(const Vec *start, const Vec *step, f32 radius, s32 filter, Vec *hit, Vec *normal,
    Vec *velocity);
extern f32 ground_below(const Vec *start, f32 fall, s32 filter, Vec *normal, Vec *velocity);
extern s32 boss_part_hit_line(const Vec *start, const Vec *step, const BossPart *target, f32 *hit_time,
    Vec *normal);

extern void demo_floor_draw(Vehicle *floor);
extern s32 demo_floor_create(void);
extern void test_ground_draw(Vehicle *ground);
extern s32 test_ground_create(void);
#endif
