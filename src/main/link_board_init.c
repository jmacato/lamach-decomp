#include "network.h"
#include "pci.h"

void link_board_init(void)
{
    pci_write(LINK_DEVICE, PCI_COMMAND, 3);
    pci_write(LINK_DEVICE, 0x50, 1);
    pci_write(LINK_DEVICE, 0x40, 3);
    pci_write(LINK_DEVICE, PCI_BASE_2, NETWORK_BOARD);
    BOARD->link = 0xAA;
}
