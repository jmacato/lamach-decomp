#include "text.h"

const u8 *tiles_step_block_256(const u8 *script, u16 **cursor)
{
    s32 width = *script++ + 1;
    s32 height = *script++ + 1;
    u16 *at = *cursor;
    s32 next_row = text_console.last_column;
    s32 last, i, color;
    u32 cell;

    last = width - 1;
    next_row = (next_row - last) * sizeof(u16);
    color = tile_script.color >> 8;
    while (height-- > 0) {
        i = width;
        while (i-- > 0) {
            cell = *script++;
            put_cell(at, cell | *script++ << 8 | color);
            at++;
        }
        at = CELL_AFTER(at, next_row);
    }
    *cursor += width;
    return script;
}
