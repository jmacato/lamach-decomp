#include "types.h"
#include "special.h"
#include "text.h"

void font_expand_4_colors(const u16 *source, u32 *target, s32 count, u32 color, s32 skip, s32 unused, u32 pixels)
{
    s32 row;
    s32 column;
    u16 bits;

    color *= 0x11111111;
    while (count-- > 0) {
        for (row = 8; row-- > 0;) {
            bits = *source++;
            for (column = 8; column-- > 0;) {
                pixels <<= 4;
                pixels |= bits >> 14;
                bits <<= 2;
            }
            store_le(pixels + color, target);
            target++;
        }
        target = (u32 *)((u8 *)target + skip);
    }
}
