#include "system.h"
#include "tiles.h"

void plane_line_scroll_on(s32 planes)
{
    tile_registers.planes |= planes << 4;
}
