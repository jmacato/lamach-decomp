#include "text.h"

const u8 *tiles_step_repeat(const u8 *script)
{
    TileScript *state = &tile_script;

    if (state->depth < REPEAT_DEPTH) {
        state->count[state->depth] = *script++ + 1;
        state->start[state->depth++] = script;
    }
    return script;
}
