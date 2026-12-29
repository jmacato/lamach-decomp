#include "render.h"
#include "special.h"
#include "gamma.h"

static __inline__ void put(u32 *out, u32 value)
{
    store_le(value, out);
}

void gamma_table_send(u32 address, const u16 *levels, u32 count)
{
    u32 i;
    s32 words = 0;

    polygon_ram_set_writable(1);
    frame_wait();
    frame_wait();
    put(&render_send_buffer[words++], count << 2 | 4);
    put(&render_send_buffer[words++], address | PACKET_GAMMA);
    for (i = 0; i < count; i++)
        put(&render_send_buffer[words++], levels[i]);
    dma_copy(CHIP_TEXTURES, render_send_buffer, words);
    render_start(0);
    frame_wait();
    polygon_ram_set_writable(0);
}
