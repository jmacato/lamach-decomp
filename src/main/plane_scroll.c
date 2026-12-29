#include "system.h"
#include "tiles.h"

void plane_scroll(s32 plane, s32 x, s32 y)
{
    (&tile_registers.scroll[0].x)[plane * 2] = x << 16;
    (&tile_registers.scroll[0].y)[plane * 2] = y << 16;
}
