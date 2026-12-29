#include "types.h"
#include "eeprom.h"

#define DIGITS 14

void clock_read(Clock *clock)
{
    volatile u32 *digit = CLOCK_CHIP;
    u8 *pair = &clock->second;
    s32 i = DIGITS / 2 - 1;
    u32 low;

    do {
        low = *digit++;
        *pair++ = (*digit++ >> 24 & 15) << 4 | (low >> 24 & 15);
    } while (i-- > 0);
    clock->weekday = clock->century & 7;
    clock->century = clock->year >= 0x96 ? 0x19 : 0x20;
}
