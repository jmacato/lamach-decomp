#include "render.h"
#include "dct.h"

/* Stores 8 lines of gray pixels with their mask or alpha. The level 255 marks a transparent pixel. */
u8 *dct_strip_store_gray(u8 *to, const u8 *from)
{
    s32 i;
    const u8 *mask = dct_mask;

    if (dct_format == TEXTURE_GRAY_MASK) {
        for (i = 0; i < dct_width * 8; i++) {
            if (*mask)
                *to++ = 255;
            else if (*from == 255)
                *to++ = 254;
            else
                *to++ = *from;
            from++;
            mask++;
        }
    } else if (dct_format == TEXTURE_GRAY_ALPHA) {
        for (i = 0; i < dct_width * 8; i++) {
            *to = *from++ >> 4 | *mask << 4;
            mask++;
            to++;
        }
    } else {
        for (i = 0; i < dct_width * 8; i++)
            *to++ = *from++;
    }
    return to;
}
