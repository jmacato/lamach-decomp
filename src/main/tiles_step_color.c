#include "text.h"

const u8 *tiles_step_color(const u8 *script)
{
    tile_script.color = *script++ << 14;
    return script;
}
