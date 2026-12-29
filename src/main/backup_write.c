#include "audit.h"
#include "board.h"

void backup_write(const void *data, u32 address, u32 size)
{
    const u16 *half = data;
    u32 *ram = BACKUP_WORD(address);
    s32 count = (size + 1) >> 1;
    u32 word;

    while (count-- > 0) {
        word = *half++;
        *ram++ = word << 24 | (u8)(word >> 8) << 16;
    }
}
