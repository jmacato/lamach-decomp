#include "types.h"
#include "special.h"

#define TICKS_PER_MS 16500

void wait_ms(s32 ms)
{
    u32 ticks = ms * TICKS_PER_MS;
    u32 start = time_base();

    while (time_base() - start < ticks)
        ;
}
