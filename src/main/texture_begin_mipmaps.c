#include "render.h"

/* Starts a packet with only the mipmaps. */
s32 texture_begin_mipmaps(u32 header, s32 words)
{
    texture_words_left = 1;
    texture_out_put(PACKET_SIZE(words));
    texture_words_left = words;
    texture_out_put((header & 0xFFFFFF) | PACKET_MIPMAPS);
    return 0;
}
