#include "text.h"

const u8 *tiles_step_bytes_256(const u8 *script, u16 **cursor)
{
    s32 count = *script++ + 1;
    u32 bank = *script++ | tile_script.color >> 8;
    u16 *at = *cursor;

    while (count-- > 0) {
        u32 cell = bank | *script++ << 8;

        put_cell(at, cell);
        at++;
    }
    *cursor = at;
    return script;
}
