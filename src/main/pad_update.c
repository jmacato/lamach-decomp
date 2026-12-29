#include "pad.h"

void pad_update(Pad *pad, u16 held)
{
    u16 last;

    pad->last = last = pad->held;
    pad->held = held;
    pad->pressed = held & ~last;
    pad->released = last & ~held;
}
