#include "render.h"

/* Loads polygons with one block for each frame. Returns the first word address behind them. */
s32 polygons_load(const u32 *data, s32 address, s32 words)
{
    u32 to;

    polygon_ram_set_writable(1);
    frame_wait();
    to = CHIP_POLYGONS(address);
    while (words > 0) {
        frame_wait();
        if (words >= POLYGON_BLOCK_WORDS) {
            dma_copy_swapped(to, data, POLYGON_BLOCK_WORDS);
            to += POLYGON_BLOCK_WORDS * 4;
            address += POLYGON_BLOCK_WORDS;
            data += POLYGON_BLOCK_WORDS;
            words -= POLYGON_BLOCK_WORDS;
        } else {
            dma_copy_swapped(to, data, words);
            to += words * 4;
            address += words;
            data += words;
            words = 0;
        }
        dma_wait();
        render_start(0);
    }
    frame_wait();
    polygon_ram_set_writable(0);
    frame_wait();
    return address;
}
