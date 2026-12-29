#include "types.h"
#include "text.h"

#define SWAP_BYTES(x) (((x) << 24) + (((x) >> 8 & 0xFF) << 16) + (((x) >> 16 & 0xFF) << 8) + ((x) >> 24))

void font_expand_tall(const u8 *source, u32 *target, s32 count, u32 color, s32 skip)
{
    s32 row, i;
    u32 bits, pixels, line;

    color *= 0x11111111;
    while (count-- > 0) {
        row = 8;
        while (row-- > 0) {
            bits = *source++;
            pixels = bits & 0x80;
            i = 6;
            while (i-- > 0) {
                bits <<= 1;
                pixels = pixels << 4 | (bits & 0x80);
            }
            line = (pixels >> 3) + (bits >> 6 & 1) + color;
            pixels = SWAP_BYTES(line);
            *target++ = pixels;
            *target++ = pixels;
        }
        target = (u32 *)((u8 *)target + skip);
    }
}
