#include "render.h"

/* Runs in each frame of a texture load. A result other than 0 stops the load. */
s32 texture_callback_set(s32 (*callback)())
{
    texture_callback = callback;
    return 0;
}
