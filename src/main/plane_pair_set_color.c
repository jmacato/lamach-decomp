#include "system.h"
#include "tiles.h"

void plane_pair_set_color(s32 planes, s32 red, s32 green, s32 blue)
{
    TILE_CHIP->pair_color[planes >> 2 & 1] = red << 24 | (u8)green << 16 | (u8)blue << 8;
}
