#include "types.h"
#include "text.h"

/* Four pixels of the font, each two pixels wide. */
const u32 font_pixel_pairs[] = {
    0x00000000, 0x11000000, 0x00110000, 0x11110000, 0x00001100, 0x11001100, 0x00111100, 0x11111100,
    0x00000011, 0x11000011, 0x00110011, 0x11110011, 0x00001111, 0x11001111, 0x00111111, 0x11111111,
};

/* Makes four tiles from each character: upper left, upper right, lower left and lower right. */
void font_expand_double(const u8 *source, u32 *target, s32 count, s32 color, s32 skip)
{
    s32 half, row;
    s32 bits;
    s32 pixels;

    color *= 0x11111111;
    while (count-- > 0) {
        for (half = 2; half-- > 0;) {
            for (row = 4; row-- > 0;) {
                bits = *source++;
                pixels = color + font_pixel_pairs[bits & 15];
                target[8] = pixels;
                target[9] = pixels;
                pixels = color + font_pixel_pairs[(bits >> 4) & 15];
                *target++ = pixels;
                *target++ = pixels;
            }
            target += 8;
        }
        target = (u32 *)((u8 *)target + skip);
    }
}
