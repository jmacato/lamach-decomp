#include "text.h"
#include "tiles.h"

void tile_write(u32 cell, u16 *at)
{
    put_cell(at, cell);
}
