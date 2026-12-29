#include "text.h"

/* The low bit of the tile number is the high bit of the cell, so the step changes for each cell. */
const u8 *tiles_step_block_count_16(const u8 *script, u16 **cursor)
{
    s32 width, height, i;
    s32 cell, step;
    s32 next_row, last;
    u16 *at;

    width = *script++ + 1;
    height = *script++ + 1;
    cell = *script++ << 8;
    cell += *script++;
    at = *cursor;
    next_row = text_console.last_column;
    last = width - 1;
    next_row = (next_row - last) * sizeof(u16);
    step = (cell & 1) | 0x8000;
    cell = (cell + ((cell & 1) << 16)) >> 1 | tile_script.color;
    while (height-- > 0) {
        i = width;
        while (i-- > 0) {
            put_cell(at, CELL_SWAP(cell));
            at++;
            cell += step;
            step ^= 1;
        }
        at = CELL_AFTER(at, next_row);
    }
    *cursor += width;
    return script;
}
