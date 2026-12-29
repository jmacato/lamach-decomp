#include "network.h"
#include "system.h"

void network_send(const void *packet, s32 size)
{
    u8 unused[16];

    mem_move(&NETWORK_MEMORY[NETWORK_PACKETS], packet, size);
}
