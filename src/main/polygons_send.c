#include "render.h"

/* Returns the first word address behind the polygons. */
s32 polygons_send(const void *data, s32 address, s32 words)
{
    dma_copy_swapped(CHIP_POLYGONS(address), data, words);
    return address + words;
}
