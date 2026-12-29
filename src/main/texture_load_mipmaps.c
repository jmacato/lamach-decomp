#include "render.h"

/* Loads the mipmaps of the last texture. Returns 1 when the callback stops the load. */
s32 texture_load_mipmaps(s32 wait)
{
    s32 stop = 0;
    s32 half;
    s32 words;
    s32 left;
    s32 now;
    u32 i;

    if (texture_packet) {
        half = irq3_get_count();
        words = texture_words(texture_header.word, 1);
        texture_out_set(texture_packet);
        texture_begin_mipmaps(texture_header.word, words);
        do {
            left = texture_write_next_level(texture_image, texture_unpacked);
            texture_image = texture_unpacked;
        } while (left > 0);
        if (wait) {
            i = 0;
            do {
                frame_wait();
                if (texture_callback && texture_callback(2, 0)) {
                    stop = 1;
                    goto end;
                }
                now = irq3_get_count();
                i++;
                if (half != now)
                    break;
            } while (i < 2);
        }
        dma_copy(CHIP_TEXTURES, texture_packet, words + 1);
    }
end:
    return stop;
}
