#include "render.h"

/* Sends the polygons at the end of the frame. Returns the first word address behind them. */
s32 polygons_queue(const void *data, s32 address, s32 words)
{
    polygon_sends[polygon_send_count].address = CHIP_POLYGONS(address);
    polygon_sends[polygon_send_count].data = data;
    polygon_sends[polygon_send_count].words = words;
    polygon_send_count++;
    return address + words;
}
