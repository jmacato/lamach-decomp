#include "types.h"
#include "dma.h"

void dma_wait(void)
{
    while (DMA_STATUS & DMA_BUSY)
        ;
}
