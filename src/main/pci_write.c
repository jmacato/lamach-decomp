#include "types.h"
#include "special.h"
#include "pci.h"

void pci_write(u32 device, u32 offset, u32 value)
{
    store_le(PCI_REGISTER(device, offset), PCI_ADDRESS);
    store_le(value, PCI_DATA);
}
