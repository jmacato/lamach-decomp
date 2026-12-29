#include "system.h"
#include "network.h"

s32 network_detail_read(void)
{
    volatile s32 detail;

    do {
        store_swapped(&detail, NETWORK_DETAIL);
    } while (detail < 0);
    return (u16)detail;
}
