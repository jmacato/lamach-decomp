#include "render.h"

/* Returns the words of a packet: level 0 is the top level, 1 the mipmaps and -1 all levels. */
s32 texture_words(u32 word, s32 level)
{
    s32 size, width, height;
    TextureHeader *header = (TextureHeader *)&word;

    size = 0;
    width = TEXTURE_SIZE(header->width);
    height = TEXTURE_SIZE(header->height);
    if (level < 0) {
        while (width > 1 && height > 1) {
            size += width * height;
            width /= 2;
            height /= 2;
        }
    } else if (level == 0) {
        size = width * height;
    } else {
        width /= 2;
        height /= 2;
        while (width > 1 && height > 1) {
            size += width * height;
            width /= 2;
            height /= 2;
        }
    }
    size = (header->wide ? (u32)size >> 1 : (u32)size >> 2) + 1;
    return size;
}
