#include "render.h"

/* A pixel has 4 bits of gray and 4 bits of alpha. */
void texture_half_gray_alpha(u8 *to, const u8 *from)
{
    s32 x, y;
    u32 a, b, c, d;
    u32 low, high;

    for (y = 0; y < texture_image_height; y += 2) {
        for (x = 0; x < texture_image_width; x += 2) {
            a = from[0];
            b = from[1];
            c = from[texture_image_width];
            d = (from + texture_image_width)[1];
            low = a & 15;
            high = a >> 4;
            low += b & 15;
            high += b >> 4;
            low += c & 15;
            high += c >> 4;
            low += d & 15;
            high += d >> 4;
            *to = low >> 2 | (high >> 2 & 31) << 4;
            from += 2;
            to++;
        }
        from += texture_image_width;
    }
}
