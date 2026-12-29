#include "render.h"

/* Any word to this address starts the chip. */
void render_start(s32 frames)
{
    u32 word[4];

    word[0] = 0xADDEADDE;
    dma_copy(CHIP_START, word, 1);
    while (frames-- > 0)
        frame_wait();
}
