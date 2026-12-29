#include "types.h"
#include "special.h"
#include "dma.h"
#include "chips.h"
#include "render.h"

/* The bits in the mask keep their old value. */
void gfx_config_write(u32 offset, u32 mask, u32 value)
{
    u32 word;

    dma_wait();
    store_le(offset | CONFIG_ACCESS, DMA_COMMAND);
    word = (load_le(DMA_DATA) & mask) | value;
    store_le(word, DMA_DATA);
}
