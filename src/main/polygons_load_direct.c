#include "render.h"
#include "special.h"

/* The same as polygons_load, but without DMA. */
s32 polygons_load_direct(const u32 *data, s32 address, s32 words)
{
    u32 *to;
    u32 i;

    polygon_ram_set_writable(1);
    to = POLYGON_RAM(address);
    while (words > 0) {
        flip_wait();
        for (i = 0; i < POLYGON_BLOCK_WORDS && words > 0; i++, to++, data++, address++) {
            store_le(*data, to);
            words--;
        }
        render_start(0);
    }
    polygon_ram_set_writable(0);
    return address;
}
