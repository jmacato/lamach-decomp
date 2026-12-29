#include "render.h"
#include "dct.h"

u8 *dct_decode_gray(BitStream *stream, u8 *out, BitStream *mask)
{
    s32 x, y;

    for (y = 0; y < dct_height; y += 8) {
        for (x = 0; x < dct_width; x += 8)
            dct_block_gray(stream, x);
        if (dct_format == TEXTURE_GRAY_MASK)
            dct_mask_read(mask, dct_mask);
        else if (dct_format == TEXTURE_GRAY_ALPHA)
            dct_alpha_read(mask, dct_mask);
        out = dct_strip_store_gray(out, dct_grays);
    }
    return out;
}
