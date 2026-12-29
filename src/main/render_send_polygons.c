#include "render.h"

void render_send_polygons(void)
{
    u32 i;

    for (i = 0; i < polygon_send_count; i++)
        dma_copy_swapped(polygon_sends[i].address, polygon_sends[i].data, polygon_sends[i].words);
}
