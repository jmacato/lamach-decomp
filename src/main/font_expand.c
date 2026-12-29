#include "types.h"
#include "special.h"
#include "text.h"

void font_expand(const u8 *source, u32 *target, s32 count, s32 color, s32 skip)
{
    color *= 0x11111111;
    while (count-- > 0) {
        s32 row = 8;

        while (row-- > 0) {
            u32 bits = *source++;
            u32 pixels = bits & 0x80;
            s32 i = 6;

            while (i-- > 0) {
                bits <<= 1;
                pixels = pixels << 4 | bits & 0x80;
            }
            pixels = (pixels >> 3) + (bits >> 6 & 1) + color;
            store_le(pixels, target);
            target++;
        }
        target = (u32 *)((u8 *)target + skip);
    }
}
