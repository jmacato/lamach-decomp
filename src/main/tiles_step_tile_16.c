#include "text.h"

const u8 *tiles_step_tile_16(const u8 *script, u16 **cursor)
{
    u32 cell = *script++ << 8;

    cell += *script++;
    cell = CELL_16_COLORS(cell);
    cell |= tile_script.color >> 8;
    put_cell(*cursor, cell);
    (*cursor)++;
    return script;
}
