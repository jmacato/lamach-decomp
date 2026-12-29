#include "text.h"

const u8 *tiles_step_count_down_256(const u8 *script, u16 **cursor)
{
    u16 *at = *cursor;
    s32 count = *script++ + 1;
    u32 cell;

    cell = *script++ << 8;
    cell = cell + *script++ | tile_script.color;
    while (count-- > 0) {
        put_cell(at, (cell & 0xFF) << 8 | (cell >> 8 & 0xFF));
        at++;
        cell--;
    }
    *cursor = at;
    return script;
}
