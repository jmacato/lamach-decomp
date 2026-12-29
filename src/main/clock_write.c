#include "types.h"
#include "eeprom.h"

#define DIGITS 12

void clock_write(const Clock *clock)
{
    volatile u32 *digit = CLOCK_CHIP;
    const u8 *pair = &clock->second;
    s32 i = DIGITS / 2 - 1;
    u32 value;

    do {
        value = *pair++;
        *digit++ = (value & 15) << 24;
        *digit++ = (value >> 4 & 15) << 24;
    } while (i-- > 0);
    *digit = clock->weekday << 24;
}
