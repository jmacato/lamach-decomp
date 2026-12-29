#include "types.h"
#include "system.h"

s32 mem_compare(const u8 *first, const u8 *second, u32 size)
{
    s32 difference = 0;

    while (size-- > 0) {
        difference = *first++ - *second++;
        if (difference) {
            return difference;
        }
    }
    return difference;
}
