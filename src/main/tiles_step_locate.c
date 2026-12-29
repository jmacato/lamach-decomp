#include "text.h"

const u8 *tiles_step_locate(const u8 *script, u16 **cursor)
{
    u32 column = *script++;
    u32 row = *script++;

    *cursor = CELL_AFTER(text_console.start, row << text_console.cell_shift) + column;
    return script;
}
