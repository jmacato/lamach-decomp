#include "render.h"

/* Loads one texture with all levels in one packet, without a wait. Returns the next item of the list. */
const u32 **texture_load_whole(const u32 **list)
{
    const u32 *data;
    s32 words;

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

    words = texture_words(texture_header.word, -1);
    texture_packet = texture_packet_get(words * 4 + 4);
    if (texture_packet) {
        texture_out_set(texture_packet);
        texture_write_first(texture_header.word, words, texture_image);
        do {
            words = texture_write_next_level(texture_image, texture_unpacked);
            texture_image = texture_unpacked;
        } while (words > 0);
        dma_copy(CHIP_TEXTURES, texture_packet, words + 1);
    }
end:
    return list;
}
