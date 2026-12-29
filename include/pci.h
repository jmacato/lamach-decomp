#ifndef PCI_H
#define PCI_H

#include "board.h"

/* The PCI bridge: a word with the device and the register, and the word of that register. Both are little endian. */
#define PCI_ADDRESS ((u32 *)0xFEC00000)
#define PCI_DATA ((u32 *)0xFEE00000)
#define PCI_REGISTER(device, offset) ((device) << 11 | 0x80000000 | (offset))

extern u32 pci_read(u32 device, u32 offset);

extern void pci_write(u32 device, u32 offset, u32 value);
#endif
