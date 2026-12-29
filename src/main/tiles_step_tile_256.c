#include "text.h"

const u8 *tiles_step_tile_256(const u8 *script, u16 **cursor)
{
    u32 cell;

    cell = *script++;
    cell |= *script << 8;
    cell |= tile_script.color >> 8;
    script++;
    put_cell(*cursor, cell);
    (*cursor)++;
    return script;
}
