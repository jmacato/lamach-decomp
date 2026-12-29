#include "render.h"
#include "special.h"

void color_table_send(const u32 *colors, s32 count)
{
    s32 i = 0;

    while (count-- > 0) {
        u32 color = *colors++;

        store_le(color, &render_send_buffer[i++]);
    }
    dma_copy(CHIP_POLYGONS(COLOR_TABLE_WORD), render_send_buffer, i);
}
