#include "text.h"

const u8 *tiles_step_block_fill_256(const u8 *script, u16 **cursor)
{
    s32 width = *script++ + 1;
    s32 height = *script++ + 1;
    s32 i, next_row, last;
    u32 cell;
    u16 *at;

    cell = *script++;
    cell = cell | *script++ << 8 | tile_script.color >> 8;
    at = *cursor;
    next_row = text_console.last_column;
    last = width - 1;
    next_row = (next_row - last) * sizeof(u16);
    while (height-- > 0) {
        i = width;
        while (i-- > 0) {
            put_cell(at, cell);
            at++;
        }
        at = CELL_AFTER(at, next_row);
    }
    *cursor += width;
    return script;
}
