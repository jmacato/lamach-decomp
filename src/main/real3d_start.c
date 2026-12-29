#include "render.h"

void real3d_start(s32 mode)
{
    u32 word[4];

    word[0] = 0xADDEADDE;
    dma_copy(CHIP_START, word, 1);
}
