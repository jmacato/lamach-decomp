#include "system.h"
#include "pad.h"

/* Waits for the next vertical blank, or for more than one when the interval is more than one frame. */
s32 frame_wait(void)
{
    s32 vblanks;

    TILE_FRAME_END = byte_swap(FRAME_END);
    set_time_base(0);
    vblanks = system_state.vblanks;
    do {
        wait_handler();
    } while ((s8)system_state.frames_left > 0 || system_state.vblanks == vblanks);
    system_state.frames_left = system_state.interval;
    inputs_read();
    if (system_flags.word & TEST_REQUESTED) {
        system_flags.word = (system_flags.word & ~TEST_REQUESTED) | TEST_MODE;
        test_handler();
        test_mode_enter();
    }
    return time_base();
}
