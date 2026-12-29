#include "text.h"

const u8 *tiles_step_move(const u8 *script, u16 **cursor)
{
    s32 cells = (s8)*script++ * 256;

    *cursor += cells + *script++;
    return script;
}
