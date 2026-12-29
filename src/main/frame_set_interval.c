#include "system.h"
#include "render.h"

void frame_set_interval(s32 frames)
{
    frame_wait();
    system_state.interval = frames;
}
