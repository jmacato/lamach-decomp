#include "render.h"
#include "special.h"

/* Address 0 stands for the next free place. Returns the address of the list. */
s32 static_list_create(s32 address, const u32 *items, s32 count)
{
    s32 result;
    u32 i;

    if (address == 0) {
        address = static_next;
        static_next += count;
    }
    result = address;
    for (i = 0; i < count - 1; i++, address++, items++)
        store_le(*items, CULLING_RAM(address));
    store_le(*items | LIST_LAST, CULLING_RAM(address));
    return result;
}
