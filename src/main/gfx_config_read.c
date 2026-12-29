#include "types.h"
#include "special.h"
#include "dma.h"
#include "chips.h"
#include "render.h"

u32 gfx_config_read(u32 offset)
{
    dma_wait();
    store_le(offset | CONFIG_ACCESS, DMA_COMMAND);
    return load_le(DMA_DATA);
}
