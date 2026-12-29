#include "types.h"
#include "game.h"

extern u32 random_state;

s32 random_next(void)
{
    random_state = random_state * 0x41C64E6D + 12345;
    return random_state >> 16 & 0x7FFF;
}
