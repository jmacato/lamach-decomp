#include "render.h"
#include "dct.h"

/* The data holds the header, the place of the mask bits, the step, the first step and the blocks. */
u32 dct_decode(BitStream *stream, void *out)
{
    BitStream mask;
    u32 header;
    u32 place;
    u32 format;

    header = bits_read_32(stream) & ~TEXTURE_DCT;
    place = bits_read_32(stream);
    format = header >> 26;
    dct_format = format;
    dct_height = TEXTURE_SIZE(header >> 17 & 7);
    dct_width = TEXTURE_SIZE(header >> 14 & 7);
    if (format - TEXTURE_GRAY_MASK <= 1 || format - TEXTURE_RGB_MASK <= 1) {
        mask.next = stream->next + place - 4;
        mask.word = bits_next_32(&mask);
        mask.position = 31;
    }
    dct_step = bits_read(stream, 8);
    dct_first = bits_read(stream, 8);
    dct_steps_init(dct_step, dct_first);
    if (header & TEXTURE_WIDE) {
        dct_colors = dct_strip;
        dct_decode_color(stream, out, &mask);
    } else {
        dct_grays = (u8 *)dct_strip;
        dct_decode_gray(stream, out, &mask);
    }
    return header;
}
