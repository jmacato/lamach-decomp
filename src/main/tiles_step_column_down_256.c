#include "text.h"

const u8 *tiles_step_column_down_256(const u8 *script, u16 **cursor)
{
    s32 count = *script++ + 1;
    u32 cell = *script++;

    fill_column(cursor, cell | *script++ << 8 | tile_script.color >> 8,
        (text_console.last_column + 1) * sizeof(u16), count);
    return script;
}
