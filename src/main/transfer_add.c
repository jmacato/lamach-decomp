#include "system.h"

#define IS_LITTLE_ENDIAN(address) ((address) >= PCI_START && (address) < PCI_END)

/* Adds a copy to the list. transfers_run does the copies in the vertical blank. */
s32 transfer_add(u8 *from, u8 *to, u16 size, s32 count, s32 width)
{
    Transfer *transfer;
    u8 transfers;
    s32 flags;

    transfers = system_state.transfer_count + 1;
    if (transfers <= TRANSFERS) {
        if (size && count) {
            system_state.transfer_count = 0;
            transfer = &system_state.transfers[transfers];
            transfer--;
            transfer->from = from;
            transfer->to = to;
            transfer->size = size;
            transfer->count = count;
            flags = width << 2;
            if (IS_LITTLE_ENDIAN(from)) {
                flags |= TRANSFER_FROM_LITTLE;
            }
            if (IS_LITTLE_ENDIAN(to)) {
                flags |= TRANSFER_TO_LITTLE;
            }
            transfer->flags = flags;
            system_state.transfer_count = transfers;
            return 0;
        }
    }
    return -1;
}
