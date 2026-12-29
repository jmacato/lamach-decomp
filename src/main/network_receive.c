#include "network.h"
#include "settings.h"
#include "system.h"

void network_receive(void *to, s32 size, s32 player)
{
    u8 unused[16];
    u8 *packet = &NETWORK_MEMORY[game_settings.packet * player];

    mem_move(to, &packet[NETWORK_PACKETS], size);
}
