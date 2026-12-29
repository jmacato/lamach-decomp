#include "system.h"

u8 *mem_find(u8 *memory, s32 byte, u32 size)
{
    u8 *found = 0;

    while (size-- > 0) {
        if (*memory == byte) {
            found = memory;
            break;
        }
        memory++;
    }
    return found;
}
