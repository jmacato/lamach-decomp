#include "dma.h"
#include "pci.h"

#define DMA_CHIP_ID 0x178611DB

void dma_init(void)
{
    if (pci_read(DMA_DEVICE, PCI_ID) == DMA_CHIP_ID) {
        pci_write(DMA_DEVICE, PCI_LATENCY, 0xFF00);
        pci_write(DMA_DEVICE, PCI_COMMAND, 0x14E);
        pci_write(DMA_DEVICE, PCI_BASE, DMA_CHIP);
        DMA_ACKNOWLEDGE = 0xFF;
        DMA_SETUP = 0;
    }
}
