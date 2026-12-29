#include "render.h"

/* Makes the next mipmap from the last level and writes it. Returns the words that the packet still needs. */
s32 texture_write_next_level(const void *last, void *image)
{
    s32 x, y, i, j;

    texture_level_height = texture_image_height / 2;
    texture_level_width = texture_image_width / 2;
    if (texture_level_height > 1 && texture_level_width > 1) {
        if (texture_format >= TEXTURE_RGB) {
            if (texture_format == TEXTURE_RGB || texture_format == TEXTURE_PALETTE_RGB)
                texture_half_rgb(image, last);
            else if (texture_format == TEXTURE_RGB_MASK || texture_format == TEXTURE_PALETTE_RGB_MASK)
                texture_half_rgb_mask(image, last);
            else
                texture_half_rgba(image, last);

            for (y = 0; y < texture_level_height; y += 8) {
                for (x = 0; x < texture_level_width; x += 8) {
                    for (j = y; j < y + 8 && j < texture_level_height; j += 2) {
                        for (i = x; i < x + 8 && i < texture_level_width; i += 2)
                            texture_put_16((u16 *)image + j * texture_level_width + i);
                    }
                }
            }
        } else {
            if (texture_format <= TEXTURE_GRAY_MASK)
                texture_half_gray(image, last);
            else
                texture_half_gray_alpha(image, last);

            for (y = 0; y < texture_level_height; y += 8) {
                for (x = 0; x < texture_level_width; x += 8) {
                    for (j = y; j < y + 8 && j < texture_level_height; j += 2) {
                        for (i = x; i < x + 8 && i < texture_level_width; i += 2)
                            texture_put_8((u8 *)image + j * texture_level_width + i);
                    }
                }
            }
        }
        texture_image_height = texture_level_height;
        texture_image_width = texture_level_width;
    }
    return texture_words_left;
}
