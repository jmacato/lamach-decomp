#include "tiles.h"
#include "text.h"

void text_select_plane(s32 plane)
{
    plane &= 3;
    text_console.flags = plane | plane_get_status(plane).colors_16 << 4;
    if (!(board_state.tile_version & TILE_CHIP_640)) {
        text_console.last_column = 63;
        text_console.cell_shift = 7;
    } else {
        text_console.last_column = 127;
        text_console.cell_shift = 8;
    }
    text_console.row = 0;
    text_console.column = 0;
    text_console.cursor = text_console.start = PLANE_CELLS + (plane << 12);
}
