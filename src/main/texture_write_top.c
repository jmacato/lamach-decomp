#include "render.h"

/* Writes a packet with only the top level. The chip takes blocks of 8 by 8 pixels in parts of 2 by 2. */
s32 texture_write_top(u32 word, s32 words, const void *data)
{
    TextureHeader *header = (TextureHeader *)&word;
    s32 x, y, i, j;

    texture_image_width = texture_level_width = TEXTURE_SIZE(header->width);
    texture_image_height = texture_level_height = TEXTURE_SIZE(header->height);
    texture_wide = header->wide;
    texture_format = header->format;
    texture_unused = 0;
    texture_words_left = 1;
    texture_out_put(PACKET_SIZE(words));
    texture_words_left = words;
    texture_out_put((word & 0xFFFFFF) | PACKET_TOP);

    if (texture_wide) {
        const u16 *pixels = data;

        for (y = 0; y < texture_level_height; y += 8) {
            for (x = 0; x < texture_level_width; x += 8) {
                for (j = y; j < y + 8 && j < texture_level_height; j += 2) {
                    for (i = x; i < x + 8 && i < texture_level_width; i += 2)
                        texture_put_16(pixels + j * texture_level_width + i);
                }
            }
        }
    } else {
        const u8 *pixels = data;

        for (y = 0; y < texture_level_height; y += 8) {
            for (x = 0; x < texture_level_width; x += 8) {
                for (j = y; j < y + 8 && j < texture_level_height; j += 2) {
                    for (i = x; i < x + 8 && i < texture_level_width; i += 2)
                        texture_put_8(pixels + j * texture_level_width + i);
                }
            }
        }
    }
    return 0;
}
