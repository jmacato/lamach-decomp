#include "render.h"

void texture_half_gray(u8 *to, const u8 *from)
{
    s32 x, y;

    for (y = 0; y < texture_image_height; y += 2) {
        for (x = 0; x < texture_image_width; x += 2) {
            *to = (from[0] + from[1] + from[texture_image_width] + (from + texture_image_width)[1]) / 4;
            from += 2;
            to++;
        }
        from += texture_image_width;
    }
}
