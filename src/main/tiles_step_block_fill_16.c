#include "text.h"

const u8 *tiles_step_block_fill_16(const u8 *script, u16 **cursor)
{
    s32 width;
    s32 height;
    s32 i;
    s32 next_row;
    s32 last;
    u16 *at;
    u32 cell;

    width = *script++ + 1;
    height = *script++ + 1;
    cell = *script++ << 8;
    cell += *script++;
    cell = CELL_16_COLORS(cell);
    cell |= tile_script.color >> 8;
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
