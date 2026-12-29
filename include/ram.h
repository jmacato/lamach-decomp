#ifndef RAM_H
#define RAM_H
#include "types.h"

/* One bank of the RAM test. Each lane of the bus is one chip; the numbers are those on the board. */
typedef struct {
    u8 chips[4];
    u32 *base;
    s32 count;
    u32 lane;
    u32 bits;
    u8 lanes;
} Ram;

typedef struct { u8 number; u16 good; } Chip;

/* The test fills a bank with words that grow by this step. */
#define PATTERN_STEP 0x11111111
#endif
