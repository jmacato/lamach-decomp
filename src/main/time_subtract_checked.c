#include "audit.h"

/* Returns -1 when start is later than end. */
s32 time_subtract_checked(const Time *end, const Time *start, Time *result)
{
    u32 low = end->low;
    u32 start_low = start->low;
    u32 high = end->high;
    u32 start_high;

    if (low < start_low) {
        if (high == 0) {
            return -1;
        }
    } else {
        start_high = start->high;
        if (high < start_high) {
            return -1;
        }
        result->low = low - start_low;
        result->high = high - start_high;
    }
    return 0;
}
