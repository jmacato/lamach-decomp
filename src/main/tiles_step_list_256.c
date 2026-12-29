#include "text.h"

const u8 *tiles_step_list_256(const u8 *script, u16 **cursor)
{
    u16 *at;
    s32 count, cell, color;

    at = *cursor;
    count = *script++ + 1;
    color = tile_script.color >> 8;
    while (count-- > 0) {
        cell = *script++;
        cell = *script++ << 8 | cell | color;
        put_cell(at, cell);
        at++;
    }
    *cursor = at;
    return script;
}
