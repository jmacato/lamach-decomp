#include "text.h"

const u8 *tiles_step_fill_16(const u8 *script, u16 **cursor)
{
    u16 *at;
    s32 count;
    u32 cell;

    at = *cursor;
    count = *script++ + 1;
    cell = *script++ << 8;
    cell += *script++;
    cell = CELL_16_COLORS(cell);
    cell |= tile_script.color >> 8;
    while (count-- > 0) {
        put_cell(at, cell);
        at++;
    }
    *cursor = at;
    return script;
}
