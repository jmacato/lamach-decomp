#include "render.h"
#include "dct.h"

/* Stores 8 lines of color pixels with their mask or alpha. */
u16 *dct_strip_store_color(u16 *to, const u16 *from)
{
    const u8 *mask = dct_mask;
    s32 i;

    if (dct_format == TEXTURE_RGB_MASK) {
        for (i = 0; i < dct_width * 8; i++) {
            if (*mask)
                *to++ = *from | TEXEL_MASK;
            else
                *to++ = *from & ~TEXEL_MASK;
            from++;
            mask++;
        }
    } else if (dct_format == TEXTURE_RGB_ALPHA) {
        for (i = 0; i < dct_width * 8; i++) {
            *to = (*from & 0xFFF) | *mask << 12;
            from++;
            mask++;
            to++;
        }
    } else {
        for (i = 0; i < dct_width * 8; i++)
            *to++ = *from++;
    }
    return to;
}
