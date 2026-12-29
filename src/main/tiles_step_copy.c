#include "text.h"

const u8 *tiles_step_copy(const u8 *script, u16 **cursor)
{
    u16 *to = *cursor;
    const u16 *from;
    s32 count;

    count = *script++ << 8;
    count += *script++;
    from = to + count;
    count = *script++ + 1;
    while (count-- > 0) {
        *to++ = *from++;
    }
    *cursor = to;
    return script;
}
