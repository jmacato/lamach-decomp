#include "render.h"

#define SPLIT(pixel, blue, green, red, mask) \
    color = pixel; \
    blue = color & TEXEL_BLUE; \
    green = color & TEXEL_GREEN; \
    red = color & TEXEL_RED; \
    mask = color & TEXEL_MASK

/* Each new pixel is the middle color of four pixels. It has the mask bit if one of the four has it. */
void texture_half_rgb_mask(u16 *to, const u16 *from)
{
    s32 x, y;
    s32 blue, green, red, mask;
    s32 blue1, green1, red1, mask1;
    s32 blue2, green2, red2, mask2;
    s32 blue3, green3, red3, mask3;
    s32 color;
    u16 low;
    u32 middle;
    u16 high;

    for (y = 0; y < texture_image_height; y += 2) {
        for (x = 0; x < texture_image_width; x += 2) {
            SPLIT(from[0], blue, green, red, mask);
            SPLIT(from[1], blue1, green1, red1, mask1);
            SPLIT(from[texture_image_width], blue2, green2, red2, mask2);
            SPLIT(from[texture_image_width + 1], blue3, green3, red3, mask3);
            blue += blue1;
            green += green1;
            red += red1;
            mask += mask1;
            blue += blue2;
            green += green2;
            red += red2;
            mask += mask2;
            blue += blue3;
            green += green3;
            red += red3;
            mask += mask3;
            low = blue >> 2 & TEXEL_BLUE;
            middle = green >> 2 & TEXEL_GREEN;
            high = red >> 2 & TEXEL_RED;
            *to++ = low | (mask ? (u16)(middle | TEXEL_MASK) : middle) | high;
            from += 2;
        }
        from += texture_image_width;
    }
}
