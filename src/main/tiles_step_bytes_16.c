#include "text.h"

const u8 *tiles_step_bytes_16(const u8 *script, u16 **cursor)
{
    s32 count = *script++ + 1;
    s32 bank = *script++ << 8;
    u32 color = tile_script.color;
    u16 *at = *cursor;

    while (count-- > 0) {
        s32 cell = bank + *script++;

        cell = ((cell & 1) << 16) + cell >> 1 | color;
        put_cell(at, CELL_SWAP(cell));
        at++;
    }
    *cursor = at;
    return script;
}
