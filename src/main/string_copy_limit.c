#include "types.h"

/* Copies at most size bytes and always adds the 0 at the end. The two strings can overlap. */
u8 *string_copy_limit(u8 *to, const u8 *from, u32 size)
{
    u8 *start = to;
    const u8 *limit;

    if (to < from) {
        limit = from;
        while ((*to++ = *from++) != 0) {
            if (--size == 0 || to >= limit) {
                break;
            }
        }
        to[-1] = 0;
    } else {
        u32 needed;

        limit = from;
        while (*from++) {
        }
        needed = from - limit;
        if (size >= needed) {
            size = needed;
        } else if (size == 0) {
            size = 1;
        }
        from = limit + size - 1;
        limit = from >= start ? from : start;
        to += size;
        *--to = 0;
        while (to > limit) {
            *--to = *--from;
        }
    }
    return start;
}
