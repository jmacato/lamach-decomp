#include "render.h"

/* Loads the top level of one texture. Returns the next item, or 0 when the callback stops the load. */
const u32 **texture_load_top(const u32 **list, s32 wait)
{
    const u32 **item;
    const u32 *data;
    s32 half;
    s32 words;
    u32 i;

    half = irq3_get_count();
    item = list;
    data = *list++;
    texture_image = data;
    if (*data & TEXTURE_DCT) {
        texture_header.word = texture_unpack_dct(texture_unpacked, data);
        if (texture_header.word == 0) {
            list++;
            goto end;
        }
        texture_image = texture_unpacked;
    } else if (*data & TEXTURE_PALETTE) {
        texture_header.word = texture_unpack_palette(texture_unpacked, data, (const u16 *)*list++, texture_palette);
        texture_image = texture_unpacked;
    } else {
        texture_image = data + 1;
        texture_header.word = *data;
    }
    if (texture_page_flip || texture_move_x || texture_move_y)
        texture_move(&texture_header.bits);

    words = texture_words(texture_header.word, 0);
    texture_packet = texture_packet_get(words * 4 + 4);
    if (texture_packet) {
        texture_out_set(texture_packet);
        texture_write_top(texture_header.word, words, texture_image);
        if (wait) {
            i = 0;
            do {
                frame_wait();
                if (texture_callback && texture_callback(1, item)) {
                    list = 0;
                    goto end;
                }
                i++;
            } while (half == irq3_get_count() && i < 2);
        }
        dma_copy(CHIP_TEXTURES, texture_packet, words + 1);
    }
end:
    return list;
}
