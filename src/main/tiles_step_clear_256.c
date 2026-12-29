#include "text.h"

const u8 *tiles_step_clear_256(const u8 *script, u16 **cursor)
{
    u16 *at = *cursor;
    s32 count = *script++ << 8;
    u32 cell;

    count += *script++;
    cell = *script++;
    cell = cell | *script++ << 8 | tile_script.color >> 8;
    while (count-- > 0) {
        put_cell(at, cell);
        at++;
    }
    return script;
}
