#include "render.h"
#include "special.h"
#include "gamma.h"

#define TABLES     4
#define LEVELS     64
#define MAX_LEVEL  255

/* Sends four tables without a correction. */
void gamma_table_reset(void)
{
    s32 words;
    s32 table, i;

    polygon_ram_set_writable(1);
    frame_wait();
    frame_wait();
    words = 0;
    store_le(PACKET_SIZE(TABLES * LEVELS), &render_send_buffer[words++]);
    for (table = 0; table < TABLES; table++) {
        for (i = 0; i < LEVELS; i++)
            store_le(i * MAX_LEVEL / (LEVELS - 1) | PACKET_GAMMA, &render_send_buffer[words++]);
    }
    dma_copy(CHIP_TEXTURES, render_send_buffer, words);
    render_start(0);
    frame_wait();
    polygon_ram_set_writable(0);
}
