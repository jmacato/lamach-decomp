#include "audit.h"
#include "board.h"

void backup_read(u32 address, void *data, u32 size)
{
    u16 *half = data;
    u32 *ram = BACKUP_WORD(address);
    s32 count = (size + 1) >> 1;
    u32 word;

    while (count-- > 0) {
        word = *ram++;
        *half++ = word >> 24 | (u8)(word >> 16) << 8;
    }
}
