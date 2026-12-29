#include "text.h"

const u8 *tiles_step_again(const u8 *script)
{
    if (tile_script.depth != 0) {
        if (--tile_script.count[tile_script.depth - 1] > 0) {
            return tile_script.start[tile_script.depth - 1];
        }
        tile_script.depth--;
    }
    return script;
}
