#include "types.h"
#include "game.h"

/* The two strings can overlap. */
u8 *string_copy(u8 *to, const u8 *from)
{
    u8 *start = to;
    const u8 *limit;

    if (start < from) {
        limit = from;
        do {
        } while ((*to++ = *from++) && to < limit);
        to[-1] = 0;
    } else {
        limit = from;
        while (*from++) {
        }
        to += from - limit;
        limit = from;
        while (limit < to && start < to) {
            *--to = *--from;
        }
    }
    return start;
}
