#include "text.h"

const u8 *tiles_step_block_count_256(const u8 *script, u16 **cursor)
{
    s32 width, height, i;
    s32 cell;
    s32 next_row, last;
    u16 *at;

    width = *script++ + 1;
    height = *script++ + 1;
    cell = *script++ << 8;
    cell = cell | *script++ | tile_script.color;
    at = *cursor;
    next_row = text_console.last_column;
    last = width - 1;
    next_row = (next_row - last) * sizeof(u16);
    while (height-- > 0) {
        i = width;
        while (i-- > 0) {
            put_cell(at, CELL_SWAP(cell));
            at++;
            cell++;
        }
        at = CELL_AFTER(at, next_row);
    }
    *cursor += width;
    return script;
}
