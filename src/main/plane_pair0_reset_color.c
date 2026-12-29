#include "system.h"
#include "tiles.h"

void plane_pair0_reset_color(void)
{
    TILE_CHIP->pair_color[0] = 0;
}
