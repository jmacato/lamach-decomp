#include "render.h"

/* Reads the mask bits of 8 lines. */
void dct_mask_read(BitStream *stream, u8 *mask)
{
    s32 i;

    for (i = 0; i < dct_width * 8; i++)
        *mask++ = bits_read_1(stream);
}
