#include "render.h"

#define ALPHA 0xF
#define BLUE  0xF0
#define GREEN 0xF00
#define RED   0xF000

/* Each new pixel is the middle color of four pixels. */
void texture_half_rgba(u16 *to, const u16 *from)
{
    s32 x, y;
    u32 pixel;
    u32 alpha, blue, green, red;

    for (y = 0; y < texture_image_height; y += 2) {
        for (x = 0; x < texture_image_width; x += 2) {
            pixel = from[0];
            alpha = pixel & ALPHA;
            blue = pixel & BLUE;
            green = pixel & GREEN;
            red = pixel & RED;
            pixel = from[1];
            alpha += pixel & ALPHA;
            blue += pixel & BLUE;
            green += pixel & GREEN;
            red += pixel & RED;
            pixel = from[texture_image_width];
            alpha += pixel & ALPHA;
            blue += pixel & BLUE;
            green += pixel & GREEN;
            red += pixel & RED;
            pixel = from[texture_image_width + 1];
            alpha += pixel & ALPHA;
            blue += pixel & BLUE;
            green += pixel & GREEN;
            red += pixel & RED;
            *to++ = (alpha >> 2 & ALPHA) | (blue >> 2 & BLUE) | (green >> 2 & GREEN) | (red >> 2 & RED);
            from += 2;
        }
        from += texture_image_width;
    }
}
