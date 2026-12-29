#include "types.h"
#include "special.h"
#include "pci.h"

u32 pci_read(u32 device, u32 offset)
{
    store_le(PCI_REGISTER(device, offset), PCI_ADDRESS);
    return load_le(PCI_DATA);
}
