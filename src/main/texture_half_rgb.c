#include "render.h"

/* Each new pixel is the middle color of four pixels. */
void texture_half_rgb(u16 *to, const u16 *from)
{
    s32 x, y;
    s32 blue, green, red;
    s32 color;

    for (y = 0; y < texture_image_height; y += 2) {
        for (x = 0; x < texture_image_width; x += 2) {
            color = from[0];
            blue = color & TEXEL_BLUE;
            green = color & TEXEL_GREEN;
            red = color & TEXEL_RED;
            color = from[1];
            blue += color & TEXEL_BLUE;
            green += color & TEXEL_GREEN;
            red += color & TEXEL_RED;
            color = from[texture_image_width];
            blue += color & TEXEL_BLUE;
            green += color & TEXEL_GREEN;
            red += color & TEXEL_RED;
            color = from[texture_image_width + 1];
            blue += color & TEXEL_BLUE;
            green += color & TEXEL_GREEN;
            red += color & TEXEL_RED;
            *to++ = (blue >> 2 & TEXEL_BLUE) | (green >> 2 & TEXEL_GREEN) | (red >> 2 & TEXEL_RED);
            from += 2;
        }
        from += texture_image_width;
    }
}
