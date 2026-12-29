#include "system.h"
#include "pad.h"

extern s32 frames_late;

/* Waits until the 3D board shows the next picture. Returns the time that the frame needed. */
u32 flip_wait(void)
{
    u32 last;
    u32 flips;

    TILE_FRAME_END = byte_swap(FRAME_END);
    set_time_base(0);
    last = flip_count;
    do {
        flips = flip_count;
    } while (last == flips);
    flip_handler();
    if (flips > 1) {
        frames_late++;
    }

    interrupt_select(LAMP_INPUTS, ~LAMP_INPUTS & 0xFF);
    inputs_read();
    flip_count = 0;
    interrupt_select(0, ~LAMP_INPUTS & 0xFF);
    if (system_flags.word & TEST_REQUESTED) {
        system_flags.word = (system_flags.word & ~TEST_REQUESTED) | TEST_MODE;
        test_handler();
        test_mode_enter();
    }
    return time_base();
}
