#include "system.h"
#include "tiles.h"
#include "vector.h"

/* Shows the pixels inside the window from the first plane of the pair again. */
void plane_window_close(s32 planes, s32 left, s32 top, s32 right, s32 bottom)
{
    u32 width = tile_registers.width;
    u32 height = tile_registers.height;
    u32 *line;
    s32 count, window;
    u32 bit;

    if (left <= right && top <= bottom && left < width && right >= 0 && top < height && bottom >= 0) {
        top = MAX(top, 0);
        bottom = bottom < height ? bottom : height - 1;
        line = &PLANE_WINDOWS[top];
        left = MAX(left, 0);
        right = right < width ? right : width - 1;
        count = left >> 5;
        bit = 0x80000000 >> count;
        if (!(board_state.tile_version & TILE_CHIP_640)) {
            bit = planes & SECOND_PAIR ? bit >> 16 : bit;
        }

        window = 0;
        count = (right >> 5) - count;
        while (count-- >= 0) {
            window |= bit;
            bit >>= 1;
        }
        window = byte_swap(window);
        for (; top <= bottom; top++) {
            *line++ |= window;
        }
    }
}
