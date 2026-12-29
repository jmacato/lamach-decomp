#include "text.h"

const u8 *tiles_step_column_up_16(const u8 *script, u16 **cursor)
{
    s32 count;
    u32 cell;

    count = *script++ + 1;
    cell = *script++ << 8;
    cell += *script++;
    cell = CELL_16_COLORS(cell);
    cell |= tile_script.color >> 8;
    fill_column(cursor, cell, ~text_console.last_column * sizeof(u16), count);
    return script;
}
