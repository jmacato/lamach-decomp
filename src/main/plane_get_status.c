#include "system.h"
#include "tiles.h"

PlaneStatus plane_get_status(s32 plane)
{
    TileRegisters *registers = &tile_registers;
    PlaneStatus status;
    s32 planes = registers->planes;
    s32 mode = registers->mode;

    status.enabled = planes >> plane & 1;
    status.line_scroll = planes >> (plane + 4) & 1;
    status.colors_16 = mode >> (plane + 12) & 1;
    status.front = mode >> (plane + 8) & 1;
    status.option = mode >> (plane * 2) & 3;
    return status;
}
