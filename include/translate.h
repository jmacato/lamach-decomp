#ifndef TRANSLATE_H
#define TRANSLATE_H

#include "types.h"

extern void mat_translate(f32 x, f32 y, f32 z);
extern void mat_translate_back(f32 x, f32 y, f32 z);

/* These move the current matrix. */
static void translate(const Vec *position)
{
    mat_translate(position->x, position->y, position->z);
}

static void translate_back(const Vec *position)
{
    mat_translate_back(position->x, position->y, position->z);
}

static void translate_flip_z(Vec *position)
{
    mat_translate(position->x, position->y, -position->z);
}

static void translate_back_flip_z(Vec *position)
{
    mat_translate_back(position->x, position->y, -position->z);
}
#endif
