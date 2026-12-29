#include "types.h"
#include "special.h"
#include "dma.h"

/* The write of the count starts the copy. */
void dma_start(const void *source, u32 destination, s32 words, s32 swap)
{
    store_le((u32)source, DMA_SOURCE);
    store_le(destination, DMA_DESTINATION);
    if (swap)
        DMA_SETUP |= DMA_SWAP;
    else
        DMA_SETUP &= ~DMA_SWAP;
    store_le((u16)words, DMA_COUNT);
}
