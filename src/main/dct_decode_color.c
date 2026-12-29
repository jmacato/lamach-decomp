#include "render.h"
#include "dct.h"

u16 *dct_decode_color(BitStream *stream, u16 *out, BitStream *mask)
{
    s32 x, y;
    u8 unused[32];

    for (y = 0; y < dct_height; y += 8) {
        for (x = 0; x < dct_width; x += 8)
            dct_block_color(stream, x);
        if (dct_format == TEXTURE_RGB_MASK)
            dct_mask_read(mask, dct_mask);
        else if (dct_format == TEXTURE_RGB_ALPHA)
            dct_alpha_read(mask, dct_mask);
        out = dct_strip_store_color(out, dct_colors);
    }
    return out;
}
