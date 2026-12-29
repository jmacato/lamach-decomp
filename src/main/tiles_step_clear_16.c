#include "text.h"

const u8 *tiles_step_clear_16(const u8 *script, u16 **cursor)
{
    u16 *at = *cursor;
    s32 count;
    u32 cell;

    count = *script++ << 8;
    count |= *script++;
    cell = *script++ << 8;
    cell |= *script++;
    cell = (cell & 0x1FF) << 7 | cell >> 9 | tile_script.color >> 8;
    while (count-- > 0) {
        put_cell(at, cell);
        at++;
    }
    return script;
}
