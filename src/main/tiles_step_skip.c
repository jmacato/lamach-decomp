#include "text.h"

const u8 *tiles_step_skip(const u8 *script, u16 **cursor)
{
    *cursor += *script++;
    return script;
}
