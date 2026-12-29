#include "system.h"
#include "tiles.h"

void plane_scroll_fixed(s32 plane, s32 x, s32 y)
{
    Scroll *scroll = &tile_registers.scroll[plane];

    scroll->x = x;
    scroll->y = y;
}
