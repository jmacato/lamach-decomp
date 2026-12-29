#include "system.h"
#include "tiles.h"

void plane_pair1_reset_color(void)
{
    TILE_CHIP->pair_color[1] = 0;
}
