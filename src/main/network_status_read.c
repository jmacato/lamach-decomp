#include "system.h"
#include "network.h"

s32 network_status_read(void)
{
    volatile s32 status;

    do {
        store_swapped(&status, NETWORK_STATUS);
    } while (status < 0);
    return (u16)status;
}
