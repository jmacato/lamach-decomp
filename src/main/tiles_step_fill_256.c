#include "text.h"

const u8 *tiles_step_fill_256(const u8 *script, u16 **cursor)
{
    u16 *at = *cursor;
    s32 count = *script++ + 1;
    u32 cell;

    cell = *script++;
    cell = cell | *script++ << 8 | tile_script.color >> 8;
    while (count-- > 0) {
        put_cell(at, cell);
        at++;
    }
    *cursor = at;
    return script;
}
