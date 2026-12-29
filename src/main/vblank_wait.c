#include "system.h"

void vblank_wait(void)
{
    u16 vblanks;

    TILE_FRAME_END = byte_swap(FRAME_END);
    vblanks = system_state.vblanks;
    while (system_state.vblanks == vblanks) {
    }
    system_state.frames_left = system_state.interval;
}
