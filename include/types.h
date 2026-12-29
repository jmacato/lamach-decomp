#ifndef TYPES_H
#define TYPES_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef float f32;
typedef double f64;

typedef struct {
    f32 x, y, z;
} Vec;

typedef struct {
    int x, y, z;
} Angles;

typedef struct {
    s16 x, y, z;
} Angles16;

#define COUNT(table) (sizeof(table) / sizeof((table)[0]))
#define F32_MAX 3.4028235e38f
#define FRAME_SECONDS 0.01763

#endif
