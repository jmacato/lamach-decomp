#include "board.h"
#include "chips.h"

u32 gfx_status_read(s32 number)
{
    u32 value = 0;

    if (board_state.graphics == 1)
        value = gfx_register_read(number * 4);
    return value;
}
