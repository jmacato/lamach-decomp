#include "system.h"
#include "tiles.h"

/* Shows the pixels inside the window from the second plane of the pair, and all others from the first. */
s32 plane_window_open(s32 planes, s32 left, s32 top, s32 right, s32 bottom)
{
    s32 first;
    u32 *line;
    s32 y;
    u32 height;
    u32 bit;
    u32 window;

    if (left <= right && top <= bottom) {
        if (!(board_state.tile_version & TILE_CHIP_640)) {
            first = !(planes & SECOND_PAIR) ? 0xFFFF : 0xFFFF0000;
        } else {
            first = -1;
        }
        line = PLANE_WINDOWS;
        y = 0;
        height = tile_registers.height;
        if (top >= 0) {
            top = top < height ? top : height - 1;
            while (y <= top) {
                *line++ |= first;
                y++;
            }
        }

        bottom = bottom < height ? bottom : height - 1;
        if (y <= bottom) {
            if (left < 0) {
                left = 0;
            }
            if (right >= tile_registers.width) {
                right = tile_registers.width - 1;
            }
            left >>= 5;
            bit = 0x80000000 >> left;
            if (!(first & 1)) {
                bit >>= 16;
            }
            window = 0;
            left = (right >> 5) - left;
            while (left-- >= 0) {
                window |= bit;
                bit >>= 1;
            }
            window = byte_swap(~window);
            do {
                bit = first | *line;
                *line = window & bit;
                line++;
                y++;
            } while (y <= bottom);
        }

        height--;
        while (y < height) {
            *line++ |= first;
            y++;
        }
        return 0;
    }
    return -1;
}
