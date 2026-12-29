#include "system.h"
#include "settings.h"
#include "special.h"
#include "network.h"
#include "render.h"

enum { NETWORK_TEST_WORD = 0xDEB00BED };

extern void pci_write();

/* Finds the network board and gives it its program, the mode of this machine and the packet size. */
void network_init(void)
{
    s32 mode;

    pci_write(LINK_DEVICE, PCI_COMMAND, 3);
    pci_write(LINK_DEVICE, 0x50, 1);
    frame_wait();
    frame_wait();
    frame_wait();
    NETWORK_RUN = 0;
    frame_wait();
    NETWORK_HEADER[0] = NETWORK_TEST_WORD;
    if (NETWORK_HEADER[0] != NETWORK_TEST_WORD) {
        return;
    }

    mem_copy_half_swapped(network_program, NETWORK_PROGRAM->code, network_program_size);
    switch (game_settings.link) {
    case LINK_MASTER:
        mode = 0;
        break;
    case LINK_SLAVE:
        mode = 1;
        break;
    case LINK_SATELLITE:
    default:
        mode = 0xFFFF;
        break;
    }
    store_le(mode, &NETWORK_PROGRAM->mode);
    store_le(game_settings.packet, &NETWORK_PROGRAM->packet_size);
    board_state.link = 1;
}
