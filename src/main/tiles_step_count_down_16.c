#include "text.h"

/* The low bit of the tile number is the high bit of the cell, so the step changes for each cell. */
const u8 *tiles_step_count_down_16(const u8 *script, u16 **cursor)
{
    u16 *at;
    s32 count;
    s32 cell;
    s32 step;

    at = *cursor;
    count = *script++ + 1;
    cell = *script++ << 8;
    cell += *script++;
    step = (~cell & 1) | 0x8000;
    cell = (cell + ((cell & 1) << 16)) >> 1 | tile_script.color;
    while (count-- > 0) {
        put_cell(at, CELL_SWAP(cell));
        at++;
        cell -= step;
        step ^= 1;
    }
    *cursor = at;
    return script;
}
