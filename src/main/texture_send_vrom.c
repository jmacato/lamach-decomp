#include "render.h"
#include "special.h"

/* Each item has the address in the picture ROM, the header and the size. The chip itself reads the ROM. */
const u32 *texture_send_vrom(const u32 *items, s32 count)
{
    s32 i = 0;

    while (i < count) {
        TextureWord header;

        store_le(*items++, &render_send_buffer[i * 3]);
        header.word = *items++;
        if (texture_page_flip || texture_move_x || texture_move_y)
            texture_move(&header.bits);
        store_le(header.word, &render_send_buffer[i * 3 + 1]);
        store_le(*items++, &render_send_buffer[i * 3 + 2]);
        i++;
    }
    dma_copy(CHIP_VROM_TEXTURES, render_send_buffer, count * 3);
    return items;
}
