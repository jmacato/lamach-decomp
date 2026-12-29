#ifndef VECTOR_H
#define VECTOR_H

#include "types.h"

#define PI 3.14159265

#define ABS(a) ((a) < 0 ? -(a) : (a))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define SQUARE(a) ((a) * (a))

/* A full turn is 65536. */
#define TO_ANGLE(radians) ((s32)((radians) * 32768.0 / PI))
#define TO_RADIANS(angle) ((f32)((angle) * PI / 32768.0))
#define DEGREES(degrees) ((s32)((degrees) * 32768.0 / 180.0))
#define QUARTER_TURN 16384

#define VEC_ADD(to, a, b) ((to).x = (a).x + (b).x, (to).y = (a).y + (b).y, (to).z = (a).z + (b).z)
#define VEC_SUB(to, a, b) ((to).x = (a).x - (b).x, (to).y = (a).y - (b).y, (to).z = (a).z - (b).z)
#define VEC_MUL(to, a, k) ((to).x = (a).x * (k), (to).y = (a).y * (k), (to).z = (a).z * (k))
#define VEC_INC(to, a) ((to).x += (a).x, (to).y += (a).y, (to).z += (a).z)
#define VEC_DEC(to, a) ((to).x -= (a).x, (to).y -= (a).y, (to).z -= (a).z)
#define VEC_INC_BY(to, a, k) ((to).x += (a).x * (k), (to).y += (a).y * (k), (to).z += (a).z * (k))
#define VEC_SCALE(to, k) ((to).x *= (k), (to).y *= (k), (to).z *= (k))
#define VEC_DIVIDE(to, k) ((to).x /= (k), (to).y /= (k), (to).z /= (k))
#define VEC_DOT(a, b) ((a).x * (b).x + (a).y * (b).y + (a).z * (b).z)

extern void float_split();

/* Coordinate number i of a vector. */
#define AXIS(v, i) ((&(v).x)[i])

#endif
