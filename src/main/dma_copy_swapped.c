#include "types.h"
#include "dma.h"
#include "render.h"

/* The chip exchanges the bytes of each word. */
void dma_copy_swapped(u32 destination, const void *data, s32 words)
{
    dma_wait();
    dma_start(data, destination, words, 1);
}
