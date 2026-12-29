#include "text.h"

const u8 *tiles_step_list_16(const u8 *script, u16 **cursor)
{
    u16 *at = *cursor;
    s32 count = *script++ + 1;
    u32 color = tile_script.color >> 8;

    while (count-- > 0) {
        s32 cell = *script++;

        cell = cell * 256 + *script++;
        cell = CELL_16_COLORS(cell) | color;
        put_cell(at, cell);
        at++;
    }
    *cursor = at;
    return script;
}
