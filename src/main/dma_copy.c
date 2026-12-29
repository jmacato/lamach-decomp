#include "types.h"
#include "dma.h"
#include "render.h"

void dma_copy(u32 destination, const void *data, s32 words)
{
    dma_wait();
    dma_start(data, destination, words, 0);
}
